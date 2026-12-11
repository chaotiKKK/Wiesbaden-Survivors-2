#!/usr/bin/env python3
"""Brace/paren/bracket balance for the touched C++ files. Not a compiler."""
from pathlib import Path

FILES = [
    "Source/WS2Gameplay/Private/WS2BrandmauerFactions.cpp",
    "Source/WS2Gameplay/Private/WS2BrandmauerFactions.h",
    "Source/WS2Gameplay/Private/WS2BrandmauerScreen.cpp",
    "Source/WS2Gameplay/Public/WS2BrandmauerScreen.h",
    "Source/WS2Gameplay/Private/WS2PlayerController.cpp",
    "Source/WS2Gameplay/Private/WS2PlayerCombatPose.cpp",
    "Source/WS2Gameplay/Private/WS2HeroPreview.cpp",
    "Source/WS2Gameplay/Private/WS2Crowd.cpp",
    "Source/WS2Gameplay/Public/WS2Crowd.h",
    "Source/WS2Gameplay/Private/WS2EnemyMotionRender.cpp",
    "Source/WS2Gameplay/Private/WS2GameMode.cpp",
    "Source/WS2Gameplay/Public/WS2GameMode.h",
    "Source/WS2Gameplay/Private/WS2BrandmauerModelTest.cpp",
    "Source/WS2Core/Public/WS2Data.h",
    "Source/WS2Core/Private/WS2Data.cpp",
]

ROOT = Path(__file__).resolve().parents[1]


def strip(text: str) -> str:
    out, i, state = [], 0, None
    while i < len(text):
        c = text[i]
        n = text[i + 1] if i + 1 < len(text) else ""
        if state is None:
            if c == "/" and n == "/":
                state = "line"; i += 2; continue
            if c == "/" and n == "*":
                state = "block"; i += 2; continue
            if c == '"':
                state = "str"; i += 1; continue
            if c == "'":
                state = "chr"; i += 1; continue
            out.append(c); i += 1; continue
        if state == "line":
            if c == "\n":
                state = None
            i += 1; continue
        if state == "block":
            if c == "*" and n == "/":
                state = None; i += 2; continue
            i += 1; continue
        if state in ("str", "chr"):
            if c == "\\":
                i += 2; continue
            if (state == "str" and c == '"') or (state == "chr" and c == "'"):
                state = None
            i += 1; continue
    return "".join(out)


bad = 0
for name in FILES:
    text = strip((ROOT / name).read_text(encoding="utf-8"))
    for left, right in (("{", "}"), ("(", ")"), ("[", "]")):
        delta = text.count(left) - text.count(right)
        if delta:
            bad += 1
            print("%s: %s%s delta %d" % (name, left, right, delta))
print("balanced" if not bad else "unbalanced")
raise SystemExit(1 if bad else 0)
