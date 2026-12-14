"""Optimize the five fused-weapon meshes for Android.

Runs inside UnrealEditor-Cmd with -ExecutePythonScript=<script>.
Set WS2_FUSED_OPT_REPORT to a fresh absolute JSON path outside the repository.
"""
import json
import os
import sys

import unreal

try:
    SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
except NameError:
    SCRIPT_DIR = os.path.join(os.path.abspath(unreal.Paths.project_dir()), "Tools")
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

MESHES = [
    "ThermoschockDarts",
    "Glutpfeile",
    "Frostpfeile",
    "Gewitterstrahl",
    "Eisschrot",
]
BASE = "/Game/Art/Weapons/Fused"
REPORT = os.environ.get("WS2_FUSED_OPT_REPORT", "C:/Users/HP/AppData/Local/Temp/fused_opt_report.json")


def log(message):
    unreal.log("[WS2 fused opt] " + str(message))


def main():
    subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    report = {"meshes": {}, "textures": [], "failed": []}

    for name in MESHES:
        mesh_path = BASE + "/" + name + "/model"
        mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
        if not isinstance(mesh, unreal.StaticMesh):
            report["failed"].append(name + ": mesh not found at " + mesh_path)
            log("MISSING " + mesh_path)
            continue

        # Generate LOD1 (50%) and LOD2 (25%).
        options = unreal.StaticMeshReductionOptions()
        r1 = unreal.StaticMeshReductionSettings()
        r1.percent_triangles = 0.5
        r1.screen_size = 0.5
        r2 = unreal.StaticMeshReductionSettings()
        r2.percent_triangles = 0.25
        r2.screen_size = 0.25
        options.reduction_settings = [r1, r2]
        try:
            lod_count = subsystem.set_lods(mesh, options)
            log(name + ": SetLods -> " + str(lod_count) + " LODs")
        except Exception as error:  # noqa: BLE001
            report["failed"].append(name + ": SetLods failed: " + str(error))
            log("FAIL SetLods " + name + ": " + str(error))
            lod_count = mesh.get_num_lods()

        # Add simple box collision.
        try:
            added = subsystem.add_simple_collisions(mesh, unreal.ScriptingCollisionShapeType.BOX)
            log(name + ": AddSimpleCollisions(box) -> " + str(added))
        except Exception as error:  # noqa: BLE001
            report["failed"].append(name + ": AddSimpleCollisions failed: " + str(error))
            log("FAIL collision " + name + ": " + str(error))

        # Set collision complexity to use simple as complex.
        try:
            subsystem.set_collision_complexity(mesh, unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
            log(name + ": collision complexity set to CTF_UseSimpleAsComplex")
        except Exception as error:  # noqa: BLE001
            report["failed"].append(name + ": set_collision_complexity failed: " + str(error))
            log("FAIL collision complexity " + name + ": " + str(error))

        unreal.EditorAssetLibrary.save_loaded_asset(mesh)

        # Collect metrics.
        tris = []
        for level in range(mesh.get_num_lods()):
            try:
                tris.append(mesh.get_num_triangles(level))
            except Exception:  # noqa: BLE001
                tris.append(0)
        try:
            coll_count = subsystem.get_simple_collision_count(mesh)
        except Exception:  # noqa: BLE001
            coll_count = -1
        report["meshes"][name] = {
            "path": mesh_path,
            "lodCount": mesh.get_num_lods(),
            "tris": tris,
            "simpleCollisionCount": coll_count,
        }

        # Optimize textures.
        tex_dir = BASE + "/" + name + "/model/Textures"
        assets = unreal.EditorAssetLibrary.list_assets(tex_dir, recursive=False)
        if assets:
            for tex_name in assets:
                try:
                    tex = unreal.EditorAssetLibrary.load_asset(tex_name)
                    if isinstance(tex, unreal.Texture2D):
                        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
                        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
                        unreal.EditorAssetLibrary.save_loaded_asset(tex)
                        report["textures"].append({"path": tex_name})
                        log("  texture ok: " + tex_name)
                except Exception as error:  # noqa: BLE001
                    report["failed"].append("texture " + tex_name + ": " + str(error))
                    log("  FAIL texture " + tex_name + ": " + str(error))

    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)
    log("done: " + str(len(report["meshes"])) + " meshes, " + str(len(report["textures"])) + " textures, "
        + str(len(report["failed"])) + " failed -> " + REPORT)


if __name__ == "__main__":
    main()
