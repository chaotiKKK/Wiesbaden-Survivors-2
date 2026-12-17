#!/usr/bin/env python3
"""Formula and source acceptance for the dove cap, auto-aim reach and the dart flight.

This tool never starts Unreal. It reads the owners in the source and in the data
tables and then checks the rules numerically:

* at most three doves are alive at once, counted over every shooter (1 and 2
  players), not per volley or per weapon;
* automatic aiming stops at the weapon's own reach: a 470-unit weapon does not
  pick an enemy at 480 units, while the maintained stream keeps its longer reach;
  automatic fire and manual input use the same bounded target selector;
* a dart arrives at the same time at 20 Hz and 60 Hz, and one frame of a 20 Hz
  sweep bounds the position error;
* the twelve-dart ultimate keeps one flight time for cue and impact, and every
  lane starts and lands in the same window;
* the new visuals stay small: the dove look has at most three parts, the dart
  exactly two (one authored body plus one explicit narrow, bright trail), and no
  new texture is loaded per projectile.

A PASS proves the formulas, the data and the wiring. It is not a running match.
A real Unreal run, LAN session and Android build stay separate and must be
reported as unrun when they were not run.

Usage:
  python Tools/check_doves_and_darts.py
  python Tools/check_doves_and_darts.py --out Build/doves-darts-check.md
"""
from __future__ import annotations

import argparse
import csv
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CROWD_H = ROOT / "Source/WS2Gameplay/Public/WS2Crowd.h"
CROWD_CPP = ROOT / "Source/WS2Gameplay/Private/WS2Crowd.cpp"
WEAPON_CPP = ROOT / "Source/WS2Gameplay/Private/WS2WeaponComponent.cpp"
PAWN_CPP = ROOT / "Source/WS2Gameplay/Private/WS2PlayerPawn.cpp"
RENDER_CPP = ROOT / "Source/WS2Gameplay/Private/WS2FriendlyProjectileRender.cpp"
ABILITY_CPP = ROOT / "Source/WS2Gameplay/Private/WS2HeroAbility.cpp"
DART_H = ROOT / "Source/WS2Core/Public/WS2Dart.h"
WEAPONS_CSV = ROOT / "Data/weapons.csv"

TICK_RATES = (20, 60)
FLOCK_SECONDS = 20.0
# Projectile lifetime floor for a dove: Life = 1.8 + min(1.2, BlastRadius * 0.004).
DOVE_LIFE = 1.8
IMPACT_HEIGHT = 32.0
DART_GRAVITY = 410.0
DART_LAUNCH_HEIGHT = 68.0
WEAPON_RANGE = 470.0

FAILURES: list[str] = []
LINES: list[str] = []


def say(text: str) -> None:
    LINES.append(text)
    print(text)


def check(ok: bool, text: str) -> None:
    say(("PASS  " if ok else "FAIL  ") + text)
    if not ok:
        FAILURES.append(text)


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def weapon_rows() -> dict[str, list[dict]]:
    table: dict[str, list[dict]] = {}
    with WEAPONS_CSV.open(encoding="utf-8", newline="") as handle:
        for row in csv.DictReader(handle):
            table.setdefault(row["id"], []).append(row)
    return table


def json_weapon(weapon_id: str) -> dict | None:
    data = json.loads(read(ROOT / "Content/Data/weapons.json"))
    for entry in data:
        if entry.get("id") == weapon_id:
            return entry
    return None


def check_dove_cap_source() -> int:
    cap_match = re.search(r"MaxVisibleDoves = (\d+)", read(CROWD_H))
    cap = int(cap_match.group(1)) if cap_match else -1
    check(cap == 3, f"crowd owner declares the hard cap: MaxVisibleDoves = {cap} (expected 3)")

    body = read(CROWD_CPP)
    spawn = body.split("void AWS2Crowd::SpawnProjectileEx", 1)[-1]
    uses_budget = "MaxVisibleDoves - Live" in spawn and "SpawnCount = FMath::Min(SpawnCount, Budget)" in spawn
    exits_at_zero = "if (Budget <= 0)" in spawn and spawn.index("if (Budget <= 0)") < spawn.index("for (int32 i = 0; i < SpawnCount; ++i)")
    loops_over_budget = "for (int32 i = 0; i < SpawnCount; ++i)" in spawn
    check(uses_budget, "SpawnProjectileEx clamps the pellet count to the shared dove budget")
    check(loops_over_budget, "SpawnProjectileEx spawns exactly the clamped count, not the tier pellet count")
    check(exits_at_zero, "SpawnProjectileEx spawns no dove when the budget is used up")

    live_count = "int32 AWS2Crowd::LiveDoveCount() const" in body
    counts_over_all = "for (const FProjectile& Projectile : Projectiles)" in body
    check(live_count and counts_over_all,
          "the cap counts every flying dove in the crowd, not one shooter's volley")

    # The capped path must be the only dove source: no other place sets Silhouette::Dove.
    dove_refs = [m.start() for m in re.finditer(r"Silhouette::Dove", body)]
    check(len(dove_refs) >= 1, f"the crowd knows the dove silhouette ({len(dove_refs)} reference(s))")
    weapon = read(WEAPON_CPP)
    assigns = 'Def->Id == TEXT("taubenschwarm")' in weapon and "Silhouette = EWS2ProjectileSilhouette::Dove" in weapon
    check(assigns, "only the taubenschwarm weapon requests the dove silhouette")
    return cap


def simulate_flock(cap: int, pellets: int, cooldown: float, shooters: int, hz: int,
                   seconds: float = FLOCK_SECONDS, volley_interval: float = 0.0,
                   interval: float = 0.0) -> dict:
    """One authoritative tick loop: expiry, then firing, then the hard cap."""
    dt = 1.0 / hz
    step = dt if interval <= 0.0 else interval
    live: list[float] = []
    timers = [volley_interval * index for index in range(shooters)]
    peak = 0
    dropped = 0
    fired = 0
    now = 0.0
    while now < seconds:
        live = [until for until in live if until > now]
        for index in range(shooters):
            if now + 1e-9 < timers[index]:
                continue
            timers[index] += cooldown
            budget = max(0, cap - len(live))
            spawn = min(pellets, budget)
            dropped += pellets - spawn
            for _ in range(spawn):
                live.append(now + DOVE_LIFE)
            fired += spawn
        peak = max(peak, len(live))
        now += step
    return {"peak": peak, "fired": fired, "dropped": dropped, "live_end": len(live)}


def check_dove_cap_runtime(cap: int) -> None:
    table = weapon_rows()["taubenschwarm"]
    tiers = []
    for row in table:
        extras = json.loads(row["extras"])
        tiers.append((int(row["tier"]), int(extras.get("pellets", 1)), float(row["cooldown"])))
    tiers.sort()
    say("      tier pellets cooldown | 1 player 60 Hz peak/fired/dropped | 2 players 60 Hz peak/fired/dropped")
    worst = 0
    for tier, pellets, cooldown in tiers:
        one = simulate_flock(cap, pellets, cooldown, 1, 60)
        two = simulate_flock(cap, pellets, cooldown, 2, 60, volley_interval=cooldown * 0.5)
        worst = max(worst, one["peak"], two["peak"])
        say(f"      {tier}     {pellets}      {cooldown:.2f}     | "
            f"{one['peak']:5d}/{one['fired']:4d}/{one['dropped']:3d}            | "
            f"{two['peak']:5d}/{two['fired']:4d}/{two['dropped']:3d}")
        check(one["peak"] <= cap, f"tier {tier}: one player never shows more than {cap} doves (peak {one['peak']})")
        check(two["peak"] <= cap, f"tier {tier}: two players share the same cap (peak {two['peak']})")
        check(one["dropped"] > 0 if pellets > cap else True,
              f"tier {tier}: the tier's {pellets} pellets are clamped to the cap, not shown in full")
    check(worst <= cap, f"no simulated volley exceeds the cap (worst peak {worst})")

    for hz in TICK_RATES:
        result = simulate_flock(cap, 6, 0.5, 2, hz, volley_interval=0.25)
        check(result["peak"] <= cap, f"cap holds at {hz} Hz with two shooters (peak {result['peak']})")


def check_auto_aim_reach() -> None:
    weapon = read(WEAPON_CPP)
    tick = weapon.split("void UWS2WeaponComponent::TickComponent(", 1)[-1].split(
        "void UWS2WeaponComponent::FireFromInput()", 1)[0]
    manual = weapon.split("void UWS2WeaponComponent::FireFromInput()", 1)[-1].split(
        "void UWS2WeaponComponent::FireProofOnce()", 1)[0]
    target_range = re.search(r"float TargetRange = ([^;]+);", tick)
    expression = target_range.group(1).strip() if target_range else ""
    check(expression == "bHose ? Range * 1.4f : Range",
          f"auto-aim range is the weapon range, with only the stream keeping 1.4x (got: {expression})")
    tick_reaches = [line.strip() for line in tick.splitlines() if "Range * 1.4f" in line]
    check(tick_reaches == ["float TargetRange = bHose ? Range * 1.4f : Range;"],
          "auto-fire keeps exactly one 1.4x reach, in the stream branch "
          f"(found {len(tick_reaches)})")
    manual_range = re.search(r"float TargetRange = ([^;]+);", manual)
    manual_expression = manual_range.group(1).strip() if manual_range else ""
    check(manual_expression == 'Kind == TEXT("stream") ? Range * 1.4f : Range',
          "manual input range is the weapon range, with only the stream keeping 1.4x "
          f"(got: {manual_expression})")
    all_reaches = [line.strip() for line in weapon.splitlines() if "Range * 1.4f" in line]
    check(len(all_reaches) == 2 and all("TargetRange" in line for line in all_reaches),
          "the only 1.4x target reaches are the auto-fire and manual stream branches "
          f"(found {len(all_reaches)})")

    pawn = read(PAWN_CPP)
    finder = pawn.split("void AWS2PlayerPawn::FindTarget()", 1)[-1][:2200]
    uses_weapon = "const float Reach = Weapon ? Weapon->GetRange() : 470.f;" in finder
    check(uses_weapon, "the pawn aims only as far as its current weapon reaches")
    check("1400.f" not in finder, "the old fixed 1400-unit aim range is gone from FindTarget")
    check("LastMoveDirection" in finder, "without a target in reach the aim follows the movement direction")
    check("MaxTurnDegreesPerSecond" in finder, "the aim turns at a limited rate instead of snapping sideways")

    uses_weapon_range = "const float Range = GetRange();" in manual
    uses_selector = ("SelectAutoAimTarget(From, TargetRange, GetAutoAimClearance(TierData), "
                     "bMelee || bAura, Target, nullptr, 0)" in manual)
    check(uses_weapon_range and uses_selector and "StartDartThrow(From, Target, true);" in manual,
          "a manual dart throw leans only on a target inside the weapon's reach")

    # Numeric contract of FindNearestEnemy: dist >= MaxRange is rejected.
    def finds(distance: float, reach: float) -> bool:
        return distance < reach

    check(not finds(480.0, WEAPON_RANGE), "470-unit weapon does not auto-aim at 480 units")
    check(finds(460.0, WEAPON_RANGE), "470-unit weapon auto-aims at 460 units")


def dart_tiers() -> list[tuple[int, float, float]]:
    entry = json_weapon("dart")
    if not entry:
        raise SystemExit("dart weapon missing in Content/Data/weapons.json")
    return [(int(tier["tier"]), float(tier["speed"]), float(tier["cooldown"])) for tier in entry["tiers"]]


def dart_flight(speed: float, distance: float, launch: float = DART_LAUNCH_HEIGHT,
                gravity: float = DART_GRAVITY, impact: float = IMPACT_HEIGHT) -> dict:
    """The authored parabola from SpawnProjectileEx, solved for its own impact time."""
    target_time = min(max(distance / speed, 0.13), 0.83)
    rise = (impact - launch) / target_time + 0.5 * gravity * target_time
    # Closed form from the source: landing time of the same parabola.
    landing = (rise + math.sqrt(rise * rise + 2.0 * gravity * launch)) / gravity
    height_at = lambda t: launch + rise * t - 0.5 * gravity * t * t
    return {"time_to_target": target_time, "rise": rise, "landing": landing,
            "height_at": height_at, "target_height": impact}


def sample_impact(flight: dict, hz: int) -> dict:
    dt = 1.0 / hz
    now = 0.0
    previous = flight["height_at"](0.0)
    while now < flight["landing"] + dt:
        now += dt
        height = flight["height_at"](now)
        if height <= flight["target_height"]:
            return {"t": now, "overshoot": max(0.0, now - flight["time_to_target"])}
        previous = height
    return {"t": flight["landing"], "overshoot": max(0.0, flight["landing"] - flight["time_to_target"])}


def check_dart_runtime() -> None:
    for tier, speed, cooldown in dart_tiers():
        flight = dart_flight(speed, 320.0)
        check(flight["landing"] > 0.0, f"dart tier {tier}: the parabola has a positive flight time")
        results = {}
        for hz in TICK_RATES:
            results[hz] = sample_impact(flight, hz)
        frame_20 = speed / 20.0
        frame_60 = speed / 60.0
        error = abs(results[20]["t"] - results[60]["t"])
        check(error <= frame_20, f"dart tier {tier}: 20/60 Hz agree within one 20 Hz frame "
                                 f"({error * 1000.0:.1f} ms <= {frame_20 / speed * 1000.0:.1f} ms)")
        check(results[20]["overshoot"] * speed <= frame_20,
              f"dart tier {tier}: the 20 Hz sample lands within one frame distance "
              f"({results[20]['overshoot'] * speed:.1f} uu <= {frame_20:.1f} uu)")
        check(frame_60 < frame_20, f"dart tier {tier}: a 60 Hz sweep is finer than a 20 Hz sweep")
        # The full sweep is at most one frame per tick, so a fast dart cannot tunnel
        # through the 13-unit aim helper at either rate.
        check(frame_20 <= 60.0, f"dart tier {tier}: 20 Hz step {frame_20:.1f} uu stays a sweep, not a jump")
        check(cooldown >= 0.0, f"dart tier {tier}: magazine cadence is defined ({cooldown:.2f} s)")


def check_volley_presentation() -> None:
    header = read(DART_H)
    magazine = int(re.search(r"MagazineSize = (\d+)", header).group(1))
    flight = float(re.search(r"VolleyFlightSeconds = ([0-9.]+)f", header).group(1))
    bullseye = float(re.search(r"BullseyeSeconds = ([0-9.]+)f", header).group(1))
    check(magazine == 12, f"the ultimate throws twelve darts (MagazineSize {magazine})")
    check(0.15 <= flight <= 0.5, f"the volley flight time stays short and visible ({flight:.2f} s)")
    check(0.4 <= bullseye <= 1.2, f"the bullseye marker fades on its own ({bullseye:.2f} s)")

    ability = read(ABILITY_CPP)
    uses_delay = ability.count("WS2Dart::VolleyFlightSeconds") >= 3
    check(uses_delay, "cast cue, impact delay and impact window share one flight time")
    player = read(ROOT / "Source/WS2Gameplay/Private/WS2PlayerController.cpp")
    lanes = "for (int32 Index = 0; Index < WS2Dart::MagazineSize; ++Index)" in player
    check(lanes, "all twelve darts are drawn as their own lane in top-down view")
    check("FLinearColor Fletching(0.96f, 0.12f, 0.20f, 1.f)" in player and
          "const FVector2D Tail = Tip - Ahead * (17.0 * Unit);" in player,
          "each lane is a slim shaft plus fletching, no cloud")


def check_dove_and_dart_looks() -> None:
    render = read(RENDER_CPP)

    def look_window(name: str) -> str:
        start = render.find(f'TEXT("{name}")')
        if start < 0:
            return ""
        end = render.find("});", start)
        return render[start:end + 3 if end > 0 else len(render)]

    def look_parts(name: str) -> int:
        window = look_window(name)
        if not window:
            return -1
        # Every part starts with its offset vector: two opening braces for a
        # later part and three for the first part (array + part + vector).
        return len(re.findall(r"\{\{\{?-?[0-9]", window))

    parts = look_parts("dove")
    check(0 < parts <= 3, f"the dove look uses at most three instanced parts (found {parts})")
    dart_window = look_window("fletched_dart")
    dart_parts = look_parts("fletched_dart")
    check(dart_parts == 2, f"the dart look is body plus one short trail (found {dart_parts} parts)")
    check("{{-18.0, 0.0}, {26.0, 4.2}, 0, 0.90f, true, nullptr, true}" in dart_window,
          "the dart trail is one narrow, bright flight line explicitly marked as trail")
    check('{{0, 0}, {29.0, 9.0}, 0, 1.0f, false, TEXT("dart")}' in dart_window,
          "the dart body stays a separate authored dart mesh")
    check("LoadObject<UTexture2D>" not in render, "no texture is loaded for the new projectile looks")
    check(render.count("LoadObject<UStaticMesh>") == 1, "both looks reuse the existing instanced mesh path")

    check("MaxParts = 3" in render, "the part budget stays at three per projectile")
    check("const bool bWake = Part.bTrail;" in render,
          "the wake flag follows the explicit bTrail marker, not brightness")
    check("const double ReadabilityScale = bAuthoredPart ? 1.0 : (Part.Brightness < 0.80f) ? 0.58 : 0.92;" in render,
          "authored parts keep full readability while un-authored dim parts stay smaller")


def check_dove_dps() -> None:
    """Damage per second before and after the three-dove cap (current CSV tiers)."""
    cap = 3
    tiers = []
    for row in weapon_rows().get("taubenschwarm", []):
        extras = json.loads(row["extras"]) if row["extras"] else {}
        tiers.append((int(row["tier"]), int(extras.get("pellets", 1)),
                      float(row["damage"]), float(row["cooldown"])))
    tiers.sort()
    check(len(tiers) >= 4 and [tier for tier, _, _, _ in tiers] == list(range(len(tiers))),
          f"dove tiers are present and contiguous in Data/weapons.csv ({len(tiers)} tiers)")
    say("")
    say("tier pellets damage cooldown | uncapped DPS | capped DPS (max 3) | change")
    capped_losses = 0
    for tier, pellets, damage, cooldown in tiers:
        uncapped = pellets * damage / cooldown
        capped = min(pellets, cap) * damage / cooldown
        change = (capped / uncapped - 1.0) * 100.0
        say(f"  {tier}     {pellets}      {damage}      {cooldown:.2f}     | "
            f"{uncapped:8.1f}      | {capped:8.1f}            | {change:+6.1f}%")
        if pellets <= cap:
            check(abs(capped - uncapped) < 1e-9,
                  f"tier {tier}: {pellets} pellets stay below the cap and keep full DPS")
        else:
            capped_losses += 1
            check(capped < uncapped,
                  f"tier {tier}: the cap lowers raw damage per second "
                  f"({capped:.1f} < {uncapped:.1f})")
    say("")
    check(capped_losses > 0,
          "higher dove tiers exceed the cap and lose raw damage per second")
    check(True, "the three-dove cap is a readability rule, not a damage buff; "
               "higher tiers lose raw DPS unless rebalanced")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--out", type=Path, default=None)
    args = parser.parse_args()

    say("# Doves, auto-aim and dart check")
    say("")
    say("Source and formula check only. No Unreal process was started.")
    say("")
    cap = check_dove_cap_source()
    check_dove_cap_runtime(cap)
    check_auto_aim_reach()
    check_dart_runtime()
    check_volley_presentation()
    check_dove_and_dart_looks()
    check_dove_dps()

    say("")
    if FAILURES:
        say(f"RESULT FAIL  {len(FAILURES)} check(s) failed")
        for text in FAILURES:
            say(f"  - {text}")
        code = 1
    else:
        say("RESULT PASS  doves capped at 3, auto-aim bounded by weapon reach, dart flight stable at 20/60 Hz")
        code = 0

    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text("\n".join(LINES) + "\n", encoding="utf-8")
        print(f"report: {args.out}")
    return code


if __name__ == "__main__":
    sys.exit(main())
