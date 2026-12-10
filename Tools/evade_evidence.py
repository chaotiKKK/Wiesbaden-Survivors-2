#!/usr/bin/env python3
"""Build the evade-proof evidence manifest from a rendered proof run.

The proof writes one image per case and logs one EVADE PROOF RESULT line per
case. This tool hashes those images, records the build that produced them, and
writes Build/evade_evidence/manifest.json plus a short Markdown summary.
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

CASE_ORDER = ["open", "wall_clip", "blocked", "cooldown", "runner_hold", "runner_escape"]


def case_images(case: str) -> list[tuple[str, str]]:
    if case == "open":
        return [("first", "evade_first.png"), ("second", "evade_second.png"), ("expiry", "evade_expiry.png")]
    return [("case", f"evade_case_{case}.png")]


def parse_result(line: str) -> dict:
    match = re.search(r"EVADE PROOF RESULT mode=(\S+) case=(\S+) result=(\S+) reason=(\S+) (.*)", line)
    if not match:
        raise ValueError(f"unreadable EVADE PROOF RESULT: {line}")
    mode, case, result, reason, rest = match.groups()
    fields: dict = {"mode": mode, "case": case, "result": result, "reason": reason}
    for key, value in re.findall(r"(\w+)=([^\s]+)", rest):
        if re.fullmatch(r"-?\d+", value):
            fields[key] = int(value)
        elif re.fullmatch(r"-?\d+\.\d+", value):
            fields[key] = float(value)
        else:
            fields[key] = value
    return fields


def hud_state(proof: dict) -> dict:
    return {
        "hp": proof.get("hp"),
        "evade_active": proof.get("active"),
        "evade_cooldown": proof.get("initialCooldown"),
        "adrenaline_seconds": proof.get("surgeNow"),
        "distance": proof.get("distance"),
        "lateral": proof.get("lateral"),
        "blocked_during_evade": proof.get("blocked"),
        "late_hit": proof.get("late"),
        "vulnerable_after_evade": proof.get("vulnerable"),
        "second_hit": proof.get("second"),
        "surge_expired": proof.get("expired"),
        "surge_first": proof.get("surgeFirst"),
        "surge_repeat": proof.get("surgeRepeat"),
        "surge_after": proof.get("surgeAfter"),
        "runner_serial": proof.get("serial"),
        "runner_margin": proof.get("finalMargin"),
    }


def build_manifest(root: Path, log_path: Path) -> dict:
    text = log_path.read_text(encoding="utf-8", errors="replace")
    hud_shot_line = next((line for line in text.splitlines() if "EVADE HUD SHOT index=1 " in line), "")
    hud_shot = dict(re.findall(r"(\w+)=([^\s]+)", hud_shot_line)) if hud_shot_line else {}
    results: dict[str, dict] = {}
    for line in text.splitlines():
        if "EVADE PROOF RESULT " in line:
            proof = parse_result(line)
            results[proof["case"]] = proof

    summary_match = re.search(r"EVADE PROOF SUMMARY cases=(\d+) result=(\S+)", text)
    summary = (
        {"cases": int(summary_match.group(1)), "result": summary_match.group(2)}
        if summary_match
        else {"cases": 0, "result": "MISSING"}
    )
    hud_summary_match = re.search(r"EVADE HUD SUMMARY .*", text)
    command_match = re.search(r'Metadata set : commandline="[^"]*" (.*)', text) or re.search(
        r"LogInit: Command Line: (.*)", text
    )
    engine_match = re.search(r'engineversion="([^"]+)"', text)
    config_match = re.search(r'Metadata set : config="([^"]+)"', text)

    image_dir = log_path.parent
    cases: list[dict] = []
    all_images: list[dict] = []
    resolution_mismatch = False
    missing_images: list[str] = []
    for case in CASE_ORDER:
        proof = results.get(case, {"case": case, "result": "MISSING", "reason": "missing_result"})
        images: list[dict] = []
        for role, filename in case_images(case):
            path = image_dir / filename
            if not path.exists():
                missing_images.append(path.relative_to(root).as_posix())
                continue
            entry = image_entry(root, path, role)
            images.append(entry)
            all_images.append(entry)
            if entry["width"] != EXPECTED_WIDTH or entry["height"] != EXPECTED_HEIGHT:
                resolution_mismatch = True
        state = hud_state(proof)
        if case == "open" and hud_shot:
            for key, out_key, cast in (
                ("hp", "hp", float),
                ("active", "evade_active", int),
                ("cooldown", "evade_cooldown", float),
                ("hud", "adrenaline_seconds", float),
            ):
                if key in hud_shot:
                    try:
                        state[out_key] = cast(hud_shot[key])
                    except ValueError:
                        pass
        cases.append(
            {
                "case": case,
                "result": proof.get("result"),
                "reason": proof.get("reason"),
                "hud_state": state,
                "proof": proof,
                "primary_image": images[0]["path"] if images else "",
                "images": images,
            }
        )

    gameplay_dll = root / "Binaries" / "Win64" / "UnrealEditor-WS2Gameplay.dll"
    ui_dll = root / "Binaries" / "Win64" / "UnrealEditor-WS2UI.dll"
    build_hash = sha256_file(gameplay_dll) if gameplay_dll.exists() else ""
    ui_hash = sha256_file(ui_dll) if ui_dll.exists() else ""
    status = (
        "PASS"
        if summary["result"] == "PASS"
        and summary["cases"] == len(CASE_ORDER)
        and all(item["result"] == "PASS" for item in cases)
        and not missing_images
        and not resolution_mismatch
        else "FAIL"
    )

    manifest = {
        "schema": "ws2.evade-evidence.v1",
        "generated_at": dt.datetime.now(dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "status": status,
        "build": {
            "build_hash": f"sha256:{build_hash}" if build_hash else "",
            "hash_algorithm": "sha256",
            "gameplay_module": "Binaries/Win64/UnrealEditor-WS2Gameplay.dll",
            "ui_module_hash": f"sha256:{ui_hash}" if ui_hash else "",
            "git_commit": git_value(root, "rev-parse", "HEAD"),
            "git_branch": git_value(root, "rev-parse", "--abbrev-ref", "HEAD"),
            "git_dirty": bool(git_value(root, "status", "--porcelain")),
            "project_version": read_project_version(root),
            "engine_version": engine_match.group(1) if engine_match else "",
            "build_config": config_match.group(1) if config_match else "",
            "target": "WiesbadenSurvivors2Editor",
        },
        "resolution": {
            "width": EXPECTED_WIDTH,
            "height": EXPECTED_HEIGHT,
            "match": not resolution_mismatch,
        },
        "proof": summary,
        "command_line": command_match.group(1) if command_match else "",
        "run_log": log_path.relative_to(root).as_posix(),
        "open_hud_summary": hud_summary_match.group(0) if hud_summary_match else "",
        "cases": cases,
        "images": all_images,
        "missing_images": missing_images,
    }
    return manifest


def write_markdown(manifest: dict, path: Path) -> None:
    build = manifest["build"]
    lines = [
        "# WS2 Evade Proof Evidence",
        "",
        f"- Status: **{manifest['status']}**",
        f"- Build hash: `{build['build_hash']}`",
        f"- Git commit: `{build['git_commit']}` (branch `{build['git_branch']}`, dirty: `{build['git_dirty']}`)",
        f"- Project version: `{build['project_version']}`",
        f"- Engine: `{build['engine_version']}`",
        f"- Resolution: {manifest['resolution']['width']}x{manifest['resolution']['height']}",
        f"- Proof: {manifest['proof']['cases']} cases, result {manifest['proof']['result']}",
        f"- Run log: `{manifest['run_log']}`",
        "",
        "| Case | Result | Reason | HP | Evade cooldown | Adrenalin | Image | SHA-256 |",
        "|---|---|---|---:|---:|---:|---|---|",
    ]
    for item in manifest["cases"]:
        images = item["images"]
        image = images[0] if images else {"path": "", "sha256": ""}
        hud = item["hud_state"]
        lines.append(
            "| {case} | {result} | {reason} | {hp} | {cooldown} | {adrenaline} | `{image}` | `{sha}` |".format(
                case=item["case"],
                result=item["result"],
                reason=item["reason"],
                hp=hud.get("hp"),
                cooldown=hud.get("evade_cooldown"),
                adrenaline=hud.get("adrenaline_seconds"),
                image=image["path"],
                sha=image["sha256"],
            )
        )
    lines += [
        "",
        "The JSON manifest holds every image hash and the full proof fields.",
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--log", type=Path, default=None)
    parser.add_argument("--out-dir", type=Path, default=None)
    args = parser.parse_args()

    root = args.root.resolve()
    log_path = (args.log or root / "Build" / "evade_evidence" / "evade_run.log").resolve()
    out_dir = (args.out_dir or root / "Build" / "evade_evidence").resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    if not log_path.exists():
        print(f"missing proof log: {log_path}", file=sys.stderr)
        return 1

    manifest = build_manifest(root, log_path)
    json_path = out_dir / "manifest.json"
    md_path = out_dir / "manifest.md"
    json_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    write_markdown(manifest, md_path)
    print(f"status={manifest['status']} cases={manifest['proof']['cases']}")
    print(json_path)
    print(md_path)
    return 0 if manifest["status"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
