"""Headless Unreal import for the Blender and Meshy export tree.

Run with:
  UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="Tools/import_assets.py"

Imports every FBX, GLB and glTF below Art/Export into /Game/Art/<Group>/<Kit>,
flattens the folder Interchange creates for a glTF scene import, records the
imported size so a missing metre -> centimetre conversion is visible, and
creates the unlit colour material the blockout renderer expects.

Flags:
  -ws2dryrun          list the sources and write the report, import nothing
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

PROJECT = unreal.Paths.project_dir()
PROJECT = os.path.abspath(os.path.join(PROJECT, "..")) if PROJECT.endswith("Binaries/") else os.path.abspath(PROJECT)
EXPORT_ROOT = os.path.join(PROJECT, "Art", "Export")
REPORT = os.path.join(PROJECT, "Saved", "WS2", "import_report.json")

# Meshes whose authored parts are tinted separately at runtime. The bulk
# importer drops FBX materials by design, which collapses these into a single
# slot, so they have to opt in or the extra parts lose their colour.
MULTI_SLOT_MESHES = {"SM_SentinelShell"}

report = {"imported": [], "failed": [], "warnings": [], "material": None,
          "dryRun": False, "filter": None, "planned": [], "skipped": 0}


def log(message):
    unreal.log(f"[WS2 import] {message}")


def command_line():
    try:
        return unreal.SystemLibrary.get_command_line()
    except Exception:  # noqa: BLE001 - fall back to the script arguments
        return " ".join(sys.argv)


def option_value(prefix):
    for token in command_line().split():
        if token.lower().startswith(prefix):
            return token.split("=", 1)[1] if "=" in token else ""
    return None


DRY_RUN = "-ws2dryrun" in command_line().lower()
FILTER = option_value("-ws2import=")


def enable_instanced_usage(material):
    """Crowd rendering is instanced; without this flag UE swaps in the default material."""
    if material is None:
        return False
    try:
        material.set_editor_property("used_with_instanced_static_meshes", True)
    except Exception as error:  # noqa: BLE001
        log(f"instanced usage flag error: {error}")
        return False
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    return True


def ensure_material():
    path = "/Game/Art/M_WS2Color"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.EditorAssetLibrary.load_asset(path)
        # Leave an already configured material untouched: a needless save would
        # rewrite the tracked .uasset on every import run.
        if material is not None and material.get_editor_property("used_with_instanced_static_meshes"):
            report["material"] = path
            log(f"material ok: {path}")
            return
        if enable_instanced_usage(material):
            log(f"material exists: {path} (instanced usage flag set)")
        report["material"] = path
        return

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset("M_WS2Color", "/Game/Art", unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        report["failed"].append("material")
        log("material creation failed")
        return

    try:
        expression = unreal.MaterialEditingLibrary.create_material_expression(
            material, unreal.MaterialExpressionVectorParameter, -520, 0)
        expression.set_editor_property("parameter_name", "Color")
        expression.set_editor_property("default_value", unreal.LinearColor(0.8, 0.8, 0.8, 1.0))
        unreal.MaterialEditingLibrary.connect_material_property(
            expression, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        enable_instanced_usage(material)
        unreal.MaterialEditingLibrary.recompile_material(material)
        unreal.EditorAssetLibrary.save_asset(path)
        report["material"] = path
        log(f"material created: {path}")
    except Exception as error:  # noqa: BLE001 - surface the reason, never hide it
        report["failed"].append(f"material: {error}")
        log(f"material setup error: {error}")


def write_report():
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
    log(f"done: {len(report['imported'])} imported, {len(report['failed'])} failed, "
        f"{len(report['warnings'])} warnings -> {REPORT}")


def main():
    report["dryRun"] = DRY_RUN
    report["filter"] = FILTER
    if not DRY_RUN:
        ensure_material()

    if not os.path.isdir(EXPORT_ROOT):
        log(f"no export tree at {EXPORT_ROOT}")
        write_report()
        return

    needle = (FILTER or "").lower()
    for entry in pipeline.iter_importable(EXPORT_ROOT):
        if needle and needle not in entry["relative"].lower():
            report["skipped"] += 1
            continue
        for warning in entry["warnings"]:
            report["warnings"].append(f"{entry['relative']}: {warning}")

        record = {
            "source": entry["relative"],
            "destination": entry["destination"],
            "format": entry["format"],
            "importScale": entry["importScale"],
            "assetName": entry["assetName"],
            "lodLevel": entry["lodLevel"],
        }
        if DRY_RUN:
            report["planned"].append(record)
            log(f"would import {entry['relative']} ({entry['format']}) -> {entry['destination']}")
            continue

        try:
            result = ue_import.import_mesh(
                entry["source"], entry["destination"],
                import_materials=entry["assetName"] in MULTI_SLOT_MESHES)
        except Exception as error:  # noqa: BLE001 - surface the reason, never hide it
            report["failed"].append(f"{entry['relative']}: {error}")
            log(f"FAILED {entry['relative']}: {error}")
            continue

        record.update(result)
        report["imported"].append(record)
        for warning in result["warnings"]:
            report["warnings"].append(f"{entry['relative']}: {warning}")
            log(f"WARNING {entry['relative']}: {warning}")
        log(f"imported {entry['relative']} ({entry['format']}) -> {result['asset']}")
        if result["flatten"] and not result["flatten"]["flattened"]:
            log(f"kept Interchange layout for {entry['relative']}: {result['flatten']['reason']}")

    write_report()


main()
