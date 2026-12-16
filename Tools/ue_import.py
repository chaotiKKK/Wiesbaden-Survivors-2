"""Editor-side mesh import shared by `Tools/import_assets.py` and `Tools/import_lods.py`.

Runs inside the Unreal editor (`import unreal`), so it is not unit-tested
directly. The rules it applies - accepted formats, destination folders, LOD
naming and the metre -> centimetre expectation - live in `Tools/asset_pipeline.py`,
which is unit-tested without Unreal.

FBX is imported through `FbxImportUI` (LOD chaining from `_LOD<n>` meshes).
GLB/glTF is imported through Interchange's glTF translator: an `FbxImportUI`
would be rejected for those files. Interchange imports a glTF scene into
`<destination>/<file name>/StaticMeshes/<mesh>`, so the single mesh of the
scene is renamed to `<destination>/<file stem>` and the empty folders are
removed.
"""
import os
import sys

import unreal

try:
    SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
except NameError:  # -run=pythonscript does not always define __file__
    SCRIPT_DIR = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Tools")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import asset_pipeline as pipeline  # noqa: E402


def log(message):
    unreal.log(f"[WS2 meshimport] {message}")


def fbx_options(chained_lods=True, import_materials=False):
    """FBX import options. `import_materials` keeps one slot per authored part."""
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_animations = False
    options.import_materials = import_materials
    options.import_textures = False
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.generate_lightmap_u_vs = True
    options.static_mesh_import_data.import_mesh_lods = chained_lods
    options.minimum_lod_number = 0
    options.lod_number = 8
    options.auto_compute_lod_distances = True
    return options


def remove_empty_folders(destination):
    """Delete the folder shells a glTF scene import leaves behind."""
    content_dir = os.path.abspath(unreal.Paths.project_content_dir())
    if destination != pipeline.GAME_ROOT and not destination.startswith(pipeline.GAME_ROOT + "/"):
        return []
    root = os.path.join(content_dir, destination[len("/Game/"):].replace("/", os.sep))
    removed = []
    for current, _dirs, _files in os.walk(root, topdown=False):
        if os.path.abspath(current) == os.path.abspath(root):
            continue
        try:
            if not os.listdir(current):
                os.rmdir(current)
                removed.append(current)
        except OSError:
            continue
    return removed


def flatten_gltf(imported, destination, stem):
    """Move the glTF scene's single static mesh to `<destination>/<stem>`."""
    target = f"{destination}/{stem}"
    # Re-importing an existing asset lands directly on the target path.
    if any(path.split(".")[0] == target for path in imported):
        return {"flattened": True, "source": target, "target": target}
    meshes = [path for path in imported if "/StaticMeshes/" in path]
    if len(meshes) != 1:
        return {"flattened": False, "target": None,
                "reason": f"{len(meshes)} static meshes in the glTF scene"}
    source = meshes[0].split(".")[0]
    if source == target:
        return {"flattened": True, "source": source, "target": target}
    if not unreal.EditorAssetLibrary.rename_asset(source, target):
        return {"flattened": False, "target": None, "source": source,
                "reason": "rename_asset failed"}
    removed = remove_empty_folders(destination)
    return {"flattened": True, "source": source, "target": target,
            "removedFolders": [path.replace(os.sep, "/") for path in removed]}


def mesh_extent(asset_path):
    """Largest axis extents of an imported static mesh in Unreal centimetres."""
    if not asset_path:
        return None
    mesh = unreal.EditorAssetLibrary.load_asset(asset_path)
    if not isinstance(mesh, unreal.StaticMesh):
        return None
    box = mesh.get_bounding_box()
    return [round(box.max.x - box.min.x, 3),
            round(box.max.y - box.min.y, 3),
            round(box.max.z - box.min.z, 3)]


def import_mesh(source, destination, chained_lods=True, import_materials=False):
    """Import one FBX/GLB/glTF file into `destination`.

    Returns the imported object paths, the final mesh path, the glTF
    flattening result and the imported extent. The extent is what proves the
    unit conversion: a 1 m glTF triangle must arrive 100 uu wide.
    """
    fmt = pipeline.source_format(source)
    if fmt is None:
        raise ValueError(f"unsupported mesh source: {source}")
    stem = os.path.splitext(os.path.basename(pipeline.normalize_path(source)))[0]

    task = unreal.AssetImportTask()
    task.filename = source
    task.destination_path = destination
    task.automated = True
    task.save = True
    task.replace_existing = True
    if fmt == "fbx":
        task.options = fbx_options(chained_lods, import_materials)
    else:
        # Interchange picks the glTF translator from the extension; destination_name
        # names the mesh inside the scene import.
        task.destination_name = stem

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = [str(path) for path in task.imported_object_paths]

    flatten = flatten_gltf(imported, destination, stem) if fmt == "gltf" else None
    asset = (flatten or {}).get("target")
    if asset is None:
        asset = next((path.split(".")[0] for path in imported), None)
    extent = mesh_extent(asset) if fmt == "gltf" else None

    return {
        "format": fmt,
        "importScale": pipeline.IMPORT_SCALE[fmt],
        "objects": imported,
        "asset": asset,
        "flatten": flatten,
        "extentCm": extent,
        "warnings": pipeline.scale_warnings(fmt, extent or []),
    }
