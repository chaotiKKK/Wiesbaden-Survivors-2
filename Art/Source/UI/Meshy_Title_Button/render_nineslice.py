"""Render a symmetric, transparent button from the user's Meshy model."""
import bpy
import bmesh
from mathutils import Vector
from pathlib import Path

base = Path(__file__).parent
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=str(base / 'button-textured.glb'))
objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
assert len(objects) == 1
obj = objects[0]
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
points = [obj.matrix_world @ Vector(corner) for corner in obj.bound_box]
low = Vector(tuple(min(p[i] for p in points) for i in range(3)))
high = Vector(tuple(max(p[i] for p in points) for i in range(3)))
center = (low + high) / 2
extent = high-low
assert extent.x > extent.y > extent.z

# Keep one half and mirror it: both end caps then have exactly the same shape.
bm = bmesh.new()
bm.from_mesh(obj.data)
bmesh.ops.bisect_plane(bm, geom=list(bm.verts) + list(bm.edges) + list(bm.faces),
    dist=0.000001, plane_co=(center.x, 0, 0), plane_no=(1, 0, 0), clear_inner=True)
bm.to_mesh(obj.data)
bm.free()
mirror = obj.copy()
mirror.data = obj.data.copy()
bpy.context.collection.objects.link(mirror)
mirror.scale.x = -1
mirror.location.x = center.x * 2

bpy.ops.object.camera_add(location=center + Vector((0, 0, max(extent) * 2)))
camera = bpy.context.object
camera.rotation_euler = (0, 0, 0)
camera.data.type = 'ORTHO'
camera.data.ortho_scale = extent.x * 1.035
bpy.context.scene.camera = camera

def lamp(name, color, energy):
    bpy.ops.object.light_add(type='AREA', location=center + Vector((0, 0, max(extent) * 1.2)))
    light = bpy.context.object
    light.name = name
    light.data.energy = energy
    light.data.color = color
    light.data.shape = 'DISK'
    light.data.size = max(extent) * 2

lamp('Neutral', (1, 1, 1), 8)
lamp('Turquoise', (0.25, 0.9, 1), 3)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 48
scene.render.resolution_x = 1536
scene.render.resolution_y = 480
scene.render.resolution_percentage = 100
scene.render.film_transparent = True
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGBA'
scene.render.filepath = str(base / 'button-symmetric-1536x480.png')
bpy.ops.render.render(write_still=True)
