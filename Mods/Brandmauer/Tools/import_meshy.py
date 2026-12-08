"""Import the Meshy batch into /Game/Art/Brandmauer/<slug>.

Run inside the editor (it needs `unreal`):

    UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="Mods/Brandmauer/Tools/import_meshy.py"

The Meshy GLBs are scene exports, so Interchange puts the mesh one folder deep;
this script renames it to <slug> and removes the empty shell, exactly like
Tools/ue_import.py does for the shipping art. Every imported mesh gets a
reported extent so a metre/centimetre mix-up is visible.
"""
import json
import os
import sys

import unreal

PROJECT = os.path.abspath(unreal.Paths.project_dir())
MESHY = os.path.join(PROJECT, "Mods", "Brandmauer", "Assets", "Meshy")
DEST = "/Game/Art/Brandmauer"
SOURCES = os.path.join(MESHY, "sources.json")
REPORT = os.path.join(PROJECT, "Mods", "Brandmauer", "Assets", "Meshy", "import_report.json")


def log(message):
    unreal.log("[Brandmauer import] " + message)


def content_dir_for(asset_path):
    relative = asset_path[len("/Game/"):]
    return os.path.join(unreal.Paths.project_content_dir(), relative.replace("/", os.sep))


def flatten_scene(destination, stem):
    """Interchange glTF import leaves <dest>/<stem>/StaticMeshes/<mesh>."""
    shell = os.path.join(content_dir_for(destination), stem)
    if not os.path.isdir(shell):
        return None
    meshes = []
    for current, _dirs, files in os.walk(shell):
        for name in files:
            if name.endswith(".uasset"):
                meshes.append(os.path.join(current, name))
    if not meshes:
        return None
    wanted = os.path.join(destination, stem)
    source_asset = meshes[0]
    source_game = "/Game/" + os.path.relpath(source_asset, unreal.Paths.project_content_dir()).replace(os.sep, "/")
    source_game = source_game[: -len(".uasset")]
    if source_game == wanted:
        return wanted
    if unreal.EditorAssetLibrary.does_asset_exist(wanted):
        unreal.EditorAssetLibrary.delete_asset(wanted)
    if unreal.EditorAssetLibrary.rename_asset(source_game, wanted):
        log("renamed %s -> %s" % (source_game, wanted))
    else:
        log("rename failed for %s" % source_game)
        wanted = source_game
    for current, dirs, files in os.walk(shell, topdown=False):
        if current != shell and not os.listdir(current):
            os.rmdir(current)
    if os.path.isdir(shell) and not os.listdir(shell):
        os.rmdir(shell)
    return wanted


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


def main():
    data = json.load(open(SOURCES, encoding="utf-8"))
    report = {"imported": [], "failed": [], "destination": DEST}
    tasks = unreal.AssetToolsHelpers.get_asset_tools()
    for slug, entry in sorted(data["assets"].items()):
        source = os.path.join(MESHY, slug + ".glb")
        if not os.path.isfile(source):
            report["failed"].append({"slug": slug, "reason": "no glb"})
            continue
        task = unreal.AssetImportTask()
        task.filename = source
        task.destination_path = DEST
        task.destination_name = slug
        task.automated = True
        task.save = True
        task.replace_existing = True
        tasks.import_asset_tasks([task])
        imported = [str(p) for p in task.imported_object_paths]
        asset = flatten_scene(DEST, slug) or (imported[0].split(".")[0] if imported else None)
        if not asset:
            report["failed"].append({"slug": slug, "reason": "no imported object", "objects": imported})
            continue
        record = {"slug": slug, "asset": asset, "objects": imported, "extentCm": mesh_extent(asset),
                  "bytes": os.path.getsize(source), "task_id": entry.get("task_id")}
        report["imported"].append(record)
        log("imported %s -> %s extent=%s" % (slug, asset, record["extentCm"]))
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, ensure_ascii=False)
    log("done: %d imported, %d failed" % (len(report["imported"]), len(report["failed"])))


main()
