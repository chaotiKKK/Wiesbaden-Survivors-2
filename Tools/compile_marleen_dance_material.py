"""Compile the unlit Marleen dance material and save its shader map."""

import unreal


PATH = "/Game/Art/Invasion/Meshy/marleen/M_CharacterPBR_Dance"


def main():
    material = unreal.load_asset(PATH)
    if not material:
        unreal.log_error(f"WS2 MARLEEN COMPILE missing {PATH}")
        unreal.SystemLibrary.quit_editor()
        return
    unreal.log(
        f"WS2 MARLEEN COMPILE start shading={material.get_editor_property('shading_model')}"
    )
    unreal.MaterialEditingLibrary.recompile_material(material)
    saved = unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False)
    unreal.log(f"WS2 MARLEEN COMPILE saved={saved} path={PATH}")
    unreal.SystemLibrary.quit_editor()


if __name__ == "__main__":
    main()
