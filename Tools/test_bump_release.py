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
CHECKLIST = (
    "# Prüfliste\n\n"
    "- **Spielversion laut Titel:** 1.1.71 (Versionscode 88)  "
    "**Titel zeigt Version 1.1.71:** [ ] ja [ ] nein\n"
)


def make_fixture(root: Path) -> None:
    files = {
        "Config/DefaultGame.ini": GAME_INI,
        "Config/Android/AndroidEngine.ini": ANDROID_INI,
        "Tools/check_android_arm64_device.py": ANDROID_CHECK,
        "Source/WS2Gameplay/Private/WS2WhatsNew.cpp": WHATS_NEW,
        "Docs/Plan-Naechstes-Release.md": PLAN,
        "Docs/Pruefliste-Telefon-LAN-Test.md": CHECKLIST,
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

        plan = read(self.root, "Docs/Plan-Naechstes-Release.md")
        self.assertNotIn("1.1.71", plan)
        self.assertIn("nach Release 1.1.72", plan)
        self.assertIn("`Version 1.1.72`", plan)

        checklist = read(self.root, "Docs/Pruefliste-Telefon-LAN-Test.md")
        self.assertNotIn("1.1.71", checklist)
        self.assertIn("1.1.72 (Versionscode 89)", checklist)
        self.assertIn("Titel zeigt Version 1.1.72", checklist)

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

    def test_check_rejects_tag_without_v_prefix(self) -> None:
        game_path = self.root / "Config/DefaultGame.ini"
        game = read(self.root, "Config/DefaultGame.ini")
        game = game.replace("Tag=v1.1.71", "Tag=1.1.71")
        with open(game_path, "w", encoding="utf-8", newline="") as handle:
            handle.write(game)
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

    def test_bump_accepts_explicit_higher_store_version(self) -> None:
        result = bump_release.bump(self.root, "1.2.0", store_version="95")
        self.assertEqual(result["store_code"], "95")
        self.assertIn('DEFAULT_VERSION_CODE = "95"\n',
                      read(self.root, "Tools/check_android_arm64_device.py"))
        self.assertIn("StoreVersion=95\r\n", read(self.root, "Config/Android/AndroidEngine.ini"))


if __name__ == "__main__":
    unittest.main()
