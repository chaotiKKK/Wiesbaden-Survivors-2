"""Machine check for Docs/evidence/mobile-rule-20261225 (round 1 + round 2)."""
import hashlib
import re
import sys
from datetime import datetime, timezone, timedelta
from pathlib import Path
from PIL import Image, ImageChops

ROOT = Path("D:/WS2-FamilyFriendsBeta-1.1.23")
DOCS = ROOT / "Docs/evidence/mobile-rule-20261225"
BUILD = ROOT / "Build/ui_rule_mobile"
CET = timezone(timedelta(hours=1))
sys.path.insert(0, str(BUILD))
import check_round2_profiles as profiles_check
import proof_spec as spec

PROFILES = spec.PROFILES
STATES = spec.STATES


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


errors = []
manifest = (DOCS / "manifest.txt").read_text(encoding="utf-8")
entry_list = re.findall(
    r"^\s*(after_\S+\.png)\s+(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2} \+0100)\s+([0-9a-f]{64})\s*$",
    manifest, re.M)
entries = {}
for name, when, digest in entry_list:
    if name in entries:
        errors.append(f"duplicate manifest entry {name}")
    entries[name] = (when, digest)

new_profile_pngs = spec.profile_png_names()
baseline_pngs = spec.baseline_png_names()
new_pngs = spec.new_png_names()
if len(new_pngs) != 66 or len(set(new_pngs)) != 66:
    errors.append(f"expected 66 new png names, got {len(new_pngs)}")

if len(entry_list) != 73:
    errors.append(f"manifest after entries: {len(entry_list)} != 73")
for name, when, digest in entry_list:
    p = DOCS / name
    if not p.exists():
        errors.append(f"missing {name}")
        continue
    actual = sha256(p)
    mtime = datetime.fromtimestamp(p.stat().st_mtime, CET).strftime("%Y-%m-%d %H:%M:%S %z")
    if actual != digest:
        errors.append(f"hash mismatch {name}")
    if mtime != when:
        errors.append(f"time mismatch {name}: {mtime} != {when}")
for name in new_pngs:
    if name not in entries:
        errors.append(f"new png missing in manifest: {name}")
        continue
    p = DOCS / name
    if not p.exists():
        continue
    if Image.open(p).size != (1600, 720):
        errors.append(f"size mismatch {name}: {Image.open(p).size}")

index = (DOCS / "INDEX.md").read_text(encoding="utf-8")
refs = sorted(set(re.findall(r"`((?:after|before)_[A-Za-z0-9_]+\.png)`", index)))
pngs = sorted(p.name for p in DOCS.glob("*.png"))
if refs != pngs:
    errors.append(f"INDEX refs {len(refs)} != pngs {len(pngs)}; missing {sorted(set(pngs) - set(refs))}; extra {sorted(set(refs) - set(pngs))}")

for key in ("Runde 2", "FitMobileRuleFont", "ShopSlapReserve", "Interface-Skalierung 80", "HUD 100", "FUSION MIT DEINER WAFFE", "Angriffswarnung", "EVIDENCE"):
    if key not in index:
        errors.append(f"INDEX missing section/keyword: {key}")

# --- round 1 checks (kept) ---
tests = (BUILD / "touch_fix_tests.log").read_text(encoding="utf-8", errors="replace")
auto = (BUILD / "touch_fix_automation.log").read_text(encoding="utf-8", errors="replace")
if tests.count("Result={Success}") != 6 or "Result={Failed}" in tests:
    errors.append("round1 touch tests not 6/0")
if auto.count("Result={Success}") != 233 or "Result={Failed}" in auto:
    errors.append("round1 automation not 233/0")
proofs = sum(1 for p in (BUILD / "evidence_touch_fix").glob("*/engine.log")
             if "requested=135 applied=135" in p.read_text(encoding="utf-8", errors="replace"))
if proofs != 3:
    errors.append(f"round1 135 proofs: {proofs}")

for name in ("after_mobile_wave_proberaum.png", "after_mobile_wave_proberaum_text135.png"):
    im = Image.open(DOCS / name).convert("RGB")
    px = im.load()
    ys = [y for y in range(640, 720) for x in range(1360, 1450) if max(px[x, y]) > 140]
    if not ys or max(ys) > 711:
        errors.append(f"{name}: A button bottom {max(ys) if ys else None} > 711")

old = Image.open(BUILD / "prev_inner_touch/wave100_full.png").convert("RGB")
new = Image.open(DOCS / "after_mobile_wave_proberaum.png").convert("RGB")
diff = ImageChops.difference(old, new).load()
boxes = {
    "dpad_up": (78, 236, 134, 292), "dpad_down": (78, 359, 134, 414),
    "dpad_left": (17, 297, 73, 353), "dpad_right": (140, 297, 195, 353),
    "face_Y": (1372, 501, 1438, 567), "face_L": (1228, 573, 1294, 639),
    "face_X": (1300, 573, 1366, 639), "face_B": (1444, 573, 1510, 639),
    "face_R": (1516, 573, 1582, 639), "face_A": (1372, 645, 1438, 711),
}
expected = {"dpad_up": 7, "dpad_down": 0, "dpad_left": 6, "dpad_right": 6, "face_Y": 7,
            "face_L": 0, "face_X": 0, "face_B": 0, "face_R": 0, "face_A": 0}
for n, (x0, y0, x1, y1) in boxes.items():
    changed = sum(1 for y in range(y0 + 4, y1 - 3) for x in range(x0 + 4, x1 - 3) if diff[x, y] != (0, 0, 0))
    if changed != expected[n]:
        errors.append(f"round1 100% {n} changed {changed} != {expected[n]}")
    print(f"round1 100% diff {n}: {changed}")

# --- round 2 build / tests ---
build_log = (DOCS / "round2_build.log").read_text(encoding="utf-8", errors="replace")
if "RELEASE_BUILD_OK" not in build_log or "Result: Succeeded" not in build_log:
    errors.append("round2 build log not OK")
if "PASS  editor" not in build_log:
    errors.append("round2 build PASS editor missing")

rt = (DOCS / "round2_touch_tests.log").read_text(encoding="utf-8", errors="replace")
ra = (DOCS / "round2_automation.log").read_text(encoding="utf-8", errors="replace")
if rt.count("Result={Success}") != 6 or "Result={Failed}" in rt:
    errors.append("round2 touch tests not 6/0")
if ra.count("Result={Success}") != 234 or "Result={Failed}" in ra:
    errors.append("round2 automation not 234/0")
for name in ("round2_build.log", "round2_touch_tests.log", "round2_automation.log",
             "round2_profiles_probe.log", "round2_shop_proofs.log",
             "round2_profiles_check.log", "round2_danger_proofs.log",
             "round2_options_danger_proof.log"):
    if not (DOCS / name).exists():
        errors.append(f"missing doc log {name}")
if (DOCS / "round2_touch_tests.log").exists() and sha256(DOCS / "round2_touch_tests.log") != sha256(BUILD / "round2_touch_tests.log"):
    errors.append("round2 touch test log copy differs")
if (DOCS / "round2_automation.log").exists() and sha256(DOCS / "round2_automation.log") != sha256(BUILD / "round2_automation.log"):
    errors.append("round2 automation log copy differs")

# --- round 2 profile probes ---
prof_log = (DOCS / "round2_profiles_probe.log").read_text(encoding="utf-8", errors="replace")
if "PROFILE_PROBES_EXIT=0" not in prof_log or "FAILED 0" not in prof_log:
    errors.append("round2 profiles probe log not OK")
expected_runs = spec.profile_probe_runs()
if len(expected_runs) != 28:
    errors.append(f"expected 28 profile runs, got {len(expected_runs)}")
for run in expected_runs:
    line = f"{run}: exit=0 png=True proof135=True"
    if prof_log.count(line) != 1:
        errors.append(f"round2 profile run missing/duplicate: {run} ({prof_log.count(line)})")

# --- round 2 rule rows inside wave card (all 20 profile screenshots) ---
for name in new_profile_pngs + baseline_pngs:
    errs, info = profiles_check.check_image(str(DOCS / name))
    if errs:
        errors.append(f"rule text check {name}: {errs}")
    elif name in new_profile_pngs:
        print(f"rule margin {name}: card={info['card']} bands={info['bands']} min={info['min_margin']}")

# --- round 2 rule rows pixelgleich at 100 % against round-1 evidence ---
def ink_mask(im, box):
    crop = im.crop(box).convert("RGB")
    px = crop.load()
    w, h = crop.size
    return [[1 if sum(px[x, y]) > 320 and max(px[x, y]) > 120 else 0 for x in range(w)] for y in range(h)]

def mask_diff(a, b):
    if len(a) != len(b) or len(a[0]) != len(b[0]):
        return -1
    return sum(1 for y in range(len(a)) for x in range(len(a[0])) if a[y][x] != b[y][x])

def wave_rule_box(im):
    card_box, bands = profiles_check.wave_bands(im)
    if not card_box or len(bands) < 4:
        return None
    x0, y0, x1, y1 = card_box
    return (x0, bands[2][0] - 2, x1 + 1, bands[3][1] + 3)

old_wave = Image.open(DOCS / "after_mobile_wave_proberaum.png").convert("RGB")
new_wave = Image.open(DOCS / "after_profile_right_100_text100_wave.png").convert("RGB")
ro, rn = wave_rule_box(old_wave), wave_rule_box(new_wave)
if not ro or not rn:
    errors.append("baseline wave rule crop not found")
else:
    d = mask_diff(ink_mask(old_wave, ro), ink_mask(new_wave, rn))
    print(f"baseline wave rule glyph diff px: {d}")
    if d != 0:
        errors.append(f"baseline wave rule glyphs differ at 100%: {d} px")

old_intro = Image.open(DOCS / "after_mobile_intro_proberaum.png").convert("RGB")
new_intro = Image.open(DOCS / "after_profile_right_100_text100_intro.png").convert("RGB")
# Intro card 100% right: static card including both rule lines (fixed 1600x720 layout).
intro_box = (1301, 174, 1591, 205)
d = mask_diff(ink_mask(old_intro, intro_box), ink_mask(new_intro, intro_box))
print(f"baseline intro-card rule glyph diff px: {d}")
if d != 0:
    errors.append(f"baseline intro-card rule glyphs differ at 100%: {d} px")
ro, rn = wave_rule_box(old_intro), wave_rule_box(new_intro)
if not ro or not rn:
    errors.append("baseline intro wave-card rule crop not found")
else:
    d = mask_diff(ink_mask(old_intro, ro), ink_mask(new_intro, rn))
    print(f"baseline intro wave-card rule glyph diff px: {d}")
    if d != 0:
        errors.append(f"baseline intro wave-card rule glyphs differ at 100%: {d} px")

# --- round 2 shop proofs ---
shop_log = (DOCS / "round2_shop_proofs.log").read_text(encoding="utf-8", errors="replace")
if "SHOP_PROOFS_EXIT=0" not in shop_log or "FAILED 0" not in shop_log:
    errors.append("round2 shop proof run log not OK")
if (shop_log.count("exit=0 done_pass=True") != 12 or shop_log.count("proof135=True") != 12
        or shop_log.count("fusion_partner=True") != 12):
    errors.append(f"round2 shop runs != 12 OK: {shop_log.count('exit=0 done_pass=True')}/"
                  f"{shop_log.count('proof135=True')}/{shop_log.count('fusion_partner=True')}")

for profile, text, iface, name in spec.SHOP_VARIANTS:
    p = DOCS / name
    if not p.exists():
        errors.append(f"missing shop state log {name}")
        continue
    plog = p.read_text(encoding="utf-8", errors="replace")
    first = plog.splitlines()[0] if plog else ""
    if f"textPercent={text} interfaceScalePercent={iface}" not in first:
        errors.append(f"{name}: config mismatch: {first}")
    if "MOBILE UI STATE PROOF DONE result=PASS fails=0 states=6" not in plog:
        errors.append(f"{name}: missing DONE PASS states=6")
    min_share = 0.65 if text == "135" else 0.80
    for state in STATES:
        ms = re.search(rf"state={state} result=PASS fails=0 .*?widthShare=([\d.]+)", plog)
        if not ms:
            errors.append(f"{name}: state {state} not PASS")
        else:
            ws = float(ms.group(1))
            if ws < min_share or ws > 0.99:
                errors.append(f"{name}: {state} widthShare {ws} outside [{min_share}, 0.99]")
        if not re.search(rf"MOBILE UI STATE PROOF hudTexts state={state} total=(\d+) readable=\1 clipped=0", plog):
            errors.append(f"{name}: hudTexts {state} not fully readable")
    if re.search(r"clipped=[1-9]", plog):
        errors.append(f"{name}: clipped marks present")
    if re.search(r"role=recipe_.*fits=0", plog) or re.search(r"effect state=.*fits=0", plog):
        errors.append(f"{name}: recipe/effect fit failure")
    # partner offer with tag, preview and missing line, all visible and fitting
    if "fusion_offer_check state=fusion_partner partner_cards=2 preview_cards=2 missing_cards=1 bad_lines=0 result=PASS" not in plog:
        errors.append(f"{name}: fusion_offer_check missing/not PASS")
    offer_lines = [ln for ln in plog.splitlines() if "fusion_offer state=fusion_partner" in ln]
    if len(offer_lines) != 5:
        errors.append(f"{name}: fusion_offer lines {len(offer_lines)} != 5")
    if sum('text="FUSION MIT DEINER WAFFE"' in ln for ln in offer_lines) != 2:
        errors.append(f"{name}: partner tag missing")
    if sum('role=preview' in ln and 'text="Wird ' in ln for ln in offer_lines) != 2:
        errors.append(f"{name}: partner preview missing")
    if sum('role=missing' in ln and 'text="Fehlt nur noch: ' in ln for ln in offer_lines) != 1:
        errors.append(f"{name}: partner missing line missing")
    for ln in offer_lines:
        if "visible=1" not in ln or "fits=1" not in ln or "insideCard=1" not in ln:
            errors.append(f"{name}: fusion_offer line not fully visible/fitting: {ln[:90]}")
    # waiting touch Y button vs wave card separation
    m_wave = re.search(r"top state=waiting .*wave=([\d.]+),([\d.]+),([\d.]+),([\d.]+)", plog)
    touch_lines = [ln for ln in plog.splitlines()
                   if "button state=waiting group=touch" in ln and 'text="Y |' in ln]
    if not m_wave or len(touch_lines) != 1:
        errors.append(f"{name}: waiting wave/touch markers missing")
    else:
        wx, wy, ww, wh = map(float, m_wave.groups())
        mt = re.search(r"rect=([\d.]+),([\d.]+),([\d.]+),([\d.]+)", touch_lines[0])
        tx, ty, tw, th = map(float, mt.groups())
        ox = min(wx + ww, tx + tw) - max(wx, tx)
        oy = min(wy + wh, ty + th) - max(wy, ty)
        if ox > 0 and oy > 0:
            errors.append(f"{name}: waiting touch Y overlaps wave card")
        gap_x = tx - (wx + ww) if tx >= wx else wx - (tx + tw)
        gap_y = ty - (wy + wh) if ty >= wy else wy - (ty + th)
        gap = max(gap_x, gap_y)
        if gap < 4.0:
            errors.append(f"{name}: waiting Y/wave gap {gap:.1f} < 4")
        print(f"shop {profile} {text}/{iface}: Y/wave gap {gap:.1f} (wave {wx:.1f},{wy:.1f},{ww:.1f},{wh:.1f})")

# --- round 2 danger marker + options proofs ---
danger_log = (DOCS / "round2_danger_proofs.log").read_text(encoding="utf-8", errors="replace")
if "DANGER_PROOFS_EXIT=0" not in danger_log or "FAILED 0" not in danger_log:
    errors.append("round2 danger proof run log not OK")
for profile in PROFILES:
    line = f"danger_{profile}: exit=0 png=True markers=True done=True option_on=True proof135=True"
    if danger_log.count(line) != 1:
        errors.append(f"round2 danger run missing/duplicate: {profile}")
    dname = f"round2_danger_{profile}_proof.log"
    dp = DOCS / dname
    if not dp.exists():
        errors.append(f"missing danger log {dname}")
        continue
    dl = dp.read_text(encoding="utf-8", errors="replace")
    if "WS2 ENEMY DANGER MARKERS PROOF active=1" not in dl:
        errors.append(f"{dname}: option proof flag not active")
    if "requested=135 applied=135" not in dl:
        errors.append(f"{dname}: 135 % not applied")
    if not re.search(r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=\d+ nonboss=[1-9]\d* total=[1-9]\d* kinds=\"[^\"]+\" shot=", dl):
        errors.append(f"{dname}: marker PASS line missing or nonboss=0")
    if not re.search(r"WS2 DANGER MARKER PROOF DONE result=PASS wave=\d+ nonboss=[1-9]", dl):
        errors.append(f"{dname}: marker DONE PASS missing")
for profile in PROFILES:
    raw = ROOT / "Build/ui_profiles_probe/danger" / f"danger_{profile}_135_100_130" / "states" / "danger_markers.png"
    doc = DOCS / f"after_danger_marker_{profile}_135_hud100.png"
    if not raw.exists() or not doc.exists() or sha256(raw) != sha256(doc):
        errors.append(f"danger screenshot copy differs for {profile}")
# 100 % text live marker proof (right profile, HUD 100 %)
line100 = "danger_right_100: exit=0 png=True markers=True done=True option_on=True proof100=True"
if danger_log.count(line100) != 1:
    errors.append("round2 danger 100% run missing/duplicate")
d100 = DOCS / "round2_danger_right_100_proof.log"
if not d100.exists():
    errors.append("missing danger 100% log")
else:
    dl = d100.read_text(encoding="utf-8", errors="replace")
    if "WS2 ENEMY DANGER MARKERS PROOF active=1" not in dl:
        errors.append("danger 100%: option proof flag not active")
    if "requested=135 applied=135" in dl:
        errors.append("danger 100%: unexpected 135 % override")
    if not re.search(r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=\d+ nonboss=[1-9]\d* total=[1-9]\d* kinds=\"[^\"]+\" shot=", dl):
        errors.append("danger 100%: marker PASS line missing or nonboss=0")
    if not re.search(r"WS2 DANGER MARKER PROOF DONE result=PASS wave=\d+ nonboss=[1-9]", dl):
        errors.append("danger 100%: marker DONE PASS missing")
raw = ROOT / "Build/ui_profiles_probe/danger/danger_right_100_100_130/states/danger_markers.png"
doc = DOCS / "after_danger_marker_right_100_text100.png"
if not raw.exists() or not doc.exists() or sha256(raw) != sha256(doc):
    errors.append("danger 100% screenshot copy differs")
# HUD 80 % live marker proofs (right profile, text 135 % and 100 %)
for text in ("135", "100"):
    line80 = (f"danger_right_{text}_hud80: exit=0 png=True markers=True done=True "
              f"option_on=True proof{text}=True proof80=True")
    if danger_log.count(line80) != 1:
        errors.append(f"round2 danger HUD80 text{text} run missing/duplicate")
    dname = f"round2_danger_right_{text}_hud80_proof.log"
    dp = DOCS / dname
    if not dp.exists():
        errors.append(f"missing danger HUD80 log {dname}")
    else:
        dl = dp.read_text(encoding="utf-8", errors="replace")
        if "WS2 ENEMY DANGER MARKERS PROOF active=1" not in dl:
            errors.append(f"{dname}: option proof flag not active")
        if "requested=80 applied=80" not in dl:
            errors.append(f"{dname}: 80 % HUD not applied")
        if text == "135" and "requested=135 applied=135" not in dl:
            errors.append(f"{dname}: 135 % text not applied")
        if text == "100" and "requested=135 applied=135" in dl:
            errors.append(f"{dname}: unexpected 135 % text override")
        if not re.search(r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=\d+ nonboss=[1-9]\d* total=[1-9]\d* kinds=\"[^\"]+\" shot=", dl):
            errors.append(f"{dname}: marker PASS line missing or nonboss=0")
        if not re.search(r"WS2 DANGER MARKER PROOF DONE result=PASS wave=\d+ nonboss=[1-9]", dl):
            errors.append(f"{dname}: marker DONE PASS missing")
    raw = ROOT / "Build/ui_profiles_probe/danger" / f"danger_right_{text}_80_130" / "states" / "danger_markers.png"
    doc = DOCS / f"after_danger_marker_right_{text}_hud80.png"
    if not raw.exists() or not doc.exists() or sha256(raw) != sha256(doc):
        errors.append(f"danger HUD80 text{text} screenshot copy differs")
if danger_log.count("markers=True") != 7:
    errors.append(f"danger proof log markers count {danger_log.count('markers=True')} != 7")
opname = "round2_options_danger_proof.log"
op = DOCS / opname
if not op.exists():
    errors.append(f"missing options danger log {opname}")
else:
    ol = op.read_text(encoding="utf-8", errors="replace")
    if "WS2 ENEMY DANGER MARKERS PROOF active=1" not in ol:
        errors.append("options danger: proof flag not active")
    if "requested=135 applied=135" not in ol:
        errors.append("options danger: 135 % not applied")
    if 'UI PROOF BUTTON tag=options_danger_markers found=1 text="Angriffswarnung für normale Gegner  ·  AN"' not in ol:
        errors.append("options danger: visible AN row missing")
    if 'OPTIONS DANGER PROOF row="Angriffswarnung für normale Gegner  ·  AN" enabled=1 result=PASS' not in ol:
        errors.append("options danger: PASS line missing")
    if "OPTIONS DANGER PROOF DONE fails=0 shot=" not in ol:
        errors.append("options danger: DONE line missing")
raw = ROOT / "Build/ui_profiles_probe/danger/options_right_135_100_130/states/options_danger_markers.png"
doc = DOCS / "after_options_danger_markers.png"
if not raw.exists() or not doc.exists() or sha256(raw) != sha256(doc):
    errors.append("options danger screenshot copy differs")
if "options_right: exit=0 png=True row_an=True done=True passed=True option_on=True proof135=True" not in danger_log:
    errors.append("options danger run line missing in danger proof log")

# --- sources / DLLs ---
for rel in ("Source/WS2UI/Public/WS2HudLayout.h", "Source/WS2UI/Public/WS2Hud.h",
            "Source/WS2UI/Private/WS2HudLayout.cpp", "Source/WS2UI/Private/WS2Hud.cpp",
            "Source/WS2Gameplay/Private/WS2PlayerController.cpp",
            "Source/WS2Gameplay/Public/WS2PlayerController.h",
            "Source/WS2Gameplay/Public/WS2GameMode.h",
            "Source/WS2Gameplay/Private/WS2GameMode.cpp",
            "Source/WS2Gameplay/Private/Proof/WS2ReleaseUiProof.cpp",
            "Source/WS2Gameplay/Private/WS2TouchControls.cpp",
            "Source/WS2Core/Public/WS2DangerLanguage.h", "Source/WS2Gameplay/Private/WS2DangerRender.cpp",
            "Source/WS2Gameplay/Public/WS2Audio.h", "Source/WS2Gameplay/Private/WS2AudioPalette.cpp",
            "Source/WS2Gameplay/Private/WS2Crowd.cpp", "Source/WS2UI/Public/WS2InterfaceStyle.h",
            "Source/WS2UI/Private/WS2InterfaceStyle.cpp", "Source/WS2Gameplay/Private/WS2DangerLanguageTest.cpp",
            "Source/WS2Gameplay/Private/WS2LowVisionTest.cpp", "Source/WS2Gameplay/Private/WS2ShopGuideTest.cpp"):
    p = ROOT / rel
    if not p.exists():
        errors.append(f"missing source {rel}")
    elif sha256(p) not in manifest:
        errors.append(f"source hash not in manifest: {rel}")
dll_hashes = {}
for dll in ("UnrealEditor-WS2Core.dll", "UnrealEditor-WS2UI.dll", "UnrealEditor-WS2Gameplay.dll"):
    p = ROOT / "Binaries/Win64" / dll
    digest = sha256(p)
    dll_hashes[dll] = digest
    if digest not in manifest:
        errors.append(f"DLL hash not in manifest: {dll} {digest}")

# New screenshots must be created after the final DLLs.
dll_mtime = max((ROOT / "Binaries/Win64" / d).stat().st_mtime for d in dll_hashes)
for name in new_pngs:
    p = DOCS / name
    if p.exists() and p.stat().st_mtime + 1 < dll_mtime:
        errors.append(f"new screenshot older than final DLL: {name}")
# No file in the evidence package may be older than the final WS2UI.dll.
ui_mtime = (ROOT / "Binaries/Win64/UnrealEditor-WS2UI.dll").stat().st_mtime
for p in sorted(DOCS.iterdir()):
    if p.is_file() and p.stat().st_mtime + 1 < ui_mtime:
        errors.append(f"evidence file older than final WS2UI.dll: {p.name}")

print("DLL_HASHES " + " ".join(f"{k}={v[:12]}" for k, v in dll_hashes.items()))
print("EVIDENCE_CHECK_OK" if not errors else "EVIDENCE_CHECK_FAILED: " + "; ".join(errors))
raise SystemExit(0 if not errors else 1)
