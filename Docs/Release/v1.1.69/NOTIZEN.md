# Wiesbaden Survivors 2 · 1.1.69 (Windows und Android)

Stand 25. Dezember 2026. 1.1.69 bringt eine dezente Grafik-Politur für die
Arena-Kamera, den Boden und die Atmosphäre und enthält alles aus 1.1.68
(optionale Angriffswarnung für normale Gegner, klarere Warntöne,
Shop-Fusionsvorschau). Version 1.1.69, Android-Versionscode 86.

## Änderungen

### Grafik-Politur

Die Arena bleibt eine helle Unlit-Optik mit klarer Gegnerlesbarkeit. Die
Politur setzt nur dort an, wo sie in dieser Optik wirkt; alle Werte sind fest
und über Automationstests abgesichert.

- **Filmkurve nachgeschärft und selektiver Bloom** in `AWS2ArenaCamera`: Die
  Engine-Filmkurve ist bereits ACES (`ToneCurveAmount 1.0`,
  `SceneFringeIntensity 0`) und bleibt aktiv. Die Kamera schärft sie leicht
  nach (`FilmSlope 0.92` statt 0.88, `FilmToe 0.50` statt 0.55,
  `FilmShoulder 0.30` statt 0.26) und begrenzt den Bloom auf helle Pixel
  (`BloomIntensity 0.60` statt 0.675, `BloomThreshold 0.10` statt −1, also
  vorher alle Pixel). HUD, Touch-Bedienung und Text (Slate) liegen außerhalb
  der Postprozess-Kette und bleiben unverändert.
  Trace: `CAMERA LOOK tonemap=aces bloom=0.60 threshold=0.10 film=0.92/0.50/0.30`.
  Gemessene Netto-Wirkung im Kurpark (zusammen mit dem Nebel): der
  Arena-Ausschnitt wird etwas dunkler und minimal weicher
  (Mittel 125,41 → 123,09, Standardabweichung 37,11 → 35,97 bei `-ws2shot=6`).
- **Höhennebel je Arena-Stimmung** in `AWS2Arena::BuildAtmosphere`
  (`Source/WS2Gameplay/Private/WS2ArenaAtmosphere.cpp`): Jede Arena mit
  Stimmung erhält einen `AExponentialHeightFog` mit der Nebelfarbe der Stimmung
  (`Mood.HazeColor`), Dichte `0.10 + 0.20 × HazeDensity`,
  Höhenabfall `0.12`, Startabstand `1000`, maximaler Deckkraft `0.35`,
  Cutoff `0`. Der Proberaum (`schlicht`), das alte Arena-Layout und dedizierte
  Server bleiben ohne Nebel. Der Nebel-Actor gehört der Arena (`Owner`) und
  wird in `AWS2Arena::EndPlay` mit entfernt; erneutes `BuildAtmosphere` erzeugt
  keinen zweiten Nebel. Trace: `ARENA AMBIENCE … fog=1`.
- **Prozedurales Bodenrauschen** (`WS2SurfaceNoise`, neu in `WS2Core`): Ein
  deterministisches Value-Rauschen mit zwei Oktaven moduliert die bestehende
  Bodenwäsche (`WS2Arena.cpp`): Alpha × Faktor `[0,80; 1,00]`, Farbton
  verschiebt sich um bis zu ±4/3/3 RGB-Stufen. Die helle Mitte und der
  Randverlauf der Wäsche bleiben erhalten; die einfarbige Fläche wird in
  weiche organische Flecken aufgelöst.

### Bewusste Grenzen der Grafikliste

Die weiteren Vorschläge der UE-Tippliste wurden geprüft und nicht eingebaut:
Normal-Mapping, Roughness-Karte, Umgebungsverdeckung (AO), Subsurface
Scattering, Parallax-Occlusion und weiche gerichtete Schatten. Die
Arena-Materialien sind unlit (keine dynamische Licht-, Schatten- oder
PBR-Berechnung); diese Verfahren hätten dort keine oder eine verwässernde
Wirkung und würden die helle, gut lesbare Farbpalette und den Kontrast der
Gegner verschlechtern. Der Höhennebel ersetzt den volumetrischen Nebel der
Liste in dieser Optik.

### Enthalten aus 1.1.68

- Option `Angriffswarnung für normale Gegner` (Standard: AUS, `OPTIONEN` →
  `LESBARKEIT UND FARBEN`), klarere und mit Option lautere Warntöne der
  Nichtboss-Gegner.
- Shop-Fusionen auf einen Blick: `FUSION MIT DEINER WAFFE`/`FUSIONSBASIS`/
  `FUSIONSZUTAT`, Vorschau `Wird <Fusion> · Danach: <Gewinne>`, fehlende
  Partner.
- Vollständige Beschreibung in `Docs/Release/v1.1.68/NOTIZEN.md`. Der Stand
  1.1.68 wurde nicht separat veröffentlicht und ist in 1.1.69 enthalten.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.69`, `Tag=v1.1.69`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.69`,
  `StoreVersion=86`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.69; `Tools/check_android_arm64_device.py` und
  `Tools/test_check_android_arm64_device.py`: erwarten `1.1.69` (86).

## Prüfungen und Release-Build

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development`: Succeeded
  (`Build/build_editor_1.1.69.log`).
- UE-Automation `WS2.` auf dem finalen Build: **237 Tests, 0 Fehler**
  (`Build/automation_1.1.69.log`), darunter neu
  `WS2.Visual.Look.FilmicBloom` (exakte Werte 0.92/0.50/0.30 und 0.60/0.10,
  ACES-Kurve aktiv), `WS2.Visual.Look.SurfaceNoise` und
  `WS2.Visual.Look.ArenaFog` (Dichteformel, Höhenabfall, Startabstand,
  Deckkraft, Cutoff, Farbe, zweite Stimmung `rheinufer`, Idempotenz und
  Entfernen in `EndPlay`).
- Python-Tests `python -m unittest discover -s Tools -p "test_*.py"`: **443
  Tests OK**, 2 Umgebungs-Skips (`Build/unittest_1.1.69.log`).
- `python Tools/check_touch_controls.py`: `TOUCH_CONTROLS_CHECK_OK controls=10
  tests=6` (`Build/check_touch_controls_1.1.69.log`).
- Sichtbelege Grafik-Politur (`Docs/evidence/visual-look-20261225/INDEX.md`):
  Kurpark 1920×1080, Vorher 1.1.68 / Nachher 1.1.69 mit gleichen Argumenten,
  Trace-Zeilen `fog=1` und `CAMERA LOOK …`; die Wirkung ist gemessen dezent
  (Arena-Ausschnitt bei `-ws2shot=6`: Mittel 125,41 → 123,09,
  Standardabweichung 37,11 → 35,97; finaler Build bei `-ws2shot=16`: Mittel
  127,45, Standardabweichung 30,39). Das Bild `Docs/screenshots/shop.jpg`
  bleibt die Shop-Ansicht ohne Fusionszeilen; die 1.1.68-Belege liegen unter
  `Docs/evidence/shop-rows-20261225/` und
  `Docs/evidence/mobile-rule-20261225/`.
- Release-Lauf vom Stand 1.1.69: `python Tools/release_all.py --version 1.1.69
  --stop-after-sim --ue-root D:/Epic-Unreal/UE_5.9 --zen-cache
  D:/WS2-Android-Zen --android-out D:/WS2-Android-1.1.69` mit Shipping, Editor,
  BuildCookRun, Windows-ZIP, Android-APK, Delta und Update-Simulation
  1.1.67 → 1.1.69 (531.659.043 Bytes, 30 Einträge, kein neuer Download nach
  Neustart); `RELEASE_ALL_LOCAL_OK v1.1.69`
  (`Build/release_all_1.1.69_local.log`). Download-Gate:
  `apk_bytes=232948267 budget_bytes=285000000 headroom_bytes=52051733`.
- Windows-ZIP: 427.568.250 Bytes, SHA-256
  `DC67CB8A41EB48D5593FA41D019210961C23689F6B5A41B8338D0189AC061329`.
- Android-APK: 232.948.267 Bytes (Budget 285.000.000), SHA-256
  `4365C01B22F7C78786F5543F38E9402F783C69FF8F39F1E374D71E7D6A78B7AD`.
- Debug-Symbole: 77.168.343 Bytes; Engine-Extras: 21.828.121 Bytes.
- Delta 1.1.67 → 1.1.69: 102.980.130 Bytes (8 geändert, 0 entfernt), SHA-256
  `E0EE90D5622725849A26C7B5357610272E06603D21B2F7AA80D01215C0C088DF`.
- `python Tools/package_windows_release.py --check-docs`: `DOC_ARTIFACTS_OK`.
- Veröffentlicht als GitHub-Release `v1.1.69` (Latest) mit Windows-ZIP,
  Android-APK, Delta, Debug-Symbolen und Engine-Extras.

## Offen

- ARM64-Gerätecheck auf dem Poco F7 Pro (kein ADB-Gerät verbunden).
- Menschliche Testrunde (u. a. BINKA-40-Hörbarkeit, Flash-Empfänger) bleibt
  extern.
