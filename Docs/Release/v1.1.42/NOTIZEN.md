# Wiesbaden Survivors 2 · 1.1.42 (Windows und Android)

Stand 17. Dezember 2026. 1.1.42 bringt mit David einen neuen Charakter und
ersetzt Kiosk-Manni. Version 1.1.42, Android-Versionscode 59.

## Das ist neu

- **Neuer Charakter David.** David steht als grau gekleideter Kumpel in
  College-Jacke, dunkler Jeans und weißen Sneakern in der Arena. Er ersetzt
  Kiosk-Manni an derselben Stelle der Figurenauswahl.
- **Gleiche Spielwerte, neuer Name.** David behält Mannis Werte (Glück +25,
  Ernte +4, maximale LP +10, Tempo −5), die Dienstpistole als Startwaffe und
  den Team-Bonus „2× Urzeit“. Seine Fähigkeit heißt jetzt **Power-Paket** und
  wirkt weiter wie bisher: Material, Heilung und Angriffstempo für nahe
  Teammitglieder.
- **Neue 3D-Figur.** Das gelieferte Modell wurde für das Spiel auf Arme nach
  unten gedreht, auf 11.800 Dreiecke vereinfacht und mit einer 2048er-Textur
  versehen. David wird als statische Figur mit 126 Einheiten Größe gerendert;
  seine Vorschau in der Lobby nutzt denselben Pfad.
- **Erhalten aus 1.1.41:** der neue Titelbildschirm mit dem Wiesbadener Team
  und dem kompakten Titelmenü, QR-Hinweis oben rechts sowie alle Punkte aus
  1.1.40 und früher (Durchlaufen durch Gegner, „Was ist neu“-Dialog,
  Spawn-Vorwarnung, HUD, 3rd-Person-Kamera, acht texturierte Bosse).

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`, Shipping,
  Editor und BuildCookRun Exit 0; Android `Android package verified`;
  Update-Simulation 1.1.41 → 1.1.42 bestanden
  (`RELEASE_ALL_LOCAL_OK`, `Build/release_all_1.1.42_local.log`).
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.42.log`), Exit 0.
- Proof-Läufe gegen die finale Shipping-EXE: „Was ist neu“ `fails=0` bei
  1920×1080, 960×540 und 800×450; Titel 16:9, 21:9 und 1280×720 Touch
  `fails=0`; Kamera, Telegraph, Bosse (8/24) und HUD (8 Aufnahmen) bestanden.
  Zwei parallele Läufe (Titel 16:9, Kamera) beendeten ihre Prüfung jeweils mit
  Erfolg, liefen aber in den Zeitrahmen; beide wurden einzeln mit frischem
  Profil und Exit 0 wiederholt. David-Läufe mit `-ws2hero=david` auf 16:9 und
  21:9 zeigen `HERO VISUAL hero=david mesh=SM_David static=1` und
  `RUN START ... hero=David`; HUD und Spielfigur sind auf den Aufnahmen zu
  sehen. Evidence mit 81 Aufnahmen und 8 Trace-Auszügen in
  [Docs/Release/v1.1.42/evidence/INDEX.md](evidence/INDEX.md).
- Windows-Paket `WiesbadenSurvivors2-1.1.42.zip`: 479.186.998 Bytes, SHA-256
  `30FF9CD82DFFCA5AA6BA6A283A6F7D541BC910A5F8C1A720AA975F9AC631AEED`;
  Debug-Symbole 74.910.165 Bytes, SHA-256
  `548F61CF4B23BC7F517CE66801600A861720166F81C3B96B13250ACAC9B6BB73`;
  Engine-Extras 21.828.121 Bytes, SHA-256
  `FF7D694826E4AE15E8EE9209E109D9DC3DE1AA988469E0511AFA2B18F7D9B4D0`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.42-Android-arm64.apk`:
  322.943.387 Bytes, SHA-256
  `1620F72306BC6958CCBB1E0C917573EC7ADCD26DB9AA116DDEE1961FE9515C2F`,
  Versionscode 59, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36. Gebaut und verifiziert, aber nicht auf einem Gerät geprüft.

## Veröffentlichung

- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.42
- Am 17. Dezember 2026 über `Tools/release_all.py` veröffentlicht und danach
  mit `--verify-only` geprüft: `RELEASE_ALL_OK v1.1.42 published and verified
  (7 assets)` und `RELEASE_ALL_OK verified published release v1.1.42`
  (`Build/release_all_1.1.42_publish.log`,
  `Build/release_all_1.1.42_verify.log`). Das Release ist öffentlich; alle
  sieben Assets wurden mit Größe und SHA-256 bestätigt.

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.42.md](../../Release-1.1.42.md).
