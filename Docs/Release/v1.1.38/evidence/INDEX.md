# Evidence v1.1.38 – finaler Release-Build

Stand 17. Dezember 2026. Alle Aufnahmen und Trace-Auszüge in diesem Ordner
stammen aus dem finalen Build vom 17. Dezember 2026
(`Build/release_all_1.1.38_local.log`, `RELEASE_BUILD_OK steps=3 attempts=3
waited=0s`, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.38 (not
published)`). Kein Bild und kein Trace stammt aus einem älteren Build.

## Build-Stempel und Version

- Projektversion: `Config/DefaultGame.ini` → `ProjectVersion=1.1.38`,
  `[WS2.ReleaseNotes] Tag=v1.1.38`.
- Android: `Config/Android/AndroidEngine.ini` → `VersionDisplayName=1.1.38`,
  `StoreVersion=55`; APK-Receipt `Dist/Android-1.1.38/android-package.json`
  meldet `version=1.1.38`, `version_code=55`, Paket
  `de.wiesbadensurvivors.ws2`, `arm64-v8a`, minSdk 26, targetSdk 36.
- „Was ist neu“-Dialog: Eintrag 1.1.38 in
  `Source/WS2Gameplay/Private/WS2WhatsNew.cpp` (`title/title_whatsnew.png`,
  `title/21x9_title_whatsnew.png`). Titelbildschirm zeigt `Version 1.1.38`
  (`title/title_main.png`, `title/21x9_title_main.png`).
- Geprüfte Shipping-EXE: `Dist/Release-1.1.38/Windows/WiesbadenSurvivors2.exe`
  aus dem Build-Lauf `Build/release_all_1.1.38_local.log`.

## Prüfläufe gegen diesen Build

- Automationstests (Editor-Build aus demselben Quellstand):
  `Build/automation_full_1.1.38.log` → 124 Tests, **124 Success, 0 Fail**,
  `...Automation Test Queue Empty 124 tests performed.`, Exit 0
  (`Build/automation_full_1.1.38_exit.txt`).
- Proof-Lauf gegen die finale Shipping-EXE (`Build/run_batch10.sh`,
  `Build/run_batch10.log` → `BATCH10_DONE`, `BATCH_EXIT=0`; Rohdaten unter
  `Build/proof_1138_final/`):
  - Kamera (`camera_proof.txt`): `mode=camera`, `mode=camera_persist` und
    `mode=camera_alley` jeweils `CAMERA PROOF DONE result=PASS fails=0`; alle
    Zustände `insideBounds=1 overlapsBlock=0`, `overlapsBlock=0`,
    `floorClear=1`; Wand-, Gebäude- und Gassenfall (Kurpark gap 244,
    Innenstadt gap 120) mit `constrainedSafe=1`.
  - Spawn-Vorwarnung (`telegraph_proof.txt`): Welle 1 `frames=4 of=4`
    (VORWARNUNG · 5 GEGNER · 0.5 s → 0.2 s), Welle 9 Schlussblock
    `frames=2 of=2` (SCHLUSSBLOCK · 3 GEGNER · 0.2 s → 0.1 s), Beschwörer
    `frames=4 of=4` (VORWARNUNG · 1 GEGNER · 0.5 s → 0.2 s).
  - Bosse (`boss_proof.txt`): `BOSS PROOF DONE bosses=8 frames=24`; alle acht
    Bosse mit `idle_a`, `idle_b` und `charge`; Kurhaus und Marktturm
    `style=authored paintedCustom=1`, die sechs übrigen `style=textured`.
  - HUD: acht Aufnahmen (normal, catchup, boss, catchupboss × 16:9 und 21:9),
    alle mit `HUD PROOF DONE` und Exit 0; Vorwarnung, Schlussblock und
    Boss-Leiste überlagern sich nicht, lange Zahlen passen in den Rahmen.
  - Titel: 16:9 und 21:9 mit je sieben Aufnahmen, `TITLE PROOF DONE fails=0`
    (Optionen mit Kamera-Schalter AN/AUS, Update-Suche, Steuerung, Was ist neu).

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.38.zip` | 476.891.686 | `4779CEEB63F3678EBD5B0ADA0DEB3271DFF2A361FDF7156907230ACA98FFA65F` |
| `WiesbadenSurvivors2-1.1.38-debug-symbols.zip` | 75.581.648 | `44F48C5A105247C49A6978A33D58D8323DEA428B47238ECC0B19131771207A06` |
| `WiesbadenSurvivors2-1.1.38-engine-extras.zip` | 21.828.121 | `3425FC5F0186E1669777DB8963538BE25D1E3FC3EAC833CD7C8AC56044C2CBDF` |
| `WiesbadenSurvivors2-1.1.38.sha256` | 319 | `4A267E070D4E9C68077625C7F9072A561DF64CA525C8BA7CD75B92CFA06C434C` |
| `WiesbadenSurvivors2-1.1.38-Android-arm64.apk` | 320.434.343 | `6EF496F784B8313E27E1CA9EB73238F0CF068D106C42819D18CDF16C907E6F8E` |

Android: Versionscode 55, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36; gebaut mit `Tools/package_android.py` nach
`C:/WS2-Android-1.1.38` und gespiegelt nach `Dist/Android-1.1.38`
(`Android package verified`).

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.38 published and verified (7 assets)`
  (`Build/release_all_1.1.38_publish.log`, Exit 0); `--verify-only` →
  `RELEASE_ALL_OK verified published release v1.1.38`
  (`Build/release_all_1.1.38_verify.log`, Exit 0).
- Release: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.38

## Dateien

### `camera/` (9)

- `cam_key_on.png`, `cam_options_on.png`, `cam_options_off.png` –
  Kamera-Umschaltung per Taste und Optionen inkl. Option „3RD PERSON · AN/AUS“.
- `cam_follow.png` – Verfolgungskamera mit Abstand und Spieler im Bild.
- `cam_collision_wall.png`, `cam_collision_building.png` – Kamera weicht
  Arenawand und Gebäude aus.
- `cam_collision_alley_kurpark.png` (Kurpark, 244 cm Gasse) und
  `cam_collision_alley_innenstadt.png` (Innenstadt, 120 cm Gasse) – Kamera
  bleibt in engen Gassen außerhalb der Geometrie.
- `cam_persist_boot.png` – 3rd-Person-Einstellung bleibt nach Neustart aktiv.

### `telegraph/` (10)

- `wave_1_telegraph_0..3.png` – normale Wellen-Vorwarnung mit wachsender
  Warnfläche und HUD-Zeile.
- `wave_9_catchup_0..1.png` – Schlussblock-Vorwarnung mit größerer Fläche und
  HUD-Zeile „SCHLUSSBLOCK · 3 GEGNER“.
- `summoner_beschwoerer_0..3.png` – Beschwörer-Vorwarnung einer Crowd-Quelle.

### `bosses/` (24)

Je Boss (`bergbahn`, `kochbrunnen`, `kurhaus`, `marktturm`, `nerobahn`,
`rogueki`, `sirenkollektiv`, `thermalquelle`) drei Aufnahmen: `idle_a`,
`idle_b` (Atembewegung/Animation) und `charge` (Ladephase mit Glut und
Angriffsstrahlen).

### `hud/` (8)

`normal_16x9`, `catchup_16x9`, `boss_16x9`, `catchupboss_16x9` sowie die
entsprechenden 21:9-Fassungen. Stresswerte mit langen Zahlen und gleichzeitiger
Vorwarnung + Boss-Leiste.

### `title/` (14)

16:9 (`title_*.png`) und 21:9 (`21x9_title_*.png`): Hauptmenü, Steuerung,
Optionen, Optionen mit Kamera AN, Update-Suche, Update-Ergebnis und
„Was ist neu zu 1.1.38“.

### `traces/` (4)

- `camera_proof.txt` (41 Zeilen) – Kamera-, Persistenz- und Gassenlauf.
- `telegraph_proof.txt` (15 Zeilen) – Welle 1, Welle 9 Schlussblock,
  Beschwörer.
- `boss_proof.txt` (34 Zeilen) – acht Bosse, 24 Frames.
- `title_proof.txt` (8 Zeilen) – Titelprüfung 16:9 und 21:9, `fails=0`.
