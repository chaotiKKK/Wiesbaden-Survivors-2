# Vorab-Spawnhinweise, Boss-Texturen, Kamera-Option und Update-Suche – 1.1.37 (Windows und Android)

Stand 17. Dezember 2026. 1.1.37 baut auf dem veröffentlichten 1.1.36 auf.
Es behebt vier gemeldete Punkte: Gegner-Spawns kündigen sich jetzt vorher an,
ungenau angezeigte Infos sind korrigiert, Bosse haben Texturen und Animationen,
die 3rd-Person-Kamera ist wählbar und das Titelmenü hat wieder „Nach Update
suchen“. Version 1.1.37, Android-Versionscode 54.

## Änderungen

- **Vorab-Spawnhinweise (Brotato-Stil).**
  - `WS2SpawnTelegraphVisual` (`Source/WS2Core/Public/WS2RunState.h`) führt
    jetzt die gemeinsamen Zeiten `WaveBeatLeadSeconds = 0.64`,
    `CatchUpLeadSeconds = 0.24`, `CrowdLeadSeconds = 0.64`,
    `TelegraphPreWindowSeconds = 0.04`, `TelegraphPostWindowSeconds = 0.09`
    sowie `CoreStartFraction = 0.16`, `CoreEndFraction = 0.86`.
  - `UWS2WaveDirector::TickSpawnBeat` und
    `AWS2Crowd::QueueTelegraphedSpawn` lesen diese Werte; die Anzeige und der
    Spawn-Zeitpunkt können nicht mehr auseinanderlaufen.
  - `AWS2Crowd::RenderSpawnTelegraphs` zeichnet eine sechste Schicht
    (`SpawnTelegraphLayerSpawnCore`): ein heller Kern im Schraffur-Feld, der
    mit `CoreRadius` über die Vorwarnzeit bis zum Spawn füllt. Er liegt
    zwischen Basis und Streifen, damit die Strich-Schraffur sichtbar bleibt.
  - `AWS2GameState::BuildHudState` wertet die laufenden replizierten
    Telegraphen-Zeilen (`SpawnTelegraphs`, `CrowdSpawnTelegraphs`) gegen
    `GetServerWorldTimeSeconds()` aus und füllt `IncomingSpawns`,
    `bIncomingSpawnsCatchUp` und `NextSpawnSeconds`.
  - Die HUD-Karte oben mittig zeigt unter dem Wellentimer
    `SpawnWarningText()` aus `WS2SpawnTelegraphVisual::FormatSpawnWarning`:
    „VORWARNUNG · N GEGNER · X.Y s“ bzw. „SCHLUSSBLOCK · N GEGNER · X.Y s“.
    Wellen-, Schlussblock-, Beschwörer- und Boss-Add-Hinweise laufen über
    dieselbe Anzeige wie die Bodenfläche.
- **Ungenau angezeigte Infos korrigiert.**
  - `CatchUpTimerLabel()` heißt „SCHLUSSBLOCK · LETZTE GEGNER“ statt
    „SCHLUSSBLOCK · NAHKAMPF“ (der Schlussblock ist das Rest-Roster, nicht nur
    Nahkampf).
  - `SWS2Hud::EnemyText` zeigt `Alive / max Peak` als „%d / max %d“ statt des
    missverständlichen „%d/%d max“.
  - Die FPS-Zeile ist mit „FPS Ø“ beschriftet, weil sie den Lauf-Mittelwert
    zeigt.
  - Der veraltete Kommentar „No ground hint for regular arrivals“ in
    `WS2WaveDirector.cpp` ist durch die tatsächliche Beschreibung ersetzt.
- **Bosse mit Texturen.**
  - `Art/scripts/gen_boss_textures.py` erzeugt aus `Content/Data/bosses.json`
    und `Art/Export/Bosses/boss_manifest.json` je Boss ein Texturpaar
    `T_Boss_<Name>_Base.png` und `T_Boss_<Name>_Glow.png` (512×512, Motiv nach
    Boss-Form: Ziegel, Schuppen, Hex, Prisma, Zahnrad, Welle, Stern, Kreuz)
    und schreibt `Art/Export/Bosses/boss_texture_manifest.json` mit Größen und
    SHA-256.
  - `Tools/import_boss_textures.py` importiert 16 Texturen nach
    `/Game/Art/Bosses/Textures` und baut `/Game/Art/Bosses/M_WS2BossSurface`
    (DefaultLit, `used_with_instanced_static_meshes`): `BaseTex` × `Tint` als
    Basisfarbe, `GlowTex` × `GlowStrength` × (Time-Puls + `Charge`) als
    Emission, dazu Roughness/Specular/Metallic. Der Import wurde mit
    `-AllowCommandletRendering` ohne `-nullrhi` ausgeführt.
  - `AWS2Crowd::EnsureBossMesh` weist den sechs nicht bemalten Bossen ein
    dynamisches Material mit Boss-Texturen und Boss-Farbe zu
    (`BossSurfaceMIDs`); Kurhaus und Marktturm behalten ihre bemalten
    Innenstadt-Meshes. Fehlt das Material oder eine Textur, greift unverändert
    der alte Pfad (Thermal-Palette bzw. `M_WS2Color`).
- **Bosse mit Animationen.**
  - In `AWS2Crowd::RenderEnemy` erhalten alle Bosse (`bBoss`) eine Idle- und
    Ladephase: Atembewegung (±5,5 cm, 1,9 rad/s), Skalierungspuls (±3 %),
    Rollen (±2,2° mit Stomp-Anteil) und beim Angriffs-Windup Zurücklehnen
    (−9° Pitch), +3,5 % Skalierung und Absenkung. `GetBossWindup` wird jetzt
    für jeden Boss gelesen, nicht nur für die bemalten Stadtbosse.
  - Der Ladefortschritt wird bei texturierten Bossen als `Charge` an das
    Material geschrieben und verstärkt dort die Glut; die bemalten Stadtbosse
    nutzen weiter ihren Per-Instance-Custom-Data-Weg.
- **3rd-Person-Kamera wählbar.**
  - `WS2Settings` persistiert `ThirdPersonCamera` unter `[WS2.Interface]`
    (`bool ThirdPersonCamera()`, `SetThirdPersonCamera(bool)`), `ResetAll`
    setzt sie zurück.
  - `ShowOptionsMenu` hat in „BILD UND BEWEGUNG“ den Schalter
    „Kamera · 3RD PERSON · AN/AUS“; er setzt die Einstellung und wendet sie
    sofort auf `LocalCamera` bzw. den ViewTarget an.
  - `ToggleCameraMode` (Taste V / Binding `CameraToggle`) schreibt die
    Einstellung mit; Host- und Client-Kamera setzen sie beim Aufbau/Zielwechsel.
  - Die Tastenbelegung listet jetzt bis `EBinding::CameraToggle` (vorher bis
    `Pause`), ebenso die Steuerungsseite `MakeControls`. Die Kandidatenliste im
    Mapping-Dialog umfasst `CameraToggle` ebenfalls.
- **Nach Update suchen.**
  - `WS2TitleMenu::FTitleActions` hat `OnCheckUpdates`; `MakeTitle` ergänzt die
    Schaltfläche „Nach Update suchen“ (Button-Name `CheckUpdates` in der
    Button-Map) zwischen „Was ist neu“/„Beenden“ und der Statuszeile.
  - `ShowTitleMenu` verdrahtet sie auf `WS2CheckForUpdates`; dessen Status
    liest die bestehende `UpdateCheckStatus`-Zeile. Die Schaltfläche ist nur
    aktiv, wenn der Update-Dienst verfügbar ist.
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.37`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.37` mit neuer Zusammenfassung.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.37`,
    `StoreVersion=54`.
  - `WS2WhatsNew.cpp`: Eintrag 1.1.37 für den „Was ist neu“-Dialog.

## Prüfstatus

- Editor-Build: `Result: Succeeded`.
- Automationstests: die vollen 124 Tests liefen mit 124 Success / 0 Fail; der
  Lauf auf dem endgültigen Stand liegt als `Build/automation_full_1.1.37.log`
  bei. Neu geprüft in `WS2.HUD.CatchUpTelegraph.Feedback` und
  `WS2.HUD.WaveClock.Modes`: gemeinsame Vorwarnzeiten (0,64 / 0,24 / 0,64 s),
  Wachstum des Kerns, exakte HUD-Zeilen („VORWARNUNG · 3 GEGNER · 0.4 s“,
  „SCHLUSSBLOCK · 6 GEGNER · 0.2 s“), leerer Text ohne Spawns, neuer
  Schlussblock-Name und `IncomingSpawns = 0` zu Laufbeginn.
- Boss-Texturen: `python Art/scripts/gen_boss_textures.py` (16 PNG),
  Unreal-Import `[import_boss_textures] BOSS TEXTURE IMPORT OK textures=16
  material=/Game/Art/Bosses/M_WS2BossSurface` (`Build/boss_texture_import.log`),
  neue Assets `Content/Art/Bosses/M_WS2BossSurface.uasset` und
  `Content/Art/Bosses/Textures/T_Boss_*.uasset` (16).
- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`
  (`Build/release_all_1.1.37_local.log`): Shipping, Editor und BuildCookRun
  jeweils Exit 0.
- Windows-Paket: `package_windows_release.py` Exit 0; `--verify`,
  `--check-docs` (`DOC_ARTIFACTS_OK`, 4 Dist-Artefakte) und
  `--check-reproducible` (`REPRODUCIBLE_OK`) bestehen. Android:
  `Android package verified`
  (`D:/WS2-Android-1.1.37/android-package.json`). Update-Simulation
  1.1.36 → 1.1.37 bestanden (`RELEASE_ALL_LOCAL_OK  local steps passed for
  v1.1.37 (not published)`).
- Python-Gates (alle Exit 0): `check_character_evidence.py`,
  `check_progression.py` → `Report: Build/progression-check.md`,
  `check_lobby_ui.py` → `LOBBY_UI_CHECK_OK checks=40`,
  `check_doves_and_darts.py` → `RESULT PASS`, `git diff --check`;
  `check_release_workflow.py` (mit `GITHUB_TOKEN`) →
  `RELEASE_WORKFLOW_PREFLIGHT_OK` inklusive Android-Gate für
  `Dist/Android-1.1.37` (`Build/check_release_workflow.out`).

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.37.zip` | 476.857.344 | `78519BD1E6A8E923F6CC15D4B6B07AC3054E60053F888CFEFC33B4CA4B68927E` |
| `WiesbadenSurvivors2-1.1.37-debug-symbols.zip` | 75.322.724 | `55670DA100BADCFDC6608EA20EE6E4084355457A0836E648473D321F08E55581` |
| `WiesbadenSurvivors2-1.1.37-engine-extras.zip` | 21.828.121 | `C4666525047504017D0DB12EFD2E7830A287539B68A365854D12ADC13772A503` |
| `WiesbadenSurvivors2-1.1.37.sha256` | 319 | `28B8FDC948C54905B22044FFE91CDEAB36E03DD18BC16E272E4AA35287A7EF90` |
| `WiesbadenSurvivors2-1.1.37-Android-arm64.apk` | 320.406.723 | `CBB1A58BC488CF406D90A715939C00FD21A3C9C2626E9E772EA25B714994C387` |

Android: Versionscode 54, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.37-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.37-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.37 published and verified (7 assets)`
  (`Build/release_all_1.1.37_publish.log`, Exit 0).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.37
- Sieben Assets über die GitHub-API geprüft: Größe und SHA-256 stimmen mit den
  lokalen Dateien überein (Windows-ZIP, Android-APK, Debug-Symbole,
  Engine-Extras, `.sha256`, `SHA256SUMS.txt` und Android-Sidecar). Das Release
  ist öffentlich (nicht mehr Draft) und wurde am 17. Dezember 2026
  veröffentlicht.

## Bekannte Grenzen

- **Kein Android-Gerätetest für 1.1.37.** Geprüft wurde im Windows-Editor,
  über Automationstests, den Windows-Build und die Update-Simulation, nicht
  auf einem Handy.
- **Kein neuer menschlicher Playtest.** Die Abnahme stützt sich auf
  Automationstests, Python-Gates und die Update-Simulation.
- **Boss-Texturen und Animationen sind nicht visuell abgenommen.** Die
  Texturen wurden erzeugt und importiert, das Material gebaut und der
  Render-Pfad kompiliert; ein Screenshot-Vergleich im laufenden Spiel steht
  aus.
- Die am 17.12.2026 nachgezogenen Werkzeugprüfungen sind nicht Teil des
  Release-Gates; sie laufen mit Exit 0.
- Der GitHub-Workflow `windows-release.yml` bleibt auf dem selbst gehosteten
  `unreal-5.8`-Runner stehen und wurde nicht ausgeführt; gebaut und
  veröffentlicht wurde lokal mit UE 5.9 über `Tools/release_all.py`.
