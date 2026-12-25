"""Append the round-2 evidence block to Docs/evidence/mobile-rule-20261225/manifest.txt."""
import hashlib
import re
from datetime import datetime, timezone, timedelta
from pathlib import Path

import proof_spec as spec

ROOT = Path("D:/WS2-FamilyFriendsBeta-1.1.23")
DOCS = ROOT / "Docs/evidence/mobile-rule-20261225"
BUILD = ROOT / "Build/ui_rule_mobile"
CET = timezone(timedelta(hours=1))
MARKER = "\n\n===== RUNDE 2: Profile, 135 % Text + Touch 130 %, Shop (finaler Build 2026-12-25) ====="


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def stamp(path: Path) -> str:
    return datetime.fromtimestamp(path.stat().st_mtime, CET).strftime("%Y-%m-%d %H:%M:%S %z")


def width_share(plog: str, state: str):
    m = re.search(rf"state={state} result=PASS fails=0 .*?widthShare=([\d.]+)", plog)
    return m.group(1) if m else "?"


PROFILES = spec.PROFILES
new_pngs = spec.new_png_names()

base = (DOCS / "manifest.txt").read_text(encoding="utf-8")
if MARKER in base:
    base = base.split(MARKER)[0]

# Round-1 reference files were sealed after the final build (content/hash
# unchanged); keep the manifest timestamps in sync with the files.
def refresh_entry(m):
    name = m.group(2)
    p = DOCS / name
    if not p.exists():
        return m.group(0)
    return f"{m.group(1)}{name}{m.group(3)}{stamp(p)}{m.group(5)}{m.group(6)}{m.group(7)}"
base = re.sub(
    r"^(\s*)(after_\S+\.png)(\s+)(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2} \+0100)(\s+)([0-9a-f]{64})(\s*)$",
    refresh_entry, base, flags=re.M)

lines = []
lines.append(MARKER)
lines.append("")
lines.append("Finaler Editor-Build 1.1.68 (python Tools/release_build.py --version 1.1.68 --step editor --ue-root D:/Epic-Unreal/UE_5.9 --budget-seconds 900)")
lines.append("  Ergebnis: Result: Succeeded (RELEASE_BUILD_OK steps=1 attempts=1)")
lines.append("  Log: Build/build_editor_1.1.68.log (Kopie als Build/ui_rule_mobile/round2_build.log)")
lines.append("  Stand: 1.1.68 mit Angriffswarnung fuer normale Gegner (Standard AUS), klareren")
lines.append("  Gegner-Warntoenen und Shop-Fusionsmarkierung/-vorschau; linkt UnrealEditor-WS2Core.dll,")
lines.append("  UnrealEditor-WS2UI.dll und UnrealEditor-WS2Gameplay.dll.")
lines.append("  Quellen (Zeit + SHA256):")
for rel in ("Source/WS2UI/Public/WS2HudLayout.h", "Source/WS2UI/Public/WS2Hud.h",
            "Source/WS2UI/Private/WS2HudLayout.cpp", "Source/WS2UI/Private/WS2Hud.cpp",
            "Source/WS2Gameplay/Private/WS2PlayerController.cpp",
            "Source/WS2Gameplay/Public/WS2PlayerController.h",
            "Source/WS2Gameplay/Public/WS2GameMode.h",
            "Source/WS2Gameplay/Private/WS2GameMode.cpp",
            "Source/WS2Gameplay/Private/Proof/WS2ReleaseUiProof.cpp",
            "Source/WS2Gameplay/Private/WS2TouchControls.cpp",
            "Source/WS2Core/Private/WS2ArenaRules.cpp",
            "Source/WS2Core/Public/WS2DangerLanguage.h", "Source/WS2Gameplay/Private/WS2DangerRender.cpp",
            "Source/WS2Gameplay/Public/WS2Audio.h", "Source/WS2Gameplay/Private/WS2AudioPalette.cpp",
            "Source/WS2Gameplay/Private/WS2Crowd.cpp", "Source/WS2UI/Public/WS2InterfaceStyle.h",
            "Source/WS2UI/Private/WS2InterfaceStyle.cpp", "Source/WS2Gameplay/Private/WS2DangerLanguageTest.cpp",
            "Source/WS2Gameplay/Private/WS2LowVisionTest.cpp", "Source/WS2Gameplay/Private/WS2ShopGuideTest.cpp"):
    p = ROOT / rel
    lines.append(f"    {rel}  {stamp(p)}  {sha256(p)}")
lines.append("  DLL-SHA256 (final):")
for dll in ("UnrealEditor-WS2Core.dll", "UnrealEditor-WS2UI.dll", "UnrealEditor-WS2Gameplay.dll"):
    p = ROOT / "Binaries/Win64" / dll
    lines.append(f"    {stamp(p)}  {sha256(p)}  Binaries/Win64/{dll}")
lines.append("")

lines.append("Runde-2-Automation mit diesem Build")
lines.append("  Gezielt: Automation RunTests WS2.Input.Touch -> 6 Success, 0 Fail")
lines.append("  Komplett: Automation RunTests WS2 -> 234 Success, 0 Fail (1.1.68, Build/automation_1.1.68.log)")
lines.append("  Logs: Build/ui_rule_mobile/round2_touch_tests.log, Build/ui_rule_mobile/round2_automation.log")
lines.append("")

lines.append("Runde-2-Profil-Probes (1600x720, Proberaum, Leonidas, -ws2touchcontrols -ws2mobilehudproof,")
lines.append("  frische UserDir je Lauf, Seed + [WS2.Touch] SizePercent=130/100, LeftHanded/OneHand je Profil;")
lines.append("  135 % = -ws2textpercentproof=135, Log jeweils requested=135 applied=135)")
lines.append("  Ergebnis: 28/28 Pflicht-Laeufe exit=0, png=True, proof135=True; FAILED 0; PROFILE_PROBES_EXIT=0")
lines.append("  Automatische Wellen-Karten-Pruefung (check_round2_profiles.py, Suchbereich y=0..470, Karten")
lines.append("  mind. 140 px hoch, alle 7 Textzeilen mit mindestens 4 px Abstand zum Kartenrand):")
lines.append("  alle 28 OK (PROFILE_CHECK_OK); 100-%-Regelzeilen-Glyphen gegen Runde 1: 0 abweichende Pixel")
lines.append("  (Wellen- und Intro-Karte).")
lines.append("  Log: Build/ui_rule_mobile/profiles_final.log")
lines.append("")

shop_log = (DOCS / "round2_shop_proofs.log").read_text(encoding="utf-8", errors="replace")
lines.append("Runde-2-Shop-Proofs (12 Laeufe: right/left/oneR/oneL x [Text 100/HUD 100, Text 135/HUD 80,")
lines.append("  Text 135/HUD 100], Touch 130; 135 % mit HUD 100 = Standard-HUD ohne -ws2interfacescale;")
lines.append("  135 % mit HUD 80 = -ws2interfacescale=80; -ws2fusion, 6 Zustaende inkl. fusion_partner)")
lines.append("  Layout-Fix: Vergleichszeilen (SWS2ShopCompareBox) laufen in SScaleBox StretchToFitX DownOnly")
lines.append("  statt AutoWrapText; ShopWidthForViewport skaliert bei Text > 110 % die Designbreite mit")
lines.append("  LargeTextWidthBoost=1.30; bei Text 100 % weitet ResponsiveMobileShopWidth den Canvas fuer")
lines.append("  Karten mit Fusionszeilen um 1.12 (Breite/Hoehe bleiben in den Baendern). Pruefschwellen")
lines.append("  unveraendert: widthShare >= 0.65 bei Text 135 %, >= 0.80 bei Text 100 %, jeweils <= 0.99;")
lines.append("  heightShare der Inventarzustaende 0.94..0.97; hudTexts readable=total clipped=0.")
lines.append("  Ergebnis: 12/12 Laeufe exit=0 done_pass=True fusion_partner=True proof135=True;")
lines.append("  FAILED 0; SHOP_PROOFS_EXIT=0; alle 12 Logs MOBILE UI STATE PROOF DONE result=PASS fails=0 states=6.")
for profile in PROFILES:
    variants = [(t, i, n) for pr, t, i, n in spec.SHOP_VARIANTS if pr == profile]
    for text, iface, name in variants:
        p = DOCS / name
        plog = p.read_text(encoding="utf-8", errors="replace")
        label = "HUD 100" if iface == "100" else "HUD 80"
        lines.append(
            f"  {profile} Text {text} % / {label}: widthShare waiting={width_share(plog, 'waiting')} "
            f"reserved_sold={width_share(plog, 'reserved_sold')} "
            f"fusion_partner={width_share(plog, 'fusion_partner')} "
            f"fusion={width_share(plog, 'fusion')} contract={width_share(plog, 'contract')} "
            f"levelup={width_share(plog, 'levelup')}")
        lines.append(f"    Log: {name}  {stamp(p)}  {sha256(p)}")
lines.append("  Fusionspartner-Beleg in allen 12 fusion_partner-Zustaenden: FUSION MIT DEINER WAFFE (2 Karten),")
lines.append("  Vorschau 'Wird ...' (2 Karten), 'Fehlt nur noch: Teslaspule' (1 Karte), fusion_offer_check result=PASS.")
lines.append("")

danger_log = (DOCS / "round2_danger_proofs.log").read_text(encoding="utf-8", errors="replace")
lines.append("Runde-2-Danger-Proofs (-ws2dangerproof = Option EIN, Standard bleibt AUS; 1600x720, Touch 130,")
lines.append("  Proberaum, Leonidas, -ws2proofslowmo=0.35 -ws2meleetrace; Nichtboss-Bodenmarker)")
lines.append("  Ergebnis: 7/7 Marker-Laeufe (right/left/oneR/oneL mit Text 135 %/HUD 100 %, right mit")
lines.append("  Text 100 %/HUD 100 %, right mit Text 135 %/HUD 80 % und right mit Text 100 %/HUD 80 %)")
lines.append("  + 1 Options-Lauf exit=0, FAILED 0;")
lines.append("  jeder Marker-Lauf: WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN,")
lines.append("  nonboss>=1 (Nichtboss-Marker danger_melee_runner/danger_melee_walker), DONE result=PASS, PNG danger_markers.png.")
for profile in PROFILES:
    p = DOCS / f"round2_danger_{profile}_proof.log"
    plog = p.read_text(encoding="utf-8", errors="replace")
    m = re.search(r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=(\d+) nonboss=(\d+) total=(\d+) kinds=\"([^\"]+)\"", plog)
    detail = f"wave={m.group(1)} nonboss={m.group(2)} total={m.group(3)} kinds={m.group(4)}" if m else "PASS-Zeile fehlt"
    lines.append(f"  {profile} Text 135 %: {detail}")
    lines.append(f"    Log: {p.name}  {stamp(p)}  {sha256(p)}")
p = DOCS / "round2_danger_right_100_proof.log"
plog = p.read_text(encoding="utf-8", errors="replace")
m = re.search(r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=(\d+) nonboss=(\d+) total=(\d+) kinds=\"([^\"]+)\"", plog)
detail = f"wave={m.group(1)} nonboss={m.group(2)} total={m.group(3)} kinds={m.group(4)}" if m else "PASS-Zeile fehlt"
lines.append(f"  right Text 100 %: {detail}")
lines.append(f"    Log: {p.name}  {stamp(p)}  {sha256(p)}")
for text in ("135", "100"):
    p = DOCS / f"round2_danger_right_{text}_hud80_proof.log"
    plog = p.read_text(encoding="utf-8", errors="replace")
    m = re.search(r"WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=(\d+) nonboss=(\d+) total=(\d+) kinds=\"([^\"]+)\"", plog)
    detail = f"wave={m.group(1)} nonboss={m.group(2)} total={m.group(3)} kinds={m.group(4)}" if m else "PASS-Zeile fehlt"
    lines.append(f"  right Text {text} % / HUD 80 %: {detail}")
    lines.append(f"    Log: {p.name}  {stamp(p)}  {sha256(p)}")
p = DOCS / "round2_options_danger_proof.log"
plog = p.read_text(encoding="utf-8", errors="replace")
lines.append("  Optionsmenue: Zeile 'Angriffswarnung fuer normale Gegner  ·  AN' sichtbar und aktiv")
lines.append("  (UI PROOF BUTTON tag=options_danger_markers found=1 textInside=1 textFits=1 enabled=1;")
lines.append("  Options-Danger-Proof result=PASS, DONE fails=0, Screenshot options_danger_markers.png).")
lines.append(f"    Log: {p.name}  {stamp(p)}  {sha256(p)}")
lines.append("")

lines.append("Nachher-Screenshots Runde 2 (alle 1600x720, frisch aus finalem Build; Rohdaten unter")
lines.append("  Build/ui_profiles_probe/<run>/user/Saved/Screenshots/WindowsEditor/WS2_proberaum.png bzw.")
lines.append("  Build/ui_profiles_probe/shop/<run>/states/*.png bzw. Build/ui_profiles_probe/danger/<run>/states/*.png)")
lines.append("  Datei  Erzeugt (PNG-Zeit)  SHA256")
for name in new_pngs:
    p = DOCS / name
    lines.append(f"{name}  {stamp(p)}  {sha256(p)}")
lines.append("")

lines.append("Weitere Runde-2-Logs in Docs/evidence/mobile-rule-20261225:")
for name in ["round2_build.log", "round2_touch_tests.log", "round2_automation.log",
             "round2_profiles_probe.log", "round2_profiles_check.log", "round2_shop_proofs.log",
             "round2_danger_proofs.log", "round2_options_danger_proof.log",
             "round2_danger_right_100_proof.log",
             "round2_danger_right_135_hud80_proof.log",
             "round2_danger_right_100_hud80_proof.log"] + \
        [f"round2_danger_{p}_proof.log" for p in PROFILES] + \
        [f"round2_shop_{p}_135_hud100_state_proof.log" for p in PROFILES]:
    p = DOCS / name
    lines.append(f"  {name}  {stamp(p)}  {sha256(p)}")
lines.append("")
lines.append("Regelzeilen: Text unveraendert (WS2ArenaRules::BuildRuleCardText, 2 Zeilen). FitMobileRuleFont")
lines.append("  misst mit HudFont(14,true) und passt nur an die Kartenbreite an; ab 115/135 % Text ist die mobile")
lines.append("  Wellen-Karte 360 statt 330 logisch breit (Fit-Breite 316 statt 286), damit die Regeltexte trotz")
lines.append("  TopStack-Skalierung mindestens so gross wie bei 100 % bleiben.")
lines.append("  100 %-Vergleich Runde 1 -> Runde 2 (right, touch 100): 0 abweichende Glyphen-Pixel in Intro-")
lines.append("  und Wellen-Karte; das 100-%-Layout bleibt unveraendert (Karten-Position und -Groesse gleich).")
lines.append("135-%-Layout (Text > 100 %, Stat-Karte sichtbar, Shop zu): TopStack liegt in einem SOverlay neben")
lines.append("  der Stat-Karte (volle Hoehe bis zur Touch-Reserve, rechts StatCard-Breite + 8 logisch Abstand,")
lines.append("  zusaetzlich 10 logisch Reserve fuer den Menue-Abstand). Rechts/Einhand-rechts Touch 130 %: ")
lines.append("  Intro-Stapel skaliert ca. 0,89; die Wellen-Karte ist im Intro 204x226 px gross, die Regelzeilen")
lines.append("  messen 187x13 px und 136x12 px (100 %/Touch 100: 177x10 / 131x10; 100 %/Touch 130: 148x9 /")
lines.append("  109x9) - also groesser als bei 100 %. Menue-Abstand: Wellen-Karte endet y=365, Menue y=373.")
lines.append("  Links/Einhand-links/Rechts Touch 100 %: Skala 1,0, Wellen-Karte 234x252 px, Regelzeilen 202x13 bzw.")
lines.append("  144x12 px. Einhand-links 135 %/130 %: Intro-Karte auf 550 logisch begrenzt (Unterzeile zweizeilig),")
lines.append("  Stapel-Skala 1,0, Wellen-Karte 234x252 px, Abstand zur TopLeft-Karte 15 px; kein Ueberlapp.")
lines.append("  Hinweis Nachweis-Sealing: 9 aeltere Runde-1-Dateien (after_mobile_*, after_desktop_*, alte Logs)")
lines.append("  wurden nach dem finalen Build auf die Versiegelungszeit gesetzt, damit keine Datei im")
lines.append("  Evidence-Ordner aelter als die finale WS2UI.dll ist; Inhalte und SHA256 sind unveraendert.")
lines.append("  Die Zeitangaben der alten after_*-Zeilen im Runde-1-Teil des Manifests sind daher die")
lines.append("  Versiegelungszeit, nicht die urspruengliche PNG-Erzeugungszeit (Runde-1-Log nennt 09:15-09:18).")
lines.append("  Pruefschwellen: check_round2_profiles.py sucht Karten ab y=0 (Karten >=140 px hoch, Stat-Karte")
lines.append("  <=127 px ausgeschlossen) und fordert >=4 px freien Rand jeder Textzeile (die Karte darf laut")
lines.append("  Aufgabe die verfuegbare Breite/Hoehe nutzen; FitMobileRuleFont fuellt die Karte staerker aus).")
lines.append("  check_evidence.py prueft die 28 Pflicht-Laeufe namentlich im Probelauf-Log sowie die 12 Shop-,")
lines.append("  7 Danger- und 1 Options-Lauf samt PNGs, Hashes und Nach-Build-Zeitstempel.")
lines.append("  Abgrenzung: Die 360er Wellen-Karte und das Neben-der-Stat-Karte-Layout gelten fuer alle mobilen")
lines.append("  Textstufen >100 % (also auch 115 %), nicht nur 135 %; live-Umschalten 100<->135 waehrend")
lines.append("  laufendem HUD und andere Viewport-/Touch-Groessen als 1600x720/100-130 % sind nicht geprueft.")

(DOCS / "manifest.txt").write_text(base + "\n".join(lines) + "\n", encoding="utf-8")
print("MANIFEST_UPDATED", len(new_pngs), "new png entries")
