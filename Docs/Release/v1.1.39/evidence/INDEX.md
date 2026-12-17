# Evidence v1.1.39 – finaler Release-Build

Stand 17. Dezember 2026. Alle Aufnahmen und Trace-Auszüge in diesem Ordner
stammen aus dem finalen Build vom 17. Dezember 2026
(`Build/release_all_1.1.39_local.log`, `RELEASE_BUILD_OK steps=3 attempts=3
waited=0s`, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.39 (not
published)`). Kein Bild und kein Trace stammt aus einem älteren Build.

## Build-Stempel und Version

- Projektversion: `Config/DefaultGame.ini` → `ProjectVersion=1.1.39`,
  `[WS2.ReleaseNotes] Tag=v1.1.39`.
- Android: `Config/Android/AndroidEngine.ini` → `VersionDisplayName=1.1.39`,
  `StoreVersion=56`; APK-Receipt `Dist/Android-1.1.39/android-package.json`
  meldet `version=1.1.39`, `version_code=56`, Paket
  `de.wiesbadensurvivors.ws2`, `arm64-v8a`, minSdk 26, targetSdk 36.
- „Was ist neu“-Dialog: Eintrag 1.1.39 in
  `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
  (`whatsnew/whatsnew_960x540.png`, `whatsnew/whatsnew_800x450.png`,
  `whatsnew/whatsnew_1920x1080.png`, `title/title_whatsnew.png`,
  `title/21x9_title_whatsnew.png`, `title/mobile_title_whatsnew.png`).
  Titelbildschirm zeigt `Version 1.1.39` (`title/title_main.png`).
- Geprüfte Shipping-EXE: `Dist/Release-1.1.39/Windows/WiesbadenSurvivors2.exe`
  aus dem Build-Lauf `Build/release_all_1.1.39_local.log`.

## Prüfläufe gegen diesen Build

- Automationstests (Editor-Build aus demselben Quellstand):
  `Build/automation_full_1.1.39.log` → 124 Tests, **124 Success, 0 Fail**,
  `...Automation Test Queue Empty 124 tests performed.`, Exit 0
  (`Build/automation_full_1.1.39_exit.txt`).
- Proof-Läufe gegen die finale Shipping-EXE (`Build/run_batch11.sh`,
  `Build/run_batch11.log` → `BATCH11_DONE`; Rohdaten unter
  `Build/proof_1139_final/`):
  - „Was ist neu“ (`traces/whatsnew_proof.txt`): 960×540, 800×450 und
    1920×1080 jeweils `WHATSNEW PROOF DONE fails=0`; `closeInside=1
    heading=1`; Auto-Schließen `closed=1 elapsed=19.8/19.9/19.8 solo=1
    result=PASS`; Schließen per Klick auf **Schließen** (im Viewport,
    `inside=1 down=1 up=1`) und per Klick außerhalb (24,24); erneutes Öffnen
    bleibt offen bis zum Schließen.
  - Titel (`traces/title_proof.txt`): 16:9, 21:9 und Touch-Layout 1280×720
    jeweils `TITLE PROOF DONE fails=0`; Klick auf **Schließen** jeweils
    `inside=1 down=1 up=1`.
  - Kamera (`traces/camera_proof.txt`): `mode=camera`, `mode=camera_persist`
    und `mode=camera_alley` jeweils `CAMERA PROOF DONE result=PASS fails=0`.
  - Spawn-Vorwarnung (`traces/telegraph_proof.txt`): Welle 1 `frames=4 of=4`,
    Welle 9 Schlussblock `frames=2 of=2`, Beschwörer `frames=4 of=4`.
  - Bosse (`traces/boss_proof.txt`): `BOSS PROOF DONE bosses=8 frames=24`;
    24 Aufnahmen in `bosses/`.
  - HUD (`traces/hud_proof.txt`): acht Aufnahmen in `hud/` (normal, catchup,
    boss, catchupboss × 16:9 und 21:9), alle `HUD PROOF DONE`; Exit 0.

## Ordner

- `whatsnew/`: Dialog „Was ist neu“ in 960×540 (Touch), 800×450 (Touch) und
  1920×1080.
- `title/`: Titel, Optionen, Update-Suche, Steuerung und „Was ist neu“ in
  16:9, 21:9 (`21x9_`) und Touch 1280×720 (`mobile_`).
- `camera/`: Kamera, Persistenz, Wand/Gebäude und Gassen Kurpark/Innenstadt.
- `telegraph/`, `bosses/`, `hud/`: Regressionsnachweis aus diesem Build.
- `traces/`: Trace-Auszüge der Proof-Läufe.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.39.zip` | 476.892.566 | `F3142F7741B173FC26A266759AC4EF568215E4A3B3B6159458A2C1A7FA90C0F1` |
| `WiesbadenSurvivors2-1.1.39-debug-symbols.zip` | 74.882.116 | `4152267467B45D237D87E30F4B8EA3D325ED0684B4DB556A775FE0617A5D1C07` |
| `WiesbadenSurvivors2-1.1.39-engine-extras.zip` | 21.828.121 | `4E7F1F574AD6102EF6605A16EAC37AB9F9455BC3CDE97405CD617505352962BC` |
| `WiesbadenSurvivors2-1.1.39.sha256` | 319 | `CCF3FBC83D08432B186D866A735414E61FF2610AB8E8D5216AECDBBDB7A92356` |
| `WiesbadenSurvivors2-1.1.39-Android-arm64.apk` | 320.440.243 | `C08FCD38B153D99526B5D2212806DF1C161F76EC8723CABF7DBBA6E2956C76E3` |
