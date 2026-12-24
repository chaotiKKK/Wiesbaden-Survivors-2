"""Unit tests for the Android download size report and budget gate."""

from __future__ import annotations

import io
import json
import re
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import check_download_size as size_check  # noqa: E402


def make_apk(path: Path, obb_payload: bytes, lib_uncompressed: int = 0) -> None:
    obb = io.BytesIO()
    with zipfile.ZipFile(obb, "w", compression=zipfile.ZIP_STORED) as cooked:
        cooked.writestr("WiesbadenSurvivors2/Content/Paks/WiesbadenSurvivors2-Android_ETC2.ucas",
                        b"\0" * len(obb_payload))
        cooked.writestr("Engine/Content/SlateDebug/Fonts/LastResort.ttf", b"x" * 1000)
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_STORED) as bundle:
        bundle.writestr("assets/main.obb.png", obb.getvalue())
        bundle.writestr("lib/arm64-v8a/libUnreal.so", b"\0" * max(1, lib_uncompressed))
        bundle.writestr("classes.dex", b"d" * 200)
        bundle.writestr("resources.arsc", b"r" * 100)
        bundle.writestr("res/drawable/logo.png", b"p" * 50)


class DownloadSizeTest(unittest.TestCase):
    def test_budget_thresholds_are_strict(self) -> None:
        self.assertEqual(size_check.evaluate(100, budget=350, warn=335), "ok")
        self.assertEqual(size_check.evaluate(335, budget=350, warn=335), "warn")
        self.assertEqual(size_check.evaluate(350, budget=350, warn=335), "warn")
        self.assertEqual(size_check.evaluate(351, budget=350, warn=335), "fail")

    def test_container_groups_name_the_parts_of_the_download(self) -> None:
        self.assertEqual(size_check.container_group("assets/main.obb.png"), "embedded_game_data")
        self.assertEqual(size_check.container_group("lib/arm64-v8a/libUnreal.so"), "unreal_library")
        self.assertEqual(size_check.container_group("lib/arm64-v8a/libswappy.so"), "other_native_libs")
        self.assertEqual(size_check.container_group("classes14.dex"), "dex")
        self.assertEqual(size_check.container_group("classes.dex"), "dex")
        self.assertEqual(size_check.container_group("resources.arsc"), "resources")
        self.assertEqual(size_check.container_group("res/drawable/logo.png"), "resources")
        self.assertEqual(size_check.container_group("META-INF/MANIFEST.MF"), "other")

    def test_breakdown_splits_outer_apk_and_embedded_game_data(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            apk = Path(folder) / "fake.apk"
            make_apk(apk, b"\0" * 5000, lib_uncompressed=3000)
            breakdown = size_check.apk_breakdown(apk)
        self.assertEqual(breakdown["parts"]["embedded_game_data"]["compressed"],
                         breakdown["obb_bytes"])
        self.assertEqual(breakdown["parts"]["unreal_library"]["compressed"], 3000)
        self.assertEqual(breakdown["parts"]["dex"]["compressed"], 200)
        names = [item["name"] for item in breakdown["inner"]]
        self.assertTrue(any(name.endswith("WiesbadenSurvivors2-Android_ETC2.ucas") for name in names))
        self.assertGreater(breakdown["obb_bytes"], 5000)

    def test_listing_parser_and_grouping(self) -> None:
        text = (
            'LogIoStore: Display: "../../../WiesbadenSurvivors2/Content/Art/Audio/Music/'
            'SW_WS2Title_SteelAndNerve.ubulk" offset: 0, size: 9000000 bytes, '
            'hash: abcd, compression: None.\n'
            'LogIoStore: Display: "../../../WiesbadenSurvivors2/Content/Art/Invasion/Meshy/'
            'Sylvia/T_Normal.ubulk" offset: 9000000, size: 5600000 bytes, '
            'hash: abcd, compression: Oodle.\n'
            'LogIoStore: Display: "<ShaderCode>" offset: 0, size: 1000 bytes, '
            'hash: abcd, compression: None.\n'
            'LogIoStore: Display: "../../../Engine/Content/Fonts/Roboto.ttf" offset: 0, '
            'size: 2000 bytes, hash: abcd, compression: Oodle.\n'
        )
        entries = size_check.parse_content_listing(text)
        self.assertEqual(len(entries), 4)
        groups = size_check.group_content(entries)
        self.assertEqual(groups["Art/Audio/Music"], {"bytes": 9_000_000, "stored": 9_000_000})
        self.assertEqual(groups["Art/Invasion/Meshy"], {"bytes": 5_600_000, "stored": 0})
        self.assertEqual(groups["shader_code"]["bytes"], 1000)
        self.assertEqual(groups["Engine/Content/Fonts"]["bytes"], 2000)

    def test_resolution_and_budget_verdict(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            dist = Path(folder)
            android = dist / "Android-9.9.9"
            android.mkdir()
            apk = dist / "WiesbadenSurvivors2-9.9.9-Android-arm64.apk"
            make_apk(apk, b"\0" * 2000)
            receipt = {"version": "9.9.9", "abi": "arm64-v8a", "bytes": apk.stat().st_size,
                       "texture_format": "ETC2", "sha256": "0" * 64}
            (android / "android-package.json").write_text(json.dumps(receipt), encoding="utf-8")
            resolved, loaded = size_check.resolve_apk(dist, "9.9.9")
            self.assertEqual(resolved, apk)
            self.assertEqual(loaded["version"], "9.9.9")
            self.assertEqual(size_check.main(["--dist", str(dist), "--version", "9.9.9",
                                              "--skip-content"]), 0)
            over = size_check.main(["--dist", str(dist), "--version", "9.9.9", "--skip-content",
                                    "--max-apk-mb", "0.001"])
            self.assertEqual(over, 1)

    def test_packaged_apk_is_read_from_the_android_output_directory(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            dist = Path(folder) / "Dist"
            android = Path(folder) / "WS2-Android-9.9.9"
            dist.mkdir()
            android.mkdir()
            apk = android / "WiesbadenSurvivors2-Android-arm64.apk"
            make_apk(apk, b"\0" * 2000)
            receipt = {"version": "9.9.9", "abi": "arm64-v8a", "bytes": apk.stat().st_size,
                       "texture_format": "ETC2", "sha256": "0" * 64}
            (android / "android-package.json").write_text(json.dumps(receipt), encoding="utf-8")
            resolved, loaded = size_check.resolve_apk(dist, "9.9.9", android)
            self.assertEqual(resolved, apk)
            self.assertEqual(loaded["version"], "9.9.9")
            self.assertEqual(size_check.main(["--dist", str(dist), "--version", "9.9.9",
                                              "--android-dir", str(android), "--skip-content"]), 0)
            with self.assertRaises(SystemExit) as missing:
                size_check.resolve_apk(dist, "1.0.0", android)
            self.assertIn("names version 9.9.9", str(missing.exception))

    def test_android_dir_wins_over_a_published_apk_of_the_same_version(self) -> None:
        with tempfile.TemporaryDirectory() as folder:
            dist = Path(folder) / "Dist"
            dist.mkdir()
            published = dist / "WiesbadenSurvivors2-9.9.9-Android-arm64.apk"
            make_apk(published, b"\0" * 2000)
            local = Path(folder) / "WS2-Android-9.9.9-local"
            local.mkdir()
            apk = local / "WiesbadenSurvivors2-Android-arm64.apk"
            make_apk(apk, b"\0" * 1000)
            receipt = {"version": "9.9.9", "abi": "arm64-v8a", "bytes": apk.stat().st_size,
                       "texture_format": "ETC2", "sha256": "0" * 64}
            (local / "android-package.json").write_text(json.dumps(receipt), encoding="utf-8")
            resolved, loaded = size_check.resolve_apk(dist, "9.9.9", local)
            self.assertEqual(resolved, apk)
            self.assertEqual(loaded["bytes"], apk.stat().st_size)
            self.assertNotEqual(published.stat().st_size, apk.stat().st_size)

    def test_published_apk_has_a_budget_entry(self) -> None:
        self.assertGreater(size_check.APK_WARN_BYTES, 0)
        self.assertGreater(size_check.APK_BUDGET_BYTES, size_check.APK_WARN_BYTES)

    def test_budget_locks_in_the_rank5_size(self) -> None:
        self.assertGreater(size_check.APK_BUDGET_BYTES, 262_033_727)
        self.assertGreater(size_check.APK_WARN_BYTES, 262_033_727)
        self.assertLessEqual(size_check.APK_BUDGET_BYTES, 290_000_000)
        self.assertEqual(size_check.evaluate(262_033_727), "ok")
        self.assertEqual(size_check.evaluate(300_000_000), "fail")

    def test_android_device_profile_caps_textures_only_for_android(self) -> None:
        path = size_check.ROOT / "Config/DefaultDeviceProfiles.ini"
        text = path.read_text(encoding="utf-8-sig")
        match = re.search(r"^\[Android DeviceProfile\]\s*$(.*?)(?=^\[|\Z)", text, re.MULTILINE | re.DOTALL)
        self.assertIsNotNone(match, "Config/DefaultDeviceProfiles.ini has no [Android DeviceProfile] section")
        entries = re.findall(
            r"MaxLODSize=(\d+).*?\)\s*$",
            match.group(1),
            re.MULTILINE,
        )
        groups = re.findall(r"Group=([A-Za-z0-9_]+)", match.group(1))
        self.assertEqual(len(entries), 20)
        self.assertTrue(all(int(size) <= 1024 for size in entries), entries)
        for required in ("TEXTUREGROUP_World", "TEXTUREGROUP_WorldNormalMap", "TEXTUREGROUP_Character",
                         "TEXTUREGROUP_Weapon", "TEXTUREGROUP_Effects"):
            self.assertIn(required, groups)
        for untouched in ("TEXTUREGROUP_UI", "TEXTUREGROUP_Pixels2D", "TEXTUREGROUP_8BitData",
                          "TEXTUREGROUP_16BitData", "TEXTUREGROUP_Bokeh"):
            self.assertNotIn(untouched, groups)
        self.assertNotIn("[Windows DeviceProfile]", text)
        self.assertNotIn("[GlobalDefaults DeviceProfile]", text)

    def test_published_releases_keep_their_historical_budget(self) -> None:
        for version in ("1.1.48", "1.1.52", "1.1.53", "1.1.54"):
            legacy_budget, legacy_warn = size_check.budget_for_version(version)
            self.assertEqual((legacy_budget, legacy_warn), (350_000_000, 335_000_000))
        legacy_budget, legacy_warn = size_check.budget_for_version("1.1.54")
        self.assertEqual(size_check.evaluate(323_310_655, legacy_budget, legacy_warn), "ok")
        local = size_check.budget_for_version("1.1.54", local_build=True)
        self.assertEqual(local, (size_check.APK_BUDGET_BYTES, size_check.APK_WARN_BYTES))
        newer = size_check.budget_for_version("1.1.55")
        self.assertEqual(newer, (size_check.APK_BUDGET_BYTES, size_check.APK_WARN_BYTES))
        self.assertIsNone(size_check._version_key("not-a-version"))
        self.assertEqual(size_check.budget_for_version("not-a-version"),
                         (size_check.APK_BUDGET_BYTES, size_check.APK_WARN_BYTES))


if __name__ == "__main__":
    unittest.main()
