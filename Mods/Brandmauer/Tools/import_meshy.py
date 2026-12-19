"""Import the Meshy batch into /Game/Art/Brandmauer/<slug>.

Run inside the editor (it needs `unreal`):

    UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="Mods/Brandmauer/Tools/import_meshy.py"

The Meshy GLBs are scene exports, so Interchange puts the mesh one folder deep;
this script renames it to <slug> and removes the empty shell, exactly like
Tools/ue_import.py does for the shipping art. Every imported mesh gets a
reported extent so a metre/centimetre mix-up is visible. Weapon assets are
skipped here and imported by `import_weapon.py` into /Game/Art/Weapons/Starter.

For an isolated test run without touching existing content, set
`WS2_MESHY_DEST` to a temporary `/Game/...` target and `WS2_MESHY_SOURCES`
and `WS2_MESHY_REPORT` to temporary files before running this script. Set
`WS2_MESHY_FORCE_FS_FALLBACK=1` to force the filesystem scan branch in
`flatten_scene()` as a test.
"""
import json
import os

import unreal

PROJECT = os.path.abspath(unreal.Paths.project_dir())
MESHY = os.path.join(PROJECT, "Mods", "Brandmauer", "Assets", "Meshy")
DEST = os.environ.get("WS2_MESHY_DEST", "/Game/Art/Brandmauer")
SOURCES = os.environ.get("WS2_MESHY_SOURCES", os.path.join(MESHY, "sources.json"))
REPORT = os.environ.get("WS2_MESHY_REPORT", os.path.join(MESHY, "import_report.json"))
# Test hook: force flatten_scene() through its filesystem scan branch.
FORCE_FS_FALLBACK = os.environ.get("WS2_MESHY_FORCE_FS_FALLBACK") == "1"


def log(message):
    unreal.log("[Brandmauer import] " + message)


def content_dir_for(asset_path):
    relative = asset_path[len("/Game/"):]
    return os.path.join(unreal.Paths.project_content_dir(), relative.replace("/", os.sep))


def remove_empty_dirs(root):
    if not os.path.isdir(root):
        return
    for current, _dirs, _files in os.walk(root, topdown=False):
        if not os.listdir(current):
            os.rmdir(current)


def _rename_asset(source_game, target, shell):
    if unreal.EditorAssetLibrary.does_asset_exist(target):
        unreal.EditorAssetLibrary.delete_asset(target)
    if unreal.EditorAssetLibrary.rename_asset(source_game, target):
        log("renamed %s -> %s" % (source_game, target))
    else:
        log("rename failed for %s" % source_game)
        target = source_game
    remove_empty_dirs(shell)
    return target


def flatten_scene(destination, stem, imported=None, source_stem=None):
    """Interchange glTF import leaves <dest>/<source>/StaticMeshes/<mesh>."""
    target = "%s/%s" % (destination, stem)
    shell = content_dir_for("%s/%s" % (destination, source_stem or stem))
    if imported:
        if any(path.split(".")[0] == target for path in imported):
            return target
        meshes = [path for path in imported if "/StaticMeshes/" in path]
        if len(meshes) == 1:
            return _rename_asset(meshes[0].split(".")[0], target, shell)
    if not os.path.isdir(shell):
        return None
    meshes = []
    for current, _dirs, files in os.walk(shell):
        if os.path.basename(current) != "StaticMeshes":
            continue
        for name in files:
            if name.endswith(".uasset"):
                meshes.append(os.path.join(current, name))
    if not meshes:
        return None
    source_asset = meshes[0]
    source_game = "/Game/" + os.path.relpath(source_asset, unreal.Paths.project_content_dir()).replace(os.sep, "/")
    source_game = source_game[: -len(".uasset")]
    if source_game == target:
        return target
    log("filesystem fallback: found %s" % source_game)
    return _rename_asset(source_game, target, shell)


def mesh_extent(asset_path):
    mesh = unreal.EditorAssetLibrary.load_asset(asset_path)
    if not mesh:
        return None
    try:
        bounds = mesh.get_bounds()
        extent = bounds.box_extent
        return [round(extent.x * 2, 2), round(extent.y * 2, 2), round(extent.z * 2, 2)]
    except Exception as exc:  # noqa: BLE001 - report, never fail the batch
        log("extent unavailable for %s: %s" % (asset_path, exc))
        return None


def import_glb(slug, source, destination, stem=None, entry=None):
    """Import one GLB, flatten it and return (record, error)."""
    stem = stem or slug
    task = unreal.AssetImportTask()
    task.filename = source
    task.destination_path = destination
    task.destination_name = stem
    task.automated = True
    task.save = True
    task.replace_existing = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if FORCE_FS_FALLBACK:
        imported = []
    else:
        imported = [str(path) for path in task.imported_object_paths]
    source_stem = os.path.splitext(os.path.basename(source))[0]
    asset = flatten_scene(destination, stem, imported, source_stem=source_stem) or (
        imported[0].split(".")[0] if imported else None)
    if not asset:
        return None, {"slug": slug, "reason": "no imported object", "objects": imported}
    record = {
        "slug": slug,
        "asset": asset,
        "objects": imported,
        "extentCm": mesh_extent(asset),
        "bytes": os.path.getsize(source),
        "task_id": (entry or {}).get("task_id"),
    }
    return record, None


def write_report(path, report):
    folder = os.path.dirname(path)
    if folder:
        os.makedirs(folder, exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, ensure_ascii=False)


def main():
    if not DEST.startswith("/Game/"):
        raise RuntimeError("WS2_MESHY_DEST must be a /Game/ path: %s" % DEST)
    with open(SOURCES, encoding="utf-8") as handle:
        data = json.load(handle)
    report = {"imported": [], "failed": [], "destination": DEST}
    for slug, entry in sorted(data["assets"].items()):
        if entry.get("category") == "weapon":
            log("skip weapon %s (use import_weapon.py)" % slug)
            continue
        source = os.path.join(MESHY, slug + ".glb")
        if not os.path.isfile(source):
            report["failed"].append({"slug": slug, "reason": "no glb"})
            continue
        record, error = import_glb(slug, source, DEST, entry=entry)
        if error:
            report["failed"].append(error)
            continue
        report["imported"].append(record)
        log("imported %s -> %s extent=%s" % (slug, record["asset"], record["extentCm"]))
    write_report(REPORT, report)
    log("done: %d imported, %d failed" % (len(report["imported"]), len(report["failed"])))


if __name__ == "__main__":
    main()
