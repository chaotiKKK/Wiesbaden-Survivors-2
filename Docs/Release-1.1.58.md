# Release 1.1.58 (Windows und Android)

Stand 23. Dezember 2026. 1.1.58 behebt die HUD-Regression aus 1.1.57: Die
Gegner-/Statistik-Karte verschwand auf dem Telefon nach dem ersten Shop
dauerhaft. Außerdem dokumentiert das Release den langen Gerätelauf über drei
Runden auf dem Poco F7 Pro (38 Wellen inklusive Boss-Wellen, kein Absturz,
kein `FATAL`, rund 60 fps, keine thermische Drosselung). Balance und
Spielinhalte bleiben gegenüber 1.1.57 unverändert. Version 1.1.58,
Android-Versionscode 75.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.58](Release/v1.1.58/NOTIZEN.md) und in den
[Belegen](Release/v1.1.58/evidence/INDEX.md).

## Änderungen

- **HUD-Fix:** In `Source/WS2UI/Private/WS2Hud.cpp` liegt die
  Sichtbarkeitsregel für `StatCardWidget` (`bShopOpen` bzw. Low-Vision →
  `Collapsed`) jetzt auf einer äußeren `SBox` um die `SScaleBox`. Die
  `SScaleBox` und die innere Karte (`LayoutStatCard`) bleiben dauerhaft
  `SelfHitTestInvisible`. Vorher saß die Regel direkt unter der immer
  sichtbaren `SScaleBox`; nach dem ersten Shop blieb die Karte unsichtbar,
  ihr Layoutplatz aber reserviert.
- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.58` /
  `Tag=v1.1.58`; `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.58` / `StoreVersion=75` (vorher 74); Eintrag `1.1.58`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`.
- **Tests/Werkzeuge:** `Tools/check_android_arm64_device.py` erwartet
  standardmäßig 1.1.58 (75); `Tools/test_check_android_arm64_device.py`,
  `Tools/test_release_147_ux.py` und `Docs/Android-ARM64-Abnahme.md` sind auf
  1.1.58 (75) aktualisiert.
- **Balance und Daten:** `Content/Data` und alle Spielregeln sind unverändert.

## Version und Paket

- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.58`, Versionscode 75,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK  steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.58
  apk_bytes=262250447 budget_bytes=285000000 headroom_bytes=22749553`; Delta
  1.1.57 → 1.1.58 `PASS` (6 geändert, 0 entfernt, 100.713.028 Bytes, 96,0 MiB);
  Update-Simulation 1.1.57 → 1.1.58 `PASS` (30 Einträge, Neustart ohne neue
  Anfrage); `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.58 (not
  published)`, Exit 0, Log `Build/release_all_1.1.58_local.log`.
- **Automation:** `Automation RunTests WS2`: **208/208 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_1158.log`).
- **Python:** 434 Tests bestanden, 2 übersprungen
  (`Build/python_release_1.1.58.log`); `git diff --check` ohne Befund.
- **WARP-Sichtbeleg:** Auto-Shop-Lauf bei 1600×720, Screenshot bei 36,1 s in
  Welle 2 nach Shop-Schließung; Statistik-Karte wieder sichtbar
  (`Build/warp-1158/after_shop.png`,
  `Release/v1.1.58/evidence/warp_1158_after_shop_statcard.jpg`).
- **Gerätetest 1.1.58 (Poco F7 Pro, `f030379a`, Android 17):** 1.1.58 (75) per
  `adb install -r` über 1.1.57 installiert, Fortschritt erhalten. Interaktiver
  Lauf mit Shop: Reroll („Neue Angebote“, Trace `REROLL 1 mode=paid cost=7`),
  „Fertig“ (Trace `SHOP player ready wave=1 revision=2`), Welle 2 mit
  sichtbarer Statistik-Karte („GEGNER 5 / max 34 · BESIEGT 4 · MATERIAL 43“),
  Pause/„Weiterspielen“ (Trace `RUN MENU open soloPaused=1`), danach Karte
  weiter sichtbar, Fähigkeit X (Trace `ABILITY CAST id=loeschstrahl`); 0
  App-/Engine-Treffer im Logcat (`Release/v1.1.58/evidence/device_1158_*.jpg`,
  `device_1158_summary.txt`).
- **Langzeitlauf 1.1.57 auf dem Poco F7 Pro (`f030379a`, Android 17):**
  drei gespielte Runden (20 Wellen Sieg; 7 Wellen Niederlage; 11 Wellen
  Niederlage), zusammen 38 Wellen mit Boss-Wellen 5/10/15/20. 0 Abstürze,
  0 App-/Engine-Treffer im Logcat. SurfaceFlinger: 54.810 / 18.164 / 42.202
  Intervalle, Mittel 59,36 / 59,50 / 59,59 fps, p99 33,05 / 19,07 / 19,64 ms,
  Anteil > 33 ms 1,04 / 0,65 / 0,56 %, > 50 ms 19 / 9 / 19 Frames;
  5-s-Buckets Minimum 49,33 / 58,21 / 58,22 fps (nur ein einzelner Bucket
  unter 50 fps). PSS maximal 754 / 574 / 616 MB; Akkutemperatur maximal
  36,0 / 34,1 / 35,2 °C; Thermal-Status immer 0.
- **Interaktiver Gerätelauf 1.1.57:** Reroll, „Fertig“, Pause/„Weiterspielen“
  und Touch-Buttons A/B/L/R/X/Y bedienbar; dabei verschwand die
  Statistik-Karte nach dem ersten Shop dauerhaft (Bug reproduziert,
  Screenshots in `evidence/`).

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.58-Windows-x64.zip` | 419.733.578 | `9F6E9073FB21CAB9383CBAFBA18D01B0160BF47B7A29D3A907DA54359326DACE` |
| `WiesbadenSurvivors2-1.1.58-Android-arm64.apk` | 262.250.447 | `DBC1C59FF210C6E4F6C4933EA8401C3772327363B61BB0A77028BDD320736B80` |
| `WiesbadenSurvivors2-1.1.58-debug-symbols.zip` | 76.984.332 | `C920E5AF0500A2926B82EA21D6B4919712BE98CA80A19FB61A62F7EBA7A8265D` |
| `WiesbadenSurvivors2-1.1.58-engine-extras.zip` | 21.828.121 | `8E9DFFDF7EA81E1B0B67E62E2A4C7D902F4C0DA606B992F5EB27B6FA4F3B923D` |
| `WiesbadenSurvivors2-1.1.58-Android-arm64.apk` (QR-Alias) | 262.250.447 | `DBC1C59FF210C6E4F6C4933EA8401C3772327363B61BB0A77028BDD320736B80` |
| `WiesbadenSurvivors2-1.1.57-to-1.1.58-Windows-x64-delta.zip` | 100.713.028 | `96CE773487E7E0F6876191D0677A689E1007EDF8172CDD65ADF0E0E8C0CF7C1A` |

Die Prüfsummendateien (`WiesbadenSurvivors2-1.1.58-Windows-x64.sha256`,
`WiesbadenSurvivors2-1.1.58-Android-arm64.sha256`, `SHA256SUMS.txt`) werden
beim Publish-Lauf erzeugt und danach mit Größe und SHA-256 ergänzt.

## Veröffentlichung

Die Veröffentlichung über den lokalen Draft-first-Pfad von
`Tools/release_all.py` wird nach Commit und Tag `v1.1.58` durchgeführt und
danach hier mit Zeitpunkt, Release-Commit, Asset-Anzahl und Publish-Log
ergänzt.
