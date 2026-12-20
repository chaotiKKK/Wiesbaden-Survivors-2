"""Reproducible boss-balance recheck for wave 5 (bergbahn).

Usage:
    python Tools/run_boss_balance_proofs.py OUT_DIR [--ue-root UE_ROOT]

The runner writes every log into OUT_DIR and exits 0 only when all checks pass:

  * editor build (Build.bat)
  * 20-wave campaigns: Bollwerk/ranged seed 81201, Petra/melee seed 2026
  * trace analysis + blink trace (landing distance and minimum distance)
  * ranged proofs: shooter (5 cases), enemy cover/aim (9 cases)
  * automation: WS2.Update and WS2.Combat.Boss
  * Tools/check_cpp_balance.py, check_wave_balance.py, check_progression.py
  * isolated Petra-vs-bulwark measurement and control with Bergbahn phases
    changed temporarily in Content/Data/bosses.json and restored byte-for-byte

OUT_DIR receives machine-written logs, summary.json and EVIDENCE.txt.  Build/
artifacts stay outside git; pass any output directory you want.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
from collections import Counter
from contextlib import contextmanager
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UPROJECT = ROOT / "WiesbadenSurvivors2.uproject"
BOSSES_JSON = ROOT / "Content" / "Data" / "bosses.json"
TOOLS = ROOT / "Tools"
DEFAULT_UE_ROOTS = (
    Path("D:/Epic-Unreal/UE_5.9"),
    Path("F:/Epic-Unreal/UE_5.9"),
    Path("C:/Program Files/Epic Games/UE_5.9"),
)

CAMPAIGN_TIMEOUT = 360
BUILD_TIMEOUT = 1800
PROOF_TIMEOUT = 180
AUTOMATION_TIMEOUT = 300
SCRIPT_TIMEOUT = 180


def find_ue_root(explicit):
    requested = explicit or os.environ.get("UE_ROOT") or os.environ.get("WS2_UE_ROOT")
    candidates = [Path(requested)] if requested else list(DEFAULT_UE_ROOTS)
    for candidate in candidates:
        if (candidate / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe").is_file() \
                and (candidate / "Engine" / "Binaries" / "Win64" / "UnrealEditor.exe").is_file() \
                and (candidate / "Engine" / "Build" / "BatchFiles" / "Build.bat").is_file():
            return candidate.resolve()
    raise SystemExit(
        "FAIL Unreal Engine 5.9 not found. Pass --ue-root <path> or set UE_ROOT. "
        "Tried: " + ", ".join(str(c) for c in candidates)
    )


def command_text(command):
    return " ".join('"%s"' % part if " " in str(part) else str(part) for part in command)


def write_text(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


def read_text(path):
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def run_command(command, log_path, timeout, commands_log):
    log_path.parent.mkdir(parents=True, exist_ok=True)
    with commands_log.open("a", encoding="utf-8", newline="\n") as handle:
        handle.write("$ %s\n" % command_text(command))
    started = time.monotonic()
    timed_out = False
    with log_path.open("w", encoding="utf-8", errors="replace", newline="\n") as log:
        log.write("$ %s\n" % command_text(command))
        log.flush()
        try:
            completed = subprocess.run(
                command,
                cwd=str(ROOT),
                stdout=log,
                stderr=subprocess.STDOUT,
                timeout=timeout,
                shell=False,
            )
            returncode = completed.returncode
        except subprocess.TimeoutExpired:
            timed_out = True
            returncode = -1
            log.write("\nTIMEOUT after %ss\n" % timeout)
    return {
        "returncode": returncode,
        "timed_out": timed_out,
        "elapsed_s": round(time.monotonic() - started, 1),
    }


def git_head():
    try:
        completed = subprocess.run(
            ["git", "rev-parse", "HEAD"], cwd=str(ROOT), capture_output=True, text=True, timeout=15
        )
        if completed.returncode == 0:
            return completed.stdout.strip()
    except (OSError, subprocess.SubprocessError):
        pass
    return "unknown"


def git_path_clean(rel_path):
    """True/False when git can compare rel_path with HEAD, None when git is unavailable."""
    try:
        completed = subprocess.run(
            ["git", "diff", "--quiet", "HEAD", "--", rel_path],
            cwd=str(ROOT), capture_output=True, timeout=15,
        )
        if completed.returncode == 0:
            return True
        if completed.returncode == 1:
            return False
    except (OSError, subprocess.SubprocessError):
        pass
    return None


def trace_payload_lines(trace_path):
    lines = []
    for raw in read_text(trace_path).splitlines():
        marker = raw.find("] ")
        lines.append(raw[marker + 2:] if marker >= 0 else raw)
    return lines


def parse_float(pattern, line, default=None):
    match = re.search(pattern, line)
    return float(match.group(1)) if match else default


def parse_int(pattern, line, default=None):
    match = re.search(pattern, line)
    return int(match.group(1)) if match else default


def analyze_trace(trace_path):
    payload = trace_payload_lines(trace_path)
    result = {
        "outcome": None,
        "outcome_line": "",
        "complete": None,
        "death": "",
        "wave5_roster": "",
        "boss_phases": [],
        "boss_abilities": {},
        "boss_patterns": {},
        "shooter_events": {},
        "wave5_damage": {},
        "wave5_damage_total": 0.0,
        "wave5_damage_counts": {},
        "projectile_hits": [],
        "blink_casts": [],
        "blink_skips": [],
        "bulwark_casts": [],
        "shield_breaks": 0,
        "shield_break_times": [],
        "bergbahn_phases": [],
    }
    abilities = Counter()
    patterns = Counter()
    shooter_events = Counter()
    damage = Counter()
    damage_counts = Counter()
    for line in payload:
        if "RUN OUTCOME " in line:
            match = re.search(
                r"RUN OUTCOME run=(\d+) outcome=(\w+) wave=(\d+) kills=(\d+) level=(\d+) "
                r"players=(\d+) materials=(\d+)",
                line,
            )
            if match:
                result["outcome_line"] = line[line.find("RUN OUTCOME "):]
                result["outcome"] = {
                    "run": int(match.group(1)),
                    "outcome": match.group(2),
                    "wave": int(match.group(3)),
                    "kills": int(match.group(4)),
                    "level": int(match.group(5)),
                    "players": int(match.group(6)),
                    "materials": int(match.group(7)),
                }
        if "CAMPAIGN PROOF COMPLETE " in line:
            result["complete"] = {
                "wave": parse_int(r"wave=(\d+)", line),
                "hp": parse_float(r"hp=([0-9.]+)", line),
                "time": parse_float(r"time=([0-9.]+)", line),
            }
        if "DEATH COACH " in line:
            result["death"] = line[line.find("DEATH COACH "):]
        if "COMBAT ROSTER wave=5 " in line:
            result["wave5_roster"] = line[line.find("COMBAT ROSTER wave=5 "):]
        if "BOSS PHASE id=" in line:
            match = re.search(
                r"BOSS PHASE id=(\w+) .*? phase=(\d+) .*? pattern=(\w+) .*? ability=(\w+)"
                r".*? time=([0-9.]+) hp=([0-9.]+)",
                line,
            )
            if match:
                phase = {
                    "boss": match.group(1),
                    "phase": int(match.group(2)),
                    "pattern": match.group(3),
                    "ability": match.group(4),
                    "time": float(match.group(5)),
                    "hp": float(match.group(6)),
                }
                result["boss_phases"].append(phase)
                if phase["boss"] == "bergbahn":
                    result["bergbahn_phases"].append(phase)
        if "BOSS ABILITY boss=" in line:
            ability = re.search(r"ability=(\w+)", line)
            if ability:
                abilities[ability.group(1)] += 1
            blink = re.search(r"ability=blink\b", line)
            if blink and "skipped=" not in line:
                cast = {
                    "line": line[line.find("BOSS ABILITY "):],
                    "boss": (re.search(r"boss=(\w+)", line) or [None, ""])[1],
                    "phase": parse_int(r"phase=(\d+)", line),
                    "time": parse_float(r"time=([0-9.]+)", line),
                    "moved": parse_float(r"moved=([0-9.]+)", line),
                    "landingDistance": parse_float(r"landingDistance=([0-9.]+)", line),
                    "minLanding": parse_float(r"minLanding=([0-9.]+)", line),
                }
                result["blink_casts"].append(cast)
            if "ability=bulwark" in line and "boss=bergbahn" in line:
                result["bulwark_casts"].append({
                    "line": line[line.find("BOSS ABILITY "):],
                    "phase": parse_int(r"phase=(\d+)", line),
                    "time": parse_float(r"time=([0-9.]+)", line),
                    "shield": parse_float(r"shield=([0-9.]+)", line),
                    "maxShield": parse_float(r"maxShield=([0-9.]+)", line),
                    "gained": parse_float(r"gained=([0-9.]+)", line),
                })
        if "skipped=no_safe_landing" in line:
            result["blink_skips"].append(line[line.find("BOSS ABILITY "):])
        if "BOSS SHIELD VISUAL " in line and "state=break" in line:
            result["shield_breaks"] += 1
            break_time = parse_float(r"time=([0-9.]+)", line)
            if break_time is not None:
                result["shield_break_times"].append(break_time)
        if "BOSS WARN RESOLVE " in line:
            pattern = re.search(r"pattern=(\w+)", line)
            shots = re.search(r"shots=(\d+)", line)
            if pattern and shots:
                patterns["%s:%s" % (pattern.group(1), shots.group(1))] += 1
        if "SHOOTER " in line or "SPITTER " in line:
            event = re.search(r"(SHOOTER|SPITTER) ([A-Z]+)", line)
            if event:
                shooter_events["%s %s" % (event.group(1), event.group(2))] += 1
        if "MORTAR " in line:
            event = re.search(r"MORTAR ([A-Z]+)", line)
            if event:
                shooter_events["MORTAR %s" % event.group(1)] += 1
        if "PLAYER DAMAGE " in line:
            damage_match = re.search(r"PLAYER DAMAGE .*?kind=(\w+) wave=(\d+) taken=([0-9.]+)", line)
            if damage_match and damage_match.group(2) == "5":
                kind = damage_match.group(1)
                amount = float(damage_match.group(3))
                damage[kind] += amount
                damage_counts[kind] += 1
                if kind == "projectile":
                    result["projectile_hits"].append(amount)
    result["boss_abilities"] = dict(abilities)
    result["boss_patterns"] = dict(patterns)
    result["shooter_events"] = dict(shooter_events)
    result["wave5_damage"] = {k: round(v, 3) for k, v in sorted(damage.items())}
    result["wave5_damage_total"] = round(sum(damage.values()), 3)
    result["wave5_damage_counts"] = dict(damage_counts)
    result["projectile_hits"] = [round(v, 3) for v in result["projectile_hits"]]
    return result


def format_analysis(label, analysis):
    outcome = analysis["outcome_line"] or "?"
    complete = analysis["complete"]
    complete_text = (
        "wave=%d hp=%.2f time=%.3f" % (complete["wave"], complete["hp"], complete["time"])
        if complete else "?"
    )
    phases = [
        (p["boss"], p["phase"], p["pattern"], p["ability"], p["time"], p["hp"])
        for p in analysis["boss_phases"]
    ]
    blink = analysis["blink_casts"]
    moved = [c["moved"] for c in blink if c["moved"] is not None]
    measured = [
        c for c in blink if c["landingDistance"] is not None and c["minLanding"] is not None
    ]
    smallest = min(measured, key=lambda c: c["landingDistance"]) if measured else None
    margins = [c["landingDistance"] - c["minLanding"] for c in measured]
    minimum = [c["minLanding"] for c in blink if c["minLanding"] is not None]
    total = analysis.get("wave5_damage_total", round(sum(analysis["wave5_damage"].values()), 3))
    shares = {
        k: round(100.0 * v / total, 2) if total else 0.0
        for k, v in analysis["wave5_damage"].items()
    }
    lines = [
        "=== %s ===" % label,
        "outcome: %s" % outcome,
        "complete: %s" % complete_text,
        "death: %s" % (analysis["death"] or "?"),
        "wave5 roster: %s" % (analysis["wave5_roster"] or "?"),
        "boss phases: %s" % phases,
        "boss abilities: %s" % analysis["boss_abilities"],
        "boss patterns: %s" % analysis["boss_patterns"],
        "shooter events: %s" % analysis["shooter_events"],
        "wave5 damage: %s total=%s counts=%s shares%%=%s" % (
            analysis["wave5_damage"], total, analysis["wave5_damage_counts"], shares
        ),
        "projectile hits: count=%d sum=%.3f" % (
            len(analysis["projectile_hits"]), sum(analysis["projectile_hits"])
        ),
        "blink: casts=%d skipped=%d missing_landing_metric=%d unsafe_landing=%d "
        "min_moved=%s min_landingDistance=%s min_landing_required=%s min_margin=%s "
        "min_required_global=%s" % (
            len(blink), len(analysis["blink_skips"]),
            sum(1 for c in blink if c["landingDistance"] is None or c["minLanding"] is None),
            sum(1 for c in measured if c["landingDistance"] + 0.5 < c["minLanding"]),
            min(moved) if moved else "?",
            smallest["landingDistance"] if smallest else "?",
            smallest["minLanding"] if smallest else "?",
            round(min(margins), 3) if margins else "?",
            min(minimum) if minimum else "?",
        ),
    ]
    return "\n".join(lines)


def campaign_args(hero, strategy, seed, label, out_dir, saved_suffix):
    trace = out_dir / ("%s.trace" % label)
    log = out_dir / ("%s.log" % label)
    stdout = out_dir / ("%s.stdout.log" % label)
    command = [
        None,  # filled with editor-cmd path
        str(UPROJECT),
        "L_Arena?autostart=1?arena=kurpark?hero=%s" % hero,
        "-game", "-nullrhi", "-unattended", "-nosound", "-nosplash",
        "-saveddirsuffix=%s" % saved_suffix,
        "-abslog=%s" % log,
        "-ws2invuln=0",
        "-ws2campaignproof", "-ws2campaignproofmove", "-ws2campaignproofevade",
        "-ws2campaignproofdeterministic", "-ws2campaignprooffixedhz=60",
        "-ws2campaignproofrunseed=%d" % seed,
        "-ws2hero=%s" % hero,
        "-ws2campaignproofstrategy=%s" % strategy,
        "-ws2campaignproofwaves=20",
        "-ws2shot=-1",
        "-ws2trace=%s" % trace,
        "-ws2wavecadencetrace=1", "-ws2damagetrace=1", "-ws2combattrace",
    ]
    if strategy == "melee":
        command += ["-ws2prooforbitang=2.0", "-ws2prooforbitradius=220", "-ws2proofbossorbitang=2.0"]
    return command, log, trace, stdout


def run_campaign(ue_root, out_dir, label, hero, strategy, seed, commands_log, expected_outcome):
    suffix = "ws2bossproof_%d_%s_%d" % (os.getpid(), label, int(time.time() * 1000))
    saved_dir = ROOT / ("Saved_%s" % suffix)
    command, log, trace, stdout = campaign_args(hero, strategy, seed, label, out_dir, suffix)
    command[0] = str(ue_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe")
    try:
        run = run_command(command, stdout, CAMPAIGN_TIMEOUT, commands_log)
    finally:
        if saved_dir.exists():
            shutil.rmtree(saved_dir, ignore_errors=True)
    analysis = analyze_trace(trace) if trace.is_file() else None
    outcome = analysis["outcome"] if analysis else None
    ok = (
        run["returncode"] == 0
        and not run["timed_out"]
        and outcome is not None
        and outcome["outcome"] == expected_outcome[0]
        and outcome["wave"] == expected_outcome[1]
        and not saved_dir.exists()
    )
    return {
        "ok": ok,
        "run": run,
        "outcome": outcome,
        "analysis": analysis,
        "trace": trace.name,
        "log": log.name,
        "stdout": stdout.name,
        "saved_dir_removed": not saved_dir.exists(),
    }


def run_build(ue_root, out_dir, commands_log):
    log = out_dir / "editor_build.log"
    build_bat = ue_root / "Engine" / "Build" / "BatchFiles" / "Build.bat"
    command = [
        str(build_bat), "WiesbadenSurvivors2Editor", "Win64", "Development",
        "-Project=%s" % UPROJECT, "-WaitMutex",
    ]
    if os.name == "nt":
        command = ["cmd.exe", "/c"] + command
    run = run_command(command, log, BUILD_TIMEOUT, commands_log)
    text = read_text(log)
    succeeded = "Result: Succeeded" in text or "BUILD SUCCESSFUL" in text
    return {
        "ok": run["returncode"] == 0 and not run["timed_out"] and succeeded,
        "run": run,
        "succeeded": succeeded,
        "log": log.name,
    }


def run_ranged_proofs(ue_root, out_dir, commands_log):
    ranged_dir = out_dir / "ranged"
    ranged_dir.mkdir(parents=True, exist_ok=True)
    editor = str(ue_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe")
    base = [
        editor, str(UPROJECT), "L_Arena?autostart=1?arena=warmerdamm?hero=leonidas",
        "-game", "-nullrhi", "-unattended", "-nosound", "-nosplash", "-nop4",
        "-ws2nofocuspause",
    ]
    shooter_log = ranged_dir / "shooter.log"
    shooter_stdout = ranged_dir / "shooter.stdout.log"
    shooter_trace = ranged_dir / "shooter.trace"
    run_shooter = run_command(
        base + [
            "-ws2shooterproof=1", "-ws2shootertrace=1", "-ws2quit=40",
            "-ws2trace=%s" % shooter_trace, "-abslog=%s" % shooter_log,
        ],
        shooter_stdout, PROOF_TIMEOUT, commands_log,
    )
    shooter_lines = trace_payload_lines(shooter_trace)
    shooter_summary = next((l for l in shooter_lines if l.startswith("SHOOTER PROOF SUMMARY ")), "")
    shooter_ok = (
        run_shooter["returncode"] == 0 and not run_shooter["timed_out"]
        and "cases=5 result=PASS" in shooter_summary
    )
    cover_log = ranged_dir / "cover_clean.log"
    cover_stdout = ranged_dir / "cover_clean.stdout.log"
    cover_trace = ranged_dir / "cover_clean.trace"
    run_cover = run_command(
        base + [
            "-ws2enemycoverproof", "-ws2quit=25",
            "-ws2trace=%s" % cover_trace, "-abslog=%s" % cover_log,
        ],
        cover_stdout, PROOF_TIMEOUT, commands_log,
    )
    cover_lines = trace_payload_lines(cover_trace)
    aim_result = next((l for l in cover_lines if l.startswith("ENEMY AIM PROOF RESULT ")), "")
    cover_result = next((l for l in cover_lines if l.startswith("ENEMY COVER PROOF RESULT ")), "")
    cases = [l for l in cover_lines if " PROOF CASE " in l]
    cases_pass = sum(1 for l in cases if "result=PASS" in l)
    cases_fail = [l for l in cases if "result=PASS" not in l]
    cover_ok = (
        run_cover["returncode"] == 0 and not run_cover["timed_out"]
        and "result=PASS" in aim_result and "result=PASS" in cover_result
        and len(cases) == 9 and cases_pass == 9 and not cases_fail
    )
    return {
        "ok": shooter_ok and cover_ok,
        "shooter": {
            "ok": shooter_ok, "run": run_shooter, "summary": shooter_summary,
            "trace": "ranged/%s" % shooter_trace.name, "log": "ranged/%s" % shooter_log.name,
        },
        "cover": {
            "ok": cover_ok, "run": run_cover, "summary": cover_result, "aim": aim_result,
            "cases": len(cases), "passed": cases_pass,
            "trace": "ranged/%s" % cover_trace.name, "log": "ranged/%s" % cover_log.name,
        },
    }


def parse_automation_log(text):
    completed = re.findall(
        r"Test Completed\. Result=\{(\w+)\} Name=\{[^}]+\} Path=\{([^}]+)\}", text
    )
    queue = re.search(r"Automation Test Queue Empty (\d+) tests performed", text)
    tests = {path: result for result, path in completed}
    return {
        "completed": len(completed),
        "success": sum(1 for result, _ in completed if result == "Success"),
        "failures": [path for result, path in completed if result != "Success"],
        "performed": int(queue.group(1)) if queue else None,
        "tests": tests,
        "missing_required": [],
    }


def run_automation(ue_root, out_dir, test_filter, log_name, commands_log, required_tests=()):
    log = out_dir / log_name
    editor_cmd = str(ue_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe")
    command = [
        editor_cmd, str(UPROJECT), "-NullRHI", "-unattended", "-NoSound", "-nop4",
        "-ForceLogFlush", "-stdout", "-FullStdOutLogOutput",
        "-ExecCmds=Automation RunTests %s" % test_filter,
        "-TestExit=Automation Test Queue Empty",
    ]
    run = run_command(command, log, AUTOMATION_TIMEOUT, commands_log)
    parsed = parse_automation_log(read_text(log))
    parsed["missing_required"] = [
        path for path in required_tests if parsed["tests"].get(path) != "Success"
    ]
    ok = (
        run["returncode"] == 0 and not run["timed_out"]
        and parsed["performed"] is not None and parsed["performed"] > 0
        and parsed["success"] == parsed["performed"] == parsed["completed"]
        and not parsed["failures"]
        and not parsed["missing_required"]
    )
    return {"ok": ok, "run": run, "parsed": parsed, "log": log.name}


def run_python_check(script_name, out_dir, commands_log, expect_balanced=False):
    log = out_dir / script_name.replace(".py", ".log")
    command = [sys.executable, str(TOOLS / script_name)]
    run = run_command(command, log, SCRIPT_TIMEOUT, commands_log)
    text = read_text(log)
    balanced = any(line.strip() == "balanced" for line in text.splitlines())
    ok = run["returncode"] == 0 and not run["timed_out"]
    if expect_balanced:
        ok = ok and balanced
    return {"ok": ok, "run": run, "balanced": balanced if expect_balanced else None, "log": log.name}


def blink_summary(analyses):
    all_casts = []
    skips = []
    for label, analysis in analyses.items():
        for cast in analysis["blink_casts"]:
            item = dict(cast)
            item["campaign"] = label
            all_casts.append(item)
        for skip in analysis["blink_skips"]:
            item = {"campaign": label, "line": skip}
            skips.append(item)
    bergbahn = [c for c in all_casts if c["boss"] == "bergbahn" and c["phase"] == 3]
    measured = [c for c in all_casts if c["landingDistance"] is not None and c["minLanding"] is not None]
    smallest = min(measured, key=lambda c: c["landingDistance"]) if measured else None
    bergbahn_measured = [
        c for c in bergbahn if c["landingDistance"] is not None and c["minLanding"] is not None
    ]
    smallest_p3 = (
        min(bergbahn_measured, key=lambda c: c["landingDistance"]) if bergbahn_measured else None
    )
    margins = [c["landingDistance"] - c["minLanding"] for c in measured]
    margins_p3 = [c["landingDistance"] - c["minLanding"] for c in bergbahn_measured]
    return {
        "casts": len(all_casts),
        "skipped": len(skips),
        "min_moved": min((c["moved"] for c in all_casts if c["moved"] is not None), default=None),
        "min_landingDistance": smallest["landingDistance"] if smallest else None,
        "min_landing_required": smallest["minLanding"] if smallest else None,
        "min_margin": round(min(margins), 3) if margins else None,
        "min_required_global": min((c["minLanding"] for c in measured), default=None),
        "missing_landing_metric": sum(
            1 for c in all_casts if c["landingDistance"] is None or c["minLanding"] is None
        ),
        "unsafe_landing": sum(
            1 for c in measured if c["landingDistance"] + 0.5 < c["minLanding"]
        ),
        "bergbahn_phase3_casts": len(bergbahn),
        "bergbahn_phase3_min_landingDistance": (
            smallest_p3["landingDistance"] if smallest_p3 else None
        ),
        "bergbahn_phase3_min_landing_required": smallest_p3["minLanding"] if smallest_p3 else None,
        "bergbahn_phase3_min_required": min(
            (c["minLanding"] for c in bergbahn if c["minLanding"] is not None), default=None
        ),
        "bergbahn_phase3_min_margin": round(min(margins_p3), 3) if margins_p3 else None,
        "all_casts": all_casts,
        "skip_lines": skips,
    }


def write_blink_trace(out_dir, summary, analyses):
    lines = [
        "BLINK TRACE SUMMARY",
        "casts=%d skipped=%d missing_landing_metric=%d unsafe_landing=%d" % (
            summary["casts"], summary["skipped"], summary["missing_landing_metric"],
            summary["unsafe_landing"],
        ),
        "min_moved=%s min_landingDistance=%s min_landing_required=%s min_margin=%s "
        "min_required_global=%s" % (
            summary["min_moved"], summary["min_landingDistance"],
            summary["min_landing_required"], summary["min_margin"],
            summary["min_required_global"],
        ),
        "bergbahn_phase3_casts=%d min_landingDistance=%s min_landing_required=%s min_margin=%s" % (
            summary["bergbahn_phase3_casts"], summary["bergbahn_phase3_min_landingDistance"],
            summary["bergbahn_phase3_min_landing_required"],
            summary["bergbahn_phase3_min_margin"],
        ),
        "",
    ]
    for label in analyses:
        lines.append("=== %s ===" % label)
        for cast in summary["all_casts"]:
            if cast["campaign"] == label:
                lines.append(cast["line"])
        for skip in summary["skip_lines"]:
            if skip["campaign"] == label:
                lines.append(skip["line"])
        lines.append("")
    write_text(out_dir / "blink_trace.txt", "\n".join(lines))


@contextmanager
def override_bergbahn_abilities(out_dir, abilities, label):
    clean_before = git_path_clean("Content/Data/bosses.json")
    if clean_before is False:
        raise RuntimeError(
            "Content/Data/bosses.json differs from HEAD; restore it first "
            "(git checkout -- Content/Data/bosses.json)"
        )
    original_bytes = BOSSES_JSON.read_bytes()
    original_sha = hashlib.sha256(original_bytes).hexdigest()
    backup_path = out_dir / "bulwark_ablation" / "bosses.json.orig"
    backup_path.parent.mkdir(parents=True, exist_ok=True)
    backup_path.write_bytes(original_bytes)
    original_text = original_bytes.decode("utf-8")
    start_match = re.search(r'"id"\s*:\s*"bergbahn"', original_text)
    if not start_match:
        raise RuntimeError("bergbahn not found in %s" % BOSSES_JSON)
    next_match = re.search(r'"id"\s*:\s*"', original_text[start_match.end():])
    block_end = start_match.end() + next_match.start() if next_match else len(original_text)
    block = original_text[start_match.start():block_end]
    replacement = iter(abilities)

    def replace_ability(match):
        try:
            ability = next(replacement)
        except StopIteration as exc:
            raise RuntimeError("too many ability fields in bergbahn phase block") from exc
        return match.group(1) + ability + match.group(2)

    new_block, count = re.subn(r'("ability"\s*:\s*")[^"]*(")', replace_ability, block)
    if count != len(abilities):
        raise RuntimeError("expected %d bergbahn abilities, changed %d" % (len(abilities), count))
    new_text = original_text[:start_match.start()] + new_block + original_text[block_end:]
    restore_ok = False
    try:
        BOSSES_JSON.write_bytes(new_text.encode("utf-8"))
        yield {"original_sha256": original_sha, "label": label}
    finally:
        BOSSES_JSON.write_bytes(original_bytes)
        restored = BOSSES_JSON.read_bytes()
        restore_ok = restored == original_bytes
        clean_after = git_path_clean("Content/Data/bosses.json")
        clean_label = "clean" if clean_after is True else ("diff" if clean_after is False else "unknown")
        write_text(
            out_dir / "bulwark_ablation" / ("restore_%s.txt" % label),
            "before_sha256=%s\nafter_sha256=%s\nrestored_identical=%d\ngit_diff_clean=%s\n" % (
                original_sha, hashlib.sha256(restored).hexdigest(),
                1 if restore_ok else 0, clean_label,
            ),
        )
        if not restore_ok:
            raise RuntimeError("bosses.json was not restored byte-for-byte after %s" % label)


def summarize_bulwark(analysis):
    casts = analysis["bulwark_casts"]
    initial = None
    pulse_gained = 0.0
    max_shield = None
    if casts:
        initial = round((casts[0]["shield"] or 0.0) - (casts[0]["gained"] or 0.0), 1)
        pulse_gained = round(sum((c["gained"] or 0.0) for c in casts), 1)
        max_shield = max((c["maxShield"] or 0.0) for c in casts)
    pool = round((initial or 0.0) + pulse_gained, 1)
    cast_times = [c["time"] for c in casts if c["time"] is not None]
    first_cast = min(cast_times) if cast_times else None
    break_times = [
        t for t in analysis.get("shield_break_times", [])
        if first_cast is not None and t + 0.001 >= first_cast
    ]
    breaks = len(break_times) if casts else 0
    absorbed = pool if casts and breaks >= len(casts) else None
    total_damage = analysis.get("wave5_damage_total", round(sum(analysis["wave5_damage"].values()), 3))
    return {
        "outcome": analysis["outcome"],
        "outcome_line": analysis["outcome_line"],
        "complete": analysis["complete"],
        "death": analysis["death"],
        "bergbahn_phases": analysis["bergbahn_phases"],
        "bulwark_casts": len(casts),
        "bulwark_cast_times": [c["time"] for c in casts],
        "shield_initial": initial,
        "shield_pulse_gained_total": pulse_gained,
        "shield_pool": pool,
        "shield_max": max_shield,
        "shield_breaks": breaks,
        "shield_break_times": break_times,
        "shield_absorbed": absorbed,
        "wave5_damage": analysis["wave5_damage"],
        "wave5_damage_counts": analysis["wave5_damage_counts"],
        "wave5_damage_total": total_damage,
        "projectile_hits": len(analysis["projectile_hits"]),
    }


def run_bulwark_ablation(ue_root, out_dir, commands_log):
    ablation_dir = out_dir / "bulwark_ablation"
    ablation_dir.mkdir(parents=True, exist_ok=True)
    variants = [
        ("petra_only_bulwark", ["bulwark", "none", "none"], ("defeat", 5)),
        ("petra_no_abilities", ["none", "none", "none"], ("victory", 20)),
    ]
    runs = {}
    restore_ok = True
    for label, abilities, expected in variants:
        with override_bergbahn_abilities(out_dir, abilities, label):
            result = run_campaign(
                ue_root, ablation_dir, label, "petra", "melee", 2026, commands_log, expected
            )
        runs[label] = result
        restored_text = read_text(ablation_dir / ("restore_%s.txt" % label))
        if "restored_identical=1" not in restored_text or "git_diff_clean=diff" in restored_text:
            restore_ok = False
    final_json_clean = git_path_clean("Content/Data/bosses.json")
    if final_json_clean is False:
        restore_ok = False
    only = runs["petra_only_bulwark"]
    control = runs["petra_no_abilities"]
    only_summary = summarize_bulwark(only["analysis"]) if only["analysis"] else {}
    control_summary = summarize_bulwark(control["analysis"]) if control["analysis"] else {}
    only_ok = (
        only["ok"]
        and only_summary.get("bulwark_casts", 0) > 0
        and only_summary.get("shield_breaks", 0) > 0
        and only_summary.get("shield_absorbed") is not None
        and only_summary.get("shield_absorbed", 0) > 0
    )
    control_ok = (
        control["ok"]
        and control_summary.get("bulwark_casts", 0) == 0
        and control_summary.get("outcome") is not None
    )
    lines = [
        "BULWARK ISOLATED MEASUREMENT (Content/Data/bosses.json temporarily changed, restored byte-for-byte)",
        "",
        "=== petra_only_bulwark: bergbahn phases bulwark / none / none ===",
        "outcome: %s" % (only_summary.get("outcome_line") or "?"),
        "death: %s" % (only_summary.get("death") or "?"),
        "bergbahn_phases: %s" % only_summary.get("bergbahn_phases"),
        "bulwark_casts: %s times=%s" % (
            only_summary.get("bulwark_casts"), only_summary.get("bulwark_cast_times")
        ),
        "shield: initial=%s pulse_gained_total=%s maxShield=%s breaks=%s absorbed=%s pool=%s" % (
            only_summary.get("shield_initial"), only_summary.get("shield_pulse_gained_total"),
            only_summary.get("shield_max"), only_summary.get("shield_breaks"),
            only_summary.get("shield_absorbed"), only_summary.get("shield_pool"),
        ),
        "wave5_damage: %s total=%s counts=%s projectile_hits=%s" % (
            only_summary.get("wave5_damage"), only_summary.get("wave5_damage_total"),
            only_summary.get("wave5_damage_counts"), only_summary.get("projectile_hits"),
        ),
        "",
        "=== petra_no_abilities (control): bergbahn phases none / none / none ===",
        "outcome: %s" % (control_summary.get("outcome_line") or "?"),
        "complete: %s" % (
            "%s" % (control["analysis"]["complete"] if control["analysis"] else None)
        ),
        "bergbahn_phases: %s" % control_summary.get("bergbahn_phases"),
        "wave5_damage: %s total=%s counts=%s projectile_hits=%s" % (
            control_summary.get("wave5_damage"), control_summary.get("wave5_damage_total"),
            control_summary.get("wave5_damage_counts"), control_summary.get("projectile_hits"),
        ),
        "",
    ]
    write_text(ablation_dir / "analysis.txt", "\n".join(lines))
    for label, result in runs.items():
        analysis = result["analysis"]
        if analysis:
            write_text(ablation_dir / ("analysis_%s.txt" % label),
                       format_analysis("%s.trace" % label, analysis) + "\n")
    return {
        "ok": only_ok and control_ok and restore_ok,
        "restore_ok": restore_ok,
        "bosses_json_clean": final_json_clean,
        "only_bulwark": {
            "ok": only_ok, "run": only["run"], "summary": only_summary,
            "trace": "bulwark_ablation/%s" % only["trace"],
            "log": "bulwark_ablation/%s" % only["log"],
        },
        "control": {
            "ok": control_ok, "run": control["run"], "summary": control_summary,
            "trace": "bulwark_ablation/%s" % control["trace"],
            "log": "bulwark_ablation/%s" % control["log"],
        },
    }


def build_evidence(out_dir, results, head, all_passed):
    lines = [
        "BOSS BALANCE PROOF EVIDENCE (generated by Tools/run_boss_balance_proofs.py)",
        "git_commit=%s" % head,
        "generated_utc=%s" % time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "overall=%s" % ("PASS" if all_passed else "FAIL"),
        "",
    ]
    build = results["build"]
    lines.append("build: ok=%d succeeded=%d log=editor_build.log" % (
        int(build["ok"]), int(build["succeeded"])
    ))
    for key in ("bollwerk_ranged_81201", "petra_melee_2026"):
        item = results["campaigns"][key]
        outcome = item["outcome"] or {}
        lines.append(
            "campaign %s: ok=%d outcome=%s wave=%s kills=%s level=%s materials=%s trace=%s log=%s" % (
                key, int(item["ok"]), outcome.get("outcome"), outcome.get("wave"),
                outcome.get("kills"), outcome.get("level"), outcome.get("materials"),
                item["trace"], item["log"],
            )
        )
    blink = results["blink"]["summary"]
    lines.append(
        "blink: ok=%d casts=%s skipped=%s min_moved=%s min_landingDistance=%s "
        "min_landing_required=%s min_margin=%s min_required_global=%s unsafe=%s "
        "missing=%s bergbahn_p3_casts=%s bergbahn_p3_min_landingDistance=%s "
        "bergbahn_p3_min_landing_required=%s bergbahn_p3_min_margin=%s trace=blink_trace.txt" % (
            int(results["blink"]["ok"]), blink["casts"], blink["skipped"],
            blink["min_moved"], blink["min_landingDistance"], blink["min_landing_required"],
            blink["min_margin"], blink["min_required_global"],
            blink["unsafe_landing"], blink["missing_landing_metric"],
            blink["bergbahn_phase3_casts"], blink["bergbahn_phase3_min_landingDistance"],
            blink["bergbahn_phase3_min_landing_required"],
            blink["bergbahn_phase3_min_margin"],
        )
    )
    lines.append("analysis: ok=%d file=analysis.txt" % int(results["analysis_ok"]))
    ranged = results["ranged"]
    lines.append(
        "ranged: ok=%d shooter=\"%s\" cover=\"%s\" aim=\"%s\" cases=%d passed=%d" % (
            int(ranged["ok"]), ranged["shooter"]["summary"], ranged["cover"]["summary"],
            ranged["cover"]["aim"], ranged["cover"]["cases"], ranged["cover"]["passed"],
        )
    )
    for key in ("update", "boss"):
        item = results["automation"][key]
        parsed = item["parsed"]
        lines.append(
            "automation %s: ok=%d performed=%s success=%s failures=%d missing_required=%d log=%s" % (
                key, int(item["ok"]), parsed["performed"], parsed["success"],
                len(parsed["failures"]), len(parsed.get("missing_required", [])), item["log"],
            )
        )
    for key in ("cpp_balance", "wave_balance", "progression"):
        item = results["checks"][key]
        extra = " balanced=%d" % int(bool(item["balanced"])) if key == "cpp_balance" else ""
        lines.append("check %s: ok=%d returncode=%s%s log=%s" % (
            key, int(item["ok"]), item["run"]["returncode"], extra, item["log"]
        ))
    ablation = results["bulwark_ablation"]
    only = ablation["only_bulwark"]["summary"]
    control = ablation["control"]["summary"]
    only_outcome = only.get("outcome") or {}
    control_outcome = control.get("outcome") or {}
    control_complete = control.get("complete") or {}
    lines.append(
        "bulwark only: ok=%d outcome=%s wave=%s kills=%s level=%s materials=%s casts=%s "
        "times=%s shield_initial=%s pulse_gained=%s maxShield=%s breaks=%s absorbed=%s "
        "wave5_damage_total=%s damage=%s counts=%s projectile_hits=%s trace=%s" % (
            int(ablation["only_bulwark"]["ok"]), only_outcome.get("outcome"),
            only_outcome.get("wave"), only_outcome.get("kills"), only_outcome.get("level"),
            only_outcome.get("materials"), only.get("bulwark_casts"),
            only.get("bulwark_cast_times"), only.get("shield_initial"),
            only.get("shield_pulse_gained_total"), only.get("shield_max"),
            only.get("shield_breaks"), only.get("shield_absorbed"),
            only.get("wave5_damage_total"), only.get("wave5_damage"),
            only.get("wave5_damage_counts"), only.get("projectile_hits"),
            ablation["only_bulwark"]["trace"],
        )
    )
    lines.append(
        "bulwark control: ok=%d outcome=%s wave=%s kills=%s level=%s materials=%s "
        "complete_hp=%s complete_time=%s casts=%s wave5_damage_total=%s damage=%s "
        "counts=%s trace=%s" % (
            int(ablation["control"]["ok"]), control_outcome.get("outcome"),
            control_outcome.get("wave"), control_outcome.get("kills"),
            control_outcome.get("level"), control_outcome.get("materials"),
            control_complete.get("hp"), control_complete.get("time"),
            control.get("bulwark_casts"), control.get("wave5_damage_total"),
            control.get("wave5_damage"), control.get("wave5_damage_counts"),
            ablation["control"]["trace"],
        )
    )
    clean_state = ablation.get("bosses_json_clean")
    clean_label = "clean" if clean_state is True else ("diff" if clean_state is False else "unknown")
    lines.append("bulwark restore: ok=%d bosses_json_clean=%s dir=bulwark_ablation" % (
        int(ablation["restore_ok"]), clean_label
    ))
    lines.append("")
    write_text(out_dir / "EVIDENCE.txt", "\n".join(lines))


def main(argv=None):
    parser = argparse.ArgumentParser(description="Run the reproducible boss-balance proof suite.")
    parser.add_argument("out_dir", type=Path, help="output directory for all generated logs")
    parser.add_argument("--ue-root", type=Path, default=None, help="Unreal Engine 5.9 installation")
    args = parser.parse_args(argv)
    out_dir = args.out_dir.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    commands_log = out_dir / "commands.log"
    for stale_name in ("commands.log", "EVIDENCE.txt", "summary.json", "analysis.txt", "blink_trace.txt"):
        stale = out_dir / stale_name
        if stale.exists():
            stale.unlink()
    shutil.rmtree(out_dir / "bulwark_ablation", ignore_errors=True)
    ue_root = find_ue_root(args.ue_root)
    head = git_head()
    results = {}
    print("boss-balance proof: UE=%s out=%s" % (ue_root, out_dir), flush=True)

    results["build"] = run_build(ue_root, out_dir, commands_log)
    print("build: %s" % ("PASS" if results["build"]["ok"] else "FAIL"), flush=True)

    campaigns = {}
    if results["build"]["ok"]:
        campaigns["bollwerk_ranged_81201"] = run_campaign(
            ue_root, out_dir, "r_bollwerk_81201", "bollwerk", "ranged", 81201,
            commands_log, ("victory", 20),
        )
        print("campaign bollwerk: %s" % ("PASS" if campaigns["bollwerk_ranged_81201"]["ok"] else "FAIL"),
              flush=True)
        campaigns["petra_melee_2026"] = run_campaign(
            ue_root, out_dir, "s_petra_2026", "petra", "melee", 2026,
            commands_log, ("victory", 20),
        )
        print("campaign petra: %s" % ("PASS" if campaigns["petra_melee_2026"]["ok"] else "FAIL"),
              flush=True)
    else:
        for key, label in (("bollwerk_ranged_81201", "r_bollwerk_81201"),
                           ("petra_melee_2026", "s_petra_2026")):
            campaigns[key] = {
                "ok": False, "run": {}, "outcome": None, "analysis": None,
                "trace": "%s.trace" % label, "log": "%s.log" % label,
                "stdout": "%s.stdout.log" % label, "saved_dir_removed": True,
            }
    results["campaigns"] = campaigns

    analyses = {
        key: item["analysis"] for key, item in campaigns.items() if item.get("analysis")
    }
    analysis_path = out_dir / "analysis.txt"
    if analyses:
        write_text(analysis_path, "\n\n".join(
            format_analysis(item["trace"], item["analysis"]) for item in campaigns.values()
            if item.get("analysis")
        ) + "\n")
    analysis_ok = len(analyses) == 2
    results["analysis_ok"] = analysis_ok
    summary = blink_summary(analyses) if analyses else {
        "casts": 0, "skipped": 0, "min_moved": None, "min_landingDistance": None,
        "min_landing_required": None, "min_margin": None, "min_required_global": None,
        "missing_landing_metric": 0, "unsafe_landing": 0,
        "bergbahn_phase3_casts": 0, "bergbahn_phase3_min_landingDistance": None,
        "bergbahn_phase3_min_landing_required": None, "bergbahn_phase3_min_required": None,
        "bergbahn_phase3_min_margin": None, "all_casts": [], "skip_lines": [],
    }
    blink_ok = (
        len(analyses) == 2 and summary["casts"] > 0 and summary["skipped"] == 0
        and summary["missing_landing_metric"] == 0 and summary["unsafe_landing"] == 0
        and summary["min_margin"] is not None and summary["min_margin"] >= -0.5
        and summary["bergbahn_phase3_casts"] > 0
        and summary["bergbahn_phase3_min_margin"] is not None
        and summary["bergbahn_phase3_min_margin"] >= -0.5
    )
    write_blink_trace(out_dir, summary, analyses)
    results["blink"] = {"ok": blink_ok, "summary": summary}
    print("blink: %s casts=%s skipped=%s" % (
        "PASS" if blink_ok else "FAIL", summary["casts"], summary["skipped"]), flush=True)

    if results["build"]["ok"]:
        results["ranged"] = run_ranged_proofs(ue_root, out_dir, commands_log)
        print("ranged: %s" % ("PASS" if results["ranged"]["ok"] else "FAIL"), flush=True)
        results["automation"] = {
            "update": run_automation(
                ue_root, out_dir, "WS2.Update", "automation_update.log", commands_log,
                required_tests=("WS2.Update.StorageSpace",),
            ),
            "boss": run_automation(
                ue_root, out_dir, "WS2.Combat.Boss", "automation_boss.log", commands_log,
                required_tests=("WS2.Combat.Boss.PhaseAbilities",),
            ),
        }
        for key in ("update", "boss"):
            item = results["automation"][key]
            parsed = item["parsed"]
            print("automation %s: %s (%s/%s)" % (
                key, "PASS" if item["ok"] else "FAIL", parsed["success"], parsed["performed"]),
                flush=True)
    else:
        results["ranged"] = {
            "ok": False,
            "shooter": {"ok": False, "summary": "", "trace": "", "log": "", "run": {}},
            "cover": {"ok": False, "summary": "", "aim": "", "cases": 0, "passed": 0,
                      "trace": "", "log": "", "run": {}},
        }
        results["automation"] = {
            "update": {"ok": False, "run": {}, "parsed": {
                "completed": 0, "success": 0, "failures": [], "performed": None,
                "tests": {}, "missing_required": ["WS2.Update.StorageSpace"]},
                "log": "automation_update.log"},
            "boss": {"ok": False, "run": {}, "parsed": {
                "completed": 0, "success": 0, "failures": [], "performed": None,
                "tests": {}, "missing_required": ["WS2.Combat.Boss.PhaseAbilities"]},
                "log": "automation_boss.log"},
        }

    results["checks"] = {
        "cpp_balance": run_python_check("check_cpp_balance.py", out_dir, commands_log, True),
        "wave_balance": run_python_check("check_wave_balance.py", out_dir, commands_log),
        "progression": run_python_check("check_progression.py", out_dir, commands_log),
    }
    for key in ("cpp_balance", "wave_balance", "progression"):
        item = results["checks"][key]
        print("check %s: %s" % (key, "PASS" if item["ok"] else "FAIL"), flush=True)

    if results["build"]["ok"]:
        results["bulwark_ablation"] = run_bulwark_ablation(ue_root, out_dir, commands_log)
        only = results["bulwark_ablation"]["only_bulwark"]["summary"]
        print("bulwark ablation: %s casts=%s outcome=%s" % (
            "PASS" if results["bulwark_ablation"]["ok"] else "FAIL",
            only.get("bulwark_casts"), (only.get("outcome") or {}).get("outcome")), flush=True)
    else:
        results["bulwark_ablation"] = {
            "ok": False, "restore_ok": False, "bosses_json_clean": None,
            "only_bulwark": {"ok": False, "run": {}, "summary": {}, "trace": "", "log": ""},
            "control": {"ok": False, "run": {}, "summary": {}, "trace": "", "log": ""},
        }

    # Overall result: every named step must be ok (campaigns compared individually).
    step_ok = [
        results["build"]["ok"],
        results["campaigns"]["bollwerk_ranged_81201"]["ok"],
        results["campaigns"]["petra_melee_2026"]["ok"],
        results["analysis_ok"],
        results["blink"]["ok"],
        results["ranged"]["ok"],
        results["automation"]["update"]["ok"],
        results["automation"]["boss"]["ok"],
        results["checks"]["cpp_balance"]["ok"],
        results["checks"]["wave_balance"]["ok"],
        results["checks"]["progression"]["ok"],
        results["bulwark_ablation"]["ok"],
    ]
    all_passed = all(step_ok)
    build_evidence(out_dir, dict(results), head, all_passed)
    serializable = json.loads(json.dumps(results, default=str))
    summary_doc = {
        "git_commit": head,
        "generated_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "out_dir": str(out_dir),
        "all_passed": all_passed,
        "results": serializable,
    }
    write_text(out_dir / "summary.json", json.dumps(summary_doc, indent=2, ensure_ascii=False) + "\n")
    print("EVIDENCE: %s" % ("PASS" if all_passed else "FAIL"), flush=True)
    print("wrote %s/EVIDENCE.txt and summary.json" % out_dir, flush=True)
    return 0 if all_passed else 1


if __name__ == "__main__":
    sys.exit(main())
