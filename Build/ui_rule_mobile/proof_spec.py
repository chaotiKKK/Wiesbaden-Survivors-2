"""Shared proof matrix for Docs/evidence/mobile-rule-20261225 (round 1 + round 2).

check_evidence.py and update_round2_manifest.py both read the names and counts
from here, so the two scripts cannot drift apart. Pure data and name builders.
"""
import hashlib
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


DANGER_ACTIVE_FLAG = "WS2 ENEMY DANGER MARKERS PROOF active=1"
DANGER_PNG_SUBDIR = "Build/ui_profiles_probe/danger"


def _danger_groups():
    """Danger marker proof runs: run line, log, checks, screenshot copy.

    Each entry has: run_line (must occur once in round2_danger_proofs.log),
    run_count_msg, label (message prefix), log, missing_msg, checks (ordered
    list of ("in"|"not_in", needle, msg)), raw (under DANGER_PNG_SUBDIR),
    doc, copy_msg, copy_if_log_missing. A group with copy_inline=False checks
    all logs first and then all screenshot copies; otherwise per entry.
    """
    profile_entries = []
    for p in PROFILES:
        dname = f"round2_danger_{p}_proof.log"
        profile_entries.append({
            "run_line": (f"danger_{p}: exit=0 png=True markers=True done=True "
                         f"option_on=True proof135=True"),
            "run_count_msg": f"round2 danger run missing/duplicate: {p}",
            "label": dname,
            "log": dname,
            "missing_msg": f"missing danger log {dname}",
            "checks": [("in", "requested=135 applied=135", "135 % not applied")],
            "raw": f"danger_{p}_135_100_130/states/danger_markers.png",
            "doc": f"after_danger_marker_{p}_135_hud100.png",
            "copy_msg": f"danger screenshot copy differs for {p}",
            "copy_if_log_missing": False,
        })
    groups = [{"copy_inline": False, "entries": profile_entries}]
    groups.append({"copy_inline": True, "entries": [{
        "run_line": ("danger_right_100: exit=0 png=True markers=True done=True "
                     "option_on=True proof100=True"),
        "run_count_msg": "round2 danger 100% run missing/duplicate",
        "label": "danger 100%",
        "log": "round2_danger_right_100_proof.log",
        "missing_msg": "missing danger 100% log",
        "checks": [("not_in", "requested=135 applied=135", "unexpected 135 % override")],
        "raw": "danger_right_100_100_130/states/danger_markers.png",
        "doc": "after_danger_marker_right_100_text100.png",
        "copy_msg": "danger 100% screenshot copy differs",
        "copy_if_log_missing": True,
    }]})
    hud80_entries = []
    for text in ("135", "100"):
        dname = f"round2_danger_right_{text}_hud80_proof.log"
        if text == "135":
            checks = [("in", "requested=80 applied=80", "80 % HUD not applied"),
                      ("in", "requested=135 applied=135", "135 % text not applied")]
        else:
            checks = [("in", "requested=80 applied=80", "80 % HUD not applied"),
                      ("not_in", "requested=135 applied=135", "unexpected 135 % text override")]
        hud80_entries.append({
            "run_line": (f"danger_right_{text}_hud80: exit=0 png=True markers=True done=True "
                         f"option_on=True proof{text}=True proof80=True"),
            "run_count_msg": f"round2 danger HUD80 text{text} run missing/duplicate",
            "label": dname,
            "log": dname,
            "missing_msg": f"missing danger HUD80 log {dname}",
            "checks": checks,
            "raw": f"danger_right_{text}_80_130/states/danger_markers.png",
            "doc": f"after_danger_marker_right_{text}_hud80.png",
            "copy_msg": f"danger HUD80 text{text} screenshot copy differs",
            "copy_if_log_missing": True,
        })
    groups.append({"copy_inline": True, "entries": hud80_entries})
    return groups


DANGER_GROUPS = _danger_groups()


def _sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def _danger_log_errors(entry, dl):
    errs = []
    label = entry["label"]
    if DANGER_ACTIVE_FLAG not in dl:
        errs.append(f"{label}: option proof flag not active")
    for kind, needle, msg in entry["checks"]:
        present = needle in dl
        if (kind == "in" and not present) or (kind == "not_in" and present):
            errs.append(f"{label}: {msg}")
    if not re.search(DANGER_MARKER_RE, dl):
        errs.append(f"{label}: marker PASS line missing or nonboss=0")
    if not re.search(DANGER_DONE_RE, dl):
        errs.append(f"{label}: marker DONE PASS missing")
    return errs


def _danger_copy_errors(entry, docs, root):
    raw = root / DANGER_PNG_SUBDIR / entry["raw"]
    doc = docs / entry["doc"]
    if not raw.exists() or not doc.exists() or _sha256(raw) != _sha256(doc):
        return [entry["copy_msg"]]
    return []


def danger_run_errors(danger_log, docs, root):
    """Check all danger marker proof runs and return the error lines in order."""
    errs = []
    for group in DANGER_GROUPS:
        deferred = []
        for entry in group["entries"]:
            if danger_log.count(entry["run_line"]) != 1:
                errs.append(entry["run_count_msg"])
            log_path = docs / entry["log"]
            if not log_path.exists():
                errs.append(entry["missing_msg"])
                if not entry["copy_if_log_missing"]:
                    continue
            else:
                dl = log_path.read_text(encoding="utf-8", errors="replace")
                errs.extend(_danger_log_errors(entry, dl))
            if group["copy_inline"]:
                errs.extend(_danger_copy_errors(entry, docs, root))
            else:
                deferred.append(entry)
        for entry in deferred:
            errs.extend(_danger_copy_errors(entry, docs, root))
    return errs
