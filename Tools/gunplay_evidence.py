#!/usr/bin/env python3
"""Build the WS2 gunplay evidence manifest from the fire-rate proof run.

The proof fires the chaingun for a fixed shot count, records every shot's
game-time timestamp in the -ws2trace file, and reports the mean interval at
the observed frame rate. It also records the pre-fix baseline (bloom off) and
the per-shot spread, so the same manifest proves the recoil bloom and its
recovery. The earlier reload-pose evidence is kept, so every file in
Build/gunplay_evidence stays listed.
"""

from __future__ import annotations

import argparse
import datetime as dt
import json
import re
import sys
from pathlib import Path

from ws2_evidence import (
    EXPECTED_HEIGHT,
    EXPECTED_WIDTH,
    git_value,
    image_entry,
    read_project_version,
    sha256_file,
)


def number(value: str | None, cast: type = float):
    if value is None:
        return None
    try:
        return cast(value)
    except ValueError:
        return None


def fmt(value, spec: str = ".3f") -> str:
    return format(value, spec) if isinstance(value, (int, float)) else "n/a"


def command_from_log(text: str) -> str:
    match = re.search(r'Metadata set : commandline="[^"]*" (.*)', text) or re.search(
        r"LogInit: Command Line: (.*)", text
    )
    if not match:
        return ""
    return match.group(1).replace('\\"', '"').strip().strip('"').strip()


def env_number(environment: str, key: str) -> float | None:
    match = re.search(rf"(?:^|\s){re.escape(key)}=(\S+)", environment)
    return number(match.group(1)) if match else None


def parse_fire_trace(text: str) -> dict:
    start_match = re.search(
        r"FIRE RATE PROOF START weapon=(\S+) interval=(\S+) tolerance=(\S+) shots=(\d+) at=(\S+) real=(\S+)",
        text,
    )
    game_step_match = re.search(r"FIRE RATE PROOF START .* game_step=(\S+)", text)
    target_match = re.search(r"FIRE RATE PROOF TARGET slot=(-?\d+)", text)
    result_match = re.search(
        r"FIRE RATE PROOF RESULT shots=(\d+) mean=(\S+) steady_mean=(\S+) expected=(\S+) tolerance=(\S+) fps=(\S+) "
        r"frame_ms=(\S+) before=(\S+) drift=(\S+)% ttk=(\S+) before_ttk=(\S+) images=(\d+) "
        r"steady=(\d+) skipped=(\d+) result=(\S+) reason=(\S+)",
        text,
    )
    shots = [
        {
            "n": int(match.group(1)),
            "at": float(match.group(2)),
            "delta": float(match.group(3)),
            "spread": number(match.group(4)),
            "bloom": number(match.group(5)),
        }
        for match in re.finditer(
            r"FIRE RATE PROOF SHOT n=(\d+) at=(\S+) delta=(\S+) spread=(\S+) bloom=(\S+)", text
        )
    ]
    recovery_match = re.search(
        r"FIRE RATE PROOF RECOVERY spread=(\S+) bloom=(\S+) base=(\S+) at=(\S+) seconds=(\S+)", text
    )
    env_match = re.search(r"FIRE RATE PROOF ENV (.+)", text)

    start = {
        "weapon": start_match.group(1) if start_match else "",
        "interval": number(start_match.group(2)) if start_match else None,
        "tolerance": number(start_match.group(3)) if start_match else None,
        "target_shots": number(start_match.group(4), int) if start_match else None,
        "game_step": number(game_step_match.group(1)) if game_step_match else None,
    }
    proof = {
        "status": result_match.group(15) if result_match else "MISSING",
        "reason": result_match.group(16) if result_match else "missing_result",
        "shots": number(result_match.group(1), int) if result_match else None,
        "mean_interval": number(result_match.group(2)) if result_match else None,
        "steady_mean": number(result_match.group(3)) if result_match else None,
        "expected": number(result_match.group(4)) if result_match else None,
        "tolerance": number(result_match.group(5)) if result_match else None,
        "fps": number(result_match.group(6)) if result_match else None,
        "frame_ms": number(result_match.group(7)) if result_match else None,
        "before_interval": number(result_match.group(8)) if result_match else None,
        "drift_percent": number(result_match.group(9)) if result_match else None,
        "implied_ttk": number(result_match.group(10)) if result_match else None,
        "before_ttk": number(result_match.group(11)) if result_match else None,
        "image_count": number(result_match.group(12), int) if result_match else None,
        "steady_intervals": number(result_match.group(13), int) if result_match else None,
        "skipped_intervals": number(result_match.group(14), int) if result_match else None,
    }
    recovery = {
        "spread": number(recovery_match.group(1)) if recovery_match else None,
        "bloom": number(recovery_match.group(2)) if recovery_match else None,
        "base": number(recovery_match.group(3)) if recovery_match else None,
        "at": number(recovery_match.group(4)) if recovery_match else None,
        "seconds": number(recovery_match.group(5)) if recovery_match else None,
    }
    return {
        "start": start,
        "proof": proof,
        "shots": shots,
        "recovery": recovery,
        "target_slot": number(target_match.group(1), int) if target_match else None,
        "environment": env_match.group(1).strip() if env_match else "",
    }


def build_fire_run(root: Path, trace_path: Path, run_log_path: Path) -> dict:
    text = trace_path.read_text(encoding="utf-8", errors="replace")
    run_text = run_log_path.read_text(encoding="utf-8", errors="replace") if run_log_path.exists() else ""

    parsed = parse_fire_trace(text)
    start = parsed["start"]
    proof = parsed["proof"]
    shots = parsed["shots"]
    recovery = parsed["recovery"]
    spreads = [shot["spread"] for shot in shots if shot["spread"] is not None]
    blooms = [shot["bloom"] for shot in shots if shot["bloom"] is not None]

    return {
        "status": proof["status"],
        "weapon": start["weapon"],
        "interval": start["interval"],
        "tolerance": start["tolerance"],
        "target_shots": start["target_shots"],
        "shots_recorded": len(shots),
        "shots_reported": proof["shots"],
        "mean_interval": proof["mean_interval"],
        "steady_mean": proof["steady_mean"],
        "fps": proof["fps"],
        "frame_ms": proof["frame_ms"],
        "before_interval": proof["before_interval"],
        "drift_percent": proof["drift_percent"],
        "implied_ttk": proof["implied_ttk"],
        "before_ttk": proof["before_ttk"],
        "image_count": proof["image_count"],
        "steady_intervals": proof["steady_intervals"],
        "skipped_intervals": proof["skipped_intervals"],
        "target_slot": parsed["target_slot"],
        "game_step": start["game_step"],
        "reason": proof["reason"],
        "shot_times": [shot["at"] for shot in shots],
        "shot_intervals": [shot["delta"] for shot in shots],
        "shot_spreads": [shot["spread"] for shot in shots],
        "shot_blooms": [shot["bloom"] for shot in shots],
        "spread_min": min(spreads) if spreads else None,
        "spread_max": max(spreads) if spreads else None,
        "peak_bloom": max(blooms) if blooms else None,
        "base_spread": recovery["base"],
        "recovery_spread": recovery["spread"],
        "recovery_bloom": recovery["bloom"],
        "recovery_seconds": recovery["seconds"],
        "bloom_gate": env_number(parsed["environment"], "bloom_gate"),
        "recovery_gate": env_number(parsed["environment"], "recovery_gate"),
        "recovery_min": env_number(parsed["environment"], "recovery_min"),
        "environment": parsed["environment"],
        "command_line": command_from_log(run_text),
        "trace": trace_path.relative_to(root).as_posix(),
        "render_log": run_log_path.relative_to(root).as_posix() if run_log_path.exists() else "",
    }


def build_baseline(root: Path, trace_path: Path) -> dict | None:
    if not trace_path.exists():
        return None
    parsed = parse_fire_trace(trace_path.read_text(encoding="utf-8", errors="replace"))
    proof = parsed["proof"]
    shots = parsed["shots"]
    recovery = parsed["recovery"]
    spreads = [shot["spread"] for shot in shots if shot["spread"] is not None]
    blooms = [shot["bloom"] for shot in shots if shot["bloom"] is not None]
    return {
        "trace": trace_path.relative_to(root).as_posix(),
        "status": proof["status"],
        "reason": proof["reason"],
        "shots": len(shots),
        "spread_min": min(spreads) if spreads else None,
        "spread_max": max(spreads) if spreads else None,
        "peak_bloom": max(blooms) if blooms else None,
        "base_spread": recovery["base"],
        "recovery_spread": recovery["spread"],
        "environment": parsed["environment"],
    }


def load_reload(root: Path, manifest_path: Path) -> dict | None:
    if not manifest_path.exists():
        return None
    try:
        old = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return None
    # A v2 file keeps the reload run under runs.reload; an earlier v1 file is
    # itself the reload run. Either way the reload evidence survives rewrites.
    if isinstance(old.get("runs"), dict) and old["runs"].get("reload"):
        old = old["runs"]["reload"]
    return {
        "status": old.get("status"),
        "element": old.get("element"),
        "change": old.get("change"),
        "build": old.get("build"),
        "proof": old.get("proof"),
        "image": old.get("image"),
        "checks": old.get("checks"),
        "command_line": old.get("command_line"),
        "trace": old.get("trace") or old.get("run_log"),
        "render_log": old.get("render_log"),
        "generated_at": old.get("generated_at"),
    }


def build_manifest(
    root: Path,
    fire_trace: Path,
    fire_run_log: Path,
    image_paths: list[Path],
    reload_manifest: Path,
    baseline_trace: Path,
) -> dict:
    fire = build_fire_run(root, fire_trace, fire_run_log)
    baseline = build_baseline(root, baseline_trace)
    fire["baseline"] = baseline
    reload = load_reload(root, reload_manifest)
    if reload and not reload.get("trace"):
        reload_trace = root / "Build/gunplay_evidence/reload.trace"
        if reload_trace.exists():
            reload["trace"] = reload_trace.relative_to(root).as_posix()

    fire_images = []
    roles = ["fire_rate_firing_a", "fire_rate_firing_b"]
    for index, path in enumerate(image_paths):
        if path.exists() and path.stat().st_size > 0:
            entry = image_entry(root, path, roles[index] if index < len(roles) else "fire_rate_burst")
            entry["run"] = "fire_rate"
            fire_images.append(entry)

    reload_image = None
    if reload and reload.get("image"):
        image_path = root / reload["image"]["path"]
        if image_path.exists():
            reload_image = image_entry(root, image_path, "dart_reload_pose")
            reload_image["run"] = "reload"
    images = fire_images + ([reload_image] if reload_image else [])

    run_text = fire_run_log.read_text(encoding="utf-8", errors="replace") if fire_run_log.exists() else ""
    engine_match = re.search(r'engineversion="([^"]+)"', run_text) or re.search(
        r"LogInit: Engine Version: ([^\r\n]+)", run_text
    )
    config_match = re.search(r'Metadata set : config="([^"]+)"', run_text)

    interval = fire["interval"] or 0.0
    mean = fire["mean_interval"] or 0.0
    tolerance = fire["tolerance"]
    before = fire["before_interval"] or 0.0
    drift = fire["drift_percent"] or 0.0
    fps = fire["fps"] or 0.0
    mean_ok = (
        interval > 0.0
        and tolerance is not None
        and abs(mean - interval) <= interval * tolerance
    )
    resolution_ok = bool(images) and all(
        image["width"] == EXPECTED_WIDTH and image["height"] == EXPECTED_HEIGHT for image in images
    )

    bloom_gate = fire.get("bloom_gate")
    recovery_gate = fire.get("recovery_gate")
    recovery_min = fire.get("recovery_min")
    baseline_spread = (baseline or {}).get("spread_max")
    baseline_min = (baseline or {}).get("spread_min")
    spread_min = fire.get("spread_min")
    spread_max = fire.get("spread_max")
    recovery_spread = fire.get("recovery_spread")
    recovery_seconds = fire.get("recovery_seconds")
    baseline_ok = (
        baseline is not None
        and baseline.get("status") == "PASS"
        and baseline.get("shots") == fire.get("target_shots")
        and baseline_spread is not None
        and baseline_min is not None
        and baseline_spread - baseline_min < 0.05
        and "recoil=off" in (baseline.get("environment") or "")
    )
    recoil_enabled = "recoil=bloom" in (fire.get("environment") or "")
    bloom_grows = (
        baseline_spread is not None
        and spread_max is not None
        and bloom_gate is not None
        and spread_max > baseline_spread + bloom_gate
    )
    recovers = (
        baseline_spread is not None
        and recovery_spread is not None
        and recovery_gate is not None
        and recovery_min is not None
        and recovery_spread <= baseline_spread + recovery_gate
        and (recovery_seconds or 0.0) >= recovery_min
    )
    within_burst = (
        spread_min is not None
        and spread_max is not None
        and bloom_gate is not None
        and spread_max >= spread_min + bloom_gate
    )

    checks = [
        {
            "name": "fire_rate_started",
            "pass": fire["weapon"] == "chaingun" and interval > 0.0,
        },
        {
            "name": "fire_rate_shot_count",
            "pass": fire["target_shots"] is not None
            and fire["shots_recorded"] == fire["target_shots"]
            and fire["shots_reported"] == fire["target_shots"],
        },
        {"name": "fire_rate_mean_tolerance", "pass": mean_ok},
        {
            "name": "fire_rate_all_intervals_steady",
            "pass": fire["skipped_intervals"] == 0,
        },
        {
            "name": "fire_rate_target",
            "pass": fire.get("target_slot") is not None and fire["target_slot"] >= 0,
        },
        {"name": "fire_rate_frame_rate", "pass": fps > 0.0 and (fire["frame_ms"] or 0.0) > 0.0},
        {
            "name": "fire_rate_drift_shown",
            "pass": before > interval > 0.0 and drift > 0.0,
        },
        {
            "name": "fire_rate_ttk_recorded",
            "pass": (fire["implied_ttk"] or 0.0) > 0.0 and (fire["before_ttk"] or 0.0) > 0.0,
        },
        {
            "name": "fire_rate_images_written",
            "pass": len(fire_images) == 2,
        },
        {"name": "fire_rate_result_pass", "pass": fire["status"] == "PASS"},
        {"name": "recoil_baseline_captured", "pass": baseline_ok},
        {"name": "recoil_enabled", "pass": recoil_enabled},
        {"name": "recoil_bloom_grows", "pass": bloom_grows},
        {"name": "recoil_recovers", "pass": recovers},
        {"name": "recoil_within_burst", "pass": within_burst},
        {"name": "reload_evidence_pass", "pass": bool(reload) and reload.get("status") == "PASS"},
        {"name": "frame_1280x720", "pass": resolution_ok},
    ]
    status = "PASS" if all(check["pass"] for check in checks) else "FAIL"

    gameplay_dll = root / "Binaries" / "Win64" / "UnrealEditor-WS2Gameplay.dll"
    ui_dll = root / "Binaries" / "Win64" / "UnrealEditor-WS2UI.dll"
    build_hash = sha256_file(gameplay_dll) if gameplay_dll.exists() else ""
    ui_hash = sha256_file(ui_dll) if ui_dll.exists() else ""

    if baseline_spread is not None and spread_max is not None:
        recoil_before = (
            "With the bloom disabled, the chaingun spread stayed at "
            f"{fmt(baseline_spread, '.2f')}° across {fmt((baseline or {}).get('shots'), 'd')} shots."
        )
        recoil_after = (
            f"With the bloom enabled, the spread grew from {fmt(spread_min, '.2f')}° to "
            f"{fmt(spread_max, '.2f')}° (peak bloom {fmt(fire.get('peak_bloom'), '.2f')}°), "
            f"then recovered to {fmt(recovery_spread, '.2f')}° in "
            f"{fmt(recovery_seconds, '.2f')} s."
        )
    else:
        recoil_before = "The pre-fix baseline trace is missing."
        recoil_after = "The bloom trace is missing."

    manifest = {
        "schema": "ws2.gunplay-evidence.v2",
        "generated_at": dt.datetime.now(dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "status": status,
        "element": "fire_rate_ttk_recoil",
        "change": {
            "before": (
                "The old cooldown reset to the full AttackInterval after every shot, so each "
                f"interval rounded up to a whole game step. At the "
                f"{fmt(1000.0 * (fire['game_step'] or 0.0), '.1f')} ms step the chaingun's "
                f"{fmt(interval)} s became {fmt(before)} s."
            ),
            "after": (
                "The cooldown carries the frame overshoot; the raw measured mean interval is "
                f"{fmt(mean, '.4f')} s (steady {fmt(fire['steady_mean'], '.4f')} s over "
                f"{fire['steady_intervals']} intervals) at {fmt(fps, '.1f')} FPS."
            ),
            "recoil": {
                "before": recoil_before,
                "after": recoil_after,
            },
        },
        "build": {
            "build_hash": f"sha256:{build_hash}" if build_hash else "",
            "hash_algorithm": "sha256",
            "gameplay_module": "Binaries/Win64/UnrealEditor-WS2Gameplay.dll",
            "ui_module_hash": f"sha256:{ui_hash}" if ui_hash else "",
            "git_commit": git_value(root, "rev-parse", "HEAD"),
            "git_branch": git_value(root, "rev-parse", "--abbrev-ref", "HEAD"),
            "git_dirty": bool(git_value(root, "status", "--porcelain")),
            "project_version": read_project_version(root),
            "engine_version": engine_match.group(1).strip() if engine_match else "",
            "build_config": config_match.group(1) if config_match else "",
            "target": "WiesbadenSurvivors2Editor",
        },
        "resolution": {
            "width": EXPECTED_WIDTH,
            "height": EXPECTED_HEIGHT,
            "match": resolution_ok,
        },
        "runs": {"fire_rate": fire, "reload": reload},
        "images": images,
        "command_line": fire["command_line"],
        "checks": checks,
    }
    return manifest


def write_markdown(manifest: dict, path: Path) -> None:
    fire = manifest["runs"]["fire_rate"]
    reload = manifest["runs"].get("reload") or {}
    images = manifest["images"]
    build = manifest["build"]
    recoil = manifest["change"].get("recoil") or {}
    baseline = fire.get("baseline") or {}
    lines = [
        "# WS2 Gunplay Fire-Rate Evidence",
        "",
        f"- Status: **{manifest['status']}**",
        "- Element: frame-rate independent fire rate, TTK and recoil bloom",
        f"- Before: {manifest['change']['before']}",
        f"- After: {manifest['change']['after']}",
        f"- Build hash: `{build['build_hash']}`",
        f"- Git commit: `{build['git_commit']}` (branch `{build['git_branch']}`, dirty: `{build['git_dirty']}`)",
        f"- Project version: `{build['project_version']}`",
        f"- Engine: `{build['engine_version']}`",
        f"- Resolution: {manifest['resolution']['width']}x{manifest['resolution']['height']}",
        f"- Weapon: {fire['weapon']}; interval {fmt(fire['interval'], '.6f')} s; tolerance {fmt(fire['tolerance'], '.2f')}",
        f"- Environment: {fire.get('environment', '')}",
        f"- Shots: {fire['shots_recorded']} recorded, {fire['shots_reported']} reported; raw mean {fmt(fire['mean_interval'], '.6f')} s (steady {fmt(fire['steady_mean'], '.6f')} s over {fire['steady_intervals']} intervals, {fire['skipped_intervals']} skipped) at {fmt(fire['fps'], '.1f')} FPS ({fmt(fire['frame_ms'], '.2f')} ms render frame)",
        f"- Pre-fix model: {fmt(fire['before_interval'], '.6f')} s at a {fmt(1000.0 * (fire['game_step'] or 0.0), '.1f')} ms game step ({fmt(fire['drift_percent'], '.2f')}% drift)",
        f"- Implied TTK: {fmt(fire['implied_ttk'], '.3f')} s (pre-fix {fmt(fire['before_ttk'], '.3f')} s)",
        f"- Trace: `{fire['trace']}`",
        f"- Render log: `{fire['render_log']}`",
        "",
        "## Images",
        "",
    ]
    for image in images:
        lines.append(f"- `{image['role']}` (`{image['path']}`) {image['width']}x{image['height']} sha256 `{image['sha256']}`")
    lines += [
        "",
        "## Recoil bloom",
        "",
        f"- Baseline: {recoil.get('before', '')}",
        f"- After: {recoil.get('after', '')}",
        f"- Baseline trace: `{baseline.get('trace', '')}`",
        f"- Baseline environment: {baseline.get('environment', '')}",
        "",
        "## Reload evidence (previous pass)",
        "",
        f"- Status: **{reload.get('status', 'missing')}**",
        f"- Build hash: `{(reload.get('build') or {}).get('build_hash', '')}`",
        f"- Image: `{(reload.get('image') or {}).get('path', '')}`",
        f"- Trace: `{reload.get('trace', '')}`",
        "",
        "## Checks",
        "",
        "| Check | Result |",
        "|---|---|",
    ]
    for check in manifest["checks"]:
        lines.append(f"| {check['name']} | {'PASS' if check['pass'] else 'FAIL'} |")
    lines.append("")
    path.write_text("\n".join(lines), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--log", type=Path, default=Path("Build/gunplay_evidence/fire_rate.trace"))
    parser.add_argument("--run-log", type=Path, default=Path("Build/gunplay_evidence/fire_rate_run.log"))
    parser.add_argument(
        "--image",
        type=Path,
        action="append",
        default=[
            Path("Build/gunplay_evidence/fire_rate_a.png"),
            Path("Build/gunplay_evidence/fire_rate_b.png"),
        ],
    )
    parser.add_argument(
        "--reload-manifest", type=Path, default=Path("Build/gunplay_evidence/manifest.json")
    )
    parser.add_argument(
        "--baseline-trace",
        type=Path,
        default=Path("Build/gunplay_evidence/fire_rate_baseline.trace"),
    )
    args = parser.parse_args()

    root = args.root.resolve()
    log_path = (root / args.log).resolve() if not args.log.is_absolute() else args.log
    run_log_path = (root / args.run_log).resolve() if not args.run_log.is_absolute() else args.run_log
    reload_manifest = (
        (root / args.reload_manifest).resolve()
        if not args.reload_manifest.is_absolute()
        else args.reload_manifest
    )
    baseline_trace = (
        (root / args.baseline_trace).resolve()
        if not args.baseline_trace.is_absolute()
        else args.baseline_trace
    )
    image_paths = [(root / image).resolve() if not image.is_absolute() else image for image in args.image]
    if not log_path.exists():
        print(f"missing proof log: {log_path}", file=sys.stderr)
        return 2

    manifest = build_manifest(root, log_path, run_log_path, image_paths, reload_manifest, baseline_trace)
    out_dir = log_path.parent
    (out_dir / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    write_markdown(manifest, out_dir / "manifest.md")
    print(f"{manifest['status']} -> {out_dir / 'manifest.json'}")
    return 0 if manifest["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
