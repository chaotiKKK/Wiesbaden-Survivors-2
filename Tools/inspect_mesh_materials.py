"""Report material slots and slot textures for the uploaded dance characters."""

import unreal


MESHES = [
    "/Game/Art/Invasion/Meshy/Sylvia/SK_Sylvia",
    "/Game/Art/Invasion/Meshy/Sebastian/SK_Sebastian",
    "/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin",
    "/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike",
    "/Game/Art/Invasion/Meshy/marleen/SK_marleen",
    "/Game/Art/Invasion/Meshy/scharfschuetze/SK_scharfschuetze",
]


def main():
    for path in MESHES:
        mesh = unreal.load_asset(path)
        if not mesh:
            unreal.log(f"WS2 MESHMAT missing {path}")
            continue
        mats = mesh.get_editor_property("materials")
        unreal.log(f"WS2 MESHMAT {path} slots={len(mats)}")
        for i, slot in enumerate(mats):
            mat = slot.get_editor_property("material_interface")
            unreal.log(
                f"WS2 MESHMAT   slot={i} name={slot.get_editor_property('material_slot_name')} "
                f"mat={mat.get_path_name() if mat else 'none'} class={mat.get_class().get_name() if mat else 'none'}"
            )
            if isinstance(mat, unreal.MaterialInstanceConstant):
                for prop in ("DiffuseColorMap", "BaseColorMap", "EmissiveColorMap"):
                    try:
                        tex = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mat, prop)
                        if tex:
                            unreal.log(f"WS2 MESHMAT     {prop}={tex.get_path_name()}")
                    except Exception:
                        pass
            elif isinstance(mat, unreal.Material):
                for prop_name in ("MP_BASE_COLOR", "MP_EMISSIVE_COLOR"):
                    try:
                        node = unreal.MaterialEditingLibrary.get_material_property_input_node(
                            mat, getattr(unreal.MaterialProperty, prop_name))
                        if node and isinstance(node, unreal.MaterialExpressionTextureSample):
                            tex = node.get_editor_property("texture")
                            unreal.log(f"WS2 MESHMAT     {prop_name} tex={tex.get_path_name() if tex else 'none'}")
                    except Exception:
                        pass
    unreal.SystemLibrary.quit_editor()


if __name__ == "__main__":
    main()
