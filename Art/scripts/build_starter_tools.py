"""Build the original hand-held tools, sound props and dart for WS2."""

import argparse
from array import array
from hashlib import sha256
import json
from math import cos, pi, sin, tau
from pathlib import Path
import shutil
import sys

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from bake_tank_armored import child


PALETTE = {
    "iron": "29343B", "shadow": "1A242C", "steel": "7B9399", "edge": "CDD5C7",
    "dark_red": "5A2D35", "lacquer": "A55047", "cloth": "4C3035",
    "dark_teal": "27485A", "teal": "3E7581", "light_teal": "74A6A4",
    "amber": "EBC274", "brass": "B47F43", "dark_brass": "72513B",
    "ceramic": "DED2AF", "blue": "43BFED", "blue_white": "A7F3FF",
    "purple": "865D9F", "plum": "4F385D", "lilac": "D1ACDC",
    "orange": "C66C3D", "rust": "834537", "apricot": "E29568",
    "flight_red": "CA3D3B", "flight_light": "E86D52", "flight_shadow": "8C2C36",
}
SCREEN_SIZE = 256
CAMERA_DIRECTION = Vector((-0.36, -0.72, 1.50)).normalized()


class Prop:
    def __init__(self):
        self.points = []
        self.faces = []
        self.swatches = []

    def face(self, corners, color):
        self.faces.append(tuple(corners))
        self.swatches.append(color)

    def rings(self, layers, colors, cap):
        """Join corresponding loops and keep the surface swatch per face."""
        size = len(layers[0])
        first = len(self.points)
        self.points.extend(vertex for layer in layers for vertex in layer)
        self.face(reversed(range(first, first + size)), cap)
        for level, color in enumerate(colors):
            layer = first + level * size
            for i in range(size):
                j = (i + 1) % size
                self.face((layer + i, layer + j, layer + size + j, layer + size + i),
                          color(i) if callable(color) else color)
        last = first + size * (len(layers) - 1)
        self.face(range(last, last + size), cap)

    def plate(self, outline, bottom, top, side, cap):
        # The vertical rings wind counterclockwise around Z.
        self.rings([[(x, y, z) for x, y in outline] for z in (bottom, top)], [side], cap)

    def box(self, x, y, z, dx, dy, dz, chamfer, side, cap):
        x0, x1 = x - dx / 2, x + dx / 2
        y0, y1 = y - dy / 2, y + dy / 2
        c = min(chamfer, dx * 0.24, dy * 0.24)
        outline = [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c),
                   (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]
        self.plate(outline, z - dz / 2, z + dz / 2, side, cap)

    def tube(self, route, colors, cap, sides=8):
        centers = [Vector((x, y, z)) for x, y, z, _, _ in route]
        loops = []
        for i, center in enumerate(centers):
            forward = (centers[min(i + 1, len(route) - 1)] - centers[max(i - 1, 0)]).normalized()
            transverse = Vector((0, 0, 1)).cross(forward)
            if transverse.length_squared < 0.01:
                transverse = Vector((1, 0, 0)).cross(forward)
            transverse.normalize()
            upward = forward.cross(transverse)
            width, height = route[i][3:]
            loops.append([center + width * cos(k * tau / sides) * transverse +
                          height * sin(k * tau / sides) * upward for k in range(sides)])
        self.rings(loops, colors, cap)

    def shaft(self, x0, x1, y, z, width, height, side, cap, bevel=0.012, sides=8):
        self.tube([(x0, y, z, width * 0.76, height * 0.76),
                   (x0 + bevel, y, z, width, height),
                   (x1 - bevel, y, z, width, height),
                   (x1, y, z, width * 0.76, height * 0.76)], [side, cap, side], side, sides)

    def link(self, x, y, z, heading, color, upright=False):
        direction = Vector((cos(heading), sin(heading), 0))
        transverse = Vector((0, 0, 1)) if upright else Vector((-direction.y, direction.x, 0))
        thickness = direction.cross(transverse)
        loops = []
        for index in range(8):
            theta = index * tau / 8
            out = cos(theta) * direction + sin(theta) * transverse
            center = Vector((x, y, z)) + (0.020 * cos(theta) * direction + 0.013 * sin(theta) * transverse)
            loops.append([center + 0.0046 * (cos(angle) * out + sin(angle) * thickness)
                          for angle in (0, pi / 2, pi, 3 * pi / 2)])
        first = len(self.points)
        self.points.extend(vertex for loop in loops for vertex in loop)
        for index in range(8):
            for k in range(4):
                a = first + index * 4
                b = first + ((index + 1) % 8) * 4
                j = (k + 1) % 4
                self.face((a + k, b + k, b + j, a + j), color)


def nunchaku():
    p = Prop()
    for x0, x1, y0, y1 in ((-0.098, 0.205, -0.018, -0.018), (0.457, 0.282, 0.189, 0.017)):
        def at(t, r):
            return (x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, 0.012, r, r)
        p.tube([at(t, width) for t, width in (
            (0, .024), (.07, .030), (.17, .027), (.48, .026), (.54, .031),
            (.74, .034), (.87, .033), (.96, .029), (1, .019),
        )], ["dark_brass", "amber", "cloth", "dark_red", "lacquer",
            "dark_red", "brass", "iron"], "iron", 7)
        for t in (0.26, 0.34, 0.42):
            p.tube([at(t - .017, .0275), at(t + .017, .0275)], ["lacquer"], "cloth", 7)
    for index, (x, y) in enumerate(((0.215, -.018), (0.238, -.013), (0.259, -.001), (0.278, .015))):
        p.link(x, y, 0.021, .42, "amber" if index % 2 else "steel", bool(index % 2))
    return p


def tesla():
    p = Prop()
    p.shaft(-.092, .150, .0, .0, .047, .040, "shadow", "dark_teal")
    p.box(.080, .0, .022, .194, .129, .082, .019, "dark_teal", "teal")
    p.box(.057, .0, .070, .127, .073, .019, .012, "dark_brass", "brass")
    p.box(.084, .0, .086, .071, .042, .014, .007, "blue", "blue_white")
    for sign in (-1, 1):
        y = sign * .052
        p.tube([(.120, y, .020, .029, .032), (.176, y, .026, .035, .033),
                (.210, sign * .075, .029, .023, .024), (.314, sign * .091, .035, .024, .022),
                (.362, sign * .081, .044, .027, .023), (.399, sign * .052, .056, .016, .018)],
               ["dark_teal", "ceramic", "steel", "brass", "amber"], "blue_white", 6)
        for x in (.217, .246, .274):
            p.box(x, sign * (.075 + (x - .217) * .18), .052, .018, .049, .028, .005, "iron", "ceramic")
    p.tube([(.216, 0, .030, .012, .013), (.260, 0, .044, .046, .034),
            (.321, 0, .046, .031, .027), (.361, 0, .056, .006, .008)],
           ["dark_teal", "blue", "blue_white"], "blue", 6)
    return p


def musiknoten():
    p = Prop()
    p.shaft(-.101, .103, -.021, -.016, .029, .028, "plum", "purple")
    p.tube([(-.092, 0, .039, .014, .012), (-.045, .007, .042, .018, .016),
            (.046, .016, .046, .029, .024), (.178, .019, .049, .030, .030),
            (.281, .021, .049, .045, .039), (.371, .026, .051, .093, .080),
            (.395, .027, .051, .099, .087), (.404, .027, .051, .079, .066),
            (.373, .027, .051, .063, .051)],
           ["amber", "brass", "dark_brass", "brass", "amber", "dark_brass",
            "amber", "dark_brass"], "shadow", 10)
    p.tube([(.188, .010, .023, .020, .020), (.241, -.060, .023, .019, .019),
            (.229, -.127, .022, .018, .017), (.148, -.156, .021, .017, .017),
            (.066, -.128, .023, .018, .018), (.029, -.060, .029, .020, .020),
            (.039, .008, .032, .020, .020)],
           ["dark_brass", "brass", "amber", "amber", "brass", "dark_brass"], "brass", 7)
    p.box(.078, -.056, .044, .167, .074, .055, .013, "plum", "purple")
    for i in range(3):
        p.box(.029 + .050 * i, -.051, .082 + (i == 1) * .007,
              .028, .046, .023, .007, "dark_brass", "lilac")
    return p


def wrench():
    p = Prop()
    p.shaft(-.104, .236, 0, 0, .037, .023, "shadow", "steel")
    p.box(.036, 0, .017, .226, .095, .044, .018, "dark_teal", "teal")
    p.box(.031, .0, .041, .150, .032, .012, .006, "shadow", "dark_teal")
    for x in (-.053, .108):
        p.box(x, .0, .048, .025, .043, .010, .004, "dark_brass", "amber")
    jaw = [(.152, -.026), (.223, -.048), (.272, -.083), (.336, -.104),
           (.418, -.074), (.446, -.043), (.427, -.024), (.361, -.046),
           (.318, -.026), (.307, .006), (.336, .041), (.415, .046),
           (.431, .073), (.390, .104), (.320, .104), (.262, .073),
           (.218, .042), (.152, .028)]
    p.plate(jaw, -.018, .031, "shadow", "steel")
    p.plate([(.335, -.057), (.425, -.043), (.427, -.024), (.361, -.046),
             (.329, -.031), (.323, -.042)], .031, .037, "steel", "edge")
    p.plate([(.328, .039), (.385, .046), (.415, .046), (.430, .073),
             (.403, .067), (.344, .057)], .031, .037, "steel", "edge")
    p.box(.262, .011, .034, .036, .057, .010, .005, "iron", "light_teal")
    return p


def sonic():
    p = Prop()
    p.shaft(-.082, .132, 0, -.009, .039, .029, "plum", "dark_teal")
    p.box(.065, 0, .015, .222, .126, .078, .020, "dark_teal", "plum")
    p.box(.040, 0, .060, .093, .067, .007, .008, "purple", "lilac")
    # A wide twin resonator silhouette provides a clear side-to-side rhythm.
    for sign in (-1, 1):
        y = sign * .070
        p.tube([(.138, y, .026, .039, .039), (.192, y, .026, .057, .046),
                (.231, y, .026, .057, .046), (.303, y, .027, .074, .060),
                (.355, y, .027, .072, .058), (.366, y, .027, .056, .044),
                (.343, y, .027, .026, .024)],
               ["shadow", "purple", "plum", "steel", "lilac", "shadow"], "purple", 8)
        for x in (.227, .253, .279):
            p.box(x, y, .069 + (x - .227) * .23, .015, .060, .014, .004, "iron", "steel")
    for i in range(3):
        p.box(.130 + .039 * i, 0, .064, .017, .021, .013, .004, "dark_teal", "blue" if i == 1 else "purple")
    return p


def ratschlaege():
    p = Prop()
    p.shaft(-.101, .125, 0, -.015, .032, .032, "shadow", "dark_red")
    p.box(-.024, -.012, .017, .129, .111, .066, .017, "rust", "orange")
    p.box(-.027, -.011, .055, .087, .056, .012, .007, "shadow", "ceramic")
    p.tube([(.031, 0, .022, .052, .046), (.097, 0, .030, .060, .052),
            (.191, 0, .042, .077, .061), (.284, 0, .055, .114, .081),
            (.335, 0, .062, .137, .089), (.363, 0, .064, .137, .089),
            (.365, 0, .064, .109, .065), (.311, 0, .061, .075, .047)],
           ["iron", "rust", "orange", "apricot", "rust", "ceramic", "shadow"], "shadow", 10)
    p.box(.195, 0, .106, .097, .047, .013, .006, "shadow", "ceramic")
    for sign in (-1, 1):
        p.box(.234, .077 * sign, .097, .082, .021, .017, .004, "dark_red", "rust")
    return p


def hammer():
    p = Prop()
    p.shaft(-.110, .319, 0, .004, .030, .027, "shadow", "dark_brass")
    p.shaft(-.096, .100, 0, .004, .046, .037, "rust", "orange")
    for x in (-.072, -.030, .013, .054):
        p.box(x, 0, .024, .016, .085, .034, .006, "iron", "dark_red")
    p.box(.275, 0, .029, .153, .237, .132, .025, "shadow", "steel")
    p.box(.276, 0, .097, .117, .153, .016, .012, "dark_teal", "iron")
    p.box(.283, 0, .106, .076, .086, .010, .007, "brass", "amber")
    for sign in (-1, 1):
        p.box(.273, sign * .113, .022, .166, .056, .123, .020, "iron", "steel")
        p.box(.273, sign * .137, .022, .136, .028, .099, .012, "steel", "edge")
        p.box(.272, sign * .101, .094, .050, .030, .018, .005, "iron", "orange")
    return p


def dart():
    prop = Prop()

    def knurl(index):
        return "amber" if index % 2 == 0 else "brass"

    # Local +X is the point. Keep the throwing pinch on the knurled barrel at the origin.
    profile = (
        (-.155, .0036, "flight_shadow"), (-.148, .0052, "flight_red"),
        (-.135, .0052, "dark_red"), (-.127, .0045, "iron"),
        (-.067, .0045, "steel"), (-.057, .0081, "iron"),
        (-.049, .0105, "dark_brass"), (-.037, .0132, "brass"),
        (-.025, .0142, knurl), (-.016, .0127, "dark_brass"),
        (-.011, .0142, knurl), (.003, .0142, "amber"),
        (.010, .0127, "dark_brass"), (.015, .0142, knurl),
        (.031, .0142, "brass"), (.040, .0123, "amber"),
        (.053, .0105, "brass"), (.066, .0070, "edge"),
        (.074, .0042, "steel"), (.117, .0028, "edge"),
        (.135, .0005, "edge"),
    )
    prop.tube([(x, 0, 0, radius, radius) for x, radius, _ in profile],
              [color for _, _, color in profile[:-1]], "edge", 10)

    # A shallow crease and swatches distinguish the four thin molded flights under oblique light.
    outline = [(-.154, .0035), (-.055, .0048), (-.102, .028), (-.126, .048),
               (-.146, .046), (-.154, .027)]
    colors = ("flight_shadow", "flight_red", "flight_light", "flight_light", "flight_red", "flight_red")
    for quarter in range(4):
        angle = pi / 8 + quarter * pi / 2
        outward = Vector((0, cos(angle), sin(angle)))
        across = Vector((0, -sin(angle), cos(angle)))
        first = len(prop.points)
        sides = len(outline)
        for sign in (-1, 1):
            prop.points.extend(Vector((x, 0, 0)) + radius * outward + sign * .0009 * across
                               for x, radius in outline)
        for index in range(sides):
            following = (index + 1) % sides
            prop.face((first + index, first + following, first + sides + following, first + sides + index),
                      "flight_shadow")
        for face, sign in enumerate((-1, 1)):
            ridge = len(prop.points)
            prop.points.append(Vector((-.124, 0, 0)) + .019 * outward + sign * .0024 * across)
            for index, color in enumerate(colors):
                current = first + face * sides + index
                following = first + face * sides + (index + 1) % sides
                prop.face((current, following, ridge) if sign > 0 else (following, current, ridge), color)
    return prop


MODELS = {
    "nunchaku": nunchaku, "tesla": tesla, "musiknoten": musiknoten, "wrench": wrench,
    "sonic": sonic, "ratschlaege": ratschlaege, "hammer": hammer, "dart": dart,
}


def make_object(identity, prop, material, collection):
    asset = f"SM_WS2Starter_{identity}"
    mesh = bpy.data.meshes.new(asset)
    mesh.from_pydata(prop.points, [], prop.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError(f"{asset} required topology repairs")
    mesh.calc_loop_triangles()
    triangles = [tuple(triangle.vertices) for triangle in mesh.loop_triangles]
    swatches = [prop.swatches[triangle.polygon_index] for triangle in mesh.loop_triangles]
    mesh.clear_geometry()
    mesh.from_pydata(prop.points, [], triangles)
    mesh.update()
    if mesh.validate() or len(triangles) > 650:
        raise ValueError(f"{asset} has invalid geometry or {len(triangles)} > 650 triangles")
    color_data = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = color_data
    uv = mesh.uv_layers.new(name="UV0")
    for face, surface in zip(mesh.polygons, swatches, strict=True):
        rgb = tuple(int(PALETTE[surface][i:i+2], 16) / 255 for i in (0, 2, 4))
        for loop in face.loop_indices:
            point = mesh.vertices[mesh.loops[loop].vertex_index].co
            color_data.data[loop].color_srgb = (*rgb, 1.0)
            uv.uv[loop].vector = ((point.x + .12) / .62, (point.y + .18) / .36)
    mesh.materials.append(material)
    obj = bpy.data.objects.new(asset, mesh)
    collection.objects.link(obj)
    obj["Forward"] = "+X"
    obj["Pivot"] = "Grip, in local metres"
    return obj, triangles


def set_camera(camera, obj):
    basis = (-CAMERA_DIRECTION).to_track_quat("-Z", "Y").to_matrix()
    right, up = basis.col[0], basis.col[1]
    points = [obj.matrix_world @ vert.co for vert in obj.data.vertices]
    lateral = [point.dot(right) for point in points]
    vertical = [point.dot(up) for point in points]
    focus = (min(lateral) + max(lateral)) * .5 * right + (min(vertical) + max(vertical)) * .5 * up
    camera.location = focus + CAMERA_DIRECTION * 2.0
    camera.rotation_euler = basis.to_euler()
    camera.data.ortho_scale = max(max(lateral) - min(lateral), max(vertical) - min(vertical)) / .74


def icon_alpha(path):
    image = bpy.data.images.load(str(path), check_existing=False)
    pixels = array("f", [0]) * (SCREEN_SIZE * SCREEN_SIZE * 4)
    if tuple(image.size) != (SCREEN_SIZE, SCREEN_SIZE) or image.channels != 4:
        raise ValueError(f"{path.name} is not {SCREEN_SIZE}px RGBA")
    image.pixels.foreach_get(pixels)
    bpy.data.images.remove(image)
    occupied = [i for i, alpha in enumerate(pixels[3::4]) if alpha > .45]
    if not occupied:
        raise ValueError(f"{path.name} has a blank alpha mask")
    xs = [i % SCREEN_SIZE for i in occupied]
    ys = [i // SCREEN_SIZE for i in occupied]
    bounds = min(xs), min(ys), max(xs), max(ys)
    ratio = len(occupied) / (SCREEN_SIZE * SCREEN_SIZE)
    if bounds[0] < 24 or bounds[1] < 24 or bounds[2] > 231 or bounds[3] > 231 or not .045 <= ratio <= .62:
        raise ValueError(f"{path.name} cropped or too sparse: {bounds}, coverage {ratio:.3f}")
    return bounds, round(ratio, 5)


def export_and_verify(obj, triangles, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"MESH"}, axis_forward="Y", axis_up="Z",
        global_scale=1.0, apply_unit_scale=False, apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=True, bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="SRGB", prioritize_active_color=True,
    )
    model, _ = parse_fbx.parse(str(path))
    properties = child(child(model, b"GlobalSettings"), b"Properties70")
    axes = {prop.props[0]: prop.props[-1] for prop in properties.elems}
    expected = {b"UpAxis": 2, b"UpAxisSign": 1, b"FrontAxis": 1, b"FrontAxisSign": -1,
                b"CoordAxis": 0, b"CoordAxisSign": 1, b"UnitScaleFactor": 1.0}
    if any(axes.get(key) != value for key, value in expected.items()):
        raise ValueError(f"{obj.name} has unexpected FBX axes or units")
    objects = child(model, b"Objects")
    geometry = child(objects, b"Geometry")
    coordinates = child(geometry, b"Vertices").props[0]
    corners = child(geometry, b"PolygonVertexIndex").props[0]
    actual_faces = [tuple(corners[i:i + 2]) + (-corners[i + 2] - 1,) for i in range(0, len(corners), 3)]
    expected_coordinates = [point * 100 for vertex in obj.data.vertices for point in vertex.co]
    if actual_faces != triangles or any(abs(actual - source) > .001 for actual, source in
                                        zip(coordinates, expected_coordinates, strict=True)):
        raise ValueError(f"{obj.name} lost its original topology or grip position in export")
    uv = child(geometry, b"LayerElementUV")
    if len(child(uv, b"UVIndex").props[0]) != len(corners):
        raise ValueError(f"{obj.name} lost UV0 coordinates")
    color = child(geometry, b"LayerElementColor")
    raw = child(color, b"Colors").props[0]
    swatch_count = len(set(zip(raw[0::4], raw[1::4], raw[2::4], raw[3::4])))
    if (swatch_count < 3 or child(color, b"MappingInformationType").props[0] != b"ByPolygonVertex"
            or len([elem for elem in objects.elems if elem.id == b"Material"]) != 1):
        raise ValueError(f"{obj.name} lost its corner palette or single material slot")
    return swatch_count


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", type=Path, required=True)
    parser.add_argument("--evidence", type=Path, required=True)
    parser.add_argument("--weapon", choices=MODELS, help="Build and publish a single weapon's FBX and sprite")
    opts = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    root, evidence = opts.project.resolve(), opts.evidence.resolve()
    if not (root / "WiesbadenSurvivors2.uproject").is_file():
        raise ValueError("Select the WiesbadenSurvivors2 repository")
    evidence.mkdir(parents=True, exist_ok=False)
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = scene.render.resolution_y = SCREEN_SIZE
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.view_settings.view_transform = "Standard"
    scene.display.render_aa = "16"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.color_type = "VERTEX"
    shading.show_shadows = False
    shading.show_cavity = True
    shading.cavity_type = "BOTH"
    shading.curvature_ridge_factor = .6
    shading.curvature_valley_factor = 1.25
    material = bpy.data.materials.new("WS2 Starter tool paint")
    material.use_nodes = True
    tint = material.node_tree.nodes.new("ShaderNodeVertexColor")
    tint.layer_name = "WS2Color"
    surface = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(tint.outputs["Color"], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = .70
    prop_collection = bpy.data.collections.new("Editable starter tool models")
    scene.collection.children.link(prop_collection)
    camera = bpy.data.objects.new("Sprite camera", bpy.data.cameras.new("256px orthographic"))
    scene.collection.objects.link(camera)
    camera.data.type = "ORTHO"
    scene.camera = camera

    identities = (opts.weapon,) if opts.weapon else tuple(MODELS)
    models = [make_object(identity, MODELS[identity](), material, prop_collection) for identity in identities]
    staged = []
    report = {}
    for identity, (obj, triangles) in zip(identities, models, strict=True):
        fbx = evidence / f"{obj.name}.fbx"
        png = evidence / f"T_WS2Starter_{identity}.png"
        swatches = export_and_verify(obj, triangles, fbx)
        size = [(min(v.co[i] for v in obj.data.vertices), max(v.co[i] for v in obj.data.vertices)) for i in range(3)]
        rear_limit, forward_min = (-.17, .12) if identity == "dart" else (-.15, .18)
        if not rear_limit <= size[0][0] < 0 < forward_min <= size[0][1] <= .55:
            raise ValueError(f"{obj.name} violates the grip or forward bounds: {size}")
        for other, _ in models:
            other.hide_render = other is not obj
        set_camera(camera, obj)
        scene.render.filepath = str(png)
        bpy.ops.render.render(write_still=True)
        bounds, coverage = icon_alpha(png)
        report[identity] = {"triangles": len(triangles), "material_slots": 1, "corner_swatches": swatches,
                            "bounds_m": size, "sprite_bounds_px": bounds, "sprite_opaque_fraction": coverage,
                            "fbx_sha256": sha256(fbx.read_bytes()).hexdigest(),
                            "sprite_sha256": sha256(png.read_bytes()).hexdigest()}
        staged.extend([(fbx, "Art/Export/Weapons/Starter"), (png, "Art/Textures/Weapons/Starter")])
        print(f"WS2_STARTER_TOOL_OK {identity} triangles={len(triangles)} palette={swatches} alpha={coverage}", flush=True)

    if opts.weapon:
        scene.render.filepath = f"//T_WS2Starter_{opts.weapon}.png"
        bpy.ops.wm.save_as_mainfile(filepath=str(evidence / f"starter_{opts.weapon}.blend"), compress=True)
    else:
        for index, (obj, _) in enumerate(models):
            obj.hide_render = False
            obj.location = ((index % 4) * .72 - 1.07, (.5 - index // 4) * .60, 0.0)
        camera.location = CAMERA_DIRECTION * 4.0
        camera.rotation_euler = (-CAMERA_DIRECTION).to_track_quat("-Z", "Y").to_euler()
        camera.data.ortho_scale = 3.6
        scene.render.filepath = "//starter_tools.png"
        source = evidence / "starter_tools.blend"
        bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)
        staged.append((source, "Art/Source"))
    for path, relative_dir in staged:
        destination = root / relative_dir / path.name
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, destination)
    (evidence / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_STARTER_TOOLS_READY props={len(models)} report={evidence / 'report.json'}", flush=True)


if __name__ == "__main__":
    main()
