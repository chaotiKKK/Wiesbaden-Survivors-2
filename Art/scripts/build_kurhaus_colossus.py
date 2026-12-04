"""Model and export the original Innenstadt Kurhaus-Koloss in Blender."""

import argparse
from hashlib import sha256
import json
from math import cos, radians, sin, tau
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from bake_tank_armored import child
from build_innenstadt_roofs import export_and_verify
from build_starter_tools import Prop
from ws2_common import reset_scene


ROOT = Path(__file__).resolve().parents[2]
NAME = "SM_KurhausColossus"
EXPORT = ROOT / "Art" / "Export" / "Bosses" / "Innenstadt" / f"{NAME}.fbx"
SOURCE = ROOT / "Art" / "Source" / "kurhaus_colossus.blend"

PALETTE = {
    "shadow": "242A2A", "charcoal": "383D3C", "green_copper": "4B6159",
    "copper": "675C45", "copper_edge": "848063", "bronze": "856C48",
    "bronze_light": "AF8A50", "gold": "C7A25E", "gold_edge": "DBBC79",
    "stone_dark": "796C58", "sandstone": "A6977C", "stone": "C2B292",
    "ivory": "E0D0AC", "amber": "D59038", "amber_lit": "E9AD4C",
}
LIVE_ALPHA = {"amber": .42, "amber_lit": 1.0}


def octagon(x, y, width, depth, cut):
    a, b = width * .5, depth * .5
    c = min(cut, a * .78, b * .78)
    return [(x - a + c, y - b), (x + a - c, y - b), (x + a, y - b + c), (x + a, y + b - c),
            (x + a - c, y + b), (x - a + c, y + b), (x - a, y + b - c), (x - a, y - b + c)]


def beveled_plate(prop, outline, bottom, top, flank, chamfer, crest):
    center_x = sum(x for x, _ in outline) / len(outline)
    center_y = sum(y for _, y in outline) / len(outline)
    height = top - bottom
    layers = [
        [(center_x + (x - center_x) * scale, center_y + (y - center_y) * scale, height_at)
         for x, y in outline]
        for scale, height_at in (
            (.88, bottom), (1.0, bottom + height * .21), (1.0, top - height * .28), (.84, top),
        )
    ]
    prop.rings(layers, [flank, flank, chamfer], crest)


def slab(prop, x, y, width, depth, cut, z0, z1, flank, bevel, cap):
    beveled_plate(prop, octagon(x, y, width, depth, cut), z0, z1, flank, bevel, cap)


def turned(prop, x, y, profile, bands, cap, sides=10, aspect=1.0):
    layers = [[
        (x + radius * cos((k + .5) * tau / sides),
         y + radius * aspect * sin((k + .5) * tau / sides), height)
        for k in range(sides)
    ] for radius, height in profile]
    prop.rings(layers, bands, cap)


def chassis(prop):
    slab(prop, -.05, 0, 1.18, .92, .17, .24, .69, "shadow", "green_copper", "charcoal")
    slab(prop, -.10, 0, 1.22, 1.05, .18, .52, 1.07, "stone_dark", "stone", "sandstone")
    slab(prop, -.12, 0, 1.27, .99, .19, .98, 1.17, "bronze", "ivory", "stone")
    # Rear cooling metal sits as a single readable dark rectangle between the shoulders.
    slab(prop, -.56, 0, .47, .65, .10, 1.12, 1.25, "shadow", "green_copper", "charcoal")
    for y in (-.185, 0, .185):
        slab(prop, -.57, y, .32, .071, .028, 1.23, 1.275, "copper", "copper_edge", "green_copper")


def legs(prop):
    for side in (-1, 1):
        y = side * .47
        slab(prop, -.68, y, .60, .46, .10, 0, .22, "charcoal", "copper", "bronze")
        slab(prop, -.65, y, .46, .36, .09, .18, .47, "stone_dark", "sandstone", "stone")
        turned(prop, -.47, y, [(.12, .36), (.15, .41), (.15, .59), (.12, .64)],
               ["charcoal", "green_copper", "copper_edge"], "shadow", sides=8)
        slab(prop, .52, side * .70, .54, .38, .11, 0, .18, "shadow", "bronze", "charcoal")
        slab(prop, .48, side * .69, .41, .32, .08, .15, .68, "stone_dark", "stone", "sandstone")


def shoulders(prop):
    for side in (-1, 1):
        y = side * .68
        # A classical shaft and two projecting bands give the shoulder a distinct column profile.
        turned(prop, -.07, y, [(.18, .46), (.25, .54), (.24, .78), (.20, .92)],
               ["charcoal", "green_copper", "copper"], "charcoal", aspect=1.05)
        slab(prop, -.01, y, .79, .68, .14, .77, 1.20, "sandstone", "stone", "stone")
        slab(prop, .015, y, .77, .65, .13, 1.14, 1.31, "stone_dark", "ivory", "stone")
        turned(prop, -.065, y, [(.185, 1.28), (.218, 1.32), (.18, 1.40), (.14, 1.45)],
               ["copper", "bronze_light", "gold_edge"], "copper_edge", aspect=1.03)
        turned(prop, -.065, y, [(.104, 1.444), (.113, 1.452), (.086, 1.461)],
               ["green_copper", "bronze"], "charcoal", sides=8)


def prow(prop):
    # The break on the positive Y edge and off-centre tip make +X legible even in a tight swarm.
    outline = [(.005, -.43), (.50, -.36), (.79, -.25), (.98, -.075), (.95, .09),
               (.68, .24), (.52, .35), (.04, .41), (-.10, .25), (-.10, -.25)]
    beveled_plate(prop, outline, .81, 1.235, "stone_dark", "sandstone", "stone")
    crest = [(.24, -.25), (.60, -.19), (.91, -.065), (.88, .065), (.58, .20), (.24, .24)]
    beveled_plate(prop, crest, 1.19, 1.305, "bronze", "ivory", "ivory")
    arrow = [(.51, -.085), (.69, -.08), (.865, -.017), (.70, .044), (.51, .065),
             (.56, -.008)]
    beveled_plate(prop, arrow, 1.286, 1.32, "bronze", "gold_edge", "gold")

    # Vertex alpha is an emissive mask. Its non-zero faces belong to the amber inserts only.
    turned(prop, .345, -.014, [(.148, 1.267), (.16, 1.291), (.137, 1.345), (.119, 1.35)],
           ["charcoal", "bronze", "gold_edge"], "shadow")
    turned(prop, .345, -.014, [(.080, 1.347), (.087, 1.356), (.069, 1.371)],
           ["bronze", "amber"], "amber_lit")
    for y in (-.18, .16):
        turned(prop, .565, y, [(.028, 1.301), (.027, 1.312), (.017, 1.322)],
               ["bronze", "gold"], "amber", sides=8)


def make_model(scene):
    prop = Prop()
    chassis(prop)
    legs(prop)
    shoulders(prop)
    prow(prop)

    mesh = bpy.data.meshes.new(NAME)
    mesh.from_pydata(prop.points, [], prop.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError(f"{NAME} required geometry repairs")
    mesh.calc_loop_triangles()
    triangles = [tuple(triangle.vertices) for triangle in mesh.loop_triangles]
    colors_per_face = [prop.swatches[triangle.polygon_index] for triangle in mesh.loop_triangles]
    mesh.clear_geometry()
    mesh.from_pydata(prop.points, [], triangles)
    mesh.update()
    if mesh.validate() or not 1000 <= len(triangles) <= 3400 or min(face.area for face in mesh.polygons) <= 1e-8:
        raise ValueError(f"{NAME} has invalid geometry or {len(triangles)} triangles outside budget")

    points = [vertex.co for vertex in mesh.vertices]
    bounds = [Vector([limit(point[axis] for point in points) for axis in range(3)]) for limit in (min, max)]
    lo, hi = bounds
    size = hi - lo
    if (abs(lo.x + hi.x) > .001 or abs(lo.y + hi.y) > .001 or lo.z != 0
            or not 1.95 <= size.y <= 2.10 or not 1.25 <= size.z <= 1.55):
        raise ValueError(f"{NAME} exceeds the ground-centred boss envelope: {lo}, {hi}")

    color_data = mesh.color_attributes.new(name="Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = color_data
    mesh.color_attributes.render_color_index = 0
    uv = mesh.uv_layers.new(name="UV0")
    uv_size = max(size)
    lit_faces = []
    for face, swatch in zip(mesh.polygons, colors_per_face, strict=True):
        rgb = tuple(int(PALETTE[swatch][i:i + 2], 16) / 255 for i in (0, 2, 4))
        alpha = LIVE_ALPHA.get(swatch, 0.)
        if alpha > 0.:
            lit_faces.append(face)
        normal = face.normal
        dominant = max(range(3), key=lambda axis: abs(normal[axis]))
        u_axis, v_axis = (dominant + 1) % 3, (dominant + 2) % 3
        for loop_index in face.loop_indices:
            point = mesh.vertices[mesh.loops[loop_index].vertex_index].co
            color_data.data[loop_index].color_srgb = (*rgb, alpha)
            u, v = ((point[axis] - lo[axis]) / uv_size for axis in (u_axis, v_axis))
            uv.uv[loop_index].vector = (u if normal[dominant] > 0 else 1 - u, v)

    if not lit_faces or sum(face.area for face in lit_faces) / sum(face.area for face in mesh.polygons) > .02:
        raise ValueError(f"{NAME} has invalid emissive mask coverage")
    mesh.calc_tangents(uvmap=uv.name)
    if any(not (loop.tangent.length_squared > .99 and abs(loop.bitangent_sign) == 1) for loop in mesh.loops):
        raise ValueError(f"{NAME} has a missing tangent basis for at least one corner")
    mesh.free_tangents()

    material = bpy.data.materials.new("M_WS2KurhausColossusSource")
    material.diffuse_color = (.55, .50, .40, 1)
    mesh.materials.append(material)
    obj = bpy.data.objects.new(NAME, mesh)
    scene.collection.objects.link(obj)
    obj["Forward"] = "+X"
    obj["Pivot"] = "At ground level, centred in XY, coordinates in metres"
    obj["VertexColorAlpha"] = "Emissive mask on the core and two small live accents"
    return obj, triangles, bounds


def review_camera(scene):
    camera = bpy.data.cameras.new("Arena camera")
    eye = bpy.data.objects.new(camera.name, camera)
    scene.collection.objects.link(eye)
    tilt = radians(.5)
    forward = Vector((sin(tilt), 0, -cos(tilt)))
    right = Vector((0, -1, 0))
    up = right.cross(forward)
    eye.location = Vector((0, 0, .72)) - forward * 5
    eye.rotation_euler = Matrix((right, up, -forward)).transposed().to_euler()
    camera.type = "ORTHO"
    camera.ortho_scale = 3.8
    scene.camera = eye

    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 416
    scene.render.resolution_y = 416
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.light = "FLAT"
    shading.color_type = "VERTEX"
    shading.background_type = "WORLD"
    scene.world = bpy.data.worlds.new("Arena preview ground")
    scene.world.color = (.029, .034, .042)
    shading.show_shadows = False
    shading.show_cavity = False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview", type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    scene = reset_scene()
    obj, triangles, bounds = make_model(scene)
    EXPORT.parent.mkdir(exist_ok=True)
    colors, minimum_uv_area = export_and_verify(obj, triangles, EXPORT)
    fbx, _ = parse_fbx.parse(str(EXPORT))
    geometry = child(child(fbx, b"Objects"), b"Geometry")
    layer = child(geometry, b"LayerElementColor")
    raw_colors = child(layer, b"Colors").props[0]
    mask = sorted({round(alpha, 4) for alpha in raw_colors[3::4]})
    if len(mask) != 3 or mask[0] != 0. or not .4 < mask[1] < .45 or mask[2] != 1.:
        raise ValueError(f"{NAME} emissive mask did not survive FBX export: {mask}")

    review_camera(scene)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(SOURCE))
    scene.render.filepath = str(args.preview)
    bpy.ops.render.render(write_still=True)
    print("COLOSSUS_VERIFIED", json.dumps({
        "triangles": len(triangles),
        "bounds_cm": [[round(point * 100, 2) for point in corner] for corner in bounds],
        "pivot_cm": [0, 0, 0], "front": "+X", "fbx_corner_swatches": colors, "alpha_levels": mask,
        "minimum_fbx_uv_area": minimum_uv_area, "fbx_sha256": sha256(EXPORT.read_bytes()).hexdigest(),
    }))


if __name__ == "__main__":
    main()
