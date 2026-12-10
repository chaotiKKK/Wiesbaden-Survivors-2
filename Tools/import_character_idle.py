"""Replace the static human Idle takes with a one-frame walk-pose idle.

The delivered stand GLBs have no animation keys. A one-frame walk pose was
baked into the committed `Art/Export/Invasion/Meshy/<Name>_Idle_v3.fbx`; this
script imports that take against the already imported skeleton, so mesh,
materials and LODs stay untouched.
"""
import os

import unreal

PROJECT = os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
STAGING = os.path.join(PROJECT, "Art", "Export", "Invasion", "Meshy")
ROOT = "/Game/Art/Invasion/Meshy"


def set_property(obj, name, value):
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as error:  # noqa: BLE001
        unreal.log(f"[WS2 idle import] option {name}={value!r} unavailable: {error}")
        return False


for name in ("Jasmin", "Ulrike"):
    mesh = unreal.EditorAssetLibrary.load_asset(f"{ROOT}/{name}/SK_{name}.SK_{name}")
    if not mesh:
        unreal.log(f"[WS2 idle import] FAILED {name}: mesh missing")
        continue
    skeleton = mesh.get_editor_property("skeleton")
    ui = unreal.FbxImportUI()
    set_property(ui, "import_mesh", False)
    set_property(ui, "import_as_skeletal", True)
    set_property(ui, "import_animations", True)
    set_property(ui, "import_materials", False)
    set_property(ui, "import_textures", False)
    set_property(ui, "mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    set_property(ui, "skeleton", skeleton)
    anim = ui.anim_sequence_import_data
    set_property(anim, "import_uniform_scale", 0.01)
    set_property(anim, "animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    set_property(anim, "import_bone_tracks", True)
    set_property(anim, "remove_redundant_keys", False)
    task = unreal.AssetImportTask()
    task.filename = os.path.join(STAGING, f"{name}_Idle_v3.fbx")
    task.destination_path = f"{ROOT}/{name}"
    task.destination_name = f"SK_{name}_Idle"
    task.automated = True
    task.save = True
    task.replace_existing = True
    task.options = ui
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = [str(path).split(".")[0] for path in task.imported_object_paths]
    clips = [path for path in imported
             if unreal.EditorAssetLibrary.load_asset(path).get_class().get_name() == "AnimSequence"]
    if not clips:
        unreal.log(f"[WS2 idle import] FAILED {name}: no AnimSequence in {imported}")
        continue
    target = f"{ROOT}/{name}/SK_{name}_Idle"
    if clips[0] != target:
        unreal.EditorAssetLibrary.rename_asset(clips[0], target)
    clip = unreal.EditorAssetLibrary.load_asset(target)
    unreal.log(f"[WS2 idle import] {name}: {target} length={clip.get_play_length():.4f}")
    unreal.EditorAssetLibrary.save_loaded_asset(clip)
