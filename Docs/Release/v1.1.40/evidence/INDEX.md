# Evidence v1.1.40 – finaler Release-Build

Stand 17. Dezember 2026. Alle Aufnahmen und Trace-Auszüge in diesem Ordner
stammen aus dem finalen Build vom 17. Dezember 2026
(`Build/release_all_1.1.40_local.log`, `RELEASE_BUILD_OK steps=3 attempts=3
waited=0s`, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.40 (not
published)`). Kein Bild und kein Trace stammt aus einem älteren Build.

## Build-Stempel und Version

- Projektversion: `Config/DefaultGame.ini` → `ProjectVersion=1.1.40`,
  `[WS2.ReleaseNotes] Tag=v1.1.40`.
- Android: `Config/Android/AndroidEngine.ini` → `VersionDisplayName=1.1.40`,
  `StoreVersion=57`; APK-Receipt `Dist/Android-1.1.40/android-package.json`
  meldet `version=1.1.40`, `version_code=57`, Paket
  `de.wiesbadensurvivors.ws2`, `arm64-v8a`, minSdk 26, targetSdk 36.
- „Was ist neu“-Dialog: Eintrag 1.1.40 in
  `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
  (`whatsnew/whatsnew_960x540.png`, `whatsnew/whatsnew_800x450.png`,
  `whatsnew/whatsnew_1920x1080.png`, `title/title_whatsnew.png`,
  `title/21x9_title_whatsnew.png`, `title/mobile_title_whatsnew.png`).
  Titelbildschirm zeigt `Version 1.1.40` (`title/title_main.png`).
- Geprüfte Shipping-EXE: `Dist/Release-1.1.40/Windows/WiesbadenSurvivors2.exe`
  aus dem Build-Lauf `Build/release_all_1.1.40_local.log`.

## Prüfläufe gegen diesen Build

- Automationstests (Editor-Build aus demselben Quellstand):
  `Build/automation_full_1.1.40.log` → 124 Tests, **124 Success, 0 Fail**,
  `...Automation Test Queue Empty 124 tests performed.`, Exit 0
  (`Build/automation_full_1.1.40_exit.txt`). Darin
  `WS2.Movement.EnemyPassThrough` mit `Result={Success}` und
  `WS2.Movement.HitchSafety` mit `Result={Success}`
  (`traces/movement_test.txt`).
- Proof-Läufe gegen die finale Shipping-EXE (`Build/run_batch12.sh`,
  `Build/run_batch12.log` → `BATCH12_DONE`; Rohdaten unter
  `Build/proof_1140_final/`):
  - „Was ist neu“ (`traces/whatsnew_proof.txt`): 960×540, 800×450 und
    1920×1080 jeweils `WHATSNEW PROOF DONE fails=0`; `closeInside=1
    heading=1`; Auto-Schließen `closed=1 elapsed=19.8/19.9/19.8 solo=1
    result=PASS`; Schließen per Klick auf **Schließen** und per Klick
    außerhalb; erneutes Öffnen bleibt offen bis zum Schließen.
  - Titel (`traces/title_proof.txt`): 16:9, 21:9 und Touch-Layout 1280×720
    jeweils `TITLE PROOF DONE fails=0`.
  - Kamera (`traces/camera_proof.txt`): `mode=camera`, `mode=camera_persist`
    und `mode=camera_alley` jeweils `CAMERA PROOF DONE result=PASS fails=0`.
  - Spawn-Vorwarnung (`traces/telegraph_proof.txt`): Welle 1 `frames=4 of=4`,
    Welle 9 Schlussblock `frames=2 of=2`, Beschwörer `frames=4 of=4`.
  - Bosse (`traces/boss_proof.txt`): `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD (`traces/hud_proof.txt`): acht Aufnahmen in `hud/` (normal, catchup,
    boss, catchupboss × 16:9 und 21:9), alle `HUD PROOF DONE`; Exit 0.

## Ordner

- `whatsnew/`: Dialog „Was ist neu“ in 960×540 (Touch), 800×450 (Touch) und
  1920×1080.
- `title/`: Titel, Optionen, Update-Suche, Steuerung und „Was ist neu“ in
  16:9, 21:9 (`21x9_`) und Touch 1280×720 (`mobile_`).
- `camera/`: Kamera, Persistenz, Wand/Gebäude und Gassen Kurpark/Innenstadt.
- `telegraph/`, `bosses/`, `hud/`: Regressionsnachweis aus diesem Build.
- `traces/`: Trace-Auszüge der Proof-Läufe und der Bewegungstests.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.40.zip` | 476.896.377 | `5153AD08D28F9B4AC573508C9E9CFCCE7274D469984989864E995D8AE74C67A5` |
| `WiesbadenSurvivors2-1.1.40-debug-symbols.zip` | 75.459.475 | `9FB7B36DEB2C68B1EC7F311D381568EB55942053092F390494453D9B7C48ACBD` |
| `WiesbadenSurvivors2-1.1.40-engine-extras.zip` | 21.828.121 | `032EE92546591DDB911FD4552FB6F113FA12D21AF0019C7DEDE3AC7DE7860975` |
| `WiesbadenSurvivors2-1.1.40.sha256` | 319 | `F5E56401D704292CCF117971FC012AADBDFADF0ED4D41281DCF739E80C65DAD8` |
| `WiesbadenSurvivors2-1.1.40-Android-arm64.apk` | 320.443.663 | `CB19605EB72FBEEBAA620C4696A0FB7B0B238C9B2CA0A80847D551E195C17FAB` |
