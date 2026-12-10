"""Import the authored WS2 intro, menu loops and short interface cues.

The WAV files supply the content, TRACKS supplies the layout.  The asset
names match /Game/Art/Audio/Menu, so an import replaces the existing assets
in place.  That is destructive, therefore the script stops unless
WS2_MENU_AUDIO_CONFIRM=1 is set.

Environment variables:
    WS2_MENU_AUDIO_WAV_DIR  folder that holds <name>.wav (required)
    WS2_MENU_AUDIO_CONFIRM  "1" allows replacing existing assets
    WS2_MENU_AUDIO_EXTRAS   "1" also imports EXTRA_TRACKS
"""

import os
from pathlib import Path

import unreal


TRACKS = (
    ("Intro_Studiologo", False, 2),
    ("Hauptmenue_Abend_ueber_Wiesbaden", True, 2),
    ("Shop_Durchatmen", True, 2),
    ("Pause_Echo_ueber_dem_Damm", True, 2),
    ("UI_Auswahl", False, 1),
    ("UI_Bestaetigen", False, 1),
    ("UI_Zurueck", False, 1),
    ("UI_Nicht_verfuegbar", False, 1),
    ("UI_Shop_Kauf", False, 1),
    ("UI_Belohnung", False, 1),
)
# Optional extras and alternates.  These are not referenced by the current
# source; import them only after the code side picks them up.
EXTRA_TRACKS = (
    ("UI_Auswahl_02", False, 1),
    ("UI_Auswahl_03", False, 1),
    ("UI_Bestaetigen_02", False, 1),
    ("UI_Bestaetigen_03", False, 1),
    ("WS2_PickupMaterial", False, 1),
    ("WS2_WaveStart", False, 1),
    ("WS2_LevelUp", False, 1),
)
DESTINATION = "/Game/Art/Audio/Menu"


def import_tracks(source_dir, tracks):
    tasks = []
    for name, _, _ in tracks:
        source = source_dir / f"{name}.wav"
        if not source.is_file():
            raise FileNotFoundError(source)
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = DESTINATION
        task.automated = True
        task.replace_existing = True
        task.save = False
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for (name, loop, channels), task in zip(tracks, tasks):
        path = f"{DESTINATION}/{name}.{name}"
        if list(task.imported_object_paths) != [path]:
            raise RuntimeError(f"Unreal did not import {path}: {list(task.imported_object_paths)}")
        wave = unreal.load_asset(path)
        if not isinstance(wave, unreal.SoundWave) or wave.get_editor_property("num_channels") != channels:
            raise RuntimeError(f"Unexpected SoundWave format: {path}")
        wave.set_editor_property("looping", loop)
        wave.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
        wave.set_editor_property("compression_quality", 80)
        if not unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False):
            raise RuntimeError(f"Unreal did not save {path}")
        duration = wave.get_editor_property("duration")
        unreal.log(f"WS2_MENU_AUDIO_IMPORTED path={path} seconds={duration:.3f} channels={channels} loop={loop}")


def main():
    if os.environ.get("WS2_MENU_AUDIO_CONFIRM") != "1":
        raise RuntimeError("Set WS2_MENU_AUDIO_CONFIRM=1 to replace the existing menu audio")
    source_dir = Path(os.environ["WS2_MENU_AUDIO_WAV_DIR"])
    import_tracks(source_dir, TRACKS)
    if os.environ.get("WS2_MENU_AUDIO_EXTRAS") == "1":
        import_tracks(source_dir, EXTRA_TRACKS)


if __name__ == "__main__":
    main()
