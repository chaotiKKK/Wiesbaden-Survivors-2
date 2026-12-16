"""Print the marleen material graph in enough detail to brighten it."""

import unreal


def main():
    path = "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR"
    mat = unreal.load_asset(path)
    if not mat:
        unreal.log("WS2 MARLEEN missing")
        return
    unreal.log(f"WS2 MARLEEN material {path} blend={mat.get_editor_property('blend_mode')} shading={mat.get_editor_property('shading_model')}")
    props = [
        unreal.MaterialProperty.MP_BASE_COLOR,
        unreal.MaterialProperty.MP_EMISSIVE_COLOR,
        unreal.MaterialProperty.MP_METALLIC,
        unreal.MaterialProperty.MP_SPECULAR,
        unreal.MaterialProperty.MP_ROUGHNESS,
        unreal.MaterialProperty.MP_OPACITY,
    ]
    for prop in props:
        node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, prop)
        unreal.log(f"WS2 MARLEEN prop={prop} node={node.get_name() if node else 'none'} class={node.get_class().get_name() if node else 'none'}")
    for expr in unreal.MaterialEditingLibrary.get_material_expressions(mat):
        name = expr.get_class().get_name()
        if name == "MaterialExpressionTextureSample":
            tex = expr.get_editor_property("texture")
            unreal.log(f"WS2 MARLEEN node={expr.get_name()} texture={tex.get_path_name() if tex else 'none'}")
        elif name in ("MaterialExpressionConstant", "MaterialExpressionConstant3Vector"):
            try:
                r = expr.get_editor_property("r")
            except Exception:
                r = None
            try:
                c = expr.get_editor_property("constant")
                c = (c.r, c.g, c.b)
            except Exception:
                c = None
            unreal.log(f"WS2 MARLEEN node={expr.get_name()} r={r} constant={c}")
        else:
            unreal.log(f"WS2 MARLEEN node={expr.get_name()} class={name}")


if __name__ == "__main__":
    main()
