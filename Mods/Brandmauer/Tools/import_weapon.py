"""Import the Brandmauer weapon GLBs into /Game/Art/Weapons/Starter.

Run inside the editor:

    UnrealEditor-Cmd.exe <project>.uproject -run=pythonscript -script="Mods/Brandmauer/Tools/import_weapon.py"

Weapons use the prepared GLB from sources.json (oriented so the muzzle points
+X). The shared import helper from import_meshy.py flattens the scene to
`SM_WS2Starter_<slug>`. The imported Meshy material and texture are replaced by
the shared runtime tint material and removed from Content, so the starter asset
stays lean; the raw and prepared GLBs keep the texture for editor preview and
provenance.
"""
import json
import os
import sys

import unreal

PROJECT = os.path.abspath(unreal.Paths.project_dir())
TOOLS = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.path.join(
    PROJECT, "Mods", "Brandmauer", "Tools")
if TOOLS not in sys.path:
    sys.path.insert(0, TOOLS)
import import_meshy as meshy_import  # noqa: E402

MESHY = meshy_import.MESHY
SOURCES = meshy_import.SOURCES
REPORT = os.path.join(MESHY, "import_report_weapon.json")
DEST = "/Game/Art/Weapons/Starter"
TINT = "/Game/Art/M_WS2WeaponTint.M_WS2WeaponTint"


def strip_meshy_material(asset):
    """Use the shared tint material and delete the unused Meshy material/texture."""
    assets = unreal.EditorAssetLibrary
    mesh = assets.load_asset(asset)
    tint = assets.load_asset(TINT)
    if not isinstance(mesh, unreal.StaticMesh) or not tint:
        raise RuntimeError("missing mesh or tint material for %s" % asset)
    for index in range(len(mesh.get_editor_property("static_materials"))):
        mesh.set_material(index, tint)
    if mesh.get_material(0) != tint or not assets.save_loaded_asset(mesh):
        raise RuntimeError("could not save tinted mesh %s" % asset)
    shell = meshy_import.content_dir_for(asset)
    if os.path.isdir(shell) and not assets.delete_directory(shell):
        raise RuntimeError("could not delete %s" % shell)
    return tint.get_path_name()


def main():
    data = json.load(open(SOURCES, encoding="utf-8"))
    report = {"imported": [], "failed": [], "destination": DEST}
    for slug, entry in sorted(data["assets"].items()):
        if entry.get("category") != "weapon":
            continue
        prepared = entry.get("prepared") or os.path.join(
            "Mods", "Brandmauer", "Assets", "Meshy", slug + ".glb")
        source = os.path.abspath(prepared if os.path.isabs(prepared) else os.path.join(PROJECT, prepared))
        if not os.path.isfile(source):
            report["failed"].append({"slug": slug, "reason": "no prepared glb",
                                     "source": os.path.relpath(source, PROJECT).replace("\\", "/")})
            meshy_import.log("MISSING %s" % source)
            continue
        try:
            record, error = meshy_import.import_glb(
                slug, source, DEST, stem="SM_WS2Starter_" + slug, entry=entry)
            if error:
                report["failed"].append(error)
                meshy_import.log("FAIL %s: %s" % (slug, error.get("reason")))
                continue
            record.pop("objects", None)
            record["source"] = os.path.relpath(source, PROJECT).replace("\\", "/")
            record["material"] = strip_meshy_material(record["asset"])
            report["imported"].append(record)
            meshy_import.log("imported %s -> %s extent=%s" % (slug, record["asset"], record["extentCm"]))
        except Exception as error:  # noqa: BLE001 - report, never fail the batch
            report["failed"].append({"slug": slug, "reason": str(error)})
            meshy_import.log("FAIL %s: %s" % (slug, error))
    meshy_import.write_report(REPORT, report)
    meshy_import.log("weapon done: %d imported, %d failed" % (len(report["imported"]), len(report["failed"])))


if __name__ == "__main__":
    main()
