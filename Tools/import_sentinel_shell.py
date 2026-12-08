"""Import SM_SentinelShell.fbx with its three authored material slots intact.

The runtime tints one MID per slot, so the slot count is part of the asset
contract:

    0  hull    armour plates
    1  trim    lens housing and vents
    2  lens    amber centre eye

The shared importer in `Tools/ue_import.py` drops FBX materials by default;
this script asks it to keep them and then verifies the result. Run headless:

    UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -run=pythonscript \
        -script="Tools/import_sentinel_shell.py" -unattended -nop4 -nosplash -nullrhi
"""

import json
import os
import sys

import unreal as ue

try:
    SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
except NameError:  # -run=pythonscript does not always define __file__
    SCRIPT_DIR = os.path.join(os.path.abspath(ue.Paths.project_dir()), "Tools")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ue_import  # noqa: E402

ROOT = os.path.abspath(ue.Paths.project_dir())
NAME = "SM_SentinelShell"
DESTINATION = "/Game/Art/Enemies"
SOURCE = os.path.join(ROOT, "Art", "Export", "Enemies", f"{NAME}.fbx")
REPORT = os.path.join(ROOT, "Saved", "WS2", "sentinel_hull.json")
EXPECTED_SLOTS = 3

if not os.path.isfile(SOURCE):
    raise SystemExit(f"missing source {SOURCE}")

task = ue.AssetImportTask()
task.filename = SOURCE
task.destination_path = DESTINATION
task.destination_name = NAME
task.automated = True
task.replace_existing = True
task.replace_existing_settings = True
task.save = True
options = ue_import.fbx_options(chained_lods=False, import_materials=True)
options.automated_import_should_detect_type = False
options.mesh_type_to_import = ue.FBXImportType.FBXIT_STATIC_MESH
data = options.static_mesh_import_data
data.force_front_x_axis = True
data.auto_generate_collision = False
data.build_nanite = False
task.options = options
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

mesh = ue.EditorAssetLibrary.load_asset(f"{DESTINATION}/{NAME}")
if not isinstance(mesh, ue.StaticMesh):
    raise SystemExit(f"import produced {mesh!r}, expected a StaticMesh")

slots = mesh.get_editor_property("static_materials")
flat = ue.EditorAssetLibrary.load_asset("/Game/Art/M_WS2Color.M_WS2Color")
if not isinstance(flat, ue.MaterialInterface):
    raise SystemExit("missing flat material /Game/Art/M_WS2Color")
for slot in slots:
    slot.set_editor_property("material_interface", flat)
mesh.set_editor_property("static_materials", slots)
mesh.modify()
ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)

reloaded = ue.EditorAssetLibrary.load_asset(f"{DESTINATION}/{NAME}")
final = reloaded.get_editor_property("static_materials")
bounds = reloaded.get_bounds()
report = {
    "mesh": reloaded.get_path_name(),
    "imported": [str(path) for path in task.imported_object_paths],
    "slots": len(final),
    "triangles": reloaded.get_num_triangles(0),
    "lods": reloaded.get_num_lods(),
    "extent": [round(bounds.box_extent.x, 2), round(bounds.box_extent.y, 2),
               round(bounds.box_extent.z, 2)],
    "slot_materials": [str(slot.get_editor_property("material_interface")) for slot in final],
}
os.makedirs(os.path.dirname(REPORT), exist_ok=True)
with open(REPORT, "w", encoding="utf-8") as handle:
    json.dump(report, handle, indent=1)

if report["slots"] != EXPECTED_SLOTS:
    raise SystemExit(f"expected {EXPECTED_SLOTS} slots, kept {report['slots']}")
ue.log(f"SENTINEL SHELL slots={report['slots']} tris={report['triangles']} "
       f"extent={report['extent']} report={REPORT}")
