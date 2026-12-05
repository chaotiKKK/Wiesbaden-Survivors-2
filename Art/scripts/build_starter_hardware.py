"""Build original color-painted WS2 hardware and matching transparent icons.

Run Blender in background mode with this script and --python-exit-code 1.
Pass --output-dir after -- to write a verification bake into a fresh folder.
"""

import argparse
import hashlib
import json
from math import cos, pi, sin, tau
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Vector


PALETTE = {
    "iron": "536272",
    "edge": "82949A",
    "graphite": "242F39",
    "rubber": "38434A",
    "bone": "D7CDA6",
    "copper": "BC754C",
    "copper_edge": "F4B16C",
    "olive": "667757",
    "moss": "9DAD75",
    "police": "667C9F",
    "rose": "D97A62",
    "wood": "9A5842",
    "wood_light": "C27B56",
    "teal": "327D80",
    "mint": "80D2B0",
    "violet": "776795",
    "lilac": "C6A0E8",
    "rescue": "BA4A38",
    "rescue_edge": "DF745C",
    "aqua": "4EB5BA",
    "foam": "A3E8D1",
    "brass": "C9AE6D",
    "deep_teal": "27494B",
    "field_ceramic": "425551",
    "optic_glass": "43A6BE",
}


class PaintMesh:
    """Closed faceted solids assembled into one triangulated painted mesh."""

    def __init__(self):
        self.vertices = []
        self.faces = []
        self.paint = []

    def face(self, points, swatch):
        for index in range(1, len(points) - 1):
            self.faces.append((points[0], points[index], points[index + 1]))
            self.paint.append(swatch)

    def loft(self, rings, lower, side, upper):
        """Join equally ordered sections, using opposite winding on end caps."""
        first = len(self.vertices)
        count = len(rings[0])
        for ring in rings:
            self.vertices.extend(ring)
        self.face(tuple(first + index for index in reversed(range(count))), lower)
        for level in range(len(rings) - 1):
            left = first + level * count
            right = left + count
            for index in range(count):
                following = (index + 1) % count
                color = side(level, index) if callable(side) else side
                self.face((left + index, left + following, right + following, right + index), color)
        last = first + (len(rings) - 1) * count
        self.face(tuple(range(last, last + count)), upper)

    def plate(self, x0, x1, y0, y1, z0, z1, color, trim=None, cut=0.014):
        """Chamfered rectangular plate with a contrasting raised edge."""
        c = min(cut, (x1 - x0) * 0.32, (y1 - y0) * 0.32)
        outline = (
            (x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c),
            (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c),
        )
        mid_x, mid_y = (x0 + x1) * 0.5, (y0 + y1) * 0.5
        rings = [
            tuple((mid_x + (x - mid_x) * shrink, mid_y + (y - mid_y) * shrink, z) for x, y in outline)
            for shrink, z in ((1.0, z0), (1.0, z1 - (z1 - z0) * 0.21), (0.91, z1))
        ]
        self.loft(rings, color, lambda level, index: trim if trim and level == 1 else color, color)

    def profile(self, outline, z0, z1, color, side=None):
        """An authored convex profile cut from a sheet of painted material."""
        rings = [[(x, y, z) for x, y in outline] for z in (z0, z1)]
        # Input coordinates can be authored from either side of the model.
        area = sum(ax * by - ay * bx for (ax, ay), (bx, by) in zip(outline, outline[1:] + outline[:1]))
        if area < 0:
            rings = [list(reversed(ring)) for ring in rings]
        self.loft(rings, color, side or color, color)

    def tube(self, sections, color, end=None, sides=8, y=0, z=0, side=None):
        """Faceted ornamental barrel or cartridge pointing along +X."""
        rings = [
            [(x, y + ry * cos(tau * index / sides), z + rz * sin(tau * index / sides))
             for index in range(sides)]
            for x, ry, rz in sections
        ]
        self.loft(rings, color, side or color, end or color)

    def handle(self, edge="rubber", width=0.046):
        foot = [(-0.078, -width), (-0.007, -width), (0.018, width), (-0.066, width)]
        shoulder = [(x + 0.044, y * 0.93) for x, y in foot]
        self.loft([[(x, y, -0.134) for x, y in foot], [(x, y, 0.042) for x, y in shoulder]],
                  "graphite", edge, "graphite")


def pistol():
    m = PaintMesh()
    m.handle()
    m.plate(-0.11, 0.205, -0.047, 0.047, 0.012, 0.090, "police", "edge")
    m.plate(-0.129, 0.222, -0.045, 0.045, 0.082, 0.126, "bone", "edge")
    m.plate(-0.119, -0.009, -0.040, 0.040, 0.126, 0.147, "police", "edge")
    m.plate(0.012, 0.073, -0.034, 0.034, 0.126, 0.137, "rose")
    m.tube([(0.216, 0.040, 0.028), (0.253, 0.036, 0.026)], "iron", "graphite", z=0.086)
    m.plate(0.163, 0.194, -0.010, 0.010, 0.122, 0.144, "brass")
    return m


def smg():
    m = PaintMesh()
    m.handle()
    m.profile(((-0.228, -0.058), (-0.048, -0.039), (-0.049, 0.009), (-0.215, 0.018)),
              0.057, 0.098, "graphite", "edge")
    m.plate(-0.246, -0.209, -0.063, 0.045, 0.041, 0.113, "rubber")
    m.plate(-0.085, 0.247, -0.062, 0.062, 0.002, 0.127, "iron", "edge")
    m.plate(-0.056, 0.128, -0.053, 0.014, 0.127, 0.144, "brass", "bone")
    m.plate(0.086, 0.168, -0.048, 0.048, -0.093, 0.004, "graphite")
    m.plate(0.135, 0.224, -0.049, 0.049, 0.127, 0.151, "graphite", "edge")
    m.tube([(0.24, 0.038, 0.039), (0.351, 0.030, 0.030)], "iron", "graphite", z=0.074)
    m.plate(0.276, 0.340, -0.040, 0.040, 0.036, 0.111, "brass")
    for x in (0.143, 0.171, 0.199):
        m.profile(((x, -0.043), (x + 0.009, -0.043), (x + 0.024, 0.032), (x + 0.015, 0.032)),
                  0.151, 0.156, "brass")
    return m


def shotgun():
    m = PaintMesh()
    m.handle("wood", 0.045)
    m.profile(((-0.235, -0.086), (-0.188, -0.093), (0.010, -0.037), (0.028, 0.034),
               (-0.184, 0.077), (-0.235, 0.061)), 0.026, 0.093, "wood", "wood_light")
    m.plate(-0.042, 0.168, -0.074, 0.074, 0.018, 0.111, "copper", "copper_edge")
    m.plate(0.075, 0.118, -0.057, 0.057, 0.111, 0.130, "bone")
    for side in (-1, 1):
        m.tube([(0.116, 0.033, 0.033), (0.487, 0.027, 0.025),
                (0.524, 0.029, 0.030)], "graphite", "copper", y=side * 0.042, z=0.084)
        m.tube([(0.495, 0.033, 0.031), (0.529, 0.035, 0.033)], "copper", "graphite",
               y=side * 0.042, z=0.084)
    m.plate(0.175, 0.303, -0.077, 0.077, 0.025, 0.109, "wood", "wood_light")
    return m


def chaingun():
    m = PaintMesh()
    m.handle("rubber", 0.055)
    m.plate(-0.155, 0.145, -0.092, 0.092, -0.020, 0.161, "teal", "mint")
    m.plate(-0.058, 0.062, -0.129, -0.069, -0.037, 0.117, "graphite", "edge")
    m.plate(-0.091, 0.054, -0.062, 0.062, 0.161, 0.190, "iron", "edge")
    m.tube([(0.13, 0.096, 0.081), (0.194, 0.102, 0.087), (0.231, 0.089, 0.076)],
           "iron", "edge", sides=10, z=0.079)
    for index in range(6):
        angle = tau * index / 6
        m.tube([(0.204, 0.020, 0.020), (0.394, 0.017, 0.017),
                (0.426, 0.020, 0.020)], "graphite", "iron",
               sides=6, y=0.065 * cos(angle), z=0.079 + 0.052 * sin(angle))
    m.tube([(0.354, 0.096, 0.078), (0.389, 0.098, 0.079)], "teal", "mint", sides=10, z=0.079)
    m.plate(0.005, 0.050, -0.046, 0.047, 0.190, 0.198, "mint")
    return m


def sniper():
    m = PaintMesh()
    m.handle("rubber", 0.042)

    # Separate the shoulder rest, cheek piece and optic in the top-down silhouette.
    m.profile(((-0.281, -0.051), (-0.217, -0.063), (-0.151, -0.048), (-0.045, -0.021),
               (-0.045, 0.021), (-0.151, 0.048), (-0.217, 0.063), (-0.281, 0.051)),
              0.012, 0.077, "field_ceramic", "deep_teal")
    m.profile(((-0.286, -0.055), (-0.262, -0.064), (-0.247, -0.050),
               (-0.247, 0.050), (-0.262, 0.064), (-0.286, 0.055)),
              0.006, 0.091, "rubber", "graphite")
    m.plate(-0.235, -0.110, -0.043, 0.043, 0.073, 0.106, "graphite", "iron")

    housing = ("graphite", "deep_teal", "field_ceramic", "graphite")
    m.tube([(-0.084, 0.043, 0.040), (-0.039, 0.059, 0.051), (0.115, 0.059, 0.051),
            (0.248, 0.046, 0.039), (0.306, 0.026, 0.026)],
           "graphite", sides=8, z=0.073, side=lambda level, index: housing[level])
    for sign in (-1, 1):
        flank = ((0.006, 0.043), (0.071, 0.060), (0.202, 0.050),
                 (0.240, 0.034), (0.111, 0.040), (0.049, 0.034))
        m.profile(tuple((x, sign * y) for x, y in flank), 0.087, 0.106, "teal", "deep_teal")

    jacket = ("deep_teal", "graphite", "iron", "graphite", "deep_teal")
    m.tube([(0.244, 0.036, 0.033), (0.293, 0.035, 0.031), (0.333, 0.023, 0.023),
            (0.392, 0.022, 0.022), (0.524, 0.020, 0.020), (0.564, 0.024, 0.023)],
           "graphite", sides=8, z=0.078, side=lambda level, index: jacket[level])
    crown = ("graphite", "iron", "deep_teal", "edge", "graphite", "rubber")
    m.tube([(0.527, 0.024, 0.024), (0.555, 0.033, 0.030), (0.603, 0.031, 0.031),
            (0.622, 0.026, 0.026), (0.629, 0.025, 0.025), (0.629, 0.016, 0.016),
            (0.613, 0.013, 0.013)],
           "graphite", sides=10, z=0.078, side=lambda level, index: crown[level])

    for x in (-0.018, 0.112):
        m.profile(((x, -0.027), (x + 0.036, -0.027), (x + 0.036, 0.027), (x, 0.027)),
                  0.117, 0.161, "graphite", "iron")
    optic = ("deep_teal", "iron", "graphite", "deep_teal", "teal", "graphite")
    m.tube([(-0.091, 0.026, 0.025), (-0.074, 0.032, 0.030), (-0.032, 0.023, 0.023),
            (0.095, 0.024, 0.023), (0.151, 0.042, 0.040), (0.190, 0.040, 0.039),
            (0.187, 0.028, 0.028)],
           "graphite", "optic_glass", sides=8, z=0.171, side=lambda level, index: optic[level])
    return m


def railgun():
    m = PaintMesh()
    m.handle()
    m.profile(((-0.163, -0.093), (-0.073, -0.126), (0.112, -0.092), (0.201, -0.061),
               (0.187, 0.064), (0.089, 0.104), (-0.128, 0.086)), 0.016, 0.138, "violet", "graphite")
    m.plate(-0.116, 0.114, -0.061, 0.061, 0.138, 0.176, "graphite", "edge")
    m.plate(-0.084, 0.047, -0.035, 0.035, 0.174, 0.188, "lilac", "bone")
    for side in (-1, 1):
        rail = [(0.107, side * 0.041), (0.171, side * 0.077), (0.530, side * 0.118),
                (0.583, side * 0.083), (0.540, side * 0.060), (0.279, side * 0.040)]
        m.profile(tuple(rail), 0.052, 0.125, "iron", "graphite")
        m.profile(((0.242, side * 0.049), (0.460, side * 0.075), (0.499, side * 0.097),
                   (0.251, side * 0.068)), 0.125, 0.138, "lilac")
        m.profile(((0.509, side * 0.066), (0.537, side * 0.112), (0.583, side * 0.084),
                   (0.563, side * 0.069)), 0.124, 0.149, "mint")
    m.tube([(0.109, 0.049, 0.045), (0.202, 0.051, 0.045),
            (0.226, 0.035, 0.031)], "violet", "mint", z=0.088)
    return m


def loeschwasser():
    m = PaintMesh()
    m.handle("rubber", 0.043)

    # Short hose coupling and cast valve body. The hand stays at the old zero pivot.
    rear = ("graphite", "brass", "rubber")
    m.tube([(-0.170, 0.035, 0.035), (-0.155, 0.046, 0.046),
            (-0.138, 0.046, 0.046), (-0.119, 0.037, 0.037)],
           "graphite", sides=10, z=0.072, side=lambda level, index: rear[level])
    body = ("iron", "rescue_edge", "rescue", "rescue", "iron", "graphite")
    m.tube([(-0.129, 0.040, 0.038), (-0.102, 0.053, 0.049),
            (-0.069, 0.061, 0.059), (0.046, 0.061, 0.059),
            (0.099, 0.052, 0.047), (0.129, 0.047, 0.041), (0.158, 0.034, 0.033)],
           "graphite", sides=10, z=0.072, side=lambda level, index: body[level])

    # The mouth folds back to a recessed bore. The exit center stays at (31.2, 0, 7.6) cm.
    nozzle = ("brass", "iron", "aqua", "iron", "graphite", "edge", "iron", "graphite", "graphite")
    m.tube([(0.140, 0.038, 0.039), (0.165, 0.038, 0.039), (0.180, 0.034, 0.034),
            (0.213, 0.034, 0.034), (0.248, 0.042, 0.042), (0.289, 0.055, 0.053),
            (0.312, 0.051, 0.049), (0.312, 0.035, 0.034), (0.298, 0.030, 0.030),
            (0.266, 0.025, 0.025)],
           "graphite", sides=12, z=0.076, side=lambda level, index: nozzle[level])

    m.plate(-0.094, -0.035, -0.032, 0.032, 0.116, 0.152, "graphite", "iron")
    m.plate(-0.077, 0.072, -0.019, 0.019, 0.141, 0.177, "rescue_edge", "brass", cut=0.010)
    for sign in (-1, 1):
        m.profile(((-0.073, sign * 0.043), (0.044, sign * 0.043),
                   (0.020, sign * 0.056), (-0.062, sign * 0.056)),
                  0.094, 0.103, "aqua")
    return m


WEAPONS = {build.__name__: build for build in (pistol, smg, shotgun, chaingun, sniper, railgun, loeschwasser)}


def rgb(swatch):
    color = PALETTE[swatch]
    return tuple(int(color[index:index + 2], 16) / 255 for index in (0, 2, 4)) + (1.0,)


def make_actor(name, shape, material):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(shape.vertices, [], shape.faces)
    mesh.update()
    if mesh.validate() or len(mesh.polygons) > 650:
        raise ValueError(f"{name} has invalid geometry or exceeds 650 triangles")
    mesh.materials.append(material)
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    mesh.color_attributes.render_color_index = 0
    uv = mesh.uv_layers.new(name="UVMap")
    for polygon, swatch in zip(mesh.polygons, shape.paint, strict=True):
        for loop_index in polygon.loop_indices:
            colors.data[loop_index].color_srgb = rgb(swatch)
            x, y, _ = mesh.vertices[mesh.loops[loop_index].vertex_index].co
            uv.uv[loop_index].vector = ((x + 0.33) / 1.05, (y + 0.18) / 0.36)
    actor = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(actor)
    actor["Grip pivot"] = "Origin (0, 0, 0)"
    actor["Frame"] = "+X forward, +Z up. Model units are meters."
    return actor


def child(element, name):
    return next(item for item in element.elems if item.id == name)


def verify_fbx(path, shape):
    root, _ = parse_fbx.parse(str(path))
    objects = child(root, b"Objects")
    settings = {item.props[0]: item.props[-1]
                for item in child(child(root, b"GlobalSettings"), b"Properties70").elems}
    expected_axes = {b"UpAxis": 2, b"UpAxisSign": 1, b"FrontAxis": 1, b"FrontAxisSign": -1,
                     b"CoordAxis": 0, b"CoordAxisSign": 1, b"UnitScaleFactor": 1.0}
    if any(settings.get(key) != value for key, value in expected_axes.items()):
        raise ValueError(f"Changed FBX axes or units in {path.name}")
    for kind in (b"Geometry", b"Model", b"Material"):
        if sum(item.id == kind for item in objects.elems) != 1:
            raise ValueError(f"Expected one FBX {kind!r} in {path.name}")
    transformations = {
        item.props[0]: item.props[4:] for item in child(child(objects, b"Model"), b"Properties70").elems
    }
    for transform, expected in ((b"Lcl Translation", (0, 0, 0)), (b"Lcl Rotation", (0, 0, 0)),
                                (b"Lcl Scaling", (1, 1, 1))):
        if any(abs(a - b) > 1e-5 for a, b in zip(transformations.get(transform, expected), expected, strict=True)):
            raise ValueError(f"Grip pivot transform was changed in {path.name}")
    geometry = child(objects, b"Geometry")
    vertices = child(geometry, b"Vertices").props[0]
    topology = child(geometry, b"PolygonVertexIndex").props[0]
    if len(vertices) != len(shape.vertices) * 3 or len(topology) != len(shape.faces) * 3:
        raise ValueError(f"Changed vertices or triangular topology of {path.name}")
    actual_bounds = [[min(vertices[axis::3]) for axis in range(3)],
                     [max(vertices[axis::3]) for axis in range(3)]]
    expected_bounds = [[min(point[axis] for point in shape.vertices) * 100 for axis in range(3)],
                       [max(point[axis] for point in shape.vertices) * 100 for axis in range(3)]]
    if any(abs(a - b) > 1e-3 for actual, expected in zip(actual_bounds, expected_bounds, strict=True)
           for a, b in zip(actual, expected, strict=True)):
        raise ValueError(f"FBX scale or direction differs from the Blender model for {path.name}: {actual_bounds}")
    colors = child(geometry, b"LayerElementColor")
    if child(colors, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError(f"Missing per-corner paint in {path.name}")
    table = child(colors, b"Colors").props[0]
    mapping = child(colors, b"ReferenceInformationType").props[0]
    indices = child(colors, b"ColorIndex").props[0] if mapping == b"IndexToDirect" else range(len(table) // 4)
    palette = set()
    for value in indices:
        palette.add(tuple(round(channel * 255) for channel in table[value * 4:value * 4 + 4]))
    painted = {tuple(round(channel * 255) for channel in rgb(swatch)) for swatch in shape.paint}
    if len(indices) != len(topology) or painted != palette:
        raise ValueError(f"Corner paint changed in {path.name} ({len(painted)}, {len(palette)})")
    return {"triangles": len(shape.faces), "paint_colors": len(palette), "bounds_cm": actual_bounds}


def frame(camera, points, direction, fill):
    rotation = (-direction).to_track_quat("-Z", "Y")
    inverse = rotation.inverted()
    view = [inverse @ Vector(point) for point in points]
    low = [min(point[axis] for point in view) for axis in range(3)]
    high = [max(point[axis] for point in view) for axis in range(3)]
    center = rotation @ Vector(tuple((a + b) * 0.5 for a, b in zip(low, high, strict=True)))
    camera.rotation_euler = rotation.to_euler()
    camera.location = center + direction.normalized() * 3
    camera.data.ortho_scale = max(high[0] - low[0], high[1] - low[1]) / fill


def verify_icon(path):
    image = bpy.data.images.load(str(path), check_existing=False)
    try:
        width, height = image.size
        if (width, height, image.channels) != (256, 256, 4):
            raise ValueError(f"Wrong icon dimensions or alpha channel in {path.name}")
        alpha = image.pixels[3::4]
        occupied = [index for index, pixel in enumerate(alpha) if pixel > 0.5]
        columns = [index % width for index in occupied]
        rows = [index // width for index in occupied]
        margin = min(min(columns), width - 1 - max(columns), min(rows), height - 1 - max(rows))
        if len(occupied) < 1350 or margin < 13 or any(alpha[i] != 0 for i in (0, width - 1, -width, -1)):
            raise ValueError(f"Icon has insufficient coverage, transparent padding, or space in {path.name}")
        return {"opaque_pixels": len(occupied), "padding_px": margin}
    finally:
        bpy.data.images.remove(image)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--only", choices=WEAPONS, help="Bake a single candidate into the verification folder")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    if args.only and not args.output_dir:
        parser.error("--only requires a separate --output-dir for the candidate")
    project = Path(__file__).resolve().parents[2]
    if args.output_dir:
        output = args.output_dir.resolve()
        output.mkdir(parents=True, exist_ok=False)
        meshes = icons = source = output
    else:
        meshes = project / "Art/Export/Weapons/Starter"
        icons = project / "Art/Textures/Weapons/Starter"
        source = project / "Art/Source"
        for path in (meshes, icons, source):
            path.mkdir(parents=True, exist_ok=True)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = scene.render.resolution_y = 256
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.view_settings.view_transform = "Standard"
    scene.display.render_aa = "32"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.color_type = "VERTEX"
    shading.show_cavity = True
    shading.cavity_type = "BOTH"
    shading.curvature_ridge_factor = 1.13
    shading.curvature_valley_factor = 0.7
    shading.show_shadows = True

    material = bpy.data.materials.new("WS2 corner paint")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = "WS2Color"
    shader = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = 0.72
    camera = bpy.data.objects.new("Inventory portrait", bpy.data.cameras.new("Stock preview"))
    camera.data.type = "ORTHO"
    bpy.context.collection.objects.link(camera)
    scene.camera = camera

    actors = []
    results = {}
    selected = {args.only: WEAPONS[args.only]} if args.only else WEAPONS
    for weapon_id, build in selected.items():
        shape = build()
        name = f"SM_WS2Starter_{weapon_id}"
        actor = make_actor(name, shape, material)
        bpy.ops.object.select_all(action="DESELECT")
        actor.select_set(True)
        bpy.context.view_layer.objects.active = actor
        fbx = meshes / f"{name}.fbx"
        bpy.ops.export_scene.fbx(
            filepath=str(fbx), use_selection=True, object_types={"MESH"},
            axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
            apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
            bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
            mesh_smooth_type="FACE", colors_type="SRGB", prioritize_active_color=True,
        )
        result = verify_fbx(fbx, shape)
        frame(camera, shape.vertices, Vector((-0.36, -0.72, 1.50)), 0.74)
        icon = icons / f"T_WS2Starter_{weapon_id}.png"
        scene.render.filepath = str(icon)
        bpy.ops.render.render(write_still=True)
        result.update(verify_icon(icon))
        result.update(mesh_sha256=digest(fbx), sprite_sha256=digest(icon))
        results[weapon_id] = result
        actor.hide_render = True
        actors.append(actor)
        print(f"WS2_STARTER_OK {weapon_id} {json.dumps(result)}", flush=True)

    for index, actor in enumerate(actors):
        actor.hide_render = False
        actor.location = ((index % 4 - 1.5) * 0.97, (0.55 - index // 4) * 0.53, 0)
    points = [tuple(vertex.co + actor.location) for actor in actors for vertex in actor.data.vertices]
    frame(camera, points, Vector((0.24, -0.70, 1.65)), 0.86)
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 920
    scene.render.filepath = "//starter_hardware.png"
    scene["Source"] = "Original WiesbadenSurvivors2 game art, built locally in Blender."
    path = source / "starter_hardware.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(path), compress=True)
    if args.output_dir:
        (output / "verification.json").write_text(
            json.dumps({"weapons": results, "source_sha256": digest(path)}, indent=2) + "\n",
            encoding="utf-8",
        )
    print(f"WS2_STARTER_HARDWARE_PASS {len(results)} matching meshes and transparent icons", flush=True)


if __name__ == "__main__":
    main()
