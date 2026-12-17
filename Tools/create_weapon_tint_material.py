"""Create the lit held-weapon tint material.

M_WS2Color is unlit and shared by effects, enemies and arena props. Held
weapons need a lit surface so a pale authored colour does not bloom to white
under the arena exposure. This material keeps the same Color parameter and
adds a small emissive lift so the weapon still reads in shadow.
"""

import unreal

PATH = "/Game/Art/M_WS2WeaponTint"
FULL = PATH + ".M_WS2WeaponTint"


def main() -> None:
    if unreal.EditorAssetLibrary.does_asset_exist(PATH):
        material = unreal.EditorAssetLibrary.load_asset(PATH)
        print("WEAPON TINT MATERIAL exists", PATH)
    else:
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset(
            "M_WS2WeaponTint", "/Game/Art", unreal.Material, unreal.MaterialFactoryNew()
        )
        print("WEAPON TINT MATERIAL created", PATH)

    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("two_sided", False)
    # Henry (companion dog) is a skeletal mesh and shares this tint material.
    material.set_editor_property("used_with_skeletal_mesh", True)

    lib = unreal.MaterialEditingLibrary
    lib.delete_all_material_expressions(material)

    color = lib.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -520, -80)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))

    roughness = lib.create_material_expression(material, unreal.MaterialExpressionConstant, -520, 120)
    roughness.set_editor_property("r", 0.55)

    metallic = lib.create_material_expression(material, unreal.MaterialExpressionConstant, -520, 220)
    metallic.set_editor_property("r", 0.0)

    glow = lib.create_material_expression(material, unreal.MaterialExpressionConstant, -520, 320)
    glow.set_editor_property("r", 0.18)

    multiply = lib.create_material_expression(material, unreal.MaterialExpressionMultiply, -260, 320)
    lib.connect_material_expressions(color, "", multiply, "A")
    lib.connect_material_expressions(glow, "", multiply, "B")

    lib.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    lib.connect_material_property(multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    lib.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(PATH)
    print("WEAPON TINT MATERIAL saved", FULL)


if __name__ == "__main__":
    main()
