"""Build and validate the painted Jugendstil promenade lantern for Warmer Damm."""

import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Vector


ASSET = "SM_Warmerdamm_PromenadeLamp"
HEIGHT = 3.34
RADIUS = 0.225
PALETTE = {
    "iron_shadow": "21292A",
    "iron_face": "313A38",
    "iron_ridge": "50544A",
    "stone_side": "665F51",
    "stone_crown": "837661",
    "bronze_shadow": "4B5143",
    "bronze_edge": "777558",
    "patina_shadow": "3D5047",
    "patina_face": "53645A",
    "amber_lower": "A56F44",
    "amber_glass": "CB9557",
    "amber_light": "E3B875",
}


def linear_color(swatch):
    channels = [value / 255.0 for value in bytes.fromhex(PALETTE[swatch])]
    return tuple(value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
                 for value in channels) + (1.0,)


class LanternGeometry:
    def __init__(self):
        self.vertices = []
        self.faces = []
        self.swatches = []
        self.groups = {}

    def ring(self, points):
        first = len(self.vertices)
        self.vertices.extend(points)
        return tuple(range(first, len(self.vertices)))

    def face(self, indices, swatch):
        self.faces.append(indices)
        self.swatches.append(swatch)

    def skin(self, lower, upper, colors):
        for index, swatch in enumerate(colors):
            successor = (index + 1) % len(lower)
            self.face((lower[index], lower[successor], upper[successor], upper[index]), swatch)

    def revolved(self, name, profiles, bottom, top):
        first = len(self.vertices)
        rings = [self.ring(octagon(radius, height)) for height, radius, _ in profiles]
        self.face(rings[0][::-1], bottom)
        for lower, upper, (_, _, color) in zip(rings, rings[1:], profiles[1:]):
            palette = [color] * 8 if isinstance(color, str) else list(color) * 4
            self.skin(lower, upper, palette)
        self.face(rings[-1], top)
        self.groups[name] = range(first, len(self.vertices))


def octagon(radius, height):
    return [(math.cos(index * math.tau / 8) * radius,
             math.sin(index * math.tau / 8) * radius, height) for index in range(8)]


def add_glazing_bars(geometry):
    first = len(geometry.vertices)
    dark = ["iron_shadow", "iron_face", "bronze_edge", "iron_face"]
    for index in range(8):
        angle = index * math.tau / 8
        out = Vector((math.cos(angle), math.sin(angle), 0.0))
        across = Vector((-out.y, out.x, 0.0))
        sections = []
        for height, radius, width in ((2.866, .132, .008), (2.949, .179, .007),
                                      (3.101, .220, .006), (3.192, .167, .006)):
            location = out * radius + Vector((0.0, 0.0, height))
            sections.append(geometry.ring(
                [tuple(location + out * depth + across * flange)
                 for depth, flange in ((-.005, -width), (.004, -width), (.004, width), (-.005, width))]
            ))
        geometry.face(sections[0][::-1], "iron_face")
        for lower, upper in zip(sections, sections[1:]):
            geometry.skin(lower, upper, dark)
        geometry.face(sections[-1], "bronze_edge")
    geometry.groups["Eight cast glazing bars"] = range(first, len(geometry.vertices))


def make_lantern():
    geometry = LanternGeometry()
    iron = ("iron_face", "iron_ridge")
    bronze = ("bronze_shadow", "bronze_edge")
    amber = ("amber_glass", "amber_light")
    patina = ("patina_shadow", "patina_face")
    geometry.revolved("Sandstone footing and cast base", (
        (0.000, .137, None), (.032, .153, "stone_side"), (.074, .153, "stone_side"),
        (.080, .142, "stone_crown"), (.088, .112, "stone_crown"),
        (.105, .112, "iron_shadow"), (.133, .116, iron),
        (.231, .075, iron), (.298, .066, "iron_shadow"),
    ), "stone_side", "iron_face")
    geometry.revolved("Tapered column with bronze collars", (
        (.280, .062, None), (.320, .067, "iron_face"), (.348, .070, bronze),
        (.520, .050, iron), (1.730, .041, iron),
        (2.563, .035, "iron_ridge"), (2.580, .051, "iron_ridge"),
        (2.605, .051, bronze), (2.623, .042, "iron_shadow"),
        (2.688, .048, iron), (2.786, .101, iron),
    ), "iron_shadow", "iron_face")
    geometry.revolved("Lantern cup and faceted amber panes", (
        (2.754, .074, None), (2.814, .129, "iron_ridge"),
        (2.850, .128, "iron_shadow"),
        (2.865, .123, "amber_lower"), (2.943, .175, "amber_lower"),
        (3.081, .214, amber),
        (3.105, RADIUS, "bronze_shadow"), (3.117, RADIUS, "bronze_edge"),
        (3.125, .212, "patina_shadow"), (3.193, .160, amber),
    ), "iron_shadow", "amber_glass")
    geometry.revolved("Patinated hip roof and bronze finial", (
        (3.187, .160, None), (3.200, .164, "bronze_shadow"),
        (3.207, .160, "bronze_edge"), (3.241, .123, patina),
        (3.266, .077, patina), (3.278, .042, "patina_face"),
        (3.290, .026, "bronze_shadow"), (3.302, .027, bronze),
        (3.318, .021, "bronze_edge"), (HEIGHT, .009, "bronze_edge"),
    ), "patina_shadow", "bronze_edge")
    add_glazing_bars(geometry)

    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(geometry.vertices, [], geometry.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Blender corrected invalid lantern geometry")
    mesh.calc_loop_triangles()
    triangles = len(mesh.loop_triangles)
    if triangles > 900 or any(triangle.area < 1e-9 for triangle in mesh.loop_triangles):
        raise ValueError(f"Unexpected lantern triangle budget or area: {triangles}")
    lamp = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(lamp)
    for name, vertices in geometry.groups.items():
        lamp.vertex_groups.new(name=name).add(list(vertices), 1.0, "REPLACE")

    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for face, swatch in zip(mesh.polygons, geometry.swatches, strict=True):
        for loop_index in face.loop_indices:
            colors.data[loop_index].color = linear_color(swatch)
    paint = bpy.data.materials.new("M_WS2PromenadeLampPaint")
    paint.use_nodes = True
    shader = paint.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = 0.78
    vertex_color = paint.node_tree.nodes.new("ShaderNodeVertexColor")
    vertex_color.layer_name = colors.name
    paint.node_tree.links.new(vertex_color.outputs["Color"], shader.inputs["Base Color"])
    mesh.materials.append(paint)
    lamp.select_set(True)
    bpy.context.view_layer.objects.active = lamp
    return lamp, triangles


def inspect_glb(path, triangles):
    raw = path.read_bytes()
    magic, version, byte_count, json_size, chunk_type = struct.unpack_from("<4sIIII", raw)
    if (magic, version, byte_count, chunk_type) != (b"glTF", 2, len(raw), 0x4E4F534A):
        raise ValueError("Invalid GLB container")
    document = json.loads(raw[20:20 + json_size])
    mesh, = document["meshes"]
    primitive, = mesh["primitives"]
    material, = document["materials"]
    if primitive.get("mode", 4) != 4 or document.get("images") or document.get("textures"):
        raise ValueError("Lantern export must contain one texture-free triangle primitive")
    accessors = document["accessors"]
    position = accessors[primitive["attributes"]["POSITION"]]
    color = accessors[primitive["attributes"]["COLOR_0"]]
    if accessors[primitive["indices"]]["count"] != 3 * triangles or color["count"] != position["count"]:
        raise ValueError("Lantern export geometry or color count changed")
    expected_bounds = ((-RADIUS, 0.0, -RADIUS), (RADIUS, HEIGHT, RADIUS))
    for observed, expected in zip((position["min"], position["max"]), expected_bounds, strict=True):
        if any(abs(actual - target) > 1e-5 for actual, target in zip(observed, expected, strict=True)):
            raise ValueError(f"Unexpected GLB bounds: {observed}")
    view = document["bufferViews"][color["bufferView"]]
    channel_bytes = {5121: 1, 5123: 2, 5126: 4}[color["componentType"]]
    vector_bytes = channel_bytes * int(color["type"][-1])
    stride = view.get("byteStride", vector_bytes)
    start = 28 + json_size + view.get("byteOffset", 0) + color.get("byteOffset", 0)
    exported_swatches = {
        raw[start + index * stride:start + index * stride + vector_bytes]
        for index in range(color["count"])
    }
    if len(exported_swatches) != len(PALETTE):
        raise ValueError("Lantern COLOR_0 lost part of the authored paint palette")
    return {
        "sha256": hashlib.sha256(raw).hexdigest(),
        "gltfYUpBoundsMeters": {"min": position["min"], "max": position["max"]},
        "gltfMaterial": material["name"],
        "gltfVertexSwatches": len(exported_swatches),
        "vertices": position["count"],
    }


def review_camera(scene):
    scene.world = bpy.data.worlds.new("Neutral park")
    scene.world.color = (.047, .065, .053)
    data = bpy.data.cameras.new("Lantern review")
    data.type = "ORTHO"
    eye = bpy.data.objects.new(data.name, data)
    scene.collection.objects.link(eye)
    scene.camera = eye
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.studiolight_rotate_z = .2
    shading.color_type = "VERTEX"
    shading.background_type = "WORLD"
    shading.show_shadows = True
    shading.show_cavity = False
    return eye


def set_view(eye, location, target, span):
    eye.location = location
    eye.rotation_euler = (Vector(target) - eye.location).to_track_quat("-Z", "Y").to_euler()
    eye.data.ortho_scale = span


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--glb", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--preview-directory", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    for output in (args.source, args.glb, args.report):
        output.parent.mkdir(parents=True, exist_ok=True)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    lamp, triangles = make_lantern()
    bpy.ops.export_scene.gltf(filepath=str(args.glb), export_format="GLB", use_selection=True,
                              export_vertex_color="NAME", export_vertex_color_name="WS2Color")
    report = inspect_glb(args.glb, triangles)
    report.update({
        "asset": ASSET,
        "blender": bpy.app.version_string,
        "triangles": triangles,
        "materialSlots": len(lamp.data.materials),
        "blenderBoundsMeters": {"min": [-RADIUS, -RADIUS, 0.0], "max": [RADIUS, RADIUS, HEIGHT]},
        "expectedUnrealBoundsCm": {"min": [-22.5, -22.5, 0.0], "max": [22.5, 22.5, 334.0]},
        "authoredPaletteSrgb": PALETTE,
    })
    eye = review_camera(scene)
    scene.render.resolution_x = 420
    scene.render.resolution_y = 760
    set_view(eye, (5.0, -6.5, 4.1), (0, 0, 1.67), 4.0)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(args.source))
    report["sourceSha256"] = hashlib.sha256(args.source.read_bytes()).hexdigest()

    if args.preview_directory:
        args.preview_directory.mkdir(parents=True, exist_ok=True)
        for name, dimensions, location, target, span in (
            ("lamp-detail", (420, 760), (5.0, -6.5, 4.1), (0, 0, 1.67), 4.0),
            ("lamp-crown", (600, 540), (1.5, -2.0, 4.3), (0, 0, 3.08), .68),
            ("lamp-tactical", (440, 440), (.0349, 0, 7.07), (0, 0, 3.07), .72),
        ):
            scene.render.resolution_x, scene.render.resolution_y = dimensions
            set_view(eye, location, target, span)
            scene.render.filepath = str(args.preview_directory / f"{name}.png")
            bpy.ops.render.render(write_still=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{ASSET}: verified {triangles} triangles and {report['gltfVertexSwatches']} exported swatches", flush=True)


if __name__ == "__main__":
    main()
