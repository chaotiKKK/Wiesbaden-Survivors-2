"""Shared proof matrix for Docs/evidence/mobile-rule-20261225 (round 1 + round 2).

check_evidence.py and update_round2_manifest.py both read the names and counts
from here, so the two scripts cannot drift apart. Pure data and name builders.
"""
import re

PROFILES = ("right", "left", "oneR", "oneL")
STATES = ("waiting", "reserved_sold", "fusion_partner", "fusion", "contract", "levelup")
TEXT_SIZES = ("100", "135")
PROFILE_STATES = ("intro", "wave")
SHOP_STATES = ("waiting", "fusion", "fusion_partner")

# Shop proof variants: (profile, text %, interface %, log name).
SHOP_VARIANTS = []
for _profile in PROFILES:
    SHOP_VARIANTS += [
        (_profile, "100", "100", f"round2_shop_{_profile}_100_state_proof.log"),
        (_profile, "135", "80", f"round2_shop_{_profile}_135_state_proof.log"),
        (_profile, "135", "100", f"round2_shop_{_profile}_135_hud100_state_proof.log"),
    ]

DANGER_MARKER_RE = (r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN "
                    r"wave=\d+ nonboss=[1-9]\d* total=[1-9]\d* kinds=\"[^\"]+\" shot=")
DANGER_DONE_RE = r"WS2 DANGER MARKER PROOF DONE result=PASS wave=\d+ nonboss=[1-9]"


def profile_png_names():
    return [f"after_profile_{p}_{t}_text_{s}.png"
            for p in PROFILES for t in TEXT_SIZES for s in PROFILE_STATES]


def baseline_png_names():
    return [f"after_profile_right_{t}_text100_{s}.png"
            for t in TEXT_SIZES for s in PROFILE_STATES]


def shop_png_names():
    names = [f"after_shop_{p}_{t}_text_{s}.png"
             for p in PROFILES for t in TEXT_SIZES for s in SHOP_STATES]
    names += [f"after_shop_{p}_135_hud100_{s}.png"
              for p in PROFILES for s in SHOP_STATES]
    names += ["after_shop_right_135_text_contract.png",
              "after_shop_right_135_text_levelup.png"]
    return names


def danger_png_names():
    names = [f"after_danger_marker_{p}_135_hud100.png" for p in PROFILES]
    names += ["after_danger_marker_right_100_text100.png",
              "after_danger_marker_right_135_hud80.png",
              "after_danger_marker_right_100_hud80.png"]
    return names


def option_png_names():
    return ["after_options_danger_markers.png"]


def new_png_names():
    """All screenshots added in round 2 (66 names)."""
    return (profile_png_names() + baseline_png_names() + shop_png_names()
            + danger_png_names() + option_png_names())


def profile_probe_runs():
    """28 profile probe runs that must all be green in round2_profiles_probe.log."""
    runs = [f"{p}_{t}_130_{s}" for p in PROFILES for t in TEXT_SIZES for s in PROFILE_STATES]
    runs += [f"right_{t}_100_{s}" for t in TEXT_SIZES for s in PROFILE_STATES]
    # Remaining HUD-100 % runs (left/oneR/oneL); PNGs are not duplicated into the package.
    for p in ("left", "oneR", "oneL"):
        states = PROFILE_STATES if p == "left" else ("wave",)
        runs += [f"{p}_{t}_100_{s}" for t in TEXT_SIZES for s in states]
    return runs
