"""Import the five Meshy fused-weapon GLBs into the project.

Runs inside UnrealEditor-Cmd with -run=pythonscript and this script as -script.
Set WS2_FUSED_IMPORT_REPORT to a fresh absolute JSON path outside the repository.
"""
import json
import os
import sys
from pathlib import Path

import unreal

try:
    SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
except NameError:
    SCRIPT_DIR = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Tools")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ue_import as uei  # noqa: E402

SOURCE_ROOT = Path("D:/WS2-Freebuff-Codex/Assets/Meshy/FusedWeapons")
DEST_ROOT = "/Game/Art/Weapons/Fused"

RECIPES = [
    ("dart_thermoschock", "Thermoschock-Darts", "ThermoschockDarts"),
    ("dart_glut", "Glutpfeile", "Glutpfeile"),
    ("dart_frost", "Frostpfeile", "Frostpfeile"),
    ("wasser_tesla", "Gewitterstrahl", "Gewitterstrahl"),
    ("schrot_frost", "Eisschrot", "Eisschrot"),
]

REPORT = os.environ.get("WS2_FUSED_IMPORT_REPORT", "C:/Users/HP/AppData/Local/Temp/fused_import_report.json")


def log(message):
    unreal.log(f"[WS2 fused import] {message}")


def main():
    report = {"imported": [], "failed": [], "meshes": {}}
    for recipe_id, folder, dest_name in RECIPES:
        source = SOURCE_ROOT / folder / "model.glb"
        destination = f"{DEST_ROOT}/{dest_name}"
        if not source.is_file():
            report["failed"].append(f"{recipe_id}: missing {source}")
            log(f"MISSING {source}")
            continue
        try:
            result = uei.import_mesh(str(source), destination, chained_lods=False, import_materials=True)
            mesh_path = result.get("asset")
            report["imported"].append(recipe_id)
            report["meshes"][recipe_id] = {
                "source": str(source),
                "destination": destination,
                "mesh": mesh_path,
                "extentCm": result.get("extentCm"),
                "warnings": result.get("warnings"),
            }
            log(f"OK {recipe_id} -> {mesh_path}")
        except Exception as error:  # noqa: BLE001
            report["failed"].append(f"{recipe_id}: {error}")
            log(f"FAIL {recipe_id}: {error}")

    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
    log(f"done: {len(report['imported'])} imported, {len(report['failed'])} failed -> {REPORT}")


if __name__ == "__main__":
    main()
