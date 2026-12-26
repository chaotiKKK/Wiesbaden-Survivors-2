# Wiesbaden Survivors 2 · 1.1.72 (Windows und Android)

Stand 26. Dezember 2026. 1.1.72 entfernt die letzten gelben Kreise auf dem
Boden und verbessert die Release-Werkzeuge.

## Änderungen

### Spiel

- **Perfektes Ausweichen ohne Goldring:** Der goldene Ring um den Spieler
  entfällt. Zeitlupe, Adrenalin (25 % mehr Angriffstempo), 20 %
  Abklingzeit-Erstattung, Klang, Haptik, HUD-Banner und das Koop-Signal
  bleiben unverändert.
- **Held: keine goldenen Bodenkreise mehr:**
  - Notfall-Geschütz (Ingenieur): der goldene Feldkreis entfällt.
  - Powerchord (Rockstar): der goldene Ring entfällt.
  - Power-Paket (David): der goldene Feldkreis entfällt.
  - Sprengsatz (Blindgänger): der goldene Feldkreis vor der Explosion
    entfällt; die Explosionsringe leuchten magenta statt orange.
  - Abschleppkralle (Baustellen-Petra): die Linie ist blau statt gold.
  - Bullseye (Sylvia): die Dartflug-Cue nutzt Blau statt Gold; die sichtbaren
    Darts und der rote Bullseye-Ring bleiben gleich.
  - Alle übrigen Fähigkeits-Cues (Mint, Magenta, Blau, Rot) und die
    Gegner-Statusfarben bleiben unverändert. Schaden, Abklingzeiten und
    Wirkung der Fähigkeiten bleiben gleich.
- **Tests:** `WS2.Combat.Evade.PerfectWindow` und
  `WS2.Combat.Evade.PerfectRewards` prüfen weiter die Zeitfenster und
  Belohnungen; die Erwartungen an den entfernten Ring sind gestrichen.
  `Tools/test_bump_release.py` prüft den neuen Versionssprung.

### Release-Werkzeuge

- **CI-Gates vollständig:** `Tools.test_release_runner_fallback`,
  `Tools.test_release_147_ux`, `Tools.test_camera_impact_debug_gate` und
  `Tools.test_bump_release` laufen jetzt in `Python-Tests` und im Test-Gate
  des Tag-Workflows. `Tools/check_release_workflow.py` prüft, dass beide
  Workflows dieselben Testmodule ausführen.
- **Versionssprung automatisiert:** `python Tools/bump_release.py --version
  1.1.72` setzt `ProjectVersion`, `Tag`, `VersionDisplayName`, `StoreVersion`
  und die Erwartungen in `Tools/check_android_arm64_device.py` sowie
  `Tools/test_check_android_arm64_device.py` und die Version im
  Release-Plan in einem Schritt. `--check` prüft, dass alle Dateien und der
  oberste Eintrag in `WS2WhatsNew.cpp` zusammenpassen.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.72`, `Tag=v1.1.72`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.72`,
  `StoreVersion=89`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.72; `Tools/check_android_arm64_device.py` und
  `Tools/test_check_android_arm64_device.py`: erwarten `1.1.72` (89).

## Prüfungen und Release-Build

- Release-Lauf `Tools/release_all.py --version 1.1.72 --ue-root
  D:/Epic-Unreal/UE_5.9` auf dem lokalen Rechner mit UE 5.9 (der Runner
  `WS2-HP-UE59` ist offline): Shipping-, Editor- und BuildCookRun-Schritt,
  Windows-ZIP, Android-APK, Größenprüfung, Delta 1.1.71 → 1.1.72 und
  Update-Simulation. Beleg: `Build/release_all_1.1.72_local.log`.
- Python-Tests, `Tools/bump_release.py --check` und Workflow-Vorprüfung sind
  grün.

## Offen

- Die menschliche Testrunde auf dem Telefon (BINKA-40-Hörbarkeit,
  Flash-Empfänger, Spielgefühl, Ergebnisbildschirm per Touch) und der LAN-Test
  mit zwei echten Geräten brauchen Personen und Geräte.
- Android-Gerätecheck 1.1.72: kein Gerät per ADB verbunden.
