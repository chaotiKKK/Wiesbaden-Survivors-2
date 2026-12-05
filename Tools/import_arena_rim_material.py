"""Create the shared lit arena-prop material, or verify its saved graph."""

import os

import unreal


FOLDER = "/Game/Art/Arena/Rim"
NAME = "M_WS2ArenaRim"
PACKAGE = f"{FOLDER}/{NAME}"
PROPERTY = unreal.MaterialProperty
EDITOR = unreal.MaterialEditingLibrary
PARAMETERS = (
    (PROPERTY.MP_BASE_COLOR, unreal.MaterialExpressionVectorParameter, "RimColor",
     unreal.LinearColor(0.13, 0.16, 0.17, 1.0)),
    (PROPERTY.MP_ROUGHNESS, unreal.MaterialExpressionScalarParameter, "RimRoughness", 0.72),
    (PROPERTY.MP_METALLIC, unreal.MaterialExpressionScalarParameter, "RimMetallic", 0.0),
    (PROPERTY.MP_EMISSIVE_COLOR, unreal.MaterialExpressionVectorParameter, "RimEmission",
     unreal.LinearColor(0.0, 0.0, 0.0, 1.0)),
)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def verify(material):
    require(isinstance(material, unreal.Material), f"Missing material {PACKAGE}")
    require(material.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_OPAQUE,
            f"{PACKAGE} must be opaque")
    require(material.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
            f"{PACKAGE} must use default lighting")
    for prop, kind, name, _ in PARAMETERS:
        node = EDITOR.get_material_property_input_node(material, prop)
        require(isinstance(node, kind) and str(node.get_editor_property("parameter_name")) == name,
                f"{PACKAGE} has an unexpected input at {name}")


def main():
    assets = unreal.EditorAssetLibrary
    verify_only = os.environ.get("WS2_ARENA_RIM_VERIFY") == "1"
    material = assets.load_asset(PACKAGE) if assets.does_asset_exist(PACKAGE) else None
    if material is None and not verify_only:
        require(not assets.does_asset_exist(PACKAGE), f"Cannot load the existing package {PACKAGE}")
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        require(isinstance(material, unreal.Material), f"Unable to create {PACKAGE}")
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
        for index, (prop, kind, name, value) in enumerate(PARAMETERS):
            node = EDITOR.create_material_expression(material, kind, -350, index * 145)
            node.set_editor_property("parameter_name", name)
            node.set_editor_property("default_value", value)
            require(EDITOR.connect_material_property(node, "", prop), f"Could not wire {name}")
        EDITOR.recompile_material(material)
        verify(material)
        require(assets.save_loaded_asset(material), f"Unable to save {PACKAGE}")
    verify(material)
    unreal.log(f"WS2_ARENA_RIM_MATERIAL_OK verify={int(verify_only)} path={PACKAGE}")


if __name__ == "__main__":
    main()
