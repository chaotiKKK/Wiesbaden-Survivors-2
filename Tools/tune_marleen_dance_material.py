"""Make the Marleen dance material unlit so the dark outfit stays readable."""

import unreal


PATH = "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR_Dance"


def main():
    material = unreal.load_asset(PATH)
    if not material:
        raise RuntimeError(f"Missing {PATH}")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    multiply = None
    for expression in unreal.MaterialEditingLibrary.get_material_expressions(material):
        name = expression.get_class().get_name()
        if name == "MaterialExpressionMultiply":
            multiply = expression
        elif name == "MaterialExpressionConstant" and expression.get_name() == "MaterialExpressionConstant_1":
            expression.set_editor_property("r", 3.0)
    if not multiply:
        raise RuntimeError("No Multiply node")
    unreal.MaterialEditingLibrary.connect_material_property(
        multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {PATH}")
    unreal.log(f"WS2 MARLEEN DANCE MATERIAL tuned unlit {PATH}")


if __name__ == "__main__":
    main()
