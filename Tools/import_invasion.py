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


def import_model(name, skeletal, source_dir=None, destination=DEST, use_fbx_materials=True):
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
        "import_materials": use_fbx_materials, "import_textures": False, "import_animations": skeletal,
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
    if skeletal:
        anims = [ASSETS.load_asset(path) for path in imported if "/A_" in path or "_Anim" in path]
        animation = next((obj for obj in anims if isinstance(obj, ue.AnimSequence)), None)
        if animation is None or abs(animation.get_editor_property("sequence_length") - 92 / 24) > 0.065:
            raise RuntimeError(f"Missing timeline or wrong duration for {name}: {imported}")
        report["animation"] = animation.get_path_name()
        report["seconds"] = animation.get_editor_property("sequence_length")
    else:
        report["triangles"] = mesh.get_num_triangles(0)
        if not 0 < report["triangles"] <= 4000:
            raise RuntimeError(f"Saucer exceeds mobile triangle budget: {report}")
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

def load_pbr_texture(source, folder, tag):
    name = f"T_{tag}"
    task = ue.AssetImportTask()
    for key, value in {"filename": str(source / f"{name}.png"), "destination_path": folder,
                       "destination_name": name, "automated": True, "replace_existing": True, "save": False}.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    texture = ASSETS.load_asset(f"{folder}/{name}")
    if not isinstance(texture, ue.Texture2D) or texture.blueprint_get_size_x() != 2048 or texture.blueprint_get_size_y() != 2048:
        raise RuntimeError(f"Expected a 2048 square PBR map for {folder}/{name}")
    if tag != "Base":
        texture.set_editor_property("srgb", False)
        compression = (ue.TextureCompressionSettings.TC_NORMALMAP if tag == "Normal"
                       else ue.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("compression_settings", compression)
    if tag == "Normal":
        texture.set_editor_property("flip_green_channel", True)
    return texture


def mesh_material(source, folder, mesh):
    name = "M_CharacterPBR"
    path = f"{folder}/{name}"
    material = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        TOOLS.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    MATERIALS.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_skeletal_mesh", True)
    samples = [("Base", ue.MaterialSamplerType.SAMPLERTYPE_COLOR,
                (("", ue.MaterialProperty.MP_BASE_COLOR),)),
               ("Normal", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                (("", ue.MaterialProperty.MP_NORMAL),)),
               ("ORM", ue.MaterialSamplerType.SAMPLERTYPE_MASKS,
                (("G", ue.MaterialProperty.MP_ROUGHNESS), ("B", ue.MaterialProperty.MP_METALLIC)))]
    for index, (tag, mode, outputs) in enumerate(samples):
        texture = load_pbr_texture(source, folder, tag)
        sample = MATERIALS.create_material_expression(material, ue.MaterialExpressionTextureSample, -380, index * 190)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", mode)
        for channel, field in outputs:
            if not MATERIALS.connect_material_property(sample, channel, field):
                raise RuntimeError(f"Cannot connect {tag}.{channel} for {folder}")
    MATERIALS.recompile_material(material)
    slots = mesh.get_editor_property("materials")
    if len(slots) != 1:
        raise RuntimeError(f"Expected one material section in {mesh.get_name()}, found {len(slots)}")
    slots[0].set_editor_property("material_interface", material)
    mesh.set_editor_property("materials", slots)
    return material.get_path_name()


def meshy_cast():
    results = []
    for hero in ("Leonidas", "Sylvia", "Sebastian", "scharfschuetze"):
        source = ROOT / "Art/Export/Invasion/Meshy" / hero
        folder = f"{DEST}/Meshy/{hero}"
        ASSETS.make_directory(folder)
        name = f"SK_{hero}"
        result = import_model(name, True, source, folder, use_fbx_materials=False)
        mesh = ASSETS.load_asset(f"{folder}/{name}")
        result["material"] = mesh_material(source, folder, mesh)
        results.append(result)
    return results

ASSETS.make_directory(DEST)
command = ue.SystemLibrary.get_command_line().lower()
supporting = "-ws2supportingrigs" in command
meshy = "-ws2meshycast" in command
saucer_palette = "-ws2saucerpalette" in command
if sum((supporting, meshy, saucer_palette)) > 1:
    raise RuntimeError("Choose one Invasion import mode")
if saucer_palette:
    results = [paint_saucer(ASSETS.load_asset(f"{DEST}/SM_InvaderSaucer"))]
elif meshy:
    results = meshy_cast()
elif supporting:
    roster = json.loads((ROOT / "Content/Data/characters.json").read_text(encoding="utf-8"))
    results = [import_model(f"SK_{row['id']}", True) for row in roster
               if row["id"] not in {"leonidas", "sylvia", "sebbo"}]
else:
    results = [import_model(f"SK_{name}", True) for name in ("Leonidas", "Sylvia", "Sebastian")]
    results.append(import_model("SM_InvaderSaucer", False))
    ship = ASSETS.load_asset(f"{DEST}/SM_InvaderSaucer")
    add_emission(ship, "SaucerPlasma", (.48, .037, .76, 1.0))
    add_emission(ship, "SaucerEmitter", (1.05, .32, .88, 1.0))
    results.append(paint_saucer(ship))
if not saucer_palette:
    ASSETS.save_directory(DEST, only_if_is_dirty=True, recursive=True)
suffix = "saucer-palette" if saucer_palette else "meshy" if meshy else "roster" if supporting else "base"
report = ROOT / "Build" / f"invasion-{suffix}-import.json"
report.parent.mkdir(parents=True, exist_ok=True)
report.write_text(json.dumps(results, indent=2), encoding="utf-8")
ue.log(f"WS2 INVASION IMPORT {report}")
