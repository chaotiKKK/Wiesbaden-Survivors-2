"""Repair the three missing Interchange material references on the Meshy meshes.

Interchange wrote material slots pointing at
``/Game/Art/Brandmauer/<slug>/Materials/<slug>_material_0`` for the enemy skins,
but those material packages were never imported, so every load logged a missing
dependent package. This script walks the Brandmauer static meshes, replaces only
slots whose material asset does not resolve with the mod's /Game/Art/M_WS2Color,
saves the mesh and writes a JSON report.
"""

from __future__ import annotations

import json
from pathlib import Path

import unreal

ROOT = "/Game/Art/Brandmauer"
FLAT_MATERIAL = "/Game/Art/M_WS2Color.M_WS2Color"
REPORT = Path(unreal.Paths.convert_relative_path_to_full(
    unreal.Paths.project_dir())) / "Build/fix_brandmauer_mesh_materials.json"


def main() -> int:
    flat = unreal.load_asset(FLAT_MATERIAL)
    if not flat:
        raise SystemExit(f"missing flat material {FLAT_MATERIAL}")

    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    assets = registry.get_assets_by_path(ROOT, recursive=True)
    report = {"material": FLAT_MATERIAL, "meshes": [], "fixed": [], "failed": []}
    for entry in assets:
        if str(entry.asset_class_path.asset_name) != "StaticMesh":
            continue
        mesh = entry.get_asset()
        if not mesh:
            report["failed"].append({"asset": str(entry.package_name), "error": "did not load"})
            continue
        path = mesh.get_path_name()
        report["meshes"].append(path)
        slots = mesh.get_editor_property("static_materials")
        fixed_slots = []
        for index, slot in enumerate(slots):
            material = slot.get_editor_property("material_interface")
            material_path = material.get_path_name() if material else ""
            if material_path and not material_path.startswith("/Engine/") and not unreal.load_asset(material_path):
                slot.set_editor_property("material_interface", flat)
                fixed_slots.append({"index": index, "was": material_path})
            elif not material_path:
                slot.set_editor_property("material_interface", flat)
                fixed_slots.append({"index": index, "was": "<none>"})
        if fixed_slots:
            mesh.set_editor_property("static_materials", slots)
            unreal.EditorAssetLibrary.save_loaded_asset(mesh)
            report["fixed"].append({"mesh": path, "slots": fixed_slots})

    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=2), encoding="utf-8")
    unreal.log(f"BRANDMAUER MATERIALS fixed={len(report['fixed'])} failed={len(report['failed'])}")
    print(f"BRANDMAUER MATERIALS fixed={len(report['fixed'])} failed={len(report['failed'])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
