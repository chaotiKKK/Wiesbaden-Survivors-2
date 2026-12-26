# Wiesbaden Survivors 2 · 1.1.70 (Windows und Android)

Stand 25. Dezember 2026. 1.1.70 setzt die beiden offenen Punkte der Rangliste
um: die Ergebnisstatistik nach dem Lauf und die Option
„Bildschirm-Erschütterung aus“. Enthalten ist alles aus 1.1.69
(Grafik-Politur). Version 1.1.70, Android-Versionscode 87.

## Änderungen

### Ergebnisstatistik nach dem Lauf

Nach Sieg und Niederlage zeigt der Ergebnis-Bildschirm zwischen „Beste
Waffe“ und dem Rundenbericht den Block **SCHADEN JE QUELLE**. Jede Zeile nennt
Quelle, Schaden und Anteil am Gesamtschaden (`Löschwasserstrahl · 91 Schaden ·
100 %`), sortiert nach Schaden (bei gleichem Schaden alphabetisch). Die
Quellen sind die im Lauf genutzten Waffen, Heldenschaden als eigene Zeile
`Heldenfähigkeit` und Spielerschaden ohne Waffenzuordnung (z. B. Henry) als
`Ohne Zuordnung`. Flächen- und Explosionsschaden zählt zu der Waffe bzw.
Quelle, die ihn ausgelöst hat; bleibt kein Auslöser übrig, steht er unter
`Ohne Zuordnung`.

- **Aufstellung** (`WS2Core/WS2RunDamage`, neu): höchstens fünf Einzelquellen
  (`MaxVisibleSources = 5`); weitere Quellen bündelt eine Sammelzeile
  `Weitere Quellen (N)` mit Anzahl, Schaden und Anteil (Summe der Anteile
  immer bezogen auf den vollen Schaden inklusive ausgeblendeter Zeilen). Sehr
  kleine Anteile stehen als `<1 %` statt `0 %`. Null-, negative und
  nicht-endliche Werte zählen nicht; Zeilen mit gleichem Namen werden
  zusammengeführt. Die Anteile werden aus dem Gesamtschaden gerundet
  (`%d %`).
- **Laufdaten** (`AWS2Crowd`): neue laufweite Zähler
  `RunWeaponDamageByWeapon`, `RunAbilityDamageByPlayer` und
  `RunUnattributedDamageByPlayer`. Sie werden bei der Schadensgutschrift
  (`CreditWaveWeaponDamage`, `CreditWaveUnattributedDamage`) gebucht, beim
  Wellenwechsel nicht zurückgesetzt und in `ResetForRun()` auf null gestellt.
  Die Koop-Zeile `FWS2CoopPlayer` und `FWS2RunState` führen die Aufstellung mit
  (`RunWeaponDamageByWeapon`, `RunAbilityDamage`, `RunUnattributedDamage`);
  `UpdateNetState` füllt sie erst nach dem Laufende
  (`State.Outcome != InProgress`), damit während des Laufs nichts zusätzlich
  übertragen wird.
- **Anzeige** (`SWS2Hud::RunResultPanel`): eigener Block mit Überschrift
  `SCHADEN JE QUELLE`, 660 px breit, zentriert, Zeilen mit Umbruch bei 656 px;
  ohne Daten oder während des Laufs ausgeblendet. Die Waffenliste im
  Rundenbericht (`WS2PlayerController`) kommt aus derselben Aufstellung, mit
  der besten Waffe als Rückfall, wenn keine Aufstellung vorliegt.
- **Touch-Layout** (`SWS2Hud::RunResultPanel`): Auf Touch-Geräten
  (`bMobileLayout`) liegt das Ergebnispanel in voller Designbreite (760 px) in
  einem vertikalen `SScrollBox` mit sichtbarer Scrollleiste, statt per
  `SScaleBox` auf einen Bruchteil geschrumpft zu werden. Dadurch bleiben alle
  Blöcke (Fortschritt, Ziel, Beste Waffe, Quellen, Todes-Coach, Bericht,
  Buttons) bei Text 100 % und 135 % lesbar und überdecken sich nicht; Desktop
  behält das eingepasste Panel. Die gemessenen Höhen-Reserven für Text über
  100 % (`MeasureWrappedHudTextHeight`) gelten nur noch für das
  Desktop-Panel (`!bMobileLayout`), weil das scrollbare Touch-Panel in
  Designgröße layoutet wird.

### Option „Bildschirm-Erschütterung aus“

- **Wirkung:** Standard AUS (alles wie bisher). Eingeschaltet unterdrückt die
  Option jeden Kamera-Impuls (Shake und Punch) vollständig, egal ob er von
  Waffen, Treffern, Explosionen oder Boss-Aktionen stammt. Der Schalter sitzt
  in `AWS2ArenaCamera::ApplyCombatImpact` vor dem Setzen von
  `LastImpactSequence`; ein übersprungener Impuls verbraucht seine Sequenz
  nicht. Trace: `shakeoff`.
- **Unverändertes Feedback:** Blitze (`FlashScale`), Bewegungsdämpfung und
  Tod/Titel-Effekte (`WS2ImpactMotion::Scale`), Klänge, Schaden und Warnungen
  bleiben unabhängig von der Option gleich.
- **Bedienung und Speicherung:** Zeile `Bildschirm-Erschütterung aus  ·  AN/AUS`
  in `OPTIONEN` → `LESBARKEIT UND FARBEN` direkt unter „Angriffswarnung für
  normale Gegner“ (auch im Pausenmenü, gleicher Touch-Pfad wie die übrigen
  Zeilen). Der Hilfetext unter den Optionen nennt die Wirkung und grenzt sie
  von `KAMERAEFFEKTE` ab. Gespeichert in `GameUserSettings.ini` unter
  `[WS2.Interface] ScreenShakeOff`; `ResetPreferences` stellt AUS in Speicher
  und Datei wieder her. Für Proof-Läufe gibt es den nicht ausgelieferten
  Schalter `-ws2shakeoffproof`.

### Enthalten aus 1.1.69

- Grafik-Politur: leicht nachgeschärfte Filmkurve, Bloom nur für helle
  Effekte, Höhennebel in der Stimmung jeder Arena, prozedurales
  Bodenrauschen. Vollständige Beschreibung in `Docs/Release/v1.1.69/NOTIZEN.md`.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.70`, `Tag=v1.1.70`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.70`,
  `StoreVersion=87`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.70; `Tools/check_android_arm64_device.py` und
  `Tools/test_check_android_arm64_device.py`: erwarten `1.1.70` (87).

## Prüfungen und Release-Build

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development` (Endstand mit
  scrollbarem Touch-Ergebnisbildschirm): Succeeded (`Build/release_editor.log`,
  zusätzlich `Build/build_editor_1.1.70_r3.log`). Shipping-Build,
  Windows-ZIP, Android-APK, Delta und Update-Simulation stammen aus dem
  lokalen Release-Lauf vom 26. Dezember 2026 aus dem Endstand mit dem
  Touch-Layout-Fix (`Build/release_all_1.1.70_final_local.log`).
- Neue UE-Automationstests:
  - `WS2.UI.Result.DamageBreakdown`: Aufstellung (Sortierung, deutsche Namen,
    Anteile, Zusammenführen, Grenze fünf plus Sammelzeile, `<1 %`, ungültige
    Werte), Anzeige auf Sieg und Niederlage, Mobil-Layout, ausgeblendet ohne
    Daten und während des Laufs.
  - `WS2.RunStats.ResultBreakdown`: Live-Laufdaten mit zwei Spielern und zwei
    Waffen, Heldenschaden, Zuordnung ohne Waffe, globaler Schaden ohne
    Spieler; Wellenwechsel setzt Wellenzähler, nicht die Laufdaten zurück;
    Laufende füllt Koop-Zeile und HUD-Zustand; das HUD zeigt die Quelle mit
    dem höchsten Schaden zuerst; ein neuer Lauf (`ResetForRun` und
    `ResetRunState`) setzt alle Laufwerte auf null, der zweite Lauf zeigt
    ausschließlich die neue Waffe.
  - `WS2.UI.Result.DamageBreakdownLayout`: echter Slate-Layoutlauf des HUD
    (Desktop 1920×1080 bei 100 % und 135 %, Touch 1600×720 bei 100 % und
    135 %): Quellenblock ist angeordnet und lesbar, liegt horizontal im Panel,
    kein Textblock des Ergebnispanels überdeckt einen anderen; Überschrift,
    Todes-Coach, Bericht sowie `Erneut spielen` und `Zum Hauptmenü` sind im
    Panel angeordnet (ihr Entfernen macht den Test rot); auf Touch scrollt das
    Panel (Scroll-Box vorhanden, Panel höher als der Ausschnitt), Scrollen zum
    Quellenblock und zum Todes-Coach bringt beide in den sichtbaren Bereich;
    ohne Daten und während des Laufs ist der Block ausgeblendet.
  - `WS2.Options.ScreenShakeOff.UiRow`: klickt die echte Optionszeile
    `Bildschirm-Erschütterung aus` im Slate-Optionsmenü und prüft, dass der
    Klick die Einstellung umschaltet.
  - `WS2.Options.ScreenShakeOff.Persistence`: Standard AUS, An- und
    Ausschalten schreibt `ScreenShakeOff` in `[WS2.Interface]`,
    `ResetPreferences` stellt AUS in Speicher und Datei her.
  - `WS2.Options.ScreenShakeOff.CameraImpact`: mit AUS erzeugt ein
    Kill-Impuls einen Shake; mit AN unterdrückt die Option alle Impulsarten
    (Kill, EliteHit, Critical, Ability, EliteDown, BossDown) ohne Shake und
    ohne Punch; `WS2ImpactMotion::Scale` und `FlashScale` bleiben gleich;
    nach dem Ausschalten werden dieselben Sequenznummern wieder angenommen
    (Kill, BossDown mit Punch), erneutes Einschalten unterdrückt auch einen
    Critical-Impuls.
- UE-Automation `WS2.` auf dem Endbuild: **243 Tests, 0 Fehler**
  (`Build/automation_1.1.70.log`), alle sechs neuen Tests Success
  (`WS2.UI.Result.DamageBreakdown`, `WS2.RunStats.ResultBreakdown`,
  `WS2.UI.Result.DamageBreakdownLayout`,
  `WS2.Options.ScreenShakeOff.Persistence`,
  `WS2.Options.ScreenShakeOff.CameraImpact`, `WS2.Options.ScreenShakeOff.UiRow`).
- Python-Tests `python -m unittest discover -s Tools -p "test_*.py"`: **443
  Tests OK**, 2 Umgebungs-Skips (`Build/unittest_1.1.70.log`).
- `python Tools/check_touch_controls.py`: `TOUCH_CONTROLS_CHECK_OK controls=10
  tests=6` (`Build/check_touch_controls_1.1.70.log`).
- Sichtbelege (`Docs/evidence/release-1.1.70-20261225/INDEX.md`, Endbuild
  mit scrollbarem Touch-Ergebnisbildschirm, frische `-UserDir`, WARP):
  - Optionsmenü 1280×720: Zeile `Bildschirm-Erschütterung aus  ·  AN` unter
    `Angriffswarnung für normale Gegner  ·  AUS`, `UI PROOF BUTTON
    tag=options_shake_off … inside=1 textInside=1 textFits=1 enabled=1`,
    Hilfetext vorhanden, `OPTIONS SHAKE PROOF … result=PASS`,
    `OPTIONS SHAKE PROOF DONE fails=0`.
  - Sieg Desktop 1920×1080 (natürliche Einzelquelle): Block `SCHADEN JE
    QUELLE` mit `Löschwasserstrahl · 91 Schaden · 100 %` zwischen
    Beste-Waffe-Zeile und Bericht, keine Überdeckung.
  - Sieg Desktop Mehrquellen (`-ws2proofmultidamage=1`): fünf sortierte
    Waffenzeilen und `Weitere Quellen (6) · 13298 Schaden · 25 %`, keine
    Überdeckung; Trace `RUN OUTCOME PROOF MULTIDAMAGE seeded=1 weapons=8
    ability=4200 unattributed=900 total=54100`.
  - Sieg Touch 1600×720 bei Text 100 %: Scroll-Layout (Panel 760 px in
    `SScrollBox`), Ansicht oben zeigt Kopf, Fortschritt, Ziel, Beste Waffe und
    den vollständigen Quellenblock mit fünf Zeilen und `Weitere Quellen (6)`.
    Ende-Ansicht (`-ws2runoutcomescroll=2`): Quellenblock, Bericht,
    `Bericht speichern/kopieren`, `Erneut spielen`, `Zum Hauptmenü` vollständig.
  - Sieg Touch 1600×720 bei Text 135 % (`-ws2textpercentproof=135`,
    `-ws2runoutcomescroll=1`): an den Quellenblock gescrollt, fünf
    umgebrochene Waffenzeilen plus `Weitere Quellen (6) · 13306 Schaden ·
    25 %`, Bericht und Buttons; keine Überdeckung, alle Zeilen lesbar.
  - Niederlage Touch 135 % (`-ws2proof=death -ws2proofmultidamage=1`):
    `result_defeat_touch135.png` zeigt `SCHADEN JE QUELLE` (fünf Zeilen plus
    `Weitere Quellen (6) · 13231 Schaden · 24 %`) und `TODES-COACH`;
    `result_defeat_touch135_coach.png` zeigt Todes-Coach, Bericht und Buttons.
    Trace: `DEATH HUD MULTIDAMAGE seeded=1 …`, `DEATH HUD CHECK name=death_title
    pass=1`, `death_cause pass=1`, `death_tip pass=1`, `DEATH HUD PROOF EXIT
    result=PASS fails=0`. Jeder Sieg-Lauf: `RUN OUTCOME PROOF RESULT
    mode=victory_quick result=PASS`; bei 135 % `WS2 TEXT PERCENT PROOF
    requested=135 applied=135 (not saved)`.
- Run-Outcome-Proof (nicht ausgeliefert): Der Neustart-Check erwartet jetzt
  die Startmaterialien der Arena-Regel
  (`WS2ArenaRules::StartMaterialsFor(ArenaId, StartingMaterials)`, z. B.
  Kurpark +8 = 54) statt starr 46; damit besteht `victory_quick` wieder mit
  `result=PASS`.
- Lokaler Release-Lauf vom 26. Dezember 2026 (Endstand mit
  Touch-Layout-Fix): `python Tools/release_all.py --version 1.1.70
  --stop-after-sim --ue-root D:/Epic-Unreal/UE_5.9` mit Shipping, Editor,
  BuildCookRun (`PASS`), Windows-ZIP, Android-BuildCookRun, Android-APK,
  Download-Größenbudget, Delta und Update-Simulation 1.1.69 → 1.1.70
  (531.362.356 Bytes, 30 Einträge, kein neuer Download nach Neustart);
  `RELEASE_ALL_LOCAL_OK v1.1.70` (`Build/release_all_1.1.70_final_local.log`).
  Download-Gate: `DOWNLOAD_SIZE_OK 1.1.70 apk_bytes=232951727
  budget_bytes=285000000 headroom_bytes=52048273`.
- Artefakte aus diesem Lauf (Endstand):
  - Windows-ZIP: 427.578.596 Bytes, SHA-256
    `8D2F2D73BF8468D8365D4592195822FFC1ADC41D9F7F856041272B0E064C23B3`.
  - Android-APK: 232.951.727 Bytes (Budget 285.000.000), SHA-256
    `DFF8F689636E86ABA1E4BB9B717772E802BD2C4665AEDE2F46F703895EE7BC73`.
  - Debug-Symbole: 76.855.024 Bytes; Engine-Extras: 21.828.121 Bytes.
  - Delta 1.1.69 → 1.1.70: 101.504.088 Bytes (6 geändert, 0 entfernt), SHA-256
    `DAAA9A8C74F864AB38A1116899E4A343E447189F63707B5CC99A41E01FDDBC5B`.
- `python Tools/package_windows_release.py --check-docs`: `DOC_ARTIFACTS_OK`.
- `python Tools/check_android_release.py --version 1.1.70`: `ANDROID_ARTIFACT_OK`
  (Version, ABI, v2-Signatur, Fingerprint, Sidecar, Download-Größe).
- Android-Gerätecheck auf dem Poco F7 Pro (`f030379a`, Android 17/API 37):
  Installation der APK über 1.1.69 `Success`; Upgrade 1.1.69 (86) → 1.1.70 (87)
  mit erhaltenen Daten und frischer Lauf enden mit
  `ANDROID_ARM64_ACCEPTANCE_OK` (Kaltstart, Vordergrund, kein
  `FATAL EXCEPTION`/ANR; `Docs/evidence/android-device-20261226-1.1.70/INDEX.md`).
- Tag `v1.1.70` und GitHub-Release: Veröffentlichung als Release `v1.1.70`
  (Latest) mit neun Assets.

## Offen

- Menschliche Testrunde (u. a. BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl und LAN-Koop auf dem Telefon) bleibt extern.
