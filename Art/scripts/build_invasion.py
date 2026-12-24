"""Build the three birthday-edition rigs and the invader from Blender source."""

import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).parent))
import ws2_common as C
import lib_body
import lib_head

OUT = Path(C.EXPORT) / "Invasion"
OUT.mkdir(parents=True, exist_ok=True)

HEROES = {
    "Leonidas": (1.36, 0.41, "#26394e", "#ebd42c", "#e7bb55", "#f3bb91"),
    "Sylvia": (1.72, 0.40, "#642d58", "#ea607c", "#a73f29", "#edba9c"),
    "Sebastian": (1.79, 0.47, "#284b65", "#39c5d0", "#473023", "#e2ad87"),
}


def profile_band(name, profile, segments, mat):
    """Make a closed rotational shell with a section authored in radius and height."""
    vertices = [(radius * math.cos(math.tau * j / segments),
                 radius * math.sin(math.tau * j / segments), z)
                for radius, z in profile for j in range(segments)]
    faces = [tuple(reversed(range(segments)))]
    for i in range(len(profile) - 1):
        for j in range(segments):
            n = (j + 1) % segments
            faces.append((i * segments + j, i * segments + n,
                          (i + 1) * segments + n, (i + 1) * segments + j))
    faces.append(tuple(range((len(profile) - 1) * segments, len(profile) * segments)))
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    data.materials.append(mat)
    for polygon in data.polygons[1:-1]:
        polygon.use_smooth = True
    return obj


def sleeve(name, a, b, radii, material, sides=10):
    a, b = Vector(a), Vector(b)
    mid = (a + b) * 0.5
    delta = b - a
    obj = profile_band(
        name, [(radii[0] * 0.85, -delta.length * 0.51),
               (radii[0], -delta.length * 0.37), (radii[1], delta.length * 0.34),
               (radii[1] * 0.87, delta.length * 0.52)], sides, material)
    obj.location = mid
    obj.rotation_euler = delta.to_track_quat("Z", "Y").to_euler()
    return obj


def hero(name, spec, alternate=None):
    C.reset_scene()
    h, shoulders, cloth, accent, hair, tone = spec
    child = name == "Leonidas"
    tech = name == "Sebastian"
    sylvia = name == "Sylvia"
    grox = name.lower() == "bollwerk"

    def paint(tag, color, roughness=0.56, metallic=0.0):
        return C.material(f"{name}_{tag}", color, roughness=roughness, metallic=metallic)

    coat, trim = paint("Jacket", cloth), paint("Trim", accent)
    skin, hair_mat = paint("Skin", tone, 0.74), paint("Hair", hair, 0.71)
    hair_light = paint("HairLight", "#f8dd88" if child else ("#d06338" if sylvia else "#73523b"))
    boots, hardware = paint("Boots", "#222639"), paint("Equipment", "#343b51", 0.43, 0.22)
    face_dark, pale = paint("Dark", "#221f27"), paint("Light", "#dce9ec")
    lens = paint("Glasses", "#141a2b", 0.18)
    trousers = paint("Trousers", "#343448" if sylvia else "#222d44")
    object_parts = []

    def part(obj, joint):
        object_parts.append((obj, joint))
        return obj

    def ellipsoid(tag, position, dimensions, mat, joint, resolution=14):
        return part(C.sphere(tag, 1.0, position, mat, segments=resolution, rings=9, scale=dimensions), joint)

    def kit(tag, position, dimensions, mat, joint, bevel=0.012, rotation=None):
        return part(C.cube(tag, None, position, mat, bevel=bevel, scale=dimensions, rot=rotation), joint)

    hip, neck = h * 0.52, h * 0.90
    head = h * (0.979 if child else 0.969)
    r = h * (0.104 if child else 0.087)
    ellipsoid("CoatBody", (0, 0, h * 0.731), (shoulders * 0.51, 0.135, h * 0.18), coat, "chest")
    ellipsoid("Pelvis", (0, 0.012, hip), (shoulders * 0.44, 0.117, h * 0.085), trousers, "pelvis")
    ellipsoid("Neck", (0, 0, neck), (r * .48, r * .50, h * .063), skin, "head", 10)
    ellipsoid("Head", (0, -0.003, head), (r * .89, r * .78, r), skin, "head", 20)
    ellipsoid("Jaw", (0, -r * .17, head - r * .35), (r * .69, r * .68, r * .66), skin, "head")
    ellipsoid("Nose", (0, -r * .78, head - r * .03), (r * .16, r * .26, r * .18), skin, "head", 10)
    ellipsoid("UpperHair", (0, r * .14, head + r * .35), (r * .94, r * .84, r * .75), hair_mat, "head")
    ellipsoid("Lip", (0, -r * .787, head - r * .47), (r * .21, r * .046, r * .048),
              paint("Lip", "#984f4c"), "head", 10)

    for sign, side in ((1, "L"), (-1, "R")):
        x = sign * shoulders * 0.54
        upper, lower = f"upperarm.{side}", f"forearm.{side}"
        thigh, shin = f"thigh.{side}", f"shin.{side}"
        ellipsoid("Ear", (sign * r * .85, -r * .01, head - r * .10),
                  (r * .17, r * .23, r * .27), skin, "head", 10)
        eye_x, eye_y = sign * r * .36, -r * .741
        ellipsoid("Sclera", (eye_x, eye_y, head + r * .15), (r * .205, r * .066, r * .108), pale, "head", 12)
        ellipsoid("Iris", (eye_x, eye_y - r * .053, head + r * .15),
                  (r * .078, r * .027, r * .091), face_dark, "head", 10)
        kit("Brow", (eye_x, eye_y, head + r * .326), (r * .35, r * .065, r * .055),
            hair_mat, "head", .004, (0, sign * .12, 0))
        if grox:
            # Bold black glasses: a thick frame around each lens, a small glint
            # and temples that run back to the ears.
            kit("GlassesFrame", (eye_x, eye_y - r * .085, head + r * .175),
                (r * .66, r * .060, r * .46), face_dark, "head", .010)
            kit("GlassesLens", (eye_x, eye_y - r * .098, head + r * .175),
                (r * .54, r * .020, r * .32), lens, "head", .008)
            kit("GlassesGlint", (eye_x - sign * r * .10, eye_y - r * .112, head + r * .225),
                (r * .20, .008, r * .045), pale, "head", .002, (0, sign * .45, 0))
        shoulder = (x, 0, h * .843)
        elbow = (x + sign * .036, -.007, h * .647)
        wrist = (x + sign * .055, -.047, h * .450)
        part(sleeve("UpperSleeve", shoulder, elbow, (.086, .067), coat), upper)
        part(sleeve("LowerSleeve", elbow, wrist, (.071, .055), skin if grox else coat), lower)
        ellipsoid("ElbowSeam", elbow, (.059, .060, .072), skin if grox else coat, lower)
        ellipsoid("Hand", (wrist[0], wrist[1] - .012, wrist[2] - .01),
                  (.044, .034, .065), hardware if child else skin, lower)
        ellipsoid("Thumb", (wrist[0] - sign * .035, wrist[1] - .014, wrist[2]),
                  (.022, .025, .038), hardware if child else skin, lower, 10)
        kit("Cuff", (wrist[0], wrist[1] + .003, wrist[2] + .053), (.099, .093, .045),
            skin if grox else trim, lower, .013)
        upper_leg, knee, ankle = ((sign * shoulders * .245, .013, hip),
                                  (sign * shoulders * .27, -.017, h * .271),
                                  (sign * shoulders * .28, .010, h * .064))
        part(sleeve("TrouserUpper", upper_leg, knee, (.094, .066), trousers), thigh)
        part(sleeve("TrouserLower", knee, ankle, (.067, .055), trousers), shin)
        ellipsoid("KneePad", (knee[0], -.053, knee[2]), (.064, .052, .071), hardware, shin)
        kit("Boot", (ankle[0], -.050, h * .049), (.127, .213, h * .093), boots, shin, .025)
        kit("BootOutsole", (ankle[0], -.052, h * .010), (.133, .218, h * .022), hardware, shin, .008)

        if child:
            for strand in range(3):
                loc = (sign * r * (.63 + .17 * strand), r * (.21 + .28 * strand),
                       head - r * (.74 + .20 * strand))
                lock = ellipsoid("LongBlondLock", loc, (r * .29, r * .44, r * (1.12 + .14 * strand)),
                                 hair_mat if strand == 1 else hair_light, "head")
                lock.rotation_euler.y = sign * (.10 + .07 * strand)
            kit("BootReflector", (ankle[0], -.057, h * .127), (.105, .055, .029), trim, shin, .009)
            kit("ShoulderReflector", (x, -.020, h * .855), (.113, .147, .039), trim, upper, .013)
        if name == "Sebastian":
            frame = (sign * r * .39, eye_y - r * .10, head + r * .15)
            for edge in (-1, 1):
                kit("GlassesFrame", (frame[0], frame[1], frame[2] + edge * r * .155),
                    (r * .49, .015, .011), hardware, "head", .004)
                kit("GlassesFrame", (frame[0] + edge * r * .23, frame[1], frame[2]),
                    (.011, .015, r * .31), hardware, "head", .004)
            kit("FieldPouch", (x * .70, .115, hip + .015), (.096, .075, .14), hardware, "pelvis")
        if sylvia:
            kit("JacketLapels", (sign * .072, -.124, h * .782), (.045, .031, .25),
                trim, "chest", .012, (0, sign * .22, 0))

    if child:
        for i in (-1, 1):
            kit("JacketReflector", (0, -.119, h * (.704 + i * .039)), (.33, .038, .034), trim, "chest")
        brim = paint("HelmetRim", "#c0752e", .38, .16)
        shell = paint("HelmetShell", "#efbd30", .30, .11)
        ellipsoid("HelmetShell", (0, r * .055, head + r * .62), (r * 1.12, r * 1.05, r * .74),
                  shell, "head", 22)
        ellipsoid("HelmetBrim", (0, r * .22, head + r * .36), (r * 1.23, r * 1.30, r * .16), brim, "head", 22)
        kit("HelmetBadge", (0, -r * .83, head + r * .68), (r * .51, .022, r * .49), hardware, "head",
            .009, (.12, 0, 0))
        kit("HelmetBadgeCore", (0, -r * .91, head + r * .69), (r * .24, .018, r * .24), trim, "head", .006)
        kit("AirTank", (0, .145, h * .74), (.25, .14, .39), hardware, "chest", .032)
        for x in (-.075, .075):
            part(sleeve("AirBottle", (x, .205, h * .63), (x, .205, h * .851), (.053, .053), brim), "chest")
    elif sylvia:
        pony = ellipsoid("Ponytail", (r * .12, r * 1.08, head - r * .58),
                         (r * .47, r * .46, r * 1.15), hair_mat, "head", 18)
        pony.rotation_euler.x = -.35
        ellipsoid("PonytailDetail", (r * .33, r * 1.24, head - r * .62),
                  (r * .27, r * .35, r * .87), hair_light, "head")
        ellipsoid("HairTie", (0, r * .81, head + r * .32), (.051, .058, .042), trim, "head", 10)
        kit("Shirt", (0, -.128, h * .744), (.104, .029, .21), pale, "chest", .011)
        kit("DartCase", (.14, .088, hip + .08), (.12, .080, .18), hardware, "pelvis", .022)
        for dart in range(3):
            kit("DartFlight", (.11 + dart * .029, .104, hip + .18), (.021, .034, .065),
                trim, "pelvis", .004, (0, .15, .55))
    elif tech:
        kit("Pack", (0, .153, h * .737), (.30, .182, .42), hardware, "chest", .030)
        kit("PackPlate", (0, .243, h * .737), (.22, .029, .31), coat, "chest", .019)
        for z in (.69, .73, .77):
            kit("PowerStatus", (0, .259, h * z), (.16, .014, .016), trim, "chest", .004)
        kit("WristComputer", (.323, -.051, h * .548), (.119, .100, .138), hardware, "forearm.L", .022)
        kit("WristDisplay", (.323, -.106, h * .555), (.080, .016, .093), trim, "forearm.L", .010)
        kit("GlassesBridge", (0, -r * .85, head + r * .18), (r * .40, .012, .012), hardware, "head", .004)

    if grox:
        for sign in (-1, 1):
            kit("GlassesTemple", (sign * r * .90, -r * .40, head + r * .175),
                (r * .07, r * 1.00, r * .075), face_dark, "head", .006)
        kit("GlassesBridge", (0, -r * .86, head + r * .175), (r * .24, r * .060, r * .075),
            face_dark, "head", .008)
        # Bold 3D chest print "RAM", bent onto the T-shirt ellipsoid so it
        # stays readable from the top-down camera and from the front.
        bpy.ops.object.select_all(action="DESELECT")
        curve = bpy.data.curves.new("ChestPrintRAM", "FONT")
        curve.body = "RAM"
        curve.size = h * 0.088
        curve.align_x = "CENTER"
        curve.align_y = "CENTER"
        curve.resolution_u = 4
        text = bpy.data.objects.new("ChestPrintRAM", curve)
        bpy.context.collection.objects.link(text)
        bpy.context.view_layer.objects.active = text
        text.select_set(True)
        bpy.ops.object.convert(target="MESH")
        text = bpy.context.view_layer.objects.active
        if text.type != "MESH":
            raise RuntimeError("Chest print did not convert to a mesh")
        text.data.materials.append(face_dark)
        rx, ry, rz = shoulders * 0.51, 0.135, h * 0.18
        zc, zprint = h * 0.731, h * 0.742
        for vertex in text.data.vertices:
            x = vertex.co.x
            z = zprint + vertex.co.y
            t = max(0.08, 1.0 - (x / rx) ** 2 - ((z - zc) / rz) ** 2)
            vertex.co = Vector((x, -ry * math.sqrt(t) - 0.007, z))
        text.select_set(False)
        object_parts.append((text, "chest"))

    if alternate and not grox:
        for piece in lib_head.build_hat(alternate["hat"], head, r, coat, trim):
            part(piece, "head")
        # A patch and harness give every role independent contrast under a top-down camera.
        kit("ServicePatch", (.073, -.129, h * .805), (.081, .045, .070), trim, "chest", .012)
        kit("ShoulderHarness", (-.098, -.11, h * .733), (.042, .057, h * .180),
            hardware, "chest", .010, (0, -.22, 0))
        kit("FieldKit", (-shoulders * .34, .093, hip + .022), (.087, .122, .16), trim, "pelvis", .020)

    rig = C.build_rig(name, h, shoulders / .51)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    hand = rig.data.edit_bones.new("grip_r")
    hand.head = (-shoulders * .54 - .055, -.06, h * .44)
    hand.tail = (-shoulders * .54 - .055, -.18, h * .44)
    hand.parent = rig.data.edit_bones["forearm.R"]
    bpy.ops.object.mode_set(mode="OBJECT")

    bpy.ops.object.select_all(action="DESELECT")
    for obj, joint in object_parts:
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        for modifier in list(obj.modifiers):
            bpy.ops.object.modifier_apply(modifier=modifier.name)
        obj.vertex_groups.new(name=joint).add(range(len(obj.data.vertices)), 1.0, "REPLACE")
        obj.select_set(False)
    mesh = C.join([obj for obj, _ in object_parts], name)
    mesh.parent = rig
    mesh.modifiers.new("Skin", "ARMATURE").object = rig
    animate(name, rig, h, alternate)
    bpy.context.scene.frame_set(1)
    bpy.ops.object.select_all(action="DESELECT")
    mesh.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = mesh
    bpy.ops.export_scene.fbx(filepath=str(OUT / f"SK_{name}.fbx"), use_selection=True,
                             object_types={"ARMATURE", "MESH"}, add_leaf_bones=False,
                             apply_scale_options="FBX_SCALE_ALL", bake_anim=True,
                             bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                             bake_anim_simplify_factor=0.0, mesh_smooth_type="FACE")
    print(f"INVASION HERO {name} vertices={len(mesh.data.vertices)} material_slots={len(mesh.data.materials)}")


def animate(name, rig, height, alternate):
    scene = bpy.context.scene
    scene.render.fps = 24
    scene.frame_start, scene.frame_end = 1, 93
    rig.animation_data_create()
    rig.animation_data.action = bpy.data.actions.new(name + "_Moves")
    bones = rig.pose.bones
    for bone in bones:
        bone.rotation_mode = "XYZ"

    for frame in range(1, 94):
        for bone in bones:
            bone.rotation_euler = (0, 0, 0)
        bones["pelvis"].location = (0, 0, 0)
        if frame <= 24:
            oscillation = math.sin((frame - 1) * math.tau / 23)
            bones["chest"].rotation_euler.x = .035 * oscillation
            bones["head"].rotation_euler.z = .045 * oscillation
            bones["upperarm.L"].rotation_euler.x = .11 + .045 * oscillation
            bones["upperarm.R"].rotation_euler.x = .15 - .036 * oscillation
        elif frame <= 49:
            cycle = (frame - 26) * math.tau / 23
            step = math.sin(cycle)
            bones["pelvis"].location.y = abs(math.sin(cycle)) * height * .028
            bones["chest"].rotation_euler.x = .14
            bones["head"].rotation_euler.x = -.10
            for side, sign in (("L", 1), ("R", -1)):
                bones[f"thigh.{side}"].rotation_euler.x = sign * step * .70
                bones[f"shin.{side}"].rotation_euler.x = -max(0.0, -sign * step) * .81
                bones[f"upperarm.{side}"].rotation_euler.x = -.56 * sign * step
                bones[f"forearm.{side}"].rotation_euler.x = .23 + max(0.0, sign * step) * .27
        elif frame <= 74:
            phase = max(0, (frame - 51) / 23)
            power = math.sin(phase * math.pi) ** .65
            recoil = math.sin(phase * math.tau * 2.0) * power
            if name == "Leonidas":
                bones["upperarm.R"].rotation_euler.x = power * (1.03 + recoil * .09)
                bones["upperarm.L"].rotation_euler.x = power * 0.92
                bones["forearm.R"].rotation_euler.x = .42 * power
                bones["forearm.L"].rotation_euler.z = -.36 * power
                bones["chest"].rotation_euler.x = -.12 * power
            elif name == "Sylvia":
                bones["upperarm.R"].rotation_euler.x = 1.34 * power - .27 * recoil
                bones["upperarm.R"].rotation_euler.z = .23 * power
                bones["forearm.R"].rotation_euler.x = power * (.54 + .61 * (1 - phase))
                bones["chest"].rotation_euler.z = .19 * power
            elif name == "Sebastian":
                bones["upperarm.R"].rotation_euler.x = .99 * power
                bones["forearm.L"].rotation_euler.x = .82 * power
                bones["chest"].rotation_euler.z = .21 * power
            elif alternate["hat"] in {"headphones", "beret", "gasmask", "lockenzopf", "helm", "brille"}:
                bones["upperarm.R"].rotation_euler.x = 1.17 * power
                bones["upperarm.R"].rotation_euler.z = -.55 * power + recoil * .14
                bones["forearm.L"].rotation_euler.x = .65 * power
                bones["chest"].rotation_euler.z = -.27 * power
            else:
                bones["upperarm.R"].rotation_euler.x = 1.03 * power
                bones["forearm.R"].rotation_euler.x = .36 * power
                bones["upperarm.L"].rotation_euler.x = .51 * power
                bones["chest"].rotation_euler.x = -.14 * power
        else:
            phase = max(0, (frame - 76) / 17)
            power = math.sin(phase * math.pi)
            bones["pelvis"].location.y = -.09 * power
            bones["chest"].rotation_euler.x = .46 * power
            bones["thigh.R"].rotation_euler.x = .83 * power
            bones["thigh.L"].rotation_euler.x = -.59 * power
            bones["shin.L"].rotation_euler.x = -.77 * power
            bones["upperarm.R"].rotation_euler.x = -.64 * power
            bones["upperarm.L"].rotation_euler.x = .71 * power
        for bone in bones:
            bone.keyframe_insert("rotation_euler", frame=frame, group=bone.name)
        bones["pelvis"].keyframe_insert("location", frame=frame, group="pelvis")


def saucer():
    C.reset_scene()
    shell = C.material("SaucerTitanium", "#4d5474", .43, .37)
    dark = C.material("SaucerGraphite", "#23253d", .44, .47)
    purple = C.material("SaucerPlasma", "#e14bf9", .2, .4)
    vivid = C.material("SaucerEmitter", "#ffb8f5", .2, .35)
    glass = C.material("SaucerCanopy", "#635bc9", .50, .23)
    alien = C.material("SaucerPilot", "#8dcc97", .15, .64)
    eyes = C.material("SaucerEyes", "#171129", .03, .35)
    parts = [
        profile_band("Hull", [(.10, .05), (.31, .06), (.50, .13), (.59, .22),
                              (.58, .26), (.49, .29), (.34, .35), (.17, .37)], 36, shell),
        profile_band("Rim", [(.48, .153), (.58, .187), (.592, .219), (.590, .233), (.54, .244)], 36, dark),
        profile_band("PlasmaRim", [(.502, .156), (.575, .182), (.588, .204), (.584, .215)], 36, purple),
        profile_band("Thruster", [(.092, .0), (.17, .009), (.26, .056), (.23, .093)], 24, dark),
        profile_band("CanopyCollar", [(.11, .33), (.25, .35), (.27, .38), (.236, .414)], 28, dark),
        C.sphere("Canopy", .223, (0, .016, .430), glass, segments=20, rings=12, scale=(1, 1, .53)),
        C.sphere("Pilot", .108, (0, -.116, .486), alien, segments=14, rings=8, scale=(.85, .58, 1.0)),
    ]
    for sign in (-1, 1):
        parts.append(C.sphere("Eye", .037, (sign * .035, -.171, .513), eyes, 10, 6, scale=(.93, .40, 1.18)))
        parts.append(C.sphere("BeamLens", .061, (sign * .127, -.324, .136), vivid, 12, 6, scale=(1, 1, .71)))
    for i in range(8):
        angle = math.tau * i / 8
        parts.append(C.cube("Panel", None, (.438 * math.cos(angle), .438 * math.sin(angle), .297),
                            dark, bevel=.006, scale=(.128, .133, .045), rot=(0, 0, angle)))
        parts.append(C.sphere("RunningLight", .043, (.474 * math.cos(angle), .474 * math.sin(angle), .311),
                              purple if i % 2 else vivid, 10, 6, scale=(1.03, .60, .46)))
    hull = C.join(parts, "SM_InvaderSaucer")
    C.export_fbx(hull.name, [hull], "Invasion")
    print(f"INVASION SAUCER vertices={len(hull.data.vertices)} material_slots={len(hull.data.materials)}")


ARGS = C.parse_args()
if ARGS.get("supporting"):
    ONLY = ARGS.get("only")
    for row in C.load_data("characters.json"):
        if row["id"] in {"leonidas", "sylvia", "sebbo"}:
            continue
        if ONLY and row["id"] != ONLY:
            continue
        skin = row["skin"]
        height, width, _, _ = lib_body.BUILDS.get(skin["build"], lib_body.BUILDS["normal"])
        clothing = skin["chest"]
        hero(row["id"], (height, width, clothing, row["col2"], "#49312c", skin["head"]), skin)
else:
    for hero_name, hero_spec in HEROES.items():
        hero(hero_name, hero_spec)
    saucer()
