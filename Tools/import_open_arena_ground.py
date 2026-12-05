"""Import four authored arena floors or verify the saved Unreal assets."""

import hashlib
import os
from pathlib import Path

import unreal


FOLDER = "/Game/Art/Arena/OpenGround"
ARENAS = ("rheinufer", "labor", "neroberg", "schlachthof")
SOURCE_TAG = "WS2SourceSha256"


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def import_floor(tools, assets, source, name, verify_only):
    texture_path = f"{FOLDER}/T_WS2_{name}"
    material_path = f"{FOLDER}/M_WS2_{name}"
    source_hash = hashlib.sha256(source.read_bytes()).hexdigest()
    texture = assets.load_asset(texture_path) if assets.does_asset_exist(texture_path) else None
    material = assets.load_asset(material_path) if assets.does_asset_exist(material_path) else None
    changed = texture is None or assets.get_metadata_tag(texture, SOURCE_TAG) != source_hash

    if verify_only:
        require(not changed, f"Missing or stale asset {texture_path}")
    elif changed:
        require(texture is None or (isinstance(texture, unreal.Texture2D)
                                    and assets.get_metadata_tag(texture, SOURCE_TAG)),
                f"Refusing to overwrite an unmanaged texture at {texture_path}")
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = FOLDER
        task.destination_name = source.stem
        task.automated = True
        task.replace_existing = texture is not None
        task.save = False
        tools.import_asset_tasks([task])
        require([str(path) for path in task.imported_object_paths] == [f"{texture_path}.{source.stem}"],
                f"Unexpected import destination for {source.name}")
        texture = assets.load_asset(texture_path)
        require(isinstance(texture, unreal.Texture2D), f"Invalid texture at {texture_path}")
        texture.set_editor_property("srgb", True)
        texture.set_editor_property("compression_no_alpha", True)
        texture.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
        texture.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        assets.set_metadata_tag(texture, SOURCE_TAG, source_hash)
        require(assets.save_loaded_asset(texture), f"Could not save {texture_path}")

    library = unreal.MaterialEditingLibrary
    if not verify_only and material is None:
        material = tools.create_asset(f"M_WS2_{name}", FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        require(isinstance(material, unreal.Material), f"Could not create {material_path}")
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        sample = library.create_material_expression(material, unreal.MaterialExpressionTextureSample, -315, 0)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        require(library.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
                f"Could not connect floor colour in {material_path}")
        library.recompile_material(material)
        require(assets.save_loaded_asset(material), f"Could not save {material_path}")

    require(isinstance(texture, unreal.Texture2D) and texture.get_editor_property("srgb")
            and (texture.blueprint_get_size_x(), texture.blueprint_get_size_y()) == (1024, 1024),
            f"Unexpected texture configuration for {texture_path}")
    require(isinstance(material, unreal.Material)
            and material.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_UNLIT,
            f"Unexpected shading model for {material_path}")
    color = library.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    require(isinstance(color, unreal.MaterialExpressionTextureSample) and color.get_editor_property("texture") == texture,
            f"Unexpected texture connection in {material_path}")
    unreal.log(f"WS2_OPEN_ARENA_SURFACE id={name} texture=1024x1024 sha256={source_hash}")


def main():
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source_dir = project / "Art" / "Textures" / "Arena" / "OpenGround"
    verify_only = os.environ.get("WS2_OPEN_ARENA_VERIFY") == "1"
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    assets = unreal.EditorAssetLibrary
    for name in ARENAS:
        import_floor(tools, assets, source_dir / f"T_WS2_{name}.png", name, verify_only)
    unreal.log(f"WS2_OPEN_ARENA_SURFACES_OK count={len(ARENAS)} verify={int(verify_only)}")


if __name__ == "__main__":
    main()
