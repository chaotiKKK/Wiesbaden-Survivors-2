#!/usr/bin/env python3
"""Formula-level acceptance test for the wave balance (waves 1-20, 20/60 Hz, weapons).

This tool never starts Unreal. It reads the balance owners, the source spots
that consume them and the data tables, then checks:

* the enemy damage curve grows from wave 1 to wave 20,
* every flat enemy volley (bolt, ranged shot, burst) goes through that ramp,
* contact damage and shooter cadence give the same result at 20 Hz and 60 Hz,
* every weapon tier can still hurt the highest armor in the roster (enemies
  and bosses), and the 15 % armor floor changes only hits that were below it,
* a single late burst shot stays below a quarter of the 128 HP starter pool,
* waves 1-3 keep their documented targets,
* the alive cap covers the wave plan, so a wave cannot end with unspawned entries,
* waves 1-20: real spawn-queue simulation from the data (exact xorshift RNG,
  cadence picks, boss accompaniment and authored pack sizes), direct ranged share
  lower than the 1.1.28 baseline in every wave, melee hordes above 50 % in every
  wave, no pack larger than its authored value, queue plus headroom under the
  alive limit,
* waves 1-20: pistol T3 TTK grows monotonically for walker and worst unlocked
  enemy, rises clearly above the baseline, stays readable (no late outlier),
  and early wave pistol T0 / wave size guards hold.

A PASS proves the formulas, source wiring and data, not a running match. Real
play, render and LAN tests stay separate and are named as such in the report.

Usage:
  python Tools/check_wave_balance.py
  python Tools/check_wave_balance.py --out Build/gameplay-balance-check.md
"""
from __future__ import annotations

import argparse
import csv
import ctypes
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CADENCE = ROOT / "Source/WS2Gameplay/Private/WS2WaveCadence.cpp"
CROWD = ROOT / "Source/WS2Gameplay/Private/WS2Crowd.cpp"
SHOOTER = ROOT / "Source/WS2Gameplay/Private/WS2EnemyShooter.cpp"
DIRECTOR = ROOT / "Source/WS2Gameplay/Private/WS2WaveDirector.cpp"
DATA_H = ROOT / "Source/WS2Core/Public/WS2Data.h"
DATA_CPP = ROOT / "Source/WS2Core/Private/WS2Data.cpp"
ENEMIES = ROOT / "Data/enemies.csv"
ENEMIES_JSON = ROOT / "Content/Data/enemies.json"
BOSSES = ROOT / "Data/bosses.csv"
WEAPONS = ROOT / "Data/weapons.csv"
WEAPONS_JSON = ROOT / "Content/Data/weapons.json"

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
    def __init__(self, health_base: float | None = None,
                 health_step: float | None = None) -> None:
        self.health_base = read_scalar(CADENCE, "HealthBase") if health_base is None else health_base
        self.health_step = read_scalar(CADENCE, "HealthPerWave") if health_step is None else health_step
        self.damage_base = read_scalar(CADENCE, "DamageBase")
        self.damage_step = read_scalar(CADENCE, "DamagePerWave")
        self.late_damage_step = read_scalar(CADENCE, "LateDamagePerWave")
        self.speed_step = read_scalar(CADENCE, "EnemySpeedPerWave")
        self.opening_damage = read_scalar(CADENCE, "OpeningDamageFactor")
        self.second_wave_damage = read_scalar(CADENCE, "SecondWaveDamageFactor")
        self.third_wave_damage = read_scalar(CADENCE, "ThirdWaveDamageFactor")
        self.fourth_wave_damage = read_scalar(CADENCE, "FourthWaveDamageFactor")
        self.party_health = read_scalar(CADENCE, "PartyHealthStep")
        self.party_damage = read_scalar(CADENCE, "PartyDamageStep")
        self.armor_scale = read_scalar(CROWD, "ArmorMitigationPerPoint")
        self.armor_floor = read_scalar(CROWD, "ArmorMinDamageShare")

    def health(self, wave: int, players: int = 1) -> float:
        return (self.health_base + self.health_step * (min(max(wave, 1), 20) - 1)) \
            * (1.0 + self.party_health * (min(max(players, 1), 4) - 1))

    def damage(self, wave: int, players: int = 1) -> float:
        opening = (self.opening_damage if wave <= 1 else self.second_wave_damage if wave == 2
                   else self.third_wave_damage if wave == 3 else self.fourth_wave_damage if wave == 4 else 1.0)
        w = min(max(wave, 1), 20)
        return (self.damage_base + self.damage_step * (w - 1)
                + self.late_damage_step * max(0, w - 5)) \
            * (1.0 + self.party_damage * (min(max(players, 1), 4) - 1)) * opening

    def speed(self, wave: int) -> float:
        w = min(max(wave, 1), 20)
        return 1.0 + self.speed_step * max(0, w - 5)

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
    # FMath::RoundToInt rounds halves away from zero, not to even.
    return max(1, int(math.floor(solo * pressure + 0.5)))


def read_enemies() -> dict[str, dict[str, float]]:
    rows = {}
    with ENEMIES.open(encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            rows[row["id"]] = {
                "hp": float(row["hp"]),
                "dmg": float(row["dmg"]),
                "armor": float(row["armor"] or 0.0),
                "min_wave": float(row["minW"] or 1),
                "w": float(row["w"] or 20),
                "pack": int(float(row["pack"] or 1)),
            }
    return rows


def read_enemy_defs() -> list[dict]:
    return json.loads(ENEMIES_JSON.read_text(encoding="utf-8"))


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
                "cls": row["cls"],
                "type": row["type"],
                "tier": int(row["tier"]),
                "damage": float(row["damage"]),
                "cooldown": float(row["cooldown"]),
                "speed": float(row["speed"] or 400),
                "crit": float(row["crit"] or 0.05),
                "critdmg": float(row["critdmg"] or 1.6),
                "price": float(row["price"] or 10),
                "element": row["element"],
                "extras": extras,
                "special": row["special"],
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


# --- Waves 1-20: real spawn-queue simulation and TTK progression -----------

DIRECT_RANGED = {"shooter", "spitter", "spinner", "mortar", "sentinel", "siren", "bomber"}
SUPPORT = {"healer", "shielder", "summoner", "weaver"}
BASELINE_WEIGHTS = {
    "runner": 30, "swarm": 26, "walker": 24, "flyer": 18, "shooter": 20,
    "spitter": 16, "exploder": 18, "charger": 15, "tank": 14, "healer": 11,
    "shielder": 11, "summoner": 9, "elite": 8, "ghost": 9, "spliter": 12,
    "shardling": 12, "shielded": 10, "blinker": 9, "vampire": 8, "spinner": 16,
    "mortar": 13, "weaver": 15, "sentinel": 11, "leech": 14, "bomber": 12,
    "mirror": 10, "juggernaut": 8, "siren": 9,
}
BASELINE_TRACE_QUEUES = {1: 67, 2: 77, 3: 85, 4: 86, 5: 25}
# Gepinnte Erwartungswerte des Balancing-Stands 2026-12-16 (Data/enemies.json).
# Abweichungen in JSON oder Referenz-CSV sind echte Balance-Aenderungen und
# muessen zusammen mit diesen Pins aktualisiert werden.
PINNED_ENEMY_HP = {
    "runner": 24, "swarm": 18, "walker": 43, "flyer": 28, "shooter": 36,
    "spitter": 47, "exploder": 35, "charger": 73, "tank": 126, "healer": 57,
    "shielder": 86, "summoner": 95, "elite": 205, "ghost": 65, "spliter": 51,
    "shardling": 18, "shielded": 100, "blinker": 51, "vampire": 73, "spinner": 61,
    "mortar": 73, "weaver": 51, "sentinel": 112, "leech": 47, "bomber": 57,
    "mirror": 78, "juggernaut": 208, "siren": 86,
}
PINNED_ENEMY_WEIGHTS = {
    "runner": 93, "swarm": 83, "walker": 74, "flyer": 12, "shooter": 0.6,
    "spitter": 0.4, "exploder": 26, "charger": 26, "tank": 22, "healer": 4,
    "shielder": 5, "summoner": 4, "elite": 11, "ghost": 13, "spliter": 20,
    "shardling": 6, "shielded": 15, "blinker": 7, "vampire": 13, "spinner": 0.6,
    "mortar": 0.4, "weaver": 4, "sentinel": 0.2, "leech": 11, "bomber": 0.6,
    "mirror": 7, "juggernaut": 11, "siren": 0.4,
}
PINNED_ACTIVE_PACKS = {
    "runner": 2, "swarm": 3, "walker": 2, "charger": 2,
    "ghost": 2, "spliter": 2, "vampire": 2, "leech": 2,
}
PINNED_EARLY_QUEUES = {1: 118, 2: 129, 3: 135}
PINNED_WAVE20_BOSS_OFF_QUEUE = 793
BASELINE_HEALTH_BASE = 1.22
BASELINE_HEALTH_PER_WAVE = 0.18
BASELINE_PISTOL_TIERS = {0: (8.0, 0.65), 1: (13.0, 0.6), 2: (21.0, 0.55), 3: (34.0, 0.5)}
MAX_TTK_OUTLIER = 45.0
EARLY_RUNNER_TTK_MAX = 5.0
EARLY_WALKER_TTK_MAX = 9.0
WAVE_TIER_TTK_MAX = 60.0


def f32(value: float) -> float:
    return ctypes.c_float(value).value


class FWaveRng:
    """Exact mirror of WS2Math.h FWS2Rng (xorshift64*, high 32 bits)."""

    def __init__(self, seed: int = 1984) -> None:
        self.state = seed & 0xFFFFFFFFFFFFFFFF

    def next_u32(self) -> int:
        s = self.state
        s ^= (s << 13) & 0xFFFFFFFFFFFFFFFF
        s ^= s >> 7
        s ^= (s << 17) & 0xFFFFFFFFFFFFFFFF
        self.state = s & 0xFFFFFFFFFFFFFFFF
        return (self.state >> 32) & 0xFFFFFFFF

    def frand(self) -> float:
        return f32((self.next_u32() >> 8) * (1.0 / 16777216.0))

    def range(self, low: float, high: float) -> float:
        low = f32(low)
        high = f32(high)
        return f32(low + f32(high - low) * self.frand())

    def range_i(self, low: int, high: int) -> int:
        span = max(1, high - low + 1)
        return low + (self.next_u32() % span)


def boss_accompaniment_picks(wave: int, players: int = 1) -> int:
    # WS2::WaveCadence::BossAccompanimentPicks
    w = min(max(wave, 1), 20)
    base = 24 if w <= 5 else 36 if w <= 10 else 48 if w <= 15 else 64
    return base + (min(max(players, 1), 4) - 1) * 10


def spawn_picks(wave: int, boss_wave: bool, players: int = 1) -> int:
    if boss_wave:
        return boss_accompaniment_picks(wave, players)
    return queue_picks(wave)


def simulate_rosters(enemy_defs: list[dict], boss_waves: set[int], old_runtime: bool = False
                     ) -> tuple[dict[int, list[str]], dict[int, list[tuple[str, int]]]]:
    """Mirror UWS2WaveDirector::BuildSpawnQueue for waves 1-20, solo.

    old_runtime=True reproduces the 1.1.28 baseline (old weights, random pack
    1-2 for swarm/runner, forced shooter scout in waves 1-2).
    Returns the flattened queue per wave and the authored groups (enemy id, pack).
    """
    rng = FWaveRng(1984)
    rosters: dict[int, list[str]] = {}
    groups: dict[int, list[tuple[str, int]]] = {}
    for wave in range(1, 21):
        count = spawn_picks(wave, wave in boss_waves)
        queue: list[str] = []
        wave_groups: list[tuple[str, int]] = []
        for _ in range(count):
            pool = [e for e in enemy_defs
                    if int(e.get("minW", 1)) <= wave and "shardling" not in e["id"]]
            total = f32(0.0)
            for enemy in pool:
                weight = BASELINE_WEIGHTS[enemy["id"]] if old_runtime else float(enemy.get("w", 20))
                total = f32(total + f32(max(0.1, weight)))
            roll = rng.range(0.0, total)
            chosen = pool[-1]
            for enemy in pool:
                weight = BASELINE_WEIGHTS[enemy["id"]] if old_runtime else float(enemy.get("w", 20))
                roll = f32(roll - f32(max(0.1, weight)))
                if roll <= 0.0:
                    chosen = enemy
                    break
            if old_runtime:
                pack = rng.range_i(1, 2) if chosen["id"] in {"swarm", "runner"} else 1
            else:
                pack = max(1, int(chosen["pack"]))
            queue.extend([chosen["id"]] * pack)
            wave_groups.append((chosen["id"], pack))
        if old_runtime and wave <= 2 and len(queue) > 4:
            queue[len(queue) // 3] = "shooter"
        rosters[wave] = queue
        groups[wave] = wave_groups
    return rosters, groups


def share_counts(queue: list[str]) -> tuple[int, int]:
    ranged = sum(1 for enemy_id in queue if enemy_id in DIRECT_RANGED)
    melee = sum(1 for enemy_id in queue
                if enemy_id not in DIRECT_RANGED and enemy_id not in SUPPORT)
    return ranged, melee


def pistol_tiers_from_json() -> dict[int, dict]:
    weapons = json.loads(WEAPONS_JSON.read_text(encoding="utf-8"))
    pistol = next(weapon for weapon in weapons if weapon["id"] == "pistol")
    tiers = {}
    for tier in pistol["tiers"]:
        tiers[int(tier["tier"])] = {
            "damage": float(tier["damage"]),
            "cooldown": float(tier["cooldown"]),
            "pellets": max(1, int(tier.get("extras", {}).get("pellets", 1))),
        }
    return tiers


def ttk_enemy(enemy: dict, weapon: dict, wave: int, curve: Curve) -> float:
    hp = float(enemy["hp"]) * curve.health(wave)
    per_pellet = curve.mitigate(weapon["damage"], float(enemy.get("armor", 0.0)))
    dps = weapon["pellets"] * per_pellet / weapon["cooldown"]
    return hp / dps if dps > 0 else float("inf")


def wave_pistol_tier(wave: int) -> int:
    # Same unlock cadence as the campaign: T0 start, then T1/T2/T3.
    return 0 if wave < 4 else 1 if wave < 8 else 2 if wave < 13 else 3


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
    if abs(scales[5] - (curve.damage_base + curve.damage_step * 4)) > 1e-6:
        errors.append(f"late damage ramp starts before wave 6: wave 5 is {scales[5]:.3f}")
    if scales[20] < 2.10:
        errors.append(f"wave 20 damage scale {scales[20]:.3f} is below the 2.10 late target")
    for wave in range(2, 21):
        if scales[wave] <= scales[wave - 1]:
            errors.append(f"damage scale is not monotonic at wave {wave}")
    speeds = {wave: curve.speed(wave) for wave in range(1, 21)}
    if abs(speeds[5] - 1.0) > 1e-6 or not (1.25 <= speeds[20] <= 1.40):
        errors.append(f"enemy speed ramp out of bounds: wave 5 {speeds[5]:.3f}, wave 20 {speeds[20]:.3f}")
    if "EnemySpeedScale(Wave" not in DIRECTOR.read_text(encoding="utf-8"):
        errors.append("EnemySpeedScale is not wired into the wave director")

    # 2. Every flat volley must consume the wave ramp.
    volley_spots = crowd_source.count("WS2::WaveCadence::VolleyDamage(") \
        + shooter_source.count("WS2::WaveCadence::VolleyDamage(")
    if volley_spots < 3:
        errors.append(f"only {volley_spots} flat volleys use VolleyDamage; expected 3 "
                      "(ranged shot, shooter bolt/bomber, siren/sentinel/spiral burst)")
    if "ArmorMinDamageShare" not in crowd_source:
        errors.append("armor damage floor is missing in WS2Crowd.cpp")

    # 2b. The alive cap must follow the wave plan. With exact authored packs and
    #     ranged weights the wave 20 plan (boss-off, 90 s) is 793 entries; a fixed
    #     cap of 320 left unspawned entries behind.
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
    wave20_plan = PINNED_WAVE20_BOSS_OFF_QUEUE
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

    # 7. Data sync: JSON runtime tables and reference CSV must carry the same values.
    enemy_defs = read_enemy_defs()
    if len(enemy_defs) != len(enemies):
        errors.append(f"enemies.json has {len(enemy_defs)} entries, enemies.csv has {len(enemies)}")
    for enemy in enemy_defs:
        enemy_id = enemy["id"]
        row = enemies.get(enemy_id)
        if row is None:
            errors.append(f"enemy {enemy_id} is in JSON but missing from enemies.csv")
            continue
        checks = (
            ("hp", float(enemy["hp"]), row["hp"]),
            ("dmg", float(enemy["dmg"]), row["dmg"]),
            ("armor", float(enemy.get("armor", 0.0)), row["armor"]),
            ("minW", float(enemy.get("minW", 1)), row["min_wave"]),
            ("w", float(enemy.get("w", 20)), row["w"]),
            ("pack", float(enemy.get("pack", 1)), float(row["pack"])),
        )
        for field, json_value, csv_value in checks:
            if abs(json_value - csv_value) > 1e-6:
                errors.append(f"enemy {enemy_id}.{field}: JSON {json_value} != CSV {csv_value}")
        if "pack" not in enemy or not isinstance(enemy["pack"], int) or enemy["pack"] < 1:
            errors.append(f"enemy {enemy_id} has no valid authored pack >= 1 in JSON")
    if set(PINNED_ENEMY_HP) != set(by_id_for_pins := {enemy["id"] for enemy in enemy_defs}):
        errors.append("pinned enemy HP table does not match the roster ids in enemies.json")
    if set(PINNED_ENEMY_WEIGHTS) != by_id_for_pins:
        errors.append("pinned enemy weight table does not match the roster ids in enemies.json")
    for enemy in enemy_defs:
        enemy_id = enemy["id"]
        row = enemies.get(enemy_id)
        if enemy_id in PINNED_ENEMY_HP:
            if abs(float(enemy["hp"]) - PINNED_ENEMY_HP[enemy_id]) > 1e-6:
                errors.append(f"enemy {enemy_id}.hp {enemy['hp']} != pinned {PINNED_ENEMY_HP[enemy_id]}")
            if row is not None and abs(row["hp"] - PINNED_ENEMY_HP[enemy_id]) > 1e-6:
                errors.append(f"CSV enemy {enemy_id}.hp {row['hp']} != pinned {PINNED_ENEMY_HP[enemy_id]}")
        if enemy_id in PINNED_ENEMY_WEIGHTS:
            if abs(float(enemy.get("w", 20)) - PINNED_ENEMY_WEIGHTS[enemy_id]) > 1e-6:
                errors.append(f"enemy {enemy_id}.w {enemy.get('w', 20)} != pinned {PINNED_ENEMY_WEIGHTS[enemy_id]}")
            if row is not None and abs(row["w"] - PINNED_ENEMY_WEIGHTS[enemy_id]) > 1e-6:
                errors.append(f"CSV enemy {enemy_id}.w {row['w']} != pinned {PINNED_ENEMY_WEIGHTS[enemy_id]}")

    weapon_json = json.loads(WEAPONS_JSON.read_text(encoding="utf-8"))
    json_weapon_tiers: dict[tuple[str, int], dict] = {}
    for weapon in weapon_json:
        for tier in weapon["tiers"]:
            extras = tier.get("extras", {})
            json_weapon_tiers[(weapon["id"], int(tier["tier"]))] = {
                "name": weapon["name"],
                "cls": "|".join(weapon.get("classes", [])),
                "type": weapon["type"],
                "damage": float(tier["damage"]),
                "cooldown": float(tier["cooldown"]),
                "speed": float(tier.get("speed", 400)),
                "crit": float(tier.get("crit", 0.05)),
                "critdmg": float(tier.get("critDmg", 1.6)),
                "price": float(tier.get("price", 10)),
                "element": tier.get("element", ""),
                "extras": extras,
                "special": weapon.get("special", ""),
                "pellets": max(1, int(extras.get("pellets", 1))),
            }
    if len(weapons) != len(json_weapon_tiers):
        errors.append(f"weapons.csv has {len(weapons)} tiers, weapons.json has {len(json_weapon_tiers)}")
    for row in weapons:
        key = (row["id"], row["tier"])
        json_tier = json_weapon_tiers.get(key)
        if json_tier is None:
            errors.append(f"weapons.csv tier {key} is not in weapons.json")
            continue
        if abs(row["damage"] - json_tier["damage"]) > 1e-6:
            errors.append(f"weapon {key} damage: CSV {row['damage']} != JSON {json_tier['damage']}")
        for field in ("cooldown", "speed", "crit", "critdmg", "price"):
            if abs(row[field] - json_tier[field]) > 1e-6:
                errors.append(f"weapon {key} {field}: CSV {row[field]} != JSON {json_tier[field]}")
        if row["pellets"] != json_tier["pellets"]:
            errors.append(f"weapon {key} pellets: CSV {row['pellets']} != JSON {json_tier['pellets']}")
        for field in ("name", "cls", "type", "element", "special"):
            if row[field] != json_tier[field]:
                errors.append(f"weapon {key} {field}: CSV {row[field]!r} != JSON {json_tier[field]!r}")
        if row["extras"] != json_tier["extras"]:
            errors.append(f"weapon {key} extras: CSV {row['extras']} != JSON {json_tier['extras']}")
    for key in json_weapon_tiers:
        if not any((row["id"], row["tier"]) == key for row in weapons):
            errors.append(f"weapons.json tier {key} is missing from weapons.csv")

    # 8. Pack sizes must be authored in data and consumed by the runtime.
    data_h_source = DATA_H.read_text(encoding="utf-8")
    data_cpp_source = DATA_CPP.read_text(encoding="utf-8")
    if not re.search(r"int32\s+Pack\s*=\s*1\s*;", data_h_source):
        errors.append("WS2Data.h FEnemyDef no longer declares int32 Pack = 1")
    if 'Enemy.Pack = FMath::Max(1, Int(Obj, TEXT("pack"), 1));' not in data_cpp_source:
        errors.append("WS2Data.cpp does not load Enemy.Pack from the JSON 'pack' field")
    if "const int32 PackSize = FMath::Max(1, Def.Pack);" not in director_source:
        errors.append("WS2WaveDirector.cpp does not derive PackSize directly from Def.Pack")
    if "RangeI(" in director_source:
        errors.append("WS2WaveDirector.cpp still rolls a random pack size")
    if re.search(r"PackSize\s*=[^;]*Def\.Id", director_source):
        errors.append("WS2WaveDirector.cpp still special-cases pack size by enemy id")
    pack_by_id = {enemy["id"]: int(enemy.get("pack", 1)) for enemy in enemy_defs}
    active_packs = {enemy_id: pack for enemy_id, pack in pack_by_id.items() if pack > 1}
    if active_packs != PINNED_ACTIVE_PACKS:
        errors.append(f"authored multi-packs changed from {PINNED_ACTIVE_PACKS}: {active_packs}")

    # 9. Exact simulation of BuildSpawnQueue for waves 1-20.
    current_rosters, current_groups = simulate_rosters(enemy_defs, {5, 10, 15, 20})
    boss_off_rosters, boss_off_groups = simulate_rosters(enemy_defs, set())
    old_rosters, _ = simulate_rosters(enemy_defs, {5, 10, 15, 20}, old_runtime=True)
    old_off_rosters, _ = simulate_rosters(enemy_defs, set(), old_runtime=True)
    for wave, expected in BASELINE_TRACE_QUEUES.items():
        if len(old_rosters[wave]) != expected:
            errors.append(f"baseline RNG mirror mismatch at wave {wave}: "
                          f"{len(old_rosters[wave])} != recorded {expected}")

    # Every simulated group must use exactly its authored pack size.
    observed_pack_sizes: dict[str, int] = {}
    for wave in range(1, 21):
        groups = current_groups[wave]
        if sum(pack for _, pack in groups) != len(current_rosters[wave]):
            errors.append(f"wave {wave}: flattened queue length does not match pack groups")
        for enemy_id, pack in groups:
            if pack != pack_by_id[enemy_id]:
                errors.append(f"wave {wave}: {enemy_id} spawned in pack {pack}, data says {pack_by_id[enemy_id]}")
            observed_pack_sizes[enemy_id] = max(observed_pack_sizes.get(enemy_id, 0), pack)
    for enemy_id, pack in active_packs.items():
        if observed_pack_sizes.get(enemy_id, 0) != pack:
            errors.append(f"active pack {enemy_id}={pack} was never spawned with that size")

    # 10. Ranged share must fall clearly, melee hordes must hold > 50 % every wave.
    header = cap_constants.get("AliveCapHeadroom", 20)
    max_alive = cap_constants.get("MaxAliveCap", 640)
    default_cap = cap_constants.get("DefaultAliveCap", 320)
    max_queue_seen = 0
    max_cap_seen = 0
    for mode_name, rosters in (("normal", current_rosters), ("boss-off", boss_off_rosters)):
        for wave in range(1, 21):
            new_queue = rosters[wave]
            old_queue = old_rosters[wave] if mode_name == "normal" else old_off_rosters[wave]
            total = len(new_queue)
            old_total = len(old_queue)
            ranged, melee = share_counts(new_queue)
            old_ranged, _ = share_counts(old_queue)
            if melee * 2 <= total:
                errors.append(f"{mode_name} wave {wave}: melee horde {melee}/{total} "
                              f"({melee / total:.1%}) is not a majority")
            new_share = ranged / total if total else 0.0
            old_share = old_ranged / old_total if old_total else 0.0
            if old_share > 0.0:
                if new_share > old_share * 0.8 + 1e-9:
                    errors.append(f"{mode_name} wave {wave}: ranged share {new_share:.1%} "
                                  f"is not clearly below baseline {old_share:.1%}")
            elif new_share > 0.0:
                errors.append(f"{mode_name} wave {wave}: ranged share {new_share:.1%} "
                              f"is above zero baseline")
            cap = min(max_alive, max(default_cap, total + header))
            if total + header > max_alive:
                errors.append(f"{mode_name} wave {wave}: queue {total} + headroom {header} "
                              f"exceeds MaxAliveCap {max_alive}")
            max_queue_seen = max(max_queue_seen, total)
            max_cap_seen = max(max_cap_seen, cap)
            if mode_name == "normal" and wave in PINNED_EARLY_QUEUES and total != PINNED_EARLY_QUEUES[wave]:
                errors.append(f"early wave {wave}: {total} arrivals, pinned {PINNED_EARLY_QUEUES[wave]}")
            if mode_name == "boss-off" and wave == 20 and total != PINNED_WAVE20_BOSS_OFF_QUEUE:
                errors.append(f"boss-off wave 20: {total} entries, pinned {PINNED_WAVE20_BOSS_OFF_QUEUE}")

    # 11. TTK progression, no late outlier, early wave guard (pistol = standard weapon).
    current_tiers = pistol_tiers_from_json()
    baseline_tiers = {tier: {"damage": damage, "cooldown": cooldown, "pellets": 1}
                      for tier, (damage, cooldown) in BASELINE_PISTOL_TIERS.items()}
    baseline_curve = Curve(BASELINE_HEALTH_BASE, BASELINE_HEALTH_PER_WAVE)
    by_id = {enemy["id"]: enemy for enemy in enemy_defs}
    ttk_rows = []
    for wave in range(1, 21):
        unlocked = [enemy for enemy in enemy_defs if int(enemy.get("minW", 1)) <= wave]
        new_walker = ttk_enemy(by_id["walker"], current_tiers[3], wave, curve)
        old_walker = ttk_enemy(by_id["walker"], baseline_tiers[3], wave, baseline_curve)
        worst_new_enemy = max(unlocked, key=lambda enemy: ttk_enemy(enemy, current_tiers[3], wave, curve))
        worst_old_enemy = max(unlocked, key=lambda enemy: ttk_enemy(enemy, baseline_tiers[3], wave, baseline_curve))
        worst_new = ttk_enemy(worst_new_enemy, current_tiers[3], wave, curve)
        worst_old = ttk_enemy(worst_old_enemy, baseline_tiers[3], wave, baseline_curve)
        tier = wave_pistol_tier(wave)
        worst_tier_enemy = max(unlocked, key=lambda enemy: ttk_enemy(enemy, current_tiers[tier], wave, curve))
        worst_tier = ttk_enemy(worst_tier_enemy, current_tiers[tier], wave, curve)
        ttk_rows.append({
            "wave": wave,
            "health": curve.health(wave),
            "new_walker": new_walker,
            "old_walker": old_walker,
            "worst_new": worst_new,
            "worst_new_id": worst_new_enemy["id"],
            "worst_old": worst_old,
            "worst_old_id": worst_old_enemy["id"],
            "tier": tier,
            "worst_tier": worst_tier,
            "worst_tier_id": worst_tier_enemy["id"],
        })
    for index in range(1, 20):
        previous = ttk_rows[index - 1]
        row = ttk_rows[index]
        if not row["new_walker"] > previous["new_walker"] + 1e-6:
            errors.append(f"walker TTK is not strictly monotonic at wave {row['wave']}: "
                          f"{previous['new_walker']:.2f} s -> {row['new_walker']:.2f} s")
        if not row["worst_new"] > previous["worst_new"] + 1e-6:
            errors.append(f"worst-enemy TTK is not strictly monotonic at wave {row['wave']}: "
                          f"{previous['worst_new']:.2f} s -> {row['worst_new']:.2f} s")
    for row in ttk_rows:
        if row["new_walker"] < row["old_walker"] * 1.25:
            errors.append(f"walker TTK at wave {row['wave']} rose only from "
                          f"{row['old_walker']:.2f} s to {row['new_walker']:.2f} s")
    if ttk_rows[-1]["worst_new"] < ttk_rows[-1]["worst_old"] * 1.5:
        errors.append(f"wave 20 worst TTK rose only from {ttk_rows[-1]['worst_old']:.2f} s "
                      f"to {ttk_rows[-1]['worst_new']:.2f} s")
    if ttk_rows[-1]["worst_new"] > MAX_TTK_OUTLIER:
        errors.append(f"wave 20 worst TTK {ttk_rows[-1]['worst_new']:.2f} s "
                      f"({ttk_rows[-1]['worst_new_id']}) exceeds {MAX_TTK_OUTLIER:.0f} s")
    worst_tier_overall = max(ttk_rows, key=lambda row: row["worst_tier"])
    if worst_tier_overall["worst_tier"] > WAVE_TIER_TTK_MAX:
        errors.append(f"wave-appropriate pistol TTK outlier: {worst_tier_overall['worst_tier']:.2f} s "
                      f"({worst_tier_overall['worst_tier_id']}, wave {worst_tier_overall['wave']})")
    early_runner = ttk_enemy(by_id["runner"], current_tiers[0], 1, curve)
    early_walker = ttk_enemy(by_id["walker"], current_tiers[0], 1, curve)
    old_early_runner = ttk_enemy(by_id["runner"], baseline_tiers[0], 1, baseline_curve)
    if early_runner > EARLY_RUNNER_TTK_MAX:
        errors.append(f"wave 1 runner TTK {early_runner:.2f} s exceeds {EARLY_RUNNER_TTK_MAX:.1f} s")
    if early_walker > EARLY_WALKER_TTK_MAX:
        errors.append(f"wave 1 walker TTK {early_walker:.2f} s exceeds {EARLY_WALKER_TTK_MAX:.1f} s")
    if early_runner > old_early_runner * 2.0:
        errors.append(f"wave 1 runner TTK {early_runner:.2f} s is over 100 % above baseline "
                      f"{old_early_runner:.2f} s")

    # Report.
    lines.append("# Balance-Prüfung Wellen 1-20 (Formeln, Spawns, 20/60 Hz, Waffen)")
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

    lines.append("## Datenabgleich JSON ↔ Referenz-CSV")
    lines.append("")
    lines.append(f"- Gegner: {len(enemy_defs)} Einträge in `Content/Data/enemies.json` und "
                 f"`Data/enemies.csv`; HP, Schaden, Rüstung, Mindestwelle, Gewicht und Pack "
                 "stimmen je Zeile überein.")
    lines.append(f"- Gepinnte HP ({len(PINNED_ENEMY_HP)} Typen) und Gewichte ({len(PINNED_ENEMY_WEIGHTS)} Typen) "
                 "entsprechen dem Stand 2026-12-16 in JSON und CSV.")
    lines.append(f"- Waffen: {len(weapons)} Stufen in `Data/weapons.csv` stimmen mit "
                 f"`Content/Data/weapons.json` überein (alle Spalten inkl. Extras; "
                 "fehlende optionale Werte nutzen die Laufzeit-Standardwerte).")
    lines.append("")
    lines.append("## Wellen 1-20: Spawn-Anteile und Alive-Cap")
    lines.append("")
    lines.append("Exakte Simulation von `BuildSpawnQueue` (Seed 1984, xorshift64*, "
                 "Cadence-Picks, Bosswellen-Begleitung, Packs aus den Daten). Kontrolle: "
                 "dasselbe Modell reproduziert die alte Trace-Queue der Wellen 1-5 "
                 f"({', '.join(f'W{w} {BASELINE_TRACE_QUEUES[w]}' for w in range(1, 6))}).")
    lines.append("")
    lines.append("| Welle | Spawns | Fernkampf neu | Fernkampf alt | Nahkampf-Horde | "
                 "davon Mehrfach-Pack | Alive-Cap |")
    lines.append("| ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    max_normal_queue = 0
    max_off_queue = 0
    min_melee_share = 1.0
    ranged_shares_new = []
    ranged_shares_old = []
    for wave in range(1, 21):
        queue = current_rosters[wave]
        old_queue = old_rosters[wave]
        ranged, melee = share_counts(queue)
        old_ranged, _ = share_counts(old_queue)
        total = len(queue)
        old_total = len(old_queue)
        pack_arrivals = sum(pack for _, pack in current_groups[wave] if pack > 1)
        cap = min(max_alive, max(default_cap, total + header))
        max_normal_queue = max(max_normal_queue, total)
        max_off_queue = max(max_off_queue, len(boss_off_rosters[wave]))
        min_melee_share = min(min_melee_share, melee / total)
        ranged_shares_new.append(ranged / total)
        ranged_shares_old.append(old_ranged / old_total)
        lines.append(f"| {wave} | {total} | {ranged} ({ranged / total:.1%}) | "
                     f"{old_ranged} ({old_ranged / old_total:.1%}) | {melee} ({melee / total:.1%}) | "
                     f"{pack_arrivals} | {cap} |")
    lines.append("")
    lines.append(f"- Normale Kampagne (mit Bosswellen): max. Queue {max_normal_queue}, "
                 f"Alive-Cap hoechstens {min(max_alive, max(default_cap, max_normal_queue + header))}.")
    lines.append(f"- Variante ohne Bosse (Welle 20 90 s, volle Queue): max. Queue {max_off_queue}, "
                 f"Alive-Cap {min(max_alive, max(default_cap, max_off_queue + header))} "
                 f"< MaxAliveCap {max_alive}. Alle Wellen halten Queue + {header} <= {max_alive}.")
    lines.append(f"- Fernkampf-Anteil normale Kampagne: {min(ranged_shares_new):.1%}-{max(ranged_shares_new):.1%} "
                 f"gegenüber {min(ranged_shares_old):.1%}-{max(ranged_shares_old):.1%} in der Ausgangslage; "
                 "jede Welle mindestens 20 % relativ niedriger.")
    lines.append(f"- Nahkampf-Horden: mindestens {min_melee_share:.1%} aller Spawns in jeder Welle "
                 "(inklusive Mehrfach-Packs; Anteil ohne reine Unterstuetzer).")
    pinned_packs_text = ", ".join(f"`{enemy_id}={pack}`" for enemy_id, pack in sorted(PINNED_ACTIVE_PACKS.items()))
    lines.append(f"- Packs: Daten {pinned_packs_text}, alle anderen 1. Jede der 20 Wellen wurde "
                 "mit genau der Daten-Packgroesse expandiert; kleinstes und groesstes beobachtetes "
                 "Pack stimmt mit der Tabelle ueberein. Laufzeit liest `Def.Pack` direkt, ohne "
                 "ID-Sonderfall und ohne Zufallspack.")
    lines.append("")
    lines.append("## Wellen 1-20: Zeit bis zum Kill (Dienstpistole T3 = Standardwaffe)")
    lines.append("")
    lines.append("TTK ohne Crit/Boni, Rüstung mit 15-%-Untergrenze. "
                 "Ausgangslage: alte Daten 1.1.28 (Pistole T3 34 Schaden / 0,5 s, "
                 "HP 1,22 + 0,18 je Welle).")
    lines.append("")
    lines.append("| Welle | HP-Faktor | Schlurfer neu | Schlurfer alt | schwerster Typ neu | "
                 "schwerster Typ alt |")
    lines.append("| ---: | ---: | ---: | ---: | --- | --- |")
    for row in ttk_rows:
        lines.append(f"| {row['wave']} | {row['health']:.2f}x | {row['new_walker']:.2f} s | "
                     f"{row['old_walker']:.2f} s | {row['worst_new_id']} {row['worst_new']:.2f} s | "
                     f"{row['worst_old_id']} {row['worst_old']:.2f} s |")
    lines.append("")
    lines.append(f"- Schlurfer-TTK waechst streng monoton von {ttk_rows[0]['new_walker']:.2f} s "
                 f"(W1) auf {ttk_rows[-1]['new_walker']:.2f} s (W20); in jeder Welle mindestens "
                 "+25 % gegenueber der Ausgangslage.")
    lines.append(f"- Schwerster verfuegbarer Typ waechst ebenfalls streng monoton von "
                 f"{ttk_rows[0]['worst_new']:.2f} s auf {ttk_rows[-1]['worst_new']:.2f} s "
                 f"({ttk_rows[-1]['worst_new_id']}, W20) gegen {ttk_rows[-1]['worst_old']:.2f} s alt. "
                 f"Obergrenze {MAX_TTK_OUTLIER:.0f} s eingehalten.")
    lines.append(f"- Auch mit wellengerechter Pistolenstufe bleibt der langsamste Gegnertyp bei "
                 f"{worst_tier_overall['worst_tier']:.2f} s "
                 f"({worst_tier_overall['worst_tier_id']}, Welle {worst_tier_overall['wave']}, T{worst_tier_overall['tier']}); "
                 f"Grenze {WAVE_TIER_TTK_MAX:.0f} s.")
    lines.append(f"- Welle 1 mit Pistole T0: Renner {early_runner:.2f} s (alt {old_early_runner:.2f} s), "
                 f"Schlurfer {early_walker:.2f} s; Spawns W1-W3: "
                 f"{len(current_rosters[1])}/{len(current_rosters[2])}/{len(current_rosters[3])} "
                 f"(alt {len(old_rosters[1])}/{len(old_rosters[2])}/{len(old_rosters[3])}).")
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
                     "hebt nur Treffer unter ihr an, der Alive-Cap folgt dem Wellenplan, "
                     "JSON und Referenz-CSV sind synchron, die Packs werden aus den Daten "
                     "gesetzt, der Fernkampf-Anteil sinkt in jeder Welle 1-20, Nahkampf-Horden "
                     "stellen in jeder Welle die Mehrheit, und die Dienstpistole bleibt ohne "
                     "TTK-Ausreißer.")
    lines.append("")
    lines.append("Grenzen: berechnete Werte und Quelltext-/Datenpruefung, kein Auto-Zielen, "
                 "kein Trefferbild, keine Android-Messung. Ein echter Spiel-, Render- oder "
                 "LAN-Test fuer die Wellen 1-20 bleibt offen.")

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    print(f"\nReport: {args.out}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
