"""Render transparent shop portraits from textured Meshy GLBs in Blender.

Run with Blender in background mode and pass the GLB and output folders after --.
File stems are the stable item IDs in Content/Data/items.json.
"""

import argparse
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector


def aim(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()


def add_area(scene, name, location, energy, size, color):
    light = bpy.data.lights.new(name, "AREA")
    light.energy, light.shape, light.size, light.color = energy, "DISK", size, color
    obj = bpy.data.objects.new(name, light)
    scene.collection.objects.link(obj)
    obj.location = location
    aim(obj, (0, 0, 0))


def render(source, destination):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    bpy.ops.import_scene.gltf(filepath=str(source))
    meshes = [obj for obj in scene.objects if obj.type == "MESH"]
    if not meshes or not any(mesh.data.materials for mesh in meshes):
        raise ValueError(f"Expected textured Meshy geometry in {source.name}")
    if not any(node.type == "TEX_IMAGE" and node.image and node.image.size[0] > 0
               for mat in bpy.data.materials if mat.node_tree for node in mat.node_tree.nodes):
        raise ValueError(f"No base-color image in {source.name}")

    bounds = [obj.matrix_world @ Vector(corner) for obj in meshes for corner in obj.bound_box]
    low = Vector(tuple(min(point[axis] for point in bounds) for axis in range(3)))
    high = Vector(tuple(max(point[axis] for point in bounds) for axis in range(3)))
    span = max(high - low)
    if not math.isfinite(span) or span <= 0:
        raise ValueError(f"Invalid geometry in {source.name}")
    center = (high + low) * 0.5
    pivot = bpy.data.objects.new("Portrait pivot", None)
    scene.collection.objects.link(pivot)
    for obj in tuple(scene.objects):
        if obj != pivot and obj.parent is None:
            obj.parent = pivot
    pivot.scale = (1 / span,) * 3
    pivot.location = -center / span
    bpy.context.view_layer.update()

    camera = bpy.data.objects.new("Portrait", bpy.data.cameras.new("Portrait"))
    scene.collection.objects.link(camera)
    scene.camera = camera
    camera.location = (1.55, -3.4, 2.0)
    camera.data.type = "ORTHO"
    aim(camera, (0, 0, 0))
    view = camera.rotation_euler.to_matrix().transposed()
    projected = [view @ ((point - center) / span) for point in bounds]
    viewport = max(max(abs(point.x), abs(point.y)) for point in projected)
    camera.data.ortho_scale = viewport * 2.32

    add_area(scene, "Softbox", (-3, -4, 4), 550, 4.0, (1.0, 0.91, 0.80))
    add_area(scene, "Cool fill", (4, -2, 1.0), 350, 3.5, (0.62, 0.84, 1.0))
    add_area(scene, "Cyan rim", (1, 3, 3), 490, 3.0, (0.47, 0.88, 1.0))
    world = bpy.data.worlds.new("Studio")
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.35

    scene.render.engine = "CYCLES"
    scene.cycles.samples = 16
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = "AgX"
    scene.render.film_transparent = True
    scene.render.resolution_x = scene.render.resolution_y = 256
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.filepath = str(destination)
    bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("models", type=Path)
    parser.add_argument("portraits", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    args.portraits.mkdir(parents=True, exist_ok=True)
    models = sorted(args.models.glob("*.glb"))
    if not models:
        raise ValueError(f"No GLBs in {args.models}")
    for source in models:
        destination = args.portraits / f"T_WS2Shop_{source.stem}.png"
        if not destination.exists():
            render(source, destination)
        print(f"SHOP PORTRAIT {source.stem} {destination.stat().st_size} bytes", flush=True)


if __name__ == "__main__":
    main()
