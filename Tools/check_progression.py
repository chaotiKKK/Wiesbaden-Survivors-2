#!/usr/bin/env python3
"""Formula-level acceptance test for the upgrade/shop curve (progression).

This tool never starts Unreal. It reads WS2Progression.h/.cpp, the game data and
the wave ramp, then simulates three builds over the measured level-up count of a
real 20-wave campaign (68 cards, level 74 - PLAYTEST-WINDOWS-20261210.md,
Nachtrag 12:15, Gruppe C):

* a balanced build, a damage build and a mobility/defense build,
* early / mid / late (waves 1, 2, 3, 8, 13, 20),
* the old rule (full amount, no ceiling) as a counterfactual,
* standing still (kill rate vs arrival rate) and moving (contact time),
* the measured late loadout (six weapons, 19 purchases) as the earned case,
* 20 Hz and 60 Hz tick rates,
* shop prices over the waves.

Since the 2026-12-16 balance pass this tool also reads the late-horde HP
constants, takes arrival rates from the current spawn plan (same source as
Tools/check_wave_balance.py) and uses that script's 5.0 s guard for the wave-1
runner. The card cap, standing, loadout, tick-rate, price and wiring checks
remain unchanged in scope.

A PASS proves the formulas and the wiring, not a running match. Real play,
render, Android and LAN tests stay separate and are named as such.

Usage:
  python Tools/check_progression.py
  python Tools/check_progression.py --out Build/progression-check.md
"""
from __future__ import annotations

import argparse
import csv
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "Source/WS2Gameplay/Private/WS2Progression.h"
GAMEMODE = ROOT / "Source/WS2Gameplay/Private/WS2GameMode.cpp"
PLAYER = ROOT / "Source/WS2Gameplay/Private/WS2PlayerPawn.cpp"
MERCHANT = ROOT / "Source/WS2Gameplay/Private/WS2MerchantDraw.cpp"
CADENCE = ROOT / "Source/WS2Gameplay/Private/WS2WaveCadence.cpp"
STATS = ROOT / "Content/Data/stats.json"
WEAPONS = ROOT / "Data/weapons.csv"
ENEMIES = ROOT / "Data/enemies.csv"
ITEMS = ROOT / "Data/items.csv"

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))
import check_wave_balance as wave_balance

# Reference campaign: the measured 10 December 2026 playtest (Gruppe C) gives
# 74 levels, 68 level cards and 6544 leftover material. Since the balance pass
# of 16 December 2026, arrival rates come from the current spawn plan
# (StandardRosterPicks and authored packs), not from the old measured queues.
MEASURED_LEVEL = 74
MEASURED_PICKS = 68
MEASURED_MATERIAL_LEFT = 6544
# 19 purchases: 4 Sonic, 4 Messer, 4 Frost, 3 Löschwasser, 2 MP, 2 Medischaum.
# The tiers are those of the measured 10 December loadout.
MEASURED_LOADOUT = [("pistol", 3), ("sonic", 3), ("knife", 3), ("frost", 3),
                    ("loeschwasser", 2), ("smg", 1)]
STARTER_HP = 110.0
# Same early guard as Tools/check_wave_balance.py (balance pass 2026-12-16).
WAVE1_RUNNER_TTK_MAX = 5.0

CAP_STAT = {
    "SpeedCapPct": "speed",
    "AttackSpeedCapPct": "atkSpd",
    "DamageCapPct": "dmgP",
    "RangedCapPct": "ranged",
    "MeleeCapPct": "melee",
    "ElementCapPct": "elem",
    "CritCapPoints": "crit",
    "CritDamageCapPct": "critDmg",
    "RangeCapPct": "range",
    "ArmorCapPoints": "armor",
    "DodgeCapPoints": "dodge",
    "LifestealCapPct": "lifesteal",
    "KnockbackCapPct": "knock",
    "RegenCapPerSecond": "hpRegen",
    "ExplosionSizeCapPct": "expSize",
    "PierceCapPoints": "pierce",
    "BounceCapPoints": "bounce",
    "EngineeringCapPoints": "eng",
    "LuckCapPoints": "luck",
    "HarvestCapPoints": "harvest",
    "XpGainCapPct": "xpGain",
    "AbilityRankCapPoints": "abilityRank",
    "AbilityCooldownCapPct": "abilityCdMod",
}

# Mirrors WS2Progression.cpp. Only stats with an offerAmount in stats.json reach
# a board, so every group needs three such stats or its card never varies.
OFFENSE = ["dmgP", "atkSpd", "ranged", "melee", "elem", "crit", "critDmg", "pierce", "expSize", "abilityRank"]
DEFENSE = ["maxHp", "hpRegen", "armor", "dodge", "speed", "lifesteal"]
UTILITY = ["range", "knock", "abilityCdMod"]
FOCUS = {"damage": "dmgP", "mobility": "speed", "balanced": "dmgP"}


def read_constants() -> tuple[dict[str, float], dict[str, float]]:
    text = HEADER.read_text(encoding="utf-8")
    values = {}
    for name, raw in re.findall(r"inline constexpr float (\w+) = ([0-9.]+)f;", text):
        values[name] = float(raw)
    caps = {CAP_STAT[name]: value for name, value in values.items()
            if name in CAP_STAT and value > 0.0}
    return values, caps


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8-sig", newline="") as handle:
        return list(csv.DictReader(handle))


def read_ramp(scalar: str) -> float:
    text = CADENCE.read_text(encoding="utf-8")
    match = re.search(rf"constexpr float {scalar} = ([0-9.]+)f;", text)
    if not match:
        raise SystemExit(f"{scalar} missing in {CADENCE}")
    return float(match.group(1))


def wave_duration(wave: int) -> float:
    return 90.0 if wave == 20 else min(20.0 + 5.0 * (wave - 1), 60.0)


def current_arrivals() -> dict[int, float]:
    """Solo arrival rate per second from the current spawn plan (waves 1..20)."""
    cadence = CADENCE.read_text(encoding="utf-8")
    roster_errors: list[str] = []
    roster = wave_balance.read_roster_config(cadence, roster_errors)
    if roster_errors:
        raise SystemExit("wave roster config unreadable: " + "; ".join(roster_errors))
    boss_match = re.search(r"constexpr\s+int32\s+BossWaves\[\]\s*=\s*\{([^}]*)\}", cadence)
    if not boss_match:
        raise SystemExit(f"BossWaves missing in {CADENCE}")
    boss_waves = {int(value) for value in re.findall(r"\d+", boss_match.group(1))}
    rosters, _ = wave_balance.simulate_rosters(wave_balance.read_enemy_defs(), boss_waves, roster)
    return {wave: len(queue) / wave_duration(wave) for wave, queue in rosters.items()}


def health_scale(wave: int) -> float:
    return read_ramp("HealthBase") + read_ramp("HealthPerWave") * (min(max(wave, 1), 20) - 1)


def enemy_health_scale(base_hp: float, wave: int) -> float:
    """Mirror WS2WaveCadence.cpp EnemyHealthScaleFor including late hordes."""
    scale = health_scale(wave)
    if base_hp > read_ramp("HordeHealthBaseHpCap"):
        return scale
    w = min(max(wave, 1), 20)
    scale *= 1.0 + read_ramp("HordeLateHealthPerWave") * max(
        0.0, w - read_ramp("HordeLateHealthStartWave"))
    scale *= 1.0 + read_ramp("HordeLateSurgePerWave") * max(
        0.0, w - read_ramp("HordeLateSurgeStartWave"))
    return scale


def damage_scale(wave: int) -> float:
    w = min(max(wave, 1), 20)
    return (read_ramp("DamageBase") + read_ramp("DamagePerWave") * (w - 1)
            + read_ramp("LateDamagePerWave") * max(0, w - 5))


class Rules:
    def __init__(self) -> None:
        values, self.caps = read_constants()
        self.decay = values["RepeatDecay"]
        self.floor = values["RepeatFloorShare"]
        self.price_growth = values["ItemPriceGrowthPerWave"]
        self.amounts = {row["id"]: float(row.get("offerAmount", 0) or 0)
                        for row in json.loads(STATS.read_text(encoding="utf-8-sig"))}

    def pick_amount(self, stat_id: str, prior: int) -> float:
        base = self.amounts.get(stat_id, 0.0)
        if base <= 0:
            return 0.0
        return base * max(self.floor, self.decay ** max(0, prior))

    def clamp_gain(self, stat_id: str, current: float, gain: float) -> float:
        if gain <= 0:
            return gain
        cap = self.caps.get(stat_id, 0.0)
        if cap <= 0:
            return gain
        return min(max(cap - current, 0.0), gain)

    def item_price(self, base: int, wave: int) -> int:
        return max(8, round(max(8, base) * (1 + self.price_growth * (min(max(wave, 1), 20) - 1))))


def plan_picks(picks: int, style: str) -> list[str]:
    """Deterministic stand-in for the seeded board: one card per group per level."""
    pools = {"offense": OFFENSE, "defense": DEFENSE, "utility": UTILITY}
    cursor = {"offense": 0, "defense": 0, "utility": 0}
    plan: list[str] = []
    for index in range(picks):
        if style == "damage":
            group = "offense"
        elif style == "mobility":
            group = "defense"
        else:
            group = ("offense", "defense", "utility")[index % 3]
        pool = pools[group]
        focus = FOCUS[style]
        if focus not in plan and focus in pool:
            plan.append(focus)
            continue
        plan.append(pool[cursor[group] % len(pool)])
        cursor[group] += 1
    return plan


def level_for_picks(picks: int) -> int:
    """Level share of a snapshot on the measured 68-card / level-74 curve."""
    return max(1, min(MEASURED_LEVEL, 1 + round((MEASURED_LEVEL - 1) * picks / MEASURED_PICKS)))


def simulate(plan: list[str], rules: Rules, legacy: bool,
             level: int = MEASURED_LEVEL) -> dict[str, float]:
    totals: dict[str, float] = {}
    picks: dict[str, int] = {}
    for stat_id in plan:
        current = totals.get(stat_id, 0.0)
        gain = rules.amounts.get(stat_id, 0.0)
        if not legacy:
            gain = rules.clamp_gain(stat_id, current, rules.pick_amount(stat_id, picks.get(stat_id, 0)))
        totals[stat_id] = current + gain
        picks[stat_id] = picks.get(stat_id, 0) + 1
    # The level bonus (+1 % damage per level) lives under the same ceiling now.
    bonus = float(max(0, level - 1))
    if not legacy:
        bonus = rules.clamp_gain("dmgP", totals.get("dmgP", 0.0), bonus)
    totals["dmgP"] = totals.get("dmgP", 0.0) + bonus
    totals["maxHp"] = STARTER_HP + 6.0 * max(0, level - 1)
    return totals


def mitigation(damage: float, armor: float, armor_scale: float = 0.30, floor: float = 0.15) -> float:
    if damage <= 0:
        return 0.0
    return max(damage * floor, damage - max(0.0, armor) * armor_scale)


def weapon_dps(weapons: dict[tuple[str, int], dict], loadout: list[tuple[str, int]],
               totals: dict[str, float], armor: float, wave: int) -> float:
    total = 0.0
    for weapon_id, tier in loadout:
        row = weapons.get((weapon_id, tier))
        if row is None:
            continue
        hit = mitigation(row["damage"], armor) * row["pellets"]
        crit_chance = min(0.75, row["crit"] + totals.get("crit", 0.0) / 100.0)
        crit_mult = row["critdmg"] + totals.get("critDmg", 0.0) / 100.0
        class_bonus = totals.get("melee" if row["melee"] else "ranged", 0.0)
        multiplier = ((1 + totals.get("dmgP", 0.0) / 100.0)
                      * (1 + class_bonus / 100.0)
                      * (1 + totals.get("atkSpd", 0.0) / 100.0)
                      * (1 + max(0.0, crit_chance) * (crit_mult - 1)))
        total += hit / row["cooldown"] * multiplier
    return total


def roster_average(enemies: list[dict], wave: int) -> tuple[float, float]:
    rows = [e for e in enemies if 1 <= int(float(e["minW"] or 1)) <= wave]
    weight = sum(float(e["w"] or 1) for e in rows) or 1.0
    hp = sum(float(e["hp"]) * enemy_health_scale(float(e["hp"]), wave) * float(e["w"] or 1)
             for e in rows) / weight
    armor = sum(float(e["armor"] or 0) * float(e["w"] or 1) for e in rows) / weight
    return hp, armor


def contact_pool(dps: float, seconds: float, hz: int) -> float:
    dt = 1.0 / hz
    return sum(dps * dt for _ in range(int(round(seconds * hz))))


def volleys_in(seconds: float, hz: int, cadence: float = 1.9) -> int:
    dt, timer, now, shots = 1.0 / hz, 0.0, 0.0, 0
    while now < seconds:
        timer -= dt
        now += dt
        if timer <= 0.0:
            shots += 1
            timer = cadence
    return shots


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=ROOT / "Build/progression-check.md")
    args = parser.parse_args()

    rules = Rules()
    weapons = {}
    for row in read_csv(WEAPONS):
        extras = json.loads(row["extras"]) if row["extras"] else {}
        weapons[(row["id"], int(row["tier"]))] = {
            "damage": float(row["damage"]),
            "cooldown": float(row["cooldown"]),
            "crit": float(row["crit"]),
            "critdmg": float(row["critdmg"]),
            "pellets": max(1, int(extras.get("pellets", 1))),
            "melee": "melee" in row["cls"].split("|") or row["type"] == "melee",
        }
    enemies = read_csv(ENEMIES)
    items = read_csv(ITEMS)
    arrivals_by_wave = current_arrivals()

    errors: list[str] = []
    lines: list[str] = []
    scenarios = []

    for style in ("balanced", "damage", "mobility"):
        plan = plan_picks(MEASURED_PICKS, style)
        scenarios.append((style, plan, simulate(plan, rules, legacy=False),
                          simulate(plan, rules, legacy=True)))

    # 1. Nothing may exceed its ceiling; the legacy rule must be visibly larger.
    for style, plan, new, old in scenarios:
        for stat_id, cap in rules.caps.items():
            if new.get(stat_id, 0.0) > cap + 1e-6:
                errors.append(f"{style}: {stat_id} = {new[stat_id]:.1f} above ceiling {cap:.1f}")
        for stat_id in set(old) | set(new):
            if old.get(stat_id, 0.0) < new.get(stat_id, 0.0) - 1e-6:
                errors.append(f"{style}: the legacy stack is smaller for {stat_id}")
        focus = FOCUS[style]
        if old.get(focus, 0.0) <= new.get(focus, 0.0) + 1e-6:
            errors.append(f"{style}: the legacy rule does not stack {focus} higher")

    # 2. Standing still must not clear the arena with level cards only.
    standing: dict[int, dict[str, tuple[float, float]]] = {}
    for wave in (1, 2, 3, 8, 13, 20):
        arrivals = arrivals_by_wave[wave]
        enemy_hp, avg_armor = roster_average(enemies, wave)
        picks_so_far = max(3, round(MEASURED_PICKS * wave / 20))
        snapshot_level = level_for_picks(picks_so_far)
        row = {}
        for style, plan, new, old in scenarios:
            tier = 0 if wave < 4 else (1 if wave < 8 else (2 if wave < 13 else (3 if wave < 16 else 4)))
            solo = [("pistol", tier)]
            new_kills = weapon_dps(weapons, solo, simulate(plan[:picks_so_far], rules, False, snapshot_level),
                                   avg_armor, wave) / enemy_hp
            old_kills = weapon_dps(weapons, solo, simulate(plan[:picks_so_far], rules, True, snapshot_level),
                                   avg_armor, wave) / enemy_hp
            row[style] = (new_kills, old_kills)
            if new_kills >= arrivals:
                errors.append(f"{style}: standing still at wave {wave} kills {new_kills:.2f}/s "
                              f"against {arrivals:.2f} arrivals/s")
        standing[wave] = row

    # The old rule must still show the standing runaway, not the new rule.
    if standing[20]["damage"][1] <= arrivals_by_wave[20]:
        errors.append("the legacy damage build does not reproduce the standing runaway")

    # 3. The measured late loadout may win: the win is bought, not free.
    loadout_kills = {}
    enemy_hp20, avg_armor20 = roster_average(enemies, 20)
    for style, plan, new, old in scenarios:
        loadout_kills[style] = weapon_dps(weapons, MEASURED_LOADOUT, new, avg_armor20, 20) / enemy_hp20
    arrivals20 = arrivals_by_wave[20]
    if max(loadout_kills.values()) < arrivals20:
        errors.append("even the measured 19-purchase loadout cannot clear wave 20 "
                      f"({max(loadout_kills.values()):.2f} vs {arrivals20:.2f}/s)")
    if enemy_hp20 / max(standing[20][style][0] for style in standing[20]) < 0.35:
        errors.append("the strongest level-card build needs under 0.35 s per average wave-20 enemy")

    # 4. Wave 1 stays a lesson, wave 3 punishes a standing player.
    walker = next(e for e in enemies if e["id"] == "walker")
    runner = next(e for e in enemies if e["id"] == "runner")
    ttk1_by_style: dict[str, float] = {}
    for style, plan, new, old in scenarios:
        early = simulate(plan[:3], rules, False, level_for_picks(3))
        ttk1 = float(runner["hp"]) * enemy_health_scale(float(runner["hp"]), 1) / max(1e-6, weapon_dps(
            weapons, [("pistol", 0)], early, float(runner["armor"] or 0), 1))
        ttk1_by_style[style] = ttk1
        if ttk1 > WAVE1_RUNNER_TTK_MAX:
            errors.append(f"{style}: a wave-1 runner needs {ttk1:.2f} s to die "
                          f"(limit {WAVE1_RUNNER_TTK_MAX:.1f} s)")
    contact_dps = float(walker["dmg"]) * damage_scale(3) * 1.8 * 3
    death3 = (STARTER_HP + 6.0 * 6) / contact_dps
    if death3 > 20.0:
        errors.append(f"three wave-3 contacts need {death3:.1f} s to kill a standing player")

    # 5. Same numbers at 20 Hz and 60 Hz.
    dps3 = float(walker["dmg"]) * damage_scale(3) * 1.8
    contact = {hz: contact_pool(dps3, 3.0, hz) for hz in (20, 60)}
    if abs(contact[20] - contact[60]) > 1e-9:
        errors.append(f"contact damage differs by tick rate: {contact[20]:.6f} vs {contact[60]:.6f}")
    shots = {hz: volleys_in(19.0, hz) for hz in (20, 60)}
    if abs(shots[20] - shots[60]) > 1:
        errors.append(f"shooter cadence differs by tick rate: {shots}")

    # 6. Gear must become a real material sink.
    prices = [int(row["price"]) for row in items]
    w1 = sum(rules.item_price(price, 1) for price in prices) / len(prices)
    w20 = sum(rules.item_price(price, 20) for price in prices) / len(prices)
    if w20 / w1 < 1.8:
        errors.append(f"wave-20 gear is only {w20 / w1:.2f}x the wave-1 price")

    # 7. The curve must be wired into the running game, not only defined.
    gamemode = GAMEMODE.read_text(encoding="utf-8")
    player = PLAYER.read_text(encoding="utf-8")
    merchant = MERCHANT.read_text(encoding="utf-8")
    header = HEADER.read_text(encoding="utf-8")
    # The pick-counter check must live in the validation loop over Saved.StatPickCounts,
    # not only mention the field name. Strip comments so a comment cannot satisfy it.
    validation_source = re.sub(r"/\*.*?\*/", "", player, flags=re.S)
    validation_source = re.sub(r"//[^\n]*", "", validation_source)
    pick_loop = re.search(
        r"for\s*\(\s*const\s+TPair\s*<\s*FString\s*,\s*int32\s*>\s*&\s*Pick\s*:\s*Saved\.StatPickCounts\s*\)\s*\{([^}]*)\}",
        validation_source, flags=re.S)
    pick_body = pick_loop.group(1) if pick_loop else ""
    pick_validation_ok = bool(
        pick_loop
        and re.search(r"!\s*FindStatMember\s*\(\s*Pick\.Key\s*\)", pick_body)
        and re.search(r"Pick\.Value\s*<\s*0\b", pick_body)
        and re.search(r"Pick\.Value\s*>\s*100000\b", pick_body))
    wiring = {
        "Stufenkarten kommen aus WS2::Progression::LevelOffers": "WS2::Progression::LevelOffers(" in gamemode,
        "das Brett kennt die Käufe des Spielers": "DrawLevelRewardOffers(Db, State.Wave, Seed, PlayerPawn)" in gamemode,
        "eine Karte zählt ihren Kauf": "Buyer->NoteStatPick(Offer.Id)" in gamemode,
        "der Solo-Checkpoint speichert die Kartenzaehler": "Out.StatPickCounts = StatPickCounts;" in player,
        "der Solo-Checkpoint stellt die Kartenzaehler wieder her": "StatPickCounts = Saved.StatPickCounts;" in player,
        "der Checkpoint validiert die Kartenzaehler in der Schleife": pick_validation_ok,
        "ein neuer Held startet ohne alte Kartenzaehler": "StatPickCounts.Reset();" in player,
        "der Stufenbonus nutzt dieselbe Grenze": 'Pawn->ApplyStat(TEXT("dmgP"), 1.f)' in gamemode,
        "ApplyStat begrenzt jeden positiven Gewinn": "WS2::Progression::ClampGain(Id, GetStatValue(Id), Amount)" in player,
        "der Shop nimmt den Wellenpreis": "WS2::Progression::ItemPriceAtWave(Item.Price, Wave)" in merchant,
        "Nahkampf-Start bekommt fruehe passende Waffenangebote": "bMeleeStarter && Wave < TierTwoWave" in merchant,
        "Proof-Bot fokussiert lebende Bosse": "FindProofFocusTarget(" in player,
        "die Abschwächung steht im Header": "RepeatDecay" in header,
    }
    for name, ok in wiring.items():
        if not ok:
            errors.append(f"nicht verdrahtet: {name}")

    # Report.
    lines.append("# Progression und Shop: Prüfung der Formeln")
    lines.append("")
    lines.append("Dieses Werkzeug startet kein Unreal. Es simuliert die Kurve mit den")
    lines.append(f"gemessenen {MEASURED_PICKS} Stufenkarten eines echten 20-Wellen-Laufs")
    lines.append(f"(Stufe {MEASURED_LEVEL}, Gruppe C vom 10.12.). Gegner-HP folgt der")
    lines.append("aktuellen Formel inklusive Spät-Horden-Faktoren; Ankunftsraten kommen aus")
    lines.append("dem aktuellen Solo-Spawnplan (StandardRosterPicks, Bosswellen-Begleitung,")
    lines.append("autorisierte Packs). Ein echter Spiel-, Render-, Android- oder LAN-Test")
    lines.append("ist damit nicht belegt.")
    lines.append("")
    lines.append("## Aufbau der Kurve")
    lines.append("")
    lines.append(f"- Wiederholung: n-te Karte einer Eigenschaft = {rules.decay:.2f}^(n-1), "
                 f"nie unter {rules.floor:.0%} des Katalogwerts.")
    lines.append(f"- Obergrenzen: Tempo {rules.caps.get('speed', 0):.0f} %, Angriffstempo "
                 f"{rules.caps.get('atkSpd', 0):.0f} %, Schaden {rules.caps.get('dmgP', 0):.0f} %, "
                 f"Fernkampf {rules.caps.get('ranged', 0):.0f} %, Krit {rules.caps.get('crit', 0):.0f} Punkte.")
    lines.append("- Stufenaufstieg: drei Karten, je eine aus Angriff, Verteidigung/Bewegung und Nutzen.")
    lines.append(f"- Shop: Ausrüstung kostet {rules.price_growth:.0%} mehr je Welle nach Welle 1.")
    lines.append("")
    lines.append("## Drei Builds nach 68 Karten")
    lines.append("")
    lines.append("| Build | Schaden % | Angriffstempo % | Tempo % | Leben |")
    lines.append("| --- | ---: | ---: | ---: | ---: |")
    for style, plan, new, old in scenarios:
        lines.append(f"| {style} neu | {new.get('dmgP', 0):.0f} | {new.get('atkSpd', 0):.0f} | "
                     f"{new.get('speed', 0):.0f} | {new.get('maxHp', 0):.0f} |")
        lines.append(f"| {style} alt | {old.get('dmgP', 0):.0f} | {old.get('atkSpd', 0):.0f} | "
                     f"{old.get('speed', 0):.0f} | {old.get('maxHp', 0):.0f} |")
    lines.append("")
    lines.append("„alt“ ist die bisherige Regel (volle Menge, keine Grenze) auf derselben")
    lines.append("Kartenfolge. Sie zeigt den alten Ausreißer, nicht einen Spielstand.")
    lines.append("")
    lines.append("## Stehenbleiben, nur Stufenkarten und Startwaffe")
    lines.append("")
    lines.append("| Welle | Ankünfte/s | Quelle | Kills/s balanced | Kills/s damage | Kills/s mobility |")
    lines.append("| ---: | ---: | --- | ---: | ---: | ---: |")
    for wave in (1, 2, 3, 8, 13, 20):
        arrivals = arrivals_by_wave[wave]
        row = standing[wave]
        lines.append(f"| {wave} | {arrivals:.2f} | Spawnplan | "
                     f"{row['balanced'][0]:.2f} | {row['damage'][0]:.2f} | {row['mobility'][0]:.2f} |")
    lines.append("")
    lines.append(f"Welle 20 ist eine Bosswelle: {round(arrivals_by_wave[20] * wave_duration(20))} "
                 f"Begleiter in {wave_duration(20):.0f} s.")
    lines.append("")
    lines.append("| Welle | Ankünfte/s | Kills/s damage, alte Regel |")
    lines.append("| ---: | ---: | ---: |")
    for wave in (3, 8, 13, 20):
        arrivals = arrivals_by_wave[wave]
        lines.append(f"| {wave} | {arrivals:.2f} | {standing[wave]['damage'][1]:.2f} |")
    lines.append("")
    lines.append("## Verdienter Sieg: gemessene Ausrüstung (19 Käufe, 6 Waffen)")
    lines.append("")
    lines.append(f"Ankünfte Welle 20: {arrivals20:.2f}/s, Ø Gegner-HP {enemy_hp20:.0f}.")
    lines.append("")
    lines.append("| Build | Kills/s mit Ausrüstung |")
    lines.append("| --- | ---: |")
    for style, kills in loadout_kills.items():
        lines.append(f"| {style} | {kills:.2f} |")
    lines.append("")
    lines.append("## Welle 1 bis 3")
    lines.append("")
    lines.append("| Prüfung | Wert |")
    lines.append("| --- | ---: |")
    lines.append("| Welle-1-Renner-TTK (Startpistole, 3 Karten) | "
                 + " / ".join(f"{style} {ttk1_by_style[style]:.2f} s" for style in ttk1_by_style)
                 + f" (Grenze {WAVE1_RUNNER_TTK_MAX:.1f} s) |")
    lines.append(f"| Tod eines Welle-3-Stehers (3 Kontakte, 146 LP) | {death3:.1f} s |")
    lines.append(f"| Kontaktschaden 3 s, 20 Hz / 60 Hz | {contact[20]:.2f} / {contact[60]:.2f} |")
    lines.append(f"| Schützen-Salven in 19 s, 20 Hz / 60 Hz | {shots[20]} / {shots[60]} |")
    lines.append("")
    lines.append("## Shop")
    lines.append("")
    lines.append("| Größe | Welle 1 | Welle 20 |")
    lines.append("| --- | ---: | ---: |")
    lines.append(f"| Ø Ausrüstungspreis | {w1:.0f} | {w20:.0f} |")
    lines.append(f"| Käufe für {MEASURED_MATERIAL_LEFT} Restmaterial | "
                 f"{MEASURED_MATERIAL_LEFT / w1:.0f} | {MEASURED_MATERIAL_LEFT / w20:.0f} |")
    lines.append("")
    lines.append("## Verdrahtung im Spielcode")
    lines.append("")
    lines += [f"- {'OK' if ok else 'FEHLT'}: {name}" for name, ok in wiring.items()]
    lines.append("")
    lines.append("## Ergebnis")
    lines.append("")
    if errors:
        lines.append(f"**FAIL** ({len(errors)}):")
        lines += [f"- {error}" for error in errors]
    else:
        lines.append("**PASS**: Kein Build überschreitet eine Obergrenze, Stehenbleiben räumt")
        lines.append("mit Stufenkarten allein keine Welle ab, die gemessene Ausrüstung gewinnt")
        lines.append("Welle 20, Welle 1 bleibt schnell, Welle 3 bestraft Stehen, 20 Hz und")
        lines.append("60 Hz liefern dasselbe, und der Shop ist ein Materialabfluss.")
    lines.append("")
    lines.append("Grenzen: berechnete Werte, keine Bewegung, kein Ausweichen, kein echter")
    lines.append("Einkauf, kein Bild, kein Android, kein LAN. Spielspaß ist damit nicht belegt.")

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    print(f"\nReport: {args.out}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
