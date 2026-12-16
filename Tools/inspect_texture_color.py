import unreal
for path in [
    "/Game/Art/Invasion/Meshy/marleen/T_Base",
    "/Game/Art/Invasion/Meshy/Sylvia/T_Base",
    "/Game/Art/Invasion/Meshy/Sebastian/T_Base",
    "/Game/Art/Invasion/Meshy/Jasmin/Material_0",
    "/Game/Art/Invasion/Meshy/Ulrike/Material_0",
]:
    asset = unreal.load_asset(path)
    if isinstance(asset, unreal.MaterialInstance):
        tex = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(asset, "DiffuseColorMap")
        unreal.log(f"WS2 TEXCOLOR {path} diffuse={tex.get_path_name() if tex else 'none'}")
    elif isinstance(asset, unreal.Texture2D):
        unreal.log(f"WS2 TEXCOLOR {path} size={asset.blueprint_get_size_x()}x{asset.blueprint_get_size_y()} srgb={asset.get_editor_property('srgb')}")
