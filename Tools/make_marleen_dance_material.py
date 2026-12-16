"""Create a brightened dance-stage copy of Marleen's character material.

The source material stays untouched. The copy adds a fraction of the base
texture to EmissiveColor, so the dark outfit stays readable under the title
and arena stage lights.
"""

import unreal


SOURCE = "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR"
DESTINATION = "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR_Dance"
DEST_FOLDER = "/Game/Art/Invasion/Meshy/marleen"
DEST_NAME = "M_CharacterPBR_Dance"


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(DESTINATION):
        unreal.log(f"WS2 MARLEEN DANCE MATERIAL exists {DESTINATION}")
        return
    if not unreal.EditorAssetLibrary.duplicate_asset(SOURCE, DESTINATION):
        raise RuntimeError(f"Could not duplicate {SOURCE}")
    material = unreal.load_asset(DESTINATION)
    if not material:
        raise RuntimeError(f"Could not load {DESTINATION}")
    texture_node = None
    for expression in unreal.MaterialEditingLibrary.get_material_expressions(material):
        if expression.get_class().get_name() == "MaterialExpressionTextureSample":
            texture_node = expression
            break
    if not texture_node:
        raise RuntimeError("No TextureSample node in the copied material")
    multiply = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionMultiply, -420, 220)
    amount = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionConstant, -420, 400)
    amount.set_editor_property("r", 0.45)
    unreal.MaterialEditingLibrary.connect_material_expressions(texture_node, "RGB", multiply, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(amount, "", multiply, "B")
    unreal.MaterialEditingLibrary.connect_material_property(
        multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    # Let the editor compile on first load; the commandlet has no renderer.
    if not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {DESTINATION}")
    unreal.log(f"WS2 MARLEEN DANCE MATERIAL created {DESTINATION}")


if __name__ == "__main__":
    main()
