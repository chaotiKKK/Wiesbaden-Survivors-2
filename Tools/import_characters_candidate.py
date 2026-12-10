"""Import the delivered character candidates into the WS2 content tree.

Run inside the editor:
  UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -run=pythonscript ^
    -script="Tools/import_characters_candidate.py"

The source files are the reviewed outputs of the character-fix and Henry-rig
jobs. They are combined to one FBX per character in the repository Meshy
folder so the mesh, skeleton and all clips arrive in one import and share one
skeleton:

  Art/Export/Invasion/Meshy/Jasmin_Candidate_v2.fbx  (Idle, Walk, Run)
  Art/Export/Invasion/Meshy/Ulrike_Candidate_v2.fbx (Idle, Walk, Run)
  Art/Export/Invasion/Meshy/Henry_Candidate_v2.fbx  (Idle, Walk, Run,
                                                      Growl, Lunge)

The scale decision is 1.700 m for the adults. `BuildHeroRig` keeps the existing
world targets (Jasmin 126, Ulrike 120) so the imported mesh does not change the
collision radius (34 uu), camera framing (about 25 m above the plane) or the
door clearances. Henry is normalised to 58.6 cm at the same time. The source
1.800 m copies remain outside this repository as untracked alternates; they are
not imported because the repaired neck/foot pass is the 1.700 m set.

The import stores the real body mesh (not the Meshy helper sphere) at a 0.01
uniform scale, then generates three LOD levels from LOD0. The stand takes have
no animation keys; `Tools/import_character_idle.py` replaces the two human Idle
assets with the committed walk-baked one-frame takes before runtime.
"""
import json
import os

import unreal

PROJECT = os.path.abspath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
STAGING = os.path.join(PROJECT, "Art", "Export", "Invasion", "Meshy")
REPORT = os.path.join(unreal.Paths.project_saved_dir(), "WS2", "character_import.json")
ROOT = "/Game/Art/Invasion/Meshy"

CHARACTERS = [
    {
        "name": "Jasmin",
        "source": os.path.join(STAGING, "Jasmin_Candidate_v2.fbx"),
        "destination": f"{ROOT}/Jasmin",
        "clips": {"idle": "Idle", "walk": "Walk", "run": "Run"},
        "height_cm": 170.0,
        "runtime_height_cm": 126.0,
    },
    {
        "name": "Ulrike",
        "source": os.path.join(STAGING, "Ulrike_Candidate_v2.fbx"),
        "destination": f"{ROOT}/Ulrike",
        "clips": {"idle": "Idle", "walk": "Walk", "run": "Run"},
        "height_cm": 170.0,
        "runtime_height_cm": 120.0,
    },
    {
        "name": "Henry",
        "source": os.path.join(STAGING, "Henry_Candidate_v2.fbx"),
        "destination": f"{ROOT}/Henry",
        "clips": {"idle": "Idle", "walk": "Walk", "run": "Run", "growl": "Growl", "lunge": "Lunge"},
        "height_cm": 58.6,
        "runtime_height_cm": 58.6,
    },
]

report = {"staging": STAGING, "characters": [], "failed": []}


def log(message):
    unreal.log(f"[WS2 character import] {message}")


def set_property(obj, name, value):
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as error:  # noqa: BLE001 - not every engine build exposes every FBX option
        log(f"option {name}={value!r} unavailable: {error}")
        return False


def options():
    ui = unreal.FbxImportUI()
    set_property(ui, "import_mesh", True)
    set_property(ui, "import_as_skeletal", True)
    set_property(ui, "import_animations", True)
    set_property(ui, "import_materials", True)
    set_property(ui, "import_textures", True)
    set_property(ui, "import_rigid_mesh", False)
    set_property(ui, "mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    mesh = ui.skeletal_mesh_import_data
    # The delivered FBX files carry a centimeter armature at 100x. Import at
    # 0.01 so the stored asset itself is 1.70 m / 58.6 cm, independent of the
    # runtime normalisation in BuildHeroRig and AWS2Henry::LoadSkeletalRig.
    set_property(mesh, "import_uniform_scale", 0.01)
    set_property(mesh, "import_morph_targets", False)
    set_property(mesh, "update_skeleton_reference_pose", False)
    set_property(mesh, "use_t0_as_ref_pose", False)
    anim = ui.anim_sequence_import_data
    set_property(anim, "animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    set_property(anim, "import_bone_tracks", True)
    set_property(anim, "remove_redundant_keys", False)
    return ui


def asset_class(path):
    obj = unreal.EditorAssetLibrary.load_asset(path)
    return obj, obj.get_class().get_name() if obj else ""


def rename_to(path, target):
    if path.split(".")[0] == target:
        return target
    if unreal.EditorAssetLibrary.rename_asset(path.split(".")[0], target):
        log(f"renamed {path} -> {target}")
        return target
    log(f"RENAME FAILED {path} -> {target}")
    return path.split(".")[0]


def import_character(entry):
    name = entry["name"]
    record = {"name": name, "source": entry["source"], "destination": entry["destination"],
              "clips": {}, "mesh": None, "skeleton": None, "bones": 0,
              "height_cm": entry["height_cm"], "runtime_height_cm": entry["runtime_height_cm"]}
    if not os.path.isfile(entry["source"]):
        report["failed"].append(f"{name}: source missing: {entry['source']}")
        log(f"FAILED {name}: source missing")
        return

    task = unreal.AssetImportTask()
    task.filename = entry["source"]
    task.destination_path = entry["destination"]
    task.destination_name = f"SK_{name}"
    task.automated = True
    task.save = True
    task.replace_existing = True
    task.options = options()
    if unreal.EditorAssetLibrary.does_directory_exist(entry["destination"]):
        if unreal.EditorAssetLibrary.delete_directory(entry["destination"]):
            log(f"{name}: cleaned previous import folder")
        else:
            log(f"{name}: WARNING could not clean previous import folder")
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = [str(path).split(".")[0] for path in task.imported_object_paths]
    record["imported"] = imported
    log(f"{name}: imported {len(imported)} objects from {entry['source']}")
    for path in imported:
        obj, cls = asset_class(path)
        log(f"{name}: {path} class={cls}")

    meshes = [path for path in imported if asset_class(path)[1] in ("SkeletalMesh", "SkeletalMeshAsset")]
    if not meshes:
        report["failed"].append(f"{name}: no skeletal mesh in import")
        report["characters"].append(record)
        return
    # The clean staging file has one real skinned mesh. If an importer still
    # emits a helper copy, prefer the mesh that is not the _001 placeholder.
    preferred = [path for path in meshes if path.endswith(f"/WS2_{name}_Mesh")]
    if preferred:
        meshes = preferred
    chosen_mesh = meshes[0]
    for extra in [path for path in meshes if path != chosen_mesh]:
        log(f"{name}: removing extra mesh {extra}")
        unreal.EditorAssetLibrary.delete_asset(extra)
    mesh_path = rename_to(chosen_mesh, f"{entry['destination']}/SK_{name}")
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    record["mesh"] = mesh_path
    if mesh:
        try:
            skeleton = mesh.get_editor_property("skeleton")
        except Exception as error:  # noqa: BLE001 - keep the import report even if a getter changed
            log(f"{name}: skeleton getter failed: {error}")
            skeleton = None
        record["skeleton"] = skeleton.get_path_name() if skeleton else None
        try:
            tree = skeleton.get_editor_property("bone_tree") if skeleton else None
            record["bones"] = len(tree) if tree is not None else 0
        except Exception as error:  # noqa: BLE001
            log(f"{name}: bone count failed: {error}")
            record["bones"] = 0
        try:
            subsystem = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
            if subsystem.regenerate_lod(mesh, 3, False, False):
                record["lods"] = [subsystem.get_num_verts(mesh, index) for index in range(0, 3)]
                log(f"{name}: generated LODs {record['lods']}")
        except Exception as error:  # noqa: BLE001
            log(f"{name}: LOD generation failed: {error}")
        try:
            bounds = mesh.get_imported_bounds()
            record["bounds"] = {
                "box_extent": [round(bounds.box_extent.x, 3), round(bounds.box_extent.y, 3), round(bounds.box_extent.z, 3)],
                "origin": [round(bounds.origin.x, 3), round(bounds.origin.y, 3), round(bounds.origin.z, 3)],
            }
        except Exception as error:  # noqa: BLE001
            log(f"{name}: bounds getter failed: {error}")
            record["bounds"] = None
        log(f"{name}: mesh={mesh_path} skeleton={record['skeleton']} bones={record['bones']} bounds={record['bounds']}")

    for key, take in entry["clips"].items():
        candidates = [path for path in imported if asset_class(path)[1] in ("AnimSequence", "AnimSequenceBase")]
        chosen = None
        for path in candidates:
            short = path.rsplit("/", 1)[-1].lower()
            if take.lower() in short:
                chosen = path
                break
        if chosen is None:
            # The FBX importer may name the takes SK_<Name>_<take> or only
            # <take>; fall back to the take name one by one.
            for path in imported:
                if path.rsplit("/", 1)[-1].lower() == take.lower():
                    chosen = path
                    break
        if chosen is None:
            log(f"{name}: MISSING clip {take}; imported={imported}")
            report["failed"].append(f"{name}: missing clip {take}")
            continue
        target = f"{entry['destination']}/SK_{name}_{key.capitalize()}"
        final = rename_to(chosen, target)
        seq = unreal.EditorAssetLibrary.load_asset(final)
        try:
            length = seq.get_play_length() if seq else 0.0
        except Exception as error:  # noqa: BLE001
            log(f"{name}: length getter failed for {final}: {error}")
            length = 0.0
        record["clips"][key] = {"asset": final, "length": round(float(length), 4)}
        log(f"{name}: clip {key} -> {final} length={length}")
    report["characters"].append(record)


def main():
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    for entry in CHARACTERS:
        try:
            import_character(entry)
        except Exception as error:  # noqa: BLE001 - write the real importer failure
            report["failed"].append(f"{entry['name']}: {error}")
            log(f"FAILED {entry['name']}: {error}")
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
    for entry in CHARACTERS:
        unreal.EditorAssetLibrary.save_directory(entry["destination"], only_if_is_dirty=False)
    log(f"done: {len(report['characters'])} characters, {len(report['failed'])} failures -> {REPORT}")
    if report["failed"]:
        log("FAILURES: " + " | ".join(report["failed"]))


main()
