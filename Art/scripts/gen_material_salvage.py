"""Make a low-triangle material pickup with its shape readable from above."""

import argparse
import math
from pathlib import Path
import sys

import bpy


ASSET = "SM_MaterialSalvage"


def material(name, color):
    value = bpy.data.materials.new(name)
    value.diffuse_color = (*color, 1.0)
    value.use_nodes = True
    shader = value.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Roughness"].default_value = 0.68
    return value


def build_mesh():
    vertices = []
    faces = []
    slots = []

    def face(indices, slot):
        faces.append(indices)
        slots.append(slot)

    profiles = ((0.131, 0.000), (0.145, 0.007), (0.145, 0.017),
                (0.136, 0.025), (0.113, 0.025), (0.104, 0.019))
    for radius, height in profiles:
        vertices.extend((math.cos(i * math.pi / 3) * radius,
                         math.sin(i * math.pi / 3) * radius, height) for i in range(6))
    face(tuple(reversed(range(6))), 0)
    for row, slot in enumerate((0, 0, 1, 1, 0)):
        for corner in range(6):
            a = row * 6 + corner
            b = row * 6 + (corner + 1) % 6
            face((a, b, b + 6, a + 6), slot)
    face(tuple(range(30, 36)), 0)

    # Two inlaid plates are the salvage sign in the dark center.
    for center in (-0.032, 0.032):
        start = len(vertices)
        bar = ((-0.057, center - 0.016), (0.052, center - 0.016),
               (0.063, center + 0.016), (-0.046, center + 0.016))
        vertices.extend((x, y, 0.0205) for x, y in bar)
        face(tuple(range(start, start + 4)), 2)

    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(obj)
    for name, color in (
        ("Salvage_Case", (0.023, 0.047, 0.039)),
        ("Salvage_Rim", (0.20, 0.70, 0.46)),
        ("Salvage_Core", (0.51, 0.94, 0.70)),
    ):
        obj.data.materials.append(material(name, color))
    for polygon, slot in zip(mesh.polygons, slots):
        polygon.material_index = slot
    mesh.calc_loop_triangles()
    print(f"{ASSET}: {len(mesh.loop_triangles)} triangles, {len(obj.data.materials)} slots, {tuple(obj.dimensions)} m")
    return obj


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    args.output.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    obj = build_mesh()
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.wm.save_as_mainfile(filepath=str(args.output / f"{ASSET}.blend"))
    bpy.ops.export_scene.gltf(filepath=str(args.output / f"{ASSET}.glb"),
                              export_format="GLB", use_selection=True)


if __name__ == "__main__":
    main()
