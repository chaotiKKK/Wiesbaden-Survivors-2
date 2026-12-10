#!/usr/bin/env python3
"""Wertet den Wellen-Playtest aus Docs/Playtest-Wellen-1-20.md aus.

Die Kurve kommt aus `WS2WaveCadence.cpp`, der Rüstungsfaktor aus
`WS2Crowd.cpp`, Gegner aus `Data/enemies.csv`, Startwaffen-Stufen aus
`Data/weapons.csv`, die Beobachtungen aus den Traces.
TTK-Werte sind berechnet (kein Spieler-Auto-Zielen), keine Messung.
Mit `--trace` werden die Marker spawnbewusst (erster Spawn je Typ).

Beispiele:
  python Tools/playtest_waves.py
  python Tools/playtest_waves.py --trace Build/playtest_standard.trace.log \\
      --damage Build/playtest_damage.trace.log \\
      --campaign Build/ranged-warnings/final/campaign/events.trace
"""
from __future__ import annotations

import argparse
import csv
import math
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CADENCE = ROOT / "Source/WS2Gameplay/Private/WS2WaveCadence.cpp"
CROWD = ROOT / "Source/WS2Gameplay/Private/WS2Crowd.cpp"
ENEMIES = ROOT / "Data/enemies.csv"
WEAPONS = ROOT / "Data/weapons.csv"
DEFAULT_TRACE = ROOT / "Build/playtest_standard.trace.log"
DEFAULT_DAMAGE = ROOT / "Build/playtest_damage.trace.log"

START_RE = re.compile(r"WAVE CADENCE START mode=(\w+) wave=(\d+) duration=([\d.]+) queued=(\d+)")
SPAWN_RE = re.compile(r"WAVE CADENCE SPAWN mode=\w+ wave=(\d+).*?id=(\w+)")
DROP_RE = re.compile(r"WAVE SPAWN DROP wave=(\d+).*?reason=(\w+)")
END_RE = re.compile(
    r"WAVE CADENCE END mode=(\w+) wave=(\d+) elapsed=([\d.]+) started=(\d+) spawned=(\d+) remaining=(\d+) "
    r"retries=(\d+) unsafe=(\d+) capacity=(\d+) pending=(\d+) failed=(\d+) queued=(\d+) "
    r"alive=(\d+) cap=(\d+) ok=(\d+) reason=(\w+)")
LEFT_RE = re.compile(r"WAVE SPAWN LEFT wave=(\d+) reason=(\w+) index=(\d+) id=(\w+) queued=(\d+)")
STALL_RE = re.compile(r"WAVE SPAWN STALL wave=(\d+) t=([\d.]+) alive=(\d+) queued=(\d+) cap=(\d+)")
PAWN_DAMAGE_RE = re.compile(r"PLAYER DAMAGE pawn=\S+ kind=(\w+) wave=(\d+) taken=([0-9.]+)")
CAMPAIGN_RE = re.compile(
    r"PLAYER DAMAGE pawn=\S+ kind=(\w+) wave=(\d+) taken=([0-9.]+).*?before=([0-9.]+)")


def read_curve() -> tuple[float, float, float, float]:
    text = CADENCE.read_text(encoding="utf-8")
    values = {}
    for name in ("HealthBase", "HealthPerWave", "DamageBase", "DamagePerWave"):
        match = re.search(rf"constexpr float {name} = ([0-9.]+)f;", text)
        if not match:
            raise SystemExit(f"Konstante {name} fehlt in {CADENCE}")
        values[name] = float(match.group(1))
    return (values["HealthBase"], values["HealthPerWave"],
            values["DamageBase"], values["DamagePerWave"])


def read_enemies() -> dict[str, dict[str, float]]:
    return {row["id"]: {"hp": float(row["hp"]), "dmg": float(row["dmg"]),
                        "armor": float(row["armor"] or 0), "radius": float(row["r"])}
            for row in csv.DictReader(ENEMIES.open(encoding="utf-8"))}


def read_weapon_tiers(weapon: str = "loeschwasser") -> list[tuple[str, float, float]]:
    tiers = {}
    for row in csv.DictReader(WEAPONS.open(encoding="utf-8")):
        if row["id"] == weapon:
            tiers[int(row["tier"])] = (f"T{row['tier']}", float(row["damage"]),
                                        float(row["cooldown"]))
    return [tiers[key] for key in sorted(tiers)]


def health_scale(wave: int, base: float, per_wave: float) -> float:
    return base + per_wave * (min(max(wave, 1), 20) - 1)


def damage_scale(wave: int, base: float, per_wave: float) -> float:
    return base + per_wave * (min(max(wave, 1), 20) - 1)


def read_armor_scale() -> float:
    match = re.search(r"constexpr float ArmorMitigationPerPoint = ([0-9.]+)f;",
                      CROWD.read_text(encoding="utf-8"))
    if not match:
        raise SystemExit(f"Konstante ArmorMitigationPerPoint fehlt in {CROWD}")
    return float(match.group(1))


ARMOR_SCALE = read_armor_scale()


def ttk(hp: float, damage: float, cooldown: float, armor: float) -> float:
    effective = damage - armor * ARMOR_SCALE
    if effective <= 0:
        return math.inf
    return hp / ((damage / cooldown) * (effective / damage))


def read_trace(path: Path) -> dict:
    data: dict = {"starts": {}, "spawns": defaultdict(Counter), "drops": defaultdict(Counter),
                  "ends": {}, "left": defaultdict(Counter), "stalls": defaultdict(list)}
    for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        match = START_RE.search(line)
        if match:
            data["starts"][int(match.group(2))] = (match.group(1), float(match.group(3)),
                                                   int(match.group(4)))
            continue
        match = SPAWN_RE.search(line)
        if match:
            data["spawns"][int(match.group(1))][match.group(2)] += 1
            continue
        match = DROP_RE.search(line)
        if match:
            data["drops"][int(match.group(1))][match.group(2)] += 1
            continue
        match = END_RE.search(line)
        if match:
            data["ends"][int(match.group(2))] = {
                "elapsed": float(match.group(3)), "started": int(match.group(4)),
                "spawned": int(match.group(5)), "remaining": int(match.group(6)),
                "retries": int(match.group(7)), "unsafe": int(match.group(8)),
                "capacity": int(match.group(9)), "pending": int(match.group(10)),
                "failed": int(match.group(11)), "alive": int(match.group(13)),
                "cap": int(match.group(14)), "ok": int(match.group(15)),
                "reason": match.group(16)}
            continue
        match = LEFT_RE.search(line)
        if match:
            data["left"][int(match.group(1))][match.group(4)] += 1
            continue
        match = STALL_RE.search(line)
        if match:
            data["stalls"][int(match.group(1))].append(
                (float(match.group(2)), int(match.group(3)), int(match.group(4))))
    data["first_spawn"] = {name: min(wave for wave, counts in data["spawns"].items()
                                     if name in counts)
                           for name in {key for counts in data["spawns"].values() for key in counts}}
    return data


def print_trace(path: Path, data: dict) -> None:
    print(f"\n## Trace {path.relative_to(ROOT) if path.is_relative_to(ROOT) else path}")
    print("| Welle | Modus | Dauer | Queue | Spawns | Drops | Typen |")
    print("|---|---|---|---|---|---|---|")
    for wave in sorted(data["starts"]):
        mode, duration, queued = data["starts"][wave]
        spawn_total = sum(data["spawns"][wave].values())
        drops = ", ".join(f"{reason} {count}" for reason, count in sorted(data["drops"][wave].items())) or "-"
        types = ", ".join(f"{name} {count}" for name, count in sorted(data["spawns"][wave].items())) or "-"
        print(f"| {wave} | {mode} | {duration:.0f} s | {queued} | {spawn_total} | {drops} | {types} |")
    if not data["ends"]:
        return
    print("\n### Abrechnung am Wellenende")
    print("| Welle | Start | Spawn | Rest | Wiederholungen (unsicher/Cap) | Lebend | Cap | ok |")
    print("|---|---|---|---|---|---|---|---|")
    for wave in sorted(data["ends"]):
        end = data["ends"][wave]
        print(f"| {wave} | {end['started']} | {end['spawned']} | {end['remaining']} | "
              f"{end['retries']} ({end['unsafe']}/{end['capacity']}) | {end['alive']} | {end['cap']} | "
              f"{'ja' if end['ok'] else 'NEIN'} |")
    for wave in sorted(data["left"]):
        names = ", ".join(f"{name} {count}" for name, count in sorted(data["left"][wave].items()))
        print(f"- Reste in Welle {wave} nach Typ: {names}")
    for wave in sorted(data["stalls"]):
        rows = data["stalls"][wave]
        first = rows[0][0]
        last = rows[-1][0]
        print(f"- Rückstau Welle {wave}: {len(rows)} Sekunden, ab t = {first:.1f} s bis {last:.1f} s, "
              f"lebend {rows[0][1]}, Rest {rows[-1][2]}")
    broken = [wave for wave, end in data["ends"].items() if not end["ok"]]
    print(f"\n**Abrechnung: {'PASS' if not broken else 'FAIL ' + str(broken)}** "
          "(Start = Spawn + Rest; ein Drop bleibt in der Queue und wird erneut versucht)")


def print_curve(base_h: float, per_h: float, base_d: float, per_d: float,
                enemies: dict[str, dict[str, float]], tiers: list[tuple[str, float, float]],
                first_spawn: dict[str, int] | None = None) -> None:
    print("## HealthPerWave / DamagePerWave (Kurve aus WS2WaveCadence.cpp)")
    print(f"Health: {base_h:.2f} + {per_h:.2f}*(Welle-1), Damage: {base_d:.2f} + {per_d:.2f}*(Welle-1)")
    print(f"Rüstung: {ARMOR_SCALE:.2f} × Rüstung pro Treffer (WS2Crowd.cpp)")
    t2, t3 = tiers[2], tiers[3]
    print(f"\nTTK {t2[0]} ({t2[1]:.0f}/{t2[2]:.2f}={t2[1] / t2[2]:.1f} DPS) / "
          f"{t3[0]} ({t3[1]:.0f}/{t3[2]:.2f}={t3[1] / t3[2]:.1f} DPS), mit Rüstung")
    print("| Welle | H-Scale | Läufer | Schlurfer | Panzer | Elite | Koloss | TTK Panzer T2/T3 | TTK Elite T2/T3 |")
    print("|---|---|---|---|---|---|---|---|---|")
    for wave in range(1, 21):
        scale = health_scale(wave, base_h, per_h)
        hp = {key: enemies[key]["hp"] * scale for key in
              ("runner", "walker", "tank", "elite", "juggernaut")}
        row = f"| {wave} | {scale:.2f}× |" + "".join(f" {hp[key]:.0f} |" for key in
                                                    ("runner", "walker", "tank", "elite", "juggernaut"))
        for key in ("tank", "elite"):
            armor = enemies[key]["armor"]
            row += (f" {ttk(hp[key], t2[1], t2[2], armor):.1f} /"
                    f" {ttk(hp[key], t3[1], t3[2], armor):.1f} s |")
        print(row)

    print("\nKontakt-DPS (Nicht-Melee) und Melee-Schwung pro Treffer (Damage-Scale):")
    print("| Welle | Kontakt Panzer | Kontakt Elite | Kontakt Koloss | Schwung Schlurfer | Schwung Läufer |")
    print("|---|---|---|---|---|---|")
    for wave in (1, 5, 10, 15, 20):
        scale = damage_scale(wave, base_d, per_d)
        print(f"| {wave} | {enemies['tank']['dmg'] * scale * 1.8:.1f} |"
              f" {enemies['elite']['dmg'] * scale * 1.8:.1f} |"
              f" {enemies['juggernaut']['dmg'] * scale * 1.8:.1f} |"
              f" {enemies['walker']['dmg'] * scale:.1f} |"
              f" {enemies['runner']['dmg'] * scale:.1f} |")

    print("\nMarker (TTK > 5 s, mit Rüstung; erster Spawn je Typ aus der Trace-Tabelle):")
    for key, label in (("walker", "Schlurfer"), ("tank", "Panzer"),
                       ("elite", "Elite"), ("juggernaut", "Koloss")):
        info = enemies[key]
        first = (first_spawn or {}).get(key)
        start = first or 1
        where = f" (erster Spawn W{first})" if first else " (ohne Spawn-Daten)"
        for tier in (tiers[0], tiers[2], tiers[3]):
            if tier[0] == "T0" and info["armor"] * ARMOR_SCALE >= tier[1]:
                print(f"- {label} @ {tier[0]}: 0 Schaden/Treffer, nie killbar{where}")
                continue
            holds = [wave for wave in range(start, 21)
                     if ttk(info["hp"] * health_scale(wave, base_h, per_h),
                            tier[1], tier[2], info["armor"]) > 5.0]
            if holds:
                print(f"- {label} @ {tier[0]}: TTK > 5 s ab W{holds[0]} "
                      f"({ttk(info['hp'] * health_scale(holds[0], base_h, per_h), tier[1], tier[2], info['armor']):.1f} s){where}")
            else:
                print(f"- {label} @ {tier[0]}: TTK ≤ 5 s über die ganze Kurve{where}")


def print_damage(path: Path, label: str) -> None:
    print(f"\n## Treffer {label}: {path}")
    rows: dict[int, dict[str, list[float]]] = defaultdict(lambda: defaultdict(list))
    for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        match = PAWN_DAMAGE_RE.search(line)
        if match:
            rows[int(match.group(2))][match.group(1)].append(float(match.group(3)))
    for wave in sorted(rows):
        parts = [f"{kind}: max {max(values):.2f}, {len(values)}×, Summe {sum(values):.1f}"
                 for kind, values in sorted(rows[wave].items())]
        print(f"- Welle {wave}: {'; '.join(parts)}")


def print_campaign(path: Path) -> None:
    print(f"\n## Historische Spur (Build 0.2.0): {path}")
    rows: dict[int, dict[str, list[float]]] = defaultdict(lambda: defaultdict(list))
    hp: dict[int, list[float]] = defaultdict(list)
    for line in path.read_text(encoding="utf-8", errors="ignore").splitlines():
        match = CAMPAIGN_RE.search(line)
        if match:
            wave = int(match.group(2))
            rows[wave][match.group(1)].append(float(match.group(3)))
            hp[wave].append(float(match.group(4)))
    hits = sum(len(values) for wave in rows.values() for values in wave.values())
    print(f"- echte Pawn-Treffer: {hits} (die Datei enthält zusätzlich HUD-VIEW- und SHOT-Zeilen)")
    for wave in sorted(rows):
        parts = [f"{kind}: max {max(values):.2f} ({len(values)}×)"
                 for kind, values in sorted(rows[wave].items())]
        print(f"- Welle {wave}: {'; '.join(parts)}; HP {min(hp[wave]):.1f}–{max(hp[wave]):.1f}")


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--trace", type=Path,
                        default=DEFAULT_TRACE if DEFAULT_TRACE.exists() else None,
                        help="Trace eines Laufs (WAVE CADENCE START/SPAWN/DROP)")
    parser.add_argument("--damage", type=Path,
                        default=DEFAULT_DAMAGE if DEFAULT_DAMAGE.exists() else None,
                        help="Trace eines Laufs ohne Unverwundbarkeit (PLAYER DAMAGE)")
    parser.add_argument("--campaign", type=Path, default=None,
                        help="historische Kampagnenspur (Build 0.2.0), nur Größenordnung")
    args = parser.parse_args()

    base_h, per_h, base_d, per_d = read_curve()
    trace_data = read_trace(args.trace) if args.trace else None
    first_spawn = trace_data["first_spawn"] if trace_data else None
    print_curve(base_h, per_h, base_d, per_d, read_enemies(), read_weapon_tiers(), first_spawn)
    if trace_data:
        print_trace(args.trace, trace_data)
    if args.damage:
        print_damage(args.damage, "ohne Unverwundbarkeit")
    if args.campaign:
        print_campaign(args.campaign)
    print("\nTTK ist berechnet (kein Auto-Zielen im Headless-Lauf), nicht gemessen.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
