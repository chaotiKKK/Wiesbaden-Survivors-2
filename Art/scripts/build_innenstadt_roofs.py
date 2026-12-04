"""Build three Gründerzeit roof blocks for the Innenstadt arena in Blender."""

import argparse
from hashlib import sha256
import json
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from bake_tank_armored import child
from build_starter_tools import Prop
from ws2_common import reset_scene


ROOT = Path(__file__).resolve().parents[2]
EXPORT = ROOT / "Art" / "Export" / "Arena" / "Innenstadt"
SOURCE = ROOT / "Art" / "Source" / "innenstadt_roofs.blend"
HALF_WIDTH = 2.4
HALF_DEPTH = 1.6
MIN_UV_AREA = 1e-8

PALETTE = {
    "plinth": "504940", "sandstone": "877561", "trim": "A99478",
    "window": "2E343A", "warm_window": "695440", "masonry": "76594B",
    "recess": "37383B", "slate_shadow": "3D454F", "slate": "505A68",
    "slate_light": "626C78", "tile_shadow": "593831", "tile": "754A40",
    "tile_light": "88594B", "copper": "5D6561", "court_stone": "6C655B",
}


def rectangle(half_width, half_depth, height):
    return [(-half_width, -half_depth, height), (half_width, -half_depth, height),
            (half_width, half_depth, height), (-half_width, half_depth, height)]


def block(prop, x, y, z0, z1, width, depth, side, top=None):
    outline = [(px + x, py + y) for px, py, _ in rectangle(width / 2, depth / 2, z0)]
    prop.plate(outline, z0, z1, side, top or side)


def roof_band(prop, outer, inner, colors):
    first = len(prop.points)
    prop.points.extend(outer)
    prop.points.extend(inner)
    for i, color in enumerate(colors):
        j = (i + 1) % 4
        prop.face((first + i, first + j, first + j + 4, first + i + 4), color)


def base(prop):
    block(prop, 0, 0, 0, .23, 4.8, 3.2, "plinth", "court_stone")


def street_window(prop, coordinate, sign, height, short_side, lit):
    if short_side:
        block(prop, sign * 2.327, coordinate, height, height + .50, .043, .43, "trim")
        block(prop, sign * 2.35, coordinate, height + .07, height + .44, .025, .29,
              "warm_window" if lit else "window")
    else:
        block(prop, coordinate, sign * 1.527, height, height + .50, .43, .043, "trim")
        block(prop, coordinate, sign * 1.55, height + .07, height + .44, .29, .025,
              "warm_window" if lit else "window")


def facade(prop, upper):
    for sign in (-1, 1):
        for i, x in enumerate((-1.66, -.56, .56, 1.66)):
            street_window(prop, x, sign, .52, False, i == 2 and sign < 0)
            if upper:
                street_window(prop, x, sign, 1.48, False, i == 0 and sign > 0)
        for y in (-.85, 0, .85):
            street_window(prop, y, sign, 1.48 if upper else .52, True, False)


def closed_building(prop):
    base(prop)
    block(prop, 0, 0, .22, 2.56, 4.64, 3.04, "sandstone")
    block(prop, 0, 0, 1.18, 1.29, 4.72, 3.12, "plinth", "trim")
    block(prop, 0, 0, 2.49, 2.69, 4.8, 3.2, "trim", "plinth")
    facade(prop, upper=True)


def chimney(prop, x, y, start, upper):
    block(prop, x, y, start, upper - .09, .30, .32, "masonry")
    block(prop, x, y, upper - .10, upper, .42, .42, "plinth", "trim")
    block(prop, x, y, upper - .005, upper + .018, .22, .22, "recess")


def hipped_roof(prop, width, depth, ridge, low, high):
    first = len(prop.points)
    prop.points.extend(rectangle(width, depth, low) + [(-ridge, 0, high), (ridge, 0, high)])
    for corners, color in (
        ((0, 1, 5, 4), "slate_light"), ((1, 2, 5), "slate"),
        ((2, 3, 4, 5), "slate_shadow"), ((3, 0, 4), "slate"),
    ):
        prop.face((first + index for index in corners), color)


def slate_roof():
    prop = Prop()
    closed_building(prop)
    roof_band(prop, rectangle(2.33, 1.53, 2.67), rectangle(2.04, 1.03, 3.13),
              ("slate", "slate_shadow", "slate_shadow", "slate"))
    hipped_roof(prop, 2.04, 1.03, 1.43, 3.13, 3.53)
    block(prop, 0, 0, 3.49, 3.58, 2.88, .16, "slate", "copper")
    chimney(prop, -.92, -.41, 3.27, 3.69)
    chimney(prop, .78, .43, 3.26, 3.60)
    return prop


def gable_roof(prop, half_width, half_depth, low, high):
    # Broad bands across the long slopes keep the shape readable from bird's eye.
    for side in (-1, 1):
        colors = (("tile", "tile_light", "tile") if side < 0
                  else ("tile_shadow", "tile", "tile_shadow"))
        for i, color in enumerate(colors):
            u, v = i / 3, (i + 1) / 3
            ya, yb = (half_depth * side * (1 - t) for t in (u, v))
            za, zb = (low + (high - low) * t for t in (u, v))
            first = len(prop.points)
            prop.points.extend([(-half_width, ya, za), (half_width, ya, za),
                                (half_width, yb, zb), (-half_width, yb, zb)])
            face = tuple(range(first, first + 4))
            prop.face(face if side < 0 else reversed(face), color)
    for side in (-1, 1):
        x = half_width * side
        first = len(prop.points)
        prop.points.extend([(x, -half_depth, low), (x, half_depth, low), (x, 0, high)])
        face = tuple(range(first, first + 3))
        prop.face(face if side > 0 else reversed(face), "sandstone")


def tile_roof():
    prop = Prop()
    closed_building(prop)
    gable_roof(prop, 2.34, 1.55, 2.68, 3.73)
    block(prop, 0, 0, 3.69, 3.77, 4.69, .14, "tile_shadow", "tile_light")
    for y in (-1.52, 1.52):
        block(prop, 0, y, 2.64, 2.74, 4.69, .14, "tile_shadow", "copper")
    chimney(prop, 1.17, .30, 3.46, 3.92)
    for x in (-1.34, -.45):
        block(prop, x, -.72, 3.17, 3.35, .37, .34, "tile_shadow", "slate")
    return prop


def court_roof():
    prop = Prop()
    base(prop)
    # A low rear courtyard is visibly open from above. Its base fills the block footprint.
    for y in (-1.115, 1.115):
        block(prop, 0, y, .21, 2.28, 4.64, .81, "sandstone")
    for x in (-1.82, 1.82):
        block(prop, x, 0, .21, 2.28, 1.0, 1.42, "sandstone")
    block(prop, 0, 0, .22, .29, 2.64, 1.42, "recess", "court_stone")
    for x in (-.79, 0, .79):
        block(prop, x, 0, .285, .31, .68, 1.02, "court_stone", "plinth")
    facade(prop, upper=False)
    outer = rectangle(2.40, 1.60, 2.31)
    ridge = rectangle(1.95, 1.18, 2.98)
    inner = rectangle(1.28, .68, 2.34)
    roof_band(prop, rectangle(2.32, 1.52, 2.25), outer, ("trim", "trim", "trim", "trim"))
    roof_band(prop, outer, ridge, ("slate_light", "slate", "slate_shadow", "slate"))
    roof_band(prop, ridge, inner, ("slate_shadow", "slate", "slate_light", "slate"))
    roof_band(prop, inner, rectangle(1.28, .68, 2.13), ("recess", "recess", "recess", "recess"))
    for x, y in ((-1.89, -.80), (1.91, .86)):
        chimney(prop, x, y, 2.55, 3.11)
    return prop


def make_object(name, prop, material, scene):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(prop.points, [], prop.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError(f"{name} required geometry repairs")
    mesh.calc_loop_triangles()
    triangles = [tuple(triangle.vertices) for triangle in mesh.loop_triangles]
    swatches = [prop.swatches[triangle.polygon_index] for triangle in mesh.loop_triangles]
    mesh.clear_geometry()
    mesh.from_pydata(prop.points, [], triangles)
    mesh.update()
    if mesh.validate() or not 300 <= len(triangles) <= 1600 or any(face.area < 1e-8 for face in mesh.polygons):
        raise ValueError(f"{name} has invalid geometry or triangle count {len(triangles)}")

    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    mesh.color_attributes.render_color_index = 0
    uv = mesh.uv_layers.new(name="UV0")
    offsets = (HALF_WIDTH, HALF_DEPTH, 0)
    uv_size = 2 * HALF_WIDTH
    for face, swatch in zip(mesh.polygons, swatches, strict=True):
        color = PALETTE[swatch]
        rgb = tuple(int(color[i:i + 2], 16) / 255 for i in (0, 2, 4))
        # A top projection collapses the UVs of vertical walls. Drop the
        # dominant normal axis so each face has a well-defined tangent basis.
        normal = face.normal
        dominant = max(range(3), key=lambda axis: abs(normal[axis]))
        u_axis, v_axis = (dominant + 1) % 3, (dominant + 2) % 3
        for loop in face.loop_indices:
            point = mesh.vertices[mesh.loops[loop].vertex_index].co
            colors.data[loop].color_srgb = (*rgb, 1.)
            u = (point[u_axis] + offsets[u_axis]) / uv_size
            v = (point[v_axis] + offsets[v_axis]) / uv_size
            uv.uv[loop].vector = (u if normal[dominant] > 0 else 1 - u, v)
    mesh.calc_tangents(uvmap=uv.name)
    if any(not (loop.tangent.length_squared > .99 and abs(loop.bitangent_sign) == 1) for loop in mesh.loops):
        raise ValueError(f"{name} has a missing tangent basis for at least one corner")
    mesh.free_tangents()
    mesh.materials.append(material)
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    obj["Pivot"] = "Centred at ground level in local metres"
    return obj, triangles, sorted(set(swatches))


def export_and_verify(obj, triangles, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"MESH"}, axis_forward="Y", axis_up="Z",
        global_scale=1.0, apply_unit_scale=False, apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=True, bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="SRGB", prioritize_active_color=True, mesh_smooth_type="FACE",
    )
    root, _ = parse_fbx.parse(str(path))
    properties = child(child(root, b"GlobalSettings"), b"Properties70")
    axes = {prop.props[0]: prop.props[-1] for prop in properties.elems}
    expected_axes = {b"UpAxis": 2, b"UpAxisSign": 1, b"FrontAxis": 1, b"FrontAxisSign": -1,
                     b"CoordAxis": 0, b"CoordAxisSign": 1, b"UnitScaleFactor": 1.0}
    if any(axes.get(key) != value for key, value in expected_axes.items()):
        raise ValueError(f"{obj.name} has unexpected FBX axes or units")

    objects = child(root, b"Objects")
    geometry = child(objects, b"Geometry")
    coordinates = child(geometry, b"Vertices").props[0]
    corners = child(geometry, b"PolygonVertexIndex").props[0]
    actual_faces = [tuple(corners[i:i + 2]) + (-corners[i + 2] - 1,) for i in range(0, len(corners), 3)]
    expected_coordinates = [point * 100 for vertex in obj.data.vertices for point in vertex.co]
    if actual_faces != triangles or any(abs(actual - source) > .001 for actual, source in
                                        zip(coordinates, expected_coordinates, strict=True)):
        raise ValueError(f"{obj.name} lost its original topology or pivot in export")

    uv = child(geometry, b"LayerElementUV")
    uv_coordinates = child(uv, b"UV").props[0]
    uv_indices = child(uv, b"UVIndex").props[0]
    uv_pairs = list(zip(uv_coordinates[::2], uv_coordinates[1::2], strict=True))
    if len(uv_indices) != len(corners) or child(uv, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError(f"{obj.name} lost its corner UV0 coordinates")
    minimum_uv_area = float("inf")
    for i in range(0, len(uv_indices), 3):
        a, b, c = (uv_pairs[index] for index in uv_indices[i:i + 3])
        area = abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * .5
        if not area > MIN_UV_AREA:
            raise ValueError(f"{obj.name} exported a degenerate UV on triangle {i // 3}")
        minimum_uv_area = min(minimum_uv_area, area)

    smoothing = child(geometry, b"LayerElementSmoothing")
    if (child(smoothing, b"MappingInformationType").props[0] != b"ByPolygon"
            or len(child(smoothing, b"Smoothing").props[0]) != len(triangles)):
        raise ValueError(f"{obj.name} lost its face smoothing data")

    color = child(geometry, b"LayerElementColor")
    raw = child(color, b"Colors").props[0]
    swatch_count = len(set(zip(raw[0::4], raw[1::4], raw[2::4], raw[3::4])))
    if (swatch_count < 3 or child(color, b"MappingInformationType").props[0] != b"ByPolygonVertex"
            or len([elem for elem in objects.elems if elem.id == b"Material"]) != 1):
        raise ValueError(f"{obj.name} lost its corner palette or single material slot")
    return swatch_count, minimum_uv_area


def describe(obj, triangles, swatches, path):
    points = [vert.co for vert in obj.data.vertices]
    low = [round(min(point[i] for point in points), 4) for i in range(3)]
    high = [round(max(point[i] for point in points), 4) for i in range(3)]
    if low != [-HALF_WIDTH, -HALF_DEPTH, 0] or high[:2] != [HALF_WIDTH, HALF_DEPTH]:
        raise ValueError(f"{obj.name} exceeds the ground-centred building envelope: {low}, {high}")
    fbx_colors, minimum_uv_area = export_and_verify(obj, triangles, path)
    return {
        "fbx": str(path.relative_to(ROOT)), "sha256": sha256(path.read_bytes()).hexdigest(),
        "triangles": len(triangles), "bounds_m": {"min": low, "max": high},
        "pivot_m": [0, 0, 0], "color_domain": "CORNER", "color_attribute": "WS2Color",
        "fbx_swatches": fbx_colors, "material_slot": obj.data.materials[0].name,
        "minimum_fbx_uv_area": minimum_uv_area, "fbx_smoothing": "ByPolygon",
        "palette_srgb": {swatch: f"#{PALETTE[swatch]}" for swatch in swatches},
    }


def material():
    mat = bpy.data.materials.new("M_WS2InnenstadtRoofVertexColor")
    mat.diffuse_color = (.38, .36, .34, 1)
    mat.use_nodes = True
    color = mat.node_tree.nodes.new("ShaderNodeVertexColor")
    color.layer_name = "WS2Color"
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = .85
    mat.node_tree.links.new(color.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def arrange_for_review(scene, objects, preview):
    for offset, obj in zip((-5.8, 0, 5.8), objects, strict=True):
        obj.location.x = offset
    camera = bpy.data.cameras.new("Roof Review")
    eye = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(eye)
    eye.location = (0, -1.2, 15)
    eye.rotation_euler = Vector((0, 1.2, -15)).to_track_quat("-Z", "Y").to_euler()
    camera.type = "ORTHO"
    camera.ortho_scale = 19
    scene.camera = eye
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 508
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.light = "FLAT"
    shading.color_type = "VERTEX"
    shading.background_type = "WORLD"
    shading.show_shadows = False
    shading.show_cavity = False
    if preview:
        scene.render.filepath = str(preview)
        bpy.ops.render.render(write_still=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--preview", type=Path, help="Optional review PNG in scratch")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    scene = reset_scene()
    mat = material()
    objects = []
    assets = {}
    for label, factory in (("Slate", slate_roof), ("Tile", tile_roof), ("Court", court_roof)):
        name = f"SM_Innenstadt_Roof{label}"
        obj, triangles, swatches = make_object(name, factory(), mat, scene)
        objects.append(obj)
        assets[name] = describe(obj, triangles, swatches, EXPORT / f"{name}.fbx")
    arrange_for_review(scene, objects, args.preview)
    args.report.write_text(json.dumps({"blender": bpy.app.version_string, "assets": assets}, indent=2) + "\n",
                           encoding="utf-8")


if __name__ == "__main__":
    main()
