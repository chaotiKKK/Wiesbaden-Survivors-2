#!/usr/bin/env python3
"""Regression gate for the 1.1.47 audio, accessibility and LAN-UX changes."""
from __future__ import annotations

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative: str) -> str:
    return (ROOT / relative).read_text(encoding="utf-8")


class Release147UxTests(unittest.TestCase):
    def test_version_and_store_bump(self) -> None:
        game = read("Config/DefaultGame.ini")
        android = read("Config/Android/AndroidEngine.ini")
        notes = read("Source/WS2Gameplay/Private/WS2WhatsNew.cpp")
        version = re.search(r"^ProjectVersion=(\d+\.\d+\.\d+)\s*$", game, re.M).group(1)
        display = re.search(r"^VersionDisplayName=(\d+\.\d+\.\d+)\s*$", android, re.M).group(1)
        store = int(re.search(r"^StoreVersion=(\d+)\s*$", android, re.M).group(1))
        self.assertEqual(display, version)
        self.assertRegex(game, r"Tag=v" + re.escape(version))
        self.assertGreaterEqual(store, 75)
        self.assertIn('TEXT("' + version + '")', notes)
        self.assertIn('TEXT("1.1.58")', notes)
        self.assertIn('TEXT("1.1.56")', notes)
        self.assertIn('TEXT("1.1.55")', notes)
        self.assertIn('TEXT("1.1.54")', notes)
        self.assertIn('TEXT("1.1.53")', notes)
        self.assertIn('TEXT("1.1.52")', notes)
        self.assertIn('TEXT("1.1.51")', notes)
        self.assertIn('TEXT("1.1.50")', notes)
        self.assertIn('TEXT("1.1.49")', notes)
        self.assertIn('TEXT("1.1.48")', notes)
        self.assertIn('TEXT("1.1.47")', notes)

    def test_audio_coverage_is_complete(self) -> None:
        palette = read("Source/WS2Gameplay/Private/WS2AudioPalette.cpp")
        self.assertIn("case ESfx::PerfectEvade:", palette)
        self.assertIn("case ESfx::PerfectEvade:  return {", palette)
        mix = read("Source/WS2Gameplay/Private/WS2AudioMix.cpp")
        self.assertIn('"WS2.Audio.FullCoverage"', mix)
        self.assertIn('"WS2.Audio.VolumeMix"', mix)
        self.assertIn("WS2Settings::Save();", read("Source/WS2Gameplay/Private/WS2PlayerController.cpp"))
        self.assertIn("PlayWithGain", read("Source/WS2Gameplay/Private/WS2MenuAudio.cpp"))
        music = read("Source/WS2Gameplay/Private/WS2MusicSubsystem.cpp")
        self.assertIn("case ERecordedContext::Result:", music)
        self.assertIn('"WS2.Audio.RecordedMusicAssets"', music)
        self.assertIn("ERecordedContext::Result", music)

    def test_accessibility_contract(self) -> None:
        style_header = read("Source/WS2UI/Public/WS2InterfaceStyle.h")
        style = read("Source/WS2UI/Private/WS2InterfaceStyle.cpp")
        for token in ("HighContrastEnabled", "SetHighContrastEnabled", "HighContrastActive", "ResetPreferences"):
            self.assertIn(token, style_header)
            self.assertIn(token, style)
        self.assertIn("HighContrastFallback", style)
        controller = read("Source/WS2Gameplay/Private/WS2PlayerController.cpp")
        self.assertIn("KONTRAST  ·  HOCH", controller)
        self.assertIn("TAttribute<bool> Enabled", controller)
        self.assertIn("AccessibleText(TAttribute<FText>::CreateLambda", controller)
        video = read("Source/WS2Gameplay/Private/WS2VideoOptions.cpp")
        self.assertIn("WS2InterfaceStyle::ResetPreferences();", video)
        test = read("Source/WS2Gameplay/Private/WS2LowVisionTest.cpp")
        self.assertIn("high contrast activates the stronger surfaces", test)
        self.assertIn("smallest touch cells stay above 48 logical pixels", test)
        self.assertIn("reset disables high contrast", test)

    def test_lan_join_ux_contract(self) -> None:
        rules = read("Source/WS2Gameplay/Private/WS2LanLobbyRules.h")
        for token in ("TrimJoinInput", "FormatLanHostLabel", "FormatLanHostAccessibleLabel",
                      "FormatLanHostHeading", "LanSearchButtonLabel", "FormatLocalLanHint"):
            self.assertIn(token, rules)
        controller = read("Source/WS2Gameplay/Private/WS2PlayerController.cpp")
        for token in ("bLanDiscovering", "LocalInviteCode", "LocalAddress",
                      "ResolveHostArena", "LanSearchButtonLabel", "FormatLocalLanHint",
                      "Bitte Einladungscode, IP:Port oder LAN-Eintrag eingeben."):
            self.assertIn(token, controller)
        test = read("Source/WS2Gameplay/Private/WS2LanLobbyTest.cpp")
        self.assertIn("Host button shows address and resolved arena", test)
        self.assertIn("Join input trims outer whitespace", test)
        self.assertIn("Host heading carries the live count", test)


if __name__ == "__main__":
    unittest.main()
