import unreal
path = "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR_Dance"
mat = unreal.load_asset(path)
if not mat:
    unreal.log("WS2 MARLEEN DANCE missing")
else:
    unreal.log(f"WS2 MARLEEN DANCE class={mat.get_class().get_name()}")
    for prop in [unreal.MaterialProperty.MP_BASE_COLOR, unreal.MaterialProperty.MP_EMISSIVE_COLOR, unreal.MaterialProperty.MP_ROUGHNESS]:
        node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, prop)
        unreal.log(f"WS2 MARLEEN DANCE prop={prop} node={node.get_name() if node else 'none'} class={node.get_class().get_name() if node else 'none'}")
    for expr in unreal.MaterialEditingLibrary.get_material_expressions(mat):
        n = expr.get_class().get_name()
        extra = ""
        if n == "MaterialExpressionConstant":
            extra = f" r={expr.get_editor_property('r')}"
        if n == "MaterialExpressionTextureSample":
            t = expr.get_editor_property('texture')
            extra = f" tex={t.get_path_name() if t else 'none'}"
        unreal.log(f"WS2 MARLEEN DANCE node={expr.get_name()} class={n}{extra}")
