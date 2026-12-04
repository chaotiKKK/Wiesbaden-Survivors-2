"""Build the Schütze's guarded stride and export the paired mesh and Unreal VAT."""

import argparse
import json
from math import cos, sin, tau
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from bake_swarm_brood import animate, load_baker, shift_to_floor


ASSET = "SM_ShooterLookout"
FRAMES = 20
FPS = 24
PALETTE = {
    "jacket": "456B77",
    "jacket_dark": "31505F",
    "pad": "5F8B96",
    "pad_dark": "4D6F7E",
    "cloth": "515A62",
    "cloth_seam": "6D7479",
    "boot": "38454E",
    "helmet": "687E82",
    "face": "CEBB92",
    "glove": "75818A",
    "body": "486079",
    "casing": "2C3C57",
    "nose": "455F78",
    "indicator": "75B7BC",
}


def build_pose(baker, cycle):
    pose = baker.Pose()
    phase = tau * cycle
    sway = 0.008 * sin(phase)
    bob = 0.010 * (1 - cos(2 * phase)) / 2
    pelvis = Vector((-0.032, sway * 0.7, 0.319 + bob))
    collar = Vector((0.016 + 0.006 * sin(phase), sway, 0.462 + bob))
    aim = Vector((0.0, -0.040 + sway * 0.42, 0.433 + bob * 0.45))

    pose.skin("Quilted coat", [
        (pelvis + Vector((-0.016, 0, -0.032)), 0.080, 0.055),
        (pelvis + Vector((0.004, 0, 0.006)), 0.087, 0.066),
        (collar + Vector((-0.018, 0, -0.038)), 0.114, 0.081),
        (collar, 0.074, 0.059),
    ], 8, lambda tier, side: "jacket_dark" if side in (1, 2, 3) else "jacket")

    head = collar + Vector((0.026, -0.006, 0.046))
    pose.skin("Shell helmet", [
        (head + Vector((-0.047, 0, 0.003)), 0.027, 0.035),
        (head + Vector((-0.019, 0, 0.007)), 0.051, 0.056),
        (head + Vector((0.020, 0, 0.003)), 0.050, 0.047),
        (head + Vector((0.060, 0, -0.019)), 0.036, 0.034),
    ], 8, "helmet")
    pose.skin("Sand face plate", [
        (head + Vector((0.044, 0, 0.007)), 0.044, 0.035),
        (head + Vector((0.079, 0, -0.013)), 0.032, 0.021),
    ], 6, "face")

    for side in (-1, 1):
        step, lift, angle = baker.gait(cycle + (0.5 if side > 0 else 0))
        step *= 0.63
        lift *= 0.56
        lateral = side * (0.064 + 0.014 * lift / 0.051)
        ankle = Vector((step, lateral, 0.040 + lift))
        hip = pelvis + Vector((-0.006, side * 0.058, 0.002))
        knee = hip.lerp(ankle, 0.47) + Vector((0.061, side * 0.007, 0.006))
        pose.skin(f"Trouser {side}", [
            (hip, 0.053, 0.045),
            (knee, 0.044, 0.039),
            (knee.lerp(ankle, 0.62), 0.033, 0.031),
            (ankle, 0.026, 0.025),
        ], 6, lambda tier, sector: "cloth_seam" if sector == (0 if side > 0 else 3) else "cloth")

        boot = f"Boot {side}"
        turn = Matrix.Rotation(angle * 0.52, 3, "Y")
        pose.skin(boot, [
            (ankle + turn @ Vector((-0.045, 0, -0.010)), 0.028, 0.025),
            (ankle + turn @ Vector((0.021, 0, -0.012)), 0.033, 0.027),
            (ankle + turn @ Vector((0.071, 0, -0.018)), 0.024, 0.018),
        ], 6, "boot")
        grounded = lift - min(pose.points[index].z for index in pose.parts[boot])
        for index in pose.parts[boot]:
            pose.points[index].z += grounded

        shoulder = collar + Vector((-0.022 if side < 0 else 0.001, side * 0.099, -0.014))
        pad_breadth = 0.078 if side < 0 else 0.061
        pose.skin(f"Shoulder shield {side}", [
            (shoulder + Vector((-0.063, 0, -0.008)), 0.031, 0.031),
            (shoulder + Vector((-0.024, side * 0.023, 0.011)), pad_breadth, 0.050),
            (shoulder + Vector((0.055 if side < 0 else 0.035, side * 0.024, 0.004)), pad_breadth * 0.84, 0.044),
            (shoulder + Vector((0.078 if side < 0 else 0.054, side * 0.012, -0.011)), 0.025, 0.023),
        ], 6, lambda tier, sector: "pad" if sector in (1, 2) else "pad_dark")

        hand = aim + Vector((0.110 if side < 0 else 0.189, side * 0.042, -0.040))
        elbow = shoulder + Vector((0.041 if side < 0 else 0.080, side * 0.044, -0.106))
        pose.skin(f"Guarded sleeve {side}", [
            (shoulder + Vector((0.012, 0, -0.021)), 0.048, 0.048),
            (elbow, 0.041, 0.038),
            (elbow.lerp(hand, 0.67), 0.033, 0.032),
            (hand, 0.026, 0.026),
        ], 6, lambda tier, sector: "pad_dark" if tier == 1 else "jacket_dark")
        pose.skin(f"Glove {side}", [
            (hand - Vector((0.011, 0, 0)), 0.029, 0.028),
            (hand + Vector((0.028, -side * 0.007, 0.009)), 0.028, 0.026),
        ], 6, "glove")

    # The oversized emitter is an opaque game prop with a broad, top-facing status band.
    def projector_color(tier, sector):
        if tier == 2 and sector in (1, 2, 3):
            return "indicator"
        if tier == 3:
            return "nose"
        return "body" if sector in (1, 2, 3) else "casing"

    pose.skin("Quarantine emitter", [
        (aim + Vector((0.079, 0, -0.005)), 0.030, 0.035),
        (aim + Vector((0.142, 0, 0.007)), 0.062, 0.050),
        (aim + Vector((0.197, 0, 0.008)), 0.058, 0.042),
        (aim + Vector((0.249, 0, 0.007)), 0.060, 0.045),
        (aim + Vector((0.301, 0, 0.007)), 0.050, 0.040),
    ], 8, projector_color, cap="casing")
    return pose


def make_actor(baker, pose):
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(pose.points, [], pose.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Geometry validation changed exported topology")
    actor = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(actor)
    uv = mesh.uv_layers.new(name="VATIndex")
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for polygon, swatch in zip(mesh.polygons, pose.face_colors, strict=True):
        value = baker.rgba(PALETTE[swatch])
        for loop in polygon.loop_indices:
            vertex = mesh.loops[loop].vertex_index
            uv.uv[loop].vector = ((vertex + 0.5) / len(pose.points), 0.5)
            colors.data[loop].color = value
    material = bpy.data.materials.new("Lookout fabric, ceramic and enamel")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = "WS2Color"
    surface = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = 0.72
    mesh.materials.append(material)
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    return actor


def verify_fbx_palette(tank, baker, path, pose):
    tank.verify_fbx(path, pose.points, pose.faces)
    root, _ = parse_fbx.parse(str(path))
    geometry = tank.child(tank.child(root, b"Objects"), b"Geometry")
    layer = tank.child(geometry, b"LayerElementColor")
    if tank.child(layer, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError("FBX palette is not stored per corner")
    data = tank.child(layer, b"Colors").props[0]
    mode = tank.child(layer, b"ReferenceInformationType").props[0]
    indices = tank.child(layer, b"ColorIndex").props[0] if mode == b"IndexToDirect" else range(len(data) // 4)
    expected = [baker.rgba(PALETTE[key]) for key in pose.face_colors for _ in range(3)]
    colors = [tuple(data[4 * index:4 * index + 4]) for index in indices]
    errors = [abs(a - b) for corner, target in zip(colors, expected, strict=True)
              for a, b in zip(corner, target, strict=True)]
    if max(errors) > 0.01 or len(set(colors)) != len(set(expected)):
        raise ValueError("FBX corner palette differs from Blender source")
    return len(set(colors)), max(errors)


def add_presentation(baker):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    display = scene.display.shading
    display.light = "STUDIO"
    display.color_type = "VERTEX"
    display.show_cavity = True
    display.cavity_type = "BOTH"
    display.curvature_ridge_factor = 1.0
    display.curvature_valley_factor = 0.65
    display.background_type = "WORLD"
    scene.world = bpy.data.worlds.new("Warmer Damm shade")
    scene.world.color = (0.046, 0.060, 0.048)
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = scene.render.resolution_y = 600
    scene.render.resolution_percentage = 100
    top = baker.make_camera("Arena view", (0.10, -0.34, 1.42), (0.09, 0, 0.30), 0.69)
    angle = baker.make_camera("Front three quarter", (0.72, -0.92, 0.90), (0.07, 0, 0.34), 0.78)
    scene.camera = top
    return top, angle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--preview", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    target = args.output_dir.resolve()
    target.mkdir(parents=True, exist_ok=False)
    baker = load_baker("bake_runner_feral")
    tank = load_baker("bake_tank_armored")
    if baker.FRAMES != FRAMES:
        raise ValueError("Unexpected shared atlas row count")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0

    poses = [build_pose(baker, index / FRAMES) for index in range(FRAMES)]
    shift_to_floor(poses)
    measures = baker.boundaries(poses)
    base = poses[0]
    for side in (-1, 1):
        boot = base.parts[f"Boot {side}"]
        if max((p.points[i] - base.points[i]).length for p in poses for i in boot) < 0.10:
            raise ValueError("Lookout lost its stepping foot travel")
    # Barrel and face remain fixed in yaw while the hips and feet move.
    emitter = base.parts["Quarantine emitter"]
    if max((p.points[i] - base.points[i]).length for p in poses for i in emitter) > 0.006:
        raise ValueError("Lookout emitter drift breaks the aim silhouette")

    actor = make_actor(baker, base)
    fbx = target / f"{ASSET}.fbx"
    atlas = target / f"{ASSET}_VAT.png"
    source = target / "enemy_shooter_lookout.blend"
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
        bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="LINEAR", prioritize_active_color=True,
    )
    swatches, color_error = verify_fbx_palette(tank, baker, fbx, base)
    extent, low, high, error = baker.encode_atlas(atlas, poses)
    animate(actor, poses)
    bpy.context.scene.render.fps = FPS
    actor["Forward axis"] = "+X (Unreal)"
    actor["Animation"] = "Guarded stride. 20 poses at 24 fps."
    top, angle = add_presentation(baker)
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
        "sourceSha256": baker.digest(source), "fbxSha256": baker.digest(fbx), "atlasSha256": baker.digest(atlas),
        **measures,
    }
    (target / f"{ASSET}_VAT.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_LOOKOUT_VAT_OK triangles={len(base.faces)} atlas={len(base.points)}x{FRAMES} swatches={swatches}",
          flush=True)

    if args.preview:
        scene = bpy.context.scene
        for name, camera, frame in (("top", top, 1), ("top", top, 11), ("oblique", angle, 6)):
            scene.camera = camera
            scene.frame_set(frame)
            scene.render.filepath = str(target / f"lookout-{name}-{frame:02}.png")
            bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    main()
