"""Create the soft, instanced dust material for the boss collapse."""

import unreal


FOLDER = "/Game/Art/FX"
NAME = "M_WS2BossCollapseDust"
PATH = f"{FOLDER}/{NAME}"
assets = unreal.EditorAssetLibrary
material = assets.load_asset(PATH) if assets.does_asset_exist(PATH) else None
if material is None:
    assets.make_directory(FOLDER)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew(),
    )
    if not material:
        raise RuntimeError(f"Could not create {PATH}")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    library = unreal.MaterialEditingLibrary
    create = library.create_material_expression
    uv = create(material, unreal.MaterialExpressionTextureCoordinate, -680, -180)
    opacity = create(material, unreal.MaterialExpressionScalarParameter, -690, 30)
    opacity.set_editor_property("parameter_name", "Opacity")
    opacity.set_editor_property("default_value", 0.30)
    tint = create(material, unreal.MaterialExpressionVectorParameter, -270, -275)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(0.39, 0.31, 0.23, 1.0))

    mask = create(material, unreal.MaterialExpressionCustom, -400, -110)
    mask.set_editor_property("description", "Soft rolling dust cross-section")
    mask.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    inputs = []
    for name in ("UV", "Opacity"):
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    mask.set_editor_property("inputs", inputs)
    mask.set_editor_property("code", """
        float2 p = UV * 2.0 - 1.0;
        float wobble = sin(p.x*7.0 + sin(p.y*6.0)) * cos(p.y*6.0 + p.x);
        float detail = sin(p.x*15.0 - p.y*7.0) * sin(p.y*14.0 + p.x*5.0);
        float envelope = 1.0 - smoothstep(0.16, 0.92, length(p) + wobble * 0.12);
        return envelope * (0.73 + wobble * 0.14 + detail * 0.08) * saturate(Opacity);
    """)
    connections = (
        library.connect_material_expressions(uv, "", mask, "UV"),
        library.connect_material_expressions(opacity, "", mask, "Opacity"),
        library.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY),
        library.connect_material_property(tint, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
    )
    if not all(connections):
        raise RuntimeError(f"Could not connect all nodes for {PATH}")
    library.recompile_material(material)
    if not assets.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {PATH}")

library = unreal.MaterialEditingLibrary
if (
    material.get_editor_property("blend_mode") != unreal.BlendMode.BLEND_TRANSLUCENT
    or "Tint" not in set(map(str, library.get_vector_parameter_names(material)))
    or "Opacity" not in set(map(str, library.get_scalar_parameter_names(material)))
):
    raise RuntimeError(f"Unexpected dust material graph at {PATH}")
unreal.log(f"WS2 BOSS DUST ASSET OK {PATH}")
