"""Bake the one-frame walk-pose Idle takes for Jasmin and Ulrike.

Run from the project root with Blender:

  "C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b \
    --python Tools/bake_character_idle.py

The defaults read and write `Art/Export/Invasion/Meshy`. Use `--output-dir`
after `--` to write to a temporary folder when checking the script without
touching the committed FBX files.
"""
import argparse
import hashlib
import os
import sys

import bpy

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_DIR = os.path.join(ROOT, "Art", "Export", "Invasion", "Meshy")

parser = argparse.ArgumentParser()
parser.add_argument("--source-dir", default=DEFAULT_DIR)
parser.add_argument("--output-dir", default=DEFAULT_DIR)
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
args = parser.parse_args(argv)


def digest(path):
    with open(path, "rb") as handle:
        return hashlib.sha256(handle.read()).hexdigest()


for name in ("Jasmin", "Ulrike"):
    source = os.path.join(args.source_dir, f"{name}_Candidate_v2.fbx")
    target = os.path.join(args.output_dir, f"{name}_Idle_v3.fbx")
    if not os.path.isfile(source):
        raise SystemExit(f"missing source FBX: {source}")
    os.makedirs(args.output_dir, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=source)
    arm = next(obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE")
    walk = next(action for action in bpy.data.actions if action.name.endswith("|Walk"))
    old_idle = next(action for action in bpy.data.actions if action.name.endswith("|Idle"))
    arm.animation_data.action = walk
    if arm.animation_data.action_slot is None and walk.slots:
        arm.animation_data.action_slot = walk.slots[0]
    bpy.context.scene.frame_start = 1
    bpy.context.scene.frame_end = 1
    bpy.context.scene.frame_set(1)
    bpy.context.view_layer.update()
    bpy.ops.nla.bake(frame_start=1, frame_end=1, only_selected=False, visual_keying=True,
                     clear_constraints=False, use_current_action=False, bake_types={"POSE"})
    baked = arm.animation_data.action
    baked.name = "Idle"
    bpy.data.actions.remove(old_idle)
    for action in list(bpy.data.actions):
        if action != baked:
            bpy.data.actions.remove(action)
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(
        filepath=target, use_selection=True, object_types={"ARMATURE"},
        add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False, bake_anim_simplify_factor=0.0,
        apply_scale_options="FBX_SCALE_ALL")
    print("IDLE_BAKE", name, target, "bones", len(arm.data.bones),
          "frames", tuple(round(v, 2) for v in baked.frame_range),
          "sha256", digest(target))
