"""Build the Sanitäter mesh, editable walk loop and matching Unreal atlas."""

import argparse
import json
from math import cos, sin, tau
from pathlib import Path
import sys
import zlib

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Matrix, Vector


sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bake_runner_feral as vat
from bake_swarm_brood import shift_to_floor
from bake_tank_armored import child, verify_fbx


ASSET = "SM_HealerMedic"
SOURCE = "enemy_healer_medic.blend"
ATLAS = f"{ASSET}_VAT.png"
METADATA = f"{ASSET}_VAT.json"
FRAMES = vat.FRAMES
FPS = 24
PALETTE = {
    "petrol": "2E535B",
    "petrol_shadow": "21363E",
    "teal_trim": "5E8385",
    "webbing": "384956",
    "trouser": "414D5A",
    "trouser_seam": "5F6A72",
    "rubber": "272F38",
    "helmet": "BAC6BD",
    "helmet_side": "798F8E",
    "visor": "274957",
    "pack_trim": "4B5872",
    "ivory": "E3E4CE",
    "ivory_side": "ADBBAF",
    "indigo": "354C8C",
    "instrument": "6989CA",
    "brass": "AB8558",
}


def prism(pose, name, center, size, corner, top, side, turn=None):
    """Make an octagonal case with one readable top panel."""
    hx, hy, hz = (dimension * 0.5 for dimension in size)
    outline = (
        (-hx + corner, -hy), (hx - corner, -hy), (hx, -hy + corner), (hx, hy - corner),
        (hx - corner, hy), (-hx + corner, hy), (-hx, hy - corner), (-hx, -hy + corner),
    )
    begin = len(pose.points)
    for z in (-hz, hz):
        for x, y in outline:
            offset = Vector((x, y, z))
            pose.points.append(center + (turn @ offset if turn is not None else offset))
    for i in range(8):
        a = begin + i
        b = begin + (i + 1) % 8
        pose.face((a, b, b + 8), side)
        pose.face((a, b + 8, a + 8), side)
    for i in range(1, 7):
        pose.face((begin, begin + i + 1, begin + i), side)
        pose.face((begin + 8, begin + 8 + i, begin + 9 + i), top)
    pose.parts[name] = range(begin, begin + 16)


def plus(pose, center):
    """Split the emblem into three non-overlapping polygons on the pack lid."""
    for low_x, high_x, half_y in ((-0.058, -0.016, 0.017), (-0.016, 0.016, 0.075), (0.016, 0.058, 0.017)):
        base = len(pose.points)
        pose.points.extend(center + Vector(point) for point in (
            (low_x, -half_y, 0.0), (high_x, -half_y, 0.0), (high_x, half_y, 0.0), (low_x, half_y, 0.0),
        ))
        pose.face((base, base + 1, base + 2), "indigo")
        pose.face((base, base + 2, base + 3), "indigo")


def build_pose(cycle):
    pose = vat.Pose()
    phase = tau * cycle
    bob = 0.011 * (1.0 - cos(2 * phase)) * 0.5
    sway = 0.009 * sin(phase)
    pelvis = Vector((-0.029, sway * 0.55, 0.300 + bob))
    collar = Vector((0.037 + 0.004 * sin(phase), sway, 0.463 + bob))

    pose.skin("Jacket", [
        (pelvis + Vector((-0.017, 0, -0.035)), 0.076, 0.055),
        (pelvis + Vector((0.007, 0, 0.013)), 0.090, 0.067),
        (collar + Vector((-0.019, 0, -0.037)), 0.108, 0.073),
        (collar, 0.078, 0.053),
    ], 8, lambda tier, sector: "petrol_shadow" if sector in (1, 2, 3) else "petrol")
    pose.skin("Webbing harness", [
        (pelvis + Vector((-0.012, 0, -0.011)), 0.078, 0.063),
        (pelvis + Vector((-0.001, 0, 0.010)), 0.093, 0.074),
    ], 8, "webbing")

    head = collar + Vector((0.042, -0.005, 0.049))
    pose.skin("Response helmet", [
        (head + Vector((-0.057, 0, 0.006)), 0.031, 0.038),
        (head + Vector((-0.028, 0, 0.008)), 0.053, 0.054),
        (head + Vector((0.022, 0, 0.005)), 0.051, 0.049),
        (head + Vector((0.057, 0, -0.008)), 0.039, 0.037),
    ], 8, lambda tier, sector: "helmet" if sector in (0, 1, 2, 3) else "helmet_side")
    pose.skin("Short smoked visor", [
        (head + Vector((0.042, 0.0, -0.005)), 0.046, 0.030),
        (head + Vector((0.076, 0.0, -0.021)), 0.040, 0.020),
    ], 6, "visor")

    pack = Vector((-0.145, sway * 0.84, 0.427 + bob))
    prism(pose, "Backpack rubber bumper", pack, (0.185, 0.249, 0.169), 0.025, "pack_trim", "petrol_shadow")
    prism(pose, "Ivory backpack shell", pack + Vector((-0.006, 0, 0.032)),
          (0.190, 0.232, 0.116), 0.023, "ivory", "ivory_side")
    plus(pose, pack + Vector((-0.010, 0, 0.0905)))
    prism(pose, "Pack battery", pack + Vector((-0.015, 0.130, 0.008)),
          (0.138, 0.040, 0.101), 0.012, "indigo", "pack_trim")
    prism(pose, "Twin status bars", pack + Vector((-0.016, 0.133, 0.060)),
          (0.075, 0.019, 0.009), 0.004, "instrument", "indigo")
    for x in (-0.074, 0.060):
        prism(pose, f"Backpack hinge {x}", pack + Vector((x, -0.116, 0.033)),
              (0.024, 0.030, 0.036), 0.004, "brass", "pack_trim")

    for side in (-1, 1):
        fore, lift, pitch = vat.gait(cycle + (0.5 if side > 0 else 0.0))
        lift *= 0.59
        ankle = Vector((fore * 0.72, side * (0.052 + 0.012 * lift / 0.052), 0.034 + lift))
        hip = pelvis + Vector((-0.005, side * 0.052, -0.008))
        knee = hip.lerp(ankle, 0.48) + Vector((0.058, side * 0.008, 0.007))
        pose.skin(f"Trousers {side}", [
            (hip, 0.050, 0.048), (knee, 0.040, 0.039),
            (knee.lerp(ankle, 0.62), 0.032, 0.030), (ankle, 0.027, 0.024),
        ], 6, lambda tier, sector: "trouser_seam" if sector == (0 if side > 0 else 3) else "trouser")

        boot = f"Boot {side}"
        boot_pitch = Matrix.Rotation(pitch * 0.60, 3, "Y")
        pose.skin(boot, [
            (ankle + boot_pitch @ Vector((-0.042, 0, -0.010)), 0.027, 0.022),
            (ankle + boot_pitch @ Vector((0.021, 0, -0.014)), 0.032, 0.026),
            (ankle + boot_pitch @ Vector((0.065, 0, -0.020)), 0.025, 0.017),
        ], 6, "rubber")
        grounded = lift - min(pose.points[index].z for index in pose.parts[boot])
        for index in pose.parts[boot]:
            pose.points[index].z += grounded

        shoulder = collar + Vector((-0.020, side * 0.092, -0.008))
        pose.skin(f"Padded shoulders {side}", [
            (shoulder + Vector((-0.055, 0, -0.006)), 0.030, 0.027),
            (shoulder + Vector((-0.006, side * 0.016, 0.012)), 0.051, 0.042),
            (shoulder + Vector((0.047, side * 0.011, -0.014)), 0.033, 0.027),
        ], 6, lambda tier, sector: "teal_trim" if side > 0 and sector in (1, 2) else "petrol")
        if side < 0:
            # The right hand keeps the instrument steady while the left arm swings.
            elbow = shoulder + Vector((0.019, -0.033, -0.115))
            wrist = collar + Vector((0.120 + 0.007 * sin(phase), -0.133, -0.092))
        else:
            swing = -0.068 * cos(phase)
            elbow = shoulder + Vector((0.019 + swing * 0.44, 0.027, -0.120))
            wrist = shoulder + Vector((0.061 + swing, 0.031, -0.205))
        pose.skin(f"Coat sleeve {side}", [
            (shoulder, 0.043, 0.043), (elbow, 0.035, 0.035),
            (elbow.lerp(wrist, 0.66), 0.031, 0.029), (wrist, 0.024, 0.024),
        ], 6, "petrol_shadow")
        pose.skin(f"Glove {side}", [
            (wrist, 0.024, 0.022), (wrist + Vector((0.026, -0.003 * side, -0.012)), 0.028, 0.024),
        ], 6, "webbing")
        if side < 0:
            console = wrist + Vector((0.013, -0.003, 0.009))
            pitch_case = Matrix.Rotation(-0.15, 3, "Y")
            prism(pose, "Handheld defibrillator", console, (0.112, 0.087, 0.054),
                  0.013, "ivory_side", "indigo", pitch_case)
            prism(pose, "Console screen", console + pitch_case @ Vector((0.013, 0, 0.029)),
                  (0.048, 0.046, 0.007), 0.005, "instrument", "indigo", pitch_case)
            pose.skin("Insulated supply lead", [
                (pack + Vector((0.036, -0.112, -0.063)), 0.010, 0.010),
                (pelvis + Vector((0.028, -0.089, -0.020)), 0.010, 0.010),
                (elbow + Vector((0.008, -0.011, -0.014)), 0.009, 0.009),
                (console + Vector((-0.035, 0, -0.017)), 0.008, 0.008),
            ], 5, "pack_trim")
    return pose


def make_actor(pose):
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(pose.points, [], pose.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Geometry validation changed topology")
    actor = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(actor)
    uv = mesh.uv_layers.new(name="VATIndex")
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for polygon, swatch in zip(mesh.polygons, pose.face_colors, strict=True):
        value = vat.rgba(PALETTE[swatch])
        for corner in polygon.loop_indices:
            uv.uv[corner].vector = ((mesh.loops[corner].vertex_index + 0.5) / len(pose.points), 0.5)
            colors.data[corner].color = value
    material = bpy.data.materials.new("Sanitäter fabric and ceramic")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = "WS2Color"
    surface = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = 0.70
    mesh.materials.append(material)
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    return actor


def verify_palette(fbx, pose):
    verify_fbx(fbx, pose.points, pose.faces)
    root, _ = parse_fbx.parse(str(fbx))
    layer = child(child(child(root, b"Objects"), b"Geometry"), b"LayerElementColor")
    if child(layer, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError("FBX palette must be stored per corner")
    entries = child(layer, b"Colors").props[0]
    reference = child(layer, b"ReferenceInformationType").props[0]
    indices = child(layer, b"ColorIndex").props[0] if reference == b"IndexToDirect" else range(len(entries) // 4)
    expected = [vat.rgba(PALETTE[swatch]) for swatch in pose.face_colors for _ in range(3)]
    colors = [tuple(entries[4 * index:4 * index + 4]) for index in indices]
    worst = max(abs(a - b) for corner, target in zip(colors, expected, strict=True)
                for a, b in zip(corner, target, strict=True))
    if worst > 0.01 or len(set(colors)) != len(set(expected)):
        raise ValueError("FBX palette differs from Blender source")
    return len(set(colors)), worst


def presentation():
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.color_type = "VERTEX"
    shading.show_cavity = True
    shading.cavity_type = "BOTH"
    shading.curvature_ridge_factor = 1.1
    shading.curvature_valley_factor = 0.65
    shading.background_type = "WORLD"
    scene.world = bpy.data.worlds.new("Innenstadt asphalt")
    scene.world.color = (0.056, 0.065, 0.080)
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = scene.render.resolution_y = 600
    top = vat.make_camera("Arena view", (-0.12, -0.23, 1.46), (-0.015, 0, 0.26), 0.67)
    angle = vat.make_camera("Dorsal three quarter", (-0.73, -0.88, 0.94), (-0.025, 0, 0.28), 0.78)
    scene.camera = top
    return top, angle


def measure_walk(poses):
    def bounds(points):
        axes = tuple(zip(*points, strict=True))
        return [[min(axis) for axis in axes], [max(axis) for axis in axes]]

    phase_motion = [
        max((a - b).length for a, b in zip(previous.points, following.points, strict=True))
        for previous, following in zip(poses, poses[1:] + poses[:1], strict=True)
    ]
    return {
        "baseMeshBoundsMeters": bounds(poses[0].points),
        "animatedMeshBoundsMeters": bounds([point for pose in poses for point in pose.points]),
        "maxAdjacentMotionMeters": max(phase_motion),
        "loopBoundaryMotionMeters": phase_motion[-1],
    }


def build(target, previews):
    target.mkdir(parents=True, exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    poses = [build_pose(index / FRAMES) for index in range(FRAMES)]
    shift_to_floor(poses)
    base = poses[0]
    if len(base.faces) > 1400 or len(base.points) > 1024:
        raise ValueError("Sanitäter exceeds the mesh or atlas budget")
    for pose in poses:
        if pose.faces != base.faces or pose.face_colors != base.face_colors:
            raise ValueError("Walk poses changed ordered topology or color assignments")
        boot_levels = [min(pose.points[index].z for index in pose.parts[f"Boot {side}"]) for side in (-1, 1)]
        if not (abs(min(boot_levels)) < 1e-6 and min(boot_levels) > -1e-6):
            raise ValueError("At least one boot must plant on the ground through the walk")

    actor = make_actor(base)
    fbx, atlas, source = (target / name for name in (f"{ASSET}.fbx", ATLAS, SOURCE))
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
        bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="LINEAR", prioritize_active_color=True,
    )
    swatches, color_error = verify_palette(fbx, base)
    extent, low, high, error = vat.encode_atlas(atlas, poses)
    vat.editor_animation(actor, poses)
    actor["Forward axis"] = "+X (Unreal)"
    actor["Animation"] = "Loaded walk. 20 poses at 24 fps."
    scene = bpy.context.scene
    scene.render.fps = FPS
    top, angle = presentation()
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)

    metadata = {
        "asset": ASSET, "frames": FRAMES, "fps": FPS, "atlasWidth": len(base.points),
        "vertexCounts": [len(base.points)], "triangles": len(base.faces), "materialSlots": 1,
        "extent": extent, "extentUnits": [value * 100 for value in extent],
        "boundsMin": low, "boundsMax": high,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in m and extentUnits in cm",
        "baseVertices": [tuple(point) for point in base.points],
        "unrealBaseVerticesCm": [[x * 100, -y * 100, z * 100] for x, y, z in base.points],
        "maxAtlasDecodeErrorMeters": error,
        "cornerColorAttribute": "WS2Color", "cornerColors": swatches,
        "maxLinearColorQuantizationError": color_error,
        "sourceSha256": vat.digest(source), "fbxSha256": vat.digest(fbx), "atlasSha256": vat.digest(atlas),
        **measure_walk(poses),
    }
    (target / METADATA).write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_MEDIC_VAT_OK triangles={len(base.faces)} atlas={len(base.points)}x{FRAMES} swatches={swatches}", flush=True)

    if previews:
        for name, camera, frame in (("arena", top, 1), ("arena", top, 7), ("detail", angle, 7)):
            scene.camera = camera
            scene.frame_set(frame)
            scene.render.filepath = str(target / f"medic-{name}-{frame:02}.png")
            bpy.ops.render.render(write_still=True)


def verify_saved(target):
    metadata = json.loads((target / METADATA).read_text(encoding="utf-8"))
    for name, key in ((SOURCE, "sourceSha256"), (f"{ASSET}.fbx", "fbxSha256"), (ATLAS, "atlasSha256")):
        if vat.digest(target / name) != metadata[key]:
            raise ValueError(f"{name} no longer matches the original bake")
    bpy.ops.wm.open_mainfile(filepath=str(target / SOURCE))
    scene = bpy.context.scene
    actor = bpy.data.objects[ASSET]
    width = metadata["atlasWidth"]
    if len(actor.data.vertices) != width or len(actor.data.materials) != 1 or scene.render.fps != FPS:
        raise ValueError("Saved source lost a mesh, animation or material property")
    raw = zlib.decompress((target / ATLAS).read_bytes()[41:-16])
    pitch = 1 + width * 4
    base = [Vector(position) for position in metadata["baseVertices"]]
    extent = metadata["extent"]
    worst = [0.0, 0.0, 0.0]
    for frame in range(FRAMES):
        scene.frame_set(frame + 1)
        evaluated = actor.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = evaluated.to_mesh()
        try:
            for index, (vertex, origin) in enumerate(zip(mesh.vertices, base, strict=True)):
                dx, dy, dz = vertex.co - origin
                pixel = frame * pitch + 1 + index * 4
                for axis, expected in enumerate((dx, -dy, dz)):
                    decoded = (2.0 * raw[pixel + axis] / 255.0 - 1.0) * extent[axis]
                    worst[axis] = max(worst[axis], abs(decoded - expected))
        finally:
            evaluated.to_mesh_clear()
    if any(error > bound / 255.0 + 1e-6 for error, bound in zip(worst, extent, strict=True)):
        raise ValueError(f"Saved source animation disagrees with exported atlas: {worst}")
    print(f"WS2_MEDIC_REOPEN_OK positions={width * FRAMES} maxErrorMeters={worst}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--preview", action="store_true")
    parser.add_argument("--verify-only", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    target = args.output_dir.resolve()
    if args.verify_only:
        verify_saved(target)
    else:
        build(target, args.preview)


if __name__ == "__main__":
    main()
