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
* normal waves: the queue is ordered with the runtime pulse rule; scheduled spawn
  times yield 2-3 pulses with short pauses, a larger and denser closing ground
  melee block, and unchanged total enemy and ranged counts,
* waves 9-19 runtime backlog: the 60 Hz beat clock delivers the closing pulse
  completely within the wave time under beat throttling and repeated unsafe
  retries; a backlog fails the check,
* waves 1-20 horde pass: every wave adds more spawns, more multi-pack horde
  arrivals and higher spawn pressure than the previous TTK stand (bounded to
  35 % per wave), while the overall ranged share at least halves,
* waves 1-20 patterns: the real spawn-queue simulation with arena events and
  wave patterns (class predicates and per-mille class-share targets parsed from
  WS2ArenaEvents.h, RNG stream and EliteAlarm pack identical to the runtime)
  proves opening waves 2-3 announce only Heavy/Ranged (min. 1 unlocked type),
  wave 4 stays Mixed and odd waves from wave 7 carry every class (min. 2 types).
  FERNKAMPF waves are a clear ranged majority, Swarm is a majority, Heavy/Elite
  reach their class share (Heavy is not overtaken by Ranged/Elite), Mixed/boss
  waves are
  bit-identical to the base roster; no regular pattern wave carries an event,
  and type variety stays in every pattern wave,
* waves 1-20: pistol T3 TTK grows monotonically for walker and worst unlocked
  enemy, rises clearly above the baseline, stays playable (wave 20 worst <= 30 s,
  wave-appropriate pistol <= 40 s), and early wave pistol T0 / wave size guards hold.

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
import random
import re
import sys
import zlib
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CADENCE = ROOT / "Source/WS2Gameplay/Private/WS2WaveCadence.cpp"
CROWD = ROOT / "Source/WS2Gameplay/Private/WS2Crowd.cpp"
SHOOTER = ROOT / "Source/WS2Gameplay/Private/WS2EnemyShooter.cpp"
DIRECTOR = ROOT / "Source/WS2Gameplay/Private/WS2WaveDirector.cpp"
TELEGRAPH_STATE = ROOT / "Source/WS2Core/Public/WS2RunState.h"
DATA_H = ROOT / "Source/WS2Core/Public/WS2Data.h"
DATA_CPP = ROOT / "Source/WS2Core/Private/WS2Data.cpp"
ENEMIES = ROOT / "Data/enemies.csv"
ENEMIES_JSON = ROOT / "Content/Data/enemies.json"
BOSSES = ROOT / "Data/bosses.csv"
WEAPONS = ROOT / "Data/weapons.csv"
WEAPONS_JSON = ROOT / "Content/Data/weapons.json"
ARENA_EVENTS_H = ROOT / "Source/WS2Core/Public/WS2ArenaEvents.h"
WAVE_ROLES_H = ROOT / "Source/WS2Core/Public/WS2WaveRoles.h"
WAVE_ROLES_CPP = ROOT / "Source/WS2Core/Private/WS2WaveRoles.cpp"
STAGE_ONE_FEEL_H = ROOT / "Source/WS2Core/Public/WS2StageOneFeel.h"
ARENAS_JSON = ROOT / "Content/Data/arenas.json"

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
                 health_step: float | None = None, horde_late: bool = True) -> None:
        self.health_base = read_scalar(CADENCE, "HealthBase") if health_base is None else health_base
        self.health_step = read_scalar(CADENCE, "HealthPerWave") if health_step is None else health_step
        self.horde_hp_cap = read_scalar(CADENCE, "HordeHealthBaseHpCap")
        self.horde_late_start = read_scalar(CADENCE, "HordeLateHealthStartWave")
        self.horde_late_step = read_scalar(CADENCE, "HordeLateHealthPerWave")
        self.horde_surge_start = read_scalar(CADENCE, "HordeLateSurgeStartWave")
        self.horde_surge_step = read_scalar(CADENCE, "HordeLateSurgePerWave")
        self.horde_late = horde_late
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

    def health_for(self, base_hp: float, wave: int, players: int = 1) -> float:
        scale = self.health(wave, players)
        if self.horde_late and base_hp <= self.horde_hp_cap:
            w = min(max(wave, 1), 20)
            scale *= 1.0 + self.horde_late_step * max(0.0, w - self.horde_late_start)
            scale *= 1.0 + self.horde_surge_step * max(0.0, w - self.horde_surge_start)
        return scale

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


def legacy_queue_picks(wave: int, base: int, step: int) -> int:
    # Historical linear pick formula for the baseline and previous TTK stand.
    duration = wave_duration(wave)
    solo = base + wave * step
    pressure = max(1.0, min(max(duration, 0.0), 90.0) / 40.0)
    # FMath::RoundToInt rounds halves away from zero, not to even.
    return max(1, int(math.floor(solo * pressure + 0.5)))


def roster_picks(wave: int, duration: float, players: int, roster: dict) -> int:
    # WS2::WaveCadence::StandardRosterPicks with constants parsed from the source.
    wave_index = min(max(wave, 1), roster["campaign_waves"])
    solo_count = (roster["opening_base"] if wave_index <= roster["opening_wave_limit"]
                  else roster["regular_base"]) + wave_index * roster["picks_per_wave"]
    opening_pressure = (roster["opening_pressure_share"]
                        * max(0, roster["opening_pressure_wave"] - wave_index)
                        / roster["opening_pressure_divisor"])
    party_count = min(max(players, 1), roster["party_max_players"])
    party_pressure = f32(roster["party_base"]
                         + f32((roster["party_step"] + opening_pressure) * (party_count - 1)))
    clock_pressure = max(1.0, min(max(duration, 0.0), roster["final_wave_seconds"])
                         / roster["roster_reference_seconds"])
    count = f32(solo_count * f32(party_pressure * clock_pressure))
    # FMath::RoundToInt rounds halves away from zero, not to even.
    return max(1, round_to_int(count))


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
KITE_CORE = {"runner", "swarm", "walker"}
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
    "spitter": 47, "exploder": 35, "charger": 73, "tank": 120, "healer": 57,
    "shielder": 86, "summoner": 95, "elite": 145, "ghost": 65, "spliter": 51,
    "shardling": 18, "shielded": 100, "blinker": 51, "vampire": 73, "spinner": 61,
    "mortar": 73, "weaver": 51, "sentinel": 112, "leech": 47, "bomber": 57,
    "mirror": 78, "juggernaut": 140, "siren": 86,
}
PINNED_ENEMY_WEIGHTS = {
    "runner": 130, "swarm": 120, "walker": 100, "flyer": 12, "shooter": 0.3,
    "spitter": 0.2, "exploder": 26, "charger": 30, "tank": 22, "healer": 4,
    "shielder": 5, "summoner": 4, "elite": 11, "ghost": 13, "spliter": 24,
    "shardling": 6, "shielded": 15, "blinker": 7, "vampire": 13, "spinner": 0.3,
    "mortar": 0.2, "weaver": 4, "sentinel": 0.1, "leech": 11, "bomber": 0.3,
    "mirror": 7, "juggernaut": 11, "siren": 0.2,
}
PINNED_ACTIVE_PACKS = {
    "runner": 2, "swarm": 3, "walker": 2, "charger": 3,
    "ghost": 3, "spliter": 3, "vampire": 3, "leech": 3,
}
# Stand vor dem Horden-Pass (nur fuer den Vorher/Nachher-Bericht und die Pruefung).
PREVIOUS_ENEMY_WEIGHTS = {
    "runner": 93, "swarm": 83, "walker": 74, "flyer": 12, "shooter": 0.6,
    "spitter": 0.4, "exploder": 26, "charger": 26, "tank": 22, "healer": 4,
    "shielder": 5, "summoner": 4, "elite": 11, "ghost": 13, "spliter": 20,
    "shardling": 6, "shielded": 15, "blinker": 7, "vampire": 13, "spinner": 0.6,
    "mortar": 0.4, "weaver": 4, "sentinel": 0.2, "leech": 11, "bomber": 0.6,
    "mirror": 7, "juggernaut": 11, "siren": 0.4,
}
PREVIOUS_ACTIVE_PACKS = {
    "runner": 2, "swarm": 3, "walker": 2, "charger": 2,
    "ghost": 2, "spliter": 2, "vampire": 2, "leech": 2,
}
PREVIOUS_EARLY_QUEUES = {1: 118, 2: 129, 3: 135}
PREVIOUS_WAVE20_BOSS_OFF_QUEUE = 793
# 1.1.45: opening base 8 picks for waves 1-4 (W1 16, W2 24, W3 32, W4 40 picks)
# gives 37/56/76 packed arrivals in waves 1-3; wave 5+ is unchanged.
PINNED_EARLY_QUEUES = {1: 37, 2: 56, 3: 76}
PINNED_WAVE20_BOSS_OFF_QUEUE = 905
BOSS_ACCOMPANIMENT_BASES = (28, 42, 56, 75)
PREVIOUS_SOLO_PICKS_BASE = 43
PREVIOUS_SOLO_PICKS_PER_WAVE = 7
PREVIOUS_BOSS_ACCOMPANIMENT_BASES = (24, 36, 48, 64)
MAX_PRESSURE_GROWTH_RATIO = 1.35
RAMP_MIN_RELATIVE_SPAWNS = 0.95
MIN_RAMP_SPAWN_GROWTH = 1.15
MIN_CAMPAIGN_SPAWN_GROWTH = 1.05
BASELINE_HEALTH_BASE = 1.22
BASELINE_HEALTH_PER_WAVE = 0.18
BASELINE_PISTOL_TIERS = {0: (8.0, 0.65), 1: (13.0, 0.6), 2: (21.0, 0.55), 3: (34.0, 0.5)}
# Spielbarkeitsgrenzen nach dem TTK-Nachtrag 2026-12-16: Welle 20 mit Pistole T3
# hoechstens 30 s, wellengerechte Pistole hoechstens 40 s.
MAX_TTK_OUTLIER = 30.0
EARLY_RUNNER_TTK_MAX = 5.0
EARLY_WALKER_TTK_MAX = 9.0
WAVE_TIER_TTK_MAX = 40.0
# Hordenpuls-Regeln: ein Schub ist eine Zusammenfassung von Ankuenften; eine
# laengere Luecke trennt zwei Schuebe. Kurze Pausen sind laenger als diese
# Luecke und hoechstens 4 s. Nahkampfblock sind Boden-Gegner mit Nahkampf-KI.
# 1.1.45: with the lighter opening waves 1-4 (16/24/32/40 picks) the widest
# gap inside a pulse is 0.606 s (W1) and 0.506 s (W2), while the shortest
# pause between two pulses is 1.25 s. 0.75 s separates them cleanly; the old
# 0.5 s value split W1 and W2 into single arrivals.
PULSE_GAP_SPLIT = 0.75
PULSE_PAUSE_MAX_OK = 4.0
MELEE_BLOCK_AI = {"chase", "exploder", "charger", "leech", "juggernaut", "shielded"}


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


def boss_accompaniment_picks(wave: int, players: int = 1,
                             bases: tuple[int, int, int, int] | None = None) -> int:
    # WS2::WaveCadence::BossAccompanimentPicks
    bases = BOSS_ACCOMPANIMENT_BASES if bases is None else bases
    w = min(max(wave, 1), 20)
    base = bases[0] if w <= 5 else bases[1] if w <= 10 else bases[2] if w <= 15 else bases[3]
    return base + (min(max(players, 1), 4) - 1) * 10


def spawn_picks(wave: int, boss_wave: bool, roster: dict, players: int = 1,
                solo: tuple[int, int] | None = None,
                boss_bases: tuple[int, int, int, int] | None = None) -> int:
    if boss_wave:
        return boss_accompaniment_picks(wave, players, boss_bases or BOSS_ACCOMPANIMENT_BASES)
    if solo is not None:
        return legacy_queue_picks(wave, solo[0], solo[1])
    return roster_picks(wave, wave_duration(wave), players, roster)


ROLE_NAMES = ("Schwarm", "Kessel", "Belagerung")
ROLE_FIRST_WAVE = 4
ROLE_THREAT_BAND_PERMILLE = 50
ROLE_THREAT_SHARE_PERMILLE = {"Schwarm": 600, "Kessel": 500, "Belagerung": 450}
ROLE_RANGED_CAP_PERMILLE = {"Schwarm": 0, "Kessel": 60, "Belagerung": 50}
ROLE_POOLS = {
    "Schwarm": {"runner", "swarm", "walker", "exploder", "flyer", "leech", "shardling"},
    "Kessel": {"tank", "juggernaut", "shielded", "shielder", "charger", "elite", "sentinel",
               "shooter", "spitter", "mortar", "siren", "spinner", "bomber", "blinker"},
    "Belagerung": {"tank", "elite", "juggernaut", "shielded", "sentinel", "mortar",
                   "spitter", "siren", "summoner", "bomber"},
}
ROLE_CORE_HORDE = {"runner", "swarm", "walker"}


def enemy_threat(enemy: dict) -> int:
    # WS2WaveRoles::ThreatOf: max(1, FloorToInt(0.5*Hp + 2*Dmg + 3*Armor + 0.5)).
    value = 0.5 * float(enemy["hp"]) + 2.0 * float(enemy["dmg"]) \
        + 3.0 * float(enemy.get("armor", 0.0))
    return max(1, int(math.floor(value + 0.5)))


def role_for_wave(wave: int) -> str | None:
    if wave < ROLE_FIRST_WAVE:
        return None
    return ROLE_NAMES[(wave - ROLE_FIRST_WAVE) % len(ROLE_NAMES)]


def apply_wave_role(groups: list[tuple[str, int]], wave: int, enemy_defs: list[dict],
                    pattern_class_ids: set[str] | None = None) -> list[tuple[str, int]]:
    """Mirror WS2WaveRoles::ApplyRoleBudget on the authored pick groups.

    Keeps every authored pack size, entry count, pattern-class membership and
    at least one group per type. Threat spend stays inside +-5 % of the base plan.
    """
    role = role_for_wave(wave)
    if role is None:
        return groups
    by_id = {enemy["id"]: enemy for enemy in enemy_defs}
    pool = [enemy for enemy in enemy_defs
            if int(enemy.get("minW", 1)) <= wave and "shardling" not in enemy["id"]]
    total = sum(pack for _, pack in groups)
    budget = sum(pack * enemy_threat(by_id[enemy_id]) for enemy_id, pack in groups)
    band = max(1, (budget * ROLE_THREAT_BAND_PERMILLE) // 1000)
    target = (budget * ROLE_THREAT_SHARE_PERMILLE[role]) // 1000
    counts = Counter(enemy_id for enemy_id, _ in groups)
    ranged_entries = sum(pack for enemy_id, pack in groups if enemy_id in DIRECT_RANGED)
    current = list(groups)
    role_threat = sum(pack * enemy_threat(by_id[enemy_id]) for enemy_id, pack in current
                      if enemy_id in ROLE_POOLS[role])
    spent = budget
    for _ in range(len(current) * 2):
        if role_threat >= target:
            break
        best = None
        for index, (enemy_id, pack) in enumerate(current):
            if enemy_id in ROLE_POOLS[role]:
                continue
            if role != "Schwarm" and enemy_id in ROLE_CORE_HORDE:
                continue
            if counts[enemy_id] <= 1:
                continue
            in_class = pattern_class_ids is not None and enemy_id in pattern_class_ids
            old_threat = enemy_threat(by_id[enemy_id])
            for candidate in pool:
                candidate_id = candidate["id"]
                if candidate_id not in ROLE_POOLS[role]:
                    continue
                if pattern_class_ids is not None \
                        and (candidate_id in pattern_class_ids) != in_class:
                    continue
                if max(1, int(candidate.get("pack", 1))) != pack:
                    continue
                is_ranged = candidate_id in DIRECT_RANGED
                if is_ranged:
                    new_ranged = ranged_entries - (pack if enemy_id in DIRECT_RANGED else 0) + pack
                    if new_ranged * 1000 > ROLE_RANGED_CAP_PERMILLE[role] * total:
                        continue
                new_spent = spent + pack * (enemy_threat(candidate) - old_threat)
                if abs(new_spent - budget) > band:
                    continue
                gain = pack * enemy_threat(candidate)
                score = (-gain, abs(new_spent - budget), candidate_id)
                if best is None or score < best[0]:
                    best = (score, index, candidate, new_spent, is_ranged, gain)
        if best is None:
            break
        _, index, candidate, new_spent, is_ranged, gain = best
        enemy_id, pack = current[index]
        old_ranged = enemy_id in DIRECT_RANGED
        counts[enemy_id] -= 1
        counts[candidate["id"]] += 1
        current[index] = (candidate["id"], pack)
        if is_ranged and not old_ranged:
            ranged_entries += pack
        elif not is_ranged and old_ranged:
            ranged_entries -= pack
        spent = new_spent
        role_threat += gain
    return current


def simulate_rosters(enemy_defs: list[dict], boss_waves: set[int], roster: dict,
                     old_runtime: bool = False, previous_runtime: bool = False,
                     with_roles: bool = True
                     ) -> tuple[dict[int, list[str]], dict[int, list[tuple[str, int]]]]:
    """Mirror UWS2WaveDirector::BuildSpawnQueue for waves 1-20, solo.

    old_runtime=True reproduces the 1.1.28 baseline (old weights, random pack
    1-2 for swarm/runner, forced shooter scout in waves 1-2). previous_runtime=True
    reproduces the TTK stand before this horde pass (old picks, weights and packs).
    Returns the flattened queue per wave and the authored groups (enemy id, pack).
    """
    rng = FWaveRng(1984)
    rosters: dict[int, list[str]] = {}
    groups: dict[int, list[tuple[str, int]]] = {}
    for wave in range(1, 21):
        if old_runtime or previous_runtime:
            count = spawn_picks(wave, wave in boss_waves, roster,
                                solo=(PREVIOUS_SOLO_PICKS_BASE, PREVIOUS_SOLO_PICKS_PER_WAVE),
                                boss_bases=PREVIOUS_BOSS_ACCOMPANIMENT_BASES)
        else:
            count = spawn_picks(wave, wave in boss_waves, roster)
        queue: list[str] = []
        wave_groups: list[tuple[str, int]] = []
        for _ in range(count):
            pool = [e for e in enemy_defs
                    if int(e.get("minW", 1)) <= wave and "shardling" not in e["id"]]
            total = f32(0.0)
            for enemy in pool:
                if old_runtime:
                    weight = BASELINE_WEIGHTS[enemy["id"]]
                elif previous_runtime:
                    weight = PREVIOUS_ENEMY_WEIGHTS[enemy["id"]]
                else:
                    weight = float(enemy.get("w", 20))
                total = f32(total + f32(max(0.1, weight)))
            roll = rng.range(0.0, total)
            chosen = pool[-1]
            for enemy in pool:
                if old_runtime:
                    weight = BASELINE_WEIGHTS[enemy["id"]]
                elif previous_runtime:
                    weight = PREVIOUS_ENEMY_WEIGHTS[enemy["id"]]
                else:
                    weight = float(enemy.get("w", 20))
                roll = f32(roll - f32(max(0.1, weight)))
                if roll <= 0.0:
                    chosen = enemy
                    break
            if old_runtime:
                pack = rng.range_i(1, 2) if chosen["id"] in {"swarm", "runner"} else 1
            elif previous_runtime:
                pack = PREVIOUS_ACTIVE_PACKS.get(chosen["id"], 1)
            else:
                pack = max(1, int(chosen["pack"]))
            wave_groups.append((chosen["id"], pack))
        if with_roles and not old_runtime and not previous_runtime and wave >= ROLE_FIRST_WAVE:
            wave_groups = apply_wave_role(wave_groups, wave, enemy_defs)
        queue = [enemy_id for enemy_id, pack in wave_groups for _ in range(pack)]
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


PATTERN_NAMES = ("Mixed", "Swarm", "Ranged", "Heavy", "Elite")
PATTERN_BITS = {"Swarm": 1, "Ranged": 2, "Heavy": 4, "Elite": 8}
PATTERN_EVENT_NAMES = ("None", "EliteAlarm", "Goldrausch", "Sturm", "Blutmond")


def unreal_str_crc32(text: str) -> int:
    """Mirror FCrc::StrCrc32: each TCHAR is fed as one 4-byte CRC word."""
    return zlib.crc32(text.encode("utf-32-le")) & 0xFFFFFFFF


def arena_mix_hash(arena_id: str, seed: int, wave: int, salt: int) -> int:
    return (unreal_str_crc32(arena_id)
            ^ ((seed & 0xFFFFFFFF) * 2654435761 & 0xFFFFFFFF)
            ^ ((max(0, wave) & 0xFFFFFFFF) * 40503 & 0xFFFFFFFF)
            ^ (salt & 0xFFFFFFFF)) & 0xFFFFFFFF


def pattern_event_for_wave(wave: int, seed: int, arena_id: str) -> int:
    # WS2ArenaEvents::EventForWave: 0=None, 1=EliteAlarm, 2=Goldrausch,
    # 3=Sturm, 4=Blutmond; events only on even waves and never on wave 1.
    if wave < 2 or wave % 2 != 0:
        return 0
    return 1 + (arena_mix_hash(arena_id, seed, wave, 0x9E3779B9) % 4)


def read_pattern_contract(header_source: str, errors: list[str]) -> dict:
    """Read the pattern classes, schedule and share targets from WS2ArenaEvents.h."""
    classes: dict[str, set[str]] = {}
    for pattern in ("Swarm", "Ranged", "Heavy", "Elite"):
        body = extract_cpp_function_body(header_source, f"Is{pattern}Enemy")
        if not body:
            errors.append(f"Wellenmuster: Is{pattern}Enemy nicht in WS2ArenaEvents.h lesbar")
            classes[pattern] = set()
            continue
        classes[pattern] = set(re.findall(r'TEXT\("([a-z0-9_]+)"\)', body))
        if not classes[pattern]:
            errors.append(f"Wellenmuster: Is{pattern}Enemy liest keine Gegner-IDs")

    def read_int(name: str, fallback: int) -> int:
        match = re.search(rf"\b{name}\s*=\s*(\d+)\s*;", header_source)
        if not match:
            errors.append(f"Wellenmuster: {name} fehlt in WS2ArenaEvents.h")
            return fallback
        return int(match.group(1))

    shares: dict[str, int] = {}
    for pattern in ("Swarm", "Ranged", "Heavy", "Elite"):
        match = re.search(rf"PatternSharePermille{pattern}\s*=\s*(\d+)\s*;", header_source)
        if not match:
            errors.append(f"Wellenmuster: PatternSharePermille{pattern} fehlt in WS2ArenaEvents.h")
            shares[pattern] = 0
        else:
            shares[pattern] = int(match.group(1))
    min_types = read_int("PatternMinAvailableTypes", 2)
    first_wave = read_int("PatternFirstWave", 2)
    opening_last_wave = read_int("PatternOpeningLastWave", 3)
    regular_first_wave = read_int("PatternRegularFirstWave", 7)
    opening_min_types = read_int("PatternOpeningMinAvailableTypes", 1)
    heavy_opening_share = read_int("PatternSharePermilleHeavyOpening", shares.get("Heavy", 400))
    ranged_opening_share = read_int(
        "PatternSharePermilleRangedOpening", shares.get("Ranged", 520))
    return {
        "classes": classes,
        "shares": shares,
        "min_types": min_types,
        "first_wave": first_wave,
        "opening_last_wave": opening_last_wave,
        "regular_first_wave": regular_first_wave,
        "opening_min_types": opening_min_types,
        "heavy_opening_share": heavy_opening_share,
        "ranged_opening_share": ranged_opening_share,
    }


def read_role_contract(header_source: str, cpp_source: str, errors: list[str]) -> dict:
    """Read the role constants, pools and threat formula from WS2WaveRoles."""
    def read_const(name: str, fallback: int) -> int:
        match = re.search(rf"constexpr int32 {name} = (\d+);", header_source)
        if not match:
            errors.append(f"Rollen-Director: {name} fehlt in WS2WaveRoles.h")
            return fallback
        return int(match.group(1))

    pools: dict[str, set[str]] = {}
    for function, label in (("IsSchwarmType", "Schwarm"), ("IsBelagerungType", "Belagerung"),
                            ("IsCoreHordeType", "Core"), ("IsHeavyType", "Heavy"),
                            ("IsShooterType", "Shooter")):
        body = extract_cpp_function_body(cpp_source, function)
        if not body:
            errors.append(f"Rollen-Director: {function} nicht in WS2WaveRoles.cpp lesbar")
            pools[label] = set()
            continue
        pools[label] = set(re.findall(r'TEXT\("([a-z0-9_]+)"\)', body))
    threat_body = extract_cpp_function_body(cpp_source, "ThreatOf")
    if not threat_body or "0.5f * Def.Hp + 2.f * Def.Dmg + 3.f * Def.Armor" not in threat_body \
            or "FMath::Max(1, FMath::FloorToInt(Value + 0.5f))" not in threat_body:
        errors.append("Rollen-Director: ThreatOf weicht in WS2WaveRoles.cpp ab")
    return {
        "first_wave": read_const("RoleFirstWave", ROLE_FIRST_WAVE),
        "band": read_const("ThreatBudgetBandPermille", ROLE_THREAT_BAND_PERMILLE),
        "shares": {
            "Schwarm": read_const("SchwarmThreatSharePermille", 600),
            "Kessel": read_const("KesselThreatSharePermille", 500),
            "Belagerung": read_const("BelagerungThreatSharePermille", 450),
        },
        "caps": {
            "Schwarm": read_const("SchwarmRangedCapPermille", 0),
            "Kessel": read_const("KesselRangedCapPermille", 60),
            "Belagerung": read_const("BelagerungRangedCapPermille", 50),
        },
        "pools": {
            "Schwarm": pools["Schwarm"],
            "Kessel": pools["Heavy"] | pools["Shooter"],
            "Belagerung": pools["Belagerung"],
        },
        "core": pools["Core"],
    }


def is_opening_pattern_wave(wave: int, contract: dict) -> bool:
    # WS2ArenaEvents::IsOpeningPatternWave: waves 2-3 (Heavy/Ranged only).
    return contract["first_wave"] <= wave <= contract["opening_last_wave"]


def is_pattern_wave(wave: int, contract: dict) -> bool:
    # WS2ArenaEvents::IsPatternWave: opening waves 2-3 plus odd waves from 7 on.
    return is_opening_pattern_wave(wave, contract) or (
        wave >= contract["regular_first_wave"] and wave % 2 == 1)


def simulate_pattern_rosters(enemy_defs: list[dict], boss_waves: set[int], roster: dict,
                             arena_id: str, event_seed: int, contract: dict,
                             with_roles: bool = True
                             ) -> tuple[dict[int, list[str]], dict[int, list[str]], dict[int, list[tuple[str, int]]], dict[int, dict]]:
    """Mirror StartWave/PreviewWave + BuildSpawnQueue with arena events/patterns.

    Same FWaveRng(1984) stream and one RNG call per pick as the runtime, so
    Mixed/boss waves reproduce simulate_rosters() bit for bit. Pattern waves use
    the class predicates and per-mille class-share quota parsed from
    WS2ArenaEvents.h; EliteAlarm adds its authored pack after the pick loop.
    """
    rng = FWaveRng(1984)
    rosters: dict[int, list[str]] = {}
    pick_rosters: dict[int, list[str]] = {}
    groups: dict[int, list[tuple[str, int]]] = {}
    info: dict[int, dict] = {}
    classes = contract["classes"]
    shares = contract["shares"]
    min_types = contract["min_types"]
    opening_min_types = contract["opening_min_types"]
    by_id = {enemy["id"]: enemy for enemy in enemy_defs}
    for wave in range(1, 21):
        count = spawn_picks(wave, wave in boss_waves, roster)
        pool = [enemy for enemy in enemy_defs
                if int(enemy.get("minW", 1)) <= wave and "shardling" not in enemy["id"]]
        mask = 0
        event = 0
        pattern = "Mixed"
        if wave not in boss_waves:
            event = pattern_event_for_wave(wave, event_seed, arena_id)
            if is_pattern_wave(wave, contract):
                opening = is_opening_pattern_wave(wave, contract)
                for name in ("Swarm", "Ranged", "Heavy", "Elite"):
                    if opening and name not in ("Heavy", "Ranged"):
                        continue
                    available = sum(1 for enemy in pool if enemy["id"] in classes[name])
                    required = opening_min_types if opening else min_types
                    if available >= required:
                        mask |= PATTERN_BITS[name]
                wanted = PATTERN_NAMES[1 + (arena_mix_hash(arena_id, event_seed, wave, 0x85EBCA6B) % 4)]
                if mask & PATTERN_BITS[wanted]:
                    pattern = wanted
        opening = is_opening_pattern_wave(wave, contract)
        share = shares.get(pattern, 0) if pattern != "Mixed" else 0
        if opening and pattern == "Heavy":
            share = contract["heavy_opening_share"]
        elif opening and pattern == "Ranged":
            share = contract["ranged_opening_share"]
        class_ids = classes.get(pattern, set())
        class_entries = 0
        total_entries = 0
        queue: list[str] = []
        picks: list[str] = []
        wave_groups: list[tuple[str, int]] = []
        for _ in range(count):
            class_pick = share > 0 and class_entries * 1000 < share * total_entries
            candidates = [enemy for enemy in pool
                          if not class_pick or enemy["id"] in class_ids]
            total = f32(0.0)
            for enemy in candidates:
                total = f32(total + f32(max(0.1, float(enemy.get("w", 20)))))
            roll = rng.range(0.0, total)
            chosen = candidates[-1] if candidates else pool[-1]
            for enemy in candidates:
                roll = f32(roll - f32(max(0.1, float(enemy.get("w", 20)))))
                if roll <= 0.0:
                    chosen = enemy
                    break
            pack = max(1, int(chosen["pack"]))
            wave_groups.append((chosen["id"], pack))
            total_entries += pack
            if pattern != "Mixed" and chosen["id"] in class_ids:
                class_entries += pack
        if with_roles and wave >= ROLE_FIRST_WAVE:
            wave_groups = apply_wave_role(wave_groups, wave, enemy_defs,
                                          class_ids if pattern != "Mixed" else None)
        picks = [enemy_id for enemy_id, pack in wave_groups for _ in range(pack)]
        queue = list(picks)
        pick_rosters[wave] = picks
        if event == 1:
            for elite_id in ("elite", "shielded", "shielded"):
                if elite_id in by_id:
                    queue.append(elite_id)
        rosters[wave] = queue
        groups[wave] = wave_groups
        info[wave] = {
            "event": event,
            "pattern": pattern,
            "mask": mask,
            "class_entries": (sum(1 for enemy_id in queue if enemy_id in class_ids)
                              if pattern != "Mixed" else 0),
            "total": len(queue),
            "share": share,
        }
    return rosters, pick_rosters, groups, info


def parse_float_const(source: str, name: str) -> float | None:
    match = re.search(rf"constexpr\s+float\s+{re.escape(name)}\s*=\s*([0-9.]+)f\s*;", source)
    if match:
        return float(match.group(1))
    # 1.1.38 moved the telegraph lead values into WS2RunState.h and keeps
    # SpawnWarningLead/CatchUpWarningLead as aliases in WS2WaveDirector.cpp.
    alias = re.search(rf"constexpr\s+float\s+{re.escape(name)}\s*=\s*WS2SpawnTelegraphVisual::(\w+)\s*;", source)
    if alias and TELEGRAPH_STATE.is_file():
        state_source = TELEGRAPH_STATE.read_text(encoding="utf-8")
        return parse_float_const(state_source, alias.group(1))
    return None


def extract_cpp_function_body(source: str, name: str) -> str | None:
    match = re.search(rf"\b{re.escape(name)}\s*\([^)]*\)\s*\{{", source)
    if not match:
        return None
    start = source.find("{", match.start())
    depth = 0
    for index in range(start, len(source)):
        char = source[index]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[start + 1:index]
    return None


def read_pulse_config(cadence_source: str, director_source: str,
                      errors: list[str]) -> dict | None:
    """Read the real pulse owner from the C++ source instead of pinning wave values."""
    config: dict = {}
    missing: list[str] = []
    for key, name in (
        ("share2", "PulseShare2First"),
        ("share3_first", "PulseShare3First"),
        ("share3_second", "PulseShare3Second"),
        ("final_share3_first", "FinalPulseShare3First"),
        ("final_share3_second", "FinalPulseShare3Second"),
        ("pause_min", "PulsePauseMin"),
        ("pause_max", "PulsePauseMax"),
        ("pause_duration_share", "PulsePauseDurationShare"),
    ):
        value = parse_float_const(cadence_source, name)
        if value is None:
            missing.append(name)
        else:
            config[key] = value
    for key, name in (
        ("spawn_warning_lead", "SpawnWarningLead"),
        ("catchup_warning_lead", "CatchUpWarningLead"),
        ("min_arrival_separation", "MinArrivalSeparation"),
        ("unsafe_placement_retry", "UnsafePlacementRetry"),
    ):
        value = parse_float_const(director_source, name)
        if value is None:
            missing.append(name)
        else:
            config[key] = value
    beat_body = extract_cpp_function_body(cadence_source, "BeatSize")
    beat_match = (re.search(
        r"return\s+(\d+)\s*\+\s*\(BeatIndex\s*%\s*(\d+)\s*==\s*1\s*\?\s*(\d+)\s*:\s*0\)\s*;",
        re.sub(r"\s+", " ", beat_body)) if beat_body is not None else None)
    if beat_match:
        config["beat_base"] = int(beat_match.group(1))
        config["beat_mod"] = int(beat_match.group(2))
        config["beat_alt"] = int(beat_match.group(3))
    else:
        missing.append("BeatSize")
    catchup_body = extract_cpp_function_body(cadence_source, "CatchUpBeatSize")
    catchup_match = (re.search(
        r"return\s+FMath::Min\(\s*(\d+)\s*,\s*BeatSize\([^)]*\)\s*\+\s*(\d+)\s*\)\s*;",
        re.sub(r"\s+", " ", catchup_body)) if catchup_body is not None else None)
    if catchup_match:
        config["catchup_cap"] = int(catchup_match.group(1))
        config["catchup_add"] = int(catchup_match.group(2))
    else:
        missing.append("CatchUpBeatSize")
    pulse_match = re.search(
        r"int32\s+PulseCountForWave\s*\(\s*int32\s+Wave\s*\)\s*\{\s*"
        r"return\s+Wave\s*<=\s*(\d+)\s*\?\s*(\d+)\s*:\s*(\d+)\s*;\s*\}",
        cadence_source)
    if not pulse_match:
        missing.append("PulseCountForWave")
    else:
        config["pulse_threshold"] = int(pulse_match.group(1))
        config["pulse_low"] = int(pulse_match.group(2))
        config["pulse_high"] = int(pulse_match.group(3))
    first_match = re.search(
        r"const\s+float\s+First\s*=\s*FMath::Min\(\s*FMath::Max\(\s*DurationSeconds\s*,\s*0\.f\s*\)\s*,\s*([0-9.]+)f\s*\)\s*;",
        cadence_source)
    if first_match:
        config["window_first_max"] = float(first_match.group(1))
    else:
        missing.append("BuildPulseWindows First")
    travel_match = re.search(
        r"const\s+float\s+TravelTime\s*=\s*FMath::Clamp\(\s*DurationSeconds\s*\*\s*([0-9.]+)f\s*,\s*([0-9.]+)f\s*,\s*([0-9.]+)f\s*\)\s*;",
        cadence_source)
    if travel_match:
        config["travel_share"] = float(travel_match.group(1))
        config["travel_min"] = float(travel_match.group(2))
        config["travel_max"] = float(travel_match.group(3))
    else:
        missing.append("BuildPulseWindows TravelTime")
    scheduled_body = extract_cpp_function_body(cadence_source, "ScheduledSpawnTime")
    scheduled_first = (re.search(r"const\s+float\s+First\s*=\s*FMath::Min\(\s*Duration\s*,\s*([0-9.]+)f\s*\)\s*;",
                                 scheduled_body)
                       if scheduled_body is not None else None)
    if scheduled_first:
        config["scheduled_first_max"] = float(scheduled_first.group(1))
    else:
        missing.append("ScheduledSpawnTime First")
    pause_divisor = re.search(r"Span\s*/\s*\(\s*PulseCount\s*\*\s*([0-9.]+)f\s*\)", cadence_source)
    if pause_divisor:
        config["pause_divisor"] = float(pause_divisor.group(1))
    else:
        missing.append("BuildPulseWindows pause divisor")
    compact = re.sub(r"\s+", " ", cadence_source)
    director_compact = re.sub(r"\s+", " ", director_source)
    required_fragments = (
        (compact, "FMath::RoundToInt(Count * PulseShare2First)", "BuildPulseWindows 2-pulse share"),
        (compact, "const bool bFinalNonBoss = Wave == CampaignWaves && !bBossWave;",
         "BuildPulseWindows final non-boss guard"),
        (compact, "const float FirstShare = bFinalNonBoss ? FinalPulseShare3First : PulseShare3First;",
         "BuildPulseWindows final first share"),
        (compact, "const float SecondShare = bFinalNonBoss ? FinalPulseShare3Second : PulseShare3Second;",
         "BuildPulseWindows final second share"),
        (compact, "FMath::RoundToInt(Count * FirstShare)", "BuildPulseWindows first share"),
        (compact, "FMath::RoundToInt(Count * (FirstShare + SecondShare))",
         "BuildPulseWindows 3-pulse share"),
        (compact, "FMath::Max(0.f, Span - Pause * (PulseCount - 1)) / PulseCount",
         "BuildPulseWindows active window"),
        (compact, "BuildPulseWindows(Count, Duration, Wave, Windows, bBossWave)", "ScheduledSpawnTime pulse windows"),
        (compact, "FMath::Lerp(Window.Start, Window.End, Local)", "ScheduledSpawnTime pulse interpolation"),
        (compact, "BuildPulseWindows(Queue.Num(), DurationSeconds, Wave, Windows)",
         "OrderQueueForPulses pulse windows"),
        (compact, "const int32 MeleeLast = FMath::Min(Melee.Num(), Last.Count);",
         "OrderQueueForPulses last melee count"),
        (compact, "const int32 OtherLast = FMath::Min(Other.Num(), Last.Count - MeleeLast);",
         "OrderQueueForPulses last other count"),
        (compact, "static_cast<int64>(OtherIndex + 1) * EarlyCount <= static_cast<int64>(Slot + 1) * EarlyOther",
         "OrderQueueForPulses early spread"),
        (compact, "Reordered.Add(Melee[EarlyMelee + Index]);",
         "OrderQueueForPulses closing melee block"),
        (compact, "Reordered.Add(Other[EarlyOther + Index]);",
         "OrderQueueForPulses closing other fill"),
        (director_compact, "if (bUseCadence && !bBossWave && !Queue.IsEmpty())",
         "director normal-wave pulse guard"),
        (director_compact, "OrderQueueForPulses(Queue, Wave, WaveDuration, WS2::FDatabase::Get());",
         "director pulse order call"),
        (director_compact, "BuildPulseWindows(WaveQueueSize, WaveDuration, Wave, Pulses, bBossWave)",
         "director pulse windows"),
        (director_compact, "PulseRemaining = FMath::Clamp(PulseEnd - AlreadySpawned, 0, Queue.Num());",
         "director pulse cap"),
        (director_compact, "ScheduledSpawnTime(AlreadySpawned, WaveQueueSize, WaveDuration, Wave, bBossWave)",
         "director pulse schedule"),
        (director_compact, "if (bComplete || bCatchUpRelease)", "director catch-up retry cadence"),
    )
    for haystack, needle, label in required_fragments:
        if needle not in haystack:
            errors.append(f"Hordenpuls-Quelle: {label} fehlt in WS2WaveCadence.cpp/WS2WaveDirector.cpp")
    if ("Elapsed + SpawnWarningLead > Due" not in director_compact
            and "Elapsed + Lead < Due" not in director_compact):
        errors.append("Hordenpuls-Quelle: director catch-up trigger fehlt in WS2WaveCadence.cpp/WS2WaveDirector.cpp")
    melee_body = extract_cpp_function_body(cadence_source, "IsMeleeBlockEnemy")
    if melee_body is None:
        errors.append("Hordenpuls-Quelle: IsMeleeBlockEnemy fehlt oder ist nicht lesbar")
    else:
        ai_values = set(re.findall(r'Def\.AI\s*==\s*TEXT\("([^"]+)"\)', melee_body))
        config["melee_ai"] = ai_values
        config["excludes_fly"] = bool(re.search(
            r"if\s*\(\s*Def\.bFly\s*\)\s*\{\s*return\s+false\s*;", melee_body))
        if not ai_values:
            errors.append("Hordenpuls-Quelle: IsMeleeBlockEnemy liest keine KI-Typen")
        if "Def.bFly" not in melee_body:
            errors.append("Hordenpuls-Quelle: IsMeleeBlockEnemy schliesst Flieger nicht mehr aus")
    boss_match = re.search(r"constexpr\s+int32\s+BossWaves\[\]\s*=\s*\{([^}]*)\}", cadence_source)
    if boss_match:
        config["boss_waves"] = {int(value) for value in re.findall(r"\d+", boss_match.group(1))}
    else:
        missing.append("BossWaves")
    campaign_match = re.search(r"constexpr\s+int32\s+CampaignWaves\s*=\s*(\d+)\s*;", cadence_source)
    if campaign_match:
        config["campaign_waves"] = int(campaign_match.group(1))
    else:
        missing.append("CampaignWaves")
    if missing:
        errors.append("Hordenpuls-Quelle nicht lesbar: " + ", ".join(missing))
    required = {"share2", "share3_first", "share3_second",
                "final_share3_first", "final_share3_second", "campaign_waves",
                "pause_min", "pause_max",
                "pause_duration_share", "pulse_threshold", "pulse_low", "pulse_high",
                "window_first_max", "travel_share", "travel_min", "travel_max",
                "scheduled_first_max", "pause_divisor", "melee_ai", "excludes_fly", "boss_waves",
                "spawn_warning_lead", "catchup_warning_lead", "min_arrival_separation",
                "unsafe_placement_retry", "beat_base", "beat_mod", "beat_alt",
                "catchup_cap", "catchup_add"}
    if not required.issubset(config):
        return None
    if config["pause_divisor"] <= 0 or config["travel_share"] < 0:
        errors.append("Hordenpuls-Quelle: ungueltige Puls-Konstanten")
        return None
    return config


def read_roster_config(cadence_source: str, errors: list[str]) -> dict:
    """Read the current StandardRosterPicks formula from WS2WaveCadence.cpp."""
    config: dict = {}
    missing: list[str] = []
    body = extract_cpp_function_body(cadence_source, "StandardRosterPicks")
    if body is None:
        errors.append("StandardRosterPicks-Quelle fehlt oder ist nicht lesbar")
        body = ""
    compact = re.sub(r"\s+", " ", body)
    solo = re.search(
        r"const int32 SoloCount = \(WaveIndex <= (\d+) \? (\d+) : (\d+)\) \+ WaveIndex \* (\d+);",
        compact)
    if solo:
        config["opening_wave_limit"] = int(solo.group(1))
        config["opening_base"] = int(solo.group(2))
        config["regular_base"] = int(solo.group(3))
        config["picks_per_wave"] = int(solo.group(4))
    else:
        missing.append("StandardRosterPicks SoloCount")
    opening = re.search(
        r"const float OpeningPressure = ([0-9.]+)f \* FMath::Max\(0, (\d+) - WaveIndex\) / ([0-9.]+)f;",
        compact)
    if opening:
        config["opening_pressure_share"] = float(opening.group(1))
        config["opening_pressure_wave"] = int(opening.group(2))
        config["opening_pressure_divisor"] = float(opening.group(3))
    else:
        missing.append("StandardRosterPicks OpeningPressure")
    party = re.search(
        r"const float PartyPressure = ([0-9.]+)f \+ \(([0-9.]+)f \+ OpeningPressure\) \* "
        r"\(FMath::Clamp\(PlayerCount, 1, (\d+)\) - 1\);",
        compact)
    if party:
        config["party_base"] = float(party.group(1))
        config["party_step"] = float(party.group(2))
        config["party_max_players"] = int(party.group(3))
    else:
        missing.append("StandardRosterPicks PartyPressure")
    campaign_waves = re.search(r"constexpr\s+int32\s+CampaignWaves\s*=\s*(\d+)\s*;",
                               cadence_source)
    if campaign_waves:
        config["campaign_waves"] = int(campaign_waves.group(1))
    else:
        missing.append("CampaignWaves")
    for key, name in (("final_wave_seconds", "FinalWaveSeconds"),
                      ("roster_reference_seconds", "RosterReferenceSeconds")):
        value = parse_float_const(cadence_source, name)
        if value is None:
            missing.append(name)
        else:
            config[key] = value
    for fragment in (
        "const int32 WaveIndex = FMath::Clamp(Wave, 1, CampaignWaves);",
        "const float ClockPressure = FMath::Max(1.f, FMath::Clamp(DurationSeconds, 0.f, "
        "FinalWaveSeconds) / RosterReferenceSeconds);",
        "return FMath::Max(1, FMath::RoundToInt(SoloCount * PartyPressure * ClockPressure));",
    ):
        if fragment not in compact:
            errors.append(f"StandardRosterPicks-Quelle: Formelteil fehlt: {fragment}")
    if missing:
        errors.append("StandardRosterPicks-Quelle nicht lesbar: " + ", ".join(missing))
    # Fallback only keeps the report readable after a parse error; that error forces FAIL.
    fallback = {
        "opening_wave_limit": 4, "opening_base": 8, "regular_base": 32,
        "picks_per_wave": 8, "opening_pressure_share": 0.16,
        "opening_pressure_wave": 5, "opening_pressure_divisor": 4.0,
        "party_base": 1.0, "party_step": 0.44, "party_max_players": 4,
        "campaign_waves": 20, "final_wave_seconds": 90.0,
        "roster_reference_seconds": 40.0,
    }
    for key, value in fallback.items():
        config.setdefault(key, value)
    if config["roster_reference_seconds"] <= 0:
        errors.append("StandardRosterPicks-Quelle: RosterReferenceSeconds <= 0")
    return config


def round_to_int(value: float) -> int:
    # FMath::RoundToInt rounds halves away from zero.
    return int(math.floor(value + 0.5)) if value >= 0.0 else int(math.ceil(value - 0.5))


def build_pulse_windows(count: int, duration: float, wave: int,
                        config: dict, boss_wave: bool = False) -> list[tuple[int, int, float, float]]:
    if count <= 0:
        return []
    pulse_count = config["pulse_low"] if wave <= config["pulse_threshold"] else config["pulse_high"]
    pulse_count = max(1, min(pulse_count, count))
    boundary = [0] + [count] * max(pulse_count, 1)
    if pulse_count == 2:
        boundary[1] = max(1, min(count - 1, round_to_int(count * config["share2"])))
    elif pulse_count == 3:
        final_non_boss = wave == config["campaign_waves"] and not boss_wave
        first_share = config["final_share3_first"] if final_non_boss else config["share3_first"]
        second_share = config["final_share3_second"] if final_non_boss else config["share3_second"]
        boundary[1] = max(1, min(count - 2, round_to_int(count * first_share)))
        boundary[2] = max(boundary[1] + 1, min(count - 1, round_to_int(
            count * (first_share + second_share))))
    first = min(max(duration, 0.0), config["window_first_max"])
    travel = max(config["travel_min"], min(config["travel_max"], duration * config["travel_share"]))
    last = max(first, duration - travel)
    span = max(0.0, last - first)
    wanted_pause = max(config["pause_min"], min(config["pause_max"],
                                                 duration * config["pause_duration_share"]))
    pause = (min(wanted_pause, span / (pulse_count * config["pause_divisor"]))
             if pulse_count > 1 else 0.0)
    active = (max(0.0, span - pause * (pulse_count - 1)) / pulse_count
              if pulse_count > 0 else 0.0)
    windows = []
    for index in range(pulse_count):
        start = first + index * (active + pause)
        end = last if index == pulse_count - 1 else start + active
        windows.append((boundary[index], boundary[index + 1] - boundary[index], start, end))
    return windows


def scheduled_spawn_time(ordinal: int, count: int, duration: float,
                         windows: list[tuple[int, int, float, float]],
                         first_max: float) -> float:
    if count <= 0 or duration <= 0.0:
        return 0.0
    first = min(duration, first_max)
    if ordinal <= 0 or count == 1:
        return first
    index = max(0, min(ordinal, count - 1))
    for first_ordinal, window_count, start, end in windows:
        if index < first_ordinal + window_count:
            local_index = index - first_ordinal
            local = local_index / (window_count - 1) if window_count > 1 else 0.0
            return max(0.0, min(duration, start + (end - start) * local))
    return windows[-1][3] if windows else first


def order_queue_for_pulses(queue: list[str], wave: int, duration: float,
                           config: dict, defs_by_id: dict[str, dict]) -> list[str]:
    windows = build_pulse_windows(len(queue), duration, wave, config)
    if len(windows) < 2:
        return list(queue)
    last_first, last_count, _, _ = windows[-1]
    if last_count <= 0 or last_first <= 0:
        return list(queue)
    melee: list[str] = []
    other: list[str] = []
    for enemy_id in queue:
        definition = defs_by_id.get(enemy_id, {})
        is_fly = bool(definition.get("fly", False))
        is_melee = ((not (config["excludes_fly"] and is_fly))
                    and definition.get("ai", "") in config["melee_ai"])
        if is_melee:
            melee.append(enemy_id)
        else:
            other.append(enemy_id)
    melee_last = min(len(melee), last_count)
    other_last = min(len(other), last_count - melee_last)
    early_melee = len(melee) - melee_last
    early_other = len(other) - other_last
    if melee_last + other_last != last_count or early_melee + early_other != last_first:
        return list(queue)
    reordered: list[str] = []
    melee_index = 0
    other_index = 0
    early_count = last_first if last_first > 0 else 1
    for slot in range(last_first):
        have_melee = melee_index < early_melee
        have_other = other_index < early_other
        take_other = have_other and (not have_melee or
            (other_index + 1) * early_count <= (slot + 1) * early_other)
        if take_other:
            reordered.append(other[other_index])
            other_index += 1
        elif have_melee:
            reordered.append(melee[melee_index])
            melee_index += 1
        else:
            return list(queue)
    reordered.extend(melee[early_melee:early_melee + melee_last])
    reordered.extend(other[early_other:early_other + other_last])
    return reordered if len(reordered) == len(queue) else list(queue)


def beat_size_for(beat_index: int, config: dict) -> int:
    return config["beat_base"] + (config["beat_alt"] if beat_index % config["beat_mod"] == 1 else 0)


def catchup_beat_size_for(beat_index: int, config: dict) -> int:
    return min(config["catchup_cap"], beat_size_for(beat_index, config) + config["catchup_add"])


def simulate_spawn_beats(queue: list[str], wave: int, duration: float, config: dict,
                         drop_every: int = 5, attempt_fail_rate: float = 0.0,
                         seed: int = 0) -> dict:
    """Mirror TickSpawnBeat at 60 Hz, including catch-up and dropped retries.

    With drop_every > 0, every drop_every-th original queue entry fails its
    first release attempt and stays at the head until the next beat. 0 disables
    that drop pattern. With attempt_fail_rate > 0, every release attempt fails
    independently with that probability (seeded), so a retry can fail again.
    """
    windows = build_pulse_windows(len(queue), duration, wave, config)
    total = len(queue)
    if not windows or total <= 0:
        return {"total": total, "released": 0, "remaining": total, "drops": 0,
                "beats": 0, "window_released": [], "last_released": 0,
                "last_done": None}
    first_max = config["scheduled_first_max"]
    sp_lead = config["spawn_warning_lead"]
    cu_lead = config["catchup_warning_lead"]
    min_gap = config["min_arrival_separation"]
    retry_gap = config["unsafe_placement_retry"]
    dt = 1.0 / 60.0
    rng = random.Random(seed)
    items = [[index, False] for index in range(total)]  # original position, dropped once
    pending = None
    released = 0
    drops = 0
    beats = 0
    spawn_timer = 0.0
    beat_index = 0
    catchup_pulse = -1
    wave_timer = duration
    window_released = [0 for _ in windows]
    last_first, last_count, _, _ = windows[-1]
    last_released = 0
    last_done = None
    for _ in range(int(math.ceil(duration / dt))):
        wave_timer -= dt
        spawn_timer -= dt
        elapsed = duration - wave_timer
        if pending is not None and elapsed >= pending["at"]:
            planned = pending["items"]
            released_items = []
            dropped_items = []
            for item, will_drop in planned:
                if will_drop:
                    item[1] = True
                    dropped_items.append(item)
                    drops += 1
                else:
                    released_items.append(item)
            items = dropped_items + items[pending["planned"]:]
            for item in released_items:
                original = item[0]
                for pulse_index, (first, count, _, _) in enumerate(windows):
                    if first <= original < first + count:
                        window_released[pulse_index] += 1
                        break
                if original >= last_first:
                    last_released += 1
                    last_done = elapsed
            released += len(released_items)
            beats += 1
            beat_index += 1
            if not dropped_items or catchup_pulse >= 0:
                spawn_timer = min_gap
            else:
                spawn_timer = retry_gap
            pending = None
        if released >= total:
            break
        if pending is not None or not items:
            continue
        remaining = len(items)
        due = scheduled_spawn_time(released, total, duration, windows, first_max)
        current_pulse = len(windows) - 1
        for pulse_index, (first, count, _, _) in enumerate(windows):
            if released < first + count:
                current_pulse = pulse_index
                break
        first, count, _, _ = windows[current_pulse]
        pulse_remaining = max(0, min(first + count - released, remaining))
        if catchup_pulse >= 0 and catchup_pulse != current_pulse:
            catchup_pulse = -1
        if elapsed + sp_lead > due:
            catchup_pulse = current_pulse
        is_catchup = catchup_pulse == current_pulse
        size = catchup_beat_size_for(beat_index, config) if is_catchup else beat_size_for(beat_index, config)
        wanted = min(size, pulse_remaining, remaining)
        lead = cu_lead if is_catchup else sp_lead
        if spawn_timer > 0.0 or wanted <= 0 or elapsed + lead < due or elapsed + lead >= duration:
            continue
        planned_items = []
        for item in items[:wanted]:
            if attempt_fail_rate > 0.0:
                will_drop = rng.random() < attempt_fail_rate
            else:
                will_drop = drop_every > 0 and not item[1] and item[0] % drop_every == 0
            planned_items.append((item, will_drop))
        pending = {"at": elapsed + lead, "planned": wanted, "items": planned_items}
    return {"total": total, "released": released, "remaining": total - released,
            "drops": drops, "beats": beats, "window_released": window_released,
            "last_released": last_released, "last_done": last_done}


def backlog_problems(result: dict, duration: float, last_count: int,
                     last_melee: int, tail_margin: float) -> list[str]:
    """Return every way a beat simulation misses the closing pulse in time."""
    problems: list[str] = []
    if result["remaining"] != 0:
        problems.append(f"Rest {result['remaining']}/{result['total']}")
    if result["last_released"] != last_count:
        problems.append(f"letzter Block {result['last_released']}/{last_count}")
    window_released = result.get("window_released", [])
    if window_released and not all(window_released[-1] > count
                                   for count in window_released[:-1]):
        problems.append("letzter Block nicht groesser")
    done = result["last_done"]
    if done is None:
        problems.append("letzter Block nicht gespawnt")
    elif done > duration - tail_margin + 1e-9:
        problems.append(f"letzter Block erst bei {done:.3f} s "
                        f"(Reserve < {tail_margin:.1f} s)")
    if last_melee != last_count:
        problems.append(f"letzter Block nur {last_melee}/{last_count} Nahkampf")
    return problems


def derive_pulses_from_times(times: list[float]) -> list[list[int]]:
    groups: list[list[int]] = []
    current: list[int] = []
    for index, time in enumerate(times):
        if current and time - times[current[-1]] > PULSE_GAP_SPLIT:
            groups.append(current)
            current = []
        current.append(index)
    if current:
        groups.append(current)
    return groups


def format_wave_ranges(waves: list[int]) -> str:
    if not waves:
        return "-"
    parts: list[str] = []
    start = previous = waves[0]
    for wave in waves[1:]:
        if wave == previous + 1:
            previous = wave
            continue
        parts.append(str(start) if start == previous else f"{start}-{previous}")
        start = previous = wave
    parts.append(str(start) if start == previous else f"{start}-{previous}")
    return ", ".join(parts)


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
    hp = float(enemy["hp"]) * curve.health_for(float(enemy["hp"]), wave)
    per_pellet = curve.mitigate(weapon["damage"], float(enemy.get("armor", 0.0)))
    dps = weapon["pellets"] * per_pellet / weapon["cooldown"]
    return hp / dps if dps > 0 else float("inf")


def wave_pistol_tier(wave: int) -> int:
    # Same unlock cadence as the campaign: T0 start, then T1/T2/T3/T4.
    return 0 if wave < 4 else 1 if wave < 8 else 2 if wave < 13 else 3 if wave < 16 else 4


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
    cadence_source = CADENCE.read_text(encoding="utf-8")
    roster_config = read_roster_config(cadence_source, errors)
    arena_events_source = ARENA_EVENTS_H.read_text(encoding="utf-8")
    stageone_feel_source = STAGE_ONE_FEEL_H.read_text(encoding="utf-8")
    pattern_contract = read_pattern_contract(arena_events_source, errors)
    roles_header_source = WAVE_ROLES_H.read_text(encoding="utf-8")
    roles_cpp_source = WAVE_ROLES_CPP.read_text(encoding="utf-8")
    role_contract = read_role_contract(roles_header_source, roles_cpp_source, errors)
    if role_contract["first_wave"] != ROLE_FIRST_WAVE:
        errors.append(f"Rollen-Director: erste Rollenwelle {role_contract['first_wave']} != {ROLE_FIRST_WAVE}")
    if role_contract["band"] != ROLE_THREAT_BAND_PERMILLE:
        errors.append(f"Rollen-Director: Budgetband {role_contract['band']} != {ROLE_THREAT_BAND_PERMILLE}")
    if role_contract["shares"] != ROLE_THREAT_SHARE_PERMILLE:
        errors.append(f"Rollen-Director: Rollenanteile weichen ab: {role_contract['shares']}")
    if role_contract["caps"] != ROLE_RANGED_CAP_PERMILLE:
        errors.append(f"Rollen-Director: Fernkampf-Obergrenzen weichen ab: {role_contract['caps']}")
    for role in ROLE_NAMES:
        if role_contract["pools"][role] != ROLE_POOLS[role]:
            errors.append(f"Rollen-Director: Pool {role} weicht ab: "
                          + ", ".join(sorted(role_contract["pools"][role] ^ ROLE_POOLS[role])))
    if role_contract["core"] != ROLE_CORE_HORDE:
        errors.append("Rollen-Director: Kern-Horde weicht ab: "
                      + ", ".join(sorted(role_contract["core"] ^ ROLE_CORE_HORDE)))
    if "(Wave - RoleFirstWave) % 3" not in roles_cpp_source:
        errors.append("Rollen-Director: fester 3er-Zyklus fehlt in WS2WaveRoles.cpp")
    if "RoleThreatSharePermille(Role)" not in roles_cpp_source \
            or "ThreatBudgetBandPermille" not in roles_cpp_source:
        errors.append("Rollen-Director: Budgetregeln fehlen in WS2WaveRoles.cpp")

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
    #     horde weights the wave 20 plan (boss-off, 90 s) is 992 entries; a fixed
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
    pulse_config = read_pulse_config(cadence_source, director_source, errors)
    boss_waves = pulse_config["boss_waves"] if pulse_config is not None else {5, 10, 15, 20}
    current_rosters, current_groups = simulate_rosters(enemy_defs, boss_waves, roster_config)
    role_base_rosters, role_base_groups = simulate_rosters(enemy_defs, boss_waves, roster_config,
                                                           with_roles=False)
    boss_off_rosters, boss_off_groups = simulate_rosters(enemy_defs, set(), roster_config)
    previous_rosters, previous_groups = simulate_rosters(enemy_defs, boss_waves, roster_config,
                                                         previous_runtime=True)
    previous_off_rosters, _ = simulate_rosters(enemy_defs, set(), roster_config, previous_runtime=True)
    old_rosters, _ = simulate_rosters(enemy_defs, boss_waves, roster_config, old_runtime=True)
    old_off_rosters, _ = simulate_rosters(enemy_defs, set(), roster_config, old_runtime=True)
    for wave, expected in BASELINE_TRACE_QUEUES.items():
        if len(old_rosters[wave]) != expected:
            errors.append(f"baseline RNG mirror mismatch at wave {wave}: "
                          f"{len(old_rosters[wave])} != recorded {expected}")
    for wave, expected in PREVIOUS_EARLY_QUEUES.items():
        if len(previous_rosters[wave]) != expected:
            errors.append(f"previous TTK roster mismatch at wave {wave}: "
                          f"{len(previous_rosters[wave])} != recorded {expected}")
    if len(previous_off_rosters[20]) != PREVIOUS_WAVE20_BOSS_OFF_QUEUE:
        errors.append(f"previous TTK boss-off wave 20 mismatch: "
                      f"{len(previous_off_rosters[20])} != recorded {PREVIOUS_WAVE20_BOSS_OFF_QUEUE}")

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
    # 9a. Hordenpuls: apply the runtime queue order to the simulated raw wave,
    #     build the real spawn times and derive pulses, pauses, sizes and the
    #     closing melee share from that schedule. No expected pulse table is pinned.
    pulse_rows: list[dict] = []
    if pulse_config is not None:
        defs_by_id = {enemy["id"]: enemy for enemy in enemy_defs}
        normal_waves = [wave for wave in range(1, 21) if wave not in pulse_config["boss_waves"]]

        def is_rule_melee_block(enemy_id: str) -> bool:
            definition = defs_by_id.get(enemy_id, {})
            return (enemy_id not in DIRECT_RANGED and enemy_id not in SUPPORT
                    and not bool(definition.get("fly", False))
                    and definition.get("ai", "") in MELEE_BLOCK_AI)

        for wave in normal_waves:
            raw_queue = current_rosters[wave]
            duration = wave_duration(wave)
            ordered_queue = order_queue_for_pulses(raw_queue, wave, duration, pulse_config, defs_by_id)
            windows = build_pulse_windows(len(ordered_queue), duration, wave, pulse_config)
            times = [scheduled_spawn_time(index, len(ordered_queue), duration, windows,
                                          pulse_config["scheduled_first_max"])
                     for index in range(len(ordered_queue))]
            violations: list[str] = []
            if any(times[i] < times[i - 1] - 1e-6 for i in range(1, len(times))):
                violations.append("Spawn-Zeitplan ist nicht monoton")
            if times and (times[0] < -1e-4 or times[-1] > duration + 1e-4):
                violations.append("Spawn-Zeitplan liegt außerhalb des Wellenfensters")
            pulse_groups = derive_pulses_from_times(times)
            sizes = [len(group) for group in pulse_groups]
            pauses = [times[pulse_groups[i][0]] - times[pulse_groups[i - 1][-1]]
                      for i in range(1, len(pulse_groups))]
            densities: list[float] = []
            for group in pulse_groups:
                span = times[group[-1]] - times[group[0]]
                densities.append(len(group) / span if span > 1e-9 else float("inf"))
            last_group = pulse_groups[-1] if pulse_groups else []
            last_melee = sum(1 for index in last_group if is_rule_melee_block(ordered_queue[index]))
            last_share = last_melee / len(last_group) if last_group else 0.0
            raw_total = len(raw_queue)
            ordered_total = len(ordered_queue)
            raw_ranged, raw_melee = share_counts(raw_queue)
            ordered_ranged, ordered_melee = share_counts(ordered_queue)
            if not raw_queue:
                violations.append("leere Queue")
            if ordered_total != raw_total:
                violations.append(f"Gesamtgegnerzahl ändert sich ({raw_total} -> {ordered_total})")
            if Counter(ordered_queue) != Counter(raw_queue):
                violations.append("Pulsordnung ändert die Gegnerzusammensetzung")
            if (ordered_ranged, ordered_melee) != (raw_ranged, raw_melee):
                violations.append(f"Fernkampfanteil ändert sich ({raw_ranged}/{raw_total} -> "
                                  f"{ordered_ranged}/{ordered_total})")
            if not (2 <= len(pulse_groups) <= 3):
                violations.append(f"{len(pulse_groups)} Schübe statt 2-3")
            for index, pause in enumerate(pauses, start=1):
                if not (pause > PULSE_GAP_SPLIT and pause <= PULSE_PAUSE_MAX_OK):
                    violations.append(f"Pause {index}={pause:.2f} s ist nicht kurz")
            if len(pulse_groups) >= 2:
                for index in range(len(pulse_groups) - 1):
                    if sizes[-1] <= sizes[index]:
                        violations.append(f"letzter Schub ({sizes[-1]}) ist nicht größer als "
                                          f"Schub {index + 1} ({sizes[index]})")
                    if not densities[-1] > densities[index] + 1e-9:
                        violations.append(f"letzter Schub ist nicht dichter als Schub {index + 1}")
            if last_group and last_melee != len(last_group):
                violations.append(f"letzter Schub enthält nur {last_melee}/{len(last_group)} "
                                  "Nahkampfblock-Gegner")
            for violation in violations:
                errors.append(f"Hordenpuls Welle {wave}: {violation}")
            pulse_rows.append({
                "wave": wave, "duration": duration, "pulse_count": len(pulse_groups),
                "pauses": pauses, "sizes": sizes, "densities": densities,
                "last_melee": last_melee, "last_total": len(last_group),
                "last_share": last_share, "raw_total": raw_total, "total": ordered_total,
                "raw_ranged": raw_ranged, "ranged": ordered_ranged,
                "violations": violations,
            })

        # 9b. Laufzeit-Rueckstau: the real beat clock must finish the closing
        #     melee block in waves 9-19 even when every fifth first attempt is
        #     dropped and retried. The new trigger must deliver the whole queue
        #     and keep at least 3 s before the horn for the closing block.
        #     Late waves 16-19 are also checked separately for the two causes:
        #     pure beat throttling (no drops) and repeated unsafe failures on
        #     retries (20 % per attempt, several seeds). Any backlog adds an
        #     error, so the checker exits non-zero.
        backlog_rows: list[dict] = []
        late_backlog_rows: list[dict] = []
        backlog_drop_every = 5
        backlog_tail_margin = 3.0
        backlog_late_margin = 2.0
        backlog_attempt_fail_rate = 0.20
        backlog_retry_seeds = (1, 2, 3, 4, 5)
        for wave in normal_waves:
            if not 9 <= wave <= 19:
                continue
            raw_queue = current_rosters[wave]
            duration = wave_duration(wave)
            ordered_queue = order_queue_for_pulses(raw_queue, wave, duration, pulse_config, defs_by_id)
            windows = build_pulse_windows(len(ordered_queue), duration, wave, pulse_config)
            last_first, last_count, _, _ = windows[-1]
            last_melee = sum(1 for enemy_id in ordered_queue[last_first:]
                             if is_rule_melee_block(enemy_id))
            result = simulate_spawn_beats(ordered_queue, wave, duration, pulse_config,
                                          backlog_drop_every)
            problems = backlog_problems(result, duration, last_count, last_melee,
                                        backlog_tail_margin)
            for problem in problems:
                errors.append(f"Rueckstau Welle {wave}: {problem}")
            backlog_rows.append({
                "wave": wave, "total": result["total"], "released": result["released"],
                "remaining": result["remaining"], "drops": result["drops"],
                "last_released": result["last_released"], "last_count": last_count,
                "last_melee": last_melee, "last_done": result["last_done"],
                "windows": result["window_released"], "problems": problems,
            })
            if 16 <= wave <= 19:
                beat_result = simulate_spawn_beats(ordered_queue, wave, duration,
                                                   pulse_config, drop_every=0)
                beat_problems = backlog_problems(beat_result, duration, last_count,
                                                 last_melee, backlog_tail_margin)
                for problem in beat_problems:
                    errors.append(f"Rueckstau Welle {wave} (Beat-Drosselung): {problem}")
                late_backlog_rows.append({
                    "wave": wave, "total": beat_result["total"],
                    "scenario": "Beat-Takt (0 % Unsafe)",
                    "remaining": beat_result["remaining"],
                    "last_released": beat_result["last_released"], "last_count": last_count,
                    "last_melee": last_melee, "drops": beat_result["drops"],
                    "last_done": beat_result["last_done"], "problems": beat_problems,
                })
                retry_runs = [
                    simulate_spawn_beats(ordered_queue, wave, duration, pulse_config,
                                         drop_every=0,
                                         attempt_fail_rate=backlog_attempt_fail_rate,
                                         seed=seed)
                    for seed in backlog_retry_seeds
                ]
                retry_problems: list[str] = []
                for seed, retry_result in zip(backlog_retry_seeds, retry_runs):
                    seed_problems = backlog_problems(retry_result, duration, last_count,
                                                     last_melee, backlog_late_margin)
                    for problem in seed_problems:
                        retry_problems.append(f"Seed {seed}: {problem}")
                        errors.append(f"Rueckstau Welle {wave} "
                                      f"(Unsafe {backlog_attempt_fail_rate:.0%} je Versuch, "
                                      f"Seed {seed}): {problem}")
                done_values = [run["last_done"] for run in retry_runs]
                worst_done = (None if any(done is None for done in done_values)
                              else max(done_values))
                late_backlog_rows.append({
                    "wave": wave, "total": len(ordered_queue),
                    "scenario": (f"Unsafe {backlog_attempt_fail_rate:.0%} je Versuch "
                                 f"({len(backlog_retry_seeds)} Seeds)"),
                    "remaining": max(run["remaining"] for run in retry_runs),
                    "last_released": min(run["last_released"] for run in retry_runs),
                    "last_count": last_count, "last_melee": last_melee,
                    "drops": sum(run["drops"] for run in retry_runs),
                    "last_done": worst_done, "problems": retry_problems,
                })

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

    # 10b. Horde pass vs the previous TTK stand: the playtest tune keeps the
    #      opening waves 1-4 lighter by design. From wave 9 (first full 60 s
    #      wave) every wave must add more spawns, multi-pack horde arrivals and
    #      core horde than the previous TTK stand; the 60 s ramp must grow at
    #      least 15 % and the campaign at least 5 % overall. No normal wave
    #      spikes over 35 %, and the overall ranged share at least halves.
    previous_total_all = sum(len(previous_rosters[wave]) for wave in range(1, 21))
    current_total_all = sum(len(current_rosters[wave]) for wave in range(1, 21))
    previous_ranged_all = sum(share_counts(previous_rosters[wave])[0] for wave in range(1, 21))
    current_ranged_all = sum(share_counts(current_rosters[wave])[0] for wave in range(1, 21))
    previous_max_share = max(share_counts(previous_rosters[wave])[0] / len(previous_rosters[wave])
                             for wave in range(1, 21))
    current_max_share = max(share_counts(current_rosters[wave])[0] / len(current_rosters[wave])
                            for wave in range(1, 21))
    for wave in range(1, 21):
        previous_queue = previous_rosters[wave]
        current_queue = current_rosters[wave]
        previous_total = len(previous_queue)
        current_total = len(current_queue)
        previous_multi = sum(pack for _, pack in previous_groups[wave] if pack > 1)
        current_multi = sum(pack for _, pack in current_groups[wave] if pack > 1)
        previous_core = sum(1 for enemy_id in previous_queue if enemy_id in KITE_CORE)
        current_core = sum(1 for enemy_id in current_queue if enemy_id in KITE_CORE)
        if wave <= 4:
            if current_total >= previous_total:
                errors.append(f"wave {wave}: playtest opening is not lighter than the previous "
                              f"TTK stand ({previous_total} -> {current_total})")
        elif wave >= 9:
            if current_total <= previous_total:
                errors.append(f"wave {wave}: spawns did not rise ({previous_total} -> {current_total})")
            if current_multi <= previous_multi:
                errors.append(f"wave {wave}: multi-pack horde arrivals did not rise "
                              f"({previous_multi} -> {current_multi})")
            if current_core <= previous_core:
                errors.append(f"wave {wave}: core horde did not rise "
                              f"({previous_core} -> {current_core})")
        elif current_total < previous_total * RAMP_MIN_RELATIVE_SPAWNS:
            errors.append(f"wave {wave}: ramp spawns dropped below "
                          f"{RAMP_MIN_RELATIVE_SPAWNS:.0%} of the previous TTK stand "
                          f"({previous_total} -> {current_total})")
        if (wave not in boss_waves and previous_total > 0
                and current_total / previous_total > MAX_PRESSURE_GROWTH_RATIO + 1e-9):
            errors.append(f"wave {wave}: pressure jumped by "
                          f"{current_total / previous_total:.2f}x (max {MAX_PRESSURE_GROWTH_RATIO:.2f}x)")
    ramp_waves = range(9, 21)
    ramp_previous = sum(len(previous_rosters[wave]) for wave in ramp_waves)
    ramp_current = sum(len(current_rosters[wave]) for wave in ramp_waves)
    if ramp_previous <= 0 or ramp_current / ramp_previous < MIN_RAMP_SPAWN_GROWTH:
        errors.append(f"horde ramp waves 9-20 only rose from {ramp_previous} "
                      f"to {ramp_current} (min {MIN_RAMP_SPAWN_GROWTH:.2f}x)")
    if previous_total_all <= 0 or current_total_all / previous_total_all < MIN_CAMPAIGN_SPAWN_GROWTH:
        errors.append(f"horde pass total spawns only rose from {previous_total_all} "
                      f"to {current_total_all} (min {MIN_CAMPAIGN_SPAWN_GROWTH:.2f}x)")
    old_ranged_all = sum(share_counts(old_rosters[wave])[0] for wave in range(1, 21))
    old_total_all = sum(len(old_rosters[wave]) for wave in range(1, 21))
    old_max_share = max(share_counts(old_rosters[wave])[0] / len(old_rosters[wave])
                       for wave in range(1, 21))
    # Rollenwellen (Kessel/Belagerung) add a small ranged share on purpose.
    # It must stay tiny overall and per wave, far below the 1.1.28 baseline.
    if current_total_all <= 0 or current_ranged_all * 100 > current_total_all * 2:
        errors.append(f"role waves exceed 2% ranged share overall: "
                      f"{current_ranged_all}/{current_total_all}")
    if current_max_share > 0.06 + 1e-9:
        errors.append(f"role waves peak ranged share above 6%: {current_max_share:.1%}")
    if old_ranged_all > 0 and current_ranged_all > old_ranged_all * 0.25:
        errors.append(f"role waves ranged share is not far below the 1.1.28 baseline: "
                      f"{old_ranged_all}/{old_total_all} -> "
                      f"{current_ranged_all}/{current_total_all}")
    if old_max_share > 0 and current_max_share > old_max_share * 0.25 + 1e-9:
        errors.append(f"role waves peak ranged share is not far below the 1.1.28 baseline: "
                      f"{old_max_share:.1%} -> {current_max_share:.1%}")

    # 10c. Wellenmuster: class-share quotas in the real spawn queue. The
    #      simulation mirrors StartWave/PreviewWave + BuildSpawnQueue with the
    #      class predicates and per-mille targets parsed from WS2ArenaEvents.h.
    #      Mixed and boss waves must stay bit-identical to the base roster; every
    #      announced pattern must carry its class in the queue (FERNKAMPF a
    #      clear majority, Swarm a majority, Heavy/Elite clearly in class, Elite a
    #      large class share well above baseline) while the rest of the roster
    #      and the type variety stay in the wave. All arenas run with the
    #      standard event seed 0; extra seeds cover Daily/Endless schedules.
    if "PatternWeightMultiplier" in arena_events_source or "PatternWeightMultiplier" in director_source:
        errors.append("Wellenmuster: feste Gewichtsmultiplikatoren sind noch vorhanden")
    debug_token = "ws2" + "debug"
    if debug_token in director_source.lower():
        errors.append("Wellenmuster: Debug-Schalter stehen noch in WS2WaveDirector.cpp")
    ranged_class = pattern_contract["classes"].get("Ranged", set())
    if ranged_class != DIRECT_RANGED:
        errors.append("Wellenmuster: Ranged-Klasse weicht von DIRECT_RANGED ab: "
                      + ", ".join(sorted(ranged_class ^ DIRECT_RANGED)))
    if "weaver" in ranged_class:
        errors.append("Wellenmuster: weaver zaehlt noch zur Fernkampfklasse")
    for fragment, label in (
        ("PatternAvailabilityMaskForWave", "Verfuegbarkeitsmaske"),
        ("PatternAvailabilityMaskForWave(InWave)", "Maskierung in PreviewWave"),
        ("IsPatternWave(Wave)", "Wellenplan der Musterwellen in StartWave"),
        ("IsPatternWave(InWave)", "Wellenplan der Musterwellen in PreviewWave"),
        ("IsPatternClassEnemy(ActiveWavePattern", "Klassenpruefung im Spawn-Pfad"),
        ("PatternSharePermilleForWave(ActiveWavePattern, Wave)", "Klassenanteil im Spawn-Pfad"),
        ("WS2ArenaEvents::PatternOpeningMinAvailableTypes", "Oeffnungs-Verfuegbarkeit"),
        ("PatternForWave(Wave, EventSeed, StartWaveArenaId, ActivePatternMask)",
         "Musteraufloesung mit Maske in StartWave"),
        ("ARENA PATTERN wave=%d pattern=%s", "Trace-Zeile ARENA PATTERN"),
    ):
        if fragment not in director_source:
            errors.append(f"Wellenmuster: {label} fehlt in WS2WaveDirector.cpp")
    if "PatternSummary(Preview.Pattern)" not in stageone_feel_source:
        errors.append("Wellenmuster: PreviewDetail nutzt nicht WS2ArenaEvents::PatternSummary")
    if "Gemischte Welle" in stageone_feel_source:
        errors.append("Wellenmuster: PreviewDetail enthaelt noch den festen Gemischt-Text")
    try:
        arena_payload = json.loads(ARENAS_JSON.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as exc:
        errors.append(f"Wellenmuster: arenas.json nicht lesbar ({exc})")
        arena_payload = []
    pattern_arenas = sorted({item["id"] for item in arena_payload
                             if isinstance(item, dict) and "id" in item})
    if "kurpark" not in pattern_arenas:
        pattern_arenas = sorted(set(pattern_arenas) | {"kurpark"})
    pattern_seeds = (0, 7, 1984)
    pattern_rows: list[dict] = []
    pattern_stats: dict[str, dict] = {
        name: {"count": 0, "min": 1.0, "max": 0.0, "sum": 0.0, "min_row": None}
        for name in ("Swarm", "Ranged", "Heavy", "Elite")
    }
    pattern_mixed_checked = 0
    for arena_id in pattern_arenas:
        for event_seed in pattern_seeds:
            pat_rosters, pat_picks, pat_groups, pat_info = simulate_pattern_rosters(
                enemy_defs, boss_waves, roster_config, arena_id, event_seed, pattern_contract)
            _, _, pat_base_groups, _ = simulate_pattern_rosters(
                enemy_defs, boss_waves, roster_config, arena_id, event_seed, pattern_contract,
                with_roles=False)
            for wave in range(1, 21):
                row_info = pat_info[wave]
                pattern = row_info["pattern"]
                queue = pat_rosters[wave]
                baseline_queue = current_rosters[wave]
                if pattern != "Mixed":
                    if row_info["event"] != 0 and not is_opening_pattern_wave(wave, pattern_contract):
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave}: "
                                      "Musterwelle traegt zusaetzlich ein Arena-Ereignis")
                    if not is_pattern_wave(wave, pattern_contract):
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave}: "
                                      "Muster auf einer Ereignis-/Boss-/Startwelle")
                if pattern == "Mixed":
                    pattern_mixed_checked += 1
                    if pat_picks[wave] != baseline_queue:
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave}: "
                                      "gemischte Welle weicht von der Basis-Queue ab")
                    continue
                total = len(queue)
                class_entries = row_info["class_entries"]
                share = class_entries / total if total else 0.0
                class_ids = pattern_contract["classes"][pattern]
                available_class_types = sum(
                    1 for enemy in enemy_defs
                    if int(enemy.get("minW", 1)) <= wave and "shardling" not in enemy["id"]
                    and enemy["id"] in class_ids)
                class_types = len({enemy_id for enemy_id in queue if enemy_id in class_ids})
                distinct_types = len(set(queue))
                baseline_types = len(set(baseline_queue))
                baseline_class_entries = sum(1 for enemy_id in baseline_queue if enemy_id in class_ids)
                baseline_share = (baseline_class_entries / len(baseline_queue)
                                  if baseline_queue else 0.0)
                minimum_share = {"Swarm": 0.50, "Ranged": 0.50, "Heavy": 0.38}.get(pattern, 0.0)
                if pattern != "Elite" and share < minimum_share:
                    errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                  f"({pattern}): Klassenanteil {share:.1%} unter "
                                  f"{minimum_share:.0%}")
                if pattern == "Elite":
                    if share < 0.18:
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                      f"(Elite): Klassenanteil {share:.1%} unter 18 %")
                    if baseline_share <= 0.0 or share < baseline_share * 1.20:
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                      f"(Elite): Anteil {share:.1%} nur {share / max(baseline_share, 1e-9):.1f}x "
                                      f"der Basis {baseline_share:.1%}")
                if pattern in ("Swarm", "Ranged", "Heavy"):
                    # Swarm is the broadest baseline class; a 40 % Heavy target can
                    # leave Swarm larger in total, so Heavy only has to stay ahead
                    # of Ranged and Elite. Ranged and Swarm must beat every class.
                    rival_names = (("Ranged", "Elite") if pattern == "Heavy"
                                   else ("Swarm", "Ranged", "Heavy", "Elite"))
                    rival = max(
                        (sum(1 for enemy_id in queue
                             if enemy_id in pattern_contract["classes"][other_name]) / total
                         for other_name in rival_names if other_name != pattern),
                        default=0.0)
                    if rival > share + 1e-9:
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                      f"({pattern}): andere Klasse ({rival:.1%}) groesser als {share:.1%}")
                if class_types < min(2, available_class_types):
                    errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                  f"({pattern}): nur {class_types} Klassentypen in der Queue")
                if distinct_types < max(3, int(baseline_types * 0.75)):
                    errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                  f"({pattern}): Gegnervielfalt {distinct_types} Typen gegenueber "
                                  f"Basis {baseline_types}")
                if total - class_entries <= 0:
                    errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                  f"({pattern}): keine Gegner ausserhalb der Musterklasse")
                if pattern == "Ranged":
                    ranged_entries, _ = share_counts(queue)
                    if ranged_entries != class_entries:
                        errors.append(f"Wellenmuster {arena_id} Seed {event_seed} Welle {wave} "
                                      f"(Ranged): Trace-Zaehlung {ranged_entries} != "
                                      f"Klasseneintraege {class_entries}")
                row = {
                    "arena": arena_id, "seed": event_seed, "wave": wave,
                    "event": PATTERN_EVENT_NAMES[row_info["event"]], "pattern": pattern,
                    "total": total, "class_entries": class_entries, "share": share,
                    "class_types": class_types, "types": distinct_types,
                    "baseline_types": baseline_types, "baseline_share": baseline_share,
                }
                pattern_rows.append(row)
                stats = pattern_stats[pattern]
                stats["count"] += 1
                stats["sum"] += share
                if share < stats["min"]:
                    stats["min"] = share
                    stats["min_row"] = row
                if share > stats["max"]:
                    stats["max"] = share
    for name, stats in pattern_stats.items():
        if stats["count"] == 0:
            errors.append(f"Wellenmuster: keine {name}-Welle in der Simulation")
    if pattern_mixed_checked == 0:
        errors.append("Wellenmuster: keine gemischte Welle in der Simulation")

    # 10d. Rollen-Director: feste Rollenfolge ab W4, Bedrohungsbudget innerhalb
    #      +-5 %, gleiche Eintragszahl/Packs und rollengerechte Gegner. Die
    #      Basis-Queue ohne Rollen liefert das Budget (Summe der Threat-Kosten).
    for fragment, label in (
        ("WS2WaveRoles::ApplyRoleBudget", "ApplyRoleBudget in BuildSpawnQueue"),
        ("WS2WaveRoles::RoleForWave(Wave)", "Rollenfolge in StartWave"),
        ("ROLE wave=%d role=%s", "Trace-Zeile ROLE"),
        ("ActiveWaveRole", "aktive Rolle im Director"),
    ):
        if fragment not in director_source:
            errors.append(f"Rollen-Director: {label} fehlt in WS2WaveDirector.cpp")
    for fragment, label in (
        ("WS2WaveRoles::ComputeSwarmOffset", "Schwarmkraft in UpdateEnemies"),
        ("WS2WaveRoles::IsSwarmAgentType", "Schwarmagent-Markierung beim Spawn"),
        ("SwarmMates.Num() >= 8", "Nachbardeckel 8 fuer Schwarmverhalten"),
        ("SwarmPhase++ & 3", "Round-Robin ein Viertel je Frame"),
        ("Enemy.bSwarmAgent", "Schwarmagent-Zustand"),
    ):
        if fragment not in crowd_source:
            errors.append(f"Rollen-Director: {label} fehlt in WS2Crowd.cpp")
    if "static_cast<uint8>(ActiveWaveRole)" not in director_source or "WaveRoleTag" not in crowd_source:
        errors.append("Rollen-Director: Rollenmarkierung wird nicht an SpawnEnemy uebergeben")

    role_by_id = {enemy["id"]: enemy for enemy in enemy_defs}

    def role_threat(enemy_id: str) -> int:
        return enemy_threat(role_by_id[enemy_id])

    def role_spent(groups: list[tuple[str, int]]) -> int:
        return sum(pack * role_threat(enemy_id) for enemy_id, pack in groups)

    role_rows: list[dict] = []
    for start in range(ROLE_FIRST_WAVE, 20 - 3 + 1):
        window_roles = {role_for_wave(wave) for wave in range(start, start + 4)}
        if window_roles != set(ROLE_NAMES):
            errors.append(f"Rollen-Director: Wellen {start}-{start + 3} decken nicht alle "
                          f"drei Rollen ab ({sorted(r for r in window_roles if r)})")
    for wave in range(ROLE_FIRST_WAVE, 21):
        role = role_for_wave(wave)
        base_groups = role_base_groups[wave]
        groups = current_groups[wave]
        queue = current_rosters[wave]
        base_queue = role_base_rosters[wave]
        if len(queue) != len(base_queue):
            errors.append(f"Rolle Welle {wave}: Eintragszahl aendert sich "
                          f"({len(base_queue)} -> {len(queue)})")
        if [pack for _, pack in groups] != [pack for _, pack in base_groups]:
            errors.append(f"Rolle Welle {wave}: Packfolge aendert sich")
        budget = role_spent(base_groups)
        spent = role_spent(groups)
        band = max(1, (budget * ROLE_THREAT_BAND_PERMILLE) // 1000)
        if abs(spent - budget) > band:
            errors.append(f"Rolle Welle {wave} ({role}): Budget {budget} verlassen, "
                          f"Ist {spent}, Rest {budget - spent} ueber +-{band}")
        role_entries = sum(pack for enemy_id, pack in groups if enemy_id in ROLE_POOLS[role])
        role_threat_spent = sum(pack * role_threat(enemy_id) for enemy_id, pack in groups
                                if enemy_id in ROLE_POOLS[role])
        role_share = role_threat_spent / budget if budget else 0.0
        minimum_role_share = {"Schwarm": 0.50, "Kessel": 0.25, "Belagerung": 0.13}[role]
        if role_share < minimum_role_share:
            errors.append(f"Rolle Welle {wave} ({role}): Rollen-Budgetanteil {role_share:.1%} "
                          f"unter {minimum_role_share:.0%}")
        for enemy_id, pack in groups:
            if enemy_id not in role_by_id:
                errors.append(f"Rolle Welle {wave}: unbekannter Gegner {enemy_id}")
        role_rows.append({
            "wave": wave, "role": role, "budget": budget, "spent": spent,
            "rest": budget - spent, "entries": len(queue),
            "role_entries": role_entries, "role_share": role_share,
            "ranged": sum(1 for enemy_id in queue if enemy_id in DIRECT_RANGED),
        })
    for arena_id in pattern_arenas:
        for event_seed in pattern_seeds:
            pat_rosters, _, pat_groups, _ = simulate_pattern_rosters(
                enemy_defs, boss_waves, roster_config, arena_id, event_seed, pattern_contract)
            pat_base_rosters, _, pat_base_groups, _ = simulate_pattern_rosters(
                enemy_defs, boss_waves, roster_config, arena_id, event_seed, pattern_contract,
                with_roles=False)
            for wave in range(ROLE_FIRST_WAVE, 21):
                budget = role_spent(pat_base_groups[wave])
                spent = role_spent(pat_groups[wave])
                band = max(1, (budget * ROLE_THREAT_BAND_PERMILLE) // 1000)
                if abs(spent - budget) > band:
                    errors.append(f"Rolle {arena_id} Seed {event_seed} Welle {wave}: "
                                  f"Budget {budget} verlassen, Ist {spent}")
                if len(pat_rosters[wave]) != len(pat_base_rosters[wave]):
                    errors.append(f"Rolle {arena_id} Seed {event_seed} Welle {wave}: "
                                  f"Eintragszahl aendert sich")
                if [pack for _, pack in pat_groups[wave]] != [pack for _, pack in pat_base_groups[wave]]:
                    errors.append(f"Rolle {arena_id} Seed {event_seed} Welle {wave}: "
                                  f"Packfolge aendert sich")

    # 11. TTK progression, no late outlier, early wave guard (pistol = standard weapon).
    current_tiers = pistol_tiers_from_json()
    baseline_tiers = {tier: {"damage": damage, "cooldown": cooldown, "pellets": 1}
                      for tier, (damage, cooldown) in BASELINE_PISTOL_TIERS.items()}
    baseline_curve = Curve(BASELINE_HEALTH_BASE, BASELINE_HEALTH_PER_WAVE, horde_late=False)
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
    lines.append("| Welle | Dauer | Picks | Health-Scale | Damage-Scale | Kontakt 3 s (20 Hz / 60 Hz) |")
    lines.append("| ---: | ---: | ---: | ---: | ---: | --- |")
    for wave in (1, 2, 3):
        wave_dps = enemies["walker"]["dmg"] * curve.damage(wave) * CONTACT_MULTIPLIER
        rate20 = contact_pool(wave_dps, CONTACT_SECONDS, 20)
        rate60 = contact_pool(wave_dps, CONTACT_SECONDS, 60)
        lines.append(f"| {wave} | {wave_duration(wave):.0f} s | "
                     f"{roster_picks(wave, wave_duration(wave), 1, roster_config)} | "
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
                 f"({', '.join(f'W{w} {BASELINE_TRACE_QUEUES[w]}' for w in range(1, 6))}) "
                 "und den Stand vor dem Horden-Pass "
                 f"(W1-W3 {PREVIOUS_EARLY_QUEUES[1]}/{PREVIOUS_EARLY_QUEUES[2]}/{PREVIOUS_EARLY_QUEUES[3]}, "
                 f"Boss-off W20 {PREVIOUS_WAVE20_BOSS_OFF_QUEUE}).")
    lines.append("")
    lines.append(f"StandardRosterPicks (aus `WS2WaveCadence.cpp` gelesen): `SoloCount = "
                 f"(Welle <= {roster_config['opening_wave_limit']} ? {roster_config['opening_base']} : "
                 f"{roster_config['regular_base']}) + Welle * {roster_config['picks_per_wave']}`, "
                 f"Wellen auf {roster_config['campaign_waves']} begrenzt, Uhrfaktor "
                 f"`max(1, Dauer / {roster_config['roster_reference_seconds']:.0f} s)` bis "
                 f"{roster_config['final_wave_seconds']:.0f} s. Solo-Picks der Formel: "
                 + ", ".join(f"W{wave} "
                             f"{roster_picks(wave, wave_duration(wave), 1, roster_config)}"
                             for wave in (1, 2, 3, 4, 5, 9, 20))
                 + "; Boss-Wellen nutzen die Begleitung.")
    lines.append("")
    lines.append("Druck = geplante Spawns je nominalem Wellenfenster (`wave_duration`); "
                 "in Boss-Wellen endet die Welle mit dem Boss, die Queue ist seine Begleitung.")
    lines.append("")
    lines.append("### Druck und Alive-Cap")
    lines.append("")
    lines.append("| Welle | Fenster | Spawns vorher | Spawns neu | Faktor | Spawns/s vorher | "
                 "Spawns/s neu | Alive-Cap |")
    lines.append("| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    max_normal_queue = 0
    max_off_queue = 0
    min_melee_share = 1.0
    ranged_shares_new = []
    ranged_shares_previous = []
    ranged_shares_old = []
    wave_rows = []
    for wave in range(1, 21):
        queue = current_rosters[wave]
        old_queue = old_rosters[wave]
        previous_queue = previous_rosters[wave]
        ranged, melee = share_counts(queue)
        old_ranged, _ = share_counts(old_queue)
        previous_ranged, previous_melee = share_counts(previous_queue)
        total = len(queue)
        old_total = len(old_queue)
        previous_total = len(previous_queue)
        pack_arrivals = sum(pack for _, pack in current_groups[wave] if pack > 1)
        previous_pack_arrivals = sum(pack for _, pack in previous_groups[wave] if pack > 1)
        core_arrivals = sum(1 for enemy_id in queue if enemy_id in KITE_CORE)
        previous_core_arrivals = sum(1 for enemy_id in previous_queue if enemy_id in KITE_CORE)
        cap = min(max_alive, max(default_cap, total + header))
        duration = wave_duration(wave)
        max_normal_queue = max(max_normal_queue, total)
        max_off_queue = max(max_off_queue, len(boss_off_rosters[wave]))
        min_melee_share = min(min_melee_share, melee / total)
        ranged_shares_new.append(ranged / total)
        ranged_shares_previous.append(previous_ranged / previous_total)
        ranged_shares_old.append(old_ranged / old_total)
        wave_rows.append({
            "wave": wave, "duration": duration, "previous_total": previous_total,
            "total": total, "ranged": ranged, "old_ranged": old_ranged,
            "previous_ranged": previous_ranged, "melee": melee, "previous_melee": previous_melee,
            "pack_arrivals": pack_arrivals, "previous_pack_arrivals": previous_pack_arrivals,
            "core_arrivals": core_arrivals, "previous_core_arrivals": previous_core_arrivals,
            "cap": cap, "old_total": old_total,
        })
    for row in wave_rows:
        lines.append(f"| {row['wave']} | {row['duration']:.0f} s | {row['previous_total']} | "
                     f"{row['total']} | {row['total'] / row['previous_total']:.2f}x | "
                     f"{row['previous_total'] / row['duration']:.2f} | "
                     f"{row['total'] / row['duration']:.2f} | {row['cap']} |")
    lines.append("")
    lines.append("### Gegnerzusammensetzung pro Welle (Vorher/Nachher)")
    lines.append("")
    lines.append("| Welle | Nahkampf vorher | Nahkampf neu | Kern-Horde vorher | Kern-Horde neu | "
                 "Fernkampf vorher | Fernkampf neu | Fernkampf 1.1.28 | Mehrfach-Pack vorher | "
                 "Mehrfach-Pack neu |")
    lines.append("| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for row in wave_rows:
        lines.append(f"| {row['wave']} | {row['previous_melee']} | {row['melee']} | "
                     f"{row['previous_core_arrivals']} | {row['core_arrivals']} | "
                     f"{row['previous_ranged']} ({row['previous_ranged'] / row['previous_total']:.1%}) | "
                     f"{row['ranged']} ({row['ranged'] / row['total']:.1%}) | "
                     f"{row['old_ranged']} ({row['old_ranged'] / row['old_total']:.1%}) | "
                     f"{row['previous_pack_arrivals']} | {row['pack_arrivals']} |")
    lines.append("")
    totals = {key: sum(row[key] for row in wave_rows) for key in (
        "previous_total", "total", "previous_melee", "melee", "previous_core_arrivals",
        "core_arrivals", "previous_ranged", "ranged", "old_ranged", "previous_pack_arrivals",
        "pack_arrivals", "old_total")}
    previous_max_queue = max(row["previous_total"] for row in wave_rows)
    opening_ratios = [row["total"] / row["previous_total"] for row in wave_rows if row["wave"] <= 4]
    ramp_rows = [row for row in wave_rows if row["wave"] >= 9]
    ramp_ratios = [row["total"] / row["previous_total"] for row in ramp_rows]
    normal_ratios = [row["total"] / row["previous_total"] for row in wave_rows
                     if row["wave"] not in boss_waves]
    ramp_previous = sum(row["previous_total"] for row in ramp_rows)
    ramp_current = sum(row["total"] for row in ramp_rows)
    ramp_previous_core = sum(row["previous_core_arrivals"] for row in ramp_rows)
    ramp_core = sum(row["core_arrivals"] for row in ramp_rows)
    ramp_previous_multi = sum(row["previous_pack_arrivals"] for row in ramp_rows)
    ramp_multi = sum(row["pack_arrivals"] for row in ramp_rows)
    lines.append(f"- Normale Kampagne (mit Bosswellen): {totals['previous_total']} → {totals['total']} Spawns "
                 f"(+{(totals['total'] / totals['previous_total'] - 1) * 100:.1f} %). Öffnungswellen 1-4 "
                 f"sind nach dem Playtest bewusst leichter als der vorherige TTK-Stand (Faktor "
                 f"{min(opening_ratios):.2f}–{max(opening_ratios):.2f}); ab Welle 9 wächst jede Welle "
                 f"(Faktor {min(ramp_ratios):.2f}–{max(ramp_ratios):.2f}; Welle 9-20 zusammen "
                 f"{ramp_previous} → {ramp_current}, +{(ramp_current / ramp_previous - 1) * 100:.1f} %). "
                 f"Normale Wellen bleiben unter der Obergrenze {MAX_PRESSURE_GROWTH_RATIO:.2f}x "
                 f"(max. {max(normal_ratios):.2f}x). Max. Queue {max_normal_queue} (vorher "
                 f"{previous_max_queue}), Alive-Cap hoechstens "
                 f"{min(max_alive, max(default_cap, max_normal_queue + header))}; "
                 f"MaxAliveCap {max_alive}.")
    lines.append(f"- Variante ohne Bosse (Welle 20 90 s, volle Queue): max. Queue {max_off_queue} "
                 f"(vorher {len(previous_off_rosters[20])}), Alive-Cap "
                 f"{min(max_alive, max(default_cap, max_off_queue + header))} < MaxAliveCap "
                 f"{max_alive}. Alle Wellen halten Queue + {header} <= {max_alive}.")
    lines.append(f"- Fernkampf-Anteil normale Kampagne: {totals['previous_ranged']} "
                 f"({totals['previous_ranged'] / totals['previous_total']:.2%}) → "
                 f"{totals['ranged']} ({totals['ranged'] / totals['total']:.2%}) Spawns; hoechster "
                 f"Wellenanteil {max(ranged_shares_previous):.1%} → {max(ranged_shares_new):.1%}; "
                 f"alte Vergleichssimulation (Gewichte/Packs 1.1.28): Wellenanteil "
                 f"{min(ranged_shares_old):.1%}-{max(ranged_shares_old):.1%}; jede Welle mindestens "
                 "20 % relativ niedriger als diese Vergleichslage; Rollenwellen halten insgesamt "
                 "hoechstens 2 % und je Welle hoechstens 6 % Fernkampfanteil.")
    lines.append(f"- Nahkampf-Horden: mindestens {min_melee_share:.1%} aller Spawns in jeder Welle "
                 f"(ohne reine Unterstuetzer); Kern-Horde (Laeufer/Brut/Schlurfer) "
                 f"{totals['previous_core_arrivals']} → {totals['core_arrivals']} "
                 f"(+{(totals['core_arrivals'] / totals['previous_core_arrivals'] - 1) * 100:.1f} %); "
                 f"Mehrfach-Pack-Spawns {totals['previous_pack_arrivals']} → {totals['pack_arrivals']} "
                 f"({totals['pack_arrivals'] / totals['total']:.1%} aller Spawns). Ab Welle 9 hat jede "
                 f"Welle mehr Spawns, Kern-Horde und Mehrfach-Pack als der vorherige TTK-Stand "
                 f"(Kern-Horde W9-20 {ramp_previous_core} → {ramp_core}, Mehrfach-Pack "
                 f"{ramp_previous_multi} → {ramp_multi}).")
    pinned_packs_text = ", ".join(f"`{enemy_id}={pack}`" for enemy_id, pack in sorted(PINNED_ACTIVE_PACKS.items()))
    lines.append(f"- Packs: Daten {pinned_packs_text}, alle anderen 1. Jede der 20 Wellen wurde "
                 "mit genau der Daten-Packgroesse expandiert; kleinstes und groesstes beobachtetes "
                 "Pack stimmt mit der Tabelle ueberein. Laufzeit liest `Def.Pack` direkt, ohne "
                 "ID-Sonderfall und ohne Zufallspack.")
    lines.append("")
    lines.append("## Wellenmuster: Klassenanteile in der echten Spawn-Queue")
    lines.append("")
    lines.append("Spiegel von `StartWave`/`PreviewWave` + `BuildSpawnQueue`: Picks mit "
                 "`FWaveRng(1984)` und je einem RNG-Aufruf pro Pick wie zur Laufzeit, "
                 "Ereignis-Seeds " + ", ".join(str(seed) for seed in pattern_seeds)
                 + ", Arenen " + ", ".join(f"`{arena}`" for arena in pattern_arenas)
                 + ". Klassenpraedikate, Wellenplan und Zielanteile werden aus "
                 "`WS2ArenaEvents.h` gelesen. Gerade Wellen tragen Arena-Ereignisse. "
                 f"Oeffnungswellen {pattern_contract['first_wave']}-{pattern_contract['opening_last_wave']} "
                 "tragen Muster nur fuer PANZER/FERNKAMPF (mind. "
                 f"{pattern_contract['opening_min_types']} freigeschalteter Typ); Welle 4 bleibt gemischt. "
                 f"Ungerade Wellen ab Welle {pattern_contract['regular_first_wave']} tragen alle Klassen "
                 f"(mind. {pattern_contract['min_types']} Typen). Nur die Oeffnungswelle 2 kann "
                 "zusaetzlich ein Arena-Ereignis tragen; ab Welle 7 tragen Musterwellen kein Ereignis. "
                 "`EliteAlarm` ergaenzt sein Pack wie im Code.")
    lines.append("")
    lines.append(f"- Gemischte, Ereignis- und Bosswellen: {pattern_mixed_checked} Faelle geprueft, "
                 "alle bitgleich zur Basis-Queue (gleiche Picks, gleiche Packs, gleicher RNG-Stand); "
                 "Wellen 1 und 4 bleiben unveraendert.")
    lines.append("- Verfuegbarkeit: auf den Oeffnungswellen "
                 f"{pattern_contract['first_wave']}-{pattern_contract['opening_last_wave']} werden nur "
                 "PANZER/FERNKAMPF angekuendigt, sobald mindestens "
                 f"{pattern_contract['opening_min_types']} Typ der Klasse freigeschaltet ist; ab Welle "
                 f"{pattern_contract['regular_first_wave']} braucht jede Klasse mindestens "
                 f"{pattern_contract['min_types']} freigeschaltete Typen. Sonst bleibt die Welle `GEMISCHT`.")
    lines.append(f"- Zielanteile: SCHWARM {pattern_contract['shares'].get('Swarm', 0)}‰, "
                 f"FERNKAMPF {pattern_contract['shares'].get('Ranged', 0)}‰ "
                 f"(Oeffnung W3 kalibriert auf {pattern_contract['ranged_opening_share']}‰), "
                 f"PANZER {pattern_contract['shares'].get('Heavy', 0)}‰ "
                 f"(Oeffnung W2 kalibriert auf {pattern_contract['heavy_opening_share']}‰), "
                 f"ELITE {pattern_contract['shares'].get('Elite', 0)}‰.")
    lines.append("")
    lines.append("| Muster | Faelle | Min-Anteil | Ø-Anteil | Max-Anteil | Ziel (‰) |")
    lines.append("| --- | ---: | ---: | ---: | ---: | ---: |")
    for name in ("Swarm", "Ranged", "Heavy", "Elite"):
        stats = pattern_stats[name]
        if stats["count"]:
            lines.append(f"| {name} | {stats['count']} | {stats['min']:.1%} | "
                         f"{stats['sum'] / stats['count']:.1%} | {stats['max']:.1%} | "
                         f"{pattern_contract['shares'].get(name, 0)} |")
        else:
            lines.append(f"| {name} | 0 | - | - | - | {pattern_contract['shares'].get(name, 0)} |")
    lines.append("")
    lines.append("Kleinste beobachtete Anteile:")
    lines.append("")
    for name in ("Swarm", "Ranged", "Heavy", "Elite"):
        row = pattern_stats[name]["min_row"]
        if row:
            lines.append(f"- {name}: {row['share']:.1%} ({row['class_entries']}/{row['total']}) "
                         f"in `{row['arena']}` Welle {row['wave']} (Seed {row['seed']}, "
                         f"Ereignis {row['event']}); {row['types']} Gegnertypen in der Queue, "
                         f"davon {row['class_types']} Klassentypen; Basis {row['baseline_types']} Typen.")
    lines.append("")
    lines.append("FERNKAMPF-Wellen (Standard-Seed 0, alle Arenen):")
    lines.append("")
    lines.append("| Arena | Welle | Ereignis | Einträge | Fernkämpfer | Anteil | Typen |")
    lines.append("| --- | ---: | --- | ---: | ---: | ---: | ---: |")
    for row in pattern_rows:
        if row["seed"] == 0 and row["pattern"] == "Ranged":
            lines.append(f"| `{row['arena']}` | {row['wave']} | {row['event']} | {row['total']} | "
                         f"{row['class_entries']} | {row['share']:.1%} | {row['types']} |")
    lines.append("")
    lines.append("Laufzeitbeleg: dieselben Werte stehen nach dem Lauf als additive Trace-Zeile "
                 "`ARENA PATTERN wave=... pattern=... sharePermille=... classEntries=... total=... mask=...` "
                 "und in `COMBAT ROSTER wave=... ranged=... total=...` im Kampagnen-Trace; "
                 "die Spawn-Queue ist die echte Queue aus `BuildSpawnQueue`.")
    lines.append("")
    lines.append("## Rollen-Director und Bedrohungsbudget")
    lines.append("")
    if not role_rows:
        lines.append("Nicht geprüft: keine Rollendaten vorhanden.")
    else:
        max_rest = max(abs(row["rest"]) / row["budget"] if row["budget"] else 0.0
                       for row in role_rows)
        lines.append("Feste Rollenfolge ab Welle 4: SCHWARM, KESSEL, BELAGERUNG im Wechsel "
                     "(jede Rolle mindestens einmal in vier aufeinanderfolgenden Wellen). "
                     "Das Bedrohungsbudget ist die Summe der Threat-Kosten der Basis-Queue "
                     "(`max(1, floor(0.5*HP + 2*DMG + 3*Rüstung + 0.5))`). Die Rolle darf Typen "
                     "innerhalb gleicher authored Packgroesse und gleicher Musterklasse tauschen; "
                     "Eintragszahl, Packs und mindestens ein Vertreter jeder Basisart bleiben "
                     "erhalten. Der Rollenanteil ist der Anteil der Rollengegner am Budget.")
        lines.append("")
        lines.append("| Welle | Rolle | Budget | Ist | Rest | Einträge | Rollen-Budgetanteil | Fernkampf |")
        lines.append("| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |")
        for row in role_rows:
            lines.append(f"| {row['wave']} | {row['role']} | {row['budget']} | {row['spent']} | "
                         f"{row['rest']:+d} | {row['entries']} | {row['role_share']:.1%} | {row['ranged']} |")
        lines.append("")
        lines.append(f"Groesste Budgetabweichung: {max_rest:.1%} (Grenze "
                     f"{ROLE_THREAT_BAND_PERMILLE / 10:.0f} %). Alle Muster-/Arena-/Seed-Kombinationen "
                     "halten Budget, Eintragszahl und Packfolge ebenfalls ein.")
    lines.append("")
    lines.append("## Hordenpuls: echte Spawn-Reihenfolge und Pulsregeln je normaler Welle")
    lines.append("")
    if pulse_config is None or not pulse_rows:
        lines.append("Nicht prüfbar: Die Pulsquellen in `WS2WaveCadence.cpp`/`WS2WaveDirector.cpp` "
                     "sind nicht lesbar; Fehler stehen unter Ergebnis.")
    else:
        boss_text = ", ".join(str(wave) for wave in sorted(pulse_config["boss_waves"]))
        lines.append("Simulierte `BuildSpawnQueue`-Queue, geordnet mit `OrderQueueForPulses`, "
                     "geparste Puls-Konstanten aus `WS2WaveCadence.cpp` und gespiegelter "
                     "`ScheduledSpawnTime`. Pulse, Pausen, Dichten und Nahkampfanteile werden aus "
                     "dem Spawn-Zeitplan abgeleitet, nicht aus einer Erwartungstabelle. "
                     f"Bosswellen ({boss_text}) sind ausgenommen. Nahkampfblock = Boden-Gegner mit "
                     f"Nahkampf-KI ({', '.join(sorted(MELEE_BLOCK_AI))}) laut `enemies.json`.")
        lines.append("")
        lines.append("| Welle | Fenster | Pulse | Pausen (s) | Schübe | Dichte (Gegner/s) | "
                     "Nahkampf letzter Schub | Gesamt vorher/nachher | Fernkampf vorher/nachher | Regel |")
        lines.append("| ---: | ---: | ---: | --- | --- | --- | --- | --- | --- | --- |")
        for row in pulse_rows:
            pauses_text = ", ".join(f"{pause:.2f}" for pause in row["pauses"]) or "-"
            sizes_text = " / ".join(str(size) for size in row["sizes"]) or "-"
            density_text = " / ".join(f"{density:.2f}" for density in row["densities"]) or "-"
            last_text = f"{row['last_melee']}/{row['last_total']} ({row['last_share']:.1%})"
            raw_share = row["raw_ranged"] / row["raw_total"] if row["raw_total"] else 0.0
            new_share = row["ranged"] / row["total"] if row["total"] else 0.0
            ranged_text = f"{row['raw_ranged']} ({raw_share:.1%}) / {row['ranged']} ({new_share:.1%})"
            rule_text = "OK" if not row["violations"] else "; ".join(row["violations"])
            lines.append(f"| {row['wave']} | {row['duration']:.0f} s | {row['pulse_count']} | "
                         f"{pauses_text} | {sizes_text} | {density_text} | {last_text} | "
                         f"{row['raw_total']} / {row['total']} | {ranged_text} | {rule_text} |")
        lines.append("")
        if pulse_rows:
            pulse_counts: dict[int, list[int]] = {}
            for row in pulse_rows:
                pulse_counts.setdefault(row["pulse_count"], []).append(row["wave"])
            count_text = "; ".join(
                f"{count} Pulse in Welle {format_wave_ranges(waves)}"
                for count, waves in sorted(pulse_counts.items()))
            all_pauses = [pause for row in pulse_rows for pause in row["pauses"]]
            pause_text = f"{min(all_pauses):.2f}-{max(all_pauses):.2f} s" if all_pauses else "-"
            all_larger = all(row["pulse_count"] >= 2 and
                             all(row["sizes"][-1] > size for size in row["sizes"][:-1])
                             for row in pulse_rows)
            all_denser = all(row["pulse_count"] >= 2 and
                             all(row["densities"][-1] > density for density in row["densities"][:-1])
                             for row in pulse_rows)
            all_melee_ok = all(row["last_melee"] == row["last_total"] for row in pulse_rows)
            all_invariant = all(row["raw_total"] == row["total"] and
                                row["raw_ranged"] == row["ranged"] for row in pulse_rows)
            count_ok = all(2 <= row["pulse_count"] <= 3 for row in pulse_rows)
            pauses_ok = all(all(PULSE_GAP_SPLIT < pause <= PULSE_PAUSE_MAX_OK
                                for pause in row["pauses"]) for row in pulse_rows)
            min_share = min(row["last_share"] for row in pulse_rows)
            max_share = max(row["last_share"] for row in pulse_rows)
            lines.append(f"- Geprüft: {len(pulse_rows)} normale Wellen; {count_text}; "
                         f"Pausen {pause_text}; Pulszahl-Regel: {'OK' if count_ok else 'FEHLER'}; "
                         f"Pausen-Regel: {'OK' if pauses_ok else 'FEHLER'}.")
            lines.append(f"- Letzter Schub: Nahkampfanteil {min_share:.1%}-{max_share:.1%}; "
                         f"größer als frühere Schübe in allen Wellen: {'ja' if all_larger else 'nein'}; "
                         f"dichter in allen Wellen: {'ja' if all_denser else 'nein'}; "
                         f"Nahkampfblock-Regel: {'OK' if all_melee_ok else 'FEHLER'}; "
                         f"Gesamt/Fernkampf unverändert: {'ja' if all_invariant else 'nein'}.")
            lines.append(f"- Gelesene Cadence: Pulszahlen Welle <= {pulse_config['pulse_threshold']} = "
                         f"{pulse_config['pulse_low']}, sonst {pulse_config['pulse_high']}; Schubanteile "
                         f"{pulse_config['share2']:.2f} / {pulse_config['share3_first']:.2f}+"
                         f"{pulse_config['share3_second']:.2f} (W20 Nicht-Boss "
                         f"{pulse_config['final_share3_first']:.2f}+"
                         f"{pulse_config['final_share3_second']:.2f}); Pausenziel "
                         f"{pulse_config['pause_duration_share']:.2f} der Dauer, begrenzt auf "
                         f"{pulse_config['pause_min']:.2f}-{pulse_config['pause_max']:.2f} s; "
                         f"Nahkampf-KI: {', '.join(sorted(pulse_config['melee_ai']))}; "
                         f"Flieger ausgeschlossen: {'ja' if pulse_config['excludes_fly'] else 'nein'}; "
                         f"Catch-up: {pulse_config['beat_base']}/{pulse_config['beat_alt']}er-Beat, "
                         f"{pulse_config['catchup_cap']}er-Kappe, Vorlauf "
                         f"{pulse_config['spawn_warning_lead']:.2f}/{pulse_config['catchup_warning_lead']:.2f} s.")
            if backlog_rows:
                lines.append("")
                lines.append("### Laufzeit-Rückstau: volle Lieferung trotz verworfener Erstversuche")
                lines.append("")
                lines.append("Simulierte `TickSpawnBeat`-Takte (60 Hz) mit den gelesenen Warnvorläufen, "
                             "Catch-up-Beats und Retry-Abständen. Jeder fünfte Queue-Eintrag (20 %) "
                             "wird beim ersten Versuch verworfen und im nächsten Beat wiederholt. "
                             "Geprüft: kein Rest, voller letzter Block, größer als frühere Schübe, "
                             f"100 % Nahkampf und Ende mindestens {backlog_tail_margin:.0f} s vor dem Abpfiff.")
                lines.append("")
                lines.append("| Welle | Queue | Spawns | Rest | Drops | Letzter Block ist/Plan | "
                             "Nahkampf | Ende letzter Block (s) | Reserve bis Abpfiff (s) | Regel |")
                lines.append("| ---: | ---: | ---: | ---: | ---: | --- | --- | ---: | ---: | --- |")
                for row in backlog_rows:
                    done = row["last_done"]
                    done_text = f"{done:.3f}" if done is not None else "-"
                    reserve_text = (f"{wave_duration(row['wave']) - done:.3f}"
                                    if done is not None else "-")
                    rule_text = "OK" if not row["problems"] else "; ".join(row["problems"][:4])
                    if len(row["problems"]) > 4:
                        rule_text += f" (+{len(row['problems']) - 4} weitere)"
                    lines.append(f"| {row['wave']} | {row['total']} | {row['released']} | "
                                 f"{row['remaining']} | {row['drops']} | "
                                 f"{row['last_released']}/{row['last_count']} | "
                                 f"{row['last_melee']}/{row['last_count']} | "
                                 f"{done_text} | {reserve_text} | {rule_text} |")
                all_backlog_ok = all(not row["problems"] for row in backlog_rows)
                lines.append("")
                lines.append(f"- Rückstau-Prüfung Wellen 9-19 (normale Timer-Wellen): "
                             f"{len(backlog_rows)} Wellen, Rest 0 in "
                             f"{sum(1 for row in backlog_rows if row['remaining'] == 0)}/{len(backlog_rows)}, "
                             f"letzter Block voll in "
                             f"{sum(1 for row in backlog_rows if row['last_released'] == row['last_count'])}/{len(backlog_rows)}: "
                             f"{'OK' if all_backlog_ok else 'FEHLER'}.")
            if late_backlog_rows:
                lines.append("")
                lines.append("### Späte Wellen 16-19: Beat-Drosselung und mehrfache Unsafe-Retries")
                lines.append("")
                lines.append("Gleiche 60-Hz-Simulation. **Beat-Takt**: keine Unsafe-Drops, geprüft wird "
                             "die reine Beat-Drosselung samt Catch-up "
                             f"(Reserve >= {backlog_tail_margin:.0f} s). **Unsafe-Retries**: "
                             f"{backlog_attempt_fail_rate:.0%} Fehler je Versuch, auch bei Wiederholungen, "
                             f"über {len(backlog_retry_seeds)} feste Seeds; gezeigt wird der schlechteste "
                             f"Lauf und die Drop-Summe (Reserve >= {backlog_late_margin:.0f} s). Jeder "
                             "Rückstau, ein unvollständiger letzter Block oder ein Ende nach dem Abpfiff "
                             "lässt den Check fehlschlagen.")
                lines.append("")
                lines.append("| Welle | Queue | Szenario | Rest | Letzter Block ist/Plan | "
                             "Nahkampf | Drops | Ende letzter Block (s) | Reserve bis Abpfiff (s) | Regel |")
                lines.append("| ---: | ---: | --- | ---: | --- | --- | ---: | ---: | ---: | --- |")
                for row in late_backlog_rows:
                    done = row["last_done"]
                    done_text = f"{done:.3f}" if done is not None else "-"
                    reserve_text = (f"{wave_duration(row['wave']) - done:.3f}"
                                    if done is not None else "-")
                    rule_text = "OK" if not row["problems"] else "; ".join(row["problems"][:4])
                    if len(row["problems"]) > 4:
                        rule_text += f" (+{len(row['problems']) - 4} weitere)"
                    lines.append(f"| {row['wave']} | {row['total']} | {row['scenario']} | "
                                 f"{row['remaining']} | "
                                 f"{row['last_released']}/{row['last_count']} | "
                                 f"{row['last_melee']}/{row['last_count']} | "
                                 f"{row['drops']} | {done_text} | {reserve_text} | {rule_text} |")
                late_ok = sum(1 for row in late_backlog_rows if not row["problems"])
                late_full = sum(1 for row in late_backlog_rows
                                if row["last_released"] == row["last_count"])
                lines.append("")
                lines.append(f"- Rückstau-Prüfung späte Wellen 16-19 (Beat-Takt + Unsafe-Retries): "
                             f"{late_ok}/{len(late_backlog_rows)} Szenarien OK, Rest 0 in "
                             f"{sum(1 for row in late_backlog_rows if row['remaining'] == 0)}/"
                             f"{len(late_backlog_rows)}, letzter Block voll in {late_full}/"
                             f"{len(late_backlog_rows)}: "
                             f"{'OK' if late_ok == len(late_backlog_rows) else 'FEHLER'}.")
    lines.append("")
    lines.append("## Wellen 1-20: Zeit bis zum Kill (Dienstpistole T3 = Standardwaffe)")
    lines.append("")
    lines.append("TTK ohne Crit/Boni, Rüstung mit 15-%-Untergrenze. "
                 "Ausgangslage: alte Daten 1.1.28 (Pistole T3 34 Schaden / 0,5 s, "
                 "HP 1,22 + 0,18 je Welle). Ab Welle 13 erhalten Horden-Typen "
                 "mit Basis-HP <= 100 zusaetzlich +5 % HP je Welle (Welle 20: +40 %); "
                 "ab Welle 16 kommt ein Spaet-Schub von +2,44 % je Welle dazu "
                 "(Welle 20: +12,2 %). Schwere Einzelziele bleiben auf der Basiskurve.")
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
                     "gesetzt, die Wellen-Picks folgen der aus WS2WaveCadence.cpp gelesenen "
                     "StandardRosterPicks-Formel, die Öffnungswellen 1-4 sind nach dem Playtest "
                     "leichter als der vorherige TTK-Stand, ab Welle 9 hat jede Welle mehr Spawns, "
                     "mehr Mehrfach-Pack-Horden und mehr Kern-Horde als der vorherige TTK-Stand "
                     "(normale Wellen maximal 1,35x, Welle 9-20 zusammen mindestens +15 %), der "
                     "Fernkampf-Anteil bleibt klar unter der 1.1.28-Vergleichslage (Rollenwellen "
                     "hoechstens 2 % gesamt, 6 % je Welle), Nahkampf-Horden stellen in jeder Welle "
                     "die Mehrheit, die Pulsordnung hält normale Wellen in 2-3 Schüben mit kurzen Pausen "
                     "und einem dichten Nahkampfblock am Ende, ohne Gesamtgegnerzahlen oder "
                     "Fernkampfanteil zu verändern, der Laufzeit-Rückstau-Test liefert Wellen 9-19 auch "
                     "bei 20 % verworfenen Erstversuchen vollständig mit vollem, größerem Nahkampfblock, "
                     "in Wellen 16-19 bleibt der letzte Schub auch bei reiner Beat-Drosselung und bei "
                     "20 % Unsafe-Fehlern je Versuch über mehrere Seeds vollständig innerhalb der "
                     "Wellenzeit, die Musterwellen treffen ihre angekuendigten Klassenanteile "
                     "an der echten Spawn-Queue (Oeffnungswellen 2-3 nur PANZER/FERNKAMPF mit mind. "
                     "1 Typ, Welle 4 gemischt, ungerade Wellen ab Welle 7 alle Klassen mit mind. 2 Typen, "
                     "FERNKAMPF mindestens 50 % Fernkaempfer, Schwarm Mehrheit, Panzer/Elite klar in Klasse, "
                     "Elite ueber Basis, gemischte Wellen bitgleich), "
                     "und die Dienstpistole bleibt mit "
                     f"{MAX_TTK_OUTLIER:.0f} s/{WAVE_TIER_TTK_MAX:.0f} s ohne TTK-Ausreißer.")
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
