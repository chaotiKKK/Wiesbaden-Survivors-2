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
- Über dem Kopf des Spielers steht eine Lebensleiste wie in World of Warcraft
  mit Name darüber und Prozentwert im Balken; im Kampf und im Koop sichtbar.
- Bei der Waffe oben links stehen die Gewinne einer Fusion (Schaden,
  Element-Effekt, Brand, Verlangsamung, Betäubung und Rüstungsdurchschlag)
  als eigene Zeile mit Umbruch; derselbe Text erscheint im Fusionstext.
- Der gelbe Flowkreis um den Spieler ist entfernt; Flow-Anzeige und Mechanik
  bleiben.
- Der leere zweite Auftragsknopf ist entfernt; es gibt nur noch „Ohne
  Treffer".

### Kamera und Gegner

- Die Kamera folgt fest im Brotato-Stil: feste Höhe, fester Abstand, fester
  Winkel, ohne Zoom, Boss-Rahmung, Schub oder Wackeln.
- Nichtbosse markieren ihre Angriffe nicht mehr auf dem Boden: Melee-, Schützen-
  und Mörser-Bodenmarkierungen werden weder erzeugt noch gezeichnet.
  Bossangriffe und Spawn-Warnungen bleiben.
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

## Prüfungen und Release-Build

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development`: Succeeded.
- Shipping-Build `WiesbadenSurvivors2 Win64 Shipping`: Succeeded.
- UE-Automation `WS2.`: 224 Tests, 224 erfolgreich, 0 Fehler
  (`Build/automation_1.1.67_final2.log`).
- Python-Tests `python -m unittest discover -s Tools -p "test_*.py"`: 443 Tests
  OK, 2 Umgebungs-Skips (`Build/unittest_1.1.67_final.log`).
- Release-Lauf vom Stand 1.1.67: `python Tools/release_all.py --version 1.1.67`
  mit Shipping, Editor, BuildCookRun, Windows-ZIP, Android-APK, Delta und
  Update-Simulation 1.1.65 → 1.1.67 (30 Einträge, kein neuer Download nach
  Neustart); `RELEASE_ALL_LOCAL_OK v1.1.67`
  (`Build/release_all_1.1.67_final_local.log`).
- Windows-ZIP: 427.212.807 Bytes, SHA-256
  `32E838F52FFFE6F4A7C0AB44C2BF3FDB02E9F89A9E27AEA3E75C44005C2A9AE7`.
- Android-APK: 232.564.659 Bytes (Budget 285.000.000), SHA-256
  `0F3C0E77B15CF1BB080A5BDD12423306A5CE9A3ED867D44FAD608E0E7D48204F`.
- Debug-Symbole: 76.445.845 Bytes; Engine-Extras: 21.828.121 Bytes.
- Delta 1.1.65 → 1.1.67: 102.624.684 Bytes (8 geändert, 0 entfernt), SHA-256
  `BB9A85B2BC4F0B2FC222EF7B4F5F1BB24CF34258ECEB53467DB9362A7D8FD9A0`.
- `python Tools/package_windows_release.py --check-docs`: `DOC_ARTIFACTS_OK`.
- README-Aufnahmen mit den Proof-Modi `-ws2proof=readme` (Entwickler, Titel,
  Charakterauswahl), `-ws2proof=readmeboss -ws2sebboorbit` (zehn Orbitbilder um
  Sebbos Rogue-KI) und `-ws2shopproof=1` (Shop) in `Docs/screenshots/`.
- Offen: ARM64-Gerätecheck auf dem Poco F7 Pro (kein ADB-Gerät verbunden).
