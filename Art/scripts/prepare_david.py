"""Prepare David (static Meshy GLB) for the static hero slot: arms down, mobile triangles, 1024 texture."""

import argparse
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).parent))
import ws2_common as W

HERO = "David"
TARGET_TRIANGLES = 11800
TEXTURE_SIZE = 2048
CAST_HEIGHT = 1.70
# T-pose: arms lie along +/-X at shoulder height. Rotate them down around the
# shoulder joints and blend the sleeve tops into the jacket.
SHOULDER_X = 0.205
SHOULDER_Z = 1.405
ARM_ANGLE = math.radians(74.0)
BLEND_INNER = 0.165
BLEND_OUTER = 0.265


def triangles(mesh):
    mesh.data.calc_loop_triangles()
    return len(mesh.data.loop_triangles)


def lower_arms(obj):
    count = 0
    for vertex in obj.data.vertices:
        p = vertex.co
        if p.z < 1.15:
            continue
        side = 1.0 if p.x >= 0.0 else -1.0
        span = max(BLEND_OUTER - BLEND_INNER, 1e-6)
        t = min(1.0, max(0.0, (abs(p.x) - BLEND_INNER) / span))
        weight = t * t * (3.0 - 2.0 * t)
        if weight <= 0.0:
            continue
        pivot = Vector((side * SHOULDER_X, 0.0, SHOULDER_Z))
        rel = p - pivot
        angle = side * ARM_ANGLE * weight
        c, s = math.cos(angle), math.sin(angle)
        vertex.co = Vector((pivot.x + rel.x * c + rel.z * s, p.y, pivot.z - rel.x * s + rel.z * c))
        count += 1
    obj.data.update()
    return count


def export_base(material, folder):
    bsdf = next(node for node in material.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    socket = bsdf.inputs["Base Color"]
    image = None
    for link in socket.links:
        node = link.from_node
        if node.type == "TEX_IMAGE" and node.image:
            image = node.image
            break
    if image is None:
        raise ValueError("David GLB has no base color texture")
    if tuple(image.size) != (TEXTURE_SIZE, TEXTURE_SIZE):
        image.scale(TEXTURE_SIZE, TEXTURE_SIZE)
    path = folder / "T_Base.png"
    image.filepath_raw = str(path)
    image.file_format = "PNG"
    image.save()
    return list(image.size)


def render_preview(scene, center, height, folder, label, angle):
    world = bpy.data.worlds.new("PreviewWorld")
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.05, 0.06, 0.08, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 1.0
    for name, loc, energy, color in (
        ("Key", (2.0, -3.0, 2.5), 400, (1.0, 0.92, 0.82)),
        ("Fill", (-2.5, -1.5, 1.8), 200, (0.78, 0.88, 1.0)),
        ("Rim", (0.0, 2.5, 2.2), 300, (0.5, 0.85, 1.0)),
    ):
        data = bpy.data.lights.new(name, "AREA")
        data.energy = energy
        data.color = color
        data.size = 2.0
        light = bpy.data.objects.new(name, data)
        bpy.context.collection.objects.link(light)
        light.location = loc
        light.rotation_euler = (Vector(center) - light.location).to_track_quat("-Z", "Y").to_euler()
    camera_data = bpy.data.cameras.new("PreviewCam")
    camera = bpy.data.objects.new("PreviewCam", camera_data)
    bpy.context.collection.objects.link(camera)
    scene.camera = camera
    camera_data.lens = 50
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 640
    scene.render.resolution_y = 900
    a = math.radians(angle)
    distance = height * 2.15
    camera.location = (center[0] + math.sin(a) * distance, center[1] - math.cos(a) * distance, center[2] + height * 0.05)
    camera.rotation_euler = (Vector(center) - camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = str(Path(folder) / f"david_{label}.png")
    bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--preview-dir", type=Path, default=None)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    folder = Path(W.EXPORT) / "Invasion" / "Meshy" / HERO
    folder.mkdir(parents=True, exist_ok=True)
    W.reset_scene()
    bpy.ops.import_scene.gltf(filepath=str(args.input))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if len(meshes) != 1:
        raise ValueError(f"Expected one static David mesh, found {len(meshes)}")
    obj = meshes[0]
    if obj.parent:
        matrix = obj.matrix_world.copy()
        obj.parent = None
        obj.matrix_world = matrix
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    obj.name = "SM_David"
    obj.data.name = "SM_David"
    if len(obj.data.materials) != 1 or obj.data.materials[0] is None:
        raise ValueError("Expected one atlas material on David")
    lowered = lower_arms(obj)
    raw = triangles(obj)
    ratio = min(1.0, TARGET_TRIANGLES / raw)
    modifier = obj.modifiers.new("RuntimeTriangles", "DECIMATE")
    modifier.ratio = ratio
    modifier.use_collapse_triangulate = True
    modifier.delimit = {"UV"}
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    for face in obj.data.polygons:
        face.use_smooth = True
    final = triangles(obj)
    if not 0 < final <= TARGET_TRIANGLES + 200:
        raise ValueError(f"Triangle budget exceeded: {raw} -> {final}")
    texture = export_base(obj.data.materials[0], folder)
    low, high = float("inf"), float("-inf")
    for corner in obj.bound_box:
        z = (obj.matrix_world @ Vector(corner)).z
        low, high = min(low, z), max(high, z)
    native_height = high - low
    if args.preview_dir:
        args.preview_dir.mkdir(parents=True, exist_ok=True)
        center = (0.0, 0.0, CAST_HEIGHT * 0.5)
        scene = bpy.context.scene
        render_preview(scene, center, CAST_HEIGHT, args.preview_dir, "front", 0)
        render_preview(scene, center, CAST_HEIGHT, args.preview_dir, "quarter", 35)
    # Static FBX imports 1:1 as Unreal units; scale the normalised 1.70 m figure
    # to 170 uu so the asset matches the 170 uu cast meshes (BoxExtent.Z = 85).
    obj.scale = (170.0 / native_height,) * 3
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    export = folder / f"SM_{HERO}.fbx"
    # UE imports FBX values 1:1 as Unreal units. Export at 100x like the cast
    # rigs (1.70 m -> 170 uu) without an import multiplier.
    bpy.ops.export_scene.fbx(filepath=str(export), use_selection=True, object_types={"MESH"},
                             add_leaf_bones=False, bake_anim=False, apply_scale_options="FBX_SCALE_ALL",
                             mesh_smooth_type="FACE")
    report = {"asset": export.name, "sourceTriangles": raw, "triangles": final,
              "texture": {"Base": texture}, "sourceHeight": native_height, "height": CAST_HEIGHT,
              "loweredVertices": lowered, "shoulderAngle": math.degrees(ARM_ANGLE)}
    (folder / "blender-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
