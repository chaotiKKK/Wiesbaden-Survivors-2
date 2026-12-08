"""Create the three Interchange material packages the Brandmauer meshes reference.

The glTF import wrote material slots for the enemy skins pointing at
``/Game/Art/Brandmauer/<slug>/Materials/<slug>_material_0`` but never created
those packages. Resaving the meshes with a different material did not drop the
import, so the reliable repair is to materialise the referenced packages as
flat-colour materials. They are duplicates of the mod's M_WS2Color, so the
skins keep their runtime MID tint and the load warnings disappear.
"""

from __future__ import annotations

import json
from pathlib import Path

import unreal

SOURCE = "/Game/Art/M_WS2Color"
SLUGS = ("splitter_runner", "shield_automaton", "light_core")
REPORT = Path(unreal.Paths.convert_relative_path_to_full(
    unreal.Paths.project_dir())) / "Build/create_brandmauer_interchange_materials.json"


def main() -> int:
    report = {"source": SOURCE, "created": [], "existing": [], "failed": []}
    for slug in SLUGS:
        destination = f"/Game/Art/Brandmauer/{slug}/Materials/{slug}_material_0"
        if unreal.EditorAssetLibrary.does_asset_exist(destination):
            report["existing"].append(destination)
            continue
        folder = destination.rsplit("/", 1)[0]
        unreal.EditorAssetLibrary.make_directory(folder)
        created = unreal.EditorAssetLibrary.duplicate_asset(SOURCE, destination)
        if not created:
            report["failed"].append(destination)
            continue
        unreal.EditorAssetLibrary.save_loaded_asset(created)
        report["created"].append(destination)

    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(f"BRANDMAUER INTERCHANGE MATERIALS created={len(report['created'])} "
          f"existing={len(report['existing'])} failed={len(report['failed'])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
