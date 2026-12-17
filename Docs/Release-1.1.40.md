# Gegner blockieren nicht mehr – 1.1.40 (Windows und Android)

Stand 17. Dezember 2026. 1.1.40 baut auf dem veröffentlichten 1.1.39 auf und
behebt die blockierte Bewegung: Spielfiguren bleiben nicht mehr an Gegnern
hängen und laufen wieder durch lebende Gegner hindurch. Gegner werden dabei
weiterhin nicht verschoben; Arena-Wände, Gegner-Trennung und Kontaktschaden
bleiben erhalten. Version 1.1.40, Android-Versionscode 57.

## Änderungen

- **Gegner blockieren die Spielfigur nicht mehr.**
  - `WS2PlayerPawn.cpp`: `ApplyMovementStep` ruft
    `AWS2Crowd::ResolvePlayerAgainstEnemies` nicht mehr auf. Die Bewegung
    prüft weiterhin die Arena-Grenzen und Wände (`Arena->ResolveCircle`) in
    50-ms-Abschnitten, sodass lange Bilder nicht durch Wände tunneln. Lebende
    Gegner halten die Spielfigur nicht mehr fest.
  - `WS2Crowd.cpp`/`WS2Crowd.h`: `ResolvePlayerAgainstEnemies` ist entfernt.
    `ClampEnemyStepAgainstPlayer` bleibt: Gegner werden nicht vom Spieler
    weggeschoben und stoppen am Kontakt, statt in die Spielfigur zu laufen.
    Gegner-Trennung untereinander und Kontaktschaden bei Überlappung bleiben
    unverändert. Im LAN gilt das Durchlaufen auch für replizierte Gegner.
  - `WS2MovementStepTest.cpp`: Der Test `WS2.Movement.EnemyBlock` heißt jetzt
    `WS2.Movement.EnemyPassThrough` (`FWS2PlayerEnemyPassThroughTest`). Er
    prüft, dass die Spielfigur durch einen einzelnen Gegner und durch einen
    Ring aus sechs stehenden Gegnern hindurchläuft, hinter dem Gegner
    herauskommt und die Gegner dabei höchstens 0,01 px bewegt werden. Die
    Wand- und Hitch-Prüfung in `WS2.Movement.HitchSafety` bleibt erhalten.
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.40`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.40` mit neuer Zusammenfassung.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.40`,
    `StoreVersion=57`.
  - `WS2WhatsNew.cpp`: Eintrag 1.1.40 für den „Was ist neu“-Dialog.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`
  (`Build/release_all_1.1.40_local.log`): Shipping, Editor und BuildCookRun
  Exit 0; Windows-Paket und Android-Paket (`Android package verified`,
  `C:/WS2-Android-1.1.40/android-package.json`) erstellt; Update-Simulation
  1.1.39 → 1.1.40 bestanden (Windows-ZIP 579.252.937 Bytes, 30 Einträge,
  Paar-Feed bietet die Android-APK an, Neustart ohne neue Anfragen,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.40 (not published)`).
- Automationstests: die vollen 124 Tests liefen gegen den finalen Editor-Build
  mit **124 Success / 0 Fail**, `...Automation Test Queue Empty 124 tests
  performed.`, Exit 0 (`Build/automation_full_1.1.40.log`). Darin
  `WS2.Movement.EnemyPassThrough` mit `Result={Success}` und
  `WS2.Movement.HitchSafety` mit `Result={Success}`.
- Proof-Läufe gegen die finale Shipping-EXE
  (`Dist/Release-1.1.40/Windows/WiesbadenSurvivors2.exe`,
  `Build/proof_1140_final/`, `Build/run_batch12.log` → `BATCH12_DONE`, alle
  Proof-Marker bestanden, Exit 0):
  - „Was ist neu“: `WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540
    (Touch-Layout) und 800×450 (Touch-Layout), mit `closeInside=1`,
    Auto-Schließen `elapsed=19.8/19.9/19.8 solo=1 result=PASS`, Schließen per
    Klick und per Klick außerhalb.
  - Titel: 16:9, 21:9 und 1280×720 mit Touch-Layout jeweils `fails=0`.
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`.
  - Telegraph: Welle 1 `frames=4 of=4`, Welle 9 Schlussblock `frames=2 of=2`,
    Beschwörer `frames=4 of=4`.
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle
    `HUD PROOF DONE`.
- Evidence-Sammlung `Docs/Release/v1.1.40/evidence/` mit 75 Aufnahmen und 7
  Trace-Auszügen aus genau diesem finalen Lauf, Index in
  `Docs/Release/v1.1.40/evidence/INDEX.md`.
- Python-Gates: `package_windows_release.py --verify` (alle vier Pakete PASS),
  `--check-docs`, `--check-reproducible`, `check_character_evidence.py`,
  `check_progression.py`, `check_lobby_ui.py`, `check_doves_and_darts.py`,
  `check_android_release.py --version 1.1.40`, `git diff --check`;
  `check_release_workflow.py` mit `GITHUB_TOKEN`.
- Android-ARM64-APK nicht auf einem echten Gerät geprüft; die Bewegung ist
  über den Automationstest `WS2.Movement.EnemyPassThrough` belegt.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.40.zip` | 476.896.377 | `5153AD08D28F9B4AC573508C9E9CFCCE7274D469984989864E995D8AE74C67A5` |
| `WiesbadenSurvivors2-1.1.40-debug-symbols.zip` | 75.459.475 | `9FB7B36DEB2C68B1EC7F311D381568EB55942053092F390494453D9B7C48ACBD` |
| `WiesbadenSurvivors2-1.1.40-engine-extras.zip` | 21.828.121 | `032EE92546591DDB911FD4552FB6F113FA12D21AF0019C7DEDE3AC7DE7860975` |
| `WiesbadenSurvivors2-1.1.40.sha256` | 319 | `F5E56401D704292CCF117971FC012AADBDFADF0ED4D41281DCF739E80C65DAD8` |
| `WiesbadenSurvivors2-1.1.40-Android-arm64.apk` | 320.443.663 | `CB19605EB72FBEEBAA620C4696A0FB7B0B238C9B2CA0A80847D551E195C17FAB` |

Die Android-ARM64-APK hat den Versionscode 57, das Paket
`de.wiesbadensurvivors.ws2`, minSdk 26 und targetSdk 36.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.40 published and verified (7 assets)`; alle sieben
  Assets (Windows-ZIP, Android-APK, Debug-Symbole, Engine-Extras, zwei
  Prüfsummen-Sidecars und `SHA256SUMS.txt`) wurden über die GitHub-API mit
  Größe und SHA-256 geprüft. Öffentlich seit 17. Dezember 2026.
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.40

## Bekannte Grenzen

- Die Android-APK wurde gebaut, signiert und verifiziert, aber nicht auf einem
  realen ARM64-Telefon gestartet.
- Die übrigen Punkte aus 1.1.39 (schließbarer „Was ist neu“-Dialog) bleiben
  unverändert enthalten.
