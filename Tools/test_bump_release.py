"""Tests for Tools/bump_release.py.

Run with: python -B -m unittest Tools.test_bump_release
"""

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import bump_release  # noqa: E402

GAME_INI = (
    "[/Script/EngineSettings.GeneralProjectSettings]\r\n"
    "ProjectVersion=1.1.71\r\n"
    "ProjectDisplayedTitle=Wiesbaden Survivors 2\r\n"
    "\r\n"
    "[WS2.ReleaseNotes]\r\n"
    "Tag=v1.1.71\r\n"
)
ANDROID_INI = (
    "[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\r\n"
    "VersionDisplayName=1.1.71\r\n"
    "StoreVersion=88\r\n"
)
ANDROID_CHECK = (
    '"""Android ARM64 acceptance check for the published 1.1.71 APK.\n\n'
    "More text.\n"
    '"""\n\n'
    'DEFAULT_VERSION = "1.1.71"\n'
    'DEFAULT_VERSION_CODE = "88"\n'
)
ANDROID_CHECK_TEST = (
    'INSTALLED = """Packages:\n'
    "  Package [de.wiesbadensurvivors.ws2] (abc):\n"
    "    versionCode=88 minSdk=26 targetSdk=36\n"
    "    versionName=1.1.71\n"
    '"""\n\n'
    'class ParseTests(unittest.TestCase):\n'
    "    def test_parse(self):\n"
    '        self.assertEqual(info["version_name"], "1.1.71")\n'
    '        self.assertEqual(info["version_code"], "88")\n'
    '        self.assertIn("does not match expected 1.1.71 (88)", out)\n'
    '        self.assertEqual(report["installed"]["version_code"], "88")\n\n'
    'BADGING = "versionCode=\'88\' versionName=\'1.1.71\'"\n'
    'OTHER_BADGING = "versionCode=\'88\' versionName=\'1.1.71\'"\n'
    'BATTERY = "temperature: 305\\nlevel: 88\\n"\n'
)
WHATS_NEW = (
    "namespace\n{\n"
    "\tconstexpr FVersionNotes Notes[] = {\n"
    '\t\t{ TEXT("1.1.71"), { TEXT("line one"), TEXT("line two"), '
    'TEXT("line three"), TEXT("line four") } },\n'
    '\t\t{ TEXT("1.1.70"), { TEXT("old"), TEXT("old"), TEXT("old"), TEXT("old") } },\n'
    "\t};\n}\n"
)
PLAN = (
    "# Plan: Folgeaufgaben für das nächste Release\n\n"
    "Stand: 26. Dezember 2026, nach Release 1.1.71.\n\n"
    "- Die Android-Datei (APK) von Release 1.1.71 auf das Telefon installieren.\n"
    "- Prüfen, dass der Titel `Version 1.1.71` zeigt.\n"
)


def make_fixture(root: Path) -> None:
    files = {
        "Config/DefaultGame.ini": GAME_INI,
        "Config/Android/AndroidEngine.ini": ANDROID_INI,
        "Tools/check_android_arm64_device.py": ANDROID_CHECK,
        "Tools/test_check_android_arm64_device.py": ANDROID_CHECK_TEST,
        "Source/WS2Gameplay/Private/WS2WhatsNew.cpp": WHATS_NEW,
        "Docs/Plan-Naechstes-Release.md": PLAN,
    }
    for relative, text in files.items():
        path = root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write(text)


def read(root: Path, relative: str) -> str:
    with open(root / relative, "r", encoding="utf-8", newline="") as handle:
        return handle.read()


class BumpReleaseTests(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        make_fixture(self.root)

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def test_bump_updates_version_store_code_and_plan(self) -> None:
        result = bump_release.bump(self.root, "1.1.72")
        self.assertEqual(result["old_version"], "1.1.71")
        self.assertEqual(result["old_store_code"], "88")
        self.assertEqual(result["version"], "1.1.72")
        self.assertEqual(result["store_code"], "89")

        game = read(self.root, "Config/DefaultGame.ini")
        self.assertIn("ProjectVersion=1.1.72\r\n", game)
        self.assertIn("Tag=v1.1.72\r\n", game)
        self.assertNotIn("1.1.71", game)

        android = read(self.root, "Config/Android/AndroidEngine.ini")
        self.assertIn("VersionDisplayName=1.1.72\r\n", android)
        self.assertIn("StoreVersion=89\r\n", android)
        self.assertNotIn("1.1.71", android)

        check = read(self.root, "Tools/check_android_arm64_device.py")
        self.assertIn("published 1.1.72 APK", check)
        self.assertIn('DEFAULT_VERSION = "1.1.72"\n', check)
        self.assertIn('DEFAULT_VERSION_CODE = "89"\n', check)
        self.assertNotIn("1.1.71", check)

        test_text = read(self.root, "Tools/test_check_android_arm64_device.py")
        self.assertNotIn("1.1.71", test_text)
        self.assertIn("versionCode=89 minSdk=26", test_text)
        self.assertEqual(test_text.count("versionCode='89'"), 2)
        self.assertEqual(test_text.count('version_code"], "89")'), 2)
        self.assertIn("does not match expected 1.1.72 (89)", test_text)
        self.assertIn("expected 1.1.72 (89)", test_text)
        self.assertIn("versionCode=89 minSdk=26", test_text)
        self.assertIn("level: 88", test_text)
        self.assertIn("temperature: 305", test_text)

        plan = read(self.root, "Docs/Plan-Naechstes-Release.md")
        self.assertNotIn("1.1.71", plan)
        self.assertIn("nach Release 1.1.72", plan)
        self.assertIn("`Version 1.1.72`", plan)

        with self.assertRaises(bump_release.BumpError):
            bump_release.check_sync(self.root)

    def test_check_passes_after_whats_new_entry_is_added(self) -> None:
        bump_release.bump(self.root, "1.1.72")
        notes_path = self.root / "Source/WS2Gameplay/Private/WS2WhatsNew.cpp"
        notes = read(self.root, "Source/WS2Gameplay/Private/WS2WhatsNew.cpp")
        notes = notes.replace('TEXT("1.1.71")', 'TEXT("1.1.72")', 1)
        with open(notes_path, "w", encoding="utf-8", newline="") as handle:
            handle.write(notes)
        state = bump_release.check_sync(self.root)
        self.assertEqual(state["version"], "1.1.72")
        self.assertEqual(state["store_code"], "89")

    def test_check_detects_mismatched_android_display_name(self) -> None:
        state = bump_release.check_sync(self.root)
        self.assertEqual(state["version"], "1.1.71")
        android_path = self.root / "Config/Android/AndroidEngine.ini"
        android = read(self.root, "Config/Android/AndroidEngine.ini")
        android = android.replace("VersionDisplayName=1.1.71", "VersionDisplayName=1.1.70")
        with open(android_path, "w", encoding="utf-8", newline="") as handle:
            handle.write(android)
        with self.assertRaises(bump_release.BumpError):
            bump_release.check_sync(self.root)

    def test_bump_rejects_bad_versions_and_store_codes(self) -> None:
        before = read(self.root, "Config/DefaultGame.ini")
        for version in ("1.1.71", "1.1.70", "1.2", "1.1.72.1", "next"):
            with self.assertRaises(bump_release.BumpError):
                bump_release.bump(self.root, version)
        with self.assertRaises(bump_release.BumpError):
            bump_release.bump(self.root, "1.1.72", store_version="88")
        with self.assertRaises(bump_release.BumpError):
            bump_release.bump(self.root, "1.1.72", store_version="abc")
        self.assertEqual(read(self.root, "Config/DefaultGame.ini"), before)
        self.assertEqual(read(self.root, "Tools/test_check_android_arm64_device.py"),
                         ANDROID_CHECK_TEST)

    def test_bump_accepts_explicit_higher_store_version(self) -> None:
        result = bump_release.bump(self.root, "1.2.0", store_version="95")
        self.assertEqual(result["store_code"], "95")
        self.assertIn('DEFAULT_VERSION_CODE = "95"\n',
                      read(self.root, "Tools/check_android_arm64_device.py"))
        self.assertIn("StoreVersion=95\r\n", read(self.root, "Config/Android/AndroidEngine.ini"))


if __name__ == "__main__":
    unittest.main()
