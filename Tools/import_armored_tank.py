"""Import and verify only the new WS2 tank mesh and its VAT atlas in UE 5.8.

Run in UnrealEditor-Cmd with -run=pythonscript and this script as -script.
Set WS2_TANK_IMPORT_REPORT to a fresh absolute JSON path outside the repository.
The default inputs are the tracked FBX and VAT PNG/metadata in Art/.
WS2_TANK_VERIFY_ONLY=1 verifies saved assets without writing asset packages.
Override the input directory with WS2_TANK_VAT_INPUT or individual paths with
WS2_TANK_FBX, WS2_TANK_VAT_PNG and WS2_TANK_VAT_META.
"""

import hashlib
import json
import math
import os
from pathlib import Path
import struct
import sys

import unreal


ASSET = "SM_TankArmored"
MESH = f"/Game/Art/Enemies/Slice/{ASSET}"
ATLAS = f"/Game/Art/VAT/{ASSET}_VAT"
PROTECTED = (
    "Content/Art/Enemies/Slice/SM_Tank.uasset",
    "Content/Art/VAT/SM_Tank_VAT.uasset",
    "Content/Art/M_WS2VAT.uasset",
)
POSITION_TOLERANCE_CM = 0.08


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def absolute(path):
    resolved = Path(path)
    require(resolved.is_absolute(), f"Expected absolute path: {path}")
    return resolved.resolve()


def digest(path):
    with path.open("rb") as data:
        return hashlib.file_digest(data, "sha256").hexdigest()


def read_sources(fbx, png, meta, asset=ASSET):
    require(fbx.name == f"{asset}.fbx" and png.name == f"{asset}_VAT.png",
            "Unexpected FBX or atlas basename")
    require(fbx.is_file() and fbx.stat().st_size > 1024, f"Missing or short FBX: {fbx}")
    data = json.loads(meta.read_text(encoding="utf-8-sig"))
    require(data["asset"] == asset, "Metadata belongs to a different asset")
    require(digest(fbx) == data["fbxSha256"] and digest(png) == data["atlasSha256"],
            "FBX or PNG does not match the Blender bake metadata")
    width = data["atlasWidth"]
    frames = data["frames"]
    fps = data["fps"]
    vertices = data["unrealBaseVerticesCm"]
    counts = data["vertexCounts"]
    require(type(width) is int and 8 <= width <= 1024 and type(frames) is int and 2 <= frames <= 256,
            f"Invalid atlas dimensions: {width}x{frames}")
    require(isinstance(fps, (int, float)) and math.isfinite(fps) and 1 <= fps <= 120, "Invalid FPS")
    require(len(counts) >= 1 and counts[0] == len(vertices) and 8 <= len(vertices) <= width,
            "Metadata vertex count does not fit the atlas")
    for position in (*vertices, data["extentUnits"]):
        require(len(position) == 3 and all(math.isfinite(value) for value in position), "Invalid coordinates in VAT data")
    require(all(0 < value <= 1000 for value in data["extentUnits"]), "Invalid Unreal displacement extent")
    require(str(data["rowOrder"]).lower().startswith("top"), "The first animation frame must be the top PNG row")

    with png.open("rb") as stream:
        header = stream.read(33)
    require(len(header) == 33 and header[:16] == b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR", "Invalid PNG header")
    png_width, png_height, depth, channels = struct.unpack(">IIBB", header[16:26])
    require((png_width, png_height) == (width, frames) and depth == 8 and channels in (2, 6),
            f"Atlas source must be {width}x{frames} RGB(A)8, got {png_width}x{png_height} depth={depth} type={channels}")
    return data


def import_target(source, package, options=None, *, replace_existing=False):
    folder, name = package.rsplit("/", 1)
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = folder
    task.destination_name = name
    task.automated = True
    task.replace_existing = replace_existing
    task.save = False
    if options is not None:
        task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = [str(path) for path in task.imported_object_paths]
    require(imported == [f"{package}.{name}"], f"Unexpected import destinations: {imported}")
    return unreal.load_asset(imported[0])


def texture_settings():
    return {
        "srgb": False,
        "compression_settings": unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
        "filter": unreal.TextureFilter.TF_NEAREST,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        "address_x": unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }


def verify_texture(texture, data, settings):
    require(isinstance(texture, unreal.Texture2D), "Atlas is not a Texture2D")
    actual = [texture.blueprint_get_size_x(), texture.blueprint_get_size_y()]
    require(actual == [data["atlasWidth"], data["frames"]], f"Imported atlas dimensions mismatch: {actual}")
    results = {}
    for name, expected in settings.items():
        actual_value = texture.get_editor_property(name)
        require(actual_value == expected, f"Atlas {name} mismatch: {actual_value} != {expected}")
        results[name] = actual_value if isinstance(actual_value, bool) else str(actual_value)
    return {"asset": texture.get_path_name(), "width": actual[0], "height": actual[1], "settings": results}


def export_render_mesh(mesh, obj):
    task = unreal.AssetExportTask()
    task.object = mesh
    task.filename = str(obj)
    task.automated = True
    task.prompt = False
    task.replace_identical = False
    task.exporter = unreal.StaticMeshExporterOBJ()
    require(unreal.Exporter.run_asset_export_task(task) and obj.is_file(), "UE render LOD0 OBJ export failed")


def verify_render_obj(obj, data, triangles):
    positions = []
    texcoords = []
    faces = []
    for line in obj.read_text(encoding="utf-8-sig").splitlines():
        fields = line.split()
        if fields and fields[0] == "v":
            # UE OBJ exporter emits X,Z,Y without a sign change, in centimetres.
            x, z, y = map(float, fields[1:4])
            positions.append((x, y, z))
        elif fields and fields[0] == "vt":
            texcoords.append(float(fields[1]))
        elif fields and fields[0] == "f":
            faces.append(fields[1:])
    require(len(faces) == triangles and len(positions) == len(texcoords) == triangles * 3,
            "Unexpected UE render LOD0 vertex/UV counts")
    expected = data["unrealBaseVerticesCm"]
    width = data["atlasWidth"]
    seen = set()
    max_position_error = 0.0
    max_center_error = 0.0
    for face in faces:
        require(len(face) == 3, "Non-triangle in UE render LOD0 export")
        for corner in face:
            vertex, uv, *_ = corner.split("/")
            vi, ui = int(vertex) - 1, int(uv) - 1
            require(0 <= vi < len(positions) and 0 <= ui < len(texcoords), "Invalid render OBJ indices")
            coord = texcoords[ui] * width
            column = math.floor(coord)
            center_error = abs(coord - column - 0.5)
            require(0 <= column < len(expected) and center_error <= 0.26,
                    f"LOD0 UV0 U misses the centre of its atlas column: u={texcoords[ui]:.6f}")
            error = math.dist(positions[vi], expected[column])
            require(error <= POSITION_TOLERANCE_CM,
                    f"Render vertex at atlas column {column} misplaced by {error:.4f} cm: "
                    f"got {positions[vi]}, expected {expected[column]}")
            seen.add(column)
            max_position_error = max(max_position_error, error)
            max_center_error = max(max_center_error, center_error)
    require(seen == set(range(len(expected))), f"Only {len(seen)}/{len(expected)} atlas columns reached LOD0")
    return {"method": "UE 5.8 OBJ render-buffer UV0, verified per face corner", "corners": triangles * 3,
            "atlasColumns": len(seen), "maxCenterErrorTexels": max_center_error, "maxPositionErrorCm": max_position_error}


def verify_mesh(mesh, data, obj, max_triangles=3000):
    require(isinstance(mesh, unreal.StaticMesh), "Enemy asset is not a StaticMesh")
    require(mesh.get_num_lods() == 1, "The atlas only addresses the authored LOD0")
    triangles = mesh.get_num_triangles(0)
    require(0 < triangles <= max_triangles, f"Enemy triangle limit exceeded or missing mesh: {triangles}")
    bounds = mesh.get_bounding_box()
    actual = [[getattr(point, axis) for axis in "xyz"] for point in (bounds.min, bounds.max)]
    source = data["unrealBaseVerticesCm"]
    expected = [[extreme(p[i] for p in source) for i in range(3)] for extreme in (min, max)]
    require(all(math.dist(a, b) <= POSITION_TOLERANCE_CM for a, b in zip(actual, expected)),
            f"Unreal mesh bounds/pivot mismatch: actual={actual}, expected={expected}")
    require(abs(actual[0][2]) <= 1.0, f"Enemy pivot does not rest on ground: bounds min Z is {actual[0][2]} cm")
    export_render_mesh(mesh, obj)
    return {"asset": mesh.get_path_name(), "lodCount": 1, "triangles": triangles, "boundsCm": actual,
            "lookup": verify_render_obj(obj, data, triangles)}


def main():
    project = Path(unreal.Paths.project_dir()).resolve()
    shared_source = os.environ.get("WS2_TANK_VAT_INPUT")
    model_dir = absolute(shared_source) if shared_source else project / "Art/Export/Enemies/Slice"
    vat_dir = absolute(shared_source) if shared_source else project / "Art/Textures/VAT"
    report_path = absolute(os.environ["WS2_TANK_IMPORT_REPORT"])
    require(report_path.suffix.lower() == ".json", "Use a .json report path")
    require(not report_path.is_relative_to(project), "The report and proof OBJ must be outside the repository")
    obj_path = report_path.with_suffix(".obj")
    require(not report_path.exists() and not obj_path.exists(), "Choose a fresh report path for each invocation")
    report_path.parent.mkdir(parents=True, exist_ok=True)
    verify_only = os.environ.get("WS2_TANK_VERIFY_ONLY") == "1"
    report = {"asset": ASSET, "result": "FAIL", "mode": "verify" if verify_only else "import", "saved": []}
    try:
        source_fbx = absolute(os.environ.get("WS2_TANK_FBX", model_dir / f"{ASSET}.fbx"))
        source_png = absolute(os.environ.get("WS2_TANK_VAT_PNG", vat_dir / f"{ASSET}_VAT.png"))
        source_meta = absolute(os.environ.get("WS2_TANK_VAT_META", vat_dir / f"{ASSET}_VAT.json"))
        data = read_sources(source_fbx, source_png, source_meta)
        report["sources"] = {str(path): digest(path) for path in (source_fbx, source_png, source_meta)}
        report["animation"] = {key: data[key] for key in ("frames", "fps", "atlasWidth", "extentUnits", "rowOrder")}
        protected_before = {path: digest(project / path) for path in PROTECTED}
        properties = texture_settings()
        if verify_only:
            mesh = unreal.EditorAssetLibrary.load_asset(MESH)
            texture = unreal.EditorAssetLibrary.load_asset(ATLAS)
        else:
            files = [project / ("Content/" + package[6:] + ".uasset") for package in (MESH, ATLAS)]
            require(not any(path.exists() for path in files) and
                    not any(unreal.EditorAssetLibrary.does_asset_exist(package) for package in (MESH, ATLAS)),
                    "An armored target already exists. Use WS2_TANK_VERIFY_ONLY=1 to inspect it without overwriting")
            sys.path.insert(0, str(project / "Tools"))
            from ue_import import fbx_options

            options = fbx_options(chained_lods=False)
            options.lod_number = 1
            options.static_mesh_import_data.generate_lightmap_u_vs = False
            options.static_mesh_import_data.auto_generate_collision = False
            options.static_mesh_import_data.build_nanite = False
            mesh = import_target(source_fbx, MESH, options)
            texture = import_target(source_png, ATLAS)
            require(isinstance(texture, unreal.Texture2D), "Import did not produce a Texture2D")
            for name, value in properties.items():
                texture.set_editor_property(name, value)

        report["mesh"] = verify_mesh(mesh, data, obj_path)
        report["texture"] = verify_texture(texture, data, properties)
        if not verify_only:
            for asset in (mesh, texture):
                name = asset.get_path_name()
                require(unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False), f"Saving {name} failed")
                report["saved"].append(name)
        protected_after = {path: digest(project / path) for path in PROTECTED}
        require(protected_after == protected_before, "Existing tank/VAT or shared material bytes changed")
        report["unchanged"] = protected_after
        report["result"] = "PASS"
    except Exception as error:
        report["error"] = str(error)
        unreal.log_error(f"WS2_TANK_ASSETS_FAILED {error}")
        raise
    finally:
        report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"WS2_TANK_ASSETS_OK mode={report['mode']} report={report_path}")


if __name__ == "__main__":
    main()
