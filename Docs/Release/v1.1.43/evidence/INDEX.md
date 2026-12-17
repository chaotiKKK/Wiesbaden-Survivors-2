# Evidence v1.1.43 – finaler Release-Build

Stand 17. Dezember 2026. Alle Aufnahmen und Trace-Auszüge in diesem Ordner
stammen aus dem finalen Quellstand für 1.1.43 vom 17. Dezember 2026
(`Build/release_all_1.1.43_local.log`, `PASS shipping`, `PASS editor`,
`PASS buildcookrun`, `PASS Android BuildCookRun`, Update-Simulation 1.1.42 →
1.1.43 bestanden, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.43 (not
published)`). Kein Bild und kein Trace stammt aus einem älteren Quellstand.

## Build-Stempel und Version

- Projektversion: `Config/DefaultGame.ini` → `ProjectVersion=1.1.43`,
  `[WS2.ReleaseNotes] Tag=v1.1.43`.
- Android: `Config/Android/AndroidEngine.ini` → `VersionDisplayName=1.1.43`,
  `StoreVersion=60`; APK-Receipt `Dist/Android-1.1.43/android-package.json`
  meldet `version=1.1.43`, `version_code=60`, Paket
  `de.wiesbadensurvivors.ws2`, `arm64-v8a`, minSdk 26, targetSdk 36.
- „Was ist neu“-Dialog: Eintrag 1.1.43 in
  `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
  (`whatsnew/whatsnew_960x540.png`, `whatsnew/whatsnew_800x450.png`,
  `whatsnew/whatsnew_1920x1080.png`, `title/title_whatsnew.png`,
  `title/21x9_title_whatsnew.png`, `title/mobile_title_whatsnew.png`).
- Geprüfte Shipping-EXE: `Dist/Release-1.1.43/Windows/WiesbadenSurvivors2.exe`
  aus `Build/release_all_1.1.43_local.log`.

## Prüfläufe gegen diesen Build

- Automationstests (Editor-Build aus demselben Quellstand):
  `Build/automation_full_1.1.43.log` → 124 Tests, **124 Success, 0 Fail**,
  `...Automation Test Queue Empty 124 tests performed.`, Exit 0; Auszug in
  `traces/automation_tests.txt`.
- Proof-Läufe gegen die finale Shipping-EXE
  (`Build/proof_1143_final/`, Batch-Lanes aus `Build/run_batch15.log` →
  `BATCH15_DONE`; Titel 16:9, Kamera und Bosse nach Zeitüberschreitung im
  Parallel-Lauf einzeln mit frischem Profil und Exit 0 wiederholt, Touch-Titel
  einzeln nachgeholt):
  - „Was ist neu“ (`traces/whatsnew_proof.txt`): 1920×1080, 960×540 und
    800×450 jeweils `WHATSNEW PROOF DONE fails=0`; `closeInside=1 heading=1`;
    Auto-Schließen `closed=1 elapsed=19.9 solo=1 result=PASS`.
  - Titel (`traces/title_proof.txt`): 16:9, 21:9 und Touch-Layout 1280×720
    jeweils `TITLE PROOF DONE fails=0`; Statuszeile `Version 1.1.43` in
    1920×1080, 2560×1080 und 1280×720.
  - Kamera (`traces/camera_proof.txt`): `mode=camera`, `mode=camera_persist`
    und `mode=camera_alley` jeweils `CAMERA PROOF DONE result=PASS fails=0`.
  - Spawn-Vorwarnung (`traces/telegraph_proof.txt`): Welle 1 `frames=4 of=4`
    (`serial=5`, `incoming=5`), Welle 9 Schlussblock `frames=2 of=2`
    (`serial=191`, `incoming=6`), Beschwörer `frames=4 of=4` (`incoming=1`).
  - Bosse (`traces/boss_proof.txt`): `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD (`traces/hud_proof.txt`): acht Aufnahmen in `hud/` (normal, catchup,
    boss, catchupboss × 16:9 und 21:9), alle `HUD PROOF DONE`; Exit 0.
  - **David** (`traces/david_proof.txt`): zwei Läufe mit `-ws2hero=david` auf
    1920×1080 (`warmerdamm`) und 2560×1080 (`kurpark`), Exit 0;
    `HERO VISUAL hero=david mesh=SM_David static=1 height=126.0 scale=0.741
    material=M_CharacterPBR`, `RUN START ... hero=David`; Aufnahmen
    `david/david_hero.png` und `david/david_hero_wide.png` zeigen David, HUD
    „David“, Fähigkeit „Power-Paket“, den dunkleren Boden und die nähere
    Kamera.
  - **Giftblick und Status** (`traces/giftblick_proof.txt`): 45 Waffen
    nacheinander gefeuert, 45 `WEAPON PROJECTILE PROOF SHOT`-Aufnahmen in
    `Build/proof_1143_final/giftblick/`; `giftblick/giftblick_beam.png`
    (`proj_giftblick.png`) zeigt den hellen Gelb-Limetten-Doppelstrahl mit
    Augenfunkeln, heller Mitte und den grünen Gift-Ring samt Bläschen am Ziel;
    `giftblick/status_brand_betaubung_frost.png` (`proj_frost.png`) zeigt
    Brand- und Betäubungsring am Gegner. Alle fünf Statusarten nutzen denselben
    Renderpfad (`EnsureEnemyStatusMeshes`/`DrawEnemyStatus`).
- Python-Gates: `package_windows_release.py --version 1.1.43 --verify`,
  `--check-docs` (`DOC_ARTIFACTS_OK`), `--check-reproducible`
  (`REPRODUCIBLE_OK`), `check_android_release.py --version 1.1.43`
  (`ANDROID_ARTIFACT_OK`), `git diff --check`; `check_release_workflow.py` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK`.

## Ordner

- `giftblick/`: Giftblick-Doppelstrahl mit Gift-Ring und Bläschen sowie
  Brand-/Betäubungsring am Gegner aus dem finalen 1.1.43-Build.
- `david/`: David in der Arena auf 16:9 (1920×1080) und 21:9 (2560×1080),
  zeigt dunkleren Boden und nähere Kamera.
- `whatsnew/`: Dialog „Was ist neu“ in 1920×1080, 960×540 (Touch) und
  800×450 (Touch).
- `title/`: Titel, Optionen, Update-Suche, Steuerung und „Was ist neu“ in
  16:9, 21:9 (`21x9_`) und Touch 1280×720 (`mobile_`).
- `camera/`, `camera_persist/`, `camera_alley/`: Kamera, Persistenz,
  Wand/Gebäude und Gassen Kurpark/Innenstadt.
- `telegraph/`, `bosses/`, `hud/`: Regressionsnachweis aus diesem Quellstand.
- `traces/`: Trace-Auszüge der Proof-Läufe und der Automationstests.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.43.zip` | 479.187.535 | `57C1C41C7FB5285FAFED390A76F5FABF51B1959F14A140D7935924B41A391619` |
| `WiesbadenSurvivors2-1.1.43-debug-symbols.zip` | 75.429.134 | `DAFF5C3CBEE4488F847E920DE1186B9B5C7009D5B2A68376896E1205E451699D` |
| `WiesbadenSurvivors2-1.1.43-engine-extras.zip` | 21.828.121 | `706867A03037E1D3C5C8215774A049EC04BE91C95D85B932D92D7C1F12C5B2CB` |
| `WiesbadenSurvivors2-1.1.43.sha256` | 319 | `80CA94302FD11F194089033319C1E27D349F31ECFAEB97B172CFA521D0A5F788` |
| `WiesbadenSurvivors2-1.1.43-Android-arm64.apk` | 322.948.091 | `41BFF1C69BDD5FBD95375BE8134F5025C35C159A7298FA773FFFF42BF4C1F83B` |

Die Android-ARM64-APK hat den Versionscode 60, das Paket
`de.wiesbadensurvivors.ws2`, minSdk 26 und targetSdk 36. Sie wurde gebaut,
signiert und verifiziert, aber nicht auf einem Gerät gestartet (`adb devices`
meldete kein Gerät).

## Veröffentlichung

- Am 17. Dezember 2026 über `Tools/release_all.py` veröffentlicht und mit
  `--verify-only` bestätigt: sieben Assets mit Größe und SHA-256 über die
  GitHub-API geprüft (`RELEASE_ALL_OK verified published release v1.1.43`).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.43
