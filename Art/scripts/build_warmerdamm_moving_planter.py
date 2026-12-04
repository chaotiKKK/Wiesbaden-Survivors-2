"""Author and export the stone-clad moving cover for the Warmer Damm arena."""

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


ASSET = "SM_Warmerdamm_MovingPlanter"
PALETTE = {
    "iron_shadow": "292D29",
    "iron_edge": "3C4440",
    "plinth": "504C43",
    "stone_shadow": "625C4E",
    "stone_middle": "756C58",
    "stone_end": "6D6655",
    "rim_side": "87765A",
    "rim_top": "A39373",
    "rim_inner": "74664D",
    "seam": "81765F",
    "earth": "322E29",
    "yew_shadow": "2A3B31",
    "yew_side": "354A3D",
    "yew_top": "465B42",
    "yew_tip": "506449",
}


def linear_color(swatch):
    srgb = bytes.fromhex(PALETTE[swatch])
    rgb = [channel / 255 for channel in srgb]
    return tuple(value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4 for value in rgb) + (1.0,)


def profile(half_x, half_y, bevel, z, center_x=0.0, center_y=0.0):
    points = (
        (-half_x + bevel, -half_y), (half_x - bevel, -half_y),
        (half_x, -half_y + bevel), (half_x, half_y - bevel),
        (half_x - bevel, half_y), (-half_x + bevel, half_y),
        (-half_x, half_y - bevel), (-half_x, -half_y + bevel),
    )
    return [(x + center_x, y + center_y, z) for x, y in points]


class PlanterMesh:
    def __init__(self):
        self.vertices = []
        self.faces = []
        self.swatches = []
        self.pieces = {}

    def ring(self, points):
        indices = tuple(range(len(self.vertices), len(self.vertices) + len(points)))
        self.vertices.extend(points)
        return indices

    def face(self, indices, swatch):
        self.faces.append(indices)
        self.swatches.append(swatch)

    def skin(self, lower, upper, swatches):
        for i in range(len(lower)):
            following = (i + 1) % len(lower)
            self.face((lower[i], lower[following], upper[following], upper[i]), swatches[i])

    def solid(self, bottom, top, side, base=None, lid=None):
        lower = self.ring(bottom)
        upper = self.ring(top)
        self.skin(lower, upper, [side] * len(lower))
        self.face(lower[::-1], base or side)
        self.face(upper, lid or side)

    def collect(self, name, start):
        self.pieces[name] = range(start, len(self.vertices))


def carriage(mesh):
    start = len(mesh.vertices)
    mesh.solid(profile(1.185, .197, .035, .031), profile(1.218, .211, .042, .093),
               "iron_edge", "iron_shadow")
    for center in (-.88, .88):
        for y in (-.137, .137):
            mesh.solid(profile(.137, .053, .012, 0.0, center, y),
                       profile(.142, .056, .013, .059, center, y),
                       "iron_shadow", lid="iron_edge")
    mesh.collect("Cast iron carriage", start)


def stonework(mesh):
    start = len(mesh.vertices)
    low = mesh.ring(profile(1.207, .201, .023, .074))
    shoulder = mesh.ring(profile(1.224, .218, .032, .132))
    high = mesh.ring(profile(1.219, .215, .030, .294))
    mesh.face(low[::-1], "plinth")
    mesh.skin(low, shoulder, ["plinth", "stone_shadow"] * 4)
    mesh.skin(shoulder, high, ["stone_middle", "stone_end", "stone_shadow", "stone_end"] * 2)
    mesh.face(high, "stone_shadow")

    rim_base = mesh.ring(profile(1.217, .214, .028, .276))
    rim_foot = mesh.ring(profile(1.25, .23, .034, .305))
    rim_top = mesh.ring(profile(1.25, .23, .034, .351))
    edge_top = mesh.ring(profile(1.242, .222, .029, .363))
    inside_top = mesh.ring(profile(1.183, .163, .030, .363))
    inside_lower = mesh.ring(profile(1.177, .157, .025, .302))
    mesh.skin(rim_base, rim_foot, ["stone_shadow"] * 8)
    mesh.skin(rim_foot, rim_top, ["rim_side"] * 8)
    mesh.skin(rim_top, edge_top, ["rim_inner", "rim_side"] * 4)
    mesh.skin(edge_top, inside_top, ["rim_top"] * 8)
    mesh.skin(inside_top, inside_lower, ["rim_inner"] * 8)
    mesh.face(inside_lower, "earth")
    mesh.collect("Sandstone coping and tray", start)

    start = len(mesh.vertices)
    # Six panels bring cadence to both long stone faces.
    for side in (-1.0, 1.0):
        for x in (-.97, -.58, -.193, .193, .58, .97):
            center_y = side * .213
            mesh.solid(profile(.181, .006, .004, .149, x, center_y),
                       profile(.177, .006, .004, .247, x, center_y),
                       "stone_middle", lid="rim_side")
        for x in (-.79, 0.0, .79):
            mesh.solid(profile(.0045, .024, .002, .3625, x, side * .192),
                       profile(.0045, .024, .002, .364, x, side * .192), "seam")
    mesh.collect("Dressed panels and coping joints", start)


def foliage(mesh):
    rng = random.Random(25318)
    start = len(mesh.vertices)
    ends = (-1.162, 1.162)
    cross = (-1.0, -.70, -.35, 0.0, .35, .70, 1.0)
    stations = [ends[0]] + [-1.09 + i * .156 + rng.uniform(-.035, .035) for i in range(15)] + [ends[1]]
    surface = []
    for x in stations:
        taper = max(0, (abs(x) - 1.047) / .115)
        half_depth = (.144 + rng.uniform(-.008, .006)) * (1.0 - .41 * taper)
        center = rng.uniform(-.005, .005)
        ruffle = .010 * math.sin(x * 13.0) + .008 * math.cos(x * 23.0)
        surface.append([
            (x + (rng.uniform(-.015, .015) if x not in ends else 0.0),
             center + half_depth * y + (rng.uniform(-.008, .008) if abs(y) < 1.0 else 0.0),
             .417 + (1 - abs(y) ** 2.45) * (.141 - .065 * taper) + ruffle + rng.uniform(-.016, .018))
            for y in cross
        ])
    min_height = .321
    max_height = max(point[2] for section in surface for point in section)
    scale = (.58 - min_height) / (max_height - min_height)
    crowns = [mesh.ring([(x, y, min_height + (z - min_height) * scale) for x, y, z in section])
              for section in surface]
    feet = [mesh.ring([(x, y * .92, min_height) for x, y, _ in section]) for section in surface]
    for i in range(len(stations) - 1):
        for j in range(len(cross) - 1):
            left_a, left_b = crowns[i][j:j + 2]
            right_a, right_b = crowns[i + 1][j:j + 2]
            facets = ((left_a, right_a, right_b), (left_a, right_b, left_b)) if rng.choice((True, False)) else (
                (left_a, right_a, left_b), (right_a, right_b, left_b))
            for face in facets:
                height = sum(mesh.vertices[index][2] for index in face) / 3
                if height > .527:
                    swatch = rng.choice(("yew_top", "yew_top", "yew_top", "yew_tip"))
                elif height > .462:
                    swatch = rng.choice(("yew_side", "yew_top", "yew_top"))
                else:
                    swatch = rng.choice(("yew_shadow", "yew_side", "yew_side"))
                mesh.face(face, swatch)
            mesh.face((feet[i][j], feet[i][j + 1], feet[i + 1][j + 1], feet[i + 1][j]), "yew_shadow")
        mesh.face((feet[i][0], feet[i + 1][0], crowns[i + 1][0], crowns[i][0]), "yew_side")
        mesh.face((feet[i + 1][-1], feet[i][-1], crowns[i][-1], crowns[i + 1][-1]), "yew_shadow")
    for j in range(len(cross) - 1):
        mesh.face((feet[0][j + 1], feet[0][j], crowns[0][j], crowns[0][j + 1]), "yew_side")
        mesh.face((feet[-1][j], feet[-1][j + 1], crowns[-1][j + 1], crowns[-1][j]), "yew_side")
    mesh.collect("Clipped yew canopy", start)


def make_object():
    shape = PlanterMesh()
    carriage(shape)
    stonework(shape)
    foliage(shape)

    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(shape.vertices, [], shape.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Blender corrected invalid planter geometry")
    obj = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(obj)
    for name, vertices in shape.pieces.items():
        obj.vertex_groups.new(name=name).add(list(vertices), 1.0, "REPLACE")

    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for face, swatch in zip(mesh.polygons, shape.swatches, strict=True):
        color = linear_color(swatch)
        for loop in face.loop_indices:
            colors.data[loop].color = color

    material = bpy.data.materials.new("M_WS2MovingPlanter")
    material.use_nodes = True
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = 0.89
    paint = material.node_tree.nodes.new("ShaderNodeVertexColor")
    paint.layer_name = colors.name
    material.node_tree.links.new(paint.outputs["Color"], shader.inputs["Base Color"])
    obj.data.materials.append(material)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    return obj, set(shape.swatches)


def inspect_glb(path, expected_triangles):
    content = path.read_bytes()
    magic, version, byte_count, json_size, chunk_type = struct.unpack_from("<4sIIII", content)
    if (magic, version, byte_count, chunk_type) != (b"glTF", 2, len(content), 0x4E4F534A):
        raise ValueError("Unexpected GLB header")
    metadata = json.loads(content[20:20 + json_size])
    mesh, = metadata["meshes"]
    primitive, = mesh["primitives"]
    material, = metadata["materials"]
    accessors = metadata["accessors"]
    positions = accessors[primitive["attributes"]["POSITION"]]
    colors = accessors[primitive["attributes"]["COLOR_0"]]
    if accessors[primitive["indices"]]["count"] != expected_triangles * 3:
        raise ValueError("Exported GLB triangle count changed")
    expected_bounds = ((-1.25, 0.0, -.23), (1.25, .58, .23))
    for values, expected in zip((positions["min"], positions["max"]), expected_bounds, strict=True):
        if any(abs(value - target) > 1e-5 for value, target in zip(values, expected, strict=True)):
            raise ValueError(f"GLB Y-up bounds changed: {values} / {expected}")
    if colors["count"] != positions["count"] or colors["type"] not in ("VEC3", "VEC4"):
        raise ValueError("GLB vertex color and position counts differ")

    bin_start = 28 + json_size
    view = metadata["bufferViews"][colors["bufferView"]]
    stride = struct.calcsize("<" + {5121: "B", 5123: "H", 5126: "f"}[colors["componentType"]] * int(colors["type"][-1]))
    start = bin_start + view.get("byteOffset", 0) + colors.get("byteOffset", 0)
    step = view.get("byteStride", stride)
    distinct = {content[start + i * step:start + i * step + stride] for i in range(colors["count"])}
    if len(distinct) < 10:
        raise ValueError("GLB COLOR_0 lost the authored palette")
    return {
        "sha256": hashlib.sha256(content).hexdigest(),
        "vertices": positions["count"],
        "gltfYUpBoundsMeters": {"min": positions["min"], "max": positions["max"]},
        "gltfMaterial": material["name"],
        "gltfVertexSwatches": len(distinct),
    }


def setup_review(scene):
    scene.world = bpy.data.worlds.new("Neutral park background")
    scene.world.color = (.047, .065, .053)
    camera = bpy.data.cameras.new("Planter review")
    camera.type = "ORTHO"
    camera.ortho_scale = 3.15
    eye = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(eye)
    scene.camera = eye
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.image_settings.file_format = "PNG"
    scene.render.resolution_x = 720
    scene.render.resolution_y = 420
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.studiolight_rotate_z = .2
    shading.color_type = "VERTEX"
    shading.background_type = "WORLD"
    shading.show_shadows = True
    shading.show_cavity = False
    return eye


def view_from(eye, location):
    eye.location = location
    target = Vector((0, 0, .27))
    eye.rotation_euler = (target - eye.location).to_track_quat("-Z", "Y").to_euler()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="Destination Blender file")
    parser.add_argument("--glb", type=Path, required=True, help="Destination GLB file")
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--preview-directory", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    for file in (args.source, args.glb, args.report):
        file.parent.mkdir(parents=True, exist_ok=True)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    obj, swatches = make_object()
    obj.data.calc_loop_triangles()
    triangle_count = len(obj.data.loop_triangles)
    if triangle_count > 1400 or any(triangle.area < 1e-9 for triangle in obj.data.loop_triangles):
        raise ValueError(f"Planter triangle budget or triangle quality failed: {triangle_count}")
    bpy.ops.export_scene.gltf(
        filepath=str(args.glb), export_format="GLB", use_selection=True,
        export_vertex_color="NAME", export_vertex_color_name="WS2Color",
    )
    report = inspect_glb(args.glb, triangle_count)
    report.update({
        "asset": ASSET,
        "blender": bpy.app.version_string,
        "triangles": triangle_count,
        "materialSlots": len(obj.data.materials),
        "colorAttribute": "WS2Color",
        "dimensionsMeters": list(obj.dimensions),
        "authoredPalette": {swatch: PALETTE[swatch] for swatch in sorted(swatches)},
    })

    eye = setup_review(scene)
    view_from(eye, (1.8, -3.2, 2.4))
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(args.source))
    report["sourceSha256"] = hashlib.sha256(args.source.read_bytes()).hexdigest()
    if args.preview_directory:
        args.preview_directory.mkdir(parents=True, exist_ok=True)
        for name, location in (
            ("planter-detail", (1.8, -3.2, 2.4)), ("planter-tactical", (.68, -1.78, 4.5)),
        ):
            view_from(eye, location)
            scene.render.filepath = str(args.preview_directory / f"{name}.png")
            bpy.ops.render.render(write_still=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{ASSET}: verified {triangle_count} triangles and {report['gltfVertexSwatches']} exported swatches", flush=True)


if __name__ == "__main__":
    main()
