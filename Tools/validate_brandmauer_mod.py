#!/usr/bin/env python3
"""Static checks for the Brandmauer hero/faction package.

This does not start Unreal. It checks the data contract and the source hooks
that the runtime depends on, so failures are caught before a cook or a build.
Exit code 0 = every check passed.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "Content" / "Data"
SRC = ROOT / "Source"

WANTED_HEROES = {"brandmauer_afd", "brandmauer_cdu"}
ENEMY_FACTIONS = {"spd", "gruene", "linke", "bsw"}
HERO_FACTIONS = {"afd", "cdu"}
KNOWN_POWERS = {
    "loeschstrahl", "heilaura", "phasendash", "markierung", "raveaura",
    "overdrive", "fuellhorn", "turret", "notstrom", "powerchord",
    "schiedsgericht", "kiosk", "walla", "sprengsatz", "kralle", "festnahme",
    "bullseye", "kistenstaffel", "schimpftirade", "weisheit",
}
HEX = re.compile(r"^#[0-9A-Fa-f]{6}$")

errors: list[str] = []
notes: list[str] = []


def check(condition: bool, message: str) -> bool:
    if not condition:
        errors.append(message)
    return condition


def load(name: str):
    with (DATA / name).open(encoding="utf-8") as handle:
        return json.load(handle)


def main() -> int:
    characters = load("characters.json")
    weapons = load("weapons.json")
    enemies = load("enemies.json")
    factions = load("brandmauer_factions.json")["factions"]

    hero_by_id = {hero["id"]: hero for hero in characters}
    weapon_by_id = {weapon["id"]: weapon for weapon in weapons}
    enemy_ids = {enemy["id"] for enemy in enemies}

    # --- heroes -----------------------------------------------------------
    mod_heroes = [hero for hero in characters if hero.get("mod")]
    check(len(hero_by_id) == len(characters), "character ids are not unique")
    check({hero["id"] for hero in mod_heroes} == WANTED_HEROES,
          f"expected exactly {sorted(WANTED_HEROES)}, found {sorted(h['id'] for h in mod_heroes)}")

    start_weapons = set()
    for hero_id in sorted(WANTED_HEROES):
        hero = hero_by_id.get(hero_id)
        if not check(hero is not None, f"hero {hero_id} missing"):
            continue
        check(hero.get("mod") == "brandmauer", f"{hero_id} lacks mod marker")
        check(bool(hero.get("rig")), f"{hero_id} lacks rig alias")
        check(bool(hero.get("startWeapon")), f"{hero_id} lacks start weapon")
        check(bool(hero.get("ability", {}).get("id")), f"{hero_id} lacks ability id")
        check(hero.get("ability", {}).get("cd", 0) > 0, f"{hero_id} ability has no cooldown")
        check(hero.get("ability", {}).get("id") in KNOWN_POWERS,
              f"{hero_id} uses an ability id without a runtime power: {hero.get('ability', {}).get('id')}")
        weapon = weapon_by_id.get(hero.get("startWeapon"))
        if check(weapon is not None, f"{hero_id} start weapon missing"):
            check(weapon.get("requiredHero") == hero_id, f"{hero['startWeapon']} is not bound to {hero_id}")
            check(len(weapon.get("tiers", [])) == 5, f"{hero['startWeapon']} does not have five tiers")
            start_weapons.add(weapon["id"])
        check(isinstance(hero.get("skin", {}).get("chest"), str) and HEX.match(hero["skin"]["chest"]),
              f"{hero_id} chest colour is not #RRGGBB")

    check(len(start_weapons) == 2, "the two mod heroes do not have distinct start weapons")
    for weapon_id in start_weapons:
        weapon = weapon_by_id[weapon_id]
        check(weapon.get("type") in {"melee", "projectile", "hitscan", "beam", "chain", "aura"},
              f"{weapon_id} has an unknown type {weapon.get('type')}")
        check(weapon.get("unlockDefault") is True, f"{weapon_id} is not available from the start")
        tiers = weapon.get("tiers", [])
        check([tier.get("tier") for tier in tiers] == [0, 1, 2, 3, 4], f"{weapon_id} tiers are not 0..4")
        check(all(tier.get("damage", 0) > 0 and tier.get("cooldown", 0) > 0 for tier in tiers),
              f"{weapon_id} has a non-positive damage or cooldown")
        check(all(tier.get("price", 0) > 0 for tier in tiers), f"{weapon_id} has a non-positive price")
        check(all(b["damage"] > a["damage"] for a, b in zip(tiers, tiers[1:])),
              f"{weapon_id} damage does not grow across all five tiers")
        check(all(b["price"] > a["price"] for a, b in zip(tiers, tiers[1:])),
              f"{weapon_id} price does not grow across all five tiers")
        if weapon_id == "brandmauer_schildstoss":
            for key in ("arc", "stun", "knock"):
                values = [tier.get("extras", {}).get(key, 0) for tier in tiers]
                check(all(value > 0 for value in values), f"{weapon_id} tier is missing {key}")
                check(values == sorted(values), f"{weapon_id} {key} does not progress across tiers")
            check(tiers[-1]["extras"]["arc"] >= 1.8 and tiers[-1]["extras"]["stun"] >= 0.8
                  and tiers[-1]["extras"]["knock"] >= 370,
                  "brandmauer_schildstoss tier five lost its max arc/stun/knock")
        if weapon_id == "brandmauer_ordnungsgewehr":
            pierce = [tier.get("extras", {}).get("pierce", 0) for tier in tiers]
            check(all(value >= 2 for value in pierce), f"{weapon_id} pierce is below tier one value")
            check(pierce == sorted(pierce), f"{weapon_id} pierce does not progress across tiers")
            check(pierce[-1] >= 5, "brandmauer_ordnungsgewehr tier five lost its pierce")
            speeds = [tier.get("speed", 0) for tier in tiers]
            check(speeds == sorted(speeds) and speeds[-1] >= 900,
                  "brandmauer_ordnungsgewehr speed does not reach 900 u/s")

    # Shipping heroes must stay untouched by the mod roster filter.
    shipping_mod = [hero["id"] for hero in characters if hero["id"] not in WANTED_HEROES and hero.get("mod")]
    check(not shipping_mod, f"shipping heroes carry a mod marker: {shipping_mod}")

    # --- factions ---------------------------------------------------------
    check(len(factions) == 6, f"expected 6 factions, found {len(factions)}")
    faction_by_id = {faction["id"]: faction for faction in factions}
    check(set(faction_by_id) == ENEMY_FACTIONS | HERO_FACTIONS,
          f"unexpected faction ids: {sorted(faction_by_id)}")
    assigned: dict[str, str] = {}
    for faction in factions:
        fid = faction["id"]
        check(faction.get("role") in {"hero", "enemy"}, f"{fid} has an unknown role")
        check(HEX.match(faction.get("color", "")), f"{fid} colour is not #RRGGBB")
        check(HEX.match(faction.get("tint", "")), f"{fid} tint is not #RRGGBB")
        # The plate behind the field mark; Tools/check_brandmauer_logo_contrast.py
        # measures the imported marks against it.
        check(HEX.match(faction.get("plate", "")), f"{fid} plate is not #RRGGBB")
        check(faction.get("plate", "").upper() != faction.get("tint", "").upper(),
              f"{fid} plate and tint are identical, so the mark has no plate border")
        logo = faction.get("logo", "")
        check(bool(logo), f"{fid} has no logo name")
        if logo:
            check((ROOT / "Content" / "Art" / "Brandmauer" / "Logos" / f"T_{logo}.uasset").is_file(),
                  f"logo texture T_{logo}.uasset is missing")
        for enemy_id in faction.get("enemies", []):
            check(enemy_id in enemy_ids, f"{fid} names unknown enemy {enemy_id}")
            check(enemy_id not in assigned, f"{enemy_id} is assigned to {assigned.get(enemy_id)} and {fid}")
            assigned[enemy_id] = fid
    check({faction["id"] for faction in factions if faction["role"] == "hero"} == HERO_FACTIONS,
          "hero factions are not afd and cdu")
    check({faction["id"] for faction in factions if faction["role"] == "enemy"} == ENEMY_FACTIONS,
          "enemy factions are not spd, gruene, linke, bsw")
    check(set(assigned) == enemy_ids, f"unassigned enemies: {sorted(enemy_ids - set(assigned))}")

    # --- weapon delivery: existing mesh/icon fallbacks, own cues ------------
    starter_art = ROOT / "Content" / "Art" / "Weapons" / "Starter"
    check((starter_art / "SM_WS2Starter_brandmauer_ordnungsgewehr.uasset").is_file(),
          "brandmauer_ordnungsgewehr mesh is missing")
    if not (DATA / "Icons" / "Weapons" / "brandmauer_schildstoss.png").is_file():
        check((starter_art / "T_WS2Starter_wrench.uasset").is_file(),
              "brandmauer_schildstoss fallback texture T_WS2Starter_wrench.uasset is missing")
    if not (DATA / "Icons" / "Weapons" / "brandmauer_ordnungsgewehr.png").is_file():
        check((starter_art / "T_WS2Starter_sniper.uasset").is_file(),
              "brandmauer_ordnungsgewehr fallback texture T_WS2Starter_sniper.uasset is missing")
    hud_h = (SRC / "WS2UI" / "Public" / "WS2Hud.h").read_text(encoding="utf-8")
    for symbol in ("WeaponFallbackIconId", "WeaponFallbackIconTint"):
        check(symbol in hud_h, f"HUD header is missing {symbol}")
    hud_cpp = (SRC / "WS2UI" / "Private" / "WS2Hud.cpp").read_text(encoding="utf-8")
    for symbol in ("WeaponFallbackIconId", "WeaponFallbackIconTint", "brandmauer_schildstoss",
                   "brandmauer_ordnungsgewehr", "T_WS2Starter_", "FWeaponSprite", "InTint"):
        check(symbol in hud_cpp, f"HUD implementation is missing {symbol}")
    audio_h = (SRC / "WS2Gameplay" / "Public" / "WS2Audio.h").read_text(encoding="utf-8")
    for symbol in ("WeaponBrandmauerSchildstoss", "WeaponBrandmauerOrdnungsgewehr"):
        check(symbol in audio_h, f"audio header is missing {symbol}")
    visual_cpp = (SRC / "WS2Gameplay" / "Private" / "WS2WeaponVisualProfile.cpp").read_text(encoding="utf-8")
    for symbol in ("WeaponBrandmauerSchildstoss", "WeaponBrandmauerOrdnungsgewehr",
                   "brandmauer_ordnungsgewehr"):
        check(symbol in visual_cpp, f"weapon visual profile is missing {symbol}")
    audio_cpp = (SRC / "WS2Gameplay" / "Private" / "WS2Audio.cpp").read_text(encoding="utf-8")
    for symbol in ("weapon_brandmauer_schildstoss", "weapon_brandmauer_ordnungsgewehr"):
        check(symbol in audio_cpp, f"audio trace table is missing {symbol}")

    # --- source hooks -----------------------------------------------------
    screen_h = (SRC / "WS2Gameplay" / "Public" / "WS2BrandmauerScreen.h").read_text(encoding="utf-8")
    for symbol in ("IsModHero", "ModHeroCount", "ModHeroIdAt", "SelectModHero", "DefaultModHeroId", "FDeploy"):
        check(symbol in screen_h, f"header is missing {symbol}")
    screen_cpp = (SRC / "WS2Gameplay" / "Private" / "WS2BrandmauerScreen.cpp").read_text(encoding="utf-8")
    for symbol in ("BuildRoster", "brandmauer_afd", "brandmauer_cdu", "WS2BrandmauerFactions::ForHero"):
        check(symbol in screen_cpp, f"screen is missing {symbol}")
    controller = (SRC / "WS2Gameplay" / "Private" / "WS2PlayerController.cpp").read_text(encoding="utf-8")
    check("Hero.Mod.IsEmpty()" in controller, "controller does not filter mod heroes")
    check("bHeroIsMod != bModRoster" in controller, "controller roster filter is missing")
    crowd = (SRC / "WS2Gameplay" / "Private" / "WS2Crowd.cpp").read_text(encoding="utf-8")
    check("WS2BrandmauerFactions::EnemyTint" in crowd, "crowd does not apply faction tints")

    # --- field badges -----------------------------------------------------
    # The marks must sit on the field bodies, not only in the menu.
    check("EnsureFactionBadges" in crowd, "crowd does not build the faction badge layers")
    check("RenderFactionBadge" in crowd, "crowd does not place a badge per enemy")
    check("FactionBadgeLogos" in crowd, "crowd has no logo layer for the badges")
    check("FactionBadgePlates" in crowd, "crowd has no plate layer for the badges")
    check("WS2BrandmauerFactions::PlateOf" in crowd, "crowd ignores the plate colour")
    check("M_WS2ArenaZoneOverlay" in crowd, "crowd does not reuse the unlit overlay material")
    motion = (SRC / "WS2Gameplay" / "Private" / "WS2EnemyMotionRender.cpp").read_text(encoding="utf-8")
    check("RenderFactionBadge" in motion, "LAN guests do not draw the field badges")

    # --- server-side figure gate ------------------------------------------
    data_h = (SRC / "WS2Core" / "Public" / "WS2Data.h").read_text(encoding="utf-8")
    check("namespace HeroMode" in data_h, "WS2Data.h has no HeroMode rule")
    data_cpp = (SRC / "WS2Core" / "Private" / "WS2Data.cpp").read_text(encoding="utf-8")
    check("namespace HeroMode" in data_cpp, "WS2Data.cpp does not define the HeroMode rule")
    for symbol in ("bool Allows(", "FString Resolve(", "int32 CountAllowed("):
        check(symbol in data_cpp, f"WS2Data.cpp does not implement {symbol}")
    mode = (SRC / "WS2Gameplay" / "Private" / "WS2GameMode.cpp").read_text(encoding="utf-8")
    check("ResolveHeroForMode" in mode, "game mode does not gate the requested figure")
    check("WS2::HeroMode::Allows(Db, Requested, bBrandmauer)" in mode,
          "the join option is not validated against the running mode")
    check("HeroId = PS->JoinHeroId;" not in mode,
          "a join option still overwrites the mode-filtered figure unchecked")
    gate_tests = (SRC / "WS2Gameplay" / "Private" / "WS2BrandmauerModelTest.cpp").read_text(encoding="utf-8")
    check("WS2.Brandmauer.HeroGate" in gate_tests, "the hero gate has no automation test")
    check("WS2.Brandmauer.Weapons" in gate_tests, "the Brandmauer weapon contract has no automation test")
    check("WS2.Brandmauer.ClientPresentation" in gate_tests,
          "the Brandmauer client presentation path has no automation test")
    pose = (SRC / "WS2Gameplay" / "Private" / "WS2PlayerCombatPose.cpp").read_text(encoding="utf-8")
    check("HeroDef->Rig" in pose, "arena rig does not use the rig alias")
    preview = (SRC / "WS2Gameplay" / "Private" / "WS2HeroPreview.cpp").read_text(encoding="utf-8")
    check("Hero->Rig" in preview, "preview does not use the rig alias")

    # --- Android budget ---------------------------------------------------
    new_data = [DATA / "brandmauer_factions.json"]
    data_bytes = sum(path.stat().st_size for path in new_data)
    logo_dir = ROOT / "Content" / "Art" / "Brandmauer" / "Logos"
    logo_bytes = sum(path.stat().st_size for path in logo_dir.glob("T_*.uasset"))
    notes.append(f"new data file: {data_bytes} bytes")
    notes.append(f"existing logo textures: {len(list(logo_dir.glob('T_*.uasset')))} files, {logo_bytes} bytes (already in v1.1.17)")
    notes.append("field badges reuse /Engine/BasicShapes/Plane and M_WS2ArenaZoneOverlay; no new asset")
    notes.append("weapon icons reuse T_WS2Starter_wrench/T_WS2Starter_sniper with color tint; no new icon asset")
    check(data_bytes < 16 * 1024, "new data file exceeds the 16 KiB budget")
    # This package adds no texture, mesh or material asset; the six logos ship since v1.1.17.

    print("Brandmauer mod static checks")
    print(f"  heroes: {sorted(WANTED_HEROES)}")
    print(f"  weapons: {sorted(start_weapons)}")
    print(f"  factions: {sorted(faction_by_id)}")
    print(f"  enemies mapped: {len(assigned)}/{len(enemy_ids)}")
    for note in notes:
        print(f"  {note}")
    if errors:
        print("\nFAILED:")
        for error in errors:
            print(f"  - {error}")
        return 1
    print("\nOK: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
