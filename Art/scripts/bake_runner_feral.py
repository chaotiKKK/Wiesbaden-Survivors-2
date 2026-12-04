"""Build the editable WS2 runner, import pair and optional camera previews.

Run in Blender 5.2 background mode. The mesh is intentionally one material slot
with a corner palette separate from the texel-centered UV0 animation addresses.
"""

import argparse
import hashlib
import importlib.util
import json
from math import cos, pi, sin, sqrt, tau
from pathlib import Path
import struct
import sys
import zlib

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Matrix, Vector


ASSET = "SM_RunnerFeral"
SOURCE = "enemy_runner_feral.blend"
FRAMES = 20
FPS = 30
PALETTE = {
    "vest": "B44D42",
    "lapel": "D0664B",
    "vest_shadow": "763338",
    "sleeve": "994037",
    "pants": "62312F",
    "pants_seam": "864640",
    "boot": "4D2829",
    "scalp": "793D35",
    "skin": "CE846B",
    "knuckle": "AD6155",
    "scar": "E5A77D",
    "growth": "9F3D35",
}


class Pose:
    def __init__(self):
        self.points = []
        self.faces = []
        self.face_colors = []
        self.parts = {}

    def face(self, indices, color):
        self.faces.append(indices)
        self.face_colors.append(color)

    def skin(self, name, rings, sides, color, cap=None):
        """Sweep a faceted section around each center, with a stable point order."""
        first = len(self.points)
        centers = [Vector(ring[0]) for ring in rings]
        for i, ((_, breadth, depth), center) in enumerate(zip(rings, centers, strict=True)):
            tangent = (centers[min(i + 1, len(rings) - 1)] - centers[max(0, i - 1)]).normalized()
            across = Vector((0, 1, 0))
            across = (across - tangent * tangent.dot(across)).normalized()
            through = tangent.cross(across)
            for k in range(sides):
                angle = tau * k / sides
                self.points.append(center + across * (breadth * cos(angle)) + through * (depth * sin(angle)))

        for j in range(len(rings) - 1):
            offset = first + j * sides
            for k in range(sides):
                p = offset + k
                q = offset + (k + 1) % sides
                tint = color(j, k) if callable(color) else color
                self.face((p, q, q + sides), tint)
                self.face((p, q + sides, p + sides), tint)

        far = first + (len(rings) - 1) * sides
        low_color = cap or (color(0, 0) if callable(color) else color)
        high_color = cap or (color(len(rings) - 2, 0) if callable(color) else color)
        for i in range(1, sides - 1):
            self.face((first, first + i + 1, first + i), low_color)
            self.face((far, far + i, far + i + 1), high_color)
        self.parts[name] = range(first, len(self.points))


def gait(cycle):
    t = cycle % 1.0
    planted = t < 0.57
    progress = t / 0.57 if planted else (t - 0.57) / 0.43
    arc = pi * progress + (0.0 if planted else pi)
    fore = 0.144 * cos(arc)
    lift = 0.0 if planted else 0.091 * sin(pi * progress) ** 1.24
    pitch = 0.0 if planted else 0.37 * sin(tau * progress)
    return fore, lift, pitch


def knee_at(hip, ankle):
    ray = ankle - hip
    distance = ray.length
    axis = ray.normalized()
    bend = Vector((-axis.z, 0.0, axis.x)).normalized()
    thigh, shin = 0.180, 0.174
    along = (thigh * thigh - shin * shin + distance * distance) / (2.0 * distance)
    rise = sqrt(max(0.0, thigh * thigh - along * along))
    return hip + axis * along + bend * rise


def construct(cycle):
    pose = Pose()
    phase = cycle * tau
    gait_r = gait(cycle)
    gait_l = gait(cycle + 0.5)
    bob = 0.010 * (0.5 - 0.5 * cos(2.0 * phase))
    shift = 0.009 * sin(phase)
    lean = 0.008 * sin(2.0 * phase)
    hip_center = Vector((-0.043, shift * 0.5, 0.301 + bob))
    shoulder = Vector((0.062 + lean, shift, 0.417 + bob))
    skull = Vector((0.119 + lean, -0.011 + shift * 1.28, 0.457 + bob))
    chest = hip_center.lerp(shoulder, 0.73)

    pose.skin("hips", [
        (hip_center + Vector((-0.017, 0, -0.045)), 0.043, 0.038),
        (hip_center, 0.061, 0.053),
        (hip_center + Vector((0.020, 0, 0.035)), 0.058, 0.046),
    ], 8, lambda ring, side: "pants_seam" if side == 0 else "pants")
    pose.skin("jacket", [
        (hip_center + Vector((0.001, 0, 0.015)), 0.065, 0.047),
        (chest + Vector((-0.005, 0, -0.025)), 0.084, 0.058),
        (shoulder + Vector((-0.011, 0, -0.012)), 0.092, 0.068),
        (shoulder + Vector((0.022, 0, 0.014)), 0.061, 0.044),
    ], 8, lambda ring, side: "vest_shadow" if side in (1, 2) else ("lapel" if side in (4, 5) else "vest"))
    pose.skin("neck", [
        (shoulder + Vector((0.015, -0.006, 0.004)), 0.030, 0.029),
        (skull + Vector((-0.030, 0, -0.015)), 0.026, 0.028),
    ], 6, "knuckle")
    pose.skin("head", [
        (skull + Vector((-0.033, 0, 0.006)), 0.028, 0.029),
        (skull + Vector((-0.009, 0, 0.011)), 0.047, 0.050),
        (skull + Vector((0.020, 0, -0.002)), 0.041, 0.045),
        (skull + Vector((0.050, -0.007, -0.021)), 0.026, 0.030),
    ], 8, lambda ring, side: "scalp" if ring == 0 and side in (0, 1, 2, 3) else "skin",
        cap="knuckle")

    for name, side, steps in (("right", 1, gait_r), ("left", -1, gait_l)):
        fore, lift, pitch = steps
        lateral = side * (0.047 + 0.010 * lift / 0.091)
        hip = hip_center + Vector((-0.009, lateral, -0.017))
        ankle = Vector((fore, lateral, 0.028 + lift))
        knee = knee_at(hip, ankle)
        pose.skin(f"{name} leg", [
            (hip + Vector((-0.007, 0, 0.015)), 0.041, 0.045),
            (hip.lerp(knee, 0.48), 0.036, 0.038),
            (knee, 0.032, 0.035),
            (knee.lerp(ankle, 0.57), 0.026, 0.027),
            (ankle, 0.022, 0.022),
        ], 6, lambda ring, segment: "pants_seam" if segment == (0 if side > 0 else 2) else "pants")

        rotation = Matrix.Rotation(pitch, 3, "Y")
        shoe = [
            (ankle + rotation @ Vector(point), width, depth)
            for point, width, depth in (
                ((-0.033, 0, -0.004), 0.022, 0.022),
                ((0.007, 0, -0.004), 0.030, 0.028),
                ((0.066, 0, -0.008), 0.027, 0.018),
                ((0.075, 0, -0.008), 0.020, 0.014),
            )
        ]
        shoe_name = f"{name} shoe"
        pose.skin(shoe_name, shoe, 8,
                  lambda ring, segment: "pants_seam" if ring > 0 and segment in (1, 2) else "boot")
        shoe_range = pose.parts[shoe_name]
        correction = lift - min(pose.points[i].z for i in shoe_range)
        for i in shoe_range:
            pose.points[i].z += correction

        root = shoulder + Vector((0, side * 0.071, -0.013))
        pump = -0.54 * fore
        elbow = root + Vector((-0.042 + pump, side * (0.038 if side > 0 else 0.029), -0.086))
        wrist = elbow + Vector((0.090 + 0.29 * pump, side * 0.010, -0.032 + 0.023 * sin(phase + side * pi / 3)))
        pose.skin(f"{name} sleeve and arm", [
            (root - Vector((0, side * 0.020, -0.004)), 0.042, 0.045),
            (root.lerp(elbow, 0.48), 0.041 if side > 0 else 0.030, 0.035),
            (elbow, 0.026, 0.026),
            (elbow.lerp(wrist, 0.52), 0.027, 0.024),
            (wrist, 0.020, 0.019),
        ], 6, lambda ring, segment: "sleeve" if ring < 2 else "knuckle")
        pose.skin(f"{name} fist", [
            (wrist - Vector((0.010, 0, 0)), 0.021, 0.020),
            (wrist + Vector((0.027, side * 0.004, -0.004)), 0.029 if side > 0 else 0.023, 0.025),
            (wrist + Vector((0.048, side * 0.004, -0.006)), 0.018, 0.016),
        ], 6, "skin", cap="knuckle")

        if side > 0:
            # Bent growth interrupts the outside shoulder contour in the game view.
            pose.skin("scarred shoulder", [
                (root + Vector((-0.044, 0.002, -0.016)), 0.035, 0.043),
                (root + Vector((-0.014, 0.035, 0.011)), 0.052, 0.053),
                (root + Vector((0.038, 0.057, 0.029)), 0.045, 0.040),
                (root + Vector((0.073, 0.075, 0.007)), 0.018, 0.027),
            ], 6, lambda ring, segment: "scar" if ring == 1 and segment == 2 else "growth")

    return pose


def srgb_to_linear(channel):
    if channel <= 0.04045:
        return channel / 12.92
    return ((channel + 0.055) / 1.055) ** 2.4


def rgba(code):
    return tuple(srgb_to_linear(int(code[i:i + 2], 16) / 255.0) for i in (0, 2, 4)) + (1.0,)


def make_mesh(poses):
    seed = poses[0]
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(seed.points, [], seed.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Geometry validation changed authored vertices")
    actor = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(actor)
    uv = mesh.uv_layers.new(name="VATIndex")
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for polygon, tint in zip(mesh.polygons, seed.face_colors, strict=True):
        color = rgba(PALETTE[tint])
        for index in polygon.loop_indices:
            uv.uv[index].vector = ((mesh.loops[index].vertex_index + 0.5) / len(seed.points), 0.5)
            colors.data[index].color = color
    material = bpy.data.materials.new("Runner garment and skin palette")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = "WS2Color"
    principled = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], principled.inputs["Base Color"])
    principled.inputs["Roughness"].default_value = 0.76
    mesh.materials.append(material)
    return actor


def editor_animation(actor, poses):
    actor.shape_key_add(name="Basis")
    keys = []
    for index, pose in enumerate(poses[1:], 1):
        key = actor.shape_key_add(name=f"Stride {index:02}")
        for point, vector in zip(key.data, pose.points, strict=True):
            point.co = vector
        for frame, weight in ((1, 0.0), (index, 0.0), (index + 1, 1.0), (index + 2, 0.0), (FRAMES + 1, 0.0)):
            key.value = weight
            key.keyframe_insert(data_path="value", frame=frame)
        keys.append(key)
    scene = bpy.context.scene
    scene.render.fps = FPS
    scene.frame_start = 1
    scene.frame_end = FRAMES
    scene.frame_set(1)
    for key in keys:
        if key.value != 0.0:
            raise ValueError("Editable action failed to retain its first pose")


def make_camera(name, location, target, scale):
    data = bpy.data.cameras.new(name)
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    obj.location = location
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()
    data.type = "ORTHO"
    data.ortho_scale = scale
    return obj


def scene_presentation():
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.studiolight_rotate_z = 0.6
    scene.display.shading.color_type = "VERTEX"
    scene.display.shading.show_shadows = True
    scene.display.shading.show_cavity = True
    scene.display.shading.cavity_type = "BOTH"
    scene.display.shading.curvature_ridge_factor = 1.15
    scene.display.shading.curvature_valley_factor = 0.8
    scene.display.shading.background_type = "WORLD"
    scene.world = bpy.data.worlds.new("Dark park background")
    scene.world.color = (0.045, 0.058, 0.046)
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = 504
    scene.render.resolution_y = 504
    scene.render.resolution_percentage = 100
    overhead = make_camera("Arena overhead -89.5 deg", (0, 0, 1.08), (0.008, 0, 0.17), 0.68)
    profile = make_camera("Runner three quarter", (0.79, -1.28, 0.68), (0.0, 0.012, 0.235), 0.83)
    scene.camera = overhead
    return overhead, profile


def png_chunk(tag, payload):
    pair = tag + payload
    return struct.pack(">I", len(payload)) + pair + struct.pack(">I", zlib.crc32(pair))


def encode_atlas(path, poses):
    base = poses[0]
    rows = []
    for pose in poses:
        displacements = []
        for origin, point in zip(base.points, pose.points, strict=True):
            delta = point - origin
            displacements.append((delta.x, -delta.y, delta.z))
        rows.append(displacements)
    lows = [min(item[axis] for row in rows for item in row) for axis in range(3)]
    highs = [max(item[axis] for row in rows for item in row) for axis in range(3)]
    extent = [max(abs(a), abs(b), 0.00001) for a, b in zip(lows, highs, strict=True)]
    raw = bytearray()
    for row in rows:
        raw.append(0)
        for item in row:
            raw.extend(round(255.0 * (0.5 + value / (2.0 * bound))) for value, bound in zip(item, extent, strict=True))
            raw.append(255)
    data = b"\x89PNG\r\n\x1a\n"
    data += png_chunk(b"IHDR", struct.pack(">IIBBBBB", len(base.points), FRAMES, 8, 6, 0, 0, 0))
    data += png_chunk(b"IDAT", zlib.compress(raw, 9))
    data += png_chunk(b"IEND", b"")
    path.write_bytes(data)
    decoded = zlib.decompress(path.read_bytes()[41:-16])
    if decoded != raw:
        raise ValueError("Saved atlas scanlines differ from source")
    max_error = [0.0, 0.0, 0.0]
    scanline = 1 + 4 * len(base.points)
    for frame, row in enumerate(rows):
        if decoded[frame * scanline] != 0:
            raise ValueError("Expected filter-free RGBA8 scanline")
        for column, item in enumerate(row):
            index = frame * scanline + 1 + 4 * column
            pixel = decoded[index:index + 4]
            if pixel[-1] != 255 or (frame == 0 and pixel[:3] != b"\x80\x80\x80"):
                raise ValueError("Unexpected channel in saved VAT data")
            for axis, bound in enumerate(extent):
                error = abs((2.0 * pixel[axis] / 255.0 - 1.0) * bound - item[axis])
                if error > bound / 255.0 + 1e-10:
                    raise ValueError("Saved texel disagrees with vertex and phase")
                max_error[axis] = max(max_error[axis], error)
    return extent, lows, highs, max_error


def verify_export(path, pose, verifier_path):
    spec = importlib.util.spec_from_file_location("ws2_fbx_verifier", verifier_path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.verify_fbx(path, pose.points, pose.faces)
    root, _ = parse_fbx.parse(str(path))
    nodes = module.child(root, b"Objects")
    geometry = module.child(nodes, b"Geometry")
    color = module.child(geometry, b"LayerElementColor")
    expected = [rgba(PALETTE[tint]) for tint in pose.face_colors for _ in range(3)]
    mapping = module.child(color, b"MappingInformationType").props[0]
    if mapping != b"ByPolygonVertex":
        raise ValueError(f"Expected FBX corner palette, received {mapping!r}")
    values = module.child(color, b"Colors").props[0]
    reference = module.child(color, b"ReferenceInformationType").props[0]
    indices = module.child(color, b"ColorIndex").props[0] if reference == b"IndexToDirect" else range(len(values) // 4)
    if len(indices) != len(expected):
        raise ValueError("Export lost some corner colors")
    worst = 0.0
    actual_colors = set()
    for index, wanted in zip(indices, expected, strict=True):
        actual = tuple(values[4 * index:4 * index + 4])
        actual_colors.add(actual)
        worst = max(worst, max(abs(a - b) for a, b in zip(actual, wanted, strict=True)))
    if worst > 0.01 or len(actual_colors) != len(set(expected)):
        raise ValueError(f"Export changed the authored palette: {len(actual_colors)} colors, error={worst}")
    return len(actual_colors), worst


def boundaries(poses):
    seed = poses[0]
    all_points = [point for pose in poses for point in pose.points]
    data = {
        "baseMeshBoundsMeters": [[min(p[i] for p in seed.points) for i in range(3)],
                                  [max(p[i] for p in seed.points) for i in range(3)]],
        "animatedMeshBoundsMeters": [[min(p[i] for p in all_points) for i in range(3)],
                                      [max(p[i] for p in all_points) for i in range(3)]],
    }
    data["maxAdjacentMotionMeters"] = max(
        (first - second).length
        for a, b in zip(poses, poses[1:] + poses[:1], strict=True)
        for first, second in zip(a.points, b.points, strict=True)
    )
    data["loopBoundaryMotionMeters"] = max(
        (first - second).length for first, second in zip(poses[-1].points, seed.points, strict=True)
    )
    if len(seed.faces) > 650 or data["animatedMeshBoundsMeters"][0][2] < -0.00005:
        raise ValueError(f"Runner exceeds triangle budget or breaks the ground: {len(seed.faces)}, {data}")
    if len({tuple(face) for face in seed.faces}) != len(seed.faces):
        raise ValueError("Duplicate mesh faces")
    if any(pose.faces != seed.faces or pose.face_colors != seed.face_colors for pose in poses):
        raise ValueError("Position motion changed topology or palette")
    if data["loopBoundaryMotionMeters"] > 0.08:
        raise ValueError("Unexpected jump at the animation loop seam")
    return data


def preview(destination, cameras):
    scene = bpy.context.scene
    for anchor, camera, frames in (("overhead", cameras[0], (1, 6, 11, 16)), ("profile", cameras[1], (1, 6, 11))):
        scene.camera = camera
        for frame in frames:
            scene.frame_set(frame)
            scene.render.filepath = str(destination / f"{anchor}_{frame:02}.png")
            bpy.ops.render.render(write_still=True)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--verify-tool", type=Path,
                        default=Path(__file__).with_name("bake_tank_armored.py"))
    parser.add_argument("--preview", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    destination = args.output_dir.resolve()
    destination.mkdir(parents=True, exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    poses = [construct(i / FRAMES) for i in range(FRAMES)]
    measures = boundaries(poses)
    actor = make_mesh(poses)
    bpy.context.view_layer.objects.active = actor
    actor.select_set(True)

    fbx = destination / f"{ASSET}.fbx"
    atlas = destination / f"{ASSET}_VAT.png"
    source = destination / SOURCE
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
        bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="LINEAR", prioritize_active_color=True,
    )
    colors, max_color_error = verify_export(fbx, poses[0], args.verify_tool.resolve(strict=True))
    extent, low, high, max_atlas_error = encode_atlas(atlas, poses)

    cameras = scene_presentation()
    editor_animation(actor, poses)
    actor["Front Axis"] = "+X, centimeters on Unreal import"
    actor["Animation"] = "20 frames at 30 FPS. The isolated first pose defines the VAT base mesh."
    bpy.ops.wm.save_as_mainfile(filepath=str(source))
    if args.preview:
        preview(destination, cameras)

    seed = poses[0]
    points = [tuple(point) for point in seed.points]
    meta = {
        "asset": ASSET, "frames": FRAMES, "fps": FPS, "atlasWidth": len(points),
        "vertexCounts": [len(points)], "triangles": len(seed.faces),
        "extent": extent, "extentUnits": [e * 100.0 for e in extent],
        "boundsMin": low, "boundsMax": high,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in meters, shader extentUnits in cm",
        "baseVertices": points, "unrealBaseVerticesCm": [[x * 100.0, -y * 100.0, z * 100.0] for x, y, z in points],
        "maxAtlasDecodeErrorMeters": max_atlas_error,
        "cornerColorAttribute": "WS2Color", "cornerColors": colors,
        "maxLinearColorQuantizationError": max_color_error,
        "sourceSha256": digest(source), "fbxSha256": digest(fbx), "atlasSha256": digest(atlas),
        **measures,
    }
    (destination / f"{ASSET}_VAT.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_RUNNER_VAT_OK {len(seed.faces)} triangles {len(points)}x{FRAMES} RGBA8 {colors} palette colors")


if __name__ == "__main__":
    main()
