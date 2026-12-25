#!/usr/bin/env python3
"""Static seams for the direct mode choice, lobby chat, mini-game and graphics options.

This check does not replace an Unreal run. It fails when a file that carries a
required seam is missing or when a listed token disappeared, so a later merge
cannot silently drop the lobby chat, the mode switch or the pixel filter.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

CHECKS: list[tuple[str, str]] = [
    # Direct singleplayer / multiplayer choice on the title screen.
    ("Source/WS2Gameplay/Private/WS2TitleMenu.cpp", "EINZELSPIELER"),
    ("Source/WS2Gameplay/Private/WS2TitleMenu.cpp", "MEHRSPIELER · ONLINE / LAN"),
    ("Source/WS2Gameplay/Private/WS2TitleMenu.h", "OnSolo"),
    ("Source/WS2Gameplay/Private/WS2TitleMenu.h", "OnMultiplayer"),
    # Weihnachtlicher Titlescreen: Meshy-Winterbild mit Fallback auf das Original.
    ("Source/WS2Gameplay/Private/WS2TitleMenu.cpp", "TitleWiesbadenWinter.jpg"),
    ("Source/WS2Gameplay/Private/WS2TitleMenu.cpp", "SWS2HolidayTrim"),
    ("Source/WS2Gameplay/Private/WS2TitleMenu.cpp", "TitleWiesbaden.jpg"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "ShowPartyMenu"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "SPIELMODUS"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "WS2PlayMode::Hint"),
    ("Source/WS2Gameplay/Private/WS2PlayMode.h", "ShowsSoloControls"),
    ("Source/WS2Gameplay/Private/WS2PlayMode.h", "ShowsLanControls"),
    # Readable, scrollable lobby chat with sender and bounded history.
    ("Source/WS2Gameplay/Private/WS2LanChatRules.h", "struct FLine"),
    ("Source/WS2Gameplay/Private/WS2LanChatRules.h", "HistoryLimit = 64"),
    ("Source/WS2Gameplay/Private/WS2LanChatRules.h", "FormatLine"),
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "MakeLobbyChatPanel"),
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "WS2LanChat::Append"),
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "ScrollToStart"),
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "ScrollToEnd"),
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "CHATVERLAUF"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "MakeLobbyChatPanel(bTouch)"),
    ("Source/WS2Gameplay/Public/WS2PlayerController.h", "MakeLobbyChatPanel"),
    # Optional waiting mini-game that cannot block start or chat.
    ("Source/WS2Gameplay/Private/WS2LobbyMiniGameRules.h", "IsSolved"),
    ("Source/WS2Gameplay/Private/WS2LobbyMiniGameRules.h", "PairCount"),
    ("Source/WS2Gameplay/Private/WS2LobbyMiniGame.cpp", "KURPARK-MEMORY"),
    ("Source/WS2Gameplay/Private/WS2LobbyMiniGame.cpp", "ohne Vorteil"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "SWS2LobbyMiniGame"),
    ("Source/WS2Gameplay/Private/WS2LobbyMiniGameTest.cpp", "WS2.UI.LobbyMiniGame.MemoryRules"),
    # Persistent, resettable graphics including the optional pixel filter.
    ("Source/WS2Gameplay/Private/WS2VideoOptions.h", "CycleQuality"),
    ("Source/WS2Gameplay/Private/WS2VideoOptions.h", "CycleResolutionScale"),
    ("Source/WS2Gameplay/Private/WS2VideoOptions.h", "TogglePixelFilter"),
    ("Source/WS2Gameplay/Private/WS2VideoOptions.cpp", "PixelFilter"),
    ("Source/WS2Gameplay/Private/WS2VideoOptions.cpp", "r.Upscale.Quality"),
    ("Source/WS2Gameplay/Private/WS2VideoOptions.cpp", "SetResolutionScaleNormalized"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Render-Skalierung"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Pixelfilter"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "ApplySavedPixelFilter"),
    # Start/ready stays host-controlled and visible.
    ("Source/WS2Gameplay/Private/WS2LanLobbyRules.h", "NM_ListenServer"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Du: GASTGEBER"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Alle bereit. Warte auf den Gastgeber …"),
    # In-game chat stays in place.
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "UpdateLanChat"),
    ("Source/WS2Gameplay/Private/WS2LanChat.cpp", "LAN-Chat"),
    # LAN join UX: resolved arena names, host count, search state, input validation and local access.
    ("Source/WS2Gameplay/Private/WS2LanLobbyRules.h", "FormatLanHostLabel"),
    ("Source/WS2Gameplay/Private/WS2LanLobbyRules.h", "FormatLanHostHeading"),
    ("Source/WS2Gameplay/Private/WS2LanLobbyRules.h", "LanSearchButtonLabel"),
    ("Source/WS2Gameplay/Private/WS2LanLobbyRules.h", "TrimJoinInput"),
    ("Source/WS2Gameplay/Private/WS2LanLobbyRules.h", "FormatLocalLanHint"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "TrimJoinInput"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "FormatLocalLanHint"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Bitte Einladungscode, IP:Port oder LAN-Eintrag eingeben."),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "LAN-Suche läuft"),
    # Accessibility: accessible names for the key lobby buttons and the contrast option.
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "KONTRAST  ·  HOCH"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Mit Einladungscode oder Adresse verbinden"),
    ("Source/WS2Gameplay/Private/WS2PlayerController.cpp", "Figurenseite"),
]

REMOVED = [
    # The old single ambiguous entry must not come back next to the new buttons.
    ("Source/WS2Gameplay/Private/WS2TitleMenu.cpp", "Spiel starten"),
]


def main() -> int:
    failures: list[str] = []
    for relative in ("Content/Data/TitleWiesbadenWinter.jpg", "Content/Data/TitleWiesbaden.jpg"):
        path = ROOT / relative
        if not path.is_file() or path.stat().st_size < 10000:
            failures.append(f"missing title backdrop: {relative}")
    for relative, token in CHECKS:
        path = ROOT / relative
        if not path.is_file():
            failures.append(f"missing file: {relative}")
            continue
        if token not in path.read_text(encoding="utf-8", errors="replace"):
            failures.append(f"missing token in {relative}: {token}")
    for relative, token in REMOVED:
        path = ROOT / relative
        if path.is_file() and token in path.read_text(encoding="utf-8", errors="replace"):
            failures.append(f"stale token in {relative}: {token}")

    if failures:
        print("LOBBY_UI_CHECK_FAILED")
        for failure in failures:
            print(f"  {failure}")
        return 1
    print(f"LOBBY_UI_CHECK_OK checks={len(CHECKS) + len(REMOVED)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
