"""Prepare a Meshy weapon GLB so its barrel points +X for Unreal.

Blender imports the raw GLB, rotates the mesh 180 degrees around the up axis,
applies the transform and writes `SM_WS2Starter_<slug>.glb` next to the raw
download. Run with:

    blender --background --python Mods/Brandmauer/Tools/prepare_meshy_weapon.py -- brandmauer_ordnungsgewehr

The raw Meshy GLB/FBX stay untouched as provenance. Check the result with
`Mods/Brandmauer/Tools/check_weapon_orientation.py`.
"""
import math
import os
import sys

import bpy
from mathutils import Vector

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
MESHY = os.path.join(ROOT, "Mods", "Brandmauer", "Assets", "Meshy")
DEFAULT_SLUG = "brandmauer_ordnungsgewehr"


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    slug = args[0] if args else DEFAULT_SLUG
    raw = os.path.join(MESHY, slug + ".glb")
    out = os.path.join(MESHY, "SM_WS2Starter_%s.glb" % slug)
    if not os.path.isfile(raw):
        raise SystemExit("missing raw Meshy GLB: %s" % raw)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=raw)
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if not meshes:
        raise SystemExit("no mesh in %s" % raw)
    for obj in meshes:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.rotation_mode = "XYZ"
    obj.rotation_euler[2] += math.pi
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    bpy.context.view_layer.update()

    corners = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    mins = Vector((min(v.x for v in corners), min(v.y for v in corners), min(v.z for v in corners)))
    maxs = Vector((max(v.x for v in corners), max(v.y for v in corners), max(v.z for v in corners)))
    size = maxs - mins

    for other in bpy.context.scene.objects:
        other.select_set(other == obj)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(filepath=out, export_format="GLB", use_selection=True, export_apply=True)
    print("PREPARED %s size_m=(%.4f, %.4f, %.4f) bytes=%d" % (
        out, size.x, size.y, size.z, os.path.getsize(out)))


main()
