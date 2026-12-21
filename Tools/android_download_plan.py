"""Plan for shrinking the Android download without touching gameplay.

The published 1.1.54 Android APK is 323.3 MB.  Rank 5 of the release plan
reduces it to about 265 MB with asset levers that do not need code changes:

* Meshy character Base and Normal maps build at 1024 instead of 2048.
* Fused-weapon textures build at 1024 instead of 2048.
* The three music tracks encode at BINKA quality 40 instead of 80.

The first build pass without the Base maps reached 275.3 MB; capping the nine
Base maps as well removes the remaining ~13 MB and lands at about 262 MB.

``Tools/optimize_android_download.py`` applies this plan inside UnrealEditor-Cmd
and writes a JSON report.  This module stays free of Unreal imports so the plan
is covered by plain unit tests.
"""
from __future__ import annotations

from typing import Any, Dict, Tuple

MESHY_BASE_MAX_SIZE = 1024
MESHY_NORMAL_MAX_SIZE = 1024
FUSED_TEXTURE_MAX_SIZE = 1024
MUSIC_COMPRESSION_QUALITY = 40

# Every Meshy character that ships a 2048 px Base map.  Henry uses the
# shared default material and has no T_Base asset.
MESHY_CHARACTERS = (
    "David",
    "Jasmin",
    "Leonidas",
    "Sebastian",
    "Sylvia",
    "Ulrike",
    "marleen",
    "oe",
    "scharfschuetze",
)

# The seven characters that currently ship a 2048 px normal map.  Henry and
# David only use Base (and David no Normal); Ulrike has no T_Normal asset.
MESHY_NORMALS = (
    "Jasmin",
    "Leonidas",
    "Sebastian",
    "scharfschuetze",
    "Sylvia",
    "marleen",
    "oe",
)

FUSED_WEAPONS = (
    "ThermoschockDarts",
    "Glutpfeile",
    "Frostpfeile",
    "Gewitterstrahl",
    "Eisschrot",
)
FUSED_TEXTURE_SLOTS = ("model_texture_0", "model_texture_1", "model_texture_2")

MUSIC_TRACKS = (
    "SW_WS2Title_SteelAndNerve",
    "SW_WS2Arena_LaserLikeTieFighter",
    "SW_WS2Arena_LaserLikeTieFighterAlt",
)

MESHY_ROOT = "/Game/Art/Invasion/Meshy"
FUSED_ROOT = "/Game/Art/Weapons/Fused"
MUSIC_ROOT = "/Game/Art/Audio/Music"


def texture_targets() -> Tuple[Dict[str, Any], ...]:
    """Every texture whose build size is capped, with its asset path."""
    targets = []
    for character in MESHY_CHARACTERS:
        targets.append({
            "kind": "meshy_base",
            "asset_path": "%s/%s/T_Base" % (MESHY_ROOT, character),
            "max_texture_size": MESHY_BASE_MAX_SIZE,
            "require_normal_map": False,
        })
    for character in MESHY_NORMALS:
        targets.append({
            "kind": "meshy_normal",
            "asset_path": "%s/%s/T_Normal" % (MESHY_ROOT, character),
            "max_texture_size": MESHY_NORMAL_MAX_SIZE,
            "require_normal_map": True,
        })
    for weapon in FUSED_WEAPONS:
        for slot in FUSED_TEXTURE_SLOTS:
            targets.append({
                "kind": "fused_texture",
                "asset_path": "%s/%s/model/Textures/%s" % (FUSED_ROOT, weapon, slot),
                "max_texture_size": FUSED_TEXTURE_MAX_SIZE,
                "require_normal_map": False,
            })
    return tuple(targets)


def music_targets() -> Tuple[Dict[str, Any], ...]:
    """Every music asset that gets a lower BINKA compression quality."""
    return tuple({
        "kind": "music",
        "asset_path": "%s/%s" % (MUSIC_ROOT, track),
        "compression_quality": MUSIC_COMPRESSION_QUALITY,
    } for track in MUSIC_TRACKS)


def build_plan() -> Dict[str, Any]:
    """Complete declarative plan; the optimizer applies exactly this."""
    textures = texture_targets()
    music = music_targets()
    return {
        "meshy_base_max_size": MESHY_BASE_MAX_SIZE,
        "meshy_normal_max_size": MESHY_NORMAL_MAX_SIZE,
        "fused_texture_max_size": FUSED_TEXTURE_MAX_SIZE,
        "music_compression_quality": MUSIC_COMPRESSION_QUALITY,
        "textures": list(textures),
        "music": list(music),
        "counts": {
            "textures": len(textures),
            "meshy_bases": len(MESHY_CHARACTERS),
            "meshy_normals": len(MESHY_NORMALS),
            "fused_textures": len(FUSED_WEAPONS) * len(FUSED_TEXTURE_SLOTS),
            "music": len(music),
        },
    }
