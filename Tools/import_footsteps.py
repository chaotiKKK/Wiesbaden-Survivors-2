"""Import the four prepared CC0 player-footstep WAV files into the game."""

import os
from pathlib import Path

import unreal

NAMES = ("footstep00", "footstep02", "footstep06", "footstep09")
DESTINATION = "/Game/Art/Audio/Footsteps"


def main():
    source_dir = Path(os.environ["WS2_FOOTSTEPS_WAV_DIR"])
    tasks = []
    for name in NAMES:
        source = source_dir / f"{name}.wav"
        if not source.is_file():
            raise FileNotFoundError(source)
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = DESTINATION
        task.automated = True
        task.replace_existing = False
        task.save = False
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for name, task in zip(NAMES, tasks):
        path = f"{DESTINATION}/{name}.{name}"
        if list(task.imported_object_paths) != [path]:
            raise RuntimeError(f"Unreal did not import {path}: {list(task.imported_object_paths)}")
        wave = unreal.load_asset(path)
        if not isinstance(wave, unreal.SoundWave) or wave.get_editor_property("num_channels") != 1:
            raise RuntimeError(f"Expected a mono SoundWave: {path}")
        wave.set_editor_property("looping", False)
        wave.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
        wave.set_editor_property("compression_quality", 80)
        if not unreal.EditorAssetLibrary.save_loaded_asset(wave, only_if_is_dirty=False):
            raise RuntimeError(f"Unreal did not save {path}")
        unreal.log(f"WS2_FOOTSTEP_IMPORTED path={path} seconds={wave.get_editor_property('duration'):.3f}")


if __name__ == "__main__":
    main()
