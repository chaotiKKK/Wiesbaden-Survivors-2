#!/usr/bin/env python3
"""Audit weapon tier data for obvious balance outliers.

The runtime reads Content/Data/weapons.json. Raw DPS counts every pellet at
full hit; the report also shows a spread-adjusted value, but the guard uses
fixed per-tier envelopes, the T3 rarity caps and the T4 growth/cap/price
bands so a new outlier cannot slip in without a deliberate decision.

Usage:
  py -3 Tools/weapon_balance.py
  py -3 Tools/weapon_balance.py --check
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WEAPONS = ROOT / "Content" / "Data" / "weapons.json"
LEGENDARY_PREFIX = "leg_"
NON_LEGENDARY_T3_CAP = 500.0
LEGENDARY_T3_CAP = 1000.0
NON_LEGENDARY_T4_CAP = 650.0
LEGENDARY_T4_CAP = 1300.0
T4_DPS_MIN_RATIO = 1.15
T4_DPS_MAX_RATIO = 1.35
T4_PRICE_MIN_RATIO = 1.8
T4_PRICE_MAX_RATIO = 2.2
EXPECTED_WEAPONS = 48
EXPECTED_TIERS = 240
# Measured hulls from the 16 December 2026 catalog after the 0.78 damage
# scale: lower floors sit roughly 10-18% below the current minimum, upper
# bounds stay above the current maximum. They freeze T0-T3 until a deliberate
# data change updates this table together with the document and tests.
TIER_BANDS = {
    0: (1.6, 320.0),
    1: (2.7, 500.0),
    2: (4.2, 750.0),
    3: (6.3, 1000.0),
    # T4 hull around the 1.25x T3 step (actual 9.0-313.3); the per-weapon
    # 1.15-1.35x ratio and the 650/1300 caps below are the tighter gates.
    4: (7.5, 420.0),
}


def raw_dps(tier: dict) -> float:
    pellets = max(1, int(tier.get("extras", {}).get("pellets", 1)))
    return float(tier["damage"]) * pellets / float(tier["cooldown"])


def spread_factor(tier: dict) -> float:
    spread = float(tier.get("extras", {}).get("spread", 0.0))
    return max(0.55, 1.0 - spread * 0.5)


def audit(path: Path = WEAPONS) -> tuple[list[str], list[dict]]:
    errors: list[str] = []
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except Exception as exc:  # noqa: BLE001 - report the file as the error
        return [f"cannot read {path}: {exc}"], []
    if not isinstance(data, list):
        return ["weapons.json must be a list"], []

    rows: list[dict] = []
    seen: set[str] = set()
    price_dps_by_tier: dict[int, list[float]] = {index: [] for index in range(5)}
    for weapon in data:
        wid = str(weapon.get("id", "<missing>"))
        if wid in seen:
            errors.append(f"{wid}: duplicate id")
        seen.add(wid)

        tiers = weapon.get("tiers", [])
        if not isinstance(tiers, list) or len(tiers) != 5:
            errors.append(f"{wid}: expected 5 tiers, found {len(tiers) if isinstance(tiers, list) else '?'}")

        by_tier = {int(t.get("tier", -1)): t for t in tiers if isinstance(t, dict)}
        for index in range(5):
            tier = by_tier.get(index)
            if tier is None:
                errors.append(f"{wid}: missing tier {index}")
                continue
            try:
                damage = float(tier["damage"])
                cooldown = float(tier["cooldown"])
                price = int(tier["price"])
            except (KeyError, TypeError, ValueError):
                errors.append(f"{wid} T{index}: invalid damage/cooldown/price")
                continue
            if damage <= 0.0:
                errors.append(f"{wid} T{index}: damage must be positive")
            if cooldown < 0.04:
                errors.append(f"{wid} T{index}: cooldown {cooldown} is below the server clamp")
            if price <= 0:
                errors.append(f"{wid} T{index}: price must be positive")
            dps = raw_dps(tier)
            low, high = TIER_BANDS[index]
            if dps < low or dps > high:
                errors.append(
                    f"{wid} T{index}: raw DPS {dps:.1f} outside guard {low:.1f}-{high:.1f}"
                )
            price_dps_by_tier[index].append(price / dps if dps > 0 else float("inf"))

        ordered = [by_tier[i] for i in range(5) if i in by_tier]
        for lower, upper in zip(ordered, ordered[1:]):
            if int(upper["price"]) < int(lower["price"]):
                errors.append(f"{wid}: price drops at T{upper['tier']}")
            if raw_dps(upper) < raw_dps(lower) - 1e-6:
                errors.append(f"{wid}: raw DPS drops at T{upper['tier']}")

        if 3 in by_tier:
            t3 = by_tier[3]
            dps = raw_dps(t3)
            cap = LEGENDARY_T3_CAP if wid.startswith(LEGENDARY_PREFIX) else NON_LEGENDARY_T3_CAP
            if dps > cap:
                errors.append(f"{wid}: T3 raw DPS {dps:.1f} > cap {cap:.0f}")
            rows.append(
                {
                    "id": wid,
                    "dps": dps,
                    "hit": dps * spread_factor(t3),
                    "cap": cap,
                    "legendary": wid.startswith(LEGENDARY_PREFIX),
                }
            )

        if 3 in by_tier:
            t3 = by_tier[3]
            t3_dps = raw_dps(t3)
            legendary = wid.startswith(LEGENDARY_PREFIX)
            if 4 in by_tier:
                t4 = by_tier[4]
                t4_dps = raw_dps(t4)
                ratio = t4_dps / t3_dps if t3_dps > 0 else 0.0
                if ratio < T4_DPS_MIN_RATIO - 1e-6 or ratio > T4_DPS_MAX_RATIO + 1e-6:
                    errors.append(
                        f"{wid} T4: raw DPS {t4_dps:.1f} is {ratio:.3f}x T3 "
                        f"(expected {T4_DPS_MIN_RATIO:.2f}-{T4_DPS_MAX_RATIO:.2f}x)"
                    )
                t4_cap = LEGENDARY_T4_CAP if legendary else NON_LEGENDARY_T4_CAP
                if t4_dps > t4_cap:
                    errors.append(f"{wid}: T4 raw DPS {t4_dps:.1f} > cap {t4_cap:.0f}")
                t3_price = int(t3["price"])
                t4_price = int(t4["price"])
                price_ratio = t4_price / t3_price if t3_price > 0 else 0.0
                if (price_ratio < T4_PRICE_MIN_RATIO - 1e-6
                        or price_ratio > T4_PRICE_MAX_RATIO + 1e-6):
                    errors.append(
                        f"{wid} T4: price {t4_price} is {price_ratio:.3f}x T3 price "
                        f"{t3_price} (expected {T4_PRICE_MIN_RATIO:.1f}-{T4_PRICE_MAX_RATIO:.1f}x)"
                    )

    if len(rows) != EXPECTED_WEAPONS:
        errors.append(
            f"expected {EXPECTED_WEAPONS} weapons with T3, found {len(rows)}"
        )
    if len(rows) * 5 != EXPECTED_TIERS:
        errors.append(
            f"expected {EXPECTED_TIERS} tiers, found {len(rows) * 5}"
        )

    medians = {
        tier: sorted(values)[len(values) // 2]
        for tier, values in price_dps_by_tier.items() if values
    }
    for lower, upper in zip(range(4), range(1, 5)):
        if lower in medians and upper in medians and not medians[upper] > medians[lower]:
            errors.append(
                f"median price/DPS does not rise from T{lower} ({medians[lower]:.3f}) "
                f"to T{upper} ({medians[upper]:.3f})"
            )

    rows.sort(key=lambda row: row["dps"], reverse=True)
    return errors, rows


def main() -> int:
    parser = argparse.ArgumentParser(description="Report and guard weapon tier balance bands.")
    parser.add_argument("--check", action="store_true", help="print only errors and the summary")
    parser.add_argument("--top", type=int, default=0, help="show only the strongest N rows")
    args = parser.parse_args()

    errors, rows = audit()
    if not args.check:
        print(f"{'id':<18} {'T3 raw':>8} {'T3 hit':>8} {'cap':>6}")
        for row in rows[: args.top or len(rows)]:
            print(f"{row['id']:<18} {row['dps']:8.1f} {row['hit']:8.1f} {row['cap']:6.0f}")
        print()

    if errors:
        print(f"FAIL {len(errors)} error(s):")
        for error in errors:
            print(f"  - {error}")
        return 1

    print(f"PASS {len(rows)} weapons, {len(rows) * 5} tiers")
    return 0


if __name__ == "__main__":
    sys.exit(main())
