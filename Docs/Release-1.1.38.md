# Spawn-Vorwarnung, HUD und 3rd-Person-Kamera nachgebessert – 1.1.38 (Windows und Android)

Stand 17. Dezember 2026. 1.1.38 baut auf dem veröffentlichten 1.1.37 auf und
behebt die im laufenden Spiel gefundenen Punkte: normale Wellen zeigen ihre
Vorwarnfläche wieder als Wellen-Spawn, der Schlussblock bleibt dem Roster-Rest
vorbehalten; HUD-Zeilen und Boss-Leiste überlagern sich nicht mehr und lange
Zahlen passen in den Rahmen; die 3rd-Person-Kamera weicht Wänden, Häusern, dem
Arena-Rand und engen Gassen aus und bleibt über Neustarts erhalten; alle acht
Bosse sind texturiert und animiert. Version 1.1.38, Android-Versionscode 55.

## Änderungen

- **Spawn-Vorwarnung: normale Wellen und Schlussblock getrennt.**
  - `WS2::WaveCadence` hat die neuen Funktionen `RegularBeatsNeeded` und
    `PulseNeedsCatchUp`: Ein Puls wird einmal anhand seines eigenen Fensters
    klassifiziert (Beat-Größe, voller Vorwarn-Lead plus Mindestabstand). Passt
    er mit regulären Beats hinein, bleibt die ganze Welle auf dem regulären
    Rhythmus. Nur zu lange Pulse (der Schlussblock der Wellen 9–19) werden
    vollständig auf Catch-up-Beats mit größerem Schwung und kürzerem Lead
    umgestellt. Der Planungsframe allein gilt nicht mehr als verspäteter
    Eintritt.
  - `UWS2WaveDirector` nutzt diese Klassifizierung; `WS2WaveEntryTest` prüft
    die Wellen 1 und 9, leere Pulse und zu kurze Fenster.
  - Belegt im laufenden Spiel: Welle 1 zeigt „VORWARNUNG · 5 GEGNER · 0.5 s“
    bis „0.2 s“ mit vier Frames; Welle 9 zeigt „SCHLUSSBLOCK · 3 GEGNER ·
    0.2 s“ bis „0.1 s“ mit zwei Frames; der Beschwörer zeigt „VORWARNUNG ·
    1 GEGNER · 0.5 s“ bis „0.2 s“ mit vier Frames.
  - Der Telegraph-Proof (`-ws2telegraphproof`/`-ws2telegraphproofmove`) prüft
    die sichtbare Warnfläche gegen sichere Bildgrenzen und HUD und setzt den
    Spieler zu Beginn eines frischen Beats so, dass die Zielzone unterhalb der
    Bildmitte sichtbar ist.
- **HUD überlagert nicht mehr, lange Zahlen passen.**
  - `WS2Hud.cpp` legt Vorwarnung, Schlussblock und Boss-Leiste in eigene
    Slots und skaliert die Texte mit `SScaleBox` (`ScaleToFitX`,
    `DownOnly`), sodass sich die Zeilen bei gleichzeitigem Schlussblock und
    Boss nicht überlagern und auch sehr lange Zahlen im Rahmen bleiben.
  - Stress-Proof mit vier Zuständen (`normal`, `catchup`, `boss`,
    `catchupboss`) bei 1920×1080 und 2560×1080.
- **3rd-Person-Kamera weicht Geometrie aus.**
  - `AWS2ArenaCamera` erhält `SetArena` und `ConstrainThirdPerson`: Die Kamera
    wird aus Arenawand, Häusern und Blöcken herausgehalten, die Höhe angehoben
    (`Clipped.Z += (1-T)*140`) und die Blickrichtung auf die Brust des Spielers
    ausgerichtet (Pitch +8,42°, Yaw +2,81° × Reach).
  - Enge Gassen sind als eigene Fälle abgedeckt: Kurpark (Gasse 244) und
    Innenstadt (Gasse 120, Modus `camera_alley`). Kamera-Modus-Umschaltung
    (Taste V / Optionen), Persistenz und Neustart sind in
    `camera_persist` geprüft.
  - `WS2PlayerController` setzt die Arena beim Kamera-Aufbau und nach einem
    Arena-Wechsel.
- **Bosse: Textur, Glut und Animation belegt.**
  - Alle acht Bosse erscheinen im Proof mit `idle_a`, `idle_b` und `charge`:
    Kurhaus und Marktturm `style=authored paintedCustom=1`, die sechs übrigen
    `style=textured`. Die Ladephase zeigt Glut und Angriffsstrahlen.
  - Der Proof-Pfad (`-ws2bossrenderproof`) schreibt Stil, Windup, Ladung,
    Skalierung und Position pro Boss mit.
- **Proof- und Testwerkzeuge.**
  - Neue Quelldateien `WS2ReleaseProof.cpp` und `WS2ReleaseUiProof.cpp` für die
    Kamera-, Titel-, Boss- und UI-Proof-Modi; `WS2WeaponEffects.cpp` enthält
    den Telegraph-Proof.
- **Android-Build mit Clang-Warnungen als Fehler.**
  - Drei Schleifen mit nur einem Durchlauf wurden auf direkte Prüfungen
    umgestellt (`WS2PlayerController.cpp`, `WS2ReleaseUiProof.cpp`,
    `WS2ArenaCamera.cpp`), damit der Android-Clang-Build
    (`-Werror,-Wunreachable-code-loop-increment`) sauber durchläuft.
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.38`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.38` mit neuer Zusammenfassung.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.38`,
    `StoreVersion=55`.
  - `WS2WhatsNew.cpp`: Eintrag 1.1.38 für den „Was ist neu“-Dialog.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`
  (`Build/release_all_1.1.38_local.log`): Shipping, Editor und BuildCookRun
  Exit 0; Windows-Paket und Android-Paket (`Android package verified`,
  `C:/WS2-Android-1.1.38/android-package.json`) erstellt; Update-Simulation
  1.1.37 → 1.1.38 bestanden (Windows-ZIP 579.359.870 Bytes, 30 Einträge,
  Paar-Feed bietet die Android-APK an, Neustart ohne neue Anfragen,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.38 (not published)`).
- Automationstests: die vollen 124 Tests liefen gegen den finalen Editor-Build
  mit **124 Success / 0 Fail**, `...Automation Test Queue Empty 124 tests
  performed.`, Exit 0 (`Build/automation_full_1.1.38.log`).
- Proof-Lauf gegen die finale Shipping-EXE (`Build/run_batch10.sh`,
  `Build/proof_1138_final/`, `BATCH10_DONE`, Exit 0):
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`; alle Zustände `insideBounds=1`,
    `overlapsBlock=0`, `floorClear=1`, `playerOnScreen=1`, Gassen und
    Kollisionen `constrainedSafe=1`.
  - Telegraph: Welle 1 `frames=4 of=4`, Welle 9 Schlussblock `frames=2 of=2`,
    Beschwörer `frames=4 of=4`.
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24` (24 PNG, 8 × idle_a/idle_b/
    charge).
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle `HUD PROOF DONE`.
  - Titel: 16:9 und 21:9 mit je sieben Aufnahmen, `TITLE PROOF DONE fails=0`.
- Evidence-Sammlung `Docs/Release/v1.1.38/evidence/` mit 69 Aufnahmen und
  Trace-Auszügen aus genau diesem finalen Lauf, Index in
  `Docs/Release/v1.1.38/evidence/INDEX.md`.
- Python-Gates: `package_windows_release.py --verify` (alle vier Pakete PASS),
  `--check-docs` (`DOC_ARTIFACTS_OK`, 4 Dist-Artefakte),
  `--check-reproducible` (`REPRODUCIBLE_OK`), `check_character_evidence.py`,
  `check_progression.py` (`Report: Build/progression-check.md`),
  `check_lobby_ui.py` (`LOBBY_UI_CHECK_OK checks=40`),
  `check_doves_and_darts.py` (`RESULT PASS`), `git diff --check`;
  `check_release_workflow.py` mit `GITHUB_TOKEN` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK` inklusive Android-Gate
  (`ANDROID_ARTIFACT_OK 1.1.38 arm64-v8a 320434343
  6EF496F784B8313E27E1CA9EB73238F0CF068D106C42819D18CDF16C907E6F8E`).

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.38.zip` | 476.891.686 | `4779CEEB63F3678EBD5B0ADA0DEB3271DFF2A361FDF7156907230ACA98FFA65F` |
| `WiesbadenSurvivors2-1.1.38-debug-symbols.zip` | 75.581.648 | `44F48C5A105247C49A6978A33D58D8323DEA428B47238ECC0B19131771207A06` |
| `WiesbadenSurvivors2-1.1.38-engine-extras.zip` | 21.828.121 | `3425FC5F0186E1669777DB8963538BE25D1E3FC3EAC833CD7C8AC56044C2CBDF` |
| `WiesbadenSurvivors2-1.1.38.sha256` | 319 | `4A267E070D4E9C68077625C7F9072A561DF64CA525C8BA7CD75B92CFA06C434C` |
| `WiesbadenSurvivors2-1.1.38-Android-arm64.apk` | 320.434.343 | `6EF496F784B8313E27E1CA9EB73238F0CF068D106C42819D18CDF16C907E6F8E` |

Android: Versionscode 55, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Die APK wurde nach `C:/WS2-Android-1.1.38` gebaut und nach
`Dist/Android-1.1.38` gespiegelt (D: hatte zu wenig freien Platz für Cache und
Ausgabe). Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.38-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.38-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.38 published and verified (7 assets)`
  (`Build/release_all_1.1.38_publish.log`, Exit 0); `--verify-only` →
  `RELEASE_ALL_OK verified published release v1.1.38`
  (`Build/release_all_1.1.38_verify.log`, Exit 0).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.38
- Sieben Assets über die GitHub-API geprüft: Größe und SHA-256 stimmen mit den
  lokalen Dateien überein (Windows-ZIP 476.891.686 Bytes, Android-APK
  320.434.343 Bytes, Debug-Symbole, Engine-Extras, beide Sidecars,
  `SHA256SUMS.txt`). Das Release ist öffentlich (nicht mehr Draft) und wurde am
  17. Dezember 2026 veröffentlicht.

## Bekannte Grenzen

- **Kein Android-Gerätetest für 1.1.38.** Geprüft wurden Windows-Editor,
  Automationstests, Windows-Build, Proof-Lauf und Update-Simulation, nicht auf
  einem Handy.
- **Kein neuer menschlicher Playtest.** Die Abnahme stützt sich auf
  Automationstests, Proof-Aufnahmen und Python-Gates.
- **GitHub-Workflow nicht ausgeführt.** `windows-release.yml` bleibt auf dem
  selbst gehosteten `unreal-5.8`-Runner stehen; gebaut und veröffentlicht wurde
  lokal mit UE 5.9 über `Tools/release_all.py`.
