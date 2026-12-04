"""Export an iron shelter with a sandstone deck for the Warmer Damm park kit."""

import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Vector


ASSET = "SM_Warmerdamm_ParkShelter"
TRIANGLE_LIMIT = 1800
PALETTE = {
    "stone_base": "655C4B",
    "stone_side": "84765E",
    "stone_light": "958265",
    "stone_coping": "AE9978",
    "stone_joint": "837256",
    "paving": "776F5F",
    "paving_light": "827868",
    "iron_shadow": "252B2A",
    "iron": "343D3B",
    "iron_edge": "4B524C",
    "oak": "745940",
    "oak_end": "504132",
    "slate_dark": "3D4B4D",
    "slate_blue": "4B5B5D",
    "slate_ash": "526064",
    "slate_faded": "606B69",
    "seam_shadow": "303E41",
    "seam_edge": "687677",
    "ridge": "78817B",
}


def stone_profile(half_x, half_y, bevel, z):
    outline = (
        (-half_x + bevel, -half_y), (half_x - bevel, -half_y),
        (half_x, -half_y + bevel), (half_x, half_y - bevel),
        (half_x - bevel, half_y), (-half_x + bevel, half_y),
        (-half_x, half_y - bevel), (-half_x, -half_y + bevel),
    )
    return [(x, y, z) for x, y in outline]


def column_ring(x, y, radius, z):
    return [(x + radius * math.cos(angle * math.tau / 8),
             y + radius * math.sin(angle * math.tau / 8), z) for angle in range(8)]


class ShelterMesh:
    def __init__(self):
        self.vertices = []
        self.faces = []
        self.swatches = []
        self.groups = {}

    def loop(self, points):
        first = len(self.vertices)
        self.vertices.extend(points)
        return tuple(range(first, len(self.vertices)))

    def polygon(self, indices, swatch):
        self.faces.append(indices)
        self.swatches.append(swatch)

    def surface(self, points, swatch):
        self.polygon(self.loop(points), swatch)

    def connect(self, lower, upper, palette):
        for i in range(len(lower)):
            j = (i + 1) % len(lower)
            self.polygon((lower[i], lower[j], upper[j], upper[i]), palette[i % len(palette)])

    def solid(self, bottom, top, swatch, top_swatch=None):
        lower = self.loop(bottom)
        upper = self.loop(top)
        self.connect(lower, upper, (swatch,))
        self.polygon(lower[::-1], swatch)
        self.polygon(upper, top_swatch or swatch)

    def beam(self, first, last, width, depth, swatch, top_swatch=None):
        start, end = Vector(first), Vector(last)
        axis = (end - start).normalized()
        plane_normal = Vector((0, 0, 1)) if abs(axis.z) < .95 else Vector((0, 1, 0))
        side = plane_normal.cross(axis).normalized() * (width * .5)
        up = axis.cross(side).normalized() * (depth * .5)
        corners = (-side - up, side - up, side + up, -side + up)
        self.solid([start + corner for corner in corners], [end + corner for corner in corners],
                   swatch, top_swatch)

    def group(self, name, first_vertex):
        self.groups[name] = range(first_vertex, len(self.vertices))


def plinth(shape):
    first = len(shape.vertices)
    bottom = shape.loop(stone_profile(.98, .78, .025, 0.0))
    course = shape.loop(stone_profile(.989, .789, .033, .035))
    lip_base = shape.loop(stone_profile(1.0, .8, .027, .106))
    lip_top = shape.loop(stone_profile(1.0, .8, .027, .131))
    top_edge = shape.loop(stone_profile(.987, .787, .025, .146))
    inside = shape.loop(stone_profile(.877, .677, .025, .146))
    shape.polygon(bottom[::-1], "stone_base")
    shape.connect(bottom, course, ("stone_base",))
    shape.connect(course, lip_base, ("stone_side", "stone_light"))
    shape.connect(lip_base, lip_top, ("stone_light", "stone_side"))
    shape.connect(lip_top, top_edge, ("stone_light",))
    shape.connect(top_edge, inside, ("stone_coping",))
    shape.polygon(inside, "paving")

    # These joints maintain the uninterrupted rim while giving the coping scale.
    for sign in (-1, 1):
        for x in (-.60, -.20, .20, .60):
            shape.surface([(x - .004, .684 * sign, .1468), (x + .004, .684 * sign, .1468),
                           (x + .004, .782 * sign, .1468), (x - .004, .782 * sign, .1468)]
                          [::sign], "stone_joint")
        for y in (-.36, 0.0, .36):
            shape.surface([(.884 * sign, y - .005, .1468), (.982 * sign, y - .005, .1468),
                           (.982 * sign, y + .005, .1468), (.884 * sign, y + .005, .1468)]
                          [::sign], "stone_joint")
    for i, x in enumerate((-.65, -.32, 0.0, .32, .65)):
        for j, y in enumerate((-.47, -.16, .15, .46)):
            if (i + 2 * j) % 4:
                continue
            shape.surface([(x - .147, y - .138, .147), (x + .147, y - .138, .147),
                           (x + .147, y + .138, .147), (x - .147, y + .138, .147)], "paving_light")
    shape.group("Sandstone deck and pointing", first)


def structure(shape):
    first = len(shape.vertices)
    for x in (-.677, .677):
        for y in (-.477, .477):
            rings = (
                (.089, .146), (.082, .19), (.058, .213), (.046, .285),
                (.033, .99), (.039, 1.07), (.062, 1.123), (.071, 1.169),
            )
            previous = None
            for radius, z in rings:
                current = shape.loop(column_ring(x, y, radius, z))
                if previous is None:
                    shape.polygon(current[::-1], "iron_shadow")
                else:
                    shape.connect(previous, current, ("iron", "iron_edge", "iron_shadow", "iron"))
                previous = current
            shape.polygon(previous, "iron_edge")
            inward_x = x - math.copysign(.213, x)
            inward_y = y - math.copysign(.192, y)
            shape.beam((x, y, .96), (inward_x, y, 1.166), .030, .034, "iron")
            shape.beam((x, y, .96), (x, inward_y, 1.166), .030, .034, "iron")

    for x in (-.69, .69):
        shape.beam((x, -.505, 1.161), (x, .505, 1.161), .073, .082, "iron_shadow")
    for y in (-.49, .49):
        shape.beam((-.71, y, 1.163), (.71, y, 1.163), .075, .082, "iron")
    shape.group("Eight-sided ironwork and braces", first)

    first = len(shape.vertices)
    for x in (-.43, .43):
        shape.beam((x, .265, .17), (x, .265, .482), .048, .052, "iron")
        shape.beam((x, .473, .17), (x, .473, .754), .048, .052, "iron")
    for y in (.238, .314, .39, .466):
        shape.beam((-.552, y, .485), (.552, y, .485), .062, .046, "oak")
    for z in (.61, .685, .76):
        shape.beam((-.552, .477, z), (.552, .477, z), .035, .058, "oak_end")
    shape.group("Timber bench", first)


def roof(shape):
    first = len(shape.vertices)
    eaves = [Vector(point) for point in (
        (-.85, -.65, 1.218), (.85, -.65, 1.218),
        (.85, .65, 1.218), (-.85, .65, 1.218),
    )]
    west = Vector((-.336, 0, 1.599))
    east = Vector((.336, 0, 1.599))
    panels = (
        (eaves[0], eaves[1], west, east, ("slate_ash", "slate_blue", "slate_faded", "slate_ash")),
        (eaves[1], eaves[2], east, east, ("slate_blue", "slate_dark", "slate_ash")),
        (eaves[2], eaves[3], east, west, ("slate_blue", "slate_ash", "slate_dark", "slate_blue")),
        (eaves[3], eaves[0], west, west, ("slate_ash", "slate_faded", "slate_blue")),
    )
    for bottom_left, bottom_right, top_left, top_right, palette in panels:
        rows = 8 if top_left != top_right else 5
        upper_is_point = top_left == top_right
        for index in range(rows):
            left = index / rows
            right = (index + 1) / rows
            a = bottom_left.lerp(bottom_right, left)
            b = bottom_left.lerp(bottom_right, right)
            c = top_left.lerp(top_right, right)
            d = top_left.lerp(top_right, left)
            surface = (a, b, c) if upper_is_point else (a, b, c, d)
            shape.surface(surface, palette[index % len(palette)])
            if index:
                top = d.lerp(a, .09 if upper_is_point else .0)
                shape.beam(a.lerp(top, .027), top, .017, .014, "seam_edge")

        shape.beam(bottom_left, bottom_right, .036, .061, "seam_shadow")
        shape.beam(bottom_left.lerp(top_left, .025), top_left, .032, .027, "seam_edge")
    # Fascia and soffit are separate faces visible from the path.
    shape.surface(list(reversed([point - Vector((0, 0, .031)) for point in eaves])), "iron_shadow")
    ridge_bottom = [(-.365, -.038, 1.594), (.365, -.038, 1.594),
                    (.365, .038, 1.594), (-.365, .038, 1.594)]
    ridge_top = [(-.344, -.018, 1.65), (.344, -.018, 1.65),
                 (.344, .018, 1.65), (-.344, .018, 1.65)]
    shape.solid(ridge_bottom, ridge_top, "seam_edge", "ridge")
    shape.group("Hipped slate roof and standing seams", first)


def create_shelter():
    shape = ShelterMesh()
    plinth(shape)
    structure(shape)
    roof(shape)
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(shape.vertices, [], shape.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Blender corrected invalid shelter geometry")
    mesh.calc_loop_triangles()
    triangles = len(mesh.loop_triangles)
    if not 0 < triangles <= TRIANGLE_LIMIT or any(face.area < 1e-8 for face in mesh.loop_triangles):
        raise ValueError(f"Shelter triangle quality or budget failed ({triangles})")
    obj = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(obj)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    for name, vertices in shape.groups.items():
        obj.vertex_groups.new(name=name).add(list(vertices), 1.0, "REPLACE")

    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for face, swatch in zip(mesh.polygons, shape.swatches, strict=True):
        srgb = tuple(value / 255 for value in bytes.fromhex(PALETTE[swatch])) + (1.0,)
        for index in face.loop_indices:
            colors.data[index].color_srgb = srgb
    paint = bpy.data.materials.new("M_WS2ParkShelterPaint")
    paint.use_nodes = True
    nodes = paint.node_tree.nodes
    vertex_color = nodes.new("ShaderNodeVertexColor")
    vertex_color.layer_name = colors.name
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = .86
    paint.node_tree.links.new(vertex_color.outputs["Color"], shader.inputs["Base Color"])
    obj.data.materials.append(paint)
    return obj, triangles, set(shape.swatches)


def inspect_glb(path, triangles, swatches):
    content = path.read_bytes()
    magic, version, byte_count, json_size, chunk_type = struct.unpack_from("<4sIIII", content)
    if (magic, version, byte_count, chunk_type) != (b"glTF", 2, len(content), 0x4E4F534A):
        raise ValueError("Invalid GLB container")
    document = json.loads(content[20:20 + json_size])
    mesh, = document["meshes"]
    material, = document["materials"]
    primitive, = mesh["primitives"]
    if document.get("images") or document.get("textures"):
        raise ValueError("Shelter must have no texture dependency")
    accessors = document["accessors"]
    position = accessors[primitive["attributes"]["POSITION"]]
    color = accessors[primitive["attributes"]["COLOR_0"]]
    if accessors[primitive["indices"]]["count"] != triangles * 3 or position["count"] != color["count"]:
        raise ValueError("Exported GLB geometry or vertex colors differ from Blender")
    expected = ((-1.0, 0.0, -.8), (1.0, 1.65, .8))
    for actual, target in zip((position["min"], position["max"]), expected, strict=True):
        if any(abs(a - b) > 1e-5 for a, b in zip(actual, target, strict=True)):
            raise ValueError(f"Unexpected glTF Y-up bounds: {actual} / {target}")
    view = document["bufferViews"][color["bufferView"]]
    size = int(color["type"][-1]) * {5121: 1, 5123: 2, 5126: 4}[color["componentType"]]
    base = 28 + json_size + view.get("byteOffset", 0) + color.get("byteOffset", 0)
    step = view.get("byteStride", size)
    actual_colors = {content[base + i * step: base + i * step + size] for i in range(color["count"])}
    if len(actual_colors) != len(swatches):
        raise ValueError(f"Exported GLB swatches differ: {len(actual_colors)} / {len(swatches)}")
    return {
        "sha256": hashlib.sha256(content).hexdigest(),
        "gltfYUpBoundsMeters": {"min": position["min"], "max": position["max"]},
        "gltfMaterial": material["name"],
        "gltfVertexSwatches": len(actual_colors),
        "gltfVertices": position["count"],
    }


def preview_camera(scene):
    world = bpy.data.worlds.new("Warmer Damm neutral backdrop")
    world.color = (.047, .065, .053)
    scene.world = world
    camera = bpy.data.cameras.new("Shelter asset review")
    camera.type = "ORTHO"
    camera.ortho_scale = 3.45
    eye = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(eye)
    scene.camera = eye
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 760
    scene.render.resolution_y = 600
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.color_type = "VERTEX"
    shading.background_type = "WORLD"
    shading.show_shadows = True
    shading.show_cavity = False
    return eye


def aim_preview(eye, location, roll=0.0):
    eye.location = location
    eye.rotation_euler = (Vector((0, 0, .65)) - eye.location).to_track_quat("-Z", "Y").to_euler()
    eye.rotation_euler.rotate_axis("Z", roll)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="Destination Blender file")
    parser.add_argument("--glb", type=Path, required=True, help="Destination GLB file")
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--preview-directory", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    for path in (args.source, args.glb, args.report):
        path.parent.mkdir(parents=True, exist_ok=True)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    obj, triangles, swatches = create_shelter()
    bpy.ops.export_scene.gltf(
        filepath=str(args.glb), export_format="GLB", use_selection=True,
        export_vertex_color="NAME", export_vertex_color_name="WS2Color",
    )
    report = inspect_glb(args.glb, triangles, swatches)
    report.update({
        "asset": ASSET,
        "blender": bpy.app.version_string,
        "triangles": triangles,
        "dimensionsMeters": list(obj.dimensions),
        "sourceOrigin": list(obj.location),
        "materialSlots": len(obj.data.materials),
        "authoredPalette": {swatch: PALETTE[swatch] for swatch in sorted(swatches)},
    })
    eye = preview_camera(scene)
    aim_preview(eye, (3.4, -4.7, 3.8))
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(args.source))
    report["sourceSha256"] = hashlib.sha256(args.source.read_bytes()).hexdigest()

    if args.preview_directory:
        args.preview_directory.mkdir(parents=True, exist_ok=True)
        for name, location, roll in (
            ("shelter-detail", (3.4, -4.7, 3.8), 0.0),
            ("shelter-tactical", (.07, -.25, 6.2), -.27),
        ):
            aim_preview(eye, location, roll)
            scene.render.filepath = str(args.preview_directory / f"{name}.png")
            bpy.ops.render.render(write_still=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{ASSET}: verified {triangles} triangles and {report['gltfVertexSwatches']} vertex swatches", flush=True)


if __name__ == "__main__":
    main()
