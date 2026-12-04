"""Build and validate the Marktturm guardian. Local +X is its attack direction."""

import argparse
from hashlib import sha256
import json
from math import atan2, cos, hypot, pi, sin, tau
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
NAME = "SM_MarktturmGuardian"
SOURCE = ROOT / "Art" / "Source" / "marktturm_guardian.blend"
EXPORT = ROOT / "Art" / "Export" / "Bosses" / "Innenstadt" / f"{NAME}.fbx"
PALETTE = {
    "basalt": ("343847", 0), "basalt_lit": ("515667", 0),
    "deep": ("1A2030", 0), "garnet": ("6B3B50", 0), "garnet_lit": ("985A70", 0),
    "slate": ("4C5974", 0), "slate_lit": ("6F809B", 0), "slate_dark": ("313C54", 0),
    "brass": ("96744D", 0), "brass_lit": ("C1A16D", 0),
    "steel": ("9BB2BD", 0), "steel_dark": ("546D80", 0),
    "ice": ("C0E3EF", 0.62), "rose": ("D885A0", 0.88),
    "rose_dark": ("91485F", 0), "bell": ("806447", 0),
}


def octagon(x, y, z, half_x, half_y, cut):
    a, b = half_x, half_y
    c = min(cut, a * .38, b * .38)
    return [(x+u, y+v, z) for u, v in (
        (-a+c, -b), (a-c, -b), (a, -b+c), (a, b-c),
        (a-c, b), (-a+c, b), (-a, b-c), (-a, -b+c),
    )]


def tier(prop, x, y, layers, colors, cap):
    prop.rings([octagon(x, y, z, a, b, cut) for z, a, b, cut in layers], colors, cap)


def beveled_block(prop, x, y, lower, upper, a, b, bevel, wall, edge):
    inset = bevel * .72
    tier(prop, x, y, (
        (lower, a-inset, b-inset, bevel), (lower+bevel, a, b, bevel),
        (upper-bevel, a, b, bevel), (upper, a-inset, b-inset, bevel),
    ), (edge, wall, edge), wall)


def prism(prop, outline, origin, u, v, depth, outer, edge):
    """Make a solid polygon in its own plane with separate trim on its edges."""
    origin, u, v = map(Vector, (origin, u, v))
    normal = u.cross(v).normalized()
    winding = sum(a[0]*b[1] - b[0]*a[1] for a, b in zip(outline, outline[1:] + outline[:1]))
    if winding < 0:
        outline = tuple(reversed(outline))
    size = len(outline)
    first = len(prop.points)
    for sign in (-1, 1):
        prop.points.extend(tuple(origin + x*u + y*v + sign*depth*.5*normal) for x, y in outline)
    prop.face(reversed(range(first, first+size)), outer)
    prop.face(range(first+size, first+size*2), outer)
    for i in range(size):
        j = (i+1) % size
        prop.face((first+i, first+j, first+j+size, first+i+size), edge)


def circular_rings(prop, x, y, layers, colors, cap, segments=16):
    prop.rings([[(x+r*cos(k*tau/segments), y+r*sin(k*tau/segments), z)
                 for k in range(segments)] for z, r in layers], colors, cap)


def rim(prop, x, z, inner, outer, height, edge, top):
    sides = 16
    first = len(prop.points)
    for radius, level in ((outer, z), (outer-.016, z+height), (inner, z+height), (inner-.006, z)):
        prop.points.extend((x+radius*cos(k*tau/sides), radius*sin(k*tau/sides), level)
                           for k in range(sides))
    for ring, swatch in enumerate((edge, top, edge, edge)):
        start = first + ring*sides
        next_start = first + (ring+1)%4*sides
        for i in range(sides):
            j = (i+1)%sides
            prop.face((start+i, start+j, next_start+j, next_start+i), swatch)


def frame(prop):
    tier(prop, 0, 0, (
        (0, .74, .76, .23), (.075, .87, .87, .26), (.22, .82, .82, .22),
        (.33, .71, .72, .18), (.38, .62, .62, .16),
    ), ("basalt", "basalt_lit", "deep", "brass"), "basalt")
    for xsign, ysign in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
        x, y = xsign*.74, ysign*.87
        tier(prop, x, y, (
            (0., .30, .30, .12), (.07, .33, .31, .12), (.25, .29, .29, .12),
            (.35, .22, .22, .10), (.39, .17, .19, .08),
        ), ("basalt_lit", "basalt", "deep", "steel_dark"), "slate")

        theta = atan2(y, x)
        axis = (cos(theta), sin(theta), 0)
        # A flared structural fin rises from each foot into the upper shaft.
        height = 1.64 if xsign > 0 else 1.52
        outline = ((.40, .31), (.67, .24), (1.21, .24), (1.25, .41),
                   (1.05, .73), (.82, 1.14), (.75, height), (.55, height-.13), (.43, .83))
        prism(prop, outline, (0, 0, 0), axis, (0, 0, 1), .23, "slate_dark", "slate_lit")
        # The sloping flanks have pitched brass strips, deliberately wide enough for the game camera.
        for side in (-1, 1):
            shift = (side * -sin(theta)*.12, side * cos(theta)*.12, 0)
            outer_edge = ((.78, height-.13), (.84, 1.16), (1.08, .74), (1.19, .56),
                          (1.15, .55), (1.00, .72), (.79, 1.12), (.73, height-.15))
            prism(prop, outer_edge, shift, axis, (0, 0, 1), .025, "brass", "brass_lit")
        # The ends facing +X carry a cold strike cue.
        accent = "ice" if xsign > 0 else "steel_dark"
        beveled_block(prop, x+.115*xsign, y, .28, .36, .12, .09, .018, accent, "steel")


def lantern(prop):
    tier(prop, 0, 0, (
        (.30, .56, .53, .14), (.46, .60, .57, .15), (.73, .49, .47, .12),
        (.91, .46, .44, .12), (1.03, .57, .51, .14),
    ), ("deep", "garnet", "garnet_lit", "basalt_lit"), "basalt")
    for x in (-.43, .43):
        for y in (-.39, .39):
            tier(prop, x, y, (
                (.96, .118, .11, .047), (1.10, .086, .09, .040), (1.55, .082, .09, .038),
                (1.69, .117, .12, .045), (1.74, .142, .14, .052),
            ), ("brass", "garnet", "garnet_lit", "brass_lit"), "deep")
    # The front tympanum is two physical pointed arches, leaving the bell chamber open.
    for x in (-.485, .485):
        for s in (-1, 1):
            arch = tuple((s*y, z) for y, z in (
                (.35, 1.11), (.44, 1.11), (.43, 1.36), (.34, 1.54), (.16, 1.68), (0, 1.78),
                (0, 1.67), (.13, 1.58), (.28, 1.46), (.35, 1.31),
            ))
            prism(prop, arch, (x, 0, 0), (0, 1, 0), (0, 0, 1), .082, "brass_lit", "garnet")
    # Hollow space between pillars exposes the suspended bell from +X and both flanks.
    circular_rings(prop, .03, 0, (
        (1.08, .24), (1.12, .245), (1.15, .193), (1.30, .138),
        (1.44, .125), (1.50, .052), (1.62, .049),
    ), ("brass_lit", "bell", "brass", "bell", "brass_lit", "steel_dark"), "deep")
    circular_rings(prop, .03, 0, ((1.025, .049), (1.045, .066), (1.093, .045)),
                   ("rose", "brass"), "steel", segments=8)
    beveled_block(prop, .03, 0, 1.57, 1.67, .095, .43, .026, "steel_dark", "brass")


def crown(prop):
    tier(prop, .015, 0, (
        (1.60, .57, .52, .16), (1.71, .66, .62, .21), (1.78, .62, .58, .20),
        (1.95, .40, .36, .12), (1.985, .39, .35, .11),
    ), ("deep", "brass", lambda index: "slate_lit" if index % 4 < 2 else "slate", "steel_dark"), "deep")
    # Readable top-facing clock. There are no numerals to alias at game scale.
    circular_rings(prop, .05, 0, ((1.982, .309), (2.005, .291)), ("steel_dark",), "deep")
    rim(prop, .05, 1.994, .285, .361, .030, "slate_dark", "brass_lit")
    rim(prop, .05, 2.003, .263, .292, .022, "rose_dark", "steel")
    for i in range(8):
        theta = i*tau/8
        along = Vector((cos(theta), sin(theta), 0))
        side = Vector((-sin(theta), cos(theta), 0))
        root = Vector((.05, 0, 2.032))
        long_mark = .052 if i % 2 == 0 else .031
        prism(prop, ((.228, -.017), (.228+long_mark, 0), (.228, .017), (.207, 0)),
              root, along, side, .013, "steel" if i else "rose", "steel_dark")
    prism(prop, ((-.04, -.019), (.20, -.028), (.257, 0), (.20, .028), (-.04, .019)),
          (.05, 0, 2.039), (1, 0, 0), (0, 1, 0), .024, "ice", "steel_dark")
    prism(prop, ((-.02, -.022), (.13, -.03), (.165, 0), (.13, .03), (-.02, .022)),
          (.05, 0, 2.052), (-.5, .8660254, 0), (-.8660254, -.5, 0), .019, "rose", "rose_dark")
    circular_rings(prop, .05, 0, ((2.045, .055), (2.065, .069), (2.097, .046)),
                   ("brass", "brass_lit"), "ice", segments=8)


def paint_material():
    material = bpy.data.materials.new("M_MarktturmVertexPaint")
    material.use_nodes = True
    material.diffuse_color = (.26, .19, .23, 1)
    graph = material.node_tree
    paint = graph.nodes.new("ShaderNodeVertexColor")
    paint.layer_name = "Color"
    paint.location = (-290, 40)
    surface = graph.nodes.get("Principled BSDF")
    surface.inputs["Roughness"].default_value = .76
    graph.links.new(paint.outputs["Color"], surface.inputs["Base Color"])
    return material


def make_guardian(scene):
    prop = Prop()
    frame(prop)
    lantern(prop)
    crown(prop)
    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(prop.points, [], prop.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("The guardian required geometry repairs")
    mesh.calc_loop_triangles()
    triangles = [tuple(face.vertices) for face in mesh.loop_triangles]
    swatches = [prop.swatches[face.polygon_index] for face in mesh.loop_triangles]
    mesh.clear_geometry()
    mesh.from_pydata(prop.points, [], triangles)
    mesh.update()

    color = mesh.color_attributes.new(name="Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = color
    mesh.color_attributes.render_color_index = 0
    uv = mesh.uv_layers.new(name="UV0")
    for face, swatch in zip(mesh.polygons, swatches, strict=True):
        hex_rgb, alpha = PALETTE[swatch]
        rgb = tuple(int(hex_rgb[i:i+2], 16)/255 for i in (0, 2, 4))
        normal = face.normal
        axis = max(range(3), key=lambda index: abs(normal[index]))
        u_axis, v_axis = (axis+1)%3, (axis+2)%3
        for loop_index in face.loop_indices:
            point = mesh.vertices[mesh.loops[loop_index].vertex_index].co
            color.data[loop_index].color_srgb = (*rgb, alpha)
            u = (point[u_axis] + (0.18 if u_axis == 2 else 1.34))/2.68
            v = (point[v_axis] + (0.18 if v_axis == 2 else 1.34))/2.68
            uv.uv[loop_index].vector = (u if normal[axis] > 0 else 1-u, v)

    mesh.materials.append(paint_material())
    obj = bpy.data.objects.new(NAME, mesh)
    scene.collection.objects.link(obj)
    obj["Facing"] = "+X local attack direction"
    obj["Color"] = "Corner RGB surface paint. Alpha masks the clock, cold strike accents and rose glass."
    return obj, triangles


def verify_mesh(obj):
    mesh = obj.data
    color = mesh.color_attributes.get("Color")
    if len(mesh.materials) != 1 or color is None or color.domain != "CORNER" or mesh.uv_layers.active.name != "UV0":
        raise ValueError("Expected one material, UV0 and the corner Color attribute")
    if not 1000 <= len(mesh.polygons) <= 3400 or any(face.area < 1e-8 for face in mesh.polygons):
        raise ValueError(f"Geometry budget or degenerate face: {len(mesh.polygons)} triangles")
    low, high = [[round(fn(vert.co[i] for vert in mesh.vertices), 4) for i in range(3)] for fn in (min, max)]
    if abs(low[0]+high[0]) > .01 or abs(low[1]+high[1]) > .01 or abs(low[2]) > .001:
        raise ValueError(f"Unexpected centered ground pivot {low}, {high}")
    if not 2.20 <= high[1]-low[1] <= 2.50 or not 1.75 <= high[2] <= 2.15:
        raise ValueError(f"Unexpected silhouette envelope {low}, {high}")
    mesh.calc_tangents(uvmap="UV0")
    if any(loop.tangent.length_squared < .99 or abs(loop.bitangent_sign) != 1 for loop in mesh.loops):
        raise ValueError("Missing UV tangent basis")
    mesh.free_tangents()
    emissive = sum(entry.color_srgb[3] > 0.01 for entry in color.data)
    if not 0 < emissive < len(color.data)*.15:
        raise ValueError("Expected a limited set of emissive ornament corners")
    return {"triangles": len(mesh.polygons), "bounds_m": [low, high], "material_slots": 1,
            "color": "Color / BYTE_COLOR / CORNER", "emissive_corners": emissive,
            "total_corners": len(color.data)}


def export_fbx(obj, triangles):
    EXPORT.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(EXPORT), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True, bake_anim=False,
        use_mesh_modifiers=False, colors_type="SRGB", prioritize_active_color=True, mesh_smooth_type="FACE",
    )
    root, _ = parse_fbx.parse(str(EXPORT))
    objects = child(root, b"Objects")
    geometry = child(objects, b"Geometry")
    xyz = child(geometry, b"Vertices").props[0]
    expected = [coordinate*100 for vertex in obj.data.vertices for coordinate in vertex.co]
    if any(abs(a-b) > .001 for a, b in zip(xyz, expected, strict=True)):
        raise ValueError("FBX axes, pivot or centimetre scale changed")
    corners = child(geometry, b"PolygonVertexIndex").props[0]
    faces = [tuple(corners[i:i+2])+(-corners[i+2]-1,) for i in range(0, len(corners), 3)]
    if faces != triangles or len([e for e in objects.elems if e.id == b"Material"]) != 1:
        raise ValueError("FBX topology or material slot changed")
    uv = child(geometry, b"LayerElementUV")
    coordinates = child(uv, b"UV").props[0]
    indices = child(uv, b"UVIndex").props[0]
    uv_points = list(zip(coordinates[::2], coordinates[1::2], strict=True))
    if len(indices) != len(corners) or child(uv, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError("FBX UV mapping is incomplete")
    areas = []
    for i in range(0, len(indices), 3):
        a, b, c = (uv_points[index] for index in indices[i:i+3])
        areas.append(abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))*.5)
    if min(areas) <= 1e-8:
        raise ValueError("FBX UV0 includes a degenerate triangle")
    colors = child(geometry, b"LayerElementColor")
    rgba = child(colors, b"Colors").props[0]
    alphas = rgba[3::4]
    if child(colors, b"MappingInformationType").props[0] != b"ByPolygonVertex" or not max(alphas) > .6 or min(alphas) != 0:
        raise ValueError("FBX lost the corner colors or the emissive mask")
    return {"sha256": sha256(EXPORT.read_bytes()).hexdigest(), "minimum_uv_area": min(areas),
            "fbx_alpha_values": sorted(set(round(value, 3) for value in alphas))}


def render_review(scene, directory):
    directory.mkdir(parents=True, exist_ok=True)
    camera = bpy.data.cameras.new("Guardian Review")
    eye = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(eye)
    scene.camera = eye
    camera.type = "ORTHO"
    camera.ortho_scale = 3.15
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 512
    scene.render.resolution_y = 512
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.color_type = "VERTEX"
    shading.light = "STUDIO"
    shading.show_shadows = True
    shading.show_cavity = True
    shading.background_type = "VIEWPORT"
    shading.background_color = (.045, .055, .074)
    for label, location, look in (
        ("overhead", (0.052, -.012, 8), (0, 0, 1)),
        ("oblique", (4.4, -3.4, 3.5), (0, 0, 1.04)),
    ):
        eye.location = location
        eye.rotation_euler = (Vector(look)-eye.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = str(directory / f"marktturm-{label}.png")
        bpy.ops.render.render(write_still=True)
    scene.render.filepath = "//marktturm-review.png"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview-dir", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    scene = reset_scene()
    obj, triangles = make_guardian(scene)
    report = verify_mesh(obj)
    report.update(export_fbx(obj, triangles))
    if args.preview_dir:
        render_review(scene, args.preview_dir)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
    if verify_mesh(bpy.data.objects[NAME]) != {key: report[key] for key in verify_mesh(bpy.data.objects[NAME])}:
        raise ValueError("Saved model failed round-trip verification")
    report["blend_sha256"] = sha256(SOURCE.read_bytes()).hexdigest()
    payload = json.dumps(report, indent=2)
    print(payload)
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(payload + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
