"""Import the birthday edition rigs and saucer through the Unreal FBX pipeline."""

from pathlib import Path
import json

import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
DEST = "/Game/Art/Invasion"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
MATERIALS = ue.MaterialEditingLibrary
INSTANCE_USAGE = ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
SAUCER_FINISHES = {
    "SaucerTitanium": ((69, 84, 121), 0.42, 0.53),
    "SaucerGraphite": ((30, 35, 54), 0.21, 0.60),
    "SaucerCanopy": ((104, 85, 173), 0.08, 0.38),
    "SaucerPilot": ((111, 185, 143), 0.0, 0.64),
    "SaucerEyes": ((26, 18, 38), 0.0, 0.50),
}


def import_model(name, skeletal, source_dir=None, destination=DEST, use_fbx_materials=True, import_animation=True, max_triangles=4000):
    directory = source_dir or ROOT / "Art" / "Export" / "Invasion"
    source = directory / f"{name}.fbx"
    task = ue.AssetImportTask()
    for key, value in {
        "filename": str(source), "destination_path": destination, "destination_name": name,
        "automated": True, "replace_existing": True, "replace_existing_settings": True, "save": False,
    }.items():
        task.set_editor_property(key, value)
    options = ue.FbxImportUI()
    for key, value in {
        "automated_import_should_detect_type": False,
        "mesh_type_to_import": (ue.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else ue.FBXImportType.FBXIT_STATIC_MESH),
        "import_mesh": True, "import_as_skeletal": skeletal,
        "import_materials": use_fbx_materials, "import_textures": False, "import_animations": skeletal and import_animation,
    }.items():
        options.set_editor_property(key, value)
    options.set_editor_property("original_import_type", options.get_editor_property("mesh_type_to_import"))
    data = options.get_editor_property("skeletal_mesh_import_data" if skeletal else "static_mesh_import_data")
    data.set_editor_property("force_front_x_axis", True)
    if skeletal:
        sequence = options.get_editor_property("anim_sequence_import_data")
        sequence.set_editor_property("force_front_x_axis", True)
        sequence.set_editor_property("use_default_sample_rate", False)
        sequence.set_editor_property("custom_sample_rate", 24)
        options.set_editor_property("override_animation_name", f"A_{name[3:]}_Moves")
    else:
        data.set_editor_property("auto_generate_collision", False)
        data.set_editor_property("build_nanite", False)
    task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    imported = task.get_editor_property("imported_object_paths")
    mesh = ASSETS.load_asset(f"{destination}/{name}")
    expected = ue.SkeletalMesh if skeletal else ue.StaticMesh
    if not isinstance(mesh, expected):
        raise RuntimeError(f"No {expected} for {name}: {imported}")
    report = {"mesh": mesh.get_path_name(), "imported": list(imported)}
    if skeletal and not import_animation:
        report["animation"] = None
    elif skeletal:
        anims = [ASSETS.load_asset(path) for path in imported if "/A_" in path or "_Anim" in path]
        animation = next((obj for obj in anims if isinstance(obj, ue.AnimSequence)), None)
        if animation is None or abs(animation.get_editor_property("sequence_length") - 92 / 24) > 0.065:
            raise RuntimeError(f"Missing timeline or wrong duration for {name}: {imported}")
        report["animation"] = animation.get_path_name()
        report["seconds"] = animation.get_editor_property("sequence_length")
    else:
        report["triangles"] = mesh.get_num_triangles(0)
        if not 0 < report["triangles"] <= max_triangles:
            raise RuntimeError(f"Static mesh exceeds mobile triangle budget: {report}")
    return report


def saucer_slot(mesh, name):
    slots = mesh.get_editor_property("static_materials")
    matching = [i for i, slot in enumerate(slots)
                if name.casefold() in str(slot.get_editor_property("imported_material_slot_name")).casefold()
                or name.casefold() in str(slot.get_editor_property("material_slot_name")).casefold()]
    if len(matching) != 1:
        raise RuntimeError(f"Expected {name} in the saucer slots: {slots}")
    return matching[0]


def add_emission(mesh, name, value):
    slot = saucer_slot(mesh, name)
    asset = f"M_{name}Glow"
    material = ASSETS.load_asset(f"{DEST}/{asset}") if ASSETS.does_asset_exist(f"{DEST}/{asset}") else (
        TOOLS.create_asset(asset, DEST, ue.Material, ue.MaterialFactoryNew()))
    MATERIALS.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    MATERIALS.set_base_material_usage(material, INSTANCE_USAGE)
    tint = MATERIALS.create_material_expression(material, ue.MaterialExpressionConstant3Vector, -280, 100)
    tint.set_editor_property("constant", ue.LinearColor(*value))
    MATERIALS.connect_material_property(tint, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    MATERIALS.recompile_material(material)
    mesh.set_material(slot, material)


def linear_channel(byte):
    srgb = byte / 255.0
    return srgb / 12.92 if srgb <= 0.04045 else ((srgb + 0.055) / 1.055) ** 2.4


def paint_saucer(mesh):
    if not isinstance(mesh, ue.StaticMesh):
        raise RuntimeError("The authored saucer mesh is required")
    surfaces = []
    for name, finish in SAUCER_FINISHES.items():
        slot = saucer_slot(mesh, name)
        material = ASSETS.load_asset(f"{DEST}/{name}")
        if not isinstance(material, ue.Material) or mesh.get_material(slot) != material:
            raise RuntimeError(f"Expected the existing ship material {name} in slot {slot}")
        surfaces.append((name, slot, material, finish))
    glows = {}
    for name in ("SaucerPlasma", "SaucerEmitter"):
        glow = mesh.get_material(saucer_slot(mesh, name))
        expected = f"{DEST}/M_{name}Glow.M_{name}Glow"
        if not isinstance(glow, ue.Material) or glow.get_path_name() != expected:
            raise RuntimeError(f"Expected independent emission surface {expected}")
        glows[name] = glow

    report = []
    for name, slot, material, (rgb, metallic, roughness) in surfaces:
        material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)
        MATERIALS.set_base_material_usage(material, INSTANCE_USAGE)
        MATERIALS.delete_all_material_expressions(material)
        color = MATERIALS.create_material_expression(material, ue.MaterialExpressionConstant3Vector, -380, -200)
        color.set_editor_property("constant", ue.LinearColor(*(linear_channel(x) for x in rgb), 1.0))
        inputs = [(ue.MaterialProperty.MP_BASE_COLOR, color)]
        for index, (prop, value) in enumerate(((ue.MaterialProperty.MP_METALLIC, metallic),
                                               (ue.MaterialProperty.MP_ROUGHNESS, roughness))):
            node = MATERIALS.create_material_expression(material, ue.MaterialExpressionConstant, -380, index * 130)
            node.set_editor_property("r", value)
            inputs.append((prop, node))
        for prop, node in inputs:
            if not MATERIALS.connect_material_property(node, "", prop):
                raise RuntimeError(f"Could not wire {prop} in {name}")
        MATERIALS.recompile_material(material)
        if MATERIALS.get_material_property_input_node(material, ue.MaterialProperty.MP_BASE_COLOR) != color:
            raise RuntimeError(f"Base color is not connected in {name}")
        report.append({"slot": slot, "material": name, "baseColorSrgb": rgb, "metallic": metallic, "roughness": roughness})
    for _, _, material, _ in surfaces:
        if not ASSETS.save_loaded_asset(material, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {material.get_name()}")
    for glow in glows.values():
        if not MATERIALS.has_material_usage(glow, INSTANCE_USAGE):
            MATERIALS.set_base_material_usage(glow, INSTANCE_USAGE)
            MATERIALS.recompile_material(glow)
            if not ASSETS.save_loaded_asset(glow, only_if_is_dirty=False):
                raise RuntimeError(f"Could not save {glow.get_name()}")
    return {
        "mesh": mesh.get_path_name(),
        "finishes": report,
        "emissionSlots": {name: glow.get_path_name() for name, glow in glows.items()},
        "emissionInstanced": {
            name: bool(MATERIALS.has_material_usage(glow, INSTANCE_USAGE))
            for name, glow in glows.items()
        },
    }

def load_pbr_texture(source, folder, tag, texture_size):
    name = f"T_{tag}"
    task = ue.AssetImportTask()
    for key, value in {"filename": str(source / f"{name}.png"), "destination_path": folder,
                       "destination_name": name, "automated": True, "replace_existing": True, "save": False}.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    texture = ASSETS.load_asset(f"{folder}/{name}")
    if not isinstance(texture, ue.Texture2D) or texture.blueprint_get_size_x() != texture_size or texture.blueprint_get_size_y() != texture_size:
        raise RuntimeError(f"Expected a {texture_size} square PBR map for {folder}/{name}")
    if tag != "Base":
        texture.set_editor_property("srgb", False)
        compression = (ue.TextureCompressionSettings.TC_NORMALMAP if tag == "Normal"
                       else ue.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("compression_settings", compression)
    if tag == "Normal":
        texture.set_editor_property("flip_green_channel", True)
    return texture


def mesh_material(source, folder, mesh, name="M_CharacterPBR", texture_size=2048, require_pbr=True):
    skeletal = isinstance(mesh, ue.SkeletalMesh)
    path = f"{folder}/{name}"
    material = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        TOOLS.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    MATERIALS.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_skeletal_mesh" if skeletal else "used_with_instanced_static_meshes", True)
    samples = [("Base", ue.MaterialSamplerType.SAMPLERTYPE_COLOR,
                (("", ue.MaterialProperty.MP_BASE_COLOR),)),
               ("Normal", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                (("", ue.MaterialProperty.MP_NORMAL),)),
               ("ORM", ue.MaterialSamplerType.SAMPLERTYPE_MASKS,
                (("G", ue.MaterialProperty.MP_ROUGHNESS), ("B", ue.MaterialProperty.MP_METALLIC)))]
    for index, (tag, mode, outputs) in enumerate(samples):
        if not (source / f"T_{tag}.png").is_file() and not require_pbr and tag != "Base":
            if tag == "ORM":
                roughness = MATERIALS.create_material_expression(material, ue.MaterialExpressionConstant, -380, index * 190)
                roughness.set_editor_property("r", 0.63)
                MATERIALS.connect_material_property(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)
            continue
        texture = load_pbr_texture(source, folder, tag, texture_size)
        sample = MATERIALS.create_material_expression(material, ue.MaterialExpressionTextureSample, -380, index * 190)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", mode)
        for channel, field in outputs:
            if not MATERIALS.connect_material_property(sample, channel, field):
                raise RuntimeError(f"Cannot connect {tag}.{channel} for {folder}")
    MATERIALS.recompile_material(material)
    if skeletal:
        slots = mesh.get_editor_property("materials")
        if len(slots) != 1:
            raise RuntimeError(f"Expected one material section in {mesh.get_name()}, found {len(slots)}")
        slot = slots[0].copy()
        slot.set_editor_property("material_interface", material)
        slots[0] = slot
        mesh.set_editor_property("materials", slots)
    else:
        mesh.set_material(0, material)
    return material.get_path_name()


PBR_HEROES = {"Leonidas", "Sebastian", "scharfschuetze", "marleen", "oe", "GROXS"}


def david_assets():
    source = ROOT / "Art/Export/Invasion/Meshy/David"
    folder = f"{DEST}/Meshy/David"
    ASSETS.make_directory(folder)
    # David is a static Meshy mesh. It shares the 11,800-triangle hero budget
    # and the 2048 base map of the animated cast, but stays in one static mesh.
    result = import_model("SM_David", False, source, folder, use_fbx_materials=False, max_triangles=12000)
    mesh = ASSETS.load_asset(f"{folder}/SM_David")
    result["material"] = mesh_material(source, folder, mesh, texture_size=2048, require_pbr=False)
    bounds = mesh.get_bounds()
    result["bounds"] = {"origin": [bounds.origin.x, bounds.origin.y, bounds.origin.z],
                        "extent": [bounds.box_extent.x, bounds.box_extent.y, bounds.box_extent.z]}
    if not ASSETS.save_loaded_asset(mesh):
        raise RuntimeError("Could not save David's mesh")
    if not ASSETS.save_directory(folder, only_if_is_dirty=True, recursive=True):
        raise RuntimeError("Could not save David's materials")
    return [result]


def import_timeline(name, source, folder):
    mesh = ASSETS.load_asset(f"{folder}/{name}")
    skeleton = mesh.get_editor_property("skeleton")
    task = ue.AssetImportTask()
    for key, value in {
        "filename": str(source / f"{name}.fbx"), "destination_path": folder,
        "destination_name": f"{name}_Anim", "automated": True, "replace_existing": True,
        "replace_existing_settings": True, "save": False,
    }.items():
        task.set_editor_property(key, value)
    options = ue.FbxImportUI()
    for key, value in {
        "automated_import_should_detect_type": False, "import_mesh": False, "import_as_skeletal": True,
        "import_animations": True, "import_materials": False, "import_textures": False,
        "mesh_type_to_import": ue.FBXImportType.FBXIT_ANIMATION, "skeleton": skeleton,
    }.items():
        options.set_editor_property(key, value)
    anim = options.get_editor_property("anim_sequence_import_data")
    anim.set_editor_property("animation_length", ue.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    anim.set_editor_property("import_bone_tracks", True)
    anim.set_editor_property("remove_redundant_keys", False)
    anim.set_editor_property("force_front_x_axis", True)
    task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    imported = task.get_editor_property("imported_object_paths")
    animation = next((ASSETS.load_asset(path) for path in imported
                      if isinstance(ASSETS.load_asset(path), ue.AnimSequence)), None)
    if animation is None or abs(animation.get_editor_property("sequence_length") - 92 / 24) > 0.065:
        raise RuntimeError(f"Missing timeline or wrong duration for {name}: {imported}")
    return animation.get_path_name()


def meshy_cast(heroes=("Leonidas", "Sylvia", "Sebastian", "scharfschuetze")):
    results = []
    for hero in heroes:
        source = ROOT / "Art/Export/Invasion/Meshy" / hero
        folder = f"{DEST}/Meshy/{hero}"
        ASSETS.make_directory(folder)
        name = f"SK_{hero}"
        result = import_model(name, True, source, folder, use_fbx_materials=False, import_animation=False)
        mesh = ASSETS.load_asset(f"{folder}/{name}")
        result["material"] = mesh_material(source, folder, mesh, require_pbr=hero in PBR_HEROES)
        result["animation"] = import_timeline(name, source, folder)
        results.append(result)
    return results


def cast_update():
    heroes = ("Sylvia", "Ulrike", "Jasmin", "oe", "marleen")
    results = meshy_cast(heroes)
    subsystem = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    for hero in heroes:
        mesh = ASSETS.load_asset(f"{DEST}/Meshy/{hero}/SK_{hero}")
        if not subsystem.regenerate_lod(mesh, 3, False, False):
            raise RuntimeError(f"LOD generation failed for {hero}")
        lods = [subsystem.get_num_verts(mesh, index) for index in range(3)]
        for row in results:
            if row["mesh"].startswith(f"{DEST}/Meshy/{hero}/"):
                row["lods"] = lods
        ue.log(f"WS2 CAST LODS {hero} {lods}")
    return results


def import_held_weapon(weapon, source, material_folder, material_name, *, require_pbr):
    folder = "/Game/Art/Weapons/Starter"
    name = f"SM_WS2Starter_{weapon}"
    ASSETS.make_directory(folder)
    result = import_model(name, False, source, folder, use_fbx_materials=False)
    mesh = ASSETS.load_asset(f"{folder}/{name}")
    material_path = f"{folder}/{material_folder}"
    result["material"] = mesh_material(source, material_path, mesh, material_name,
                                       texture_size=1024, require_pbr=require_pbr)
    if not ASSETS.save_loaded_asset(mesh):
        raise RuntimeError(f"Could not save {weapon}'s mesh")
    if not ASSETS.save_directory(material_path, only_if_is_dirty=True, recursive=True):
        raise RuntimeError(f"Could not save {weapon}'s materials")
    return result


def grox_assets():
    results = meshy_cast(("GROXS",))
    subsystem = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    mesh = ASSETS.load_asset(f"{DEST}/Meshy/GROXS/SK_GROXS")
    if not subsystem.regenerate_lod(mesh, 3, False, False):
        raise RuntimeError("LOD generation failed for GROXS")
    lods = [subsystem.get_num_verts(mesh, index) for index in range(3)]
    for row in results:
        if row["mesh"].startswith(f"{DEST}/Meshy/GROXS/"):
            row["lods"] = lods
    ue.log(f"WS2 CAST LODS GROXS {lods}")
    return results


def marleen_assets():
    results = meshy_cast(("marleen",))
    results.append(import_held_weapon("getraenkekisten", ROOT / "Art/Export/Weapons/Marleen",
                                      "Getraenkekisten", "M_Getraenkekisten", require_pbr=True))
    return results


def meshy_blades():
    source = ROOT / "Art/Export/Weapons/Meshy"
    return [import_held_weapon(weapon, source / weapon, folder, f"M_{folder}", require_pbr=False)
            for weapon, folder in (("knife", "Taschenmesser"), ("kettensaege", "Kettensaege"))]


def akanusak_assets():
    source = ROOT / "Art/Export/Invasion/Meshy/Akanusak"
    folder = "/Game/Beta2/Akanusak"
    ASSETS.make_directory(folder)
    result = import_model("SK_Akanusak", True, source, folder, use_fbx_materials=False)
    mesh = ASSETS.load_asset(f"{folder}/SK_Akanusak")
    body = ASSETS.load_asset(f"{DEST}/Meshy/Leonidas/M_CharacterPBR")
    normal = ASSETS.load_asset(f"{DEST}/Meshy/Leonidas/T_Normal")
    if not body or not normal:
        raise RuntimeError("The Akanusak rig requires the original firefighter's PBR assets.")
    slots = mesh.get_editor_property("materials")
    hair_indices = [index for index, slot in enumerate(slots)
                    if "akanusak_hair" in str(slot.get_editor_property("imported_material_slot_name")).casefold()
                    or "akanusak_hair" in str(slot.get_editor_property("material_slot_name")).casefold()]
    if len(slots) != 2 or len(hair_indices) != 1:
        raise RuntimeError(f"Expected separate body and haircut sections: {slots}")
    path = f"{folder}/M_Akanusak_Hair"
    material = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        TOOLS.create_asset("M_Akanusak_Hair", folder, ue.Material, ue.MaterialFactoryNew()))
    MATERIALS.delete_all_material_expressions(material)
    material.set_editor_property("used_with_skeletal_mesh", True)
    color = MATERIALS.create_material_expression(material, ue.MaterialExpressionConstant3Vector, -380, 0)
    color.set_editor_property("constant", ue.LinearColor(0.021, 0.016, 0.014, 1.0))
    MATERIALS.connect_material_property(color, "", ue.MaterialProperty.MP_BASE_COLOR)
    roughness = MATERIALS.create_material_expression(material, ue.MaterialExpressionConstant, -380, 180)
    roughness.set_editor_property("r", 0.65)
    MATERIALS.connect_material_property(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)
    detail = MATERIALS.create_material_expression(material, ue.MaterialExpressionTextureSample, -380, 340)
    detail.set_editor_property("texture", normal)
    detail.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    MATERIALS.connect_material_property(detail, "", ue.MaterialProperty.MP_NORMAL)
    MATERIALS.recompile_material(material)
    for index, slot in enumerate(slots):
        edited = slot.copy()
        edited.set_editor_property("material_interface", material if index == hair_indices[0] else body)
        slots[index] = edited
    mesh.set_editor_property("materials", slots)
    expected_animation = f"{folder}/SK_Akanusak_Anim"
    if result["animation"].split(".", 1)[0] != expected_animation:
        if not ASSETS.rename_asset(result["animation"], expected_animation):
            raise RuntimeError("Could not save Akanusak's animation under its runtime name.")
        result["animation"] = f"{expected_animation}.SK_Akanusak_Anim"
    if not ASSETS.save_directory(folder, only_if_is_dirty=False, recursive=True):
        raise RuntimeError("Could not save Akanusak's packages.")
    result["hair"] = path
    return [result]


ASSETS.make_directory(DEST)
command = ue.SystemLibrary.get_command_line().lower()
rig_filter = None
for token in command.split():
    if token.startswith("-ws2rig="):
        rig_filter = token.split("=", 1)[1]
supporting = "-ws2supportingrigs" in command
meshy = "-ws2meshycast" in command
saucer_palette = "-ws2saucerpalette" in command
marleen = "-ws2marleenassets" in command
grox = "-ws2grox" in command
blades = "-ws2meshyblades" in command
akanusak = "-ws2beta2akanusak" in command
cast = "-ws2castupdate" in command
david = "-ws2david" in command
if sum((supporting, meshy, saucer_palette, marleen, grox, blades, akanusak, cast, david)) > 1:
    raise RuntimeError("Choose one Invasion import mode")
if saucer_palette:
    results = [paint_saucer(ASSETS.load_asset(f"{DEST}/SM_InvaderSaucer"))]
elif cast:
    results = cast_update()
elif david:
    results = david_assets()
elif grox:
    results = grox_assets()
elif marleen:
    results = marleen_assets()
elif blades:
    results = meshy_blades()
elif akanusak:
    results = akanusak_assets()
elif meshy:
    results = meshy_cast()
elif supporting:
    roster = json.loads((ROOT / "Content/Data/characters.json").read_text(encoding="utf-8"))
    results = [import_model(f"SK_{row['id']}", True) for row in roster
               if row["id"] not in {"leonidas", "sylvia", "sebbo", "marleen"}
               and (not rig_filter or row["id"] == rig_filter)]
else:
    results = [import_model(f"SK_{name}", True) for name in ("Leonidas", "Sylvia", "Sebastian")]
    results.append(import_model("SM_InvaderSaucer", False))
    ship = ASSETS.load_asset(f"{DEST}/SM_InvaderSaucer")
    add_emission(ship, "SaucerPlasma", (.48, .037, .76, 1.0))
    add_emission(ship, "SaucerEmitter", (1.05, .32, .88, 1.0))
    results.append(paint_saucer(ship))
if not saucer_palette and not blades and not akanusak:
    ASSETS.save_directory(DEST, only_if_is_dirty=True, recursive=True)
suffix = ("akanusak" if akanusak else "blades" if blades else "marleen" if marleen else "grox" if grox else "saucer-palette" if saucer_palette
          else "david" if david else "cast" if cast else "meshy" if meshy else "roster" if supporting else "base")
report = ROOT / "Build" / f"invasion-{suffix}-import.json"
report.parent.mkdir(parents=True, exist_ok=True)
report.write_text(json.dumps(results, indent=2), encoding="utf-8")
ue.log(f"WS2 INVASION IMPORT {report}")
