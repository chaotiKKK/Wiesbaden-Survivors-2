# Wiesbaden Survivors 2 · 1.1.62 (Windows und Android)

Stand 23. Dezember 2026. 1.1.62 ist ein Übersichts-, HUD- und Test-Feinschliff:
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

- Editor-Build: `PASS` (`RELEASE_BUILD_OK steps=1 attempts=1 waited=0s`,
  `Build/build_1162_editor.log`; `Result: Succeeded`).
- Automation `WS2.`: **208/208 Success**, 0 Fehlschläge
  (`Build/automation_full_1162.log`).
- Python: **434 Tests OK** (skipped=2) (`Build/python_tests_1162.log`).
- `Tools/weapon_balance.py --check`: `PASS 48 weapons, 240 tiers`.
- `check_cpp_balance.py`: `balanced`; `check_wave_balance.py` und
  `check_progression.py`: Exit 0.
- `git diff --check`: sauber.

## Offene Punkte

- Gleiche externe Punkte wie in 1.1.61: Android-Geräteabnahme am Telefon,
  Sichtprüfung der APK, menschliche Testrunde. Der Kontakt-Schatten ist nicht
  per Screenshot geprüft; `-ws2enemyshadow=1/2` war schon in 1.1.59 enthalten.
- Ein vollständiger Release-Lauf für 1.1.62 (Shipping-Build, Windows-Paket,
  Android-APK, Delta 1.1.61 → 1.1.62, Update-Simulation, Veröffentlichung) und
  `Docs/Release-1.1.62.md` wurden noch nicht gefahren.
