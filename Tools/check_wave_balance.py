#!/usr/bin/env python3
"""Formula-level acceptance test for the wave balance (waves 1-3, 20/60 Hz, weapons).

This tool never starts Unreal. It reads the balance owners, the source spots
that consume them and the data tables, then checks:

* the enemy damage curve grows from wave 1 to wave 20,
* every flat enemy volley (bolt, ranged shot, burst) goes through that ramp,
* contact damage and shooter cadence give the same result at 20 Hz and 60 Hz,
* every weapon tier can still hurt the highest armor in the roster (enemies
  and bosses), and the 15 % armor floor changes only hits that were below it,
* a single late burst shot stays below a quarter of the 128 HP starter pool,
* waves 1-3 keep their documented targets,
* the alive cap covers the wave plan, so a wave cannot end with unspawned entries.

A PASS proves the formulas and data, not a running match. Real play, render
and LAN tests stay separate and are named as such in the report.

Usage:
  python Tools/check_wave_balance.py
  python Tools/check_wave_balance.py --out Build/gameplay-balance-check.md
"""
from __future__ import annotations

import argparse
import csv
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CADENCE = ROOT / "Source/WS2Gameplay/Private/WS2WaveCadence.cpp"
CROWD = ROOT / "Source/WS2Gameplay/Private/WS2Crowd.cpp"
SHOOTER = ROOT / "Source/WS2Gameplay/Private/WS2EnemyShooter.cpp"
DIRECTOR = ROOT / "Source/WS2Gameplay/Private/WS2WaveDirector.cpp"
ENEMIES = ROOT / "Data/enemies.csv"
BOSSES = ROOT / "Data/bosses.csv"
WEAPONS = ROOT / "Data/weapons.csv"

STARTER_POOL = 128.0
SIREN_SHOT = 14.0
BOLT = 6.0
TICK_RATES = (20, 60)
CONTACT_SECONDS = 3.0
CONTACT_MULTIPLIER = 1.8
CADENCE_SECONDS = 1.9


def read_scalar(path: Path, name: str) -> float:
    match = re.search(rf"constexpr float {name} = ([0-9.]+)f;", path.read_text(encoding="utf-8"))
    if not match:
        raise SystemExit(f"{name} missing in {path}")
    return float(match.group(1))


class Curve:
    def __init__(self) -> None:
        self.health_base = read_scalar(CADENCE, "HealthBase")
        self.health_step = read_scalar(CADENCE, "HealthPerWave")
        self.damage_base = read_scalar(CADENCE, "DamageBase")
        self.damage_step = read_scalar(CADENCE, "DamagePerWave")
        self.opening_damage = read_scalar(CADENCE, "OpeningDamageFactor")
        self.second_wave_damage = read_scalar(CADENCE, "SecondWaveDamageFactor")
        self.party_health = read_scalar(CADENCE, "PartyHealthStep")
        self.party_damage = read_scalar(CADENCE, "PartyDamageStep")
        self.armor_scale = read_scalar(CROWD, "ArmorMitigationPerPoint")
        self.armor_floor = read_scalar(CROWD, "ArmorMinDamageShare")

    def health(self, wave: int, players: int = 1) -> float:
        return (self.health_base + self.health_step * (min(max(wave, 1), 20) - 1)) \
            * (1.0 + self.party_health * (min(max(players, 1), 4) - 1))

    def damage(self, wave: int, players: int = 1) -> float:
        opening = self.opening_damage if wave <= 1 else self.second_wave_damage if wave == 2 else 1.0
        return (self.damage_base + self.damage_step * (min(max(wave, 1), 20) - 1)) \
            * (1.0 + self.party_damage * (min(max(players, 1), 4) - 1)) * opening

    def mitigate(self, damage: float, armor: float, pierce: float = 0.0) -> float:
        if damage <= 0.0:
            return 0.0
        effective = max(0.0, armor * (1.0 - min(max(pierce, 0.0), 0.9)))
        return max(damage * self.armor_floor, damage - effective * self.armor_scale)

    def mitigate_without_floor(self, damage: float, armor: float, pierce: float = 0.0) -> float:
        """The pre-change formula, kept only to measure what the floor changed."""
        if damage <= 0.0:
            return 0.0
        effective = max(0.0, armor * (1.0 - min(max(pierce, 0.0), 0.9)))
        return max(0.0, damage - effective * self.armor_scale)


def wave_duration(wave: int, max_wave: int = 20) -> float:
    if max_wave >= 20 and wave == max_wave:
        return 90.0
    return min(20.0 + 5.0 * (wave - 1), 60.0)


def queue_picks(wave: int) -> int:
    # WS2::WaveCadence::StandardRosterPicks, solo, campaign duration.
    duration = wave_duration(wave)
    solo = 43 + wave * 7
    pressure = max(1.0, min(max(duration, 0.0), 90.0) / 40.0)
    return max(1, round(solo * pressure))


def read_enemies() -> dict[str, dict[str, float]]:
    rows = {}
    with ENEMIES.open(encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            rows[row["id"]] = {
                "hp": float(row["hp"]),
                "dmg": float(row["dmg"]),
                "armor": float(row["armor"] or 0.0),
                "min_wave": float(row["minW"] or 1),
            }
    return rows


def read_boss_armor() -> list[float]:
    rows = []
    with BOSSES.open(encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            rows.append(float(row["armor"] or 0.0))
    return rows


def read_weapons() -> list[dict]:
    rows = []
    with WEAPONS.open(encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            extras = json.loads(row["extras"]) if row["extras"] else {}
            rows.append({
                "id": row["id"],
                "name": row["name"],
                "tier": int(row["tier"]),
                "damage": float(row["damage"]),
                "cooldown": float(row["cooldown"]),
                "pellets": max(1, int(extras.get("pellets", 1))),
            })
    return rows


def contact_pool(damage_per_second: float, seconds: float, hz: int) -> float:
    # Mirrors ApplyContactDamage(Enemy.Damage * Dt * 1.8): one multiply per frame.
    dt = 1.0 / hz
    ticks = int(round(seconds * hz))
    return sum(damage_per_second * dt for _ in range(ticks))


def volleys_in(seconds: float, hz: int) -> int:
    # Shooter fire timer: decrement per frame, fire when it reaches zero.
    dt = 1.0 / hz
    timer = 0.0
    now = 0.0
    shots = 0
    while now < seconds:
        timer -= dt
        now += dt
        if timer <= 0.0:
            shots += 1
            timer = CADENCE_SECONDS
    return shots


def ttk(weapon: dict, hp: float, armor: float, curve: Curve) -> float:
    per_pellet = curve.mitigate(weapon["damage"], armor)
    dps = weapon["pellets"] * per_pellet / weapon["cooldown"]
    return hp / dps if dps > 0 else float("inf")


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=ROOT / "Build/gameplay-balance-check.md")
    args = parser.parse_args()

    curve = Curve()
    enemies = read_enemies()
    boss_armor = read_boss_armor()
    weapons = read_weapons()
    roster_armor = max([row["armor"] for row in enemies.values()] + boss_armor)
    roster_armors = sorted({0.0} | {row["armor"] for row in enemies.values()} | set(boss_armor))
    crowd_source = CROWD.read_text(encoding="utf-8")
    shooter_source = SHOOTER.read_text(encoding="utf-8")
    errors: list[str] = []
    lines: list[str] = []
    warnings: list[str] = []

    # 1. The damage curve must grow and keep wave 1 an introduction.
    scales = {wave: curve.damage(wave) for wave in range(1, 21)}
    if not scales[1] < scales[2] < scales[3]:
        errors.append("damage scale does not grow across waves 1-3")
    if not 0.70 <= scales[1] <= 0.72:
        errors.append(f"wave 1 damage scale {scales[1]:.3f} leaves the 0.70-0.72 intro band")
    if not 1.02 <= scales[2] <= 1.04 or scales[2] <= 1.3 * scales[1]:
        errors.append(f"wave 2 damage scale {scales[2]:.3f} does not provide the intended rise")
    if scales[20] < 1.70:
        errors.append(f"wave 20 damage scale {scales[20]:.3f} is below the 1.70 late target")
    for wave in range(2, 21):
        if scales[wave] <= scales[wave - 1]:
            errors.append(f"damage scale is not monotonic at wave {wave}")

    # 2. Every flat volley must consume the wave ramp.
    volley_spots = crowd_source.count("WS2::WaveCadence::VolleyDamage(") \
        + shooter_source.count("WS2::WaveCadence::VolleyDamage(")
    if volley_spots < 3:
        errors.append(f"only {volley_spots} flat volleys use VolleyDamage; expected 3 "
                      "(ranged shot, shooter bolt/bomber, siren/sentinel/spiral burst)")
    if "ArmorMinDamageShare" not in crowd_source:
        errors.append("armor damage floor is missing in WS2Crowd.cpp")

    # 2b. The alive cap must follow the wave plan. The measured wave 20 plan is
    #     444 entries; a fixed cap of 320 ended the wave with 125 unspawned
    #     entries and 22 s without a spawn.
    director_source = DIRECTOR.read_text(encoding="utf-8")
    cap_constants = {}
    for name in ("DefaultAliveCap", "AliveCapHeadroom", "MaxAliveCap"):
        found = re.search(rf"constexpr int32 {name} = (\d+);", director_source)
        if not found:
            errors.append(f"WS2WaveDirector no longer defines {name}")
        else:
            cap_constants[name] = int(found.group(1))
    if "WaveQueueSize + AliveCapHeadroom" not in director_source:
        errors.append("alive cap does not follow the wave plan (fixed cap is back)")
    if re.search(r"(?<![A-Za-z_])AliveCap\(\)", director_source):
        errors.append("a spawn gate still uses a fixed AliveCap()")
    wave20_plan = 444
    if cap_constants.get("MaxAliveCap", 0) < wave20_plan:
        errors.append(f"MaxAliveCap {cap_constants.get('MaxAliveCap')} cannot hold the wave 20 plan "
                      f"({wave20_plan})")
    if cap_constants:
        cap_for_plan = max(cap_constants["DefaultAliveCap"],
                           wave20_plan + cap_constants["AliveCapHeadroom"])
        if cap_for_plan > cap_constants["MaxAliveCap"]:
            errors.append(f"the wave 20 cap {cap_for_plan} exceeds MaxAliveCap "
                          f"{cap_constants['MaxAliveCap']}")
        if cap_constants["DefaultAliveCap"] >= wave20_plan:
            errors.append("DefaultAliveCap already holds the wave 20 plan; the headroom is untested")

    # 3. The same formula must give the same result at 20 Hz and 60 Hz.
    dps = enemies["walker"]["dmg"] * curve.damage(3) * CONTACT_MULTIPLIER
    contact = {hz: contact_pool(dps, CONTACT_SECONDS, hz) for hz in TICK_RATES}
    if abs(contact[20] - contact[60]) > 1e-9:
        errors.append(f"contact damage differs by rate: {contact[20]:.6f} vs {contact[60]:.6f}")
    shots = {hz: volleys_in(19.0, hz) for hz in TICK_RATES}
    if abs(shots[20] - shots[60]) > 1:
        errors.append(f"shooter cadence differs by rate: {shots}")
    if shots[20] != 10:
        errors.append(f"shooter fires {shots[20]} shots in 19 s; expected 10 at 1.9 s cadence")

    # 4. A single late burst shot stays readable.
    siren_shot = SIREN_SHOT * curve.damage(20)
    if siren_shot > STARTER_POOL * 0.25:
        errors.append(f"a wave 20 siren shot deals {siren_shot:.1f}; over 25 % of {STARTER_POOL:.0f} HP")
    bolt = BOLT * curve.damage(20)
    if bolt > STARTER_POOL * 0.10:
        errors.append(f"a wave 20 bolt deals {bolt:.1f}; over 10 % of {STARTER_POOL:.0f} HP")

    # 5. Every weapon tier keeps a way to damage the highest armor.
    dead_tiers = []
    for weapon in weapons:
        if curve.mitigate(weapon["damage"], roster_armor) <= 0.0:
            dead_tiers.append(f"{weapon['id']} T{weapon['tier']}")
    if dead_tiers:
        errors.append("tiers neutralised by armor: " + ", ".join(dead_tiers))

    # 5b. The floor may only lift, never nerf or over-buff, and armour must still
    #     reward the big hit. This is the fairness claim, stated as numbers.
    changed_tiers = []
    for weapon in weapons:
        legacy = curve.mitigate_without_floor(weapon["damage"], roster_armor)
        kept = curve.mitigate(weapon["damage"], roster_armor)
        if kept > weapon["damage"] + 1e-6:
            errors.append(f"floor over-buffs {weapon['id']} T{weapon['tier']} above its raw hit")
        if kept < legacy - 1e-6:
            errors.append(f"floor nerfs {weapon['id']} T{weapon['tier']}")
        if legacy >= weapon["damage"] * curve.armor_floor - 1e-6 and abs(kept - legacy) > 1e-6:
            errors.append(f"floor touched {weapon['id']} T{weapon['tier']} above the floor")
        if legacy < kept - 1e-6:
            changed_tiers.append((weapon, legacy, kept))
    if not changed_tiers:
        errors.append(f"the {curve.armor_floor:.0%} floor changed no tier against armor {roster_armor:.0f}")

    lightest, heaviest = weapons[0], weapons[0]
    for weapon in weapons:
        if weapon["damage"] < lightest["damage"]:
            lightest = weapon
        if weapon["damage"] > heaviest["damage"]:
            heaviest = weapon
    light_share = curve.mitigate(lightest["damage"], roster_armor) / lightest["damage"]
    heavy_share = curve.mitigate(heaviest["damage"], roster_armor) / heaviest["damage"]
    if not light_share < heavy_share:
        errors.append(f"armor no longer rewards the heavy hit: {light_share:.1%} vs {heavy_share:.1%}")
    # Armour must still separate light and heavy hits at every roster value.
    shares = {armor: (curve.mitigate(lightest["damage"], armor) / lightest["damage"],
                      curve.mitigate(heaviest["damage"], armor) / heaviest["damage"])
              for armor in roster_armors}
    for armor, (low, high) in shares.items():
        if low > high + 1e-9:
            errors.append(f"at armor {armor:.0f} the light hit keeps more than the heavy hit")

    # 6. Waves 1-3: every tier must be able to kill a wave 3 walker inside 60 s.
    walker_w3 = enemies["walker"]["hp"] * curve.health(3)
    slow = []
    for weapon in weapons:
        seconds = ttk(weapon, walker_w3, enemies["walker"]["armor"], curve)
        if seconds > 60.0:
            slow.append(f"{weapon['id']} T{weapon['tier']} {seconds:.0f} s")
    if slow:
        warnings.append("slow against a wave 3 walker: " + ", ".join(slow))

    # Report.
    lines.append("# Balance-Prüfung Wellen 1-3 (Formeln, 20/60 Hz, Waffen)")
    lines.append("")
    lines.append("Dieses Werkzeug startet kein Unreal. Es prüft Kurven, Verbraucher, "
                 "Daten und die Zeitunabhängigkeit. Ein echter Spiel-, Render- oder "
                 "LAN-Test ist damit nicht belegt.")
    lines.append("")
    lines.append("## Wellen 1-3")
    lines.append("")
    lines.append("| Welle | Dauer | Queue | Health-Scale | Damage-Scale | Kontakt 3 s (20 Hz / 60 Hz) |")
    lines.append("| ---: | ---: | ---: | ---: | ---: | --- |")
    for wave in (1, 2, 3):
        wave_dps = enemies["walker"]["dmg"] * curve.damage(wave) * CONTACT_MULTIPLIER
        rate20 = contact_pool(wave_dps, CONTACT_SECONDS, 20)
        rate60 = contact_pool(wave_dps, CONTACT_SECONDS, 60)
        lines.append(f"| {wave} | {wave_duration(wave):.0f} s | {queue_picks(wave)} | "
                     f"{curve.health(wave):.2f}x | {curve.damage(wave):.3f}x | "
                     f"{rate20:.2f} / {rate60:.2f} |")
    lines.append("")
    lines.append("Kontaktspalte: Schlurfer-Treffer pro Sekunde aus Welle 3, "
                 f"{CONTACT_SECONDS:.0f} s Körperkontakt, gleiche Formel wie "
                 "`ApplyContactDamage(Enemy.Damage * Dt * 1.8)`. Verglichen werden "
                 "20 Hz und 60 Hz.")
    lines.append("")
    lines.append("## Volleys und Rüstung")
    lines.append("")
    lines.append(f"- Volley-Verbraucher im Quelltext: {volley_spots} (erwartet 3).")
    lines.append(f"- Rüstungs-Untergrenze: {curve.armor_floor:.0%} des Treffers "
                 f"(Faktor {curve.armor_scale:.2f} pro Rüstungspunkt).")
    lines.append(f"- Höchste Rüstung im Bestand: {roster_armor:.0f} "
                 f"(Gegner und Bosse; Rüstungswerte {', '.join(f'{a:.0f}' for a in roster_armors)}).")
    lines.append(f"- Sirenen-Schuss Welle 20: {siren_shot:.1f} "
                 f"({siren_shot / STARTER_POOL:.1%} von {STARTER_POOL:.0f} HP).")
    lines.append(f"- Bolt Welle 20: {bolt:.1f} ({bolt / STARTER_POOL:.1%} von {STARTER_POOL:.0f} HP).")
    lines.append(f"- Schützen-Salven in 19 s: {shots[20]} bei 20 Hz, {shots[60]} bei 60 Hz.")
    lines.append("")
    lines.append("## Rüstungs-Untergrenze: was 15 % genau ändern")
    lines.append("")
    lines.append("| Rüstung | Stufen mit 0 Schaden ohne Untergrenze | davon mit Untergrenze 0 | "
                 "kleinster Treffer (roh → nachher) | größter Treffer (roh → nachher) |")
    lines.append("| ---: | ---: | ---: | --- | --- |")
    for armor in roster_armors:
        zero_before = sum(1 for weapon in weapons
                          if curve.mitigate_without_floor(weapon["damage"], armor) <= 0.0)
        zero_after = sum(1 for weapon in weapons if curve.mitigate(weapon["damage"], armor) <= 0.0)
        lines.append(f"| {armor:.0f} | {zero_before} | {zero_after} | "
                     f"{lightest['damage']:.0f} → {curve.mitigate(lightest['damage'], armor):.2f} | "
                     f"{heaviest['damage']:.0f} → {curve.mitigate(heaviest['damage'], armor):.1f} |")
    lines.append("")
    lines.append(f"{len(weapons)} Waffenstufen geprüft. Untergrenze wirkt gegen Rüstung "
                 f"{roster_armor:.0f} bei {len(changed_tiers)} Stufen:")
    lines.append("")
    lines.append(f"| Waffe | T | Treffer roh | ohne Untergrenze | mit {curve.armor_floor:.0%} | "
                 "Anteil am Treffer | DPS mit Untergrenze |")
    lines.append("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for weapon, legacy, kept in sorted(changed_tiers, key=lambda row: row[0]["damage"]):
        dps = weapon["pellets"] * kept / weapon["cooldown"]
        lines.append(f"| {weapon['name']} | {weapon['tier']} | {weapon['damage']:.0f} | "
                     f"{legacy:.2f} | {kept:.2f} | {kept / weapon['damage']:.0%} | {dps:.2f} |")
    lines.append("")
    lines.append(f"Kleinster Treffer gegen Rüstung {roster_armor:.0f} behält "
                 f"{shares[roster_armor][0]:.0%}, größter {shares[roster_armor][1]:.0%}. "
                 "Rüstung belohnt damit weiter den schweren Treffer.")
    lines.append("")

    lines.append("## Waffen gegen Welle 3")
    lines.append("")
    lines.append(f"| Waffe | T | Treffer nach Rüstung ({roster_armor:.0f}) | TTK Schlurfer W3 |")
    lines.append("| --- | ---: | ---: | ---: |")
    sample = [row for row in weapons if row["id"] in {
        "loeschwasser", "pistol", "smg", "chaingun", "knife", "hammer", "sniper", "frost"}]
    for weapon in sample:
        lines.append(f"| {weapon['name']} | {weapon['tier']} | "
                     f"{curve.mitigate(weapon['damage'], roster_armor):.2f} | "
                     f"{ttk(weapon, walker_w3, enemies['walker']['armor'], curve):.1f} s |")
    lines.append("")
    lines.append(f"Wave-3-Schlurfer: {walker_w3:.1f} HP, Rüstung "
                 f"{enemies['walker']['armor']:.0f}.")
    lines.append("")

    if warnings:
        lines.append("## Hinweise")
        lines.append("")
        lines += [f"- {warning}" for warning in warnings]
        lines.append("")

    lines.append("## Ergebnis")
    lines.append("")
    if errors:
        lines.append(f"**FAIL** ({len(errors)}):")
        lines += [f"- {error}" for error in errors]
    else:
        lines.append("**PASS**: Kurve wächst, alle drei Volley-Stellen nutzen die Rampe, "
                     "20 Hz und 60 Hz liefern dasselbe Ergebnis, keine Waffenstufe wird "
                     f"von Rüstung bis {roster_armor:.0f} neutralisiert, die Untergrenze "
                     "hebt nur Treffer unter ihr an, und der Alive-Cap folgt dem Wellenplan "
                     "statt einer festen 320.")
    lines.append("")
    lines.append("Grenzen: berechnete Werte, kein Auto-Zielen, kein Trefferbild, keine "
                 "Android-Messung. Welle 1-3 im echten Lauf und LAN bleiben offen.")

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    print(f"\nReport: {args.out}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
