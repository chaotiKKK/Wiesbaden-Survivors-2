# Evidence v1.1.42 – finaler Release-Build

Stand 17. Dezember 2026. Alle Aufnahmen und Trace-Auszüge in diesem Ordner
stammen aus dem finalen Quellstand für 1.1.42 vom 17. Dezember 2026
(`Build/release_all_1.1.42_local.log`, `RELEASE_BUILD_OK steps=3 attempts=3
waited=0s`, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.42 (not
published)`). Kein Bild und kein Trace stammt aus einem älteren Quellstand.

## Build-Stempel und Version

- Projektversion: `Config/DefaultGame.ini` → `ProjectVersion=1.1.42`,
  `[WS2.ReleaseNotes] Tag=v1.1.42`.
- Android: `Config/Android/AndroidEngine.ini` → `VersionDisplayName=1.1.42`,
  `StoreVersion=59`; APK-Receipt `Dist/Android-1.1.42/android-package.json`
  meldet `version=1.1.42`, `version_code=59`, Paket
  `de.wiesbadensurvivors.ws2`, `arm64-v8a`, minSdk 26, targetSdk 36.
- Titelbild: `Content/Data/TitleWiesbaden.jpg` (1280×720, SHA-256
  `5A0A353AF2372F49926B1E7E8D8F6B8C63BB44E0E5CD2A6C9FEF10B67A93F7EE`),
  unverändert aus 1.1.41, sichtbar in `title/title_main.png`,
  `title/21x9_title_main.png` und `title/mobile_title_main.png`;
  Titelbildschirm zeigt `Version 1.1.42`.
- „Was ist neu“-Dialog: Eintrag 1.1.42 in
  `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
  (`whatsnew/whatsnew_960x540.png`, `whatsnew/whatsnew_800x450.png`,
  `whatsnew/whatsnew_1920x1080.png`, `title/title_whatsnew.png`,
  `title/21x9_title_whatsnew.png`, `title/mobile_title_whatsnew.png`).
- David-Assets: `Art/scripts/prepare_david.py` → `SM_David.fbx` (11.800
  Dreiecke, 170 uu) + `T_Base.png` (2048²) → Import `-ws2david` →
  `Content/Art/Invasion/Meshy/David/SM_David.uasset`, `T_Base.uasset`,
  `M_CharacterPBR.uasset`; sichtbar in `david/david_hero.png` und
  `david/david_hero_wide.png`.
- Geprüfte Shipping-EXE: `Dist/Release-1.1.42/Windows/WiesbadenSurvivors2.exe`
  aus `Build/release_all_1.1.42_local.log`.

## Prüfläufe gegen diesen Build

- Automationstests (Editor-Build aus demselben Quellstand):
  `Build/automation_full_1.1.42.log` → 124 Tests, **124 Success, 0 Fail**,
  `...Automation Test Queue Empty 124 tests performed.`, Exit 0. Darin
  `WS2.Movement.EnemyPassThrough` mit `Result={Success}`
  (`traces/movement_test.txt`).
- Proof-Läufe gegen die finale Shipping-EXE
  (`Build/proof_1142_final/`, Batch-Lanes aus `Build/run_batch14.log` →
  `BATCH14_DONE`; Titel 16:9 und Kamera nach Zeitüberschreitung im
  Parallel-Lauf einzeln mit frischem Profil und Exit 0 wiederholt):
  - „Was ist neu“ (`traces/whatsnew_proof.txt`): 1920×1080, 960×540 und
    800×450 jeweils `WHATSNEW PROOF DONE fails=0`; `closeInside=1 heading=1`;
    Auto-Schließen `closed=1 elapsed=19.9 solo=1 result=PASS`; Schließen per
    Klick auf **Schließen** und per Klick außerhalb; erneutes Öffnen bleibt
    offen bis zum Schließen.
  - Titel (`traces/title_proof.txt`): 16:9, 21:9 und Touch-Layout 1280×720
    jeweils `TITLE PROOF DONE fails=0`; Statuszeile `Version 1.1.42`.
  - Kamera (`traces/camera_proof.txt`): `mode=camera`, `mode=camera_persist`
    und `mode=camera_alley` jeweils `CAMERA PROOF DONE result=PASS fails=0`.
  - Spawn-Vorwarnung (`traces/telegraph_proof.txt`): Welle 1 `frames=4 of=4`
    (`serial=5`, `incoming=5`), Welle 9 Schlussblock `frames=2 of=2`
    (`serial=207`, `incoming=6`), Beschwörer `frames=4 of=4`.
  - Bosse (`traces/boss_proof.txt`): `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD (`traces/hud_proof.txt`): acht Aufnahmen in `hud/` (normal, catchup,
    boss, catchupboss × 16:9 und 21:9), alle `HUD PROOF DONE`; Exit 0.
  - **David** (`traces/david_proof.txt`): zwei Läufe mit `-ws2hero=david` auf
    1920×1080 (`warmerdamm`) und 2560×1080 (`kurpark`), Exit 0;
    `HERO VISUAL hero=david mesh=SM_David static=1 height=126.0 scale=0.741
    material=M_CharacterPBR`, `PLAYER JOIN ... hero=david`, `RUN START ...
    hero=David`; Aufnahmen `david/david_hero.png` und
    `david/david_hero_wide.png` zeigen David, HUD „David“, Fähigkeit
    „Power-Paket“ und Startwaffe „Dienstpistole“.

## Ordner

- `david/`: David in der Arena auf 16:9 (1920×1080) und 21:9 (2560×1080).
- `whatsnew/`: Dialog „Was ist neu“ in 1920×1080, 960×540 (Touch) und
  800×450 (Touch).
- `title/`: Titel, Optionen, Update-Suche, Steuerung und „Was ist neu“ in
  16:9, 21:9 (`21x9_`) und Touch 1280×720 (`mobile_`).
- `camera/`, `camera_persist/`, `camera_alley/`: Kamera, Persistenz,
  Wand/Gebäude und Gassen Kurpark/Innenstadt.
- `telegraph/`, `bosses/`, `hud/`: Regressionsnachweis aus diesem Quellstand.
- `traces/`: Trace-Auszüge der Proof-Läufe und des Bewegungstests.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.42.zip` | 479.186.998 | `30FF9CD82DFFCA5AA6BA6A283A6F7D541BC910A5F8C1A720AA975F9AC631AEED` |
| `WiesbadenSurvivors2-1.1.42-debug-symbols.zip` | 74.910.165 | `548F61CF4B23BC7F517CE66801600A861720166F81C3B96B13250ACAC9B6BB73` |
| `WiesbadenSurvivors2-1.1.42-engine-extras.zip` | 21.828.121 | `FF7D694826E4AE15E8EE9209E109D9DC3DE1AA988469E0511AFA2B18F7D9B4D0` |
| `WiesbadenSurvivors2-1.1.42.sha256` | 319 | `98C22FF5619FB1C7E3AC04DCD9D2CFCA7CC4B15A7A3FCB76F4C21C8F0BC09D5D` |
| `WiesbadenSurvivors2-1.1.42-Android-arm64.apk` | 322.943.387 | `1620F72306BC6958CCBB1E0C917573EC7ADCD26DB9AA116DDEE1961FE9515C2F` |

Am 17. Dezember 2026 über `Tools/release_all.py` veröffentlicht und mit
`--verify-only` bestätigt: `RELEASE_ALL_OK v1.1.42 published and verified
(7 assets)` und `RELEASE_ALL_OK verified published release v1.1.42`
(`Build/release_all_1.1.42_publish.log`,
`Build/release_all_1.1.42_verify.log`). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.42
