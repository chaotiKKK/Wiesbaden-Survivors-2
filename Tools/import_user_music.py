"""Import the three normalized stereo WAVs from WS2_MUSIC_WAV_DIR."""

import os
from pathlib import Path

import unreal


TRACKS = (
    "SW_WS2Title_SteelAndNerve",
    "SW_WS2Arena_LaserLikeTieFighter",
    "SW_WS2Arena_LaserLikeTieFighterAlt",
)
DESTINATION = "/Game/Art/Audio/Music"


def main():
    source_dir = Path(os.environ["WS2_MUSIC_WAV_DIR"])
    tasks = []
    for name in TRACKS:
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
    for name, task in zip(TRACKS, tasks):
        path = f"{DESTINATION}/{name}.{name}"
        if list(task.imported_object_paths) != [path]:
            raise RuntimeError(f"Unreal did not import {path}: {list(task.imported_object_paths)}")
        sound = unreal.load_asset(path)
        if not isinstance(sound, unreal.SoundWave) or sound.get_editor_property("num_channels") != 2:
            raise RuntimeError(f"Expected a stereo SoundWave: {path}")
        sound.set_editor_property("looping", name == TRACKS[0])
        sound.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
        sound.set_editor_property("compression_quality", 80)
        if not unreal.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
            raise RuntimeError(f"Unreal did not save {path}")
        unreal.log(f"WS2_MUSIC_IMPORTED path={path} seconds={sound.get_editor_property('duration'):.3f}")


if __name__ == "__main__":
    main()
