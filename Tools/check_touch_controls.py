#!/usr/bin/env python3
"""Static gate for the touch controller and the shop slap shortcuts.

This does not replace the Unreal automation tests. It catches the cheap
mistakes that would otherwise need a full build: a missing key binding, a
default mapping that no longer matches the documentation, or a test file that
was not added to the module.
"""

from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
ERRORS = []


def read(relative):
    path = ROOT / relative
    if not path.is_file():
        ERRORS.append(f"missing file: {relative}")
        return ""
    return path.read_text(encoding="utf-8")


def require(condition, message):
    if not condition:
        ERRORS.append(message)


controller = read("Source/WS2Gameplay/Private/WS2PlayerController.cpp")
controller_header = read("Source/WS2Gameplay/Public/WS2PlayerController.h")
settings = read("Source/WS2Gameplay/Private/WS2Settings.cpp")
touch = read("Source/WS2Gameplay/Private/WS2TouchControls.cpp")
touch_header = read("Source/WS2Gameplay/Public/WS2TouchControls.h")
tests = read("Source/WS2Gameplay/Private/WS2TouchControlsTest.cpp")
game_mode = read("Source/WS2Gameplay/Private/WS2GameMode.cpp")
docs = read("Docs/Touch-Controller-20261209.md")

# Existing controller and shop slap must stay intact.
require("Bind(EBinding::ShopSlap, &AWS2PlayerController::RequestShopSlap)" in controller,
        "keyboard shop slap no longer uses the configured ShopSlap binding")
defaults_match = re.search(r"static const FKey Defaults\[\] = \{(.*?)\};\s*static_assert", settings, re.S)
default_keys = re.findall(r"EKeys::[A-Za-z0-9_]+", defaults_match.group(1)) if defaults_match else []
require(len(default_keys) > 8 and default_keys[8] == "EKeys::Y",
        "default keyboard ShopSlap key is no longer Y")
require("EKeys::Gamepad_FaceButton_Top" in controller
        and "&AWS2PlayerController::RequestShopSlap" in controller,
        "gamepad Y is no longer bound to RequestShopSlap")
require("InputComponent->BindKey(WS2Touch::SlapMouseKey()" in controller,
        "the middle mouse shortcut is not bound")
require("return EKeys::MiddleMouseButton;" in touch,
        "SlapMouseKey() is not the middle mouse button")
require("ServerRequestShopSlap();" in controller,
        "RequestShopSlap no longer sends the server RPC")
require("GameMode->TryShopSlap(GetPawn<AWS2PlayerPawn>());" in controller,
        "the server RPC no longer calls TryShopSlap")
require("FMath::Square(145.0)" in game_mode,
        "the 145 cm shop slap distance is gone")
require("CooldownSeconds = 0.82" in game_mode,
        "the 0.82 s shop slap cooldown is gone")

# Overlay and settings wiring.
for symbol in ("RebuildMobileTouchControls", "HandleTouchAction",
               "IsTouchActionEnabled", "ApplyTouchMovement"):
    require(symbol in controller_header and symbol in controller,
            f"missing touch method: {symbol}")
require("WS2Touch::MakeOverlay" in controller,
        "the controller never builds the touch overlay")
require("WS2Touch::MakeSettingsSection" in controller,
        "the options menu has no touch settings section")
require("SetTouchMovement" in read("Source/WS2Gameplay/Public/WS2PlayerPawn.h"),
        "the pawn has no touch movement setter")

# Defaults in the code.
expected = {
    "DPadUp": ("MoveUp", "Vorwärts"),
    "DPadDown": ("MoveDown", "Rückwärts"),
    "DPadLeft": ("MoveLeft", "Links"),
    "DPadRight": ("MoveRight", "Rechts"),
    "FaceA": ("Fire", "Feuern"),
    "FaceB": ("ShopClose", "Schließen"),
    "FaceX": ("Ability", "Fähigkeit"),
    "FaceY": ("Slap", "Schelle"),
    "ShoulderL": ("Evade", "Ausweichen"),
    "ShoulderR": ("ShopReroll", "Neuwürfeln"),
}
for control, (action, _) in expected.items():
    pattern = (r"case WS2Touch::EControl::" + control
               + r":\s*return WS2Touch::EAction::" + action + r";")
    require(re.search(pattern, touch) is not None,
            f"default mapping for {control} is not {action}")

# The documentation table must agree with the code.
for control, (action, label) in expected.items():
    row = re.search(r"^\| .*? \| `" + action + r"` \| " + re.escape(label) + r" \|$",
                    docs, re.MULTILINE)
    require(row is not None, f"docs table has no row for {control}/{action}")

require("`Y · Schelle`" in docs or "Y · Schelle" in docs,
        "docs do not name the large shop Y button")
require("0,82" in docs and "145" in docs,
        "docs do not state cooldown and distance")

# Test coverage.
for name in ("LayoutDefaults", "Sanitize", "Config", "NextAction", "SlapGate", "MultiTouch"):
    require(f"WS2.Input.Touch.{name}" in tests,
            f"missing automation test: WS2.Input.Touch.{name}")
require("MiddleMouseButton" in tests, "no test covers the middle mouse key")
require("FHoldState" in tests, "no test covers multi-touch holds")

if ERRORS:
    for error in ERRORS:
        print(f"FAIL  {error}")
    sys.exit(1)

print(f"TOUCH_CONTROLS_CHECK_OK controls={len(expected)} tests=6")
