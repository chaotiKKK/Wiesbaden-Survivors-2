"""Import only the generated *_LOD*.fbx / *_LOD*.glb files into the matching UE folders.

UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="Tools/import_lods.py"

Flags:
  -ws2import=<text>   only import sources whose Art/Export path contains <text>
"""
import json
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
import ue_import  # noqa: E402

PROJECT = os.path.abspath(unreal.Paths.project_dir())
EXPORT_ROOT = os.path.join(PROJECT, "Art", "Export")
report = {"imported": [], "failed": []}


def log(message):
    unreal.log(f"[WS2 lods] {message}")


def main():
    filter_text = None
    try:
        for token in unreal.SystemLibrary.get_command_line().split():
            if token.lower().startswith("-ws2import="):
                filter_text = token.split("=", 1)[1].lower()
    except Exception:  # noqa: BLE001 - the filter is optional
        filter_text = None

    for entry in pipeline.iter_importable(EXPORT_ROOT, lod_only=True):
        if filter_text and filter_text not in entry["relative"].lower():
            continue
        try:
            result = ue_import.import_mesh(entry["source"], entry["destination"], chained_lods=False)
            report["imported"].append({
                "source": entry["relative"],
                "destination": entry["destination"],
                "format": entry["format"],
                "objects": result["objects"],
                "asset": result["asset"],
            })
            log(f"imported {entry['relative']} ({entry['format']}) -> {entry['destination']}")
        except Exception as error:  # noqa: BLE001
            report["failed"].append(f"{entry['relative']}: {error}")
            log(f"FAILED {entry['relative']}: {error}")

    output = os.path.join(PROJECT, "Saved", "WS2", "lod_import_report.json")
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
    log(f"done: {len(report['imported'])} imported, {len(report['failed'])} failed -> {output}")


main()
