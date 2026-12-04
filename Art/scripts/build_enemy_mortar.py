"""Build the WiesbadenSurvivors2 walking mortar and its Unreal VAT in Blender."""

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
from bake_tank_armored import child, verify_fbx
from build_enemy_healer_medic import prism


ASSET = "SM_EnemyMortar"
SOURCE = "enemy_mortar.blend"
ATLAS = f"{ASSET}_VAT.png"
METADATA = f"{ASSET}_VAT.json"
FPS = 24
PALETTE = {
    "armor_lit": "BB8053",
    "armor": "9D633F",
    "armor_shadow": "663F30",
    "saddle": "AD9678",
    "saddle_side": "655C50",
    "base": "373F46",
    "base_shadow": "22272B",
    "leg_dark": "303A40",
    "leg_light": "51585C",
    "leg_joint": "79736A",
    "foot": "454746",
    "foot_trim": "907A60",
    "muzzle": "D3AA7B",
    "muzzle_dark": "885330",
    "bore": "1C1716",
    "bore_wall": "423027",
    "vent": "332820",
    "status": "E58446",
}


def build_barrel(pose, base, direction):
    """Turn a thick, tapered shell into an inset mouth with a dark interior."""
    lateral = Vector((0, 1, 0))
    radial = direction.cross(lateral)
    segments = 10
    profile = (
        (0.008, 0.075), (0.073, 0.080), (0.232, 0.063),
        (0.249, 0.088), (0.277, 0.090), (0.287, 0.078),
        (0.287, 0.055), (0.219, 0.046),
    )
    start = len(pose.points)
    for distance, radius in profile:
        for segment in range(segments):
            angle = tau * (segment + 0.5) / segments
            pose.points.append(base + direction * distance + radius * (cos(angle) * lateral + sin(angle) * radial))
    barrel_colors = ("armor", "armor_shadow", "muzzle_dark", "armor_lit", "muzzle", "muzzle", "bore_wall")
    for ring, swatch in enumerate(barrel_colors):
        for segment in range(segments):
            a = start + ring * segments + segment
            b = start + ring * segments + (segment + 1) % segments
            color = "armor_lit" if ring == 1 and segment in (5, 6, 7) else swatch
            pose.face((a, b, b + segments), color)
            pose.face((a, b + segments, a + segments), color)
    bottom = start + segments * (len(profile) - 1)
    for index in range(1, segments - 1):
        pose.face((start, start + index + 1, start + index), "base_shadow")
        pose.face((bottom, bottom + index, bottom + index + 1), "bore")
    pose.parts["Barrel"] = range(start, len(pose.points))


def build_pose(cycle):
    pose = vat.Pose()
    phase = tau * cycle
    body = Vector((0.006 * cos(2 * phase), 0.006 * sin(phase), 0.008 * (1.0 - cos(2 * phase))))
    prism(pose, "Graphite drivetrain", body + Vector((-0.013, 0, 0.139)),
          (0.395, 0.289, 0.137), 0.057, "base", "base_shadow")
    prism(pose, "Cast bronze carapace", body + Vector((-0.033, 0, 0.214)),
          (0.375, 0.278, 0.078), 0.061, "armor", "armor_shadow")
    prism(pose, "Raised rear hood", body + Vector((-0.143, 0, 0.263)),
          (0.138, 0.236, 0.046), 0.026, "armor_lit", "armor")
    for y in (-0.043, 0.0, 0.043):
        prism(pose, f"Hood vent {y}", body + Vector((-0.153, y, 0.288)),
              (0.057, 0.013, 0.004), 0.003, "vent", "base_shadow")

    # The cast cradle offsets the barrel down one side, exposing the opposite feed housing.
    gun_base = body + Vector((-0.062, -0.024, 0.238))
    direction = Vector((0.62, 0.014 * sin(phase), 0.78)).normalized()
    cradle = gun_base + direction * 0.034
    prism(pose, "Tan recoil cradle", cradle, (0.183, 0.187, 0.096), 0.026, "saddle", "saddle_side")
    prism(pose, "Counterweight", body + Vector((0.061, 0.101, 0.271)),
          (0.129, 0.091, 0.081), 0.015, "saddle", "base")
    prism(pose, "Armed lamp", body + Vector((0.081, 0.116, 0.313)),
          (0.045, 0.026, 0.006), 0.006, "status", "armor_shadow")
    build_barrel(pose, gun_base, direction)

    for fore in (-1, 1):
        for side in (-1, 1):
            name = f"{fore} {side}"
            stride, lift, pitch = vat.gait(cycle + (0.0 if fore * side > 0 else 0.5))
            lift = lift * 0.62
            knee = body + Vector((0.168 * fore + 0.20 * stride, 0.184 * side, 0.126 + 0.55 * lift))
            hip = body + Vector((0.112 * fore, 0.114 * side, 0.148))
            foot = Vector((0.214 * fore + stride * 0.52, 0.208 * side, 0.025 + lift))
            ankle = foot + Vector((-0.010, -0.012 * side, 0.028))
            pose.skin(f"Shoulder link {name}", (
                (hip, 0.034, 0.039), (hip.lerp(knee, 0.48), 0.040, 0.030),
                (knee, 0.032, 0.027),
            ), 5, lambda ring, sector: "leg_light" if sector in (0, 1, 2) else "leg_dark", cap="leg_joint")
            pose.skin(f"Ankle linkage {name}", (
                (knee, 0.023, 0.025), (knee.lerp(ankle, 0.43), 0.026, 0.021),
                (ankle, 0.018, 0.019),
            ), 5, "leg_dark", cap="leg_joint")
            boot = f"Shoe {name}"
            contact = Vector((1.0, 0.22 * side, -0.27 * pitch)).to_track_quat("X", "Z").to_matrix()
            prism(pose, boot, foot, (0.119, 0.074, 0.047), 0.016, "foot", "base_shadow", contact)
            floor_correction = lift - min(pose.points[index].z for index in pose.parts[boot])
            for index in pose.parts[boot]:
                pose.points[index].z += floor_correction
            toe = len(pose.points)
            for x, y in ((0.027, -0.026), (0.044, -0.026), (0.044, 0.026), (0.027, 0.026)):
                pose.points.append(foot + contact @ Vector((x, y, 0.024)) + Vector((0, 0, floor_correction)))
            pose.face((toe, toe + 1, toe + 2), "foot_trim")
            pose.face((toe, toe + 2, toe + 3), "foot_trim")
    return pose


def make_mesh(base):
    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(base.points, [], base.faces)
    mesh.update()
    if mesh.validate():
        raise ValueError("Invalid mortar topology")
    actor = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(actor)
    uv = mesh.uv_layers.new(name="VATIndex")
    colors = mesh.color_attributes.new(name="WS2Color", type="BYTE_COLOR", domain="CORNER")
    mesh.color_attributes.active_color = colors
    for polygon, name in zip(mesh.polygons, base.face_colors, strict=True):
        color = vat.rgba(PALETTE[name])
        for index in polygon.loop_indices:
            uv.uv[index].vector = ((mesh.loops[index].vertex_index + 0.5) / len(base.points), 0.5)
            colors.data[index].color = color
    material = bpy.data.materials.new("Weathered mortar palette")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = colors.name
    surface = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = 0.77
    mesh.materials.append(material)
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    return actor


def verify_palette(path, pose):
    root, _ = parse_fbx.parse(str(path))
    layer = child(child(child(root, b"Objects"), b"Geometry"), b"LayerElementColor")
    if child(layer, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError("No corner palette in the exported FBX")
    entries = child(layer, b"Colors").props[0]
    reference = child(layer, b"ReferenceInformationType").props[0]
    indices = child(layer, b"ColorIndex").props[0] if reference == b"IndexToDirect" else range(len(entries) // 4)
    actual = [tuple(entries[4 * index:4 * index + 4]) for index in indices]
    expected = [vat.rgba(PALETTE[name]) for name in pose.face_colors for _ in range(3)]
    worst = max(abs(a - b) for corner, target in zip(actual, expected, strict=True)
                for a, b in zip(corner, target, strict=True))
    if worst > 0.01 or len(set(actual)) != len(set(expected)):
        raise ValueError("FBX corner palette differs from the Blender pose")
    return len(set(actual)), worst


def build(target, previews):
    target.mkdir(parents=True, exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    poses = [build_pose(index / vat.FRAMES) for index in range(vat.FRAMES)]
    base = poses[0]
    if not 250 <= len(base.faces) <= 850 or len(base.points) > 1024:
        raise ValueError(f"Mortar mesh budget exceeded: {len(base.faces)} triangles, {len(base.points)} vertices")
    for pose in poses:
        if pose.faces != base.faces or pose.face_colors != base.face_colors:
            raise ValueError("Locomotion changed ordered topology or color assignments")
        contact = [min(pose.points[index].z for index in indices)
                   for name, indices in pose.parts.items() if name.startswith("Shoe ")]
        if sum(abs(z) < 1e-6 for z in contact) < 2 or min(contact) < -1e-6:
            raise ValueError("The walk must hold two feet on the floor")
        if any((pose.points[b] - pose.points[a]).cross(pose.points[c] - pose.points[a]).length_squared < 1e-12
               for a, b, c in pose.faces):
            raise ValueError("Collapsed surface in the locomotion cycle")

    actor = make_mesh(base)
    fbx, atlas, source = (target / filename for filename in (f"{ASSET}.fbx", ATLAS, SOURCE))
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True, bake_anim=False,
        use_mesh_modifiers=False, use_triangles=False, colors_type="LINEAR", prioritize_active_color=True,
    )
    verify_fbx(fbx, base.points, base.faces)
    swatches, color_error = verify_palette(fbx, base)
    extent, minimum, maximum, error = vat.encode_atlas(atlas, poses)
    vat.editor_animation(actor, poses)
    actor["Forward axis"] = "+X (Unreal)"
    actor["Animation"] = "Diagonally paired walk with a balanced barrel"
    scene = bpy.context.scene
    scene.render.fps = FPS
    scene.render.engine = "BLENDER_WORKBENCH"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.color_type = "VERTEX"
    shading.show_cavity = True
    shading.cavity_type = "BOTH"
    shading.background_type = "WORLD"
    scene.world = bpy.data.worlds.new("Dark park")
    scene.world.color = (0.038, 0.051, 0.039)
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x = scene.render.resolution_y = 600
    overhead = vat.make_camera("Arena overhead", (0.03, -0.15, 1.53), (0.0, 0.0, 0.22), 0.89)
    profile = vat.make_camera("Mortar three quarter", (0.81, -1.02, 0.95), (0.0, 0.0, 0.24), 0.94)
    scene.camera = overhead
    bpy.ops.wm.save_as_mainfile(filepath=str(source), compress=True)

    steps = [max((a - b).length for a, b in zip(earlier.points, later.points, strict=True))
             for earlier, later in zip(poses, poses[1:] + poses[:1], strict=True)]
    metadata = {
        "asset": ASSET, "frames": vat.FRAMES, "fps": FPS,
        "atlasWidth": len(base.points), "vertexCounts": [len(base.points)],
        "triangles": len(base.faces), "materialSlots": 1,
        "extent": extent, "extentUnits": [value * 100 for value in extent],
        "boundsMin": minimum, "boundsMax": maximum,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in m and extentUnits in cm",
        "baseVertices": [tuple(point) for point in base.points],
        "unrealBaseVerticesCm": [[x * 100, -y * 100, z * 100] for x, y, z in base.points],
        "maxAtlasDecodeErrorMeters": error,
        "cornerColorAttribute": "WS2Color", "cornerColors": swatches,
        "maxLinearColorQuantizationError": color_error,
        "maxAdjacentMotionMeters": max(steps), "loopBoundaryMotionMeters": steps[-1],
        "sourceSha256": vat.digest(source), "fbxSha256": vat.digest(fbx), "atlasSha256": vat.digest(atlas),
    }
    (target / METADATA).write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_MORTAR_VAT_OK triangles={len(base.faces)} atlas={len(base.points)}x{vat.FRAMES} colors={swatches}", flush=True)
    if previews:
        for name, camera, frame in (("arena", overhead, 1), ("arena", overhead, 8), ("detail", profile, 8)):
            scene.camera = camera
            scene.frame_set(frame)
            scene.render.filepath = str(target / f"mortar-{name}-{frame:02}.png")
            bpy.ops.render.render(write_still=True)


def verify_saved(target):
    metadata = json.loads((target / METADATA).read_text(encoding="utf-8"))
    for filename, key in ((SOURCE, "sourceSha256"), (f"{ASSET}.fbx", "fbxSha256"), (ATLAS, "atlasSha256")):
        if vat.digest(target / filename) != metadata[key]:
            raise ValueError(f"{filename} does not match the bake")
    bpy.ops.wm.open_mainfile(filepath=str(target / SOURCE))
    scene = bpy.context.scene
    actor = bpy.data.objects[ASSET]
    width = metadata["atlasWidth"]
    if len(actor.data.vertices) != width or len(actor.data.materials) != 1 or scene.render.fps != FPS:
        raise ValueError("Saved source lost a mesh, animation or material property")
    raw = zlib.decompress((target / ATLAS).read_bytes()[41:-16])
    pitch = 1 + width * 4
    base = [Vector(point) for point in metadata["baseVertices"]]
    extent = metadata["extent"]
    worst = [0.0, 0.0, 0.0]
    for frame in range(vat.FRAMES):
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
        raise ValueError(f"Saved source disagrees with exported atlas: {worst}")
    print(f"WS2_MORTAR_REOPEN_OK positions={width * vat.FRAMES} maxErrorMeters={worst}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--preview", action="store_true")
    parser.add_argument("--verify-only", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    if args.verify_only:
        verify_saved(args.output_dir.resolve())
    else:
        build(args.output_dir.resolve(), args.preview)


if __name__ == "__main__":
    main()
