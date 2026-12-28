#!/usr/bin/env python3
"""Measure BINKA-40 music levels and the music-to-SFX ratio from the UE probe log.

The editor automation test ``WS2.Audio.Binka40Probe`` (see
``Source/WS2Gameplay/Private/WS2AudioLevelProbeTest.cpp``) decodes the imported
PCM of the three recorded music tracks and prints peak/RMS/integrated LUFS
(ITU-R BS.1770-4) plus the sample levels of representative procedural SFX clips.
This script reads those ``BINKA40 PROBE`` log lines and combines them with the
real playback constants from ``WS2MusicSubsystem.cpp`` and ``WS2AudioMix.cpp``
(default user gains 1.0 each):

* music output = track PCM x MusicVolume (0.34 arena) or TitleMusicVolume (0.46 title)
* SFX output = palette peak x cue GainDb x MasterGainDb (-3 dB)
* the optional music ducks (-7.5 dB warning, -5.5 dB local saw) are reported
  separately and never applied to the un-ducked comparison.

Usage:
    python Tools/measure_binka_levels.py --log Build/binka40_probe.log \
        --json Docs/evidence/phone-offline-1.1.75/audio/binka40_levels.json
"""
from __future__ import annotations

import argparse
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MUSIC_SOURCE = ROOT / "Source/WS2Gameplay/Private/WS2MusicSubsystem.cpp"
MIX_SOURCE = ROOT / "Source/WS2Gameplay/Private/WS2AudioMix.cpp"

MUSIC_KEYS = ("music", "rate", "channels", "frames", "duration_s", "peak_dbfs", "rms_dbfs", "lufs")
SFX_KEYS = ("sfx", "rate", "peak_dbfs", "rms_dbfs", "samples")
TITLE_TRACKS = {"Title_SteelAndNerve"}
SFX_NAMES = ("Shot", "WeaponPistol", "Hit", "Kill", "HitCritical", "PerfectEvade", "LevelUp", "BossWarning")


def skip(message: str) -> None:
    print(f"MEASURE_BINKA_SKIP {message}", file=sys.stderr)


def parse_probe(text: str) -> tuple[dict[str, dict], dict[str, dict]]:
    music: dict[str, dict] = {}
    sfx: dict[str, dict] = {}
    for line in text.splitlines():
        marker = "BINKA40 PROBE "
        index = line.find(marker)
        if index < 0:
            continue
        fields = dict(re.findall(r"(\w+)=([^\s]+)", line[index + len(marker):]))
        if "music" in fields:
            name = fields.pop("music")
            music[name] = {key: float(value) for key, value in fields.items() if key in MUSIC_KEYS}
        elif "sfx" in fields:
            name = fields.pop("sfx")
            sfx[name] = {key: float(value) for key, value in fields.items() if key in SFX_KEYS}
    return music, sfx


def read_float(pattern: str, text: str, label: str) -> float:
    match = re.search(pattern, text)
    if match is None:
        raise SystemExit(f"MEASURE_BINKA_FAILED cannot read {label}")
    return float(match.group(1))


def parse_constants() -> dict:
    music_text = MUSIC_SOURCE.read_text(encoding="utf-8")
    mix_text = MIX_SOURCE.read_text(encoding="utf-8")
    constants = {
        "music_volume": read_float(r"constexpr float MusicVolume = ([0-9.]+)f;", music_text, "MusicVolume"),
        "title_music_volume": read_float(r"constexpr float TitleMusicVolume = ([0-9.]+)f;", music_text, "TitleMusicVolume"),
        "saw_duck_db": read_float(r"constexpr float SawMusicDuckDb = (-?[0-9.]+)f;", music_text, "SawMusicDuckDb"),
        "warning_duck_db": read_float(r"constexpr float WarningMusicDuckDb = (-?[0-9.]+)f;", music_text, "WarningMusicDuckDb"),
        "master_gain_db": read_float(r"constexpr float MasterGainDb = (-?[0-9.]+)f;", mix_text, "MasterGainDb"),
        "combat_duck_db": read_float(r"constexpr float CombatDuckDb = (-?[0-9.]+)f;", mix_text, "CombatDuckDb"),
        "shop_fallback_db": -5.0,
        "pause_fallback_db": -9.0,
        "sfx": {},
    }
    for name in SFX_NAMES:
        match = re.search(rf"case ESfx::{name}:(.*?)return \{{EBus::(\w+),\s*(-?[0-9.]+)f,", mix_text, re.S)
        if match is None:
            raise SystemExit(f"MEASURE_BINKA_FAILED cannot read policy for {name}")
        between = match.group(1)
        if "return {" in between:
            raise SystemExit(f"MEASURE_BINKA_FAILED ambiguous policy for {name}")
        constants["sfx"][name] = {"bus": match.group(2), "gain_db": float(match.group(3))}
    return constants


def db(linear: float) -> float:
    return 20.0 * math.log10(linear) if linear > 0 else -144.0


def build_report(music: dict[str, dict], sfx: dict[str, dict], constants: dict) -> dict:
    tracks = []
    for name, stats in music.items():
        title = name in TITLE_TRACKS
        volume = constants["title_music_volume"] if title else constants["music_volume"]
        volume_db = db(volume)
        row = {
            "name": name,
            "role": "title" if title else "arena",
            "source_peak_dbfs": round(stats["peak_dbfs"], 2),
            "source_rms_dbfs": round(stats["rms_dbfs"], 2),
            "source_lufs": round(stats["lufs"], 2),
            "duration_s": round(stats.get("duration_s", 0.0), 1),
            "playback_volume": volume,
            "volume_db": round(volume_db, 2),
            "output_peak_dbfs": round(stats["peak_dbfs"] + volume_db, 2),
            "output_rms_dbfs": round(stats["rms_dbfs"] + volume_db, 2),
            "output_lufs": round(stats["lufs"] + volume_db, 2),
            "ducks": {},
        }
        if not title:
            row["ducks"] = {
                "warning": round(stats["lufs"] + volume_db + constants["warning_duck_db"], 2),
                "saw_focus": round(stats["lufs"] + volume_db + constants["saw_duck_db"], 2),
                "shop_fallback_gain_db": constants["shop_fallback_db"],
                "pause_fallback_gain_db": constants["pause_fallback_db"],
            }
        tracks.append(row)

    cues = []
    for name, stats in sfx.items():
        policy = constants["sfx"][name]
        gain = policy["gain_db"] + constants["master_gain_db"]
        cues.append({
            "name": name,
            "bus": policy["bus"],
            "policy_gain_db": policy["gain_db"],
            "master_gain_db": constants["master_gain_db"],
            "source_peak_dbfs": round(stats["peak_dbfs"], 2),
            "source_rms_dbfs": round(stats["rms_dbfs"], 2),
            "output_peak_dbfs": round(stats["peak_dbfs"] + gain, 2),
            "output_rms_dbfs": round(stats["rms_dbfs"] + gain, 2),
            "call_volume": 1.0,
            "user_gain": 1.0,
        })

    ratios = []
    for track in tracks:
        for cue in cues:
            ratios.append({
                "track": track["name"],
                "track_role": track["role"],
                "sfx": cue["name"],
                "music_lufs_minus_sfx_peak_db": round(track["output_lufs"] - cue["output_peak_dbfs"], 2),
                "music_rms_minus_sfx_peak_db": round(track["output_rms_dbfs"] - cue["output_peak_dbfs"], 2),
                "music_peak_minus_sfx_peak_db": round(track["output_peak_dbfs"] - cue["output_peak_dbfs"], 2),
            })
    return {"constants": constants, "music": tracks, "sfx": cues, "ratios": ratios}


def markdown(report: dict) -> str:
    lines = ["### Musik (gemessen, Ausgabe bei Standardlautstärke 100/100/100)", "",
             "| Titel | Rolle | Dauer | Quelle Spitze / RMS / LUFS | Pegel | Ausgabe Spitze / RMS / LUFS |",
             "| --- | --- | ---: | --- | --- | --- |"]
    for track in report["music"]:
        lines.append(
            "| `{name}` | {role} | {duration_s:.1f} s | {sp:+.2f} / {sr:+.2f} / {sl:+.2f} dBFS | x{vol:.2f} ({vdb:+.2f} dB) | "
            "{op:+.2f} / {or_:+.2f} / {ol:+.2f} dBFS |".format(
                name=track["name"], role=track["role"], duration_s=track["duration_s"],
                sp=track["source_peak_dbfs"], sr=track["source_rms_dbfs"], sl=track["source_lufs"],
                vol=track["playback_volume"], vdb=track["volume_db"],
                op=track["output_peak_dbfs"], or_=track["output_rms_dbfs"], ol=track["output_lufs"]))
    lines += ["", "### SFX (gemessen, Ausgabe mit Master -3 dB und Cue-Gain)", "",
              "| Cue | Bus | Cue-Gain | Quelle Spitze / RMS | Ausgabe Spitze / RMS |",
              "| --- | --- | ---: | --- | --- |"]
    for cue in report["sfx"]:
        lines.append(
            "| `{name}` | {bus} | {gain:+.1f} dB | {sp:+.2f} / {sr:+.2f} dBFS | {op:+.2f} / {or_:+.2f} dBFS |".format(
                name=cue["name"], bus=cue["bus"], gain=cue["policy_gain_db"],
                sp=cue["source_peak_dbfs"], sr=cue["source_rms_dbfs"],
                op=cue["output_peak_dbfs"], or_=cue["output_rms_dbfs"]))
    lines += ["", "### Verhältnis Musik zu SFX (Ausgabe; negativ = Musik leiser)", "",
              "| Titel | SFX | Musik-LUFS minus SFX-Spitze | Musik-RMS minus SFX-Spitze | Musik-Spitze minus SFX-Spitze |",
              "| --- | --- | ---: | ---: | ---: |"]
    for row in report["ratios"]:
        lines.append(
            "| `{track}` | `{sfx}` | {lufs:+.2f} dB | {rms:+.2f} dB | {peak:+.2f} dB |".format(
                track=row["track"], sfx=row["sfx"], lufs=row["music_lufs_minus_sfx_peak_db"],
                rms=row["music_rms_minus_sfx_peak_db"], peak=row["music_peak_minus_sfx_peak_db"]))
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--log", type=Path, default=ROOT / "Build" / "binka40_probe.log")
    parser.add_argument("--json", type=Path, default=None, help="write the full report as JSON")
    parser.add_argument("--markdown", type=Path, default=None, help="write the markdown tables")
    args = parser.parse_args(argv)
    if not args.log.is_file():
        raise SystemExit(f"MEASURE_BINKA_FAILED log missing: {args.log}")
    music, sfx = parse_probe(args.log.read_text(encoding="utf-8", errors="replace"))
    if len(music) != 3:
        raise SystemExit(f"MEASURE_BINKA_FAILED expected 3 measured music tracks, found {len(music)}")
    if len(sfx) != len(SFX_NAMES):
        raise SystemExit(f"MEASURE_BINKA_FAILED expected {len(SFX_NAMES)} measured SFX clips, found {len(sfx)}")
    report = build_report(music, sfx, parse_constants())
    table = markdown(report)
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    if args.markdown:
        args.markdown.parent.mkdir(parents=True, exist_ok=True)
        args.markdown.write_text(table, encoding="utf-8")
    print(table, end="")
    print("MEASURE_BINKA_OK music=%d sfx=%d" % (len(music), len(sfx)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
