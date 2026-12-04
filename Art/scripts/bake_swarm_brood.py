"""Build the low, split-clawed Brut mesh, editable gait and matching Unreal VAT."""

import argparse
import importlib.util
import json
from math import cos, pi, sin, tau
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx


ART = Path(__file__).resolve().parent
ASSET = "SM_SwarmBrood"
FRAMES = 20
FPS = 36
PALETTE = {
    "shell": "AD522D",
    "ridge": "D38147",
    "shell_edge": "7D3828",
    "joint": "573228",
    "leg": "995338",
    "bone": "D3A271",
    "tip": "E1B778",
    "underside": "42302A",
    "eye": "D98C60",
    "pincer": "9A4930",
}


def load_baker(name):
    spec = importlib.util.spec_from_file_location(name, ART / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def gait(cycle):
    phase = cycle % 1.0
    if phase < 0.57:
        return 0.035 * cos(pi * phase / 0.57), 0.0
    progress = (phase - 0.57) / 0.43
    return -0.035 * cos(pi * progress), 0.033 * sin(pi * progress) ** 2


def build_pose(clip, cycle):
    mesh = clip.Pose()
    sway = 0.009 * sin(tau * cycle)
    lift = 0.005 * (1.0 - cos(2.0 * tau * cycle))

    def center(x, y, z):
        return x, y + sway, z + lift

    def look(color, shade, contrast):
        def facet(level, sector):
            if sector in (1, 2, 3, 4):
                return contrast if level == 1 and sector in (2, 3) else color
            return shade
        return facet

    mesh.skin("Abdomen", [
        (center(-0.205, 0, 0.068), 0.019, 0.014),
        (center(-0.168, 0, 0.080), 0.080, 0.039),
        (center(-0.112, 0, 0.089), 0.106, 0.057),
        (center(-0.050, 0, 0.091), 0.098, 0.045),
        (center(-0.006, 0, 0.083), 0.067, 0.030),
    ], 8, look("shell", "shell_edge", "ridge"), cap="shell_edge")
    mesh.skin("Thorax", [
        (center(-0.052, 0, 0.082), 0.074, 0.027),
        (center(-0.018, 0, 0.092), 0.088, 0.045),
        (center(0.038, 0, 0.084), 0.079, 0.036),
        (center(0.071, 0, 0.067), 0.051, 0.022),
    ], 6, look("shell", "joint", "bone"), cap="underside")
    mesh.skin("Head", [
        (center(0.045, 0, 0.065), 0.044, 0.022),
        (center(0.091, 0, 0.063), 0.051, 0.028),
        (center(0.130, 0, 0.061), 0.025, 0.015),
    ], 6, look("pincer", "joint", "ridge"), cap="bone")

    for side in (-1, 1):
        eye_y = side * 0.040
        mesh.skin(f"Eye {side}", [
            (center(0.083, eye_y, 0.079), 0.012, 0.010),
            (center(0.116, eye_y, 0.074), 0.007, 0.007),
        ], 5, "eye")

        opening = 0.010 * sin(tau * cycle + side * 0.4)
        mesh.skin(f"Pincer joint {side}", [
            (center(0.027, side * 0.051, 0.066), 0.029, 0.026),
            (center(0.096, side * 0.098, 0.056), 0.033, 0.026),
            (center(0.139, side * 0.112, 0.052), 0.029, 0.019),
        ], 5, look("pincer", "joint", "ridge"))
        mesh.skin(f"Outer claw {side}", [
            (center(0.123, side * 0.118, 0.057), 0.031, 0.025),
            (center(0.185, side * (0.147 + opening), 0.051), 0.027, 0.016),
            (center(0.247, side * (0.120 + 1.4 * opening), 0.041), 0.022, 0.012),
            (center(0.279, side * (0.100 + 1.4 * opening), 0.043), 0.006, 0.006),
        ], 5, lambda level, sector: "tip" if level == 2 else ("pincer" if sector < 3 else "shell_edge"),
            cap="bone")
        mesh.skin(f"Inner claw {side}", [
            (center(0.126, side * 0.106, 0.054), 0.028, 0.020),
            (center(0.177, side * (0.081 - opening), 0.043), 0.019, 0.012),
            (center(0.226, side * (0.058 - opening), 0.047), 0.006, 0.005),
        ], 5, lambda level, sector: "bone" if level else "pincer")

        for leg, (root_x, root_y, knee_x, knee_y, foot_x, foot_y) in enumerate((
            (0.022, 0.063, 0.045, 0.167, 0.034, 0.229),
            (-0.043, 0.071, -0.067, 0.184, -0.094, 0.246),
            (-0.116, 0.075, -0.147, 0.150, -0.211, 0.219),
        )):
            step, rise = gait(cycle + 0.5 * ((leg + (side == 1)) % 2))
            mesh.skin(f"Leg {side} {leg}", [
                (center(root_x, side * root_y, 0.058), 0.020, 0.016),
                (center(knee_x + 0.45 * step, side * knee_y, 0.077 + 0.35 * rise), 0.018, 0.014),
                ((foot_x + 0.81 * step, side * (foot_y - 0.021), 0.017 + rise), 0.013, 0.012),
                ((foot_x + step, side * foot_y, 0.010 + rise), 0.005, 0.009),
            ], 5, lambda level, sector: ("joint", "leg", "bone")[level], cap="leg")
    return mesh


def make_actor(clip, pose):
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(pose.points, [], pose.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Geometry validation modified the authored mesh")
    actor = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(actor)
    uv = mesh.uv_layers.new(name="VATIndex")
    corners = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = corners
    for polygon, swatch in zip(mesh.polygons, pose.face_colors, strict=True):
        color = clip.rgba(PALETTE[swatch])
        for loop in polygon.loop_indices:
            index = mesh.loops[loop].vertex_index
            uv.uv[loop].vector = ((index + 0.5) / len(pose.points), 0.5)
            corners.data[loop].color = color
    material = bpy.data.materials.new("Brut chitin and bone")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = "WS2Color"
    principal = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], principal.inputs["Base Color"])
    principal.inputs["Roughness"].default_value = 0.69
    mesh.materials.append(material)
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    return actor


def verify_fbx_colors(tank, clip, fbx, pose):
    tank.verify_fbx(fbx, pose.points, pose.faces)
    root, _ = parse_fbx.parse(str(fbx))
    layer = tank.child(tank.child(tank.child(root, b"Objects"), b"Geometry"), b"LayerElementColor")
    if tank.child(layer, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError("Export lost the per-corner color channel")
    data = tank.child(layer, b"Colors").props[0]
    mapping = tank.child(layer, b"ReferenceInformationType").props[0]
    indices = tank.child(layer, b"ColorIndex").props[0] if mapping == b"IndexToDirect" else range(len(data) // 4)
    palette = [clip.rgba(PALETTE[name]) for name in pose.face_colors for _ in range(3)]
    errors = []
    actual = set()
    for index, expected in zip(indices, palette, strict=True):
        corner = tuple(data[4 * index:4 * index + 4])
        actual.add(corner)
        errors.append(max(abs(x - y) for x, y in zip(corner, expected, strict=True)))
    if max(errors) > 0.01 or len(actual) != len(set(palette)):
        raise ValueError("Export changed the corner palette")
    return len(actual), max(errors)


def shift_to_floor(poses):
    ground = min(point.z for pose in poses for point in pose.points)
    for pose in poses:
        for index in range(len(pose.points)):
            pose.points[index].z -= ground


def animate(actor, poses):
    scene = bpy.context.scene
    scene.render.fps = FPS
    scene.frame_start = 1
    scene.frame_end = FRAMES
    actor.shape_key_add(name="Basis")
    for index, pose in enumerate(poses[1:], 1):
        key = actor.shape_key_add(name=f"Stride {index:02}")
        for data, point in zip(key.data, pose.points, strict=True):
            data.co = point
        for frame, strength in ((index, 0), (index + 1, 1), (index + 2, 0)):
            key.value = strength
            key.keyframe_insert(data_path="value", frame=frame)
    scene.frame_set(1)


def cameras_for(clip):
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
    scene.world = bpy.data.worlds.new("Warmer Damm shadow")
    scene.world.color = (0.042, 0.057, 0.042)
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = 560
    scene.render.resolution_y = 560
    scene.render.resolution_percentage = 100
    top = clip.make_camera("Arena view", (0.022, -0.25, 1.45), (0.018, 0, 0.06), 0.66)
    angle = clip.make_camera("Dorsal three quarter", (0.67, -0.82, 0.67), (0.018, 0, 0.07), 0.72)
    scene.camera = top
    return top, angle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--preview", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    target = args.output_dir.resolve()
    target.mkdir(parents=True, exist_ok=False)
    sys.dont_write_bytecode = True
    clip = load_baker("bake_runner_feral")
    tank = load_baker("bake_tank_armored")
    if clip.FRAMES != FRAMES:
        raise ValueError("The shared atlas writer must use the same row count")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0

    poses = [build_pose(clip, index / FRAMES) for index in range(FRAMES)]
    seed = poses[0]
    shift_to_floor(poses)
    measures = clip.boundaries(poses)
    if len(seed.faces) > 600 or any(
            (seed.points[vertex] - poses[FRAMES // 2].points[vertex]).length < 0.018
            for name, indices in seed.parts.items() if name.startswith("Leg")
            for vertex in (indices.stop - 3,)):
        raise ValueError("Brut exceeded its triangle budget or lost alternating foot travel")

    actor = make_actor(clip, seed)
    fbx = target / f"{ASSET}.fbx"
    atlas = target / f"{ASSET}_VAT.png"
    source = target / "enemy_swarm_brood.blend"
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
        bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="LINEAR", prioritize_active_color=True,
    )
    colors, color_error = verify_fbx_colors(tank, clip, fbx, seed)
    extent, low, high, error = clip.encode_atlas(atlas, poses)
    animate(actor, poses)
    cameras = cameras_for(clip)
    actor["Front Axis"] = "+X in Unreal"
    actor["Gait"] = "Alternating tripod, 20 poses at 36 fps."
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)

    metadata = {
        "asset": ASSET, "frames": FRAMES, "fps": FPS, "atlasWidth": len(seed.points),
        "vertexCounts": [len(seed.points)], "triangles": len(seed.faces), "materialSlots": 1,
        "extent": extent, "extentUnits": [bound * 100 for bound in extent],
        "boundsMin": low, "boundsMax": high,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in m and extentUnits in cm",
        "baseVertices": [tuple(point) for point in seed.points],
        "unrealBaseVerticesCm": [[x * 100, -y * 100, z * 100] for x, y, z in seed.points],
        "maxAtlasDecodeErrorMeters": error,
        "cornerColorAttribute": "WS2Color", "cornerColors": colors,
        "maxLinearColorQuantizationError": color_error,
        "sourceSha256": clip.digest(source), "fbxSha256": clip.digest(fbx), "atlasSha256": clip.digest(atlas),
        **measures,
    }
    (target / f"{ASSET}_VAT.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_SWARM_VAT_OK triangles={len(seed.faces)} atlas={len(seed.points)}x{FRAMES} colorSwatches={colors}",
          flush=True)

    if args.preview:
        scene = bpy.context.scene
        for name, camera, frame in (("top", cameras[0], 1), ("top", cameras[0], 11), ("oblique", cameras[1], 6)):
            scene.camera = camera
            scene.frame_set(frame)
            scene.render.filepath = str(target / f"brood-{name}-{frame:02}.png")
            bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main()
