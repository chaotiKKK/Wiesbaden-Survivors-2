# Sichtprüfung: Sonderregel-Zeile und Touch-Bedienelemente im Mobil-/Touch-HUD

Echte Slate-Screenshots aus dem laufenden Spiel (UnrealEditor-Cmd, `-game -RenderOffscreen -dx12 -sm6 -WARP`,
frisches Benutzerverzeichnis je Lauf, keine Handbearbeitung der Bilder). Mobil = 1600x720 mit
`-ws2touchcontrols -ws2mobilehudproof`, Desktop = 1280x720. Textgröße 100 %, zusätzlich 135 %
(`-ws2textpercentproof=135`, im Log jeweils `requested=135 applied=135`). Die Mobil-Bilder zeigen die
Standardkonfiguration: Touch-Größe 100 %, rechtshändig, Zwei-Hand.

Die **Nachher-Bilder** (`after_*`) und Runde-2-Bilder stammen in 1.1.68 aus dem finalen Build vom
2026-12-25 (Build-Zeit, DLL-Hashes in `manifest.txt`, siehe Nachtrag 1.1.68). Die Runde-1-Referenzbilder
(`after_mobile_*`, `after_desktop_*`) bleiben als Pixelreferenz aus dem 09:14-Build erhalten; beim
Versiegeln wurde nur ihr Zeitstempel erneuert. Die **Vorher-Bilder** (`before_*`) zeigen absichtlich den
Stand vor der Regelzeilen-Korrektur (07:40). Build-Zeit, DLL-Hashes, Bildzeiten und Bild-Hashes stehen in
`manifest.txt`.

## Nachtrag 1.1.68 (25. Dezember 2026)

- **Build:** Der finale lokale Release-Lauf 1.1.68 (`python Tools/release_all.py --version 1.1.68 --stop-after-sim`)
  endete mit `RELEASE_ALL_LOCAL_OK v1.1.68` (`Build/release_all_1.1.68_local.log`) inklusive Shipping, Editor,
  BuildCookRun, Windows-ZIP, Android-APK, Delta und Update-Simulation. Der finale Editor-Build
  (`Build/build_editor_1.1.68.log`) endete mit `Result: Succeeded` und `RELEASE_BUILD_OK steps=1`. Die finalen
  Zeitstempel und SHA-256-Werte von `UnrealEditor-WS2Core.dll`, `UnrealEditor-WS2UI.dll` und
  `UnrealEditor-WS2Gameplay.dll` stehen in `manifest.txt`; alle neuen Belege sind juenger als diese DLLs.
- **Tests:** UE-Automation `WS2.` 234 Success, 0 Fail auf dem finalen Build
  (`Build/automation_1.1.68.log`); `WS2.Input.Touch` 6 Success, 0 Fail (`round2_touch_tests.log`);
  Python-Tests 443 OK, 2 Umgebungs-Skips (`Build/unittest_1.1.68.log`);
  `Tools/check_touch_controls.py` `TOUCH_CONTROLS_CHECK_OK controls=10 tests=6`;
  `Tools/package_windows_release.py --check-docs` `DOC_ARTIFACTS_OK`.
- **Neue Inhalte 1.1.68:** Option `Angriffswarnung für normale Gegner` (Standard AUS, `WS2.Interface`
  `EnemyDangerMarkers`) mit Nichtboss-Bodenmarkern und lauteren/klareren Gegner-Warntönen; im Shop
  Fusionsmarkierung (`FUSION MIT DEINER WAFFE`/`FUSIONSBASIS`/`FUSIONSZUTAT`), Vorschau
  `Wird <Fusion> · Danach: <Gewinne>` und fehlende Partner (`Fehlt ...`). Die Desktop-Fusionsansicht
  öffnet ohne Rezeptliste (Button „Rezepte“); im Layout-Test `WS2.UI.Shop.LayoutGeometry` erreicht sie
  bei 1280×720 und 100 % Text wieder Skala 0,725 (≥ 0,70) statt 0,581. Preis-, Mangel- und Fusionszeilen
  skalieren bei großen Texten herunter, statt zu klemmen; die Vergleichszeilen laufen in einer
  `SScaleBox` (`StretchToFitX`, `DownOnly`) einzeilig, und `ShopWidthForViewport` skaliert bei Text > 110 %
  die Designbreite mit `LargeTextWidthBoost` (1,30). Bei Text 100 % weitet `ResponsiveMobileShopWidth` den
  Canvas für Karten mit Fusionszeilen um 1,12, damit die Zusatzzeilen die Breitenschwelle 0,80 nicht
  unterschreiten.
- **Profil-Läufe 1.1.68:** 28 Läufe (20 Pflicht-Läufe right/left/oneR/oneL × 100/135 % Text × intro/wave
  mit Touch 130 % sowie right mit Touch 100 %; zusätzlich 8 Läufe mit HUD 100 %), alle `exit=0`,
  `png=True`, `proof135=True`; `FAILED 0`, `PROFILE_PROBES_EXIT=0` (`round2_profiles_probe.log`).
  `check_round2_profiles.py` prüft die 20 Pflichtbilder: alle OK, `PROFILE_CHECK_OK`
  (`round2_profiles_check.log`).
- **Shop-Proofs 1.1.68:** 12 Läufe = right/left/oneR/oneL × [Text 100 %/HUD 100 %, Text 135 %/HUD 80 %
  (`-ws2interfacescale=80`), Text 135 %/HUD 100 % (Standard-HUD)], Touch 130 %, `-ws2fusion`, je 6 Zustände
  (waiting, reserved_sold, fusion_partner, fusion, contract, levelup): alle `exit=0 done_pass=True
  fusion_partner=True proof135=True`, `FAILED 0`, `SHOP_PROOFS_EXIT=0` (`round2_shop_proofs.log`). Alle 12
  `ui_state_proof.log` enden mit `MOBILE UI STATE PROOF DONE result=PASS fails=0 states=6`; jeder Zustand
  `result=PASS fails=0`, `clipped=0`, und `widthShare` liegt bei Text 135 % ≥ 0,65 (HUD 100 % und HUD 80 %)
  bzw. bei Text 100 % ≥ 0,80, jeweils ≤ 0,99. Der HUD-80-%-Lauf bleibt erhalten (Logs
  `round2_shop_<profil>_135_state_proof.log`), die HUD-100-%-Läufe heißen
  `round2_shop_<profil>_135_hud100_state_proof.log`.
- **Fusionspartner-Beleg:** Der Zustand `fusion_partner` setzt für den Proof echte Angebote (Teslaspule als
  fertige Fusion mit gehaltener Waffe, Löschwasserstrahl mit fehlendem Partner, Kurhaus-Kaffee, Ewige Sirene).
  In allen 12 Läufen loggt der Proof je Karte `fusion_offer state=fusion_partner ...`: zweimal
  `FUSION MIT DEINER WAFFE`, zweimal `Wird Gewitterstrahl · Danach: +10 % Schaden · +Schock-Effekt ·
  +Betäubung 0,2 s`, einmal `Fehlt nur noch: Teslaspule`; alle Zeilen `visible=1 fits=1 insideCard=1`,
  `fusion_offer_check state=fusion_partner partner_cards=2 preview_cards=2 missing_cards=1 bad_lines=0
  result=PASS`. Die Screenshots `after_shop_<profil>_<text>_text_fusion_partner.png` und
  `after_shop_<profil>_135_hud100_fusion_partner.png` zeigen die Karte sichtbar.
- **Danger-/Options-Beleg:** Sieben Marker-Läufe (1600×720, Touch 130 %, Proberaum, Leonidas, `-ws2dangerproof` =
  Option EIN, Standard bleibt AUS, `-ws2proofslowmo=0.35 -ws2meleetrace`): right/left/oneR/oneL bei Text 135 %/HUD 100 %,
  right bei Text 100 %/HUD 100 %, right bei Text 135 %/HUD 80 % und right bei Text 100 %/HUD 80 %. Jeder Lauf loggt
  `WS2 DANGER MARKER PROOF state=markers result=PASS enabled=1 option=AN wave=1 nonboss>=1 total>=1
  kinds="danger_melee_runner" bzw. "danger_melee_walker"` und `DONE result=PASS`;
  `after_danger_marker_<profil>_135_hud100.png`, `after_danger_marker_right_100_text100.png`,
  `after_danger_marker_right_135_hud80.png` und `after_danger_marker_right_100_hud80.png` zeigen die
  sichtbare Nichtboss-Bodenmarkierung im laufenden Spiel. Ein weiterer Lauf öffnet mit
  `-ws2dangerproof` das Optionsmenü und belegt die sichtbare Zeile `Angriffswarnung für normale Gegner · AN`
  (`UI PROOF BUTTON tag=options_danger_markers found=1 textInside=1 textFits=1 enabled=1`, `OPTIONS DANGER PROOF
  result=PASS`, `DONE fails=0`) sowie `after_options_danger_markers.png`. Logs:
  `round2_danger_<profil>_proof.log`, `round2_danger_right_100_proof.log`,
  `round2_danger_right_135_hud80_proof.log`, `round2_danger_right_100_hud80_proof.log`,
  `round2_options_danger_proof.log`, `round2_danger_proofs.log`.
- **Sichtprüfung:** Die `after_profile_*`-, `after_shop_*`-, `after_danger_marker_*`- und
  `after_options_danger_markers*`-Bilder wurden durch die 1.1.68-Aufnahmen ersetzt und gesichtet:
  Wellen-Karten vollständig mit Rand, Shop-Panel innerhalb 1600×720, keine überlappenden Touch-/HUD-Tasten,
  alle Schaltflächen innerhalb ihrer Karten, Fusionspartner-Karte mit Tag/Vorschau/Fehlt-Zeile, Optionszeile
  „AN“ und Nichtboss-Bodenmarker im Spielbild. Die Fusionstexte selbst werden zusätzlich durch
  `WS2.UI.Shop.FusionOfferCards` und `WS2.UI.Shop.LayoutGeometry` (echte Karten-Widgets, Desktop 1280×720,
  Mobil 1600×720 und 1024×720, Text 100/135 %) geprüft.
- **Nachweis-Check:** `check_evidence.py` → `EVIDENCE_CHECK_OK` (66 neue PNGs, 12 Shop-Logs, 7 Danger-Logs,
  1 Options-Log, Manifest-Hashes und Nach-Build-Zeitstempel).
- **Grenze:** Die echte Android-Geräteabnahme (Poco F7 Pro) steht aus; nicht geprüft sind Live-Umschalten
  100 %↔135 % während laufendem HUD sowie andere Viewport-/Touch-Größen als 1600×720/100–130 %.

## Befund vor der Korrektur

| Bild | Befund |
| --- | --- |
| `before_mobile_intro_proberaum.png` | Intro-Karte: Regelzeile brach mit einzelnem „Run“ in die zweite Zeile um. |
| `before_mobile_wave_proberaum.png` | Wellen-Karte: Regelzeile wurde auf einen sehr kleinen Einzeiler gestaucht und war kaum lesbar. |
| Desktop (gleicher Code) | Wellen-Karte schnitt die Regelzeile am rechten Rand ab („…pro R“). |
| Mobil bei 135 % Text (früherer Build) | Touch-Tasten: Glyph und Beschriftung wuchsen aus den festen Kacheln heraus; die unterste Taste „A / Feuern“ wurde am unteren Bildrand abgeschnitten. |

## Korrektur

- `WS2ArenaRules::BuildRuleCardText()` teilt die gespeicherte Regelzeile an „ — “ in zwei Zeilen:
  Zeile 1 nennt die Regel („SONDERREGEL · Trockenübung“), Zeile 2 die Wirkung („1 Gratis-Reroll pro Run“).
  Die gespeicherte und replizierte Regelzeile im Run-State bleibt unverändert einzeilig.
- `SWS2Hud::ArenaIntroRule()` nutzt diesen Helfer für Intro- und Wellen-Karte. Die Wellen-Karte zentriert
  beide Zeilen und staut sie nicht mehr in eine Zeile.
- `WS2HudLayout::Constants::MobileTopStackBottomReserve` stieg von 430 auf 450, Low Vision von 540 auf 560:
  Bei 135 % Text berührte die Wellen-Karte mit sichtbarem Intro sonst die Menü-Schaltfläche. Bei 100 %
  bleibt die Lage der Karten unverändert.
- `WS2TouchControls.cpp`: Der gemeinsame Baustein `ButtonFace` legt Glyph und Beschriftung in eine
  einzige `SScaleBox` mit `ScaleToFit` und `DownOnly`. `TouchButton` und die große Shop-Taste `SlapButton`
  nutzen ihn beide; die doppelte innere Label-`SScaleBox` in `TouchButton` ist entfernt. Kachelgrößen,
  Abstände und Tastenpositionen bleiben gleich. Bei 100 % bleiben Textgröße und -lage gleich; bei 135 %
  wird der Tasteninhalt so weit verkleinert, dass Glyph und Beschriftung vollständig innerhalb der Taste
  bleiben. Die Regelzeilen und HUD-Karten wurden dabei nicht verändert.

## Nach der Korrektur (finaler Build)

| Bild | Inhalt |
| --- | --- |
| `after_mobile_intro_proberaum.png` | Mobil, Proberaum, 100 %: Intro-Karte mit zwei sauberen Regelzeilen, darunter die Wellen-Karte; alle Touch-Tasten und Beschriftungen vollständig. |
| `after_mobile_wave_proberaum.png` | Mobil, Proberaum, 100 %, nach dem Intro: Wellen-Karte mit zwei zentrierten Regelzeilen; alle Touch-Tasten und Beschriftungen vollständig. |
| `after_mobile_intro_proberaum_text135.png` | Mobil, Proberaum, 135 %: Intro und Wellen-Karte vollständig lesbar, Abstand zur Menü-Schaltfläche frei; alle Touch-Tasten mit Beschriftungen vollständig sichtbar. |
| `after_mobile_wave_proberaum_text135.png` | Mobil, Proberaum, 135 %, ohne Intro: Wellen-Karte vollständig, Abstand zur Menü-Schaltfläche frei; „A / Feuern“ vollständig innerhalb der Taste und oberhalb des unteren Bildrands. |
| `after_mobile_intro_neroberg.png` | Mobil, Neroberg, 100 % (längste Regelzeile „Gegner haben 10 % mehr Leben“): beide Zeilen vollständig, Touch-Tasten vollständig. |
| `after_mobile_intro_neroberg_text135.png` | Mobil, Neroberg, 135 %: längste Regelzeile in Intro- und Wellen-Karte vollständig lesbar; alle Touch-Tasten mit Beschriftungen vollständig sichtbar. |
| `after_desktop_intro_proberaum.png` | Desktop 1280x720: Intro- und Wellen-Karte ebenfalls zweizeilig, Regelzeilen vollständig. |

Alle Nachher-Bilder wurden gesichtet: Die Texte der Intro- und Wellen-Karte sind vollständig und nicht
abgeschnitten; in dieser Konfiguration überlappen die Karten nicht mit den Touch- bzw. Menü-Schaltflächen.
Die Touch-Bedienelemente (Steuerkreuz, L/X/Y/B/R/A, Menü) sind bei 100 % und 135 % Text vollständig sichtbar;
alle Beschriftungen liegen innerhalb der Tasten, die A-Taste mit „Feuern“ endet oberhalb des unteren Bildrands.
Bei 100 % bleiben Textgröße und -lage gleich (Stichprobe Wellen-Bild gegen den vorherigen Build: Tasten
L/X/B/R/A und D-Pad unten pixelgleich; an D-Pad oben/links/rechts und Y unterscheiden sich je 6–7
Antialias-Pixel an der rechten Beschriftungskante durch die einzelne statt doppelte `SScaleBox`, Füllfläche
und Position sind gleich; die A-Taste endet 8 Pixel über dem unteren Bildrand, Tastenkante y=711 bei
Bildhöhe 720).

Nicht Gegenstand dieser Runde-1-Sichtprüfung waren andere Touch-Profile (Linkshänder, Einhand, Shop) und die
Kombination aus 135 % Text mit Touch-Größe über 100 %. Diese Punkte sind in **Runde 2** (unten) umgesetzt und
belegt. Der damals vorbestehende Übergriff der Menü-Schaltfläche auf die untere Statuszeile der Wellen-Karte
(„0/20 · Boss 5“) bei 135 % Text / Touch-Größe 130 % ist behoben; die Runde-1-Bilder bleiben als Referenz für
die Pixelgleichheit der Regelzeilen bei 100 % erhalten. Die Runde-2-Bilder wurden für 1.1.68 mit dem finalen
Build fuer 1.1.68 neu aufgenommen (siehe Nachtrag 1.1.68 oben und `manifest.txt`).

## Prüfungen Runde 1 (09:14-Build, historischer Nachweis der Regelzeilen-Korrektur)

- Editor-Build: `Result: Succeeded` (2026-12-25 09:14, DLL-Link 09:14:57; kompiliert `WS2TouchControls.cpp`).
- Gezielte Touch-Automation (`Automation RunTests WS2.Input.Touch`): 6 Success, 0 Fail
  (2026-12-25 09:15:00–09:15:12, `Build/ui_rule_mobile/touch_fix_tests.log`).
- Komplette WS2-Automation (`Automation RunTests WS2`, alle 233 Tests): 233 Success, 0 Fail
  (2026-12-25 09:15:14–09:15:39, `Build/ui_rule_mobile/touch_fix_automation.log`). Der Katalog-Test prüft
  für alle 8 Regeln, dass der Kartentext aus genau zwei nicht-leeren Zeilen (Regelkopf + Wirkung) besteht,
  sowie die zweizeilige Anzeige in Desktop- und Touch-HUD und das Ausblenden bei leerer Regelzeile.
- Hinweis: Die echte Android-Abnahme auf dem Poco F7 Pro ist damit nicht ersetzt.

## Runde 2: Alle Touch-Profile, 135 % Text + Touch 130 %, Shop, Fusionspartner, Danger-Option (1.1.68)

**Hinweis:** Dieser Abschnitt beschreibt den Runde-2-Aufbau, erweitert fuer 1.1.68 um den 135-%-Shop mit
HUD 100 %, den Fusionspartner-Zustand und die Danger-/Options-Belege. Alle Bilder und Logs in diesem Ordner
wurden fuer 1.1.68 mit dem finalen Build aufgenommen; Build-, Test- und DLL-Staende stehen im
**Nachtrag 1.1.68** oben und in `manifest.txt`.

**Build:** Finaler Editor-Build 1.1.68 (`RELEASE_BUILD_OK steps=1`, `round2_build.log`); die finalen DLLs
(`UnrealEditor-WS2UI.dll`, `UnrealEditor-WS2Gameplay.dll`) enthalten `WS2Hud.cpp` (Vergleichszeilen in
`SScaleBox` einzeilig, Layout ab 115/135 % Text neben der Stat-Karte, 360er Wellen-Karte,
`FitMobileRuleFont`, Intro-Breitenbegrenzung fuer Einhand-links), `WS2HudLayout.cpp` (`LargeTextWidthBoost`
1,30 in `ShopWidthForViewport`), die Touch-Profil-Abwehr, `ShopSlapReserve`, Shop-Kompaktierung,
Fusionspartner-Proof und Danger-/Options-Proof.

### Aenderungen gegenueber Runde 1

- **Touch-Profile klar halten:** `FMobileTouchHudParams` (in `WS2HudLayout.h`) beschreibt die aktive
  Touch-Geometrie (links/rechts, Einhand, Groesse, Raender, Menue-Position, `ShopSlapReserve`). Der HUD nutzt
  das fuer den Abstand der Kartenleiste nach links/rechts/unten (`MobileTouchStackReserve`,
  `MobileTouchTopLeftShift`, `MobileTouchStackRightInset`). Bei Rechtshaender/Einhand-rechts mit Touch 130
  reserviert die Leiste den Platz bis ueber die Menue-Taste (Reserve 533 logisch statt 450); so endet die
  Wellen-Karte oberhalb von „Menue“ und die Statuszeile „0/20 · Boss 5“ bleibt frei.
- **Shop:** `WS2PlayerController` setzt `TouchHud.ShopSlapReserve = max(0, Margin + ShopCell + 10 - 14)`;
  `MobileTouchStackRightInset` prueft diesen Shop-Zweig **vor** dem Einhand-Guard, damit die grosse
  „Schelle“-Taste (Y) auch im Einhand-Shop nicht in die Kartenleiste ragt. Fuer 135 %/HUD 80 % ist die
  Shop-Leiste kompakt: `ShopMobileVerticalInset` 5 → 3, mobile Paddings der optionalen/leeren Slots und
  Karten auf 0–1, Vergleichszeilen-Font mobil 16 → 15,5 (kein Clipping von „Faehigkeits-Abklingzeit“).
  Desktop-Paddings und -Schriften bleiben unveraendert.
- **Proof-Baender:** `CheckMobileStateSnapshot` deckt die aktuellen Shop-Inhalte ab (Breite 0,80–0,99;
  Hoehe waiting 0,30–0,36, levelup 0,50–0,82, merchant 0,94–0,97; Grosstext min. Breite 0,65, max. Hoehe
  0,99) und prueft zusaetzlich, dass Touch-Buttons weder Top-Karten noch das Shop-Panel ueberlappen.
  Die alten synthetischen Test-Snapshots (Waiting .316, Sold .960, LevelUp .535 usw.) bleiben gueltig.
- **Regelzeilen unveraendert, aber vollstaendig:** Der Regelzeilen-Text kommt weiter aus
  `WS2ArenaRules::BuildRuleCardText()` (zwei Zeilen, Inhalt unveraendert). In der Wellen-Karte misst
  `FitMobileRuleFont` die beiden Zeilen mit `HudFont(14, true)` und verkleinert die Schrift nur so weit,
  dass sie in die Kartenbreite passt (`HudMetric(Kartenbreite) - 44`). Bei 100 % Text bleibt die
  Schriftgroesse 14 und die Karte 330 logisch breit. Ab 115/135 % Text ist die mobile Wellen-Karte
  360 logisch breit (Fit-Breite 316 statt 286 logisch); dadurch bleiben die Regeltexte trotz der
  TopStack-Skalierung groesser als bei 100 % (Messwerte unten).
- **135-%-Layout (Intro + Welle):** Bei Text > 100 %, sichtbarer Stat-Karte und geschlossenem Shop liegt
  der TopStack in einem `SOverlay` neben der Stat-Karte und nutzt die volle Hoehe von oben bis zur
  Touch-Reserve (Abstand rechts = Stat-Karten-Breite + 8 logisch, unten Reserve + 10 logisch fuer den
  Menue-Abstand). Die fruehere Stauchung auf 0,57 (Rechts/Einhand-rechts) bzw. 0,71 (Links/Einhand-links)
  ist damit behoben: Der Stapel skaliert nur noch ca. 0,89 (Rechts/Einhand-rechts mit Touch 130 %) bzw.
  gar nicht (Links/Einhand-links und Touch 100 %). Einhand-links begrenzt die Intro-Karte auf 550 logisch,
  damit ihre Unterzeile zweizeilig umbricht und 15 px Abstand zur TopLeft-Karte bleiben; die Regelzeilen
  bleiben dabei vollstaendig und einzeilig.

### Profil-Screenshots (Rechtshaender, Linkshaender, Einhand rechts/links, Touch 130 %)

Konfiguration: 1600×720, Proberaum, `-ws2touchcontrols -ws2mobilehudproof`, je Lauf frisches UserDir mit
Seed + `[WS2.Touch] SizePercent=130` (bzw. 100), `LeftHanded`/`OneHand` je Profil; 135 % ueber
`-ws2textpercentproof=135` (Log `requested=135 applied=135`). Jeweils Intro (2 s) und Welle (8 s):

- Rechtshaender 100 %/130 %: `after_profile_right_100_text_intro.png`, `after_profile_right_100_text_wave.png`
- Rechtshaender 135 %/130 %: `after_profile_right_135_text_intro.png`, `after_profile_right_135_text_wave.png`
- Linkshaender 100 %/130 %: `after_profile_left_100_text_intro.png`, `after_profile_left_100_text_wave.png`
- Linkshaender 135 %/130 %: `after_profile_left_135_text_intro.png`, `after_profile_left_135_text_wave.png`
- Einhand rechts 100 %/130 %: `after_profile_oneR_100_text_intro.png`, `after_profile_oneR_100_text_wave.png`
- Einhand rechts 135 %/130 %: `after_profile_oneR_135_text_intro.png`, `after_profile_oneR_135_text_wave.png`
- Einhand links 100 %/130 %: `after_profile_oneL_100_text_intro.png`, `after_profile_oneL_100_text_wave.png`
- Einhand links 135 %/130 %: `after_profile_oneL_135_text_intro.png`, `after_profile_oneL_135_text_wave.png`
- Touch-100-Baselines (rechtshaendig, Touch 100 %):
  `after_profile_right_100_text100_intro.png`, `after_profile_right_100_text100_wave.png`,
  `after_profile_right_135_text100_intro.png`, `after_profile_right_135_text100_wave.png`

Alle 20 Pflicht-Laeufe (die 20 Screenshots) endeten mit `exit=0`, `png=True`, `proof135=True` (`round2_profiles_probe.log`; `FAILED 0`). Sichtprüfung
an den Kontaktbogen und Einzelbildern: alle Tasten (D-Pad, L/X/Y/B/R/A, Menue) samt Beschriftungen sind
vollstaendig im Bild und innerhalb ihrer Kacheln; die Wellen- und Intro-Karten ueberlappen keine Tasten oder
Menue; die Regelzeilen in Intro- und Wellen-Karte sind in allen Profilen und beiden Textgroessen vollstaendig
lesbar (auch bei 135 %/130 % in der gestauchten Wellen-Karte). Die automatische Pruefung
`check_round2_profiles.py` bestaetigt fuer alle 20 Bilder: Wellen-Karte erkannt (Suchbereich y=0..470,
Kartenhoehe >= 140 px; die Stat-Karte mit max. 127 px wird dadurch nie als Wellen-Karte gewertet), 7 Textzeilen,
jede Zeile mit mindestens 4 px Abstand zum Kartenrand (`PROFILE_CHECK_OK`; engster Fall 8 px bei
135 %/130 % rechts/Einhand-rechts, sonst 15–18 px).

### Regelzeilen-Pixelgleichheit bei 100 % (Runde 1 → Runde 2)

Die 100-%-Baselines (`after_profile_right_100_text100_intro.png`, `after_profile_right_100_text100_wave.png`)
wurden gegen die Runde-1-Bilder (`after_mobile_intro_proberaum.png`, `after_mobile_wave_proberaum.png`) auf
Glyphen-Ebene verglichen: Regelzeilen in Intro-Karte und Wellen-Karte haben **0 abweichende Pixel** (identische
Glyphenmaske, identische x-Ausdehnung und identische Kartenposition; 100-%-Layout unveraendert). Die
Regelzeilen-Inhalte sind unveraendert; die 100-%-Regelzeilen messen in der Wellen-Karte 177×10 px und
131×10 px (Rechts, Touch 100 %), bei Rechts/Touch 130 % 148×9 px und 109×9 px.

### Shop-Screenshots (4 Profile × 3 Konfigurationen, Touch 130 %, 6 Zustaende)

Konfiguration: 1600×720, `arena=kurpark?hero=leonidas`, `-ws2fusion`, Kampagnen-Proof bis zum Shop
(`-ws2shoptestsolo=1 -ws2campaignproof … -ws2campaignproofwaves=6 -ws2wavecap=2`,
`-ws2campaignproofrunseed=1146 -ws2fast=10`), `-ws2mobileuistatehold` und `-ws2mobileuistatedir`.
Je Profil drei Laeufe:

- **Text 100 % / HUD 100 %:** `-ws2textpercentproof` nicht gesetzt, `-ws2interfacescale` nicht gesetzt.
- **Text 135 % / HUD 80 %:** `-ws2textpercentproof=135 -ws2interfacescale=80` (bisherige dokumentierte
  Konvention Interface-Skalierung 80 %, bleibt als eigener Lauf erhalten).
- **Text 135 % / HUD 100 %:** `-ws2textpercentproof=135` ohne `-ws2interfacescale` (unveraenderte
  Standard-HUD-Skalierung 100 %).

Jeder Lauf zeigt sechs Zustaende (waiting, reserved_sold, fusion_partner, fusion, contract, levelup);
belegt sind waiting, fusion und fusion_partner in allen 12 Laeufen sowie contract und levelup fuer
Rechtshaender 135 %/HUD 80 %. Die Fusionstexte sind zusaetzlich in `fusion_partner` mit echten
Fusionspartner-Angeboten belegt.

- Rechtshaender 100 %: `after_shop_right_100_text_waiting.png`, `after_shop_right_100_text_fusion.png`,
  `after_shop_right_100_text_fusion_partner.png`
- Rechtshaender 135 %/HUD 80 %: `after_shop_right_135_text_waiting.png`, `after_shop_right_135_text_fusion.png`,
  `after_shop_right_135_text_fusion_partner.png`, `after_shop_right_135_text_contract.png`,
  `after_shop_right_135_text_levelup.png`
- Linkshaender 100 %: `after_shop_left_100_text_waiting.png`, `after_shop_left_100_text_fusion.png`,
  `after_shop_left_100_text_fusion_partner.png`
- Linkshaender 135 %/HUD 80 %: `after_shop_left_135_text_waiting.png`, `after_shop_left_135_text_fusion.png`,
  `after_shop_left_135_text_fusion_partner.png`
- Einhand rechts 100 %: `after_shop_oneR_100_text_waiting.png`, `after_shop_oneR_100_text_fusion.png`,
  `after_shop_oneR_100_text_fusion_partner.png`
- Einhand rechts 135 %/HUD 80 %: `after_shop_oneR_135_text_waiting.png`, `after_shop_oneR_135_text_fusion.png`,
  `after_shop_oneR_135_text_fusion_partner.png`
- Einhand links 100 %: `after_shop_oneL_100_text_waiting.png`, `after_shop_oneL_100_text_fusion.png`,
  `after_shop_oneL_100_text_fusion_partner.png`
- Einhand links 135 %/HUD 80 %: `after_shop_oneL_135_text_waiting.png`, `after_shop_oneL_135_text_fusion.png`,
  `after_shop_oneL_135_text_fusion_partner.png`
- Text 135 %/HUD 100 % (Standard-HUD), je Profil waiting/fusion/fusion_partner:
  `after_shop_right_135_hud100_waiting.png`, `after_shop_right_135_hud100_fusion.png`,
  `after_shop_right_135_hud100_fusion_partner.png`,
  `after_shop_left_135_hud100_waiting.png`, `after_shop_left_135_hud100_fusion.png`,
  `after_shop_left_135_hud100_fusion_partner.png`,
  `after_shop_oneR_135_hud100_waiting.png`, `after_shop_oneR_135_hud100_fusion.png`,
  `after_shop_oneR_135_hud100_fusion_partner.png`,
  `after_shop_oneL_135_hud100_waiting.png`, `after_shop_oneL_135_hud100_fusion.png`,
  `after_shop_oneL_135_hud100_fusion_partner.png`

Alle 12 Laeufe: `exit=0 done_pass=True fusion_partner=True proof135=True`, `FAILED 0`, `SHOP_PROOFS_EXIT=0`
(`round2_shop_proofs.log`, 12 Zustands-Logs `round2_shop_<profil>_<text>_state_proof.log` bzw.
`round2_shop_<profil>_135_hud100_state_proof.log`). In jedem Zustand gilt `result=PASS fails=0`,
`hudTexts readable=total clipped=0`, `buttonsInside=buttons`, `widthShare` ≥ 0,65 bei Text 135 %
(HUD 100 % und HUD 80 %) bzw. ≥ 0,80 bei Text 100 % (jeweils ≤ 0,99). Die Behelfs-Proof-Buchstaben
(z. B. „Warten auf Mitspieler | Schelle“, „Vormerkung lösen | Nicht verfuegbar“) und der
Fusion-Rezeptpager (5 Rezepte) sind lesbar.

**Layout-Fix fuer 135 % Text / HUD 100 %:** `SWS2ShopCompareBox::SyncRows` (`WS2Hud.cpp`) legt jede
Vergleichszeile in eine `SScaleBox` mit `StretchToFitX`/`DownOnly` (einzeilig, schrumpft nur bei Bedarf)
statt in `AutoWrapText`; `ShopWidthForViewport` (`WS2HudLayout.cpp`) skaliert bei `TextPercent() > 110`
die logische Designbreite mit `LargeTextWidthBoost` (1,30, Clamp auf `ShopMobileMaxWidth * boost`). Bei
100 % Text bleibt das Layout ohne Fusionszeilen unveraendert; Karten mit Fusionszeilen erhalten ueber
`ResponsiveMobileShopWidth` einen 1,12-fach breiteren Canvas, damit die zusaetzlichen Zeilen den Shop
nicht unter die Breitenschwelle 0,80 stauchen (fusion_partner: widthShare 0,950, heightShare 0,951).
Messwerte (Rechtshaender, Text 135 %/HUD 100 %): waiting widthShare 0,988, reserved_sold 0,867,
fusion_partner 0,709, fusion 0,795, contract 0,912, levelup 0,988.

**Fusionspartner-Beleg:** Im Zustand `fusion_partner` setzt `ApplyProofFusionPartnerOffers` vier echte
Angebote (Teslaspule als fertige Fusion mit gehaltener Waffe, Löschwasserstrahl mit fehlendem Partner,
Kurhaus-Kaffee, Ewige Sirene); danach stellt `RestoreProofShopOffers` die urspruenglichen Angebote wieder
her. Der Proof loggt je Karte `fusion_offer state=fusion_partner card=... role=tag|preview|missing
text=... visible=1 fits=1 insideCard=1`: zweimal `FUSION MIT DEINER WAFFE`, zweimal
`Wird Gewitterstrahl · Danach: +10 % Schaden · +Schock-Effekt · +Betäubung 0,2 s`, einmal
`Fehlt nur noch: Teslaspule`; Abschluss `fusion_offer_check state=fusion_partner partner_cards=2
preview_cards=2 missing_cards=1 bad_lines=0 result=PASS` in allen 12 Laeufen. Die Screenshots
`after_shop_<profil>_<text>_text_fusion_partner.png` und `after_shop_<profil>_135_hud100_fusion_partner.png`
zeigen die Karte sichtbar.

Menue-/Schelle-Taste gegen Wellen-Karte im Waiting-Zustand: Die Y-Taste „Schelle“ liegt im
Rechtshaender-Profil bei `x=1432,8..1585,3, y=59,9..212,4`; die Wellen-Karte endet bei 100 % bei
`x=1426,2` (Abstand 6,6), bei 135 %/HUD 80 % bei `x=1426,1` (Abstand 6,7 logisch). Keine Ueberlappung;
Statuszeile „0/20 · Boss 5“ und Menue-Taste bleiben frei. Im HUD-100-%-Lauf liegt die Wellen-Karte
ebenfalls frei von der Y-Taste (Log `round2_shop_<profil>_135_hud100_state_proof.log`).

### Danger-Marker- und Options-Belege (Option EIN, Standard AUS)

Konfiguration: 1600×720, Touch 130 %, Proberaum, Leonidas, `-ws2dangerproof`
(setzt `EnemyDangerMarkers` nur fuer den Lauf auf EIN), Marker-Laeufe zusaetzlich mit
`-ws2dangermarkerproof`, `-ws2proofslowmo=0.35` und `-ws2meleetrace`. Standard bleibt AUS; Bosswarnungen
bleiben unveraendert.

- Vier Marker-Laeufe (right/left/oneR/oneL) bei Text 135 %/HUD 100 % (zusammen mit den drei weiteren Laeufen unten 7/7): `WS2 DANGER MARKER PROOF state=markers
  result=PASS enabled=1 option=AN wave=1 nonboss>=1 total>=1 kinds="danger_melee_runner" bzw. "danger_melee_walker"`
  und `DONE result=PASS` (`round2_danger_<profil>_proof.log`). Sichtbar im Spielbild:
  `after_danger_marker_right_135_hud100.png`, `after_danger_marker_left_135_hud100.png`,
  `after_danger_marker_oneR_135_hud100.png`, `after_danger_marker_oneL_135_hud100.png`.
- Zusaetzlicher Marker-Lauf right bei Text 100 %/HUD 100 % (ohne 135-%-Override): gleiche PASS-Zeile,
  `DONE result=PASS` (`round2_danger_right_100_proof.log`), sichtbar im Spielbild
  `after_danger_marker_right_100_text100.png`.
- Zwei Marker-Laeufe right mit HUD 80 % (`-ws2interfacescale=80`, Log `WS2 INTERFACE SCALE PROOF
  requested=80 applied=80`): Text 135 % (`round2_danger_right_135_hud80_proof.log`, Screenshot
  `after_danger_marker_right_135_hud80.png`) und Text 100 % ohne 135-%-Override
  (`round2_danger_right_100_hud80_proof.log`, Screenshot `after_danger_marker_right_100_hud80.png`),
  jeweils gleiche PASS-Zeile und `DONE result=PASS`. Damit sind Text 100 %/135 % mit HUD 100 % und
  HUD 80 % live mit Nichtboss-Bodenmarkierung belegt (Runner- oder Walker-Kapsel).
- Options-Lauf (`-ws2optionsproof -ws2dangerproof -ws2dangeroptionsproof`): sichtbare Zeile
  `Angriffswarnung für normale Gegner  ·  AN` in LESBARKEIT UND FARBEN, `UI PROOF BUTTON
  tag=options_danger_markers found=1 textInside=1 textFits=1 enabled=1`, `OPTIONS DANGER PROOF
  result=PASS`, `OPTIONS DANGER PROOF DONE fails=0` (`round2_options_danger_proof.log`), Screenshot
  `after_options_danger_markers.png`.
- Sammellog: `round2_danger_proofs.log` (`FAILED 0`, `DANGER_PROOFS_EXIT=0`).

### Pruefungen (finaler Build)

- Editor-Build: `Result: Succeeded`, `RELEASE_BUILD_OK steps=1`, Log `round2_build.log`.
- Gezielte Touch-Automation `Automation RunTests WS2.Input.Touch`: **6 Success, 0 Fail** (`round2_touch_tests.log`).
- Komplette WS2-Automation `Automation RunTests WS2`: **234 Success, 0 Fail** (`round2_automation.log`),
  inklusive `WS2.UI.Layout.MobileStates` (alte synthetische und dokumentierte Snapshots bleiben gueltig).
- Python-Tests `Tools/test_*.py`: **443 OK, 2 Umgebungs-Skips** (`Build/unittest_1.1.68.log`);
  `Tools/check_touch_controls.py` → `TOUCH_CONTROLS_CHECK_OK controls=10 tests=6`;
  `Tools/package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`.
- Profil-Check: 28/28 Laeufe OK (`round2_profiles_probe.log`); `check_round2_profiles.py` →
  `PROFILE_CHECK_OK` (20/20 Pflichtbilder, alle 7 Textzeilen mit mindestens 4 px Randabstand).
- Shop-Check: 12/12 Laeufe OK (`states=6`, alle Zustaende `result=PASS`, `clipped=0`, `hudTexts`
  vollstaendig, `widthShare` innerhalb der Schwellen, `fusion_offer_check result=PASS`,
  `fusion_offer`-Zeilen `visible=1 fits=1 insideCard=1`).
- Danger-/Options-Check: 7/7 Marker-Laeufe (`nonboss>=1`, `option=AN`, `DONE result=PASS`, Text 100/135 %,
  HUD 100/80 %) und Options-Lauf (`row="Angriffswarnung für normale Gegner  ·  AN"`, `DONE fails=0`).
- Nachweis-Check: `check_evidence.py` → `EVIDENCE_CHECK_OK` (Manifest-Hashes/-Zeiten, 66 neue PNGs,
  12 Shop-Logs, 7 Danger- und 1 Options-Log, Regelzeilen-Glyphen, Tests, Quellen- und DLL-Hashes, alle
  Dateien im Evidence-Ordner mindestens so jung wie die finale `UnrealEditor-WS2UI.dll`).
- Release: `python Tools/release_all.py --version 1.1.68 --stop-after-sim --ue-root D:/Epic-Unreal/UE_5.9
  --zen-cache D:/WS2-Android-Zen` endete mit `RELEASE_ALL_LOCAL_OK v1.1.68` (`Build/release_all_1.1.68_local.log`);
  Artefaktgroessen und -Hashes stehen in `README.md`, `AGENTS.md`, `Docs/LAN_VALIDATION_RUNBOOK.md`,
  `Docs/Release/v1.1.68/NOTIZEN.md` und sind mit `--check-docs` abgeglichen.
- Hinweis/Grenze: Die echte Android-Geraeteabnahme (Poco F7 Pro) steht aus. Die 135-%-Laeufe sind sowohl
  mit HUD 80 % als auch mit Standard-HUD 100 % belegt; die Nichtboss-Bodenmarker sind mit Text 100 %/135 %
  und HUD 100 %/80 % live belegt. Nicht geprueft sind ein Live-Wechsel 100 %↔135 % waehrend laufendem HUD
  und andere Viewport-/Touch-Groessen als 1600×720 mit Touch 100/130 %.
  Die Runde-1-Referenzbilder (`after_mobile_*`, `after_desktop_*`) bleiben als Pixelreferenz erhalten;
  beim Versiegeln wurden nur ihre Zeitstempel erneuert (Inhalte und SHA256 unveraendert).
  Die Regelzeilen-Pruefung nutzt den Proof-Arena „proberaum“ („Trockenuebung“); die dynamische
  Schriftmessung passt jede Regelzeile an die Kartenbreite an, die laengste Runde-1-Regel
  („Gegner haben 10 % mehr Leben“, Neroberg) bleibt in den Runde-1-Bildern belegt.
