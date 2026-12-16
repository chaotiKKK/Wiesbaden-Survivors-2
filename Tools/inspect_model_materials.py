"""Report diffuse textures and graph inputs for the dance character materials."""

import unreal


PATHS = [
    "/Game/Art/Invasion/Meshy/Sylvia/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/Sebastian/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/scharfschuetze/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/Leonidas/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR_Dance",
    "/Game/Art/Invasion/Meshy/Jasmin/Material_0",
    "/Game/Art/Invasion/Meshy/Ulrike/Material_0",
]


def main():
    for path in PATHS:
        mat = unreal.load_asset(path)
        if not mat:
            unreal.log(f"WS2 MODELMAT missing {path}")
            continue
        unreal.log(f"WS2 MODELMAT {path} class={mat.get_class().get_name()}")
        for prop in ("DiffuseColorMap", "BaseColorMap", "BaseMap", "EmissiveColorMap"):
            try:
                tex = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mat, prop)
                if tex:
                    unreal.log(f"WS2 MODELMAT   {prop}={tex.get_path_name()}")
            except Exception as exc:
                unreal.log(f"WS2 MODELMAT   {prop}=<{exc}>")
        if isinstance(mat, unreal.Material):
            for prop_name in ("MP_BASE_COLOR", "MP_EMISSIVE_COLOR"):
                prop = getattr(unreal.MaterialProperty, prop_name)
                node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, prop)
                if node:
                    info = f"WS2 MODELMAT   {prop_name}<-{node.get_class().get_name()} {node.get_name()}"
                    if isinstance(node, unreal.MaterialExpressionTextureSample):
                        tex = node.get_editor_property("texture")
                        info += f" tex={tex.get_path_name() if tex else 'none'}"
                    unreal.log(info)
        else:
            for prop in ("DiffuseColorMap", "DiffuseColor", "EmissiveColor"):
                try:
                    if prop == "DiffuseColorMap":
                        continue
                    val = unreal.MaterialEditingLibrary.get_material_instance_vector_parameter_value(mat, prop)
                    unreal.log(f"WS2 MODELMAT   {prop}={val}")
                except Exception as exc:
                    unreal.log(f"WS2 MODELMAT   {prop}=<{exc}>")
    unreal.SystemLibrary.quit_editor()


if __name__ == "__main__":
    main()
