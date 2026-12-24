#!/usr/bin/env python3
"""Run or check the in-game muzzle and hose proof.

Without --log this starts the proof in the development editor
(1280x720) and then checks Saved/WS2/MuzzleProof/muzzle_proof.log.
With --warp it runs the proof offscreen with software D3D12 (WARP),
640x360 by default. With --log it only checks an existing proof log.

Exit 0 prints MUZZLE_PROOF_OK. Any missing or failing check prints
MUZZLE_PROOF_FAIL with the individual errors and exits 1.
"""

from __future__ import annotations

import argparse
import math
import os
import re
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_UE_ROOT = Path(os.environ.get("UE_ROOT", "D:/Epic-Unreal/UE_5.9"))
DEFAULT_UPROJECT = ROOT / "WiesbadenSurvivors2.uproject"

EXPECTED_WEAPONS = 48
EXPECTED_HELD_SHOTS = 2
EXPECTED_RING_SHOTS = 4
EXPECTED_INGAME_SHOTS = 1
EXPECTED_CHAINS = 3
EXPECTED_FUSED = 5
EXPECTED_FUSED_HELD_SHOTS = 5
EXPECTED_ABILITY_SHOTS = 1
EXPECTED_LIVE_SHOTS = 1
# Derived from the proof scope: 48 weapons + 2 held shots (dart, crate) + 4
# ring/hose shots + 1 ingame shot + 3 chains + 5 fused recipes + 5 fused-held
# shots + 1 ability shot + 1 live shot = 70.
EXPECTED_SHOTS = (EXPECTED_WEAPONS + EXPECTED_HELD_SHOTS + EXPECTED_RING_SHOTS
                  + EXPECTED_INGAME_SHOTS + EXPECTED_CHAINS + EXPECTED_FUSED
                  + EXPECTED_FUSED_HELD_SHOTS + EXPECTED_ABILITY_SHOTS + EXPECTED_LIVE_SHOTS)
EXPECTED_STREAM_PULSES = ("pulse1", "pulse2", "ingame")
STREAM_COUNT = 2
CHAIN_IDS = ("blitzableiter", "tesla", "leg_neroberg")
FUSED_RECIPES = ("dart_thermoschock", "dart_glut", "dart_frost", "wasser_tesla", "schrot_frost")
RENDERED_FUSED_RECIPES = ("wasser_tesla", "schrot_frost")
RING_SHOT_NAMES = ("hoses-pair-ring", "hoses-two-streams", "hoses-second-pulse", "ring-loadout")
INGAME_SHOT_NAME = "ingame-hoses-pair"
ABILITY_SHOT_NAME = "ability-water-stream"
LIVE_SHOT_NAME = "live-two-hoses"
RENDER_TOLERANCE_CM = 0.05
ABILITY_TOLERANCE_CM = 0.05
RANGED_KINDS = ("projectile", "cone", "charge", "hitscan", "chain")
NO_MUZZLE_FLASH_IDS = ("dart", "getraenkekisten", "giftblick")
# These weapons intentionally have no rendered barrel mesh in the proof:
# knife/kettensaege are mesh-less melee weapons; dart/crate are thrown/held.
NO_RENDERED_EMITTER_IDS = ("knife", "kettensaege", "dart", "getraenkekisten")
LIVE_START_TOLERANCE_CM = 3.0
LIVE_TIP_TOLERANCE_CM = 0.05

TOKEN_RE = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)=([^\s]+)")


def parse_fields(line: str) -> Dict[str, str]:
    """Return the key=value tokens of one proof line (last value wins)."""
    return dict(TOKEN_RE.findall(line))


def _number(fields: Dict[str, str], key: str, label: str, errors: List[str]) -> Optional[float]:
    raw = fields.get(key)
    if raw is None:
        errors.append(f"{label}: missing {key}")
        return None
    try:
        value = float(raw)
    except ValueError:
        errors.append(f"{label}: {key}={raw} is not a number")
        return None
    if not math.isfinite(value):
        errors.append(f"{label}: {key}={raw} is not finite")
        return None
    return value


def _integer(fields: Dict[str, str], key: str, label: str, errors: List[str]) -> Optional[int]:
    value = _number(fields, key, label, errors)
    if value is None:
        return None
    if not value.is_integer():
        errors.append(f"{label}: {key}={fields.get(key)} is not an integer")
        return None
    return int(value)


def _in_range(value: Optional[float], low: float, high: float, key: str, label: str, errors: List[str]) -> None:
    if value is None:
        return
    if value < low or value > high:
        errors.append(f"{label}: {key}={value:.4f} is outside [{low:.2f}, {high:.2f}]")


def _lines(lines: Sequence[str], prefix: str) -> List[str]:
    return [line for line in lines if line.startswith(prefix)]


def check_log_text(text: str) -> List[str]:
    """Check a complete proof log and return all errors (empty means pass)."""
    errors: List[str] = []
    lines = [line.strip() for line in text.splitlines() if line.strip()]
    if not any(line.startswith("MUZZLE PROOF ") for line in lines):
        return ["log contains no MUZZLE PROOF lines"]

    starts = _lines(lines, "MUZZLE PROOF START ")
    results = _lines(lines, "MUZZLE PROOF RESULT ")
    weapons = _lines(lines, "MUZZLE PROOF WEAPON idx=")
    chains = _lines(lines, "MUZZLE PROOF CHAIN id=")
    fused = _lines(lines, "MUZZLE PROOF FUSED recipe=")
    ability_fire = _lines(lines, "MUZZLE PROOF ABILITY FIRE ")
    ability = _lines(lines, "MUZZLE PROOF ABILITY stream=")
    stream_counts = _lines(lines, "MUZZLE PROOF STREAM COUNT ")
    live_lines = _lines(lines, "MUZZLE PROOF LIVE tag=")
    live_result = _lines(lines, "MUZZLE PROOF LIVE RESULT ")
    live_switches = _lines(lines, "MUZZLE PROOF LIVE SWITCH ")
    shots = _lines(lines, "MUZZLE PROOF SHOT name=")
    missing_shots = _lines(lines, "MUZZLE PROOF SHOT missing=")

    if len(starts) != 1:
        errors.append(f"start: expected one MUZZLE PROOF START line, found {len(starts)}")
    else:
        start = parse_fields(starts[0])
        if start.get("weapons") != str(EXPECTED_WEAPONS):
            errors.append(f"start: weapons={start.get('weapons')} expected {EXPECTED_WEAPONS}")

    # 48 weapons: each one fired, unique index and id. Weapons with a rendered
    # model must have the live emitter and firing emitter on that model.
    if len(weapons) != EXPECTED_WEAPONS:
        errors.append(f"weapons: expected {EXPECTED_WEAPONS} lines, found {len(weapons)}")
    seen_indices = set()
    seen_ids = set()
    for line in weapons:
        fields = parse_fields(line)
        label = f"weapon {fields.get('idx', '?')} ({fields.get('id', '?')})"
        idx = _integer(fields, "idx", label, errors)
        if idx is not None:
            if idx in seen_indices:
                errors.append(f"{label}: duplicate idx")
            seen_indices.add(idx)
        weapon_id = fields.get("id", "")
        if not weapon_id:
            errors.append(f"{label}: missing id")
        elif weapon_id in seen_ids:
            errors.append(f"{label}: duplicate id")
        seen_ids.add(weapon_id)
        if fields.get("fired") != "1":
            errors.append(f"{label}: fired={fields.get('fired')} expected 1")
        kind = fields.get("kind")
        if kind is None:
            errors.append(f"{label}: missing kind")
        if "flash" not in fields:
            errors.append(f"{label}: missing flash")
        if kind is not None:
            if (kind in RANGED_KINDS and weapon_id not in NO_MUZZLE_FLASH_IDS
                  and fields.get("flash") != "1"):
                errors.append(f"{label}: flash={fields.get('flash')} expected 1 for kind={kind}")
            if kind == "stream" and fields.get("stream") != "1":
                errors.append(f"{label}: stream={fields.get('stream')} expected 1 for kind=stream")
        rendered_set = fields.get("rendered_set")
        if rendered_set is None:
            errors.append(f"{label}: missing rendered_set")
        elif rendered_set == "1":
            if fields.get("forward") != "1":
                errors.append(f"{label}: forward={fields.get('forward')} expected 1")
            for key in ("emitter_rendered_delta", "fire_rendered_delta"):
                value = _number(fields, key, label, errors)
                _in_range(value, 0.0, RENDER_TOLERANCE_CM, key, label, errors)
            zero_emitter = fields.get("zero_emitter")
            if zero_emitter is None:
                errors.append(f"{label}: missing zero_emitter")
            elif zero_emitter not in ("0", "1"):
                errors.append(f"{label}: zero_emitter={zero_emitter} expected 0 or 1")
            else:
                if zero_emitter == "1" and kind != "melee":
                    errors.append(f"{label}: zero_emitter=1 is only allowed for melee weapons")
                if zero_emitter == "0" or kind != "melee":
                    axis_error = _number(fields, "axis_error", label, errors)
                    _in_range(axis_error, -RENDER_TOLERANCE_CM, RENDER_TOLERANCE_CM,
                              "axis_error", label, errors)
        elif weapon_id in NO_RENDERED_EMITTER_IDS:
            if rendered_set != "0":
                errors.append(f"{label}: rendered_set={rendered_set} expected 0")
        else:
            errors.append(f"{label}: rendered_set={rendered_set} expected 1")

    # Three chain weapons: visible links, first link starts at the muzzle cue
    # and the live emitter sits on the rendered tip.
    if len(chains) != EXPECTED_CHAINS:
        errors.append(f"chains: expected {EXPECTED_CHAINS} lines, found {len(chains)}")
    seen_chains = set()
    for line in chains:
        fields = parse_fields(line)
        chain_id = fields.get("id", "?")
        label = f"chain {chain_id}"
        seen_chains.add(chain_id)
        if fields.get("fired") != "1":
            errors.append(f"{label}: fired={fields.get('fired')} expected 1")
        links = _integer(fields, "links", label, errors)
        if links is not None and links < 1:
            errors.append(f"{label}: links={links} expected at least 1")
        if fields.get("live_rendered_set") != "1":
            errors.append(f"{label}: live_rendered_set={fields.get('live_rendered_set')} expected 1")
        if fields.get("muzzle_fx") != "1":
            errors.append(f"{label}: muzzle_fx={fields.get('muzzle_fx')} expected 1")
        for key in ("cue_fire_rendered_delta", "live_tip_delta", "flash_muzzle_delta", "link0_muzzle_delta"):
            value = _number(fields, key, label, errors)
            _in_range(value, 0.0, RENDER_TOLERANCE_CM, key, label, errors)
    for chain_id in CHAIN_IDS:
        if chain_id not in seen_chains:
            errors.append(f"chain {chain_id}: missing proof line")

    # Five fusion recipes. Dart fusions are thrown and have no barrel; the two
    # ranged fusions must start at the front of their imported model.
    if len(fused) != EXPECTED_FUSED:
        errors.append(f"fused: expected {EXPECTED_FUSED} lines, found {len(fused)}")
    seen_recipes = set()
    for line in fused:
        fields = parse_fields(line)
        recipe = fields.get("recipe", "?")
        label = f"fusion {recipe}"
        seen_recipes.add(recipe)
        if fields.get("fired") != "1":
            errors.append(f"{label}: fired={fields.get('fired')} expected 1")
        rendered_set = fields.get("rendered_set")
        if recipe in RENDERED_FUSED_RECIPES:
            if rendered_set != "1":
                errors.append(f"{label}: rendered_set={rendered_set} expected 1")
        elif rendered_set != "0":
            errors.append(f"{label}: rendered_set={rendered_set} expected 0")
        if rendered_set == "1":
            if fields.get("fire_rendered_set") != "1":
                errors.append(f"{label}: fire_rendered_set={fields.get('fire_rendered_set')} expected 1")
            for key in ("fire_rendered_delta", "fire_emitter_tip_delta", "rendered_tip_delta"):
                value = _number(fields, key, label, errors)
                _in_range(value, 0.0, RENDER_TOLERANCE_CM, key, label, errors)
            if recipe == "wasser_tesla":
                if fields.get("stream") != "1":
                    errors.append(f"{label}: stream={fields.get('stream')} expected 1")
                stream_tip = _number(fields, "stream_tip_delta", label, errors)
                _in_range(stream_tip, 0.0, 1.0, "stream_tip_delta", label, errors)
    for recipe in FUSED_RECIPES:
        if recipe not in seen_recipes:
            errors.append(f"fusion {recipe}: missing proof line")

    # Water ability: the maintained stream exists and starts at the rendered
    # hose tip.
    if not ability_fire:
        errors.append("ability: missing MUZZLE PROOF ABILITY FIRE line")
    if len(ability) != 1:
        errors.append(f"ability: expected one MUZZLE PROOF ABILITY stream line, found {len(ability)}")
    else:
        fields = parse_fields(ability[0])
        label = "ability"
        if fields.get("stream") != "1":
            errors.append(f"{label}: stream={fields.get('stream')} expected 1")
        for key in ("emitter_rendered_delta", "emitter_tip_delta", "rendered_tip_delta"):
            value = _number(fields, key, label, errors)
            _in_range(value, 0.0, ABILITY_TOLERANCE_CM, key, label, errors)

    # Two hose weapons must show count=2 in both test pulses and in the live
    # wave.
    counts: Dict[str, int] = {}
    for line in stream_counts:
        fields = parse_fields(line)
        tag = fields.get("tag", "?")
        label = f"stream count {tag}"
        if tag in counts:
            errors.append(f"{label}: duplicate line")
        count = _integer(fields, "count", label, errors)
        if count is not None:
            counts[tag] = count
    for tag in EXPECTED_STREAM_PULSES:
        if tag not in counts:
            errors.append(f"stream count {tag}: missing line")
        elif counts[tag] != STREAM_COUNT:
            errors.append(f"stream count {tag}: count={counts[tag]} expected {STREAM_COUNT}")

    # Live wave: both streams stay active until the weapon switch, the weapon
    # switch happens in the stream, and all sampled deltas stay small.
    if len(live_switches) != 1:
        errors.append(f"live: expected one MUZZLE PROOF LIVE SWITCH line, found {len(live_switches)}")
    else:
        switch = parse_fields(live_switches[0])
        if switch.get("from") != "loeschwasser" or switch.get("to") != "pistol" or switch.get("slot") != "1":
            errors.append("live: weapon switch is not slot=1 loeschwasser -> pistol")
    if not live_lines:
        errors.append("live: missing MUZZLE PROOF LIVE tag= samples")
    elif not any(parse_fields(line).get("streams") == "2" for line in live_lines):
        errors.append("live: no sample with streams=2")
    if len(live_result) != 1:
        errors.append(f"live: expected one MUZZLE PROOF LIVE RESULT line, found {len(live_result)}")
    else:
        fields = parse_fields(live_result[0])
        label = "live result"
        if fields.get("max_streams") != "2":
            errors.append(f"{label}: max_streams={fields.get('max_streams')} expected 2")
        if fields.get("switched") != "1":
            errors.append(f"{label}: switched={fields.get('switched')} expected 1")
        samples = _integer(fields, "samples", label, errors)
        if samples is not None and samples < 5:
            errors.append(f"{label}: samples={samples} expected at least 5")
        start_delta = _number(fields, "max_start_delta", label, errors)
        _in_range(start_delta, 0.0, LIVE_START_TOLERANCE_CM, "max_start_delta", label, errors)
        tip_delta = _number(fields, "max_tip_delta", label, errors)
        _in_range(tip_delta, 0.0, LIVE_TIP_TOLERANCE_CM, "max_tip_delta", label, errors)

    # 70 screenshots, none missing and all requested under a unique name.
    if missing_shots:
        errors.append(f"shots: {len(missing_shots)} screenshot(s) missing, first={missing_shots[0]}")
    if len(shots) != EXPECTED_SHOTS:
        errors.append(f"shots: expected {EXPECTED_SHOTS} SHOT lines, found {len(shots)}")
    shot_names = set()
    for line in shots:
        name = parse_fields(line).get("name", "")
        if not name:
            errors.append("shots: SHOT line without a name")
        elif name in shot_names:
            errors.append(f"shots: duplicate name {name}")
        shot_names.add(name)
    held_shots = [name for name in shot_names if name.startswith("weapon-") and name.endswith("-held")]
    if len(held_shots) != EXPECTED_HELD_SHOTS:
        errors.append(f"shots: expected {EXPECTED_HELD_SHOTS} held shots, found {len(held_shots)}")
    category_counts = (
        ("ring/hose", sum(1 for name in shot_names if name in RING_SHOT_NAMES), EXPECTED_RING_SHOTS),
        ("ingame", sum(1 for name in shot_names if name == INGAME_SHOT_NAME), EXPECTED_INGAME_SHOTS),
        ("ability", sum(1 for name in shot_names if name == ABILITY_SHOT_NAME), EXPECTED_ABILITY_SHOTS),
        ("live", sum(1 for name in shot_names if name == LIVE_SHOT_NAME), EXPECTED_LIVE_SHOTS),
        ("chain", sum(1 for name in shot_names if name.startswith("chain-")), EXPECTED_CHAINS),
        ("fused", sum(1 for name in shot_names if name.startswith("fused-")
                      and not name.startswith("fused-held-")), EXPECTED_FUSED),
        ("fused-held", sum(1 for name in shot_names if name.startswith("fused-held-")),
         EXPECTED_FUSED_HELD_SHOTS),
        ("weapon", sum(1 for name in shot_names if name.startswith("weapon-")),
         EXPECTED_WEAPONS + EXPECTED_HELD_SHOTS),
    )
    for recipe_id in FUSED_RECIPES:
        for prefix in ("fused-", "fused-held-"):
            if prefix + recipe_id not in shot_names:
                errors.append(f"shots: missing {prefix + recipe_id}")
    for label, found, expected in category_counts:
        if found != expected:
            errors.append(f"shots: {label}={found} expected {expected}")

    # Final result line. The earlier line checks report the details; this
    # summary keeps a truncated log from passing on stray lines alone.
    if len(results) != 1:
        errors.append(f"result: expected one MUZZLE PROOF RESULT line, found {len(results)}")
    else:
        fields = parse_fields(results[0])
        label = "result"
        for key, expected in (("weapons", EXPECTED_WEAPONS), ("chains", EXPECTED_CHAINS),
                              ("fused", EXPECTED_FUSED), ("shots_requested", EXPECTED_SHOTS),
                              ("shots_verified", EXPECTED_SHOTS), ("live_max_streams", STREAM_COUNT)):
            value = _integer(fields, key, label, errors)
            if value is not None and value != expected:
                errors.append(f"{label}: {key}={value} expected {expected}")
        samples = _integer(fields, "live_samples", label, errors)
        if samples is not None and samples < 5:
            errors.append(f"{label}: live_samples={samples} expected at least 5")
        start_delta = _number(fields, "live_max_start_delta", label, errors)
        _in_range(start_delta, 0.0, LIVE_START_TOLERANCE_CM, "live_max_start_delta", label, errors)
        tip_delta = _number(fields, "live_max_tip_delta", label, errors)
        _in_range(tip_delta, 0.0, LIVE_TIP_TOLERANCE_CM, "live_max_tip_delta", label, errors)

    return errors


def summarize_log(text: str) -> Tuple[Dict[str, str], Dict[str, int]]:
    """Return result fields and line counters for the success message."""
    lines = [line.strip() for line in text.splitlines() if line.strip()]
    results = _lines(lines, "MUZZLE PROOF RESULT ")
    result = parse_fields(results[-1]) if results else {}
    counts = {
        "weapons": len(_lines(lines, "MUZZLE PROOF WEAPON idx=")),
        "chains": len(_lines(lines, "MUZZLE PROOF CHAIN id=")),
        "fused": len(_lines(lines, "MUZZLE PROOF FUSED recipe=")),
        "shots": len(_lines(lines, "MUZZLE PROOF SHOT name=")),
        "streams": len(_lines(lines, "MUZZLE PROOF STREAM COUNT ")),
    }
    return result, counts


WINDOWED_RESOLUTION = (1280, 720)
WARP_RESOLUTION = (640, 360)


def _proof_resolution(warp: bool, res_x: Optional[int],
                      res_y: Optional[int]) -> Tuple[int, int]:
    default_x, default_y = WARP_RESOLUTION if warp else WINDOWED_RESOLUTION
    return (default_x if res_x is None else res_x,
            default_y if res_y is None else res_y)


def _proof_command(ue_root: Path, uproject: Path, res_x: int, res_y: int,
                   run_log: Path, trace: Path, warp: bool = False) -> List[str]:
    editor = ue_root / "Engine/Binaries/Win64/UnrealEditor.exe"
    command = [str(editor), str(uproject), "L_Arena?autostart=1?arena=kurpark?hero=leonidas", "-game"]
    if warp:
        command += ["-RenderOffscreen", "-dx12", "-sm6", "-WARP", "-AllowSoftwareRendering",
                    "-NoVSync", "-ForceRes"]
    else:
        command += ["-windowed"]
    command += [f"-ResX={res_x}", f"-ResY={res_y}", "-nosplash", "-nosound", "-nop4"]
    if warp:
        command += ["-unattended"]
    command += [
        "-ws2muzzleproof=1", "-ws2invuln=1", "-ws2nofocuspause", "-ws2quit=3000",
        "-ws2weaponvisualtrace", "-ws2hoseanchortrace", "-ws2effectdensity=full",
        f"-ws2trace={trace}", f"-abslog={run_log}",
    ]
    return command


def run_proof(ue_root: Path, uproject: Path, res_x: Optional[int] = None,
              res_y: Optional[int] = None, timeout: int = 180,
              warp: bool = False) -> Tuple[Optional[Path], Optional[str]]:
    """Start the proof and return its log path, or an error text."""
    res_x, res_y = _proof_resolution(warp, res_x, res_y)
    editor = ue_root / "Engine/Binaries/Win64/UnrealEditor.exe"
    if not editor.is_file():
        return None, f"editor not found: {editor}"
    if not uproject.is_file():
        return None, f"project not found: {uproject}"
    out_dir = uproject.parent / "Saved/WS2/MuzzleProof"
    out_dir.mkdir(parents=True, exist_ok=True)
    proof_log = out_dir / "muzzle_proof.log"
    # An old log must never pass as the result of a failed new run.
    proof_log.unlink(missing_ok=True)
    run_log = out_dir / "check_muzzle_proof_run.log"
    trace = out_dir / "check_muzzle_proof.trace"
    run_log.unlink(missing_ok=True)
    trace.unlink(missing_ok=True)
    command = _proof_command(ue_root, uproject, res_x, res_y, run_log, trace, warp=warp)
    print("MUZZLE_PROOF_RUN " + " ".join(command), flush=True)
    try:
        completed = subprocess.run(command, cwd=str(uproject.parent), timeout=timeout)
    except subprocess.TimeoutExpired:
        return None, f"proof timed out after {timeout} s (see {run_log})"
    except OSError as exc:
        return None, f"could not start proof: {exc}"
    if completed.returncode != 0:
        return None, f"proof exited with code {completed.returncode} (see {run_log})"
    if not proof_log.is_file():
        return None, f"proof did not write {proof_log} (see {run_log})"
    return proof_log, None


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="Run or check the muzzle and hose proof log.")
    parser.add_argument("--log", type=Path, help="check this proof log instead of starting Unreal")
    parser.add_argument("--ue-root", type=Path, default=DEFAULT_UE_ROOT, help="Unreal Engine 5.9 installation")
    parser.add_argument("--uproject", type=Path, default=DEFAULT_UPROJECT, help="project file for the proof run")
    parser.add_argument("--warp", action="store_true",
                        help="run offscreen with software D3D12 (WARP); default resolution 640x360")
    parser.add_argument("--res-x", type=int, default=None, help="default: 1280, or 640 with --warp")
    parser.add_argument("--res-y", type=int, default=None, help="default: 720, or 360 with --warp")
    parser.add_argument("--timeout", type=int, default=180, help="proof run timeout in seconds")
    args = parser.parse_args(argv)

    if args.log is not None:
        log_path = args.log
        if not log_path.is_file():
            print(f"MUZZLE_PROOF_FAIL\n - log not found: {log_path}")
            return 1
    else:
        log_path, error = run_proof(args.ue_root, args.uproject, args.res_x, args.res_y,
                                    args.timeout, warp=args.warp)
        if error is not None or log_path is None:
            print(f"MUZZLE_PROOF_FAIL\n - {error}")
            return 1

    text = log_path.read_text(encoding="utf-8", errors="replace")
    errors = check_log_text(text)
    if errors:
        print(f"MUZZLE_PROOF_FAIL errors={len(errors)} log={log_path}")
        for error in errors:
            print(f" - {error}")
        return 1

    result, counts = summarize_log(text)
    print(
        "MUZZLE_PROOF_OK"
        f" weapons={counts['weapons']}/{EXPECTED_WEAPONS}"
        f" chains={counts['chains']}/{EXPECTED_CHAINS}"
        f" fused={counts['fused']}/{EXPECTED_FUSED}"
        f" shots={result.get('shots_verified', '?')}/{EXPECTED_SHOTS}"
        f" stream_counts={counts['streams']}x{STREAM_COUNT}"
        f" live_samples={result.get('live_samples', '?')}"
        f" live_max_streams={result.get('live_max_streams', '?')}"
        f" live_max_start_delta={result.get('live_max_start_delta', '?')}"
        f" live_max_tip_delta={result.get('live_max_tip_delta', '?')}"
        f" log={log_path}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
