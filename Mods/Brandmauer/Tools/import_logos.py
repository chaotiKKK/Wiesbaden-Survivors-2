"""Import the six cleared party logos as UI textures.

    UnrealEditor-Cmd.exe <project> -run=pythonscript -script="...import_logos.py"

The files are the checked originals supplied by the client; they are copied into
Mods/Brandmauer/Assets/Logos and imported unchanged, so the original colours are
kept. BSW is white and CDU is a dark wordmark, so the title screen puts them on
plates with enough contrast (this script only imports, it does not recolour).
"""
import json
import os

import unreal

ROOT = os.path.abspath(unreal.Paths.project_dir())
SOURCE = os.path.join(ROOT, "Mods", "Brandmauer", "Assets", "Logos")
DEST = "/Game/Art/Brandmauer/Logos"
NAMES = ["AfD", "CDU", "BSW", "SPD", "Gruene", "DieLinke"]
REPORT = os.path.join(ROOT, "Mods", "Brandmauer", "Assets", "Logos", "import_report.json")


def log(message):
    unreal.log("[Brandmauer logos] " + message)


def main():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    report = {"imported": [], "failed": []}
    for name in NAMES:
        source = os.path.join(SOURCE, name + ".png")
        if not os.path.isfile(source):
            report["failed"].append({"name": name, "reason": "missing png"})
            continue
        task = unreal.AssetImportTask()
        task.filename = source
        task.destination_path = DEST
        task.destination_name = "T_" + name
        task.automated = True
        task.save = True
        task.replace_existing = True
        tools.import_asset_tasks([task])
        asset_path = DEST + "/T_" + name
        texture = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not texture:
            report["failed"].append({"name": name, "reason": "not imported", "objects": list(task.imported_object_paths)})
            continue
        try:
            texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            unreal.EditorAssetLibrary.save_loaded_asset(texture)
        except Exception as exc:  # noqa: BLE001 - report but keep the import
            log("settings failed for %s: %s" % (name, exc))
        report["imported"].append({"name": name, "asset": asset_path,
                                   "width": texture.blueprint_get_size_x() if hasattr(texture, "blueprint_get_size_x") else None})
        log("imported %s -> %s" % (name, asset_path))
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, ensure_ascii=False)
    log("done %d imported, %d failed" % (len(report["imported"]), len(report["failed"])))


main()
