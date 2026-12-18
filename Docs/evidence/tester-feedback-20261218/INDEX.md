# Evidenz Tester-Feedback 18. Dezember 2026 (1.1.45)

Alle Belege entstanden am 18. Dezember 2026 mit dem Editor-Build 1.1.45
(Windows, WARP-Software-Rendering) bzw. per Python/Automation. Kein physisches
Android-Gerät und kein realer LAN-Zwei-Geräte-Lauf.

## Erklärungen und Zwischenberichte

- [../../Tester-Feedback-20261218.md](../../Tester-Feedback-20261218.md)
- [../../Release-1.1.45.md](../../Release-1.1.45.md)

## Proof-Protokolle und Screenshots

### HUD-Größe, Einsteiger-Tipps, Diagnose

- `options/desktop_engine.log`, `options/touch_engine.log`: `OPTIONS PROOF
  DONE ... fails=0`, HUD-Größe 100 → 110 %, Tipps AN → AUS → AN, Diagnose-Export.
- `options/diagnosebericht_mit_log.txt`: Export mit `[LOG]` und echten
  Engine-/WS2-Zeilen (15.954 Bytes), Abschnitt `sessions=4`.
- `options/options_hud_size.png`, `options/options_tips.png`: Desktop.
- `options/touch_options_hud_size.png`, `options/touch_options_tips.png`:
  Touch-Layout.

### Einsteiger-Tipps ausblenden

- `onboarding/desktop_engine.log`, `onboarding/mobile_engine.log`:
  `ONBOARDING PROOF RESULT result=PASS fails=0 hidden=1 hintGone=1 closeGone=1`.
- `onboarding/onboarding_before.png`, `onboarding/onboarding_after.png`:
  Desktop 1280×720 mit sichtbarem Knopf und danach ausgeblendeter Karte.
- `onboarding/mobile_onboarding_before.png`,
  `onboarding/mobile_onboarding_after.png`: Touch, 1280×720, HUD 125 %.

### Spawn-Vorankündigung synchron

- `spawn/engine.log`: `SPAWN SYNC PROOF RESULT result=PASS fails=0 count=4
  lead=1.001 late=0.517 cleared=1 aliveBefore=0 aliveAfter=4`.
- `spawn/trace.log`: Plan `start=0.401 arrival=1.501` (1,10 s Vorlauf), HUD
  `Incoming=4 hudNext=1.001`, Release `time=1.704` (0,203 s nach Ankunft bei
  ~2 fps WARP), alle vier Gegner erscheinen.
- `spawn/spawn_warning.png`: HUD-Band `VORWARNUNG · 4 GEGNER · 1.0 s` mit
  größerer Boden-Schraffur.

### Mobiler Shop

- `shop/shop_mobile.png`: 1920×1080, Touch, mobile HUD; Händlerkarte nutzt
  ~1400×1000 px (fast volle Höhe), Karten/Texte lesbar, „Fertig“ sichtbar.
- `shop/engine.log`: zugehöriger Proof-Lauf.

### Tages-Herausforderung teilen

- `daily/engine.log`: `DAILY SHARE PROOF RESULT result=PASS fails=0`, Datum
  `2026-12-18`, Seed `1323782819`, Score `1000010`,
  `Heute: 1.000.010 / Bestwert: 1.000.010`.
- `daily/dailyshare_valid.png`: Code
  `WS2-DAILY-1|date=2026-12-18|seed=1323782819|score=1000010|wave=1|kills=1|level=2|materials=87`
  und gültige Vergleichsmeldung.
- `daily/dailyshare_invalid.png`: ungültige Eingabe mit Fehlermeldung.

## Veröffentlichung 1.1.45

- GitHub-Release „Wiesbaden Survivors 2 1.1.45“ am 18. Dezember 2026
  veröffentlicht (`publishedAt` 2026-12-18T22:50:01Z, `isDraft=false`,
  `isPrerelease=false`, GitHub „Latest“):
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.45
- Acht Assets über `Tools/release_all.py --version 1.1.45 --android-out
  Dist/Android-1.1.45 --skip-build --skip-package --skip-sim` hochgeladen und
  per GitHub-API gegen Größe/SHA-256 geprüft: Windows-x64-ZIP (479.358.056
  Bytes, `082106F3…9B01F3`), Windows-Sidecar (109 Bytes), Android-ARM64-APK
  (323.169.651 Bytes, `3AC8DFA2…966AC2`), Android-Sidecar (111 Bytes),
  Debug-Symbole (75.883.859 Bytes), Engine-Extras (21.828.121 Bytes),
  `SHA256SUMS.txt` (220 Bytes) und Delta 1.1.44 → 1.1.45 (100.436.908 Bytes,
  `B5BC057F…A331BA`).
- Tag `v1.1.45` zeigt auf Commit `5e7672c1a6a593af3cbe2e81d56da01b859a2070`;
  Logs und API-Antwort unter
  [Docs/Release/v1.1.45/evidence/INDEX.md](../../Release/v1.1.45/evidence/INDEX.md)
  (`publish.log`, `verify.log`, `release_api.json`, `prepublish_docs_check.log`).

## Tests

- `automation/full.log`: `Automation RunTests WS2` → 157/157 `Success`, 0
  `Fail`, Exit 0 (`WS2WaveEntryTest`, `WS2WaveClockTest`, `WS2LowVisionTest`,
  Diagnostics, Daily Share u. a.).
- `automation/python_tests.log`: `Ran 280 tests ... OK (skipped=1)`.
- Windows-Release: `Dist/WiesbadenSurvivors2-1.1.45.zip` (479.358.056
  Bytes, SHA-256
  `082106F3D8ADFA8899D20FFCCC0E992ABAF6F935DD9C8E5447F1060AE99B01F3`),
  Debug-Symbole (75.883.859 Bytes, `8A1D30B41FB158DABA3C94EB02B070E607EC775B2B7FB8831A3C15410BD1C60A`),
  Engine-Extras (21.828.121 Bytes, `757860CA710D2B51CF201465992E745091B2A59615C6B3F6F69DD5721D2183D0`),
  Sidecar (319 Bytes, `CFB334298E21D5A1C7457811FAFE9393765C3CCD8650BE8CC619A9BF54C522EE`).
  Build-Logs (`Build/`): `release_all_1.1.45_build.log` (`PASS shipping`,
  `PASS editor`, `PASS buildcookrun`, `RELEASE_BUILD_OK steps=3`),
  `package_windows_1.1.45.log`, `verify_windows_1.1.45.log` (`--verify` PASS,
  33 Dateien im Manifest).
- Android-ARM64-APK: `Dist/WiesbadenSurvivors2-1.1.45-Android-arm64.apk` und
  `Dist/Android-1.1.45/` (323.169.651 Bytes, SHA-256
  `3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2`,
  Versionscode 62); `PASS Android BuildCookRun`, `Android package verified`
  (`Build/package_android_1.1.45.log`);
  `check_android_release.py --version 1.1.45` → `ANDROID_ARTIFACT_OK 1.1.45
  arm64-v8a 323169651 3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2`.
- Docs-Gates: `package_windows_release.py --version 1.1.45 --check-docs` →
  `DOC_ARTIFACTS_OK`; `weapon_balance.py --check` → `PASS 48 weapons, 240
  tiers`; `git diff --check` Exit 0 (nur CRLF-Hinweise).
- Weitere Logs (nicht kopiert, im Arbeitsstand unter `Build/`):
  `tester_feedback_editor_12.log` (`PASS editor`, `RELEASE_BUILD_OK`).

## Grenzen

- WARP-Software-Rendering (~2 fps); Zeitabweichungen von 0,2 s bei
  Spawn-Release sind ein WARP-Tick.
- Kein Android-Gerätetest (nur Kompilierung, APK-Build und Verifikation).
- `Tools/check_wave_balance.py` ist kein CI-Gate, aber auf die 1.1.45-Balance
  angepasst (Pins 37/56/76 Abfahrten, Boss-off-W20 905, Hordenpuls-Schwelle
  0,75 s zwischen max. 0,61 s Schub-Abstand und min. 1,25 s Pause) und endet
  mit **PASS**, Exit 0; Report unter `automation/check_wave_balance.txt`.
  Die Spielbalance selbst blieb unverändert.
