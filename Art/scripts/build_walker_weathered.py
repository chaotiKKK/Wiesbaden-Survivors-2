"""Author the WS2 street-worker model and paired 24-frame VAT in Blender."""

import argparse
import hashlib
import importlib.util
import json
from math import cos, pi, sin, tau
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ASSET = "SM_WalkerWeathered"
FRAMES = 24
FPS = 18
COLORS = {
    "jacket": "888B69",
    "jacket_shadow": "5D654E",
    "panel": "B09256",
    "panel_light": "BB9D60",
    "trim": "D8C394",
    "apron": "7D7151",
    "trousers": "51584A",
    "boot": "423F36",
    "sole": "343732",
    "skin": "A7AA96",
    "skin_shadow": "818575",
    "hair": "424644",
}


def color_srgb(hex_code, brightness=1.0):
    return tuple(min(1.0, int(hex_code[i:i + 2], 16) / 255 * brightness)
                 for i in (0, 2, 4)) + (1.0,)


class Model:
    def __init__(self):
        self.points = []
        self.parts = []
        self.triangles = []
        self.paint = []

    def add_point(self, point, part):
        index = len(self.points)
        self.points.append(tuple(point))
        self.parts.append(part)
        return index

    def triangle(self, corners, color, brightness=1.0):
        self.triangles.append(tuple(corners))
        self.paint.append((color, brightness))

    def loft(self, part, rings, colors, sides=8, profile=0.82, yaw=0.0):
        vertices = []
        for x, y, z, rx, ry in rings:
            loop = []
            for i in range(sides):
                angle = tau * i / sides + pi / sides
                c, s = cos(angle), sin(angle)
                vx = rx * abs(c)**profile * (1 if c >= 0 else -1)
                vy = ry * abs(s)**profile * (1 if s >= 0 else -1)
                loop.append(self.add_point(
                    (x + vx * cos(yaw) - vy * sin(yaw),
                     y + vx * sin(yaw) + vy * cos(yaw), z), part))
            vertices.append(loop)
        for level, (a, b) in enumerate(zip(vertices, vertices[1:])):
            swatch = colors[level]
            for i in range(sides):
                j = (i + 1) % sides
                brightness = (1.0, 0.98, 1.03, 0.97)[(i + level) % 4]
                self.triangle((a[i], a[j], b[j]), swatch, brightness)
                self.triangle((a[i], b[j], b[i]), swatch, brightness)
        for loop, swatch, reverse in ((vertices[0], colors[0], True), (vertices[-1], colors[-1], False)):
            for i in range(1, sides - 1):
                face = (loop[0], loop[i], loop[i + 1])
                self.triangle(tuple(reversed(face)) if reverse else face, swatch)

    def swatch(self, part, points, name):
        indices = [self.add_point(point, part) for point in points]
        for i in range(1, len(indices) - 1):
            self.triangle((indices[0], indices[i], indices[i + 1]), name)


def build_model():
    model = Model()

    # The padded jacket narrows at the hips. Its crown leans forward.
    model.loft("torso", [
        (-0.131, -0.012, 0.385, 0.151, 0.184),
        (-0.122, -0.008, 0.493, 0.176, 0.224),
        (-0.087, -0.009, 0.674, 0.173, 0.262),
        (-0.025, -0.014, 0.843, 0.153, 0.276),
        (0.022, -0.019, 0.916, 0.129, 0.182),
        (0.075, -0.024, 0.939, 0.110, 0.117),
    ], ["jacket_shadow", "jacket", "jacket", "jacket", "jacket_shadow"], sides=8)

    # The apron flares behind the hips. An ochre weather cape covers one
    # shoulder, separating the two sides of the silhouette from above.
    model.loft("torso", [
        (-0.239, 0.074, 0.355, 0.062, 0.121),
        (-0.243, 0.074, 0.470, 0.087, 0.150),
        (-0.224, 0.068, 0.580, 0.090, 0.152),
        (-0.182, 0.065, 0.637, 0.105, 0.147),
    ], ["apron", "apron", "jacket_shadow"], sides=7)
    model.loft("torso", [
        (-0.105, 0.142, 0.710, 0.121, 0.137),
        (-0.089, 0.148, 0.836, 0.133, 0.146),
        (-0.075, 0.131, 0.904, 0.118, 0.128),
        (-0.052, 0.106, 0.934, 0.091, 0.090),
    ], ["panel", "panel", "panel_light"], sides=7, yaw=-0.17)
    model.swatch("torso", [
        (-0.131, 0.163, 0.920), (-0.046, 0.180, 0.933),
        (-0.004, 0.161, 0.929), (-0.099, 0.145, 0.935),
    ], "trim")

    model.loft("head", [
        (0.071, -0.021, 0.878, 0.086, 0.077),
        (0.127, -0.025, 0.976, 0.088, 0.074),
        (0.182, -0.033, 1.004, 0.093, 0.081),
    ], ["jacket_shadow", "skin_shadow"], sides=6)
    model.loft("head", [
        (0.222, -0.038, 0.957, 0.085, 0.066),
        (0.232, -0.037, 1.019, 0.110, 0.096),
        (0.198, -0.038, 1.097, 0.106, 0.097),
        (0.165, -0.040, 1.135, 0.082, 0.069),
        (0.151, -0.045, 1.144, 0.054, 0.043),
    ], ["skin_shadow", "skin", "skin", "skin"], sides=8, yaw=-0.09)
    model.swatch("head", [
        (0.100, -0.067, 1.143), (0.135, -0.077, 1.146),
        (0.157, -0.045, 1.146), (0.134, -0.007, 1.145),
        (0.104, -0.027, 1.144),
    ], "hair")
    model.loft("head", [
        (0.320, -0.044, 1.018, 0.046, 0.032),
        (0.316, -0.045, 1.071, 0.028, 0.030),
    ], ["skin_shadow"], sides=6)

    # The right arm leads. The coated left arm lags behind the shoulder.
    model.loft("right_arm", [
        (0.298, -0.280, 0.488, 0.056, 0.054),
        (0.262, -0.291, 0.541, 0.051, 0.053),
        (0.188, -0.289, 0.639, 0.070, 0.071),
        (0.107, -0.274, 0.712, 0.076, 0.077),
        (0.055, -0.206, 0.823, 0.095, 0.098),
        (0.031, -0.197, 0.864, 0.073, 0.071),
    ], ["skin_shadow", "skin", "skin", "jacket_shadow", "jacket"], sides=6, yaw=-0.07)
    model.loft("left_arm", [
        (-0.168, 0.310, 0.229, 0.068, 0.049),
        (-0.188, 0.320, 0.284, 0.061, 0.059),
        (-0.168, 0.325, 0.397, 0.072, 0.074),
        (-0.152, 0.313, 0.529, 0.098, 0.080),
        (-0.103, 0.277, 0.675, 0.108, 0.092),
        (-0.054, 0.215, 0.797, 0.102, 0.106),
        (-0.069, 0.204, 0.864, 0.076, 0.092),
    ], ["skin", "skin_shadow", "jacket_shadow", "jacket_shadow", "panel", "panel"], sides=6)

    for side, y, hip, knee, ankle, toe, yaw in [
        ("left", 0.111, -0.132, -0.293, -0.309, -0.174, 0.12),
        ("right", -0.128, -0.081, 0.020, 0.071, 0.156, -0.09),
    ]:
        model.loft(side + "_leg", [
            (ankle, y, 0.100, 0.066, 0.064),
            (ankle, y, 0.171, 0.084, 0.077),
            (knee, y, 0.261, 0.087, 0.088),
            (knee, y * 0.98, 0.333, 0.094, 0.094),
            (hip, y * 0.73, 0.482, 0.095, 0.102),
        ], ["trousers", "trousers", "trousers", "jacket_shadow"], sides=6, yaw=yaw)
        model.loft(side + "_boot", [
            (toe, y, 0.0, 0.164, 0.077),
            (toe + 0.008, y, 0.030, 0.160, 0.081),
            (toe - 0.024, y, 0.078, 0.128, 0.079),
            (ankle, y, 0.146, 0.063, 0.063),
        ], ["sole", "boot", "boot"], sides=7, yaw=yaw)

    if not 400 <= len(model.triangles) <= 700:
        raise ValueError(f"Expected a crowd-friendly mesh, got {len(model.triangles)} triangles")
    if not 8 <= len(model.points) <= 1024:
        raise ValueError("Model does not fit the importer's VAT width range")
    return model


def sway_body(x, y, z, phase):
    shift = sin(phase)
    roll = shift * 0.083
    t = z - 0.43
    turn = sin(phase - 0.3) * 0.06 + sin(0.3) * 0.06
    return Vector((
        0.025 * sin(phase * 2.0) - y * turn,
        0.036 * shift - t * roll + x * turn,
        0.024 * sin(phase)**2 + y * roll,
    ))


def phase_offset(point, part, phase):
    """A lopsided stance: one foot leaves late and lands low."""
    if abs(sin(phase / 2)) < 1e-9:
        return Vector((0.0, 0.0, 0.0))
    x, y, z = point
    body = sway_body(x, y, z, phase)
    if part == "head":
        body.x += 0.020 * (sin(phase + 0.70) - sin(0.70))
        body.z += 0.014 * sin(phase * 2.0)
        return body
    if part.endswith("_arm"):
        hangs_left = part.startswith("left")
        delay = 0.55 if hangs_left else -0.2
        lag = sin(phase + delay) - sin(delay)
        reach = max(0.0, (0.84 - z) / 0.61)
        body.x += reach * lag * (0.094 if hangs_left else -0.082)
        body.y += reach * 0.029 * sin(phase * 2.0)
        body.z += reach * (0.025 if hangs_left else 0.045) * lag
        return body
    if part.endswith(("_boot", "_leg")):
        left = part.startswith("left")
        step = phase if left else phase + pi
        lift = (0.057 if left else 0.094) * max(0.0, sin(step))**1.6
        pass_foot = Vector((
            (-0.104 if left else -0.142) * sin(step) + 0.024 * sin(step * 2.0),
            (0.022 if left else -0.018) * abs(sin(step)), lift,
        ))
        if part.endswith("_boot"):
            return pass_foot
        upper = max(0.0, min(1.0, (z - 0.125) / 0.330))
        upper = upper * upper * (3.0 - 2.0 * upper)
        return pass_foot.lerp(body, upper)
    return body


def mesh_object(model):
    bounds = [tuple(f(point[axis] for point in model.points) for f in (min, max)) for axis in range(3)]
    center = [sum(bound) / 2 for bound in bounds[:2]]
    points = [(p[0] - center[0], p[1] - center[1], p[2]) for p in model.points]
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(points, [], model.triangles)
    mesh.update()
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    uv = mesh.uv_layers.new(name="VATIndex")
    for poly in mesh.polygons:
        name, brightness = model.paint[poly.index]
        rgba = color_srgb(COLORS[name], brightness)
        for corner in poly.loop_indices:
            colors.data[corner].color_srgb = rgba
            uv.uv[corner].vector = ((mesh.loops[corner].vertex_index + 0.5) / len(points), 0.5)
    obj = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(obj)
    material = bpy.data.materials.new("WS2_Dyed_Workwear")
    material.use_nodes = True
    nodes = material.node_tree.nodes
    attr = nodes.new("ShaderNodeVertexColor")
    attr.layer_name = "WS2Color"
    attr.location = (-360, 60)
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = 0.89
    shader.inputs["Specular IOR Level"].default_value = 0.2
    material.node_tree.links.new(attr.outputs["Color"], shader.inputs["Base Color"])
    mesh.materials.append(material)
    return obj, points


def verify_colors(path, tank, paint):
    root, _ = tank.parse_fbx.parse(str(path))
    geometry = tank.child(tank.child(root, b"Objects"), b"Geometry")
    layer = tank.child(geometry, b"LayerElementColor")
    mapping = tank.child(layer, b"MappingInformationType").props[0]
    reference = tank.child(layer, b"ReferenceInformationType").props[0]
    layer_name = tank.child(layer, b"Name").props[0]
    values = tank.child(layer, b"Colors").props[0]
    if layer_name != b"WS2Color" or mapping != b"ByPolygonVertex":
        raise ValueError(f"Export lost the named vertex-color layer: {layer_name}, {mapping}")
    if reference == b"IndexToDirect":
        index = tank.child(layer, b"ColorIndex").props[0]
        swatches = [tuple(values[i * 4:i * 4 + 4]) for i in index]
    elif reference == b"Direct":
        swatches = [tuple(values[i:i + 4]) for i in range(0, len(values), 4)]
    else:
        raise ValueError(f"Unsupported FBX color reference {reference}")
    if len(swatches) != len(paint) * 3 or len(set(swatches)) < 20:
        raise ValueError("FBX does not preserve the painted face corners")

    def linear(v):
        s = round(v * 255) / 255
        return s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055)**2.4

    expected = []
    for name, shade in paint:
        rgba = tuple(linear(v) for v in color_srgb(COLORS[name], shade)[:3]) + (1.0,)
        expected.extend([rgba] * 3)
    worst = max(abs(a - b) for pixel, target in zip(swatches, expected, strict=True)
                for a, b in zip(pixel, target, strict=True))
    if worst > 0.006:
        raise ValueError(f"Vertex colors differ from the intended linear export by {worst:.6f}")
    return {"name": layer_name.decode(), "corners": len(swatches),
            "uniqueRGBA": len(set(swatches)), "linearMaxError": worst}


def add_preview_animation(obj, model, centered):
    obj.shape_key_add(name="Rest geometry")
    for frame in range(1, FRAMES):
        key = obj.shape_key_add(name=f"Gait {frame + 1:02d}")
        phase = frame * tau / FRAMES
        for index, (point, part) in enumerate(zip(model.points, model.parts, strict=True)):
            key.data[index].co = Vector(centered[index]) + phase_offset(point, part, phase)
        for when, value in ((frame, 0), (frame + 1, 1), (frame + 2, 0)):
            key.value = value
            key.keyframe_insert(data_path="value", frame=when)


def orient_camera(obj, inclination):
    target = Vector((0, 0, 0.57))
    obj.location = target + Vector((0.0, -cos(inclination), sin(inclination))) * 3.5
    obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()


def preview_scene():
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 12
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x = 480
    scene.render.resolution_y = 480
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "Standard"
    if scene.world is None:
        scene.world = bpy.data.worlds.new("Dusk ambient")
    scene.world.use_nodes = True
    background = scene.world.node_tree.nodes.get("Background")
    background.inputs["Color"].default_value = (0.20, 0.24, 0.27, 1)
    background.inputs["Strength"].default_value = 0.32

    bpy.ops.mesh.primitive_plane_add(size=200)
    plane = bpy.context.object
    plane.name = "Presentation only - dusk paving"
    plane.location.z = -0.005
    floor = bpy.data.materials.new("Dusk paving")
    floor.diffuse_color = (0.047, 0.058, 0.055, 1.0)
    floor.use_nodes = True
    shader = floor.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = floor.diffuse_color
    shader.inputs["Roughness"].default_value = 0.94
    plane.data.materials.append(floor)

    for name, position, power, size, rgb in [
        ("High warm sky", (2.2, 0.1, 4.0), 275, 3.4, (1.0, 0.88, 0.69)),
        ("Cool reflected rim", (-1.6, -1.8, 3.2), 185, 2.3, (0.66, 0.78, 1.0)),
    ]:
        light = bpy.data.lights.new(name, "AREA")
        light.energy, light.shape, light.size, light.color = power, "DISK", size, rgb
        obj = bpy.data.objects.new(name, light)
        bpy.context.collection.objects.link(obj)
        obj.location = position
        obj.rotation_euler = (Vector((0, 0, 0.5)) - obj.location).to_track_quat("-Z", "Y").to_euler()

    camera = bpy.data.cameras.new("Orthographic gameplay preview")
    obj = bpy.data.objects.new(camera.name, camera)
    bpy.context.collection.objects.link(obj)
    camera.type = "ORTHO"
    camera.ortho_scale = 1.35
    scene.camera = obj
    scene.render.fps = FPS
    scene.frame_start, scene.frame_end = 1, FRAMES
    orient_camera(obj, 1.569)
    return scene


def validate_motion(model, points):
    sample = []
    prior = None
    max_frame_change = 0.0
    for frame in range(FRAMES + 1):
        phase = frame * tau / FRAMES
        moved = [Vector(p) + phase_offset(base, group, phase)
                 for p, base, group in zip(points, model.points, model.parts, strict=True)]
        bottom = min(p.z for p in moved)
        if abs(bottom) > 0.001:
            raise ValueError(f"Frame {frame} lacks a grounded supporting foot: {bottom:.6f}")
        if prior is not None:
            longest_step = max((p - q).length for p, q in zip(moved, prior, strict=True))
            max_frame_change = max(max_frame_change, longest_step)
        prior = moved
        sample.append([max(p[i] for p in moved) - min(p[i] for p in moved) for i in range(3)])
    if float(max_frame_change) > 0.06 or sample[0] != sample[-1]:
        raise ValueError("The gait jumps between frames or does not wrap")
    return {"sweptBoundsMeters": [max(row[i] for row in sample) for i in range(3)],
            "maxFrameDisplacementMeters": max_frame_change, "groundedFrames": FRAMES}


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--tank-baker", type=Path, required=True)
    args.add_argument("--output-dir", type=Path, required=True)
    args.add_argument("--skip-previews", action="store_true")
    options = args.parse_args(sys.argv[sys.argv.index("--") + 1:])
    out = options.output_dir.resolve()
    out.mkdir(exist_ok=True, parents=True)
    fbx, atlas, metadata, source = [out / file for file in (
        f"{ASSET}.fbx", f"{ASSET}_VAT.png", f"{ASSET}_VAT.json", "enemy_walker_weathered.blend")]
    if any(path.exists() for path in (fbx, atlas, metadata, source)):
        raise FileExistsError("Choose a fresh output directory")

    spec = importlib.util.spec_from_file_location("ws2_tank_baker", options.tank_baker)
    tank = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tank)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    model = build_model()
    obj, points = mesh_object(model)
    pose_check = validate_motion(model, points)

    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"}, axis_forward="Y", axis_up="Z",
        global_scale=1.0, apply_unit_scale=False, apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=True, bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="LINEAR",
    )
    tank.verify_fbx(fbx, points, model.triangles)
    color_report = verify_colors(fbx, tank, model.paint)

    def transformed(point, part, phase):
        dx, dy, dz = phase_offset(point, part, phase)
        return (dx, -dy, dz)

    tank.FRAMES = FRAMES
    tank.displacement = transformed
    extent, low, high, max_error = tank.write_atlas(atlas, model.points, model.parts)
    add_preview_animation(obj, model, points)
    scene = preview_scene()
    scene.frame_set(1)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)
    receipt = {
        "asset": ASSET, "frames": FRAMES, "fps": FPS, "atlasWidth": len(points),
        "vertexCounts": [len(points)], "triangles": len(model.triangles), "materialSlots": 1,
        "extent": extent, "extentUnits": [e * 100 for e in extent],
        "boundsMin": low, "boundsMax": high,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in meters, extentUnits in cm",
        "baseVertices": points,
        "unrealBaseVerticesCm": [[x * 100, -y * 100, z * 100] for x, y, z in points],
        "maxAtlasDecodeErrorMeters": max_error, "colorLayer": color_report, "motion": pose_check,
        "sourceSha256": hashlib.sha256(source.read_bytes()).hexdigest(),
        "fbxSha256": hashlib.sha256(fbx.read_bytes()).hexdigest(),
        "atlasSha256": hashlib.sha256(atlas.read_bytes()).hexdigest(),
    }
    metadata.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    if not options.skip_previews:
        for name, frames, inclination in (("top", [1, 7, 19], 1.569), ("oblique", [7, 19], 1.21)):
            orient_camera(scene.camera, inclination)
            for frame in frames:
                scene.frame_set(frame)
                scene.render.filepath = str(out / f"walker-{name}-{frame:02d}.png")
                bpy.ops.render.render(write_still=True)
    print(f"WS2_WALKER_VAT_OK triangles={len(model.triangles)} atlas={len(points)}x{FRAMES} {out}")


if __name__ == "__main__":
    main()
