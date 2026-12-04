"""Import the authored defeat masks and build the pooled, translucent Unreal material."""

from pathlib import Path
import os
import sys

import unreal


PROJECT = Path(unreal.Paths.project_dir()).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))
from import_armored_tank import digest, import_target, require, verify_texture


FOLDER = "/Game/Art/FX"
TEXTURE_NAME = "T_WS2EnemyDefeatAtlas"
MATERIAL_NAME = "M_WS2EnemyDefeat"
SOURCE = PROJECT / "Art" / "Textures" / "FX" / f"{TEXTURE_NAME}.png"


def texture_settings():
    return {
        "srgb": False,
        "compression_settings": unreal.TextureCompressionSettings.TC_MASKS,
        "filter": unreal.TextureFilter.TF_BILINEAR,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        "address_x": unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }


def make_material(texture):
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    library = unreal.MaterialEditingLibrary
    material = tools.create_asset(MATERIAL_NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(material, unreal.Material), "Could not create enemy defeat material")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    def create(kind, x, y):
        return library.create_material_expression(material, kind, x, y)

    def connect(source, pin, target, slot=""):
        require(library.connect_material_expressions(source, pin, target, slot),
                f"Enemy defeat material: {target.get_name()} connection failed")

    uv = create(unreal.MaterialExpressionTextureCoordinate, -900, -310)
    interpolated = []
    for index in range(3):
        data = create(unreal.MaterialExpressionPerInstanceCustomData, -900, -120 + 130 * index)
        data.set_editor_property("data_index", index)
        interp = create(unreal.MaterialExpressionVertexInterpolator, -680, -120 + 130 * index)
        connect(data, "", interp, "VS")
        interpolated.append(interp)

    cell = create(unreal.MaterialExpressionCustom, -400, -150)
    cell.set_editor_property("description", "Enemy defeat flipbook cell")
    cell.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    inputs = []
    for name in ("UV", "Row", "Frame"):
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    cell.set_editor_property("inputs", inputs)
    cell.set_editor_property("code",
        "float2 XY = clamp(floor(float2(Frame, Row) + 0.5), 0.0, 3.0);\n"
        "return (XY * 128.0 + 0.5 + saturate(UV) * 127.0) / 512.0;")
    connect(uv, "", cell, "UV")
    connect(interpolated[0], "", cell, "Row")
    connect(interpolated[1], "", cell, "Frame")
    mask = create(unreal.MaterialExpressionTextureSample, -130, -120)
    mask.set_editor_property("texture", texture)
    mask.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    connect(cell, "", mask, "UVs")
    opacity = create(unreal.MaterialExpressionMultiply, 170, -120)
    connect(mask, "R", opacity, "A")
    connect(interpolated[2], "", opacity, "B")
    tint = create(unreal.MaterialExpressionVectorParameter, 170, -310)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    require(library.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY),
            "Could not connect defeat opacity")
    require(library.connect_material_property(tint, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
            "Could not connect defeat tint")
    library.recompile_material(material)
    return material


def main():
    assets = unreal.EditorAssetLibrary
    texture_path = f"{FOLDER}/{TEXTURE_NAME}"
    material_path = f"{FOLDER}/{MATERIAL_NAME}"
    require(SOURCE.is_file(), f"Missing generated defeat atlas {SOURCE}")
    settings = texture_settings()
    if os.environ.get("WS2_ENEMY_DEFEAT_VERIFY") == "1":
        texture = assets.load_asset(texture_path)
        material = assets.load_asset(material_path)
    else:
        require(not assets.does_asset_exist(texture_path) and not assets.does_asset_exist(material_path),
                "Defeat assets already exist. Use WS2_ENEMY_DEFEAT_VERIFY=1 to inspect them.")
        texture = import_target(SOURCE, texture_path)
        for name, value in settings.items():
            texture.set_editor_property(name, value)
        material = make_material(texture)
        for asset in (texture, material):
            require(assets.save_loaded_asset(asset), f"Could not save {asset.get_name()}")
    verify_texture(texture, {"atlasWidth": 512, "frames": 512}, settings)
    require(isinstance(material, unreal.Material)
            and material.get_editor_property("used_with_instanced_static_meshes")
            and material.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_TRANSLUCENT,
            "Enemy defeat material verification failed")
    unreal.log(f"WS2_ENEMY_DEFEAT_ASSETS_OK sha256={digest(SOURCE)} cells=16")


if __name__ == "__main__":
    main()
