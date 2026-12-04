"""Model and export the Kurpark's ironwork, stonework and foliage in Blender."""

import argparse
import hashlib
import json
import math
from pathlib import Path
import random
import struct
import sys

import bpy
from mathutils import Vector


PALETTES = {
    "stone": ("82745C", "958568", "A28F70", "756A57"),
    "coping": ("AB9877", "BCA988", "A69272"),
    "iron": ("303B3C", "3A4848", "454F4C"),
    "bronze": ("8B785A", "A98E63", "786348"),
    "water": ("314F54", "36595E", "416167"),
    "ripple": ("5E7C7E", "77918D", "48676D"),
    "slate": ("385054", "465D5C", "516865", "3E5756", "49605E"),
    "mortar": ("524F44", "626052"),
    "soil": ("3A3F34", "464838"),
    "leaves": ("415A45", "4A644E", "334837", "557054", "395441"),
    "new_leaves": ("627457", "667951", "526748"),
    "wood": ("69503D", "795C46", "88684E", "8A6B51"),
    "bark": ("4A4638", "584D3D", "62543E"),
    "glass": ("FFE7BA", "E4AF6B", "C89150"),
}
LIMITS = {"Pavilion": 2250, "Fountain": 1250, "Tree": 1000, "Bench": 700,
          "Lantern": 900, "Planter": 1000, "Fence": 1100}


class PaintedMesh:
    def __init__(self):
        self.points = []
        self.faces = []
        self.swatches = []
        self.rng = random.Random(1907)

    def loop(self, points):
        start = len(self.points)
        self.points.extend(points)
        return tuple(range(start, len(self.points)))

    def face(self, corners, material):
        self.faces.append(corners)
        self.swatches.append(self.rng.choice(PALETTES[material]))

    def ring(self, radius, height, sides, pos=(0, 0), phase=0.0, oval=(1.0, 1.0)):
        return self.loop([
            (pos[0] + radius * oval[0] * math.cos(phase + math.tau * i / sides),
             pos[1] + radius * oval[1] * math.sin(phase + math.tau * i / sides), height)
            for i in range(sides)
        ])

    def join(self, lower, upper, material):
        for i in range(len(lower)):
            j = (i + 1) % len(lower)
            self.face((lower[i], lower[j], upper[j], upper[i]), material)

    def profile(self, levels, sides, pos=(0, 0), phase=0.0, oval=(1.0, 1.0), top=None):
        previous = None
        for radius, height, material in levels:
            current = self.ring(radius, height, sides, pos, phase, oval)
            if previous is None:
                self.face(current[::-1], material)
            else:
                self.join(previous, current, material)
            previous = current
        if top:
            self.face(previous, top)

    def annulus(self, outer, inner, origin, material, sides=18):
        cx, cy, z = origin
        lower = self.ring(outer, z, sides, (cx, cy))
        upper = self.ring(inner, z, sides, (cx, cy))
        self.join(lower, upper, material)

    def box(self, cx, cy, bottom, width, depth, height, material, top=None):
        h, d = width * 0.5, depth * 0.5
        corners = ((cx - h, cy - d), (cx + h, cy - d), (cx + h, cy + d), (cx - h, cy + d))
        lo = self.loop([(x, y, bottom) for x, y in corners])
        hi = self.loop([(x, y, bottom + height) for x, y in corners])
        self.face(lo[::-1], material)
        self.join(lo, hi, material)
        self.face(hi, top or material)

    def beam(self, first, last, width, depth, material):
        start, end = Vector(first), Vector(last)
        direction = (end - start).normalized()
        plane = Vector((0, 0, 1)) if abs(direction.z) < 0.91 else Vector((0, 1, 0))
        side = plane.cross(direction).normalized() * (width * .5)
        up = direction.cross(side).normalized() * (depth * .5)
        offsets = (-side - up, side - up, side + up, -side + up)
        lo = self.loop([start + offset for offset in offsets])
        hi = self.loop([end + offset for offset in offsets])
        self.face(lo[::-1], material)
        self.join(lo, hi, material)
        self.face(hi, material)


def pavilion(m):
    p = math.pi / 8.0
    m.profile(((1.46, 0, "mortar"), (1.46, .10, "stone"),
               (1.34, .10, "coping"), (1.34, .22, "stone"),
               (1.28, .22, "coping"), (1.22, .29, "coping")), 8, phase=p, top="stone")
    pillars = [(math.cos(p + i * math.tau / 8), math.sin(p + i * math.tau / 8)) for i in range(8)]
    for x, y in pillars:
        m.profile(((.103, .29, "stone"), (.112, .37, "coping"), (.063, .47, "iron"),
                   (.048, 1.45, "iron"), (.088, 1.53, "bronze"), (.108, 1.59, "iron")),
                  6, (x, y), top="iron")
    for i, (x, y) in enumerate(pillars):
        if i not in (2, 6):
            nx, ny = pillars[(i + 1) % 8]
            m.beam((x, y, .72), (nx, ny, .72), .045, .046, "iron")
            for offset in (.19, .40, .61, .82):
                px, py = x + (nx - x) * offset, y + (ny - y) * offset
                m.beam((px, py, .29), (px, py, .73), .024, .024, "iron")
    m.profile(((1.20, 1.59, "iron"), (1.36, 1.63, "bronze"), (1.37, 1.66, "slate"),
               (1.32, 1.72, "slate"), (.68, 2.08, "slate"), (.19, 2.40, "slate"),
               (.12, 2.47, "bronze")), 8, phase=p, top="bronze")
    for x, y in pillars:
        m.beam((x * 1.34, y * 1.34, 1.72), (x * .66, y * .66, 2.09), .022, .021, "iron")
        m.beam((x * .66, y * .66, 2.09), (x * .16, y * .16, 2.44), .022, .021, "bronze")
    m.profile(((.085, 2.45, "bronze"), (.07, 2.59, "bronze"), (.025, 2.69, "bronze")), 8, top="bronze")


def fountain(m):
    m.profile(((1.10, 0, "mortar"), (1.10, .09, "stone"), (1.02, .10, "coping"),
               (1.02, .30, "stone"), (1.09, .33, "stone"), (1.08, .39, "coping"),
               (.88, .39, "coping"), (.86, .34, "stone")), 20, top="water")
    for radius, height in ((.76, .346), (.60, .351), (.46, .357)):
        m.annulus(radius, radius - .015, (-.06, .04, height), "ripple", 20)
    m.profile(((.26, .345, "stone"), (.26, .43, "coping"), (.13, .52, "stone"),
               (.115, 1.08, "stone"), (.32, 1.12, "stone"), (.32, 1.18, "coping"),
               (.26, 1.18, "coping"), (.22, 1.13, "stone")), 12, top="water")
    m.annulus(.163, .145, (0, 0, 1.134), "ripple", 16)
    m.profile(((.068, 1.14, "bronze"), (.050, 1.32, "bronze"),
               (.040, 1.38, "bronze")), 8, top="bronze")


def leaf_cluster(m, cx, cy, z, radius, height):
    angle = m.rng.random() * math.tau
    m.profile(((radius * .54, z, "leaves"), (radius, z + height * .32, "leaves"),
               (radius * .83, z + height * .73, "leaves"), (radius * .32, z + height, "new_leaves")),
              7, (cx, cy), angle, top="new_leaves")


def tree(m):
    m.profile(((.77, 0, "stone"), (.77, .12, "stone"), (.71, .18, "coping"),
               (.59, .18, "coping"), (.55, .13, "soil")), 10, top="soil")
    m.profile(((.185, .13, "bark"), (.15, .55, "bark"),
               (.105, 1.46, "bark"), (.074, 1.84, "bark")), 7, top="bark")
    for i in range(6):
        angle = i * math.tau / 6
        x, y = math.cos(angle), math.sin(angle)
        m.beam((.09 * x, .09 * y, 1.06), (.68 * x, .68 * y, 1.78), .065, .072, "bark")
        leaf_cluster(m, .61 * x, .61 * y, 1.57 + .08 * (i % 3), .56, .92)
    leaf_cluster(m, .10, -.04, 1.85, .79, 1.11)
    leaf_cluster(m, -.24, .26, 2.23, .62, .83)


def bench(m):
    m.box(0, 0, 0, 1.74, .82, .110, "stone", "coping")
    for x in (-.63, .63):
        m.beam((x, -.242, .10), (x, -.194, .58), .069, .074, "iron")
        m.beam((x, .215, .10), (x, .281, .93), .069, .074, "iron")
        m.beam((x, -.22, .56), (x, .32, .56), .075, .076, "iron")
        m.beam((x, -.26, .755), (x, .29, .755), .065, .065, "iron")
    for y in (-.208, -.084, .040, .164):
        m.box(0, y, .58, 1.56, .105, .055, "wood")
    for z in (.70, .815, .929):
        m.box(0, .279, z, 1.56, .062, .083, "wood")
    m.box(0, .244, .731, .28, .016, .038, "bronze")


def planter(m):
    m.box(0, 0, 0, 2.0, .74, .11, "mortar", "stone")
    for x in (-.79, -.397, 0.0, .397, .79):
        m.box(x, 0, .09, .389, .68, .288, "stone", "soil")
    for side in (-1, 1):
        m.box(0, side * .325, .367, 2.0, .087, .069, "stone", "coping")
        m.box(side * .968, 0, .367, .065, .67, .069, "stone", "coping")
    for row in (-1, 1):
        for i in range(8):
            x = -.824 + .235 * i + .027 * row
            z = .398 + m.rng.uniform(-.031, .07)
            leaf_cluster(m, x, row * .127, z, .167, .23 + m.rng.uniform(.012, .147))


def lantern(m):
    m.profile(((.197, 0, "stone"), (.197, .13, "coping"), (.113, .16, "iron"),
               (.110, .46, "iron"), (.069, .54, "bronze"), (.049, 2.39, "iron"),
               (.116, 2.46, "bronze"), (.19, 2.49, "iron")), 8, top="iron")
    m.profile(((.148, 2.49, "iron"), (.154, 2.58, "glass"), (.188, 2.86, "glass"),
               (.185, 2.895, "bronze")), 6, top="iron")
    for i in range(6):
        a = i * math.tau / 6
        u, v = math.cos(a), math.sin(a)
        m.beam((u * .155, v * .155, 2.53), (u * .19, v * .19, 2.89), .025, .025, "iron")
    m.profile(((.224, 2.88, "bronze"), (.224, 2.92, "iron"), (.111, 3.09, "iron"),
               (.039, 3.17, "bronze")), 6, top="bronze")


def fence(m):
    m.box(0, 0, 0, 2.32, .61, .093, "mortar", "stone")
    for i in range(6):
        m.box((i - 2.5) * .382, 0, .08, .373, .55, .32, "stone")
    m.box(0, 0, .395, 2.32, .57, .086, "stone", "coping")
    for x in (-1.032, 1.032):
        m.box(x, 0, .446, .216, .33, .85, "stone", "coping")
        m.box(x, 0, 1.284, .259, .35, .074, "stone", "coping")
    for z in (.54, .88, 1.16):
        m.box(0, 0, z, 2.005, .045, .055, "iron")
    for i in range(11):
        x = (i - 5) * .164
        m.beam((x, 0, .48), (x, 0, 1.235), .025, .026, "iron")
        m.profile(((.031, 1.229, "iron"), (.011, 1.325, "bronze")), 4, (x, 0), top="bronze")


BUILDERS = (pavilion, fountain, tree, bench, lantern, planter, fence)


def create_object(label, paint, geometry):
    mesh = bpy.data.meshes.new(label)
    mesh.from_pydata(geometry.points, [], geometry.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError(f"{label} has invalid geometry")
    mesh.calc_loop_triangles()
    triangles = len(mesh.loop_triangles)
    limit = LIMITS[label.removeprefix("SM_Kurpark_Courtyard")]
    if not 0 < triangles <= limit or any(face.area < 1e-8 for face in mesh.loop_triangles):
        raise ValueError(f"{label} invalid or above {limit} triangles: {triangles}")
    obj = bpy.data.objects.new(label, mesh)
    bpy.context.collection.objects.link(obj)
    rgb = mesh.color_attributes.new(name="ParkPaint", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = rgb
    for face, swatch in zip(mesh.polygons, geometry.swatches, strict=True):
        color = tuple(int(value) / 255.0 for value in bytes.fromhex(swatch)) + (1.0,)
        for loop_index in face.loop_indices:
            rgb.data[loop_index].color_srgb = color
    mesh.materials.append(paint)
    return obj, triangles


def export_piece(obj, path, triangles):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(
        filepath=str(path), export_format="GLB", use_selection=True,
        export_vertex_color="NAME", export_vertex_color_name="ParkPaint",
    )
    buffer = path.read_bytes()
    magic, version, byte_count, json_size, chunk_type = struct.unpack_from("<4sIIII", buffer)
    if (magic, version, byte_count, chunk_type) != (b"glTF", 2, len(buffer), 0x4E4F534A):
        raise ValueError(f"{path} is not a valid GLB 2")
    glb = json.loads(buffer[20:20 + json_size])
    mesh, = glb["meshes"]
    primitive, = mesh["primitives"]
    fields = primitive["attributes"]
    accessors = glb["accessors"]
    bp = accessors[fields["POSITION"]]
    if accessors[primitive["indices"]]["count"] != triangles * 3 or fields.get("COLOR_0") is None:
        raise ValueError(f"{path} is missing the authored triangles or paint")
    return {"triangles": triangles, "bytes": len(buffer), "sha256": hashlib.sha256(buffer).hexdigest(),
            "gltfBoundsMeters": {"min": bp["min"], "max": bp["max"]}}


def lineup_preview(scene, output):
    eye = bpy.data.objects.new("Courtyard kit camera", bpy.data.cameras.new("Courtyard kit camera"))
    scene.collection.objects.link(eye)
    scene.camera = eye
    eye.data.type = "ORTHO"
    eye.data.ortho_scale = 15.0
    target = Vector((6.0, 2.1, 1.05))
    eye.location = target + Vector((1.1, -6.5, 10.0))
    eye.rotation_euler = (target - eye.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 1300
    scene.render.resolution_y = 760
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = "Standard"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "VERTEX"
    scene.display.shading.background_type = "VIEWPORT"
    scene.display.shading.background_color = (.044, .057, .055)
    scene.display.shading.show_shadows = True
    scene.display.shading.show_cavity = False
    scene.render.filepath = str(output)
    bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--preview", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    args.output.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    paint = bpy.data.materials.new("Kurpark courtyard vertex paint")
    paint.use_nodes = True
    nodes = paint.node_tree.nodes
    color = nodes.new("ShaderNodeVertexColor")
    color.layer_name = "ParkPaint"
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = .82
    paint.node_tree.links.new(color.outputs["Color"], shader.inputs["Base Color"])

    report = {}
    for index, builder in enumerate(BUILDERS):
        label = "SM_Kurpark_Courtyard" + builder.__name__.capitalize()
        geometry = PaintedMesh()
        builder(geometry)
        obj, triangles = create_object(label, paint, geometry)
        report[label] = export_piece(obj, args.output / f"{label}.glb", triangles)
        obj.location = ((index % 4) * 4.0, (index // 4) * 4.2, 0.0)
    bpy.ops.wm.save_as_mainfile(filepath=str(args.output / "kurpark_courtyard.blend"))
    (args.output / "kurpark-kit-source-receipt.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if args.preview:
        lineup_preview(scene, args.output / "kurpark-kit-preview.png")


if __name__ == "__main__":
    main()
