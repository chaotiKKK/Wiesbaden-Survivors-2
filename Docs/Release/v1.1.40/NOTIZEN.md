# Wiesbaden Survivors 2 · 1.1.40 (Windows und Android)

Stand 17. Dezember 2026. 1.1.40 behebt die blockierte Bewegung: Spielfiguren
bleiben nicht mehr an Gegnern hängen. Version 1.1.40, Android-Versionscode 57.

## Das ist neu

- **Gegner blockieren nicht mehr.** Spielfiguren laufen wieder durch lebende
  Gegner hindurch und bleiben nicht an ihnen hängen.
- **Gegner werden nicht verschoben.** Arena-Wände, Gegner-Trennung und
  Kontaktschaden bleiben erhalten. Fliegende Gegner und Bosse blockieren
  weiterhin nicht.
- **Erhalten aus 1.1.39:** Der „Was ist neu“-Dialog lässt sich per Knopf,
  Zurück-Taste, Tippen außerhalb und nach 20 Sekunden automatisch schließen.
- **Erhalten aus 1.1.38 und früher:** Spawn-Vorwarnung, HUD, 3rd-Person-Kamera,
  acht texturierte Bosse und alle weiteren Punkte.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`, Shipping,
  Editor und BuildCookRun Exit 0; Android `Android package verified`;
  Update-Simulation 1.1.39 → 1.1.40 bestanden
  (`RELEASE_ALL_LOCAL_OK`, `Build/release_all_1.1.40_local.log`).
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.40.log`), darunter
  `WS2.Movement.EnemyPassThrough` (Durchlaufen durch einzelnen Gegner und
  Gegner-Ring, Gegner bewegen sich ≤ 0,01 px) und `WS2.Movement.HitchSafety`.
- Proof-Lauf gegen die finale Shipping-EXE: `WHATSNEW PROOF DONE fails=0` bei
  1920×1080, 960×540 und 800×450; Titel 16:9, 21:9 und 1280×720 Touch
  `fails=0`; Kamera, Telegraph, Bosse (8/24) und HUD (8 Aufnahmen) bestanden.
  Alle Proof-Läufe Exit 0. Evidence mit 75 Aufnahmen und 7 Trace-Auszügen in
  [Docs/Release/v1.1.40/evidence/INDEX.md](evidence/INDEX.md).
- Windows-Paket `WiesbadenSurvivors2-1.1.40.zip`: 476.896.377 Bytes, SHA-256
  `5153AD08D28F9B4AC573508C9E9CFCCE7274D469984989864E995D8AE74C67A5`;
  Debug-Symbole 75.459.475 Bytes, SHA-256
  `9FB7B36DEB2C68B1EC7F311D381568EB55942053092F390494453D9B7C48ACBD`;
  Engine-Extras 21.828.121 Bytes, SHA-256
  `032EE92546591DDB911FD4552FB6F113FA12D21AF0019C7DEDE3AC7DE7860975`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.40-Android-arm64.apk`:
  320.443.663 Bytes, SHA-256
  `CB19605EB72FBEEBAA620C4696A0FB7B0B238C9B2CA0A80847D551E195C17FAB`,
  Versionscode 57, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36. Gebaut und verifiziert, aber nicht auf einem Gerät geprüft.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.40 published and verified (7 assets)`; alle sieben
  Assets wurden über die GitHub-API mit Größe und SHA-256 geprüft. Öffentlich
  seit 17. Dezember 2026.
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.40

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.40.md](../../Release-1.1.40.md).
