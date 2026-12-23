# Wiesbaden Survivors 2 · 1.1.62 (Windows und Android)

Stand 24. Dezember 2026. 1.1.62 ist ein Übersichts-, HUD- und Test-Feinschliff:
Der Kontakt-Schatten unter regulären Gegnern ist jetzt standardmäßig an,
damit Figuren in dichten Wellen besser unterscheidbar bleiben. Die HUD-Zeilen
für Waffe und Synergiehinweis erzeugen pro Frame keine Kopien ihres Textes
mehr. Zwei Test-Erwartungen aus 1.1.60 (Waffenschaden +30 %) und der
Versionscheck sind nachgezogen. Balance, Klang und Spielinhalte bleiben
gegenüber 1.1.61 unverändert. Version 1.1.62, Android-Versionscode 79.

## Das ist neu

### Gegner: Kontakt-Schatten standardmäßig an

- **Standard umgestellt:** `EnemyShadowMode()` in `WS2Crowd.cpp` startet bei 1
  statt 0. Ein dunkler Kontakt-Schatten liegt im Fußabdruck jedes regulären
  Gegners (`-ws2enemyshadow=0` schaltet ihn ab, `2` zeichnet ihn breiter,
  Bosse bleiben unverändert).
- **Kein Ruckler beim ersten Gegner:** Die Schatten-Ebene wird in `BeginPlay`
  registriert, bevor der erste Frame läuft. Bisher entstand sie erst beim
  ersten Gegner (derselbe Grund, aus dem die übrigen Cue-Ebenen schon vorab
  gebaut werden).
- **Grafik sonst unverändert:** Form, Farbe (0,012/0,010/0,016) und Höhe
  stammen unverändert aus 1.1.59.

### HUD: weniger Speicherarbeit pro Frame

- **Keine Textkopien:** `SWS2Hud::RebuildSynergyHintRows` und
  `RebuildWeaponRows` in `WS2Hud.cpp` vergleichen jetzt Referenzen auf den
  Zustandstext (`const FString&`, gemeinsamer leerer Ersatz) statt ihn jeden
  Frame zu kopieren. Die Anzeige bleibt identisch.

### Tests nachgezogen (1.1.60-Folge)

- **Nahkampf-Test:** `WS2MeleeBalanceTest.cpp` erwartet den aktuellen
  Messer-Schaden 9,18 (7,06 × 1,30 aus dem 1.1.60-Schritt) statt 7,06.
- **Shop-Test:** `WS2ShopRankTest.cpp` erwartet Giftblick Stufe 5 mit Schaden
  30 und den Vergleich 24 → 30 statt 23 und 19 → 23.
- **Python-Datenprüfung:** `Tools/test_melee_balance_data.py` pinnt die
  aktuellen Nahkampf-Werte (Messer 9,18, Hammer 27,29, Kettensäge 6,49,
  Schildstoß 18,19/61,35, Rüstungsbrecher 23,4–93,6).
- **Versionsprüfung:** `Tools/test_release_147_ux.py` liest die Version jetzt
  aus `Config/DefaultGame.ini` und vergleicht sie mit Android-Anzeige, Tag,
  StoreVersion-Boden (≥ 75) und dem „Was ist neu“-Eintrag, statt 1.1.58 fest
  zu verdrahten.

### Unverändertes Spiel

- Balance (`weapons.json`, `bosses.json`, `fusion_recipes.json`, `arenas.json`),
  Klang und Haptik entsprechen 1.1.61.

## Prüfungen und Belege

- **Editor-Build:** `PASS` (`RELEASE_BUILD_OK steps=1 attempts=1 waited=0s`,
  `Build/build_1162_editor.log`; `Result: Succeeded`).
- **Automation `WS2.`:** **208/208 Success**, 0 Fehlschläge
  (`Build/automation_full_1162.log`).
- **Python:** **434 Tests OK** (skipped=2) (`Build/python_tests_1162.log`).
- `Tools/weapon_balance.py --check`: `PASS 48 weapons, 240 tiers`.
- `check_cpp_balance.py`: `balanced`; `check_wave_balance.py` und
  `check_progression.py`: Exit 0.
- `git diff --check`: sauber.
- **Lokaler Gesamtlauf** `python Tools/release_all.py --version 1.1.62
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.62
  --sim-work D:/WS2-Update-Sim-1.1.62 --zen-cache C:/WS2-Android-Zen-1.1.51
  --stop-after-sim`: Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und
  BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`),
  Android-BuildCookRun `PASS`, Windows-Paket (`24` Dateien), Download-Budget
  `DOWNLOAD_SIZE_OK 1.1.62 apk_bytes=262246415 budget_bytes=285000000
  headroom_bytes=22753585`, Delta `PASS` (6 geändert, 0 entfernt,
  100.713.370 Bytes, 96,0 MiB), Update-Simulation 1.1.61 → 1.1.62 `PASS`
  (Download 523.539.419 Bytes, 30 Einträge, Neustart ohne neue Anfrage),
  Log `Build/release_all_1.1.62_local.log`.

## Artefakte (Stand `Dist` und `C:/WS2-Android-1.1.62`)

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.62-Windows-x64.zip` | 419.733.917 | `86D95ED0497ABFDD3E6C2955271E4DF43C80C6824FA44E834524C9D216CC9EC1` |
| `WiesbadenSurvivors2-1.1.62-Android-arm64.apk` | 262.246.415 | `7E73EC4C405DDABE54EADA92DE092BF93A12314A1FA112676A26963FC259D256` |
| `WiesbadenSurvivors2-1.1.62-debug-symbols.zip` | 76.882.493 | `7DCD7161CF1E26AA6E551D7DDA21090AB8F2EC9CBE88CD4EAD44C42B0F646D50` |
| `WiesbadenSurvivors2-1.1.62-engine-extras.zip` | 21.828.121 | `B298632E69BF5F1E78F97D0780994438CCAB8C8AC4550C7B5CCAC6BD0E29CBD5` |
| `WiesbadenSurvivors2-1.1.61-to-1.1.62-Windows-x64-delta.zip` | 100.713.370 | `CEAA8DDB336A4C5490420D5130C347A79BB3996CDE6E00E27C1199C998DB5C4F` |

Die 1.1.62-APK hat Versionscode 79, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat. Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist
bytegleich mit der versionierten APK. Die Prüfsummendateien
(`WiesbadenSurvivors2-1.1.62-Windows-x64.sha256`,
`WiesbadenSurvivors2-1.1.62-Android-arm64.sha256`, `SHA256SUMS.txt`) erzeugt
der Veröffentlichungs-Schritt aus denselben Digests.

## Offene Punkte

- Gleiche externe Punkte wie in 1.1.61: Android-Geräteabnahme am Telefon,
  Sichtprüfung der APK, menschliche Testrunde. Der Kontakt-Schatten ist nicht
  per Screenshot geprüft; `-ws2enemyshadow=1/2` war schon in 1.1.59 enthalten.
- `Tools/check_android_arm64_device.py` steht noch auf Standard 1.1.58 (75);
  die Geräteabnahme für 1.1.62 braucht dort zuerst den neuen Standardwert.
