"""Apply the Android download size plan to the tracked Unreal assets.

Runs inside UnrealEditor-Cmd with -ExecutePythonScript=<script>:

    UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -unattended -nop4
        -nosplash -NoLiveCoding -ExecutePythonScript="Tools/optimize_android_download.py"

Set ``WS2_ANDROID_OPT_REPORT`` to a JSON report path (default: temp folder).
The script caps texture build sizes and lowers BINKA quality, saves only
assets whose property actually changed, writes a before/after report, and
raises when an asset is missing or a property has the wrong type.  A repeated
run leaves unchanged assets and their file modification times untouched.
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

import android_download_plan as plan  # noqa: E402

REPORT = os.environ.get(
    "WS2_ANDROID_OPT_REPORT",
    "C:/Users/HP/AppData/Local/Temp/android_opt_report.json",
)


def log(message):
    unreal.log("[WS2 android opt] " + str(message))


def save_asset(asset, label):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Unreal did not save %s" % label)


def optimize_texture(target, report):
    path = target["asset_path"]
    entry = {
        "kind": target["kind"],
        "asset_path": path,
        "target_max_texture_size": target["max_texture_size"],
        "changed": False,
    }
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(asset, unreal.Texture2D):
        report["failed"].append("%s: not a Texture2D" % path)
        report["textures"].append(entry)
        return
    compression = asset.get_editor_property("compression_settings")
    entry["compression_settings"] = str(compression)
    if target["require_normal_map"] and compression != unreal.TextureCompressionSettings.TC_NORMALMAP:
        report["failed"].append("%s: expected TC_NORMALMAP, found %s" % (path, compression))
        report["textures"].append(entry)
        return
    current = asset.get_editor_property("max_texture_size")
    entry["before_max_texture_size"] = current
    desired = target["max_texture_size"]
    entry["saved"] = False
    if current != desired:
        asset.set_editor_property("max_texture_size", desired)
        entry["changed"] = True
        entry["after_max_texture_size"] = asset.get_editor_property("max_texture_size")
        if entry["after_max_texture_size"] != desired:
            report["failed"].append("%s: max_texture_size is %s, expected %s"
                                    % (path, entry["after_max_texture_size"], desired))
            report["textures"].append(entry)
            return
        try:
            save_asset(asset, path)
            entry["saved"] = True
        except Exception as error:  # noqa: BLE001
            report["failed"].append("%s: save failed: %s" % (path, error))
            report["textures"].append(entry)
            return
    else:
        entry["after_max_texture_size"] = current
    report["textures"].append(entry)
    log("texture %s max_texture_size %s -> %s (%s, saved=%s)"
        % (path, current, entry["after_max_texture_size"], compression, entry["saved"]))


def optimize_music(target, report):
    path = target["asset_path"]
    entry = {
        "kind": target["kind"],
        "asset_path": path,
        "target_compression_quality": target["compression_quality"],
        "changed": False,
    }
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not isinstance(asset, unreal.SoundWave):
        report["failed"].append("%s: not a SoundWave" % path)
        report["music"].append(entry)
        return
    compression_type = asset.get_editor_property("sound_asset_compression_type")
    entry["compression_type"] = str(compression_type)
    # ProjectDefined resolves to the project's platform codec, which the cook
    # logs name as BINKA (quality 80 before this plan).  Both spellings are
    # valid; PCM/ADPCM/Opus would not use the BINKA quality slider.
    type_name = entry["compression_type"].lower()
    if "bink" not in type_name and "project_defined" not in type_name:
        report["failed"].append("%s: expected BINKA or ProjectDefined compression, found %s"
                                % (path, entry["compression_type"]))
        report["music"].append(entry)
        return
    current = asset.get_editor_property("compression_quality")
    entry["before_compression_quality"] = current
    desired = target["compression_quality"]
    entry["saved"] = False
    if current != desired:
        asset.set_editor_property("compression_quality", desired)
        entry["changed"] = True
        entry["after_compression_quality"] = asset.get_editor_property("compression_quality")
        if entry["after_compression_quality"] != desired:
            report["failed"].append("%s: compression_quality is %s, expected %s"
                                    % (path, entry["after_compression_quality"], desired))
            report["music"].append(entry)
            return
        try:
            save_asset(asset, path)
            entry["saved"] = True
        except Exception as error:  # noqa: BLE001
            report["failed"].append("%s: save failed: %s" % (path, error))
            report["music"].append(entry)
            return
    else:
        entry["after_compression_quality"] = current
    report["music"].append(entry)
    log("music %s quality %s -> %s (%s, saved=%s)"
        % (path, current, entry["after_compression_quality"],
           entry["compression_type"], entry["saved"]))


def main():
    active_plan = plan.build_plan()
    report = {
        "plan": active_plan,
        "textures": [],
        "music": [],
        "failed": [],
    }
    for target in active_plan["textures"]:
        optimize_texture(target, report)
    for target in active_plan["music"]:
        optimize_music(target, report)

    report["summary"] = {
        "textures": len(report["textures"]),
        "music": len(report["music"]),
        "changed": sum(1 for item in report["textures"] + report["music"] if item["changed"]),
        "failed": len(report["failed"]),
    }
    report_dir = os.path.dirname(REPORT)
    if report_dir:
        os.makedirs(report_dir, exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2, sort_keys=True)
        handle.write("\n")
    summary = report["summary"]
    log("WS2_ANDROID_OPT_DONE textures=%d music=%d changed=%d failed=%d report=%s"
        % (summary["textures"], summary["music"], summary["changed"],
           summary["failed"], REPORT))
    if report["failed"]:
        raise RuntimeError("Android download optimization failed: %s" % "; ".join(report["failed"]))
    if summary["textures"] != active_plan["counts"]["textures"] or summary["music"] != active_plan["counts"]["music"]:
        raise RuntimeError("Android download optimization did not visit every planned asset: %s" % summary)


if __name__ == "__main__":
    main()
