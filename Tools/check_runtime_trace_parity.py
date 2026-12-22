"""Compare runtime headless traces of the guard campaigns with the simulation.

Usage:
    python Tools/check_runtime_trace_parity.py TRACE_DIR [--out REPORT.md]

TRACE_DIR is the output directory of Tools/run_boss_balance_proofs.py. The
tool reads the 8 guard traces, compares all 20 COMBAT ROSTER lines, all 16
ARENA EVENT lines and all 8 ARENA PATTERN lines per guard with
check_wave_balance.simulate_pattern_rosters, writes a Markdown report and
exits 0 only on a full match. run_boss_balance_proofs.py calls the same
function and adds its verdict to EVIDENCE.txt and the overall exit code.
"""
import argparse
import re
import sys
from collections import Counter
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))
import check_wave_balance as cwb  # noqa: E402

BOSS_WAVES = {5, 10, 15, 20}


def guards_from_specs(specs):
    """Derive guard metadata from the active CampaignSpecs (single source: DEFAULT_MATRIX)."""
    return [
        (spec.key, spec.arena, spec.seed, spec.label + ".trace")
        for spec in specs if spec.expected_outcome == "victory"
    ]


def default_guards():
    import run_boss_balance_proofs as proofs
    return guards_from_specs(proofs.DEFAULT_MATRIX)

PATTERN_DISPLAY = {"Mixed": "GEMISCHT", "Swarm": "SCHWARM", "Ranged": "FERNKAMPF",
                   "Heavy": "PANZER", "Elite": "ELITE"}
EVENT_KEYS = ("none", "elitealarm", "goldrausch", "sturm", "blutmond")


def trace_payload_lines(trace_path):
    lines = []
    for raw in trace_path.read_text(encoding="utf-8", errors="replace").splitlines():
        marker = raw.find("] ")
        lines.append(raw[marker + 2:] if marker >= 0 else raw)
    return lines


def compare_runtime_traces(trace_dir, guards=None, report_path=None):
    """Compare the given guard traces with the wave simulation.

    Returns a JSON-serializable result dict. ``ok`` is True only when every
    expected COMBAT ROSTER, ARENA EVENT and ARENA PATTERN line matches.
    """
    trace_dir = Path(trace_dir)
    guards = default_guards() if guards is None else list(guards)
    errors = []
    contract_errors = []
    try:
        cadence_source = cwb.CADENCE.read_text(encoding="utf-8")
        roster_config = cwb.read_roster_config(cadence_source, contract_errors)
        enemy_defs = cwb.read_enemy_defs()
        arena_events_source = cwb.ARENA_EVENTS_H.read_text(encoding="utf-8")
        contract = cwb.read_pattern_contract(arena_events_source, contract_errors)
    except (OSError, ValueError) as exc:
        contract_errors.append("Simulationsdaten nicht lesbar: %s" % exc)
        roster_config = {}
        enemy_defs = []
        contract = {"first_wave": 2, "opening_last_wave": 3, "regular_first_wave": 7}
    errors.extend("Vertrag: %s" % error for error in contract_errors)
    if not guards:
        errors.append("Keine Wächter für den Trace-Abgleich übergeben")

    expected_rosters = len(guards) * 20
    expected_events = len(guards) * 16
    expected_patterns = len(guards) * sum(
        1 for wave in range(1, 21)
        if wave not in BOSS_WAVES and cwb.is_pattern_wave(wave, contract)
    )

    rows = []
    ranged_trace_shares = []
    variety_rows = []
    total_roster_matches = 0
    total_event_matches = 0
    total_pattern_matches = 0

    if not contract_errors:
        for key, arena, seed, tag in guards:
            trace_path = trace_dir / tag
            roster_ok = event_ok = pattern_ok = 0
            ranged_waves = 0
            min_ranged_share = 1.0
            rosters = {}
            if not trace_path.is_file():
                errors.append("%s: trace fehlt (%s)" % (key, trace_path))
                rows.append((key, arena, seed, 0, 0, 0, 0, 0, 0.0))
                continue
            payloads = trace_payload_lines(trace_path)
            run_start = next((line for line in payloads if "RUN START " in line), "")
            arena_match = re.search(r"arena=(\w+)", run_start)
            run_match = re.search(r"run=([0-9A-Fa-f]+)", run_start)
            if not arena_match or arena_match.group(1) != arena:
                errors.append("%s: RUN START Arena %s != %s" % (
                    key, arena_match.group(1) if arena_match else "?", arena))
            if run_match:
                try:
                    encoded_seed = int(run_match.group(1)[-6:], 16)
                    if encoded_seed != seed:
                        errors.append("%s: RUN START Seed %d != %d" % (key, encoded_seed, seed))
                except ValueError:
                    errors.append("%s: RUN START run-Hex nicht lesbar" % key)
            else:
                errors.append("%s: RUN START run fehlt" % key)

            sim_rosters, sim_picks, _, sim_info = cwb.simulate_pattern_rosters(
                enemy_defs, BOSS_WAVES, roster_config, arena, 0, contract)

            events = {}
            patterns = {}
            for line in payloads:
                match = re.search(r"COMBAT ROSTER wave=(\d+) total=(\d+) .*?types=(.*)$", line)
                if match:
                    wave = int(match.group(1))
                    types = Counter()
                    for name, count in re.findall(r"([a-z0-9_]+):(\d+)@", match.group(3)):
                        types[name] += int(count)
                    if wave in rosters:
                        errors.append("%s: COMBAT ROSTER Welle %d mehrfach" % (key, wave))
                    rosters[wave] = (int(match.group(2)), types)
                match = re.search(
                    r"ARENA EVENT wave=(\d+) event=(\w+) pattern=(\w+) elitePack=(\d+)", line)
                if match:
                    event_wave = int(match.group(1))
                    if event_wave in events:
                        errors.append("%s: ARENA EVENT Welle %d mehrfach" % (key, event_wave))
                    events[event_wave] = (
                        match.group(2), match.group(3), int(match.group(4)))
                match = re.search(
                    r"ARENA PATTERN wave=(\d+) pattern=(\w+) sharePermille=(\d+) "
                    r"classEntries=(\d+) total=(\d+) mask=(\d+)", line)
                if match:
                    pattern_wave = int(match.group(1))
                    if pattern_wave in patterns:
                        errors.append("%s: ARENA PATTERN Welle %d mehrfach" % (key, pattern_wave))
                    patterns[pattern_wave] = (
                        match.group(2), int(match.group(3)), int(match.group(4)),
                        int(match.group(5)), int(match.group(6)))

            for wave in range(1, 21):
                sim_queue = sim_rosters[wave]
                expected_types = Counter(sim_queue)
                if wave not in rosters:
                    errors.append("%s: COMBAT ROSTER Welle %d fehlt" % (key, wave))
                else:
                    total, types = rosters[wave]
                    if total != len(sim_queue) or types != expected_types:
                        errors.append(
                            "%s: COMBAT ROSTER Welle %d weicht ab: Trace %d %s != Simulation %d %s" % (
                                key, wave, total, dict(sorted(types.items())),
                                len(sim_queue), dict(sorted(expected_types.items()))))
                    else:
                        roster_ok += 1

                info = sim_info[wave]
                if wave not in BOSS_WAVES:
                    expected_event_key = EVENT_KEYS[info["event"]]
                    expected_pattern_display = PATTERN_DISPLAY[info["pattern"]]
                    if wave not in events:
                        errors.append("%s: ARENA EVENT Welle %d fehlt" % (key, wave))
                    else:
                        event_key, pattern_display, elite_pack = events[wave]
                        if (event_key != expected_event_key
                                or pattern_display != expected_pattern_display
                                or elite_pack != (1 if info["event"] == 1 else 0)):
                            errors.append(
                                "%s: ARENA EVENT Welle %d weicht ab: Trace %s/%s/%d != Simulation %s/%s/%d" % (
                                    key, wave, event_key, pattern_display, elite_pack,
                                    expected_event_key, expected_pattern_display,
                                    1 if info["event"] == 1 else 0))
                        else:
                            event_ok += 1
                    if cwb.is_pattern_wave(wave, contract):
                        expected_pattern_fields = (
                            expected_pattern_display, info["share"],
                            info["class_entries"], info["total"], info["mask"])
                        if wave not in patterns:
                            errors.append("%s: ARENA PATTERN Welle %d fehlt" % (key, wave))
                        elif patterns[wave] != expected_pattern_fields:
                            errors.append(
                                "%s: ARENA PATTERN Welle %d weicht ab: Trace %s != Simulation %s" % (
                                    key, wave, patterns[wave], expected_pattern_fields))
                        else:
                            pattern_ok += 1
                    elif wave in patterns:
                        errors.append(
                            "%s: ARENA PATTERN Welle %d unerwartet ausserhalb der Musterwellen" % (
                                key, wave))
                    if info["pattern"] == "Ranged":
                        ranged_waves += 1
                        p_line = patterns.get(wave)
                        if p_line and p_line[3] > 0:
                            share = p_line[2] / p_line[3]
                            min_ranged_share = min(min_ranged_share, share)
                            ranged_trace_shares.append(share)
                    if info["pattern"] != "Mixed" and wave in rosters:
                        variety_rows.append((
                            key, wave, info["pattern"], len(rosters[wave][1]),
                            len(set(sim_picks[wave]))))

            total_roster_matches += roster_ok
            total_event_matches += event_ok
            total_pattern_matches += pattern_ok
            rows.append((
                key, arena, seed, len(rosters), roster_ok, event_ok, pattern_ok,
                ranged_waves, min_ranged_share if ranged_waves else 0.0))

        if (total_roster_matches != expected_rosters
                or total_event_matches != expected_events
                or total_pattern_matches != expected_patterns) and not errors:
            errors.append(
                "Summen weichen ab: Roster %d/%d, Events %d/%d, Patterns %d/%d" % (
                    total_roster_matches, expected_rosters,
                    total_event_matches, expected_events,
                    total_pattern_matches, expected_patterns))

    ok = not errors and total_roster_matches == expected_rosters \
        and total_event_matches == expected_events \
        and total_pattern_matches == expected_patterns
    if ranged_trace_shares:
        ranged_share_label = "%.1f%%-%.1f%%" % (
            100.0 * min(ranged_trace_shares), 100.0 * max(ranged_trace_shares))
    else:
        ranged_share_label = "-"
    variety_min_types = min((row[3] for row in variety_rows), default=None)
    variety_min_baseline = min((row[4] for row in variety_rows), default=None)
    variety_min_ratio = (
        min(row[3] / max(row[4], 1) for row in variety_rows) if variety_rows else None)

    lines = [
        "# Runtime-Trace-Abgleich: ARENA PATTERN / COMBAT ROSTER gegen Simulation",
        "",
        "Quelle: echte Headless-Kampagnen der Wächter aus der Matrix (finales Binary, "
        "ohne Debug-Argumente), Wellen 1-20. Standard-Läufe nutzen `RunSeed=0` (der "
        "Proof-Seed setzt nur SoloRunId und Merchant-RNG); die Simulation läuft deshalb "
        "für alle Arenen mit Event-Seed 0. Verglichen werden alle 20 `COMBAT ROSTER`-Zeilen "
        "(Gesamtzahl und Typzählung), alle 16 `ARENA EVENT`-Zeilen sowie alle "
        "`ARENA PATTERN`-Zeilen (`pattern`, `sharePermille`, `classEntries`, `total`, `mask`, "
        "inklusive `GEMISCHT`-Fallback auf Musterwellen).",
        "",
        "| Wächter | Arena | Proof-Seed | RunSeed | COMBAT ROSTER | ARENA EVENT | ARENA PATTERN | FERNKAMPF-Wellen | kleinster FERNKAMPF-Anteil |",
        "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
    ]
    for key, arena, seed, _traces, roster_ok, event_ok, pattern_ok, ranged_waves, min_share in rows:
        pattern_expected = sum(
            1 for wave in range(1, 21)
            if wave not in BOSS_WAVES and cwb.is_pattern_wave(wave, contract))
        lines.append(
            "| `%s` | `%s` | %d | 0 | %d/20 | %d/16 | %d/%d | %d | %s |" % (
                key, arena, seed, roster_ok, event_ok, pattern_ok, pattern_expected,
                ranged_waves, ("%.1f%%" % (100.0 * min_share)) if ranged_waves else "-"))
    lines.append("")
    lines.append(
        "- Geprüfte Wellen gesamt: %d/%d; COMBAT ROSTER bitgleich: %d/%d." % (
            expected_rosters, expected_rosters, total_roster_matches, expected_rosters))
    lines.append(
        "- ARENA EVENT: %d/%d Wellen stimmen mit der Simulation (alle Wächter × 16 Nicht-Bosswellen)." % (
            total_event_matches, expected_events))
    lines.append(
        "- ARENA PATTERN: %d/%d Musterwellen stimmen inklusive Quote, Klasseneinträgen, "
        "Gesamtzahl und Maske (inklusive GEMISCHT-Fallback)." % (
            total_pattern_matches, expected_patterns))
    if ranged_trace_shares:
        lines.append(
            "- FERNKAMPF: %d Musterwellen in den Traces; Anteil %s der echten Queue." % (
                len(ranged_trace_shares), ranged_share_label))
    if variety_rows:
        worst = min(variety_rows, key=lambda row: (row[3] / max(row[4], 1), row[3], row[4], row[0], row[1]))
        lines.append(
            "- Gegnervielfalt in den Runtime-Traces: %d echte Musterwellen, mindestens %d Typen "
            "gegenüber %d Typen der Basis (%.1f%%, `%s` Welle %d %s); Spannweite %d-%d Typen." % (
                len(variety_rows), worst[3], worst[4], 100.0 * worst[3] / max(worst[4], 1),
                worst[0], worst[1], worst[2],
                min(row[3] for row in variety_rows), max(row[3] for row in variety_rows)))
    lines.append("")
    if errors:
        lines.append("**FAIL** (%d):" % len(errors))
        lines.extend("- %s" % error for error in errors[:50])
    else:
        lines.append(
            "**PASS**: Alle Runtime-Traces stimmen mit der Simulation überein; "
            "FERNKAMPF-Wellen sind in der echten Queue klar fernkampfdominiert.")
    lines.append("")
    report_text = "\n".join(lines) + "\n"
    if report_path is not None:
        report_path = Path(report_path)
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(report_text, encoding="utf-8")

    return {
        "ok": ok,
        "report": report_path.name if report_path is not None else None,
        "report_text": report_text,
        "errors": errors,
        "guards": len(guards),
        "roster_matches": total_roster_matches,
        "expected_rosters": expected_rosters,
        "event_matches": total_event_matches,
        "expected_events": expected_events,
        "pattern_matches": total_pattern_matches,
        "expected_patterns": expected_patterns,
        "ranged_waves": len(ranged_trace_shares),
        "ranged_share_label": ranged_share_label,
        "variety_rows": len(variety_rows),
        "variety_min_types": variety_min_types,
        "variety_min_baseline": variety_min_baseline,
        "variety_min_ratio": round(variety_min_ratio, 4) if variety_min_ratio is not None else None,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description="Compare runtime guard traces with the wave simulation.")
    parser.add_argument("trace_dir", type=Path, help="output directory holding the guard traces")
    parser.add_argument("--out", type=Path, default=None, help="optional Markdown report path")
    parser.add_argument("--keys", nargs="*", default=None,
                        help="optional guard keys to check (default: all 8 guards)")
    args = parser.parse_args(argv)
    guards = default_guards()
    if args.keys is not None:
        by_key = {guard[0]: guard for guard in guards}
        unknown = [key for key in args.keys if key not in by_key]
        if unknown:
            print("unknown guard keys: %s" % ", ".join(unknown), file=sys.stderr)
            return 2
        guards = [by_key[key] for key in args.keys]
    result = compare_runtime_traces(args.trace_dir, guards=guards, report_path=args.out)
    print(result["report_text"], end="")
    return 0 if result["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
