"""Import the optional dance-mode loop into /Game/Art/Audio/Music."""

from pathlib import Path

import unreal


NAME = "WS2_DanceMode"
DESTINATION = "/Game/Art/Audio/Music"


def main():
    source = Path(unreal.Paths.project_content_dir()) / "Data" / "Music" / f"{NAME}.wav"
    if not source.is_file():
        raise FileNotFoundError(source)

    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = DESTINATION
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    path = f"{DESTINATION}/{NAME}.{NAME}"
    if list(task.imported_object_paths) != [path]:
        raise RuntimeError(f"Unreal did not import {path}: {list(task.imported_object_paths)}")
    sound = unreal.load_asset(path)
    if not isinstance(sound, unreal.SoundWave) or sound.get_editor_property("num_channels") != 2:
        raise RuntimeError(f"Expected a stereo SoundWave: {path}")
    sound.set_editor_property("looping", True)
    sound.set_editor_property("loading_behavior", unreal.SoundWaveLoadingBehavior.PRIME_ON_LOAD)
    sound.set_editor_property("compression_quality", 80)
    if not unreal.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError(f"Unreal did not save {path}")
    unreal.log(f"WS2_DANCE_MUSIC_IMPORTED path={path} seconds={sound.get_editor_property('duration'):.3f}")


if __name__ == "__main__":
    main()
