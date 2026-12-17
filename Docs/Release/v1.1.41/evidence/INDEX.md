# Evidence v1.1.41 – finaler Release-Build

Stand 17. Dezember 2026. Alle Aufnahmen und Trace-Auszüge in diesem Ordner
stammen aus dem finalen Quellstand für 1.1.41 vom 17. Dezember 2026
(`Build/release_all_1.1.41_local.log`, `RELEASE_BUILD_OK steps=3 attempts=3
waited=0s`, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.41 (not
published)`). Kein Bild und kein Trace stammt aus einem älteren Quellstand.

## Build-Stempel und Version

- Projektversion: `Config/DefaultGame.ini` → `ProjectVersion=1.1.41`,
  `[WS2.ReleaseNotes] Tag=v1.1.41`.
- Android: `Config/Android/AndroidEngine.ini` → `VersionDisplayName=1.1.41`,
  `StoreVersion=58`; APK-Receipt `Dist/Android-1.1.41/android-package.json`
  meldet `version=1.1.41`, `version_code=58`, Paket
  `de.wiesbadensurvivors.ws2`, `arm64-v8a`, minSdk 26, targetSdk 36.
- Titelbild: `Content/Data/TitleWiesbaden.jpg` (1280×720, SHA-256
  `5A0A353AF2372F49926B1E7E8D8F6B8C63BB44E0E5CD2A6C9FEF10B67A93F7EE`),
  sichtbar in `title/title_main.png`, `title/21x9_title_main.png` und
  `title/mobile_title_main.png`; Titelbildschirm zeigt `Version 1.1.41`.
- „Was ist neu“-Dialog: Eintrag 1.1.41 in
  `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
  (`whatsnew/whatsnew_960x540.png`, `whatsnew/whatsnew_800x450.png`,
  `whatsnew/whatsnew_1920x1080.png`, `title/title_whatsnew.png`,
  `title/21x9_title_whatsnew.png`, `title/mobile_title_whatsnew.png`).
- Geprüfte Shipping-EXE: `Dist/Release-1.1.41/Windows/WiesbadenSurvivors2.exe`
  aus `Build/release_all_1.1.41_local.log`.

## Prüfläufe gegen diesen Build

- Automationstests (Editor-Build aus demselben Quellstand):
  `Build/automation_full_1.1.41.log` → 124 Tests, **124 Success, 0 Fail**,
  `...Automation Test Queue Empty 124 tests performed.`, Exit 0
  (`Build/automation_full_1.1.41_exit.txt`). Darin
  `WS2.Movement.EnemyPassThrough` mit `Result={Success}`
  (`traces/movement_test.txt`).
- Proof-Läufe gegen die finale Shipping-EXE
  (`Build/proof_1141_final/`, Batch-Lanes aus `Build/run_batch13.log` →
  `BATCH13_DONE`; Welle 9, Kamera/Persistenz und Bosse nach dem
  Parallel-Lauf einzeln mit frischem Profil wiederholt):
  - „Was ist neu“ (`traces/whatsnew_proof.txt`): 960×540, 800×450 und
    1920×1080 jeweils `WHATSNEW PROOF DONE fails=0`; `closeInside=1
    heading=1`; Auto-Schließen `closed=1 elapsed=19.9 solo=1 result=PASS`;
    Schließen per Klick auf **Schließen** und per Klick außerhalb; erneutes
    Öffnen bleibt offen bis zum Schließen.
  - Titel (`traces/title_proof.txt`): 16:9, 21:9 und Touch-Layout 1280×720
    jeweils `TITLE PROOF DONE fails=0`; Buttons in der unteren Dock-Leiste
    (Desktop 50 px hoch, Touch 50,6 px).
  - Kamera (`traces/camera_proof.txt`): `mode=camera`, `mode=camera_persist`
    und `mode=camera_alley` jeweils `CAMERA PROOF DONE result=PASS fails=0`.
  - Spawn-Vorwarnung (`traces/telegraph_proof.txt`): Welle 1 `frames=4 of=4`,
    Welle 9 Schlussblock `frames=2 of=2` (`serial=193`, `incoming=7`),
    Beschwörer `frames=4 of=4`.
  - Bosse (`traces/boss_proof.txt`): `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD (`traces/hud_proof.txt`): acht Aufnahmen in `hud/` (normal, catchup,
    boss, catchupboss × 16:9 und 21:9), alle `HUD PROOF DONE`; Exit 0.

## Ordner

- `whatsnew/`: Dialog „Was ist neu“ in 960×540 (Touch), 800×450 (Touch) und
  1920×1080.
- `title/`: Titel, Optionen, Update-Suche, Steuerung und „Was ist neu“ in
  16:9, 21:9 (`21x9_`) und Touch 1280×720 (`mobile_`), neues Dock-Layout mit
  Logo oben links und QR-Karte oben rechts.
- `camera/`, `camera_persist/`, `camera_alley/`: Kamera, Persistenz,
  Wand/Gebäude und Gassen Kurpark/Innenstadt.
- `telegraph/`, `bosses/`, `hud/`: Regressionsnachweis aus diesem Quellstand.
- `traces/`: Trace-Auszüge der Proof-Läufe und des Bewegungstests.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.41.zip` | 476.874.915 | `9EAC91CD88A6DBA04657769F15A4D00556614626444C2F7FB732B19FBA885F37` |
| `WiesbadenSurvivors2-1.1.41-debug-symbols.zip` | 74.848.675 | `8EA90E0D285617895281FC09FC67492CC086A38CA96D0F90569B32D78AD04DEA` |
| `WiesbadenSurvivors2-1.1.41-engine-extras.zip` | 21.828.121 | `CE5ED3E18CD3AB66F12A48AC07A11997F22B7F695B1E48DE91D40141292AA3DD` |
| `WiesbadenSurvivors2-1.1.41.sha256` | 319 | `024EB84C6E9C7DC3CCCCFE85EF70C371D492A8A47E179547077B24D81204D6D6` |
| `WiesbadenSurvivors2-1.1.41-Android-arm64.apk` | 320.427.131 | `DBACA4F4493CE3E21E19F3E4DF4E7153E57976C6BD2DACBC263B245719CB3F23` |

Veröffentlicht mit `RELEASE_ALL_OK v1.1.41 published and verified (7 assets)`
(`Build/release_all_1.1.41_publish.log`) und `--verify-only` →
`RELEASE_ALL_OK verified published release v1.1.41`
(`Build/release_all_1.1.41_verify.log`).
