"""Import only the Warmer Damm colour map and create its unlit ground material.

Run in UnrealEditor-Cmd with -run=pythonscript and this file as -script.
Use Art/scripts/gen_warmerdamm_ground.py to recreate the source texture.
"""

from pathlib import Path

import unreal


FOLDER = "/Game/Art/Arena/Warmerdamm"
TEXTURE = "T_WS2WarmerdammGround"
MATERIAL = "M_WS2WarmerdammGround"


def run():
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source = project / "Art" / "Textures" / "Arena" / "Warmerdamm" / f"{TEXTURE}.png"
    if not source.is_file():
        raise FileNotFoundError(source)

    task = unreal.AssetImportTask()
    task.filename = source.as_posix()
    task.destination_path = FOLDER
    task.destination_name = TEXTURE
    task.automated = True
    task.replace_existing = True
    task.save = False
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_tools.import_asset_tasks([task])

    assets = unreal.EditorAssetLibrary
    texture = assets.load_asset(f"{FOLDER}/{TEXTURE}")
    if not isinstance(texture, unreal.Texture2D):
        raise RuntimeError("Warmer Damm map must import as Texture2D")
    if (texture.blueprint_get_size_x(), texture.blueprint_get_size_y()) != (2048, 1024):
        raise RuntimeError("Warmer Damm map has unexpected dimensions")
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    texture.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)

    material_path = f"{FOLDER}/{MATERIAL}"
    material = assets.load_asset(material_path) if assets.does_asset_exist(material_path) else None
    if material is None:
        material = asset_tools.create_asset(MATERIAL, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if not isinstance(material, unreal.Material):
        raise RuntimeError("Missing Warmer Damm ground material")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    lib = unreal.MaterialEditingLibrary
    lib.delete_all_material_expressions(material)
    world = lib.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -780, 35)
    uv = lib.create_material_expression(material, unreal.MaterialExpressionCustom, -500, 35)
    uv.set_editor_property("description", "Warmer Damm arena coordinates")
    uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    coordinates = unreal.CustomInput()
    coordinates.set_editor_property("input_name", "World")
    uv.set_editor_property("inputs", [coordinates])
    uv.set_editor_property("code", "return World.xy / float2(1950.0, 1450.0) + 0.5;")
    sample = lib.create_material_expression(material, unreal.MaterialExpressionTextureSample, -235, 35)
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    connected = (
        lib.connect_material_expressions(world, "", uv, "World"),
        lib.connect_material_expressions(uv, "", sample, "UVs"),
        lib.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
    )
    if not all(connected):
        raise RuntimeError(f"Ground material connections failed {connected}")
    lib.recompile_material(material)
    if not assets.save_loaded_asset(texture) or not assets.save_loaded_asset(material):
        raise RuntimeError("Could not save the Warmer Damm ground assets")
    unreal.log("WS2_WARMERDAMM_GROUND_OK texture=2048x1024 material=unlit")


if __name__ == "__main__":
    run()
