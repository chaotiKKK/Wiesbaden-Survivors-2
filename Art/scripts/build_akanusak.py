"""Export Akanusak from the firefighter rig, retaining its original motion clip."""

import json
from pathlib import Path
import sys

import bpy
import numpy as np
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Vector

source, output = map(Path, sys.argv[sys.argv.index("--") + 1:])
output.mkdir(parents=True, exist_ok=True)
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(source), automatic_bone_orientation=False)
scene = bpy.context.scene
rig = next(obj for obj in scene.objects if obj.type == "ARMATURE")
mesh = next(obj for obj in scene.objects if obj.type == "MESH")
motion = rig.animation_data.action
first, last = map(int, motion.frame_range)
scene.frame_set(first)
bpy.context.view_layer.update()
world = mesh.matrix_world.copy()
local = world.inverted()
mesh_data = mesh.data
points = [world @ vertex.co for vertex in mesh_data.vertices]
mins, maxes = [Vector([fn(vertex[i] for vertex in points) for i in range(3)]) for fn in (min, max)]
height = maxes.z - mins.z
focus = Vector(((mins.x + maxes.x)/2, (mins.y + maxes.y)/2, maxes.z - height*0.13))

texture = bpy.data.images.load(str(source.with_name("T_Base.png")), check_existing=True)
pixels = np.empty(len(texture.pixels), dtype=np.float32)
texture.pixels.foreach_get(pixels)
image_w, image_h = texture.size
pixels = pixels.reshape(image_h, image_w, 4)
uvs = mesh_data.uv_layers.active.data

camera_data = bpy.data.cameras.new("Haarvergleich")
camera = bpy.data.objects.new("Haarvergleich", camera_data)
scene.collection.objects.link(camera)
scene.camera = camera
camera_data.type = "ORTHO"
camera_data.ortho_scale = height * 0.43
size = 544
scene.render.resolution_x = size
scene.render.resolution_y = size
scene.render.resolution_percentage = 100

# The outlines follow the exposed fringe and nape in the orthographic
# reference views. Ray tests preserve the face, helmet and collar behind them.
views = {
    "Seite": ((1, 0, 0.07), [
        [(126,231),(155,234),(208,260),(229,285),(230,327),(236,350),(270,364),
         (319,365),(340,372),(312,391),(263,392),(218,380),(202,363),(201,328),
         (197,310),(174,289),(157,261),(136,251)],
    ]),
    "Andere-Seite": ((-1, 0, 0.07), [
        [(437,233),(445,241),(432,253),(405,261),(386,283),(354,307),(350,339),
         (330,369),(297,393),(236,390),(201,381),(223,368),(276,363),(306,348),
         (312,322),(311,290),(355,273),(380,256)],
    ]),
    "Nacken": ((0, 1, 0.07), [
        [(142,363),(193,348),(215,343),(246,349),(281,352),(312,344),(346,341),
         (367,353),(393,374),(376,390),(332,389),(292,378),(245,380),(180,392),(150,386)],
    ]),
    "Vorne": ((0, -1, 0.07), [
        [(184,233),(215,226),(251,231),(281,234),(324,226),(356,232),(370,249),
         (378,269),(393,286),(374,300),(348,298),(331,265),(307,253),(284,271),
         (261,254),(243,267),(224,266),(204,290),(172,304),(154,288),(173,270)],
        [(172,287),(200,290),(207,319),(200,345),(218,365),(209,380),(143,392),
         (149,368),(169,350),(174,323)],
        [(346,287),(372,285),(377,324),(382,344),(398,367),(403,386),(340,388),
         (328,366),(345,347),(353,323)],
    ]),
}


def in_outline(point, outline):
    x, y = point
    inside = False
    for (ax, ay), (bx, by) in zip(outline, outline[1:] + outline[:1]):
        if (ay > y) != (by > y) and x < ax + (y - ay) * (bx - ax) / (by - ay):
            inside = not inside
    return inside


def aim(direction):
    camera.location = focus + Vector(direction) * height * 2.0
    camera.rotation_euler = (focus - camera.location).to_track_quat("-Z", "Y").to_euler()
    bpy.context.view_layer.update()


candidates = []
hair_faces = set()
for face in mesh_data.polygons:
    position = world @ face.center
    if not 1.30 < position.z < 1.55:
        continue
    uv = sum((uvs[index].uv for index in face.loop_indices), Vector((0, 0))) / len(face.loop_indices)
    r, g, b = pixels[int(uv.y * image_h) % image_h, int(uv.x * image_w) % image_w, :3]
    if r > 0.24 and g > r * 0.64 and b > r * 0.32 and r > b * 1.1:
        candidates.append((face, position))
        at_nape = position.y > 0.065 and position.z < 1.445
        beside_ear = abs(position.x) > 0.092 and position.y > -0.09 and position.z < 1.475
        if at_nape or beside_ear:
            hair_faces.add(face.index)

for direction, masks in views.values():
    aim(direction)
    toward_model = (focus - camera.location).normalized()
    local_direction = (local.to_3x3() @ toward_model).normalized()
    for face, position in candidates:
        projected = world_to_camera_view(scene, camera, position)
        point = (projected.x * size, (1.0 - projected.y) * size)
        if not any(in_outline(point, mask) for mask in masks):
            continue
        eye = local @ (position - toward_model * height * 3)
        hit, location, _, _ = mesh.ray_cast(eye, local_direction)
        if hit and (world @ location - position).length < 0.009:
            hair_faces.add(face.index)

assert 100 < len(hair_faces) < len(mesh_data.polygons) * 0.18, len(hair_faces)
body = mesh_data.materials[0]
nodes = body.node_tree.nodes
shader = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")
sample = nodes.new("ShaderNodeTexImage")
sample.image = texture
body.node_tree.links.new(sample.outputs["Color"], shader.inputs["Base Color"])
nodes.active = sample

hair = bpy.data.materials.new("Akanusak_Hair")
hair.diffuse_color = (0.024, 0.016, 0.014, 1.0)
hair.specular_intensity = 0.18
hair.roughness = 0.65
gloss = next(node for node in hair.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
gloss.inputs["Base Color"].default_value = hair.diffuse_color
gloss.inputs["Roughness"].default_value = hair.roughness
mesh_data.materials.append(hair)
counts = np.zeros((len(points), 2), dtype=np.int16)
for face in mesh_data.polygons:
    is_hair = face.index in hair_faces
    if is_hair:
        face.material_index = 1
    for index in face.vertices:
        counts[index, 0] += 1
        counts[index, 1] += is_hair

trimmed = 0
for vertex, position, (adjacent, selected) in zip(mesh_data.vertices, points, counts):
    under_helmet = position.y > 0.015 or abs(position.x) > 0.108
    if selected < 2 or selected * 2 < adjacent or not under_helmet:
        continue
    if position.z < 1.425:
        lift = (1.425 - position.z) * 0.86
        position.z += lift
        position.x *= 1.0 - lift * 1.7
        vertex.co = local @ position
        trimmed += 1

assert trimmed > 15, trimmed
mesh_data.update()
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "TEXTURE"
scene.display.shading.show_cavity = True
scene.display.shading.background_type = "WORLD"
scene.render.image_settings.file_format = "PNG"
for view in ("Seite", "Nacken", "Vorne"):
    aim(views[view][0])
    scene.render.filepath = str(output / f"Akanusak-{view}.png")
    bpy.ops.render.render(write_still=True)

scene.frame_start, scene.frame_end = first, last
scene.render.fps = 24
bpy.ops.object.select_all(action="DESELECT")
rig.select_set(True)
mesh.select_set(True)
bpy.context.view_layer.objects.active = rig
bpy.ops.export_scene.fbx(filepath=str(output / "SK_Akanusak.fbx"), use_selection=True,
    object_types={"ARMATURE", "MESH"}, add_leaf_bones=False, bake_anim=True,
    bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False, bake_anim_simplify_factor=0.0,
    apply_scale_options="FBX_SCALE_ALL", mesh_smooth_type="FACE")
report = {"hairFaces": len(hair_faces), "shortenedVertices": trimmed, "triangles": len(mesh_data.polygons),
          "bones": len(rig.data.bones), "timelineFrames": last - first + 1}
(output / "Haarmodell.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
print(report, flush=True)
