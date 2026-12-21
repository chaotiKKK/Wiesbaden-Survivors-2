"""Unit tests for the Android download shrinkage plan."""

from __future__ import annotations

import importlib.util
import json
import sys
import tempfile
import types
import unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import android_download_plan as plan  # noqa: E402


class AndroidDownloadPlanTest(unittest.TestCase):
    def test_plan_caps_every_meshy_map_and_fused_texture(self) -> None:
        full = plan.build_plan()
        self.assertEqual(full["counts"], {
            "textures": 31,
            "meshy_bases": 9,
            "meshy_normals": 7,
            "fused_textures": 15,
            "music": 3,
        })
        bases = [item for item in full["textures"] if item["kind"] == "meshy_base"]
        normals = [item for item in full["textures"] if item["kind"] == "meshy_normal"]
        fused = [item for item in full["textures"] if item["kind"] == "fused_texture"]
        self.assertEqual(len(bases), 9)
        self.assertEqual(len(normals), 7)
        self.assertEqual(len(fused), 15)
        self.assertTrue(all(item["max_texture_size"] == 1024 for item in bases))
        self.assertFalse(any(item["require_normal_map"] for item in bases))
        self.assertTrue(all(item["max_texture_size"] == 1024 for item in normals))
        self.assertTrue(all(item["require_normal_map"] for item in normals))
        self.assertTrue(all(item["max_texture_size"] == 1024 for item in fused))
        self.assertFalse(any(item["require_normal_map"] for item in fused))
        self.assertEqual(len({item["asset_path"] for item in full["textures"]}), 31)

    def test_plan_names_only_existing_tracked_assets(self) -> None:
        full = plan.build_plan()
        project = TOOLS.parent
        for item in full["textures"]:
            relative = item["asset_path"].replace("/Game/", "Content/") + ".uasset"
            self.assertTrue((project / relative).is_file(), relative)
        for item in full["music"]:
            relative = item["asset_path"].replace("/Game/", "Content/") + ".uasset"
            self.assertTrue((project / relative).is_file(), relative)
            self.assertEqual(item["compression_quality"], 40)
            self.assertGreater(item["compression_quality"], 0)
            self.assertLess(item["compression_quality"], 80)

    def test_plan_paths_match_the_import_scripts(self) -> None:
        invasion = (TOOLS / "import_invasion.py").read_text(encoding="utf-8")
        music = (TOOLS / "import_user_music.py").read_text(encoding="utf-8")
        self.assertIn('DEST = "/Game/Art/Invasion"', invasion)
        self.assertIn('DESTINATION = "/Game/Art/Audio/Music"', music)
        for track in plan.MUSIC_TRACKS:
            self.assertIn('"%s"' % track, music)
        for weapon in plan.FUSED_WEAPONS:
            self.assertIn(weapon, (TOOLS / "optimize_fused_weapons.py").read_text(encoding="utf-8"))

    def test_second_optimizer_run_changes_nothing(self) -> None:
        """A second optimizer run saves nothing and preserves every file mtime."""

        class FakeAsset:
            def __init__(self, path, asset_path, properties):
                self.file_path = Path(path)
                self.path = asset_path
                self.properties = dict(properties)

            def get_editor_property(self, name):
                return self.properties[name]

            def set_editor_property(self, name, value):
                self.properties[name] = value

        class FakeTexture2D(FakeAsset):
            pass

        class FakeSoundWave(FakeAsset):
            pass

        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            assets = {}
            files = {}
            built_plan = plan.build_plan()
            for index, target in enumerate(built_plan["textures"]):
                file_path = root / ("texture_%02d.uasset" % index)
                file_path.write_text("texture", encoding="utf-8")
                properties = {
                    "compression_settings": ("TC_NORMALMAP" if target["require_normal_map"]
                                             else "TC_DEFAULT"),
                    "max_texture_size": 0,
                }
                assets[target["asset_path"]] = FakeTexture2D(
                    file_path, target["asset_path"], properties)
                files[target["asset_path"]] = file_path
            for index, target in enumerate(built_plan["music"]):
                file_path = root / ("music_%02d.uasset" % index)
                file_path.write_text("music", encoding="utf-8")
                properties = {
                    "sound_asset_compression_type":
                        "<SoundAssetCompressionType.PROJECT_DEFINED: 5>",
                    "compression_quality": 80,
                }
                assets[target["asset_path"]] = FakeSoundWave(
                    file_path, target["asset_path"], properties)
                files[target["asset_path"]] = file_path

            saved = []

            class FakeEditorAssetLibrary:
                @staticmethod
                def load_asset(path):
                    return assets.get(path)

                @staticmethod
                def save_loaded_asset(asset, only_if_is_dirty=False):
                    asset.file_path.write_text("saved", encoding="utf-8")
                    saved.append(asset.path)
                    return True

            fake_unreal = types.SimpleNamespace(
                Texture2D=FakeTexture2D,
                SoundWave=FakeSoundWave,
                EditorAssetLibrary=FakeEditorAssetLibrary,
                TextureCompressionSettings=types.SimpleNamespace(TC_NORMALMAP="TC_NORMALMAP"),
                log=lambda message: None,
            )
            spec = importlib.util.spec_from_file_location(
                "optimize_android_download_under_test",
                TOOLS / "optimize_android_download.py",
            )
            optimizer = importlib.util.module_from_spec(spec)
            with mock.patch.dict(sys.modules, {"unreal": fake_unreal}):
                spec.loader.exec_module(optimizer)

            first_report = root / "first.json"
            optimizer.REPORT = str(first_report)
            optimizer.main()
            first = json.loads(first_report.read_text(encoding="utf-8"))
            self.assertEqual(first["summary"], {
                "textures": 31, "music": 3, "changed": 34, "failed": 0})
            self.assertEqual(len(saved), 34)
            self.assertTrue(all(item["saved"] for item in first["textures"]))
            self.assertTrue(all(item["saved"] for item in first["music"]))
            for target in built_plan["textures"]:
                self.assertEqual(assets[target["asset_path"]].properties["max_texture_size"],
                                 target["max_texture_size"])
            for target in built_plan["music"]:
                self.assertEqual(assets[target["asset_path"]].properties["compression_quality"],
                                 target["compression_quality"])

            mtimes = {path: path.stat().st_mtime_ns for path in files.values()}
            saved.clear()
            second_report = root / "second.json"
            optimizer.REPORT = str(second_report)
            optimizer.main()
            second = json.loads(second_report.read_text(encoding="utf-8"))
            self.assertEqual(second["summary"], {
                "textures": 31, "music": 3, "changed": 0, "failed": 0})
            self.assertEqual(saved, [])
            self.assertTrue(all(not item["saved"] for item in second["textures"] + second["music"]))
            self.assertEqual(mtimes, {path: path.stat().st_mtime_ns for path in files.values()})


if __name__ == "__main__":
    unittest.main()
