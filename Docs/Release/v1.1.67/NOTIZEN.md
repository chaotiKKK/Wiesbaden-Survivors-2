# Wiesbaden Survivors 2 · 1.1.67 (Windows und Android)

Stand 24. Dezember 2026. 1.1.67 räumt HUD und Kamera auf, macht Fusionen und
Bosskampf lesbarer und benennt Ö in Denise McKay um. Version 1.1.67,
Android-Versionscode 84.

## Änderungen

### HUD

- Kopfgeld und Elite-Badges sind entfernt: kein Kopfgeld-Panel, keine
  Elite-Aura, keine KOPFGELD/ELITE-Markierungen und keine Kopfgeldjagd mehr.
  Der Wellenauftrag „Ohne Treffer" bleibt.
- Die Wellenzeit läuft doppelt so groß und in Rot, sobald die Welle läuft.
- Über dem Spieler steht eine Lebensleiste wie in World of Warcraft mit Name
  und aktuellem Prozentwert; im Kampf und im Koop sichtbar.
- Bei der Waffe oben links stehen die Gewinne einer Fusion (Schaden,
  Feuerrate, Reichweite, Radius, Tempo und weitere Werte) als eigene Zeilen;
  derselbe Text erscheint im Fusionstext und in der Shop-Waffenbeschreibung.
- Der gelbe Flowkreis um den Spieler ist entfernt; Flow-Anzeige und Mechanik
  bleiben.

### Kamera und Gegner

- Die Kamera folgt fest im Brotato-Stil: feste Höhe, fester Abstand, fester
  Winkel, ohne Zoom, Boss-Rahmung, Schub oder Wackeln.
- Nichtbosse markieren ihre Angriffe nicht mehr auf dem Boden. Bossangriffe
  und Spawn-Warnungen bleiben.
- Der Proof-Orbit `-ws2sebboorbit` mit optionalem `-ws2orbitangle=<Grad>`
  dient nur den README-Aufnahmen und ist im normalen Spiel nie aktiv.

### Helden und Daten

- Ö heißt jetzt Denise McKay, farbige Air-Force-Technikerin; ihre Waffen
  tragen den Namen „Denises Signature".
- Statische Helden ohne Rig (David) erhalten eine stärkere prozedurale
  Lauf- und Idle-Bewegung in Arena und Vorschau.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.67`, `Tag=v1.1.67`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.67`,
  `StoreVersion=84`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.67.

## Prüfungen und lokaler Build

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development`: Succeeded.
- Shipping-Build `WiesbadenSurvivors2 Win64 Shipping`: Succeeded; Unity-Build-Kollision
  `EEmblem` in `WS2CoopSignalsRender.cpp` durch `WS2CoopSignals::EEmblem` behoben.
- Python-Tests `python -m unittest discover -s Tools -p "test_*.py"`: 443 Tests OK
  (2 Umgebungs-Skips), `Build/unittest_1.1.67b.log`.
- `python Tools/release_all.py --version 1.1.67 --ue-root D:/Epic-Unreal/UE_5.9
  --android-out C:/WS2-Android-1.1.67 --sim-work D:/WS2-Update-Sim-1.1.67
  --stop-after-sim`: `RELEASE_ALL_LOCAL_OK v1.1.67`, Shipping/Editor/BuildCookRun
  PASS, Android-BuildCookRun PASS, Update-Simulation 1.1.65 → 1.1.67 PASS
  (30 Einträge, kein neuer Download nach Neustart), nichts hochgeladen.
- Windows-ZIP: 427.223.955 Bytes; Android-APK: 232.580.099 Bytes (Budget
  285.000.000); Delta 1.1.65 → 1.1.67: 102.635.835 Bytes (8 geändert, 0 entfernt).
- `python Tools/package_windows_release.py --check-docs`: `DOC_ARTIFACTS_OK`.
- README-Aufnahmen mit den Proof-Modi `-ws2proof=readme` (Entwickler, Titel,
  Charakterauswahl), `-ws2proof=readmeboss -ws2sebboorbit` (zehn Orbitbilder um
  Sebbos Rogue-KI) und `-ws2shopproof=1` (Shop) in `Docs/screenshots/`.
- Offen: ARM64-Gerätecheck auf dem Poco F7 Pro (kein ADB-Gerät verbunden),
  Veröffentlichung/Tag v1.1.67.
