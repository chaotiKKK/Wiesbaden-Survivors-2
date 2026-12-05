"""Import the two authored Arena fills and their shared single-sample shader."""

from pathlib import Path
import os
import re
import sys

import unreal


PROJECT = Path(unreal.Paths.project_dir()).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))
from import_armored_tank import digest, import_target, require, verify_texture


FOLDER = "/Game/Art/Arena/Zones"
NAMES = ("T_WS2PoisonOverlay", "T_WS2SpeedOverlay")
MATERIAL = "M_WS2ArenaZoneOverlay"
PARAMETER = "ZoneOverlay"
SOURCE_HASH_TAG = "WS2SourceSha256"


def replace_managed_texture(source, name):
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = FOLDER
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    expected = f"{FOLDER}/{name}.{name}"
    imported = [str(path) for path in task.imported_object_paths]
    require(imported == [expected], f"Unexpected Arena overlay reimport destinations: {imported}")
    return unreal.load_asset(expected)


def import_textures(assets, verify_only):
    settings = {
        "srgb": True,
        "compression_settings": unreal.TextureCompressionSettings.TC_DEFAULT,
        "compression_no_alpha": False,
        "filter": unreal.TextureFilter.TF_TRILINEAR,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_WORLD,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE,
        "address_x": unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }
    pending = []
    for name in NAMES:
        source = PROJECT / "Art" / "Textures" / "Arena" / "Zones" / f"{name}.png"
        target = f"{FOLDER}/{name}"
        require(source.is_file(), f"Missing generated Arena overlay: {source}")
        source_hash = digest(source)
        texture = None
        previous_hash = ""
        if assets.does_asset_exist(target):
            texture = assets.load_asset(target)
            require(isinstance(texture, unreal.Texture2D) and texture.get_path_name() == f"{target}.{name}",
                    f"Refusing an unrelated or redirected Arena overlay asset: {target}")
            previous_hash = assets.get_metadata_tag(texture, SOURCE_HASH_TAG).lower()
            require(re.fullmatch(r"[0-9a-f]{64}", previous_hash) is not None,
                    f"Refusing an unmanaged Arena overlay texture: {target}")
        if verify_only:
            require(previous_hash == source_hash, f"Missing or stale managed overlay {target}, expected {source_hash}")
        pending.append((name, source, target, texture, source_hash, previous_hash))

    textures = []
    for name, source, target, texture, source_hash, previous_hash in pending:
        if texture is None:
            texture = import_target(source, target)
        elif previous_hash != source_hash:
            texture = replace_managed_texture(source, name)
        if previous_hash != source_hash:
            for key, value in settings.items():
                texture.set_editor_property(key, value)
        verify_texture(texture, {"atlasWidth": 512, "frames": 512}, settings)
        if previous_hash != source_hash:
            assets.set_metadata_tag(texture, SOURCE_HASH_TAG, source_hash)
            require(assets.save_loaded_asset(texture), f"Could not save {target}")
        textures.append(texture)
    return textures


def import_material(assets, default_texture, verify_only):
    material_path = f"{FOLDER}/{MATERIAL}"
    library = unreal.MaterialEditingLibrary
    if verify_only or assets.does_asset_exist(material_path):
        material = assets.load_asset(material_path)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(MATERIAL, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        require(isinstance(material, unreal.Material), "Could not create Arena overlay material")
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("used_with_instanced_static_meshes", True)

        sample = library.create_material_expression(
            material, unreal.MaterialExpressionTextureSampleParameter2D, -350, 0,
        )
        sample.set_editor_property("parameter_name", PARAMETER)
        sample.set_editor_property("texture", default_texture)
        sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        require(library.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
                "Could not connect Arena overlay color")
        require(library.connect_material_property(sample, "A", unreal.MaterialProperty.MP_OPACITY),
                "Could not connect Arena overlay alpha")
        library.recompile_material(material)
        require(assets.save_loaded_asset(material), f"Could not save {material_path}")

    require(isinstance(material, unreal.Material)
            and material.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_TRANSLUCENT
            and material.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_UNLIT
            and material.get_editor_property("used_with_instanced_static_meshes")
            and not material.get_editor_property("disable_depth_test"),
            "Arena overlay must be unlit, translucent, instanced and depth-tested")
    color = library.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    opacity = library.get_material_property_input_node(material, unreal.MaterialProperty.MP_OPACITY)
    require(isinstance(color, unreal.MaterialExpressionTextureSampleParameter2D) and color == opacity
            and str(color.get_editor_property("parameter_name")) == PARAMETER
            and color.get_editor_property("texture") == default_texture,
            "Arena color and opacity must come from the single ZoneOverlay sample")


def main():
    assets = unreal.EditorAssetLibrary
    verify_only = os.environ.get("WS2_ARENA_ZONES_VERIFY") == "1"
    textures = import_textures(assets, verify_only)
    import_material(assets, textures[0], verify_only)
    unreal.log("WS2_ARENA_ZONE_OVERLAYS_OK textures=2 size=512x512 material=M_WS2ArenaZoneOverlay parameter=ZoneOverlay")


if __name__ == "__main__":
    main()
