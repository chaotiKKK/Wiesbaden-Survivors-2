"""Reproducible campaign-balance proof suite across heroes, arenas and threat tiers.

Usage:
    python Tools/run_boss_balance_proofs.py OUT_DIR [--ue-root UE_ROOT] [--baseline-only]

The runner writes every log into OUT_DIR and exits 0 only when all checks pass:

  * editor build (Build.bat)
  * a fixed 20-wave campaign matrix across heroes, arenas, seeds and threat
    tiers (the two original kurpark baselines are always part of it;
    --baseline-only runs just those two)
  * trace analysis + blink trace (landing distance and minimum distance)
  * ranged proofs: shooter (5 cases), enemy cover/aim (9 cases)
  * automation: WS2.Update and WS2.Combat.Boss
  * Tools/check_cpp_balance.py, check_wave_balance.py, check_progression.py
  * runtime trace parity: guard traces compared with the wave simulation
    (COMBAT ROSTER, ARENA EVENT, ARENA PATTERN)
  * isolated Petra-vs-bulwark measurement and control with Bergbahn phases
    changed temporarily in Content/Data/bosses.json and restored byte-for-byte

Each campaign must execute cleanly and its trace must confirm the requested
hero, arena, strategy and threat tier. Guard campaigns must win wave 20;
coverage probes must at least reach their documented wave floor.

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
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UPROJECT = ROOT / "WiesbadenSurvivors2.uproject"
BOSSES_JSON = ROOT / "Content" / "Data" / "bosses.json"
TOOLS = ROOT / "Tools"
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))
import check_runtime_trace_parity as runtime_trace_parity  # noqa: E402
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

THREAT_OPTIONS = {
    0: ("normal", "NORMAL"),
    1: ("hard", "SCHWER"),
    2: ("nightmare", "ALBTRAUM"),
    3: ("master", "MEISTER"),
}
STRATEGIES = ("ranged", "melee", "defense", "mixed")
EXPECTED_OUTCOMES = ("victory", "defeat", "any")
BASELINE_KEYS = ("bollwerk_ranged_81201", "petra_melee_2026")


@dataclass(frozen=True)
class CampaignSpec:
    key: str
    label: str
    hero: str
    strategy: str
    seed: int
    arena: str
    threat: int
    expected_outcome: str = "victory"
    expected_wave: int = 20
    min_wave: int = 20


def guard(key, label, hero, strategy, seed, arena):
    return CampaignSpec(key, label, hero, strategy, seed, arena, 0)


def probe(key, label, hero, strategy, seed, arena, threat=0, min_wave=5):
    return CampaignSpec(key, label, hero, strategy, seed, arena, threat, "any", 0, min_wave)


# The two published baselines keep their historical keys and labels.  Further
# entries are added by the matrix below; every entry names its own arena and
# threat tier, and the trace must confirm hero, arena, strategy and threat.
DEFAULT_MATRIX = (
    # Published 1.1.54 baselines (kurpark, NORMAL).
    guard("bollwerk_ranged_81201", "r_bollwerk_81201", "bollwerk", "ranged", 81201, "kurpark"),
    guard("petra_melee_2026", "s_petra_2026", "petra", "melee", 2026, "kurpark"),
    # Victory guard for every arena, NORMAL (wave-20 wins verified on 20 Dec 2026).
    guard("bollwerk_ranged_innenstadt_t0_81201", "m_bollwerk_innenstadt_t0", "bollwerk", "ranged", 81201, "innenstadt"),
    guard("bollwerk_ranged_neroberg_t0_81201", "m_bollwerk_neroberg_t0", "bollwerk", "ranged", 81201, "neroberg"),
    guard("sylvia_ranged_rheinufer_t0_1102", "m_sylvia_rheinufer_t0", "sylvia", "ranged", 1102, "rheinufer"),
    guard("greta_melee_schlachthof_t0_1104", "m_greta_schlachthof_t0", "greta", "melee", 1104, "schlachthof"),
    guard("greta_melee_warmerdamm_t0_1204", "m_greta_warmerdamm_t0", "greta", "melee", 1204, "warmerdamm"),
    guard("greta_melee_labor_t0_1104", "m_greta_labor_t0", "greta", "melee", 1104, "labor"),
    # NORMAL probes for further heroes: known wave-5 outliers, guarded by a floor.
    probe("leonidas_ranged_innenstadt_t0_1101", "m_leonidas_innenstadt_t0", "leonidas", "ranged", 1101, "innenstadt"),
    probe("marleen_ranged_labor_t0_1105", "m_marleen_labor_t0", "marleen", "ranged", 1105, "labor"),
    probe("scharfschuetze_ranged_warmerdamm_t0_1103", "m_ranger_warmerdamm_t0", "scharfschuetze", "ranged", 1103, "warmerdamm"),
    # Threat-tier probes across Kurpark, Rheinufer and Schlachthof. SCHWER reaches
    # wave 12 with Petra; all other probes stop at wave 5. Floors guard earlier losses.
    probe("bollwerk_ranged_kurpark_t1_81201", "m_bollwerk_kurpark_t1", "bollwerk", "ranged", 81201, "kurpark", 1),
    probe("petra_melee_kurpark_t1_2026", "m_petra_kurpark_t1", "petra", "melee", 2026, "kurpark", 1, 12),
    probe("sylvia_ranged_rheinufer_t1_1102", "m_sylvia_rheinufer_t1", "sylvia", "ranged", 1102, "rheinufer", 1),
    probe("bollwerk_ranged_kurpark_t2_81201", "m_bollwerk_kurpark_t2", "bollwerk", "ranged", 81201, "kurpark", 2),
    probe("petra_melee_kurpark_t2_2026", "m_petra_kurpark_t2", "petra", "melee", 2026, "kurpark", 2),
    probe("greta_melee_schlachthof_t2_1104", "m_greta_schlachthof_t2", "greta", "melee", 1104, "schlachthof", 2),
    probe("bollwerk_ranged_kurpark_t3_81201", "m_bollwerk_kurpark_t3", "bollwerk", "ranged", 81201, "kurpark", 3),
    probe("petra_melee_kurpark_t3_2026", "m_petra_kurpark_t3", "petra", "melee", 2026, "kurpark", 3),
    probe("greta_melee_schlachthof_t3_1104", "m_greta_schlachthof_t3", "greta", "melee", 1104, "schlachthof", 3),
)


def load_catalog():
    data_dir = ROOT / "Content" / "Data"
    with (data_dir / "characters.json").open(encoding="utf-8-sig") as handle:
        characters = json.load(handle)
    with (data_dir / "arenas.json").open(encoding="utf-8-sig") as handle:
        arenas = json.load(handle)
    return {
        "heroes": {item["id"]: item for item in characters if isinstance(item, dict) and "id" in item},
        # Practice arenas (the plain Proberaum) are outside the campaign matrix.
        "arenas": {item["id"]: item for item in arenas
                   if isinstance(item, dict) and "id" in item and not item.get("practice")},
    }


def validate_campaign_specs(specs, catalog):
    errors = []
    if not specs:
        errors.append("matrix is empty")
    keys = set()
    labels = set()
    for index, spec in enumerate(specs):
        where = spec.key or "spec[%d]" % index
        if not spec.key:
            errors.append("%s: key is empty" % where)
        elif not re.fullmatch(r"[A-Za-z0-9_.-]+", spec.key):
            errors.append("%s: key has invalid characters" % where)
        if spec.key in keys:
            errors.append("%s: duplicate key" % where)
        keys.add(spec.key)
        if not spec.label:
            errors.append("%s: label is empty" % where)
        elif not re.fullmatch(r"[A-Za-z0-9_.-]+", spec.label):
            errors.append("%s: label has invalid characters" % where)
        if spec.label in labels:
            errors.append("%s: duplicate label %s" % (where, spec.label))
        labels.add(spec.label)
        hero = catalog["heroes"].get(spec.hero)
        if hero is None:
            errors.append("%s: unknown hero %s" % (where, spec.hero))
        elif hero.get("mod"):
            errors.append("%s: themed hero %s is not available in the standard proof" % (where, spec.hero))
        elif not hero.get("name"):
            errors.append("%s: hero %s has no display name" % (where, spec.hero))
        if spec.arena not in catalog["arenas"]:
            errors.append("%s: unknown arena %s" % (where, spec.arena))
        if spec.strategy not in STRATEGIES:
            errors.append("%s: unknown strategy %s" % (where, spec.strategy))
        if not isinstance(spec.seed, int) or isinstance(spec.seed, bool) or spec.seed <= 0:
            errors.append("%s: seed must be a positive integer" % where)
        if spec.threat not in THREAT_OPTIONS:
            errors.append("%s: unknown threat tier %s" % (where, spec.threat))
        if spec.expected_outcome not in EXPECTED_OUTCOMES:
            errors.append("%s: unknown expected outcome %s" % (where, spec.expected_outcome))
            continue
        if spec.expected_outcome == "any":
            if spec.expected_wave != 0:
                errors.append("%s: any expectation must use expected_wave=0" % where)
            if not isinstance(spec.min_wave, int) or spec.min_wave < 1 or spec.min_wave > 20:
                errors.append("%s: any expectation needs min_wave between 1 and 20" % where)
        else:
            if not isinstance(spec.expected_wave, int) or not 1 <= spec.expected_wave <= 20:
                errors.append("%s: expected_wave must be between 1 and 20" % where)
            elif not isinstance(spec.min_wave, int) or not 0 <= spec.min_wave <= spec.expected_wave:
                errors.append("%s: min_wave must be between 0 and expected_wave" % where)
    return errors


def matrix_coverage(specs):
    threats = sorted({spec.threat for spec in specs})
    return {
        "campaigns": len(specs),
        "heroes": sorted({spec.hero for spec in specs}),
        "arenas": sorted({spec.arena for spec in specs}),
        "threats": threats,
        "threat_names": [THREAT_OPTIONS[tier][1] for tier in threats],
        "seeds": sorted({spec.seed for spec in specs}),
        "threat_counts": {
            THREAT_OPTIONS[tier][0]: sum(1 for spec in specs if spec.threat == tier) for tier in threats
        },
        "hero_counts": dict(sorted(Counter(spec.hero for spec in specs).items())),
        "arena_counts": dict(sorted(Counter(spec.arena for spec in specs).items())),
        "victory_guards": sum(1 for spec in specs if spec.expected_outcome == "victory"),
        "probes": sum(1 for spec in specs if spec.expected_outcome == "any"),
    }


def select_campaign_specs(baseline_only=False):
    if not baseline_only:
        return DEFAULT_MATRIX
    by_key = {spec.key: spec for spec in DEFAULT_MATRIX}
    return tuple(by_key[key] for key in BASELINE_KEYS)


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
        except OSError as exc:
            returncode = -1
            log.write("\nOSERROR: %s\n" % exc)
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
        "run_start": None,
        "joined_hero": None,
        "threat": None,
        "strategy": None,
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
        "wave5_end_time": None,
        "bergbahn_phases": [],
    }
    abilities = Counter()
    patterns = Counter()
    shooter_events = Counter()
    damage = Counter()
    damage_counts = Counter()
    for line in payload:
        if "RUN START " in line:
            match = re.search(
                r"RUN START players=(\d+) full=(\d+) arena=(\w+) hero=(.+?) run=(\w+)",
                line,
            )
            if match:
                result["run_start"] = {
                    "players": int(match.group(1)),
                    "full": int(match.group(2)),
                    "arena": match.group(3),
                    "hero": match.group(4),
                }
        if "PLAYER JOIN " in line and result["joined_hero"] is None:
            match = re.search(r"PLAYER JOIN slot=0 .*?hero=(\w+)", line)
            if match:
                result["joined_hero"] = match.group(1)
        if "RUN THREAT " in line:
            match = re.search(r"RUN THREAT tier=(\d+) name=(\w+)", line)
            if match:
                result["threat"] = {
                    "tier": int(match.group(1)),
                    "name": match.group(2),
                }
        if "CAMPAIGN PROOF LOADOUT " in line:
            match = re.search(r"CAMPAIGN PROOF LOADOUT .*?strategy=(\w+)", line)
            if match:
                result["strategy"] = match.group(1)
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
        if "CAMPAIGN PROOF WAVE START wave=6 " in line:
            result["wave5_end_time"] = parse_float(r"time=([0-9.]+)", line)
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


def campaign_args(hero, strategy, seed, label, out_dir, saved_suffix, arena="kurpark", threat=0):
    trace = out_dir / ("%s.trace" % label)
    log = out_dir / ("%s.log" % label)
    stdout = out_dir / ("%s.stdout.log" % label)
    command = [
        None,  # filled with editor-cmd path
        str(UPROJECT),
        "L_Arena?autostart=1?arena=%s?hero=%s" % (arena, hero),
        "-game", "-nullrhi", "-unattended", "-nosound", "-nosplash",
        "-saveddirsuffix=%s" % saved_suffix,
        "-abslog=%s" % log,
        "-ws2invuln=0",
        "-ws2campaignproof", "-ws2campaignproofmove", "-ws2campaignproofevade",
        "-ws2campaignproofdeterministic", "-ws2campaignprooffixedhz=60",
        "-ws2campaignproofrunseed=%d" % seed,
        "-ws2hero=%s" % hero,
        "-ws2arena=%s" % arena,
        "-ws2threat=%d" % threat,
        "-ws2campaignproofstrategy=%s" % strategy,
        "-ws2campaignproofwaves=20",
        "-ws2shot=-1",
        "-ws2trace=%s" % trace,
        "-ws2wavecadencetrace=1", "-ws2damagetrace=1", "-ws2combattrace",
    ]
    if strategy == "melee":
        command += ["-ws2prooforbitang=2.0", "-ws2prooforbitradius=220", "-ws2proofbossorbitang=2.0"]
    return command, log, trace, stdout


def campaign_identity_ok(spec, analysis, catalog=None):
    if not analysis:
        return False
    catalog = catalog or load_catalog()
    hero = catalog["heroes"].get(spec.hero) or {}
    display_name = hero.get("name")
    run_start = analysis.get("run_start") or {}
    threat = analysis.get("threat") or {}
    option, threat_name = THREAT_OPTIONS.get(spec.threat, ("", ""))
    return (
        bool(display_name)
        and analysis.get("joined_hero") == spec.hero
        and run_start.get("arena") == spec.arena
        and run_start.get("hero") == display_name
        and run_start.get("players") == 1
        and run_start.get("full") == 1
        and analysis.get("strategy") == spec.strategy
        and threat.get("tier") == spec.threat
        and threat.get("name") == threat_name
        and option != ""
    )


def campaign_expectation_ok(spec, outcome):
    if not isinstance(outcome, dict):
        return False
    outcome_value = outcome.get("outcome")
    wave = outcome.get("wave")
    if outcome_value not in ("victory", "defeat"):
        return False
    if not isinstance(wave, int) or isinstance(wave, bool) or not 1 <= wave <= 20:
        return False
    if spec.expected_outcome != "any" and outcome_value != spec.expected_outcome:
        return False
    if spec.min_wave and wave < spec.min_wave:
        return False
    if spec.expected_outcome != "any" and spec.expected_wave and wave != spec.expected_wave:
        return False
    return True


def campaign_ok(spec, run, analysis, saved_dir_removed, catalog=None):
    return (
        bool(run)
        and run.get("returncode") == 0
        and not run.get("timed_out")
        and saved_dir_removed
        and analysis is not None
        and campaign_identity_ok(spec, analysis, catalog)
        and campaign_expectation_ok(spec, analysis.get("outcome"))
    )


def run_campaign(ue_root, out_dir, spec, commands_log):
    suffix = "ws2bossproof_%d_%s_%d" % (os.getpid(), spec.label, int(time.time() * 1000))
    saved_dir = ROOT / ("Saved_%s" % suffix)
    command, log, trace, stdout = campaign_args(
        spec.hero, spec.strategy, spec.seed, spec.label, out_dir, suffix, spec.arena, spec.threat
    )
    command[0] = str(ue_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe")
    for stale in (trace, log, stdout):
        if stale.exists():
            stale.unlink()
    try:
        run = run_command(command, stdout, CAMPAIGN_TIMEOUT, commands_log)
    finally:
        if saved_dir.exists():
            shutil.rmtree(saved_dir, ignore_errors=True)
    analysis = analyze_trace(trace) if trace.is_file() else None
    outcome = analysis["outcome"] if analysis else None
    catalog = load_catalog()
    identity_ok = campaign_identity_ok(spec, analysis, catalog)
    expectation_ok = campaign_expectation_ok(spec, outcome)
    ok = campaign_ok(spec, run, analysis, not saved_dir.exists(), catalog)
    return {
        "ok": ok,
        "run": run,
        "outcome": outcome,
        "analysis": analysis,
        "identity_ok": identity_ok,
        "expectation_ok": expectation_ok,
        "hero": spec.hero,
        "strategy": spec.strategy,
        "seed": spec.seed,
        "arena": spec.arena,
        "threat": spec.threat,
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
    for child in ranged_dir.iterdir():
        if child.is_file():
            child.unlink()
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


def run_runtime_trace_parity(out_dir, specs):
    """Check all guard traces that belong to the active matrix against the simulation."""
    guards = runtime_trace_parity.guards_from_specs(specs)
    return runtime_trace_parity.compare_runtime_traces(
        out_dir, guards=guards, report_path=out_dir / "runtime_trace_parity.md"
    )


def overall_step_ok(results):
    return [
        results["build"]["ok"],
        len(results["campaigns"]) > 0,
        all(item["ok"] for item in results["campaigns"].values()),
        results["analysis_ok"],
        results["blink"]["ok"],
        results["ranged"]["ok"],
        results["automation"]["update"]["ok"],
        results["automation"]["boss"]["ok"],
        results["checks"]["cpp_balance"]["ok"],
        results["checks"]["wave_balance"]["ok"],
        results["checks"]["progression"]["ok"],
        results["bulwark_ablation"]["ok"],
        results["runtime_trace"]["ok"],
    ]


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
    wave5_end = analysis.get("wave5_end_time")
    break_times = [
        t for t in analysis.get("shield_break_times", [])
        if first_cast is not None and t + 0.001 >= first_cast
        and (wave5_end is None or t < wave5_end)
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


def evaluate_bulwark_ablation(only_summary, control_summary):
    """Return the comparison metrics and threshold verdicts for the ablation."""
    def phase_time(summary, phase):
        return next(
            (p.get("time") for p in summary.get("bergbahn_phases", [])
             if p.get("phase") == phase), None
        )
    only_total = only_summary.get("wave5_damage_total")
    control_total = control_summary.get("wave5_damage_total")
    damage_delta = (
        round(only_total - control_total, 3)
        if only_total is not None and control_total is not None else None
    )
    damage_ratio = (
        round(only_total / control_total, 3)
        if only_total is not None and control_total not in (None, 0) else None
    )
    only_phase2 = phase_time(only_summary, 2)
    control_phase2 = phase_time(control_summary, 2)
    phase2_delay = (
        round(only_phase2 - control_phase2, 3)
        if only_phase2 is not None and control_phase2 is not None else None
    )
    casts = only_summary.get("bulwark_casts", 0)
    only_ok = (
        casts >= 3
        and only_summary.get("shield_breaks", 0) >= casts
        and only_summary.get("shield_absorbed") is not None
        and only_summary.get("shield_absorbed", 0) > 0
        and damage_delta is not None and damage_delta >= 50.0
        and damage_ratio is not None and damage_ratio >= 2.0
        and phase2_delay is not None and phase2_delay >= 5.0
    )
    control_ok = (
        control_summary.get("bulwark_casts", 0) == 0
        and control_summary.get("outcome") is not None
    )
    return {
        "comparison": {
            "damage_delta": damage_delta, "damage_ratio": damage_ratio,
            "only_phase2_time": only_phase2, "control_phase2_time": control_phase2,
            "phase2_delay_s": phase2_delay,
        },
        "only_ok": only_ok,
        "control_ok": control_ok,
    }


def run_bulwark_ablation(ue_root, out_dir, commands_log):
    ablation_dir = out_dir / "bulwark_ablation"
    ablation_dir.mkdir(parents=True, exist_ok=True)
    # Final pattern rule: opening waves 2/3 use Heavy/Ranged instead of the
    # old Swarm/Elite hash. Wave 5 starts with the same hp and the same
    # roster as before; only the earlier spawn RNG stream shifts. The old
    # defeat in wave 5 was therefore a fragile RNG outcome, not a bulwark
    # invariant. The assertion pins the measurable ablation effect instead.
    variants = [
        ("petra_only_bulwark", ["bulwark", "none", "none"], "victory", 20),
        ("petra_no_abilities", ["none", "none", "none"], "victory", 20),
    ]
    runs = {}
    restore_ok = True
    for label, abilities, expected_outcome, expected_wave in variants:
        spec = CampaignSpec(
            label, label, "petra", "melee", 2026, "kurpark", 0,
            expected_outcome, expected_wave, expected_wave,
        )
        with override_bergbahn_abilities(out_dir, abilities, label):
            result = run_campaign(ue_root, ablation_dir, spec, commands_log)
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
    evaluated = evaluate_bulwark_ablation(only_summary, control_summary)
    comparison = evaluated["comparison"]
    damage_delta = comparison["damage_delta"]
    damage_ratio = comparison["damage_ratio"]
    only_phase2 = comparison["only_phase2_time"]
    control_phase2 = comparison["control_phase2_time"]
    phase2_delay = comparison["phase2_delay_s"]
    only_ok = only["ok"] and evaluated["only_ok"]
    control_ok = control["ok"] and evaluated["control_ok"]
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
        "=== comparison against control ===",
        "wave5_damage_delta: %s ratio: %s" % (damage_delta, damage_ratio),
        "bergbahn_phase2_time: only=%s control=%s delay_s=%s" % (
            only_phase2, control_phase2, phase2_delay
        ),
        "assertion: casts>=3, wave5_breaks>=casts, absorbed>0, damage_delta>=50.0, "
        "damage_ratio>=2.0, phase2_delay>=5.0, control casts==0",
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
        "comparison": comparison,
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


def describe_expectation(spec):
    if spec.expected_outcome == "any":
        return "any(min_wave=%d)" % spec.min_wave
    text = "%s@%d" % (spec.expected_outcome, spec.expected_wave)
    if spec.min_wave and spec.min_wave != spec.expected_wave:
        text += "(min_wave=%d)" % spec.min_wave
    return text


def format_campaign_evidence(spec, item):
    outcome = item.get("outcome") or {}
    option = THREAT_OPTIONS.get(spec.threat, ("?", "?"))[0]
    return (
        "campaign %s: ok=%d outcome=%s wave=%s kills=%s level=%s materials=%s "
        "hero=%s strategy=%s seed=%d arena=%s threat=%s expected=%s identity=%d trace=%s log=%s" % (
            spec.key, int(bool(item.get("ok"))), outcome.get("outcome"), outcome.get("wave"),
            outcome.get("kills"), outcome.get("level"), outcome.get("materials"),
            spec.hero, spec.strategy, spec.seed, spec.arena, option,
            describe_expectation(spec), int(bool(item.get("identity_ok"))),
            item.get("trace"), item.get("log"),
        )
    )


def matrix_evidence_lines(specs, campaigns, coverage):
    passed = sum(1 for spec in specs if (campaigns.get(spec.key) or {}).get("ok"))
    victories = sum(
        1 for spec in specs
        if (((campaigns.get(spec.key) or {}).get("outcome") or {}).get("outcome") == "victory")
    )
    defeats = sum(
        1 for spec in specs
        if (((campaigns.get(spec.key) or {}).get("outcome") or {}).get("outcome") == "defeat")
    )
    return [
        "matrix: campaigns=%d passed=%d victories=%d defeats=%d heroes=%s arenas=%s "
        "threats=%s seeds=%s" % (
            coverage["campaigns"], passed, victories, defeats,
            ",".join(coverage["heroes"]), ",".join(coverage["arenas"]),
            ",".join(coverage["threat_names"]),
            ",".join(str(seed) for seed in coverage["seeds"]),
        ),
        "matrix coverage: threat_counts=%s victory_guards=%d probes=%d" % (
            json.dumps(coverage["threat_counts"], sort_keys=True),
            coverage["victory_guards"], coverage["probes"],
        ),
    ]


def build_evidence(out_dir, results, head, all_passed, specs):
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
    campaigns = results["campaigns"]
    for spec in specs:
        lines.append(format_campaign_evidence(spec, campaigns[spec.key]))
    coverage = results.get("matrix", {}).get("coverage") or matrix_coverage(specs)
    lines.extend(matrix_evidence_lines(specs, campaigns, coverage))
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
    comparison = ablation.get("comparison", {})
    lines.append(
        "bulwark comparison: damage_delta=%s damage_ratio=%s only_phase2_time=%s "
        "control_phase2_time=%s phase2_delay_s=%s" % (
            comparison.get("damage_delta"), comparison.get("damage_ratio"),
            comparison.get("only_phase2_time"), comparison.get("control_phase2_time"),
            comparison.get("phase2_delay_s"),
        )
    )
    lines.append("bulwark restore: ok=%d bosses_json_clean=%s dir=bulwark_ablation" % (
        int(ablation["restore_ok"]), clean_label
    ))
    runtime = results.get("runtime_trace", {})
    lines.append(
        "runtime trace parity: ok=%d rosters=%s/%s events=%s/%s patterns=%s/%s "
        "ranged_waves=%s ranged_share=%s report=%s" % (
            int(bool(runtime.get("ok"))), runtime.get("roster_matches", 0),
            runtime.get("expected_rosters", 0), runtime.get("event_matches", 0),
            runtime.get("expected_events", 0), runtime.get("pattern_matches", 0),
            runtime.get("expected_patterns", 0), runtime.get("ranged_waves", 0),
            runtime.get("ranged_share_label", "-"),
            runtime.get("report", "runtime_trace_parity.md"),
        )
    )
    lines.append("")
    write_text(out_dir / "EVIDENCE.txt", "\n".join(lines))


def main(argv=None):
    parser = argparse.ArgumentParser(description="Run the reproducible campaign-balance proof suite.")
    parser.add_argument("out_dir", type=Path, help="output directory for all generated logs")
    parser.add_argument("--ue-root", type=Path, default=None, help="Unreal Engine 5.9 installation")
    parser.add_argument("--baseline-only", action="store_true",
                        help="run only the two original kurpark baseline campaigns")
    args = parser.parse_args(argv)
    specs = select_campaign_specs(args.baseline_only)
    catalog = load_catalog()
    errors = validate_campaign_specs(specs, catalog)
    if errors:
        for error in errors:
            print("MATRIX FAIL %s" % error, flush=True)
        return 2
    coverage = matrix_coverage(specs)
    out_dir = args.out_dir.resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    commands_log = out_dir / "commands.log"
    for stale_name in ("commands.log", "EVIDENCE.txt", "summary.json", "analysis.txt",
                       "blink_trace.txt", "runtime_trace_parity.md"):
        stale = out_dir / stale_name
        if stale.exists():
            stale.unlink()
    shutil.rmtree(out_dir / "bulwark_ablation", ignore_errors=True)
    ue_root = find_ue_root(args.ue_root)
    head = git_head()
    results = {"matrix": {"baseline_only": bool(args.baseline_only), "coverage": coverage}}
    print("boss-balance proof: UE=%s out=%s" % (ue_root, out_dir), flush=True)
    print("matrix: campaigns=%d heroes=%d arenas=%d threats=%s" % (
        coverage["campaigns"], len(coverage["heroes"]), len(coverage["arenas"]),
        ",".join(coverage["threat_names"])), flush=True)

    results["build"] = run_build(ue_root, out_dir, commands_log)
    print("build: %s" % ("PASS" if results["build"]["ok"] else "FAIL"), flush=True)

    campaigns = {}
    for spec in specs:
        if results["build"]["ok"]:
            campaigns[spec.key] = run_campaign(ue_root, out_dir, spec, commands_log)
        else:
            campaigns[spec.key] = {
                "ok": False, "run": {}, "outcome": None, "analysis": None,
                "identity_ok": False, "expectation_ok": False,
                "hero": spec.hero, "strategy": spec.strategy, "seed": spec.seed,
                "arena": spec.arena, "threat": spec.threat,
                "trace": "%s.trace" % spec.label, "log": "%s.log" % spec.label,
                "stdout": "%s.stdout.log" % spec.label, "saved_dir_removed": True,
            }
        item = campaigns[spec.key]
        outcome = item["outcome"] or {}
        print("campaign %s: %s outcome=%s wave=%s identity=%d expected=%d" % (
            spec.key, "PASS" if item["ok"] else "FAIL", outcome.get("outcome"),
            outcome.get("wave"), int(bool(item["identity_ok"])),
            int(bool(item["expectation_ok"]))), flush=True)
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
    analysis_ok = len(analyses) == len(specs)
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
        len(analyses) == len(specs) and summary["casts"] > 0 and summary["skipped"] == 0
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

    if results["build"]["ok"]:
        results["runtime_trace"] = run_runtime_trace_parity(out_dir, specs)
    else:
        results["runtime_trace"] = {
            "ok": False, "report": "runtime_trace_parity.md",
            "errors": ["Build fehlgeschlagen; Runtime-Trace-Abgleich nicht ausgefuehrt"],
            "guards": 0, "roster_matches": 0, "expected_rosters": 0,
            "event_matches": 0, "expected_events": 0,
            "pattern_matches": 0, "expected_patterns": 0,
            "ranged_waves": 0, "ranged_share_label": "-",
        }
    runtime = results["runtime_trace"]
    print("runtime trace parity: %s rosters=%d/%d events=%d/%d patterns=%d/%d" % (
        "PASS" if runtime["ok"] else "FAIL", runtime["roster_matches"],
        runtime["expected_rosters"], runtime["event_matches"], runtime["expected_events"],
        runtime["pattern_matches"], runtime["expected_patterns"]), flush=True)

    # Overall result: every named step must be ok (campaigns compared individually).
    all_passed = all(overall_step_ok(results))
    build_evidence(out_dir, dict(results), head, all_passed, specs)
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
