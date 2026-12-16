"""Print the material and animation facts the title dance stage depends on."""

import unreal


MATERIALS = [
    "/Game/Art/Invasion/M_TitleAlphaCapture",
    "/Game/Art/Invasion/Meshy/Sylvia/M_CharacterPBR",
    "/Game/Art/Invasion/Meshy/Jasmin/Material_0",
    "/Game/Art/Invasion/Meshy/Ulrike/Material_0",
]
ANIMS = [
    "/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin_Idle",
    "/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin_Walk",
    "/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin_Run",
    "/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike_Idle",
    "/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike_Walk",
    "/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike_Run",
    "/Game/Art/Invasion/Meshy/Sylvia/SK_Sylvia_Anim",
    "/Game/Art/Invasion/Meshy/Sebastian/SK_Sebastian_Anim",
    "/Game/Art/Invasion/Meshy/marleen/SK_marleen_Anim",
]
MESHES = [
    "/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin",
    "/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike",
    "/Game/Art/Invasion/Meshy/Sylvia/SK_Sylvia",
    "/Game/Art/Invasion/Meshy/Sebastian/SK_Sebastian",
    "/Game/Art/Invasion/Meshy/marleen/SK_marleen",
]


def describe_material(path):
    asset = unreal.load_asset(path)
    if not asset:
        unreal.log(f"WS2 DANCE INSPECT missing {path}")
        return
    unreal.log(f"WS2 DANCE INSPECT material {path} class={asset.get_class().get_name()}")
    if isinstance(asset, unreal.MaterialInstance):
        parent = asset.get_editor_property("parent")
        unreal.log(f"WS2 DANCE INSPECT   parent={parent.get_path_name() if parent else 'none'}")
        return
    for prop in ("blend_mode", "shading_model", "two_sided", "material_domain", "opacity_mask_clip_value"):
        try:
            unreal.log(f"WS2 DANCE INSPECT   {prop}={asset.get_editor_property(prop)}")
        except Exception as exc:
            unreal.log(f"WS2 DANCE INSPECT   {prop}=<{exc}>")
    try:
        expressions = unreal.MaterialEditingLibrary.get_material_expressions(asset)
        for expression in expressions:
            unreal.log(f"WS2 DANCE INSPECT   node={expression.get_class().get_name()} name={expression.get_name()}")
    except Exception as exc:
        unreal.log(f"WS2 DANCE INSPECT   expressions=<{exc}>")


def describe_anim(path):
    asset = unreal.load_asset(path)
    if not asset:
        unreal.log(f"WS2 DANCE INSPECT missing {path}")
        return
    unreal.log(
        f"WS2 DANCE INSPECT anim {path} class={asset.get_class().get_name()} "
        f"length={asset.get_play_length():.3f}"
    )


def describe_mesh(path):
    asset = unreal.load_asset(path)
    if not asset:
        unreal.log(f"WS2 DANCE INSPECT missing {path}")
        return
    bounds = asset.get_bounds()
    materials = []
    for slot in asset.get_editor_property("materials"):
        material = slot.material_interface
        materials.append(material.get_path_name() if material else "none")
    unreal.log(
        f"WS2 DANCE INSPECT mesh {path} extent={bounds.box_extent} origin={bounds.origin} "
        f"materials={materials}"
    )


def main():
    for path in MATERIALS:
        describe_material(path)
    for path in ANIMS:
        describe_anim(path)
    for path in MESHES:
        describe_mesh(path)


if __name__ == "__main__":
    main()
