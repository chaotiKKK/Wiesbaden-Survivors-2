"""List material parameters that the dance stage can drive."""

import unreal


PATHS = [
    "/Game/Art/Invasion/Meshy/Sylvia/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/Jasmin/Material_0",
    "/Game/Art/Invasion/Meshy/Ulrike/Material_0",
    "/InterchangeAssets/Materials/FBXLegacyPhongSurfaceMaterial",
]


def main():
    for path in PATHS:
        asset = unreal.load_asset(path)
        if not asset:
            unreal.log(f"WS2 DANCE PARAM missing {path}")
            continue
        unreal.log(f"WS2 DANCE PARAM {path} class={asset.get_class().get_name()}")
        for prop in ("blend_mode", "shading_model", "two_sided", "material_domain"):
            try:
                unreal.log(f"WS2 DANCE PARAM   {prop}={asset.get_editor_property(prop)}")
            except Exception as exc:
                unreal.log(f"WS2 DANCE PARAM   {prop}=<{exc}>")
        try:
            scalars = unreal.MaterialEditingLibrary.get_scalar_parameter_names(asset)
            vectors = unreal.MaterialEditingLibrary.get_vector_parameter_names(asset)
            textures = unreal.MaterialEditingLibrary.get_texture_parameter_names(asset)
            unreal.log(f"WS2 DANCE PARAM   scalars={list(scalars)}")
            unreal.log(f"WS2 DANCE PARAM   vectors={list(vectors)}")
            unreal.log(f"WS2 DANCE PARAM   textures={list(textures)}")
        except Exception as exc:
            unreal.log(f"WS2 DANCE PARAM   params=<{exc}>")
        try:
            expressions = unreal.MaterialEditingLibrary.get_material_expressions(asset)
            names = [expression.get_class().get_name() for expression in expressions]
            unreal.log(f"WS2 DANCE PARAM   nodes={names}")
        except Exception as exc:
            unreal.log(f"WS2 DANCE PARAM   nodes=<{exc}>")


if __name__ == "__main__":
    main()
