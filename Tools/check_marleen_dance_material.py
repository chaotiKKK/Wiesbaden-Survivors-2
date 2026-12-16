import unreal
mat = unreal.load_asset("/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR_Dance")
unreal.log(f"WS2 MARLEEN CHECK shading={mat.get_editor_property('shading_model')} blend={mat.get_editor_property('blend_mode')}")
for expr in unreal.MaterialEditingLibrary.get_material_expressions(mat):
    n = expr.get_class().get_name()
    if n == "MaterialExpressionConstant":
        unreal.log(f"WS2 MARLEEN CHECK const {expr.get_name()}={expr.get_editor_property('r')}")
node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
unreal.log(f"WS2 MARLEEN CHECK emissive={node.get_name() if node else 'none'} class={node.get_class().get_name() if node else 'none'}")
