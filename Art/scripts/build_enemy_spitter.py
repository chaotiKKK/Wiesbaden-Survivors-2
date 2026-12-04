"""Build SpitterReservoir with a readable dorsal tank and editable Unreal VAT."""

import argparse
import json
from math import cos, sin, tau
from pathlib import Path
import sys
import zlib

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Vector


sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bake_runner_feral as vat
from bake_swarm_brood import shift_to_floor
from bake_tank_armored import child, verify_fbx


ASSET = "SM_SpitterReservoir"
SOURCE = "enemy_spitter_reservoir.blend"
ATLAS = f"{ASSET}_VAT.png"
METADATA = f"{ASSET}_VAT.json"
FRAMES = vat.FRAMES
FPS = 24
PALETTE = {
    "underbody": "302826",
    "joint": "4B4131",
    "limb": "63503B",
    "limb_plate": "886D47",
    "talon": "C3AE87",
    "shell": "6A7150",
    "shell_edge": "424C3B",
    "shoulder_ridge": "8F9562",
    "frame": "3E4742",
    "brace": "666A58",
    "latch": "C1A35E",
    "plenum": "65753C",
    "reservoir": "ACC24E",
    "reservoir_light": "D3DE74",
    "reservoir_dark": "79883E",
    "mouth": "3B2A31",
    "palate": "784847",
    "bone": "C9B997",
    "eyeglow": "F0BA69",
}


def build_pose(cycle):
    pose = vat.Pose()
    phase = tau * cycle
    bob = 0.012 * (1.0 - cos(2 * phase)) * 0.5
    sway = 0.013 * sin(phase)
    breath = 0.5 + 0.5 * sin(phase - 0.4)

    def body(x, y, z):
        return Vector((x, y + sway * (0.7 + x), z + bob))

    pose.skin("Ventral rib cage", [
        (body(-.237, .000, .137), .039, .035),
        (body(-.150, .000, .152), .080, .055),
        (body(+.014, .000, .185), .099, .069),
        (body(+.158, .000, .185), .074, .059),
        (body(+.205, .000, .178), .043, .035),
    ], 8, lambda tier, sector: "joint" if sector in (1, 2, 3) else "underbody")
    pose.skin("Segmented vertebral guard", [
        (body(-.248, -.006, .170), .029, .023),
        (body(-.176, -.004, .212), .065, .049),
        (body(-.065, .001, .251), .118, .068),
        (body(+.077, .001, .242), .126, .065),
        (body(+.172, .002, .212), .069, .045),
    ], 8, lambda tier, sector: "shoulder_ridge" if tier in (0, 3) and sector in (1, 2, 3)
        else "shell" if sector in (0, 1, 2, 3) else "shell_edge")

    tank_shift = .006 * sin(phase + .3)
    tank_width = .087 + .010 * breath
    tank_height = .052 + .009 * breath
    pose.skin("Dorsal acid reservoir", [
        (body(-.213, tank_shift, .270), .037, .033),
        (body(-.173, tank_shift, .304), tank_width * .85, tank_height * .8),
        (body(-.092, tank_shift, .322), tank_width, tank_height),
        (body(-.018, tank_shift, .321), tank_width * .95, tank_height * .87),
        (body(+.050, tank_shift, .286), .044, .031),
    ], 10, lambda tier, sector: "reservoir_light" if tier in (1, 2) and sector in (2, 3)
        else "reservoir" if sector in (0, 1, 2, 3, 4) else "reservoir_dark", cap="plenum")
    for band, x in enumerate((-.153, .014)):
        base = .307 + .010 * breath
        pose.skin(f"Canister collar {band}", [
            (body(x - .010, tank_shift, base), tank_width * .91, tank_height * .85),
            (body(x, tank_shift, base), tank_width * 1.07, tank_height * 1.03),
            (body(x + .012, tank_shift, base), tank_width*.96, tank_height*.91),
        ], 8, lambda tier, sector: "brace" if sector in (1, 2, 3) else "frame")
    pose.skin("Canted purge valve", [
        (body(-.207, -.083, .249), .022, .020),
        (body(-.166, -.111, .279), .028, .027),
        (body(-.122, -.108, .309), .020, .019),
    ], 6, "frame", cap="latch")
    pose.skin("Feed duct", [
        (body(+.041, .047, .285), .024, .027),
        (body(+.095, .041, .264), .026, .023),
        (body(+.190, .027, .219), .036, .029),
    ], 6, "plenum")

    jaw_sway = .009 * sin(phase + .9)
    pose.skin("Wedge skull and bony brow", [
        (body(.119, -.007, .218), .039, .034),
        (body(.182, -.006, .224), .065, .048),
        (body(.244, -.005, .210), .059, .037),
        (body(.281, -.004, .195), .047, .026),
    ], 8, lambda tier, sector: "shoulder_ridge" if tier == 0 and sector in (1, 2, 3)
        else "bone" if sector in (1, 2, 3) else "shell_edge")
    pose.skin("Acid throat", [
        (body(.217, -.004, .174), .036, .018),
        (body(.264, -.004, .170 - jaw_sway), .043, .021),
        (body(.299, -.005, .163 - jaw_sway), .027, .012),
    ], 6, lambda tier, sector: "palate" if tier == 0 else "mouth")
    for side in (-1, 1):
        long_jaw = .035 if side == 1 else 0
        spread = .047 + side * jaw_sway
        pose.skin(f"Splayed mandible {side}", [
            (body(.191, side * .058, .183), .033, .031),
            (body(.254, side * .071, .162 - jaw_sway), .029, .023),
            (body(.300 + long_jaw, side * .068, .152 - jaw_sway), .023, .017),
            (body(.345 + long_jaw, side * spread, .150 - jaw_sway), .008, .008),
        ], 6, lambda tier, sector: "shell_edge" if tier == 0 else "bone" if sector in (0, 1, 2, 3) else "shell",
            cap="talon")
        pose.skin(f"Amber eye {side}", [
            (body(.214, side * .047, .242), .016, .009),
            (body(.250, side * .038, .239), .010, .007),
        ], 5, "eyeglow")

        # Diagonal pairs alternate contact. The feet sit lower and spread away from the readable tank.
        for leg, root_x in enumerate((.119, -.119)):
            step, lift, _ = vat.gait(cycle + .5 * ((leg + (side == 1)) % 2))
            step *= .47
            lift *= .54
            knee_x = root_x + (.055 if leg == 0 else -.025)
            toe_x = root_x + (.082 if leg == 0 else -.065)
            name = f"Clawed stride {side} {leg}"
            pose.skin(name, [
                (body(root_x, side * .089, .183), .029, .028),
                (body(knee_x + step * .44, side * .168, .113 + lift * .3), .023, .024),
                (Vector((toe_x + step, side * .198, .021 + lift)), .014, .017),
                (Vector((toe_x + step + .034, side * .212, .010 + lift)), .007, .009),
            ], 6, lambda tier, sector: "talon" if tier == 2 else "limb_plate" if sector in (1, 2, 3) else "limb",
                cap="limb")
            ground = min(pose.points[index].z for index in pose.parts[name])
            for index in pose.parts[name]:
                pose.points[index].z += lift - ground
    return pose


def make_actor(pose):
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(pose.points, [], pose.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Geometry validation altered ordered vertices")
    actor = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(actor)
    uv = mesh.uv_layers.new(name="VATIndex")
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for polygon, swatch in zip(mesh.polygons, pose.face_colors, strict=True):
        color = vat.rgba(PALETTE[swatch])
        for corner in polygon.loop_indices:
            uv.uv[corner].vector = ((mesh.loops[corner].vertex_index + 0.5) / len(pose.points), 0.5)
            colors.data[corner].color = color
    material = bpy.data.materials.new("Spitter chitin and dorsal reservoir")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = "WS2Color"
    surface = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = 0.68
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
    error = max(abs(a - b) for corner, target in zip(colors, expected, strict=True)
                for a, b in zip(corner, target, strict=True))
    if error > 0.01 or len(set(colors)) != len(set(expected)):
        raise ValueError("FBX palette differs from Blender source")
    return len(set(colors)), error


def bounds(points):
    axes = tuple(zip(*points, strict=True))
    return [[min(axis) for axis in axes], [max(axis) for axis in axes]]


def build(target, previews):
    target.mkdir(parents=True, exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    poses = [build_pose(index / FRAMES) for index in range(FRAMES)]
    shift_to_floor(poses)
    base = poses[0]
    if not (250 <= len(base.faces) <= 850 and len(base.points) <= 1024):
        raise ValueError(f"Outside the Spitter geometry budget: {len(base.faces)} tris and {len(base.points)} vertices")
    for pose in poses:
        if pose.faces != base.faces or pose.face_colors != base.face_colors:
            raise ValueError("Animation altered topology or palette")
        feet = [min(pose.points[i].z for i in pose.parts[f"Clawed stride {side} {leg}"])
                for side in (-1, 1) for leg in range(2)]
        if abs(min(feet)) > 1e-6 or sum(abs(z) < 1e-6 for z in feet) < 2:
            raise ValueError("A diagonal pair must stay planted through the gait")
    motion = [max((a - b).length for a, b in zip(earlier.points, following.points, strict=True))
              for earlier, following in zip(poses, poses[1:] + poses[:1], strict=True)]
    if not (.01 < max(motion) < .10 and motion[-1] < .05):
        raise ValueError("Gait has too little motion or a discontinuity")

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
    extent, low, high, atlas_error = vat.encode_atlas(atlas, poses)
    vat.editor_animation(actor, poses)
    actor["Forward axis"] = "+X (Unreal)"
    actor["Animation"] = "Diagonal four-leg gait with dorsal reservoir and mandible breathing"
    scene = bpy.context.scene
    scene.render.fps = FPS
    top, angle = vat.scene_presentation()
    top.data.ortho_scale = .81
    angle.location = (.93, -1.03, .86)
    angle.rotation_euler = (Vector((.025, 0, .185)) - angle.location).to_track_quat("-Z", "Y").to_euler()
    angle.data.ortho_scale = .83
    scene.world.color = (.047, .060, .055)
    scene.render.resolution_x = scene.render.resolution_y = 600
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
        "baseMeshBoundsMeters": bounds(base.points),
        "animatedMeshBoundsMeters": bounds([point for pose in poses for point in pose.points]),
        "maxAdjacentMotionMeters": max(motion), "loopBoundaryMotionMeters": motion[-1],
        "maxAtlasDecodeErrorMeters": atlas_error,
        "cornerColorAttribute": "WS2Color", "cornerColors": swatches,
        "maxLinearColorQuantizationError": color_error,
        "sourceSha256": vat.digest(source), "fbxSha256": vat.digest(fbx), "atlasSha256": vat.digest(atlas),
    }
    (target / METADATA).write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_SPITTER_VAT_OK triangles={len(base.faces)} atlas={len(base.points)}x{FRAMES} swatches={swatches}", flush=True)

    if previews:
        for name, camera, frame, size in (
            ("arena", top, 1, 600), ("arena", top, 9, 600), ("detail", angle, 9, 600), ("crowd-size", top, 9, 36),
        ):
            scene.camera = camera
            scene.frame_set(frame)
            scene.render.resolution_x = scene.render.resolution_y = size
            scene.render.filepath = str(target / f"spitter-{name}-{frame:02}.png")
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
    errors = [0.0, 0.0, 0.0]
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
                    errors[axis] = max(errors[axis], abs(decoded - expected))
        finally:
            evaluated.to_mesh_clear()
    if any(error > bound / 255.0 + 1e-6 for error, bound in zip(errors, extent, strict=True)):
        raise ValueError(f"Saved editable pose differs from the atlas: {errors}")
    print(f"WS2_SPITTER_REOPEN_OK positions={width * FRAMES} maxErrorMeters={errors}", flush=True)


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
