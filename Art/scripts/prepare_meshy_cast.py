"""Retain the Meshy PBR maps, simplify each rig and bake the runtime timeline."""

import argparse
import json
import math
from pathlib import Path
import re
import sys

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
import ws2_common as W

NAMES = {"leonidas": "Leonidas", "sylvia": "Sylvia", "sebastian": "Sebastian", "ranger": "scharfschuetze", "marleen": "marleen",
         "ulrike": "Ulrike", "jasmin": "Jasmin", "oe": "oe", "grox": "GROXS"}
HERO_TRIANGLES = 11800
CAST_HEIGHT = 1.70


def reset_pose(rig):
    for bone in rig.pose.bones:
        bone.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()


def import_character(path):
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.gltf(filepath=str(path))
    objects = set(bpy.context.scene.objects) - before
    rigs = [obj for obj in objects if obj.type == "ARMATURE"]
    if len(rigs) != 1:
        raise ValueError(f"{path.name}: expected one armature, found {len(rigs)}")
    rig = rigs[0]
    meshes = [obj for obj in objects if obj.type == "MESH" and
              any(mod.type == "ARMATURE" and mod.object == rig for mod in obj.modifiers)]
    if not meshes:
        raise ValueError(f"{path.name}: no skinned mesh")
    return rig, meshes, objects


def normalize_bone_names(rig, meshes):
    """Drop the mixamorig: namespace so gameplay bones keep their usual names."""
    renames = {}
    taken = {bone.name for bone in rig.data.bones}
    for bone in rig.data.bones:
        if ":" not in bone.name:
            continue
        short = bone.name.rsplit(":", 1)[-1]
        if short and short not in taken:
            renames[bone.name] = short
            taken.add(short)
    if not renames:
        return 0
    for old, new in renames.items():
        rig.data.bones[old].name = new
    for mesh in meshes:
        for group in mesh.vertex_groups:
            if group.name in renames:
                group.name = renames[group.name]
    return len(renames)


def bone_key(name):
    key = re.sub(r"[^a-z0-9]", "", name.casefold().rsplit(":", 1)[-1])
    return key.removeprefix("mixamorig").removeprefix("armature")


def find_bone(rig, *keys):
    for raw in keys:
        match = next((bone.name for bone in rig.data.bones if bone_key(bone.name) == raw), None)
        if match:
            return match
    raise ValueError(f"{rig.name}: missing {keys}; bones={list(rig.data.bones.keys())}")


def skeleton(rig):
    keys = {"head": ("head",), "hips": ("hips", "pelvis"),
            "chest": ("spine2", "chest", "spine02", "spine1", "spine01", "spine"),
            "right_upper": ("rightarm", "upperarmr", "rightupperarm"),
            "left_upper": ("leftarm", "upperarml", "leftupperarm"),
            "right_fore": ("rightforearm", "lowerarmr", "rightlowerarm"),
            "left_fore": ("leftforearm", "lowerarml", "leftlowerarm"),
            "right_hand": ("righthand", "handr"),
            "left_hand": ("lefthand", "handl"),
            "right_thigh": ("rightupleg", "thighr", "rightthigh"),
            "left_thigh": ("leftupleg", "thighl", "leftthigh"),
            "right_knee": ("rightleg", "calfr", "rightcalf"),
            "left_knee": ("leftleg", "calfl", "leftcalf")}
    return {key: find_bone(rig, *aliases) for key, aliases in keys.items()}


def capture_running(path, target):
    rig, _, incoming = import_character(path)
    action = rig.animation_data.action if rig.animation_data else None
    if not action:
        raise ValueError(f"No running clip in {path}")
    before, after = action.frame_range
    if after - before < 8:
        raise ValueError(f"Running clip is too short: {action.frame_range}")
    source = {bone_key(bone.name): bone for bone in rig.pose.bones}
    pairs = [(bone.name, source[bone_key(bone.name)]) for bone in target.pose.bones if bone_key(bone.name) in source]
    if len(pairs) < 14:
        raise ValueError(f"Running animation has incompatible skeleton: {len(pairs)} matching bones")
    scene = bpy.context.scene
    motion = []
    for frame in range(24):
        position = before + (after - before) * frame / 23
        scene.frame_set(math.floor(position), subframe=position % 1.0)
        bpy.context.view_layer.update()
        motion.append({name: bone.matrix_basis.copy() for name, bone in pairs})
    for obj in incoming:
        bpy.data.objects.remove(obj, do_unlink=True)
    return motion, action.name


def aim_segment(rig, a, b, goal):
    arm, joint = rig.pose.bones[a], rig.pose.bones[b]
    forward = joint.head - arm.head
    if forward.length < 1e-5:
        return
    rotate = forward.normalized().rotation_difference(Vector(goal).normalized()).to_matrix().to_4x4()
    pivot = arm.head.copy()
    arm.matrix = Matrix.Translation(pivot) @ rotate @ Matrix.Translation(-pivot) @ arm.matrix
    bpy.context.view_layer.update()


def tilt(rig, name, axis, radians):
    if not radians:
        return
    bone = rig.pose.bones[name]
    pivot = bone.head.copy()
    rotation = Matrix.Rotation(radians, 4, axis)
    bone.matrix = Matrix.Translation(pivot) @ rotation @ Matrix.Translation(-pivot) @ bone.matrix
    bpy.context.view_layer.update()


ARM_BONES = ("LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand",
             "RightShoulder", "RightArm", "RightForeArm", "RightHand")


def segment_distance(point, start, end):
    axis = end - start
    t = max(0.0, min(1.0, (point - start).dot(axis) / max(1e-9, axis.length_squared)))
    return (point - (start + axis * t)).length


def relax_arm_weights(rig, meshes):
    """Hand-on-hip Meshy rigs bind skirt leaves and boots to the arm bones; move those weights back to the body."""
    heads = {bone.name: rig.matrix_world @ bone.head_local for bone in rig.data.bones}
    segments = []
    for side in ("Left", "Right"):
        if not all(f"{side}{part}" in heads for part in ("Arm", "ForeArm", "Hand")):
            continue
        segments.append((heads[f"{side}Arm"], heads[f"{side}ForeArm"]))
        segments.append((heads[f"{side}ForeArm"], heads[f"{side}Hand"]))
        tip = heads[f"{side}Hand"] + (heads[f"{side}Hand"] - heads[f"{side}ForeArm"]).normalized() * 0.14
        segments.append((heads[f"{side}Hand"], tip))
    if not segments:
        return 0
    moved = 0
    for mesh in meshes:
        groups = {group.name: group for group in mesh.vertex_groups}
        arm_groups = [groups[name] for name in ARM_BONES if name in groups]
        targets = {name: groups[name] for name in ("Hips", "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg", "LeftFoot", "RightFoot") if name in groups}
        if not arm_groups or "Hips" not in targets:
            continue
        names = {group.index: group.name for group in mesh.vertex_groups}
        for vertex in mesh.data.vertices:
            point = mesh.matrix_world @ vertex.co
            if point.z >= 1.08:
                continue
            arm_weight = sum(entry.weight for entry in vertex.groups if names[entry.group] in ARM_BONES)
            if arm_weight < 0.05:
                continue
            if min(segment_distance(point, start, end) for start, end in segments) < 0.04:
                continue
            for group in arm_groups:
                group.remove([vertex.index])
            if point.z >= 0.80:
                target = targets["Hips"]
            elif point.z >= 0.52:
                target = targets.get("LeftUpLeg" if point.x > 0 else "RightUpLeg", targets["Hips"])
            elif point.z >= 0.16:
                target = targets.get("LeftLeg" if point.x > 0 else "RightLeg", targets["Hips"])
            else:
                target = targets.get("LeftFoot" if point.x > 0 else "RightFoot", targets["Hips"])
            target.add([vertex.index], arm_weight, "ADD")
            moved += 1
    return moved


def bake_actions(rig, joints, running, hero, relaxed=0):
    scene = bpy.context.scene
    scene.render.fps = 24
    scene.frame_start, scene.frame_end = 1, 93
    rig.animation_data_clear()
    rig.animation_data_create()
    action = bpy.data.actions.new(f"{hero}_Meshy_Motion")
    rig.animation_data.action = action
    hips = rig.pose.bones[joints["hips"]]
    aligned_up = hips.bone.matrix_local.to_3x3().inverted() @ Vector((0, 0, 1))
    aligned_up.normalize()

    for frame in range(1, 94):
        reset_pose(rig)
        if 25 <= frame <= 49:
            run_frame = max(frame - 26, 0)
            for name, transform in running[run_frame].items():
                if relaxed and name in ARM_BONES:
                    continue
                rig.pose.bones[name].matrix_basis = transform
            root = hips.location
            reference = running[0][hips.name].to_translation()
            # The gameplay pawn supplies horizontal motion. Preserve only the vertical step bounce.
            hips.location = aligned_up * (root - reference).dot(aligned_up)
        else:
            cycle = math.tau * (frame - 1) / 23
            power = 0.0
            phase = 0.0
            if 50 <= frame <= 74:
                phase = max(0.0, (frame - 51) / 23)
                power = max(math.sin(phase * math.pi), 0.0) ** .68
            elif frame >= 75:
                phase = max(0.0, (frame - 76) / 17)
                power = max(math.sin(phase * math.pi), 0.0)
                tilt(rig, joints["chest"], "X", -.32 * power)
                aim_segment(rig, joints["right_thigh"], joints["right_knee"], (-.12, -.46 * power, -1.0))
                aim_segment(rig, joints["left_thigh"], joints["left_knee"], (.12, .46 * power, -1.0))
            else:
                tilt(rig, joints["chest"], "X", .022 * math.sin(cycle))
                tilt(rig, joints["head"], "Z", .041 * math.sin(cycle))

            firing = 50 <= frame <= 74
            if firing and relaxed:
                # Hand-on-hip rigs bind skirt leaves to the arm bones; lunge with the torso instead of aiming the arms.
                tilt(rig, joints["chest"], "X", .30 * power)
            for side, sign in (("right", -1.0), ("left", 1.0)):
                upper = Vector((sign * .14, -.055, -1.0))
                lower = Vector((-sign * .19, -.22, -1.0))
                if firing and relaxed:
                    upper.y += sign * power * .22
                    lower.y -= power * .12
                elif firing:
                    primary = side == "right"
                    upper_attack = Vector((sign * .13, -1.0 if primary else -.64, -.32 if primary else -.70))
                    lower_attack = Vector((-sign * .33, -1.0, .13 if primary else .30))
                    if primary and hero == "Sylvia":
                        upper_attack.z = .12
                        lower_attack.z = .70 - 1.16 * phase
                    if hero == "marleen":
                        pull = math.sin(math.pi * min(phase / .42, 1.0))
                        upper_attack.y = -.82 + (.78 if primary else .37) * pull
                        upper_attack.z = -.26 + .85 * pull
                        lower_attack.z = .22 + .95 * pull - .66 * phase
                    if not primary and hero == "Sebastian":
                        lower_attack.z = .64
                        lower_attack.x = -.52
                    upper = upper.lerp(upper_attack, power)
                    lower = lower.lerp(lower_attack, power)
                elif frame >= 75:
                    upper.y += sign * power * .46
                    lower.y -= power * .24
                aim_segment(rig, joints[f"{side}_upper"], joints[f"{side}_fore"], upper)
                aim_segment(rig, joints[f"{side}_fore"], joints[f"{side}_hand"], lower)

        for bone in rig.pose.bones:
            bone.rotation_mode = "QUATERNION"
            bone.keyframe_insert("rotation_quaternion", frame=frame, group=bone.name)
            bone.keyframe_insert("location", frame=frame, group=bone.name)
    scene.frame_set(1)
    bpy.context.view_layer.update()


def image_in_input(socket, depth=0):
    if not socket or not socket.is_linked or depth > 8:
        return None
    node = socket.links[0].from_node
    if node.type == "TEX_IMAGE":
        return node.image
    for incoming in node.inputs:
        if result := image_in_input(incoming, depth + 1):
            return result
    return None


def export_pbr(meshes, folder, require_pbr=True, texture_size=2048):
    materials = {mat for mesh in meshes for mat in mesh.data.materials if mat}
    if len(materials) != 1:
        raise ValueError(f"Expected a single atlas for mobile, found {len(materials)} materials")
    material, = materials
    bsdf = next(node for node in material.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
    textures = {"Base": image_in_input(bsdf.inputs["Base Color"]), "Normal": image_in_input(bsdf.inputs["Normal"]),
                "ORM": image_in_input(bsdf.inputs["Roughness"]) or image_in_input(bsdf.inputs["Metallic"])}
    if not textures["Base"] or (require_pbr and not all(textures.values())):
        raise ValueError(f"Meshy asset did not keep its required textures: {textures}")
    textures = {tag: image for tag, image in textures.items() if image}
    for tag, image in textures.items():
        if tuple(image.size) != (texture_size, texture_size):
            image.scale(texture_size, texture_size)
        path = folder / f"T_{tag}.png"
        image.filepath_raw = str(path)
        image.file_format = "PNG"
        image.save()
    return {tag: list(image.size) for tag, image in textures.items()}


def triangles(mesh):
    mesh.data.calc_loop_triangles()
    return len(mesh.data.loop_triangles)


def simplify(meshes, rig):
    original = sum(triangles(mesh) for mesh in meshes)
    limit = min(1.0, HERO_TRIANGLES / original)
    for mesh in meshes:
        bpy.context.view_layer.objects.active = mesh
        mod = mesh.modifiers.new("RuntimeTriangles", "DECIMATE")
        mod.ratio = limit
        mod.use_collapse_triangulate = True
        mod.delimit = {"UV"}
        while list(mesh.modifiers).index(mod) > 0:
            bpy.ops.object.modifier_move_up(modifier=mod.name)
        bpy.ops.object.modifier_apply(modifier=mod.name)
        for face in mesh.data.polygons:
            face.use_smooth = True
        if not any(mod.type == "ARMATURE" and mod.object == rig for mod in mesh.modifiers):
            raise ValueError(f"Armature missing after simplification on {mesh.name}")
        if any(not vertex.groups for vertex in mesh.data.vertices):
            raise ValueError(f"Unweighted geometry in {mesh.name}")
    final = sum(triangles(mesh) for mesh in meshes)
    if final > HERO_TRIANGLES + 200 or final <= 0:
        raise ValueError(f"Triangle budget exceeded: {original} -> {final}")
    return original, final


def measured_height(meshes):
    low, high = float("inf"), float("-inf")
    for mesh in meshes:
        for corner in mesh.bound_box:
            z = (mesh.matrix_world @ Vector(corner)).z
            low = min(low, z)
            high = max(high, z)
    return high - low


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--hero", required=True, choices=NAMES)
    parser.add_argument("--inputs", required=True, type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    hero = NAMES[args.hero]
    source = args.inputs / args.hero
    folder = Path(W.EXPORT) / "Invasion" / "Meshy" / hero
    folder.mkdir(parents=True, exist_ok=True)
    W.reset_scene()
    rig, meshes, _ = import_character(source / "rig.glb")
    normalize_bone_names(rig, meshes)
    joints = skeleton(rig)
    run_source = source / "run.glb"
    if not run_source.is_file():
        run_source = source / "running_glb.glb"
    running, clip = capture_running(run_source, rig)
    reset_pose(rig)
    # The weight pass targets hand-on-hip rigs whose skirts/boots are bound to
    # the arm bones. GROXS has bare arms hanging beside the hips; thick
    # forearms would look "far" from the bone line and lose their weights.
    relaxed = 0 if hero == "GROXS" else relax_arm_weights(rig, meshes)
    raw, triangles_final = simplify(meshes, rig)
    paint = export_pbr(meshes, folder, require_pbr=hero in ("oe", "marleen", "GROXS"))
    # The glTF armature lives in centimetres with a 0.01 object scale. Drop that
    # scale here (after the metre-based weight pass and decimation) so mesh,
    # skeleton and baked animation share one scale, normalised to exactly 170
    # Unreal units so UE imports them 1:1.
    bpy.context.view_layer.update()
    native_height = measured_height(meshes)
    rig.scale = (CAST_HEIGHT / native_height,) * 3
    bpy.context.view_layer.update()
    bake_actions(rig, joints, running, hero, relaxed)
    bpy.ops.object.select_all(action="DESELECT")
    for obj in (*meshes, rig):
        obj.select_set(True)
    bpy.context.view_layer.objects.active = rig
    export = folder / f"SK_{hero}.fbx"
    # UE imports FBX values 1:1 as Unreal units. Export at 100x (1.70 m -> 170 uu)
    # so mesh and animation share the same scale without an import multiplier.
    bpy.ops.export_scene.fbx(filepath=str(export), use_selection=True, object_types={"ARMATURE", "MESH"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                             bake_anim_use_nla_strips=False, bake_anim_simplify_factor=0.0,
                             apply_scale_options="FBX_SCALE_ALL", mesh_smooth_type="FACE")
    report = {"asset": export.name, "sourceTriangles": raw, "triangles": triangles_final,
              "pbr": paint, "bones": len(rig.data.bones), "clip": clip, "frames": 93, "relaxedWeights": relaxed}
    with (source / "blender-report.json").open("w", encoding="utf-8") as file:
        json.dump(report, file, indent=2)
    print(json.dumps(report), flush=True)


if __name__ == "__main__":
    main()
