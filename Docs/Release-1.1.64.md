# Release 1.1.64 – GROXS, Weihnachtstitel, Isometrie und intelligente Wellen

Stand 24. Dezember 2026. 1.1.64 bündelt den Weihnachtsdurchgang und den
GROXS-Umbau in einem Release. Die Figur T.Boehmer heißt jetzt GROXS, trägt ein
gelbes T-Shirt mit RAM-Aufdruck und eine schwarze Brille und flucht bei ihrer
Fähigkeit auf Russisch. Dazu kommen der Winter-Titlescreen, die feste
2,5D-Isometrie, die Okkluder-Absenkung in Arenen, intelligente Wellenrollen mit
Schwarmverhalten sowie die überarbeiteten Waffen- und Fusionseffekte. Die
Figuren- und Waffenbalance bleibt unverändert. Version 1.1.64,
Android-Versionscode 81.

## GROXS statt T.Boehmer

- **Daten:** `Content/Data/characters.json` (Zeile `bollwerk`): Name `GROXS`,
  Rolle `2,20m Riese · Russischer Flucher`, `col=#ffd21f`, `col2=#1c1d22`,
  Beschreibung mit gelbem RAM-T-Shirt und Brille, `skin.hat=brille`,
  `skin.chest=#ffd21f`. Fähigkeitsname `Russische Fluchtirade`, Beschreibung
  angepasst; ID `raveaura`, Kosten/Abklingzeit und Werte bleiben gleich.
  `Data/characters.csv` ist nachgezogen. In `Content/Data/weapons.json` und
  `Data/weapons.csv` heißt der Signaturtext von `musiknoten` jetzt
  `GROXS-Signatur: …`.
- **Modell:** `Art/scripts/build_invasion.py` hat für `bollwerk` einen eigenen
  Zweig: kurze Ärmel (Unterarme in Hautfarbe), gelber Torso, breite schwarze
  Brille mit Glanzstreifen und Bügeln, 3D-Schriftzug `RAM` aus Blender-Font
  (in Mesh umgewandelt, auf die Torso-Ellipsoide projiziert, Material
  `bollwerk_Dark`). Neues Material `bollwerk_Glasses` für die Linsen.
  Neuer Filter `--only <id>` baut nur eine Figur; `Art/Export/Invasion/SK_bollwerk.fbx`
  (3.572 Vertices, 10 Materialslots) neu erzeugt.
- **Import:** `Tools/import_invasion.py` kennt `-ws2rig=<id>` zum gezielten
  Neuimport im Supporting-Modus. Da der Unreal-Reimport bestehender Pakete
  keine Animation neu anlegte, wurden die alten `bollwerk`-Pakete vor dem
  Frischimport beiseitegelegt; der Import erzeugte
  `SK_bollwerk`, `SK_bollwerk_Anim` (3,833 s) und `SK_bollwerk_Skeleton` sowie
  die Materialien `bollwerk_Jacket` (gelb), `bollwerk_Glasses` (neu) und die
  übrigen neu. `bollwerk_Trim` und `bollwerk_Boots` bleiben unverändert im
  Projekt.
- **Flüche:** `Source/WS2Gameplay/Private/WS2HeroAbility.cpp` setzt im Fall
  `EHeroPower::Rave` zusätzlich `HeroAbilityCue.Text` aus vier rotierenden
  russischen Flüchen (`Бляха-муха!`, `Твою мать!`, `Чёрт побери!`,
  `Да ёлки-палки!`). Die HUD-Sprechblase (`WS2Hud.cpp`,
  `SWS2PlayerMarker`) zeichnet sie neben GROXS wie bei Jasmins `Speech`.
  Mechanik: unverändert 5 s +60 % Angriffstempo und +25 % Tempo für das Team,
  360-cm-Impact. Keine Sprachausgabe, keine Audioänderung.
- **Tests:** `Tools/test_run_boss_balance_proofs.py` erwartet im Run-Start
  `hero=GROXS`.

## Weihnachtstitel, Kamera und Sichtbarkeit

- **Titelbild:** `Content/Data/TitleWiesbadenWinter.jpg` (1344×756) per Meshy
  Image to Image (`nano-banana-3`, Task
  `01a2a77b-ed61-7362-b18e-45ef12c85700`) aus dem bestehenden Key-Art;
  `SWS2TitleBackdrop` lädt es zuerst und fällt auf `TitleWiesbaden.jpg`
  zurück. Deko bleibt `HitTestInvisible` hinter den Buttons.
- **Isometrie:** `WS2CombatCameraFraming.h` und `AWS2ArenaCamera` mit fester
  Referenz 1900×1500, FocusZ 42 cm, 55° Neigung, 30° Gier, 35° FOV,
  Kamera-Höhe 1147,42 cm und Sichtlinien-Distanz 1349,47 cm für alle Arenen
  und Modi. `IsometricWideZoom` (1,18) bleibt als gespeicherte Option; die alte
  `ThirdPersonCamera` wird beim Laden ignoriert und entfernt. Randklemmung mit
  höchstens 15 % Überhang, `GroundFootprintOffset`, bildrelative Steuerung.
- **Okkluder:** `WS2CitySightlines.cpp` senkt verdeckende Objekte weich auf
  20 cm Cutaway ab (80 ms öffnen, 220 ms wiederherstellen); gemeinsame
  Mathematik in `WS2CitySightlinesMath.h`, Laufzeit-Loop in
  `ApplyVisibilityOccluders`/`UpdateVisibilityOccluders`, Trace
  `-ws2arenaocclusiontrace`, Legacy-Schalter `-ws2legacyarenaocclusion`.
- **Atmosphäre:** `WS2ArenaAtmosphere.cpp` ersetzt den Boden-Wash durch eine
  Radialvignette und senkt Wolkenschatten von 0,20 auf 0,12;
  `WS2ArenaRimMaterials.cpp` dunkelt Randpaletten ab und hellt Laternen auf.

## Intelligente Wellen

- **Rollen:** `Source/WS2Core/Public/WS2WaveRoles.h` / `Private/WS2WaveRoles.cpp`
  mit `RoleForWave` (ab Welle 4, `(Welle-4)%3`: 0 Schwarm, 1 Kessel,
  2 Belagerung), `ThreatOf`, `ApplyRoleBudget`. Budget gleich der Summe der
  Basis-Queue, Band ±5 % (50 ‰), Zielanteile 60/50/45 %, Fernkampf-Obergrenzen
  0/6/5 %, Tausch nur bei gleicher Packgröße, gleichem authored Pack und
  gleicher Musterklasse; nie die letzte Gruppe eines Typs. `WS2WaveDirector`
  ruft die Transformation in `BuildSpawnQueue` auf; Trace-Zeile `ROLE ...`.
- **Schwarmverhalten:** Leichte Boden-Gegner der Rolle Schwarm nutzen
  Separation 1,0 (Radius 130), Kohäsion 0,15, Ausrichtung 0,2, höchstens 8
  Nachbarn, Round-Robin ein Viertel pro Frame; isolierte Agenten behalten den
  direkten Pfad. Der Benchmark markiert seine Horde als Schwarm.
- **Balance-Messung:** `Tools/check_wave_balance.py` PASS (Exit 0); größte
  Budgetabweichung 5,0 %, Tabelle in `Docs/Wellen-Rollen-20261224.md` und
  `Build/gameplay-balance-check.md`.

## Waffen und Fusionen

- **Stile:** `WS2WeaponEffects.cpp` und `WS2FriendlyProjectileRender.cpp`
  zeichnen eigene Feuer-, Wasser-, Gewitterstrahl-, Frost-, Sturm-/Plasma-,
  Rail- und Toxin-Effekte; Sonic, Notes, Directive, Steel, Scatter, Slug, Brass
  behalten ihre Silhouetten. Details in `Docs/Weihnacht-Isometrie-Waffen-20261224.md`.
- **Fusionen:** `Content/Data/fusion_recipes.json` liefert Stil, Tönung, Look
  und Mesh für alle fünf Rezepte; `WS2WeaponVisual::FusionStyleFor` etc. leiten
  daraus ab, die Rezept-ID-Sondertabellen sind entfernt (Tests:
  `WS2.Mutator.WeaponFusion.VisualProfile`, `Tools/test_weapon_fusion_data.py`).
- **Zielrichtung:** `VisualWeaponFacingYaw` rastet beim Feuern ein (540°/s),
  kosmetische Waffen-Zielrichtung und Armglättung.

## Version und „Was ist neu“

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.64`, `[WS2.ReleaseNotes]`
  `Tag=v1.1.64`.
- `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.64`,
  `StoreVersion=81`.
- `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: neuer Eintrag `1.1.64` mit vier
  Zeilen zu GROXS, Weihnachtstitel/Isometrie/Okkludern, intelligenten Wellen
  und Waffen-Feel sowie Android-Versionscode 81.
- `Tools/check_android_arm64_device.py`: Standard 1.1.64 (81);
  `Tools/test_check_android_arm64_device.py` nachgezogen.

## Prüfungen

- **Editor-Build:** `Result: Succeeded` (`Build/editor_build_groxs.log`).
- **Python:** 443 Tests OK, 2 übersprungen (`Build/unittest_groxs.log`).
- **Wächter:** `check_lobby_ui.py` `LOBBY_UI_CHECK_OK checks=55`
  (`Build/lobby_groxs.log`), `check_wave_balance.py` PASS
  (`Build/wave_balance_groxs.log`), `git diff --check` sauber.
- **UE-Automation:** **224/224 Success**, 0 Fehlschläge, Exit 0, `Automation Test Queue Empty 224 tests performed` (`Build/automation_groxs.log`).
- **GROXS-Sichtprüfung:** Editor-Preview `-ws2heropreview=bollwerk`
  (`Build/preview_grox/hero_preview_window.png`) zeigt GROXS mit gelbem
  T-Shirt, RAM-Aufdruck und Brille; Blender-Turnaround
  `Art/Renders/grox_check_sheet.png` zeigt die Front.
- **Android-Kampagnenlauf:** 20 Wellen Kurpark als GROXS auf `f030379a`:
  `RUN OUTCOME run=1 outcome=victory wave=20 kills=894 level=14 players=1
  materials=679`, `CAMPAIGN PROOF COMPLETE wave=20`, `ARENA COMPLETE
  arena=kurpark after wave 20 (894 kills, 4210 shots, 7760 hits)`,
  RunReport gespeichert; 77 `ARENA SIGHTLINE`-Zeilen
  (`Build/android_campaign20_v2_final.trace`/`.log`).
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.64 --ue-root D:/Epic-Unreal/UE_5.9
  --android-out C:/WS2-Android-1.1.64 --sim-work D:/WS2-Update-Sim-1.1.64
  --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
  `RELEASE_ALL_LOCAL_OK` (`Build/release_all_1.1.64_local.log`). Shipping, Editor
  und BuildCookRun sind bestanden (`RELEASE_BUILD_OK steps=3`); das Windows-Paket
  hat 24 Dateien, der Android-BuildCookRun ist bestanden. Download-Budget:
  `DOWNLOAD_SIZE_OK 1.1.64 apk_bytes=230021319 budget_bytes=285000000
  headroom_bytes=54978681` (eingebettete Spieldaten 148.738.566 Bytes). Delta
  1.1.63 → 1.1.64: `PASS` (8 geändert, 0 entfernt, 415.478.766 Bytes, 396,2 MiB).
  Update-Simulation 1.1.63 → 1.1.64: `PASS` (Download 524.061.586 Bytes, 30
  Einträge entpackt, Neustart ohne neue Anfrage).
- **Gerätetest 1.1.64:** Poco F7 Pro (`f030379a`, Android 17/API 37, arm64-v8a): 1.1.64/81 per
  `adb install -r` installiert (`Success`). `python
  Tools/check_android_arm64_device.py --serial f030379a --apk
  C:/WS2-Android-1.1.64/WiesbadenSurvivors2-Android-arm64.apk --observe-seconds
  20 ...` endete mit Exit 0 und `ANDROID_ARM64_ACCEPTANCE_OK`: Paket, Version
  1.1.64 (81), APK-Hash `9e85cad4…d8cd19`, Kaltstart `Status=ok` (578 ms),
  21,71 s stabiler Vordergrund, kein `FATAL EXCEPTION`/ANR im Beobachtungsfenster.
  Der Screenshot `Build/android_1.1.64_device/shots/ws2-01.png` zeigt den
  Wintertitel und „Version 1.1.64“. Belege: `Build/android_1.1.64_device/`.

## Artefakte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.64-Windows-x64.zip` | 419.951.300 | `2E4EF04247962E5CC1FCC51A6EDD6FEFE442228BD6C19AFAD86169EC001FC92E` |
| `WiesbadenSurvivors2-1.1.64-Android-arm64.apk` | 230.021.319 | `9E85CAD412360F65006D2470C9F73363F682B268B6B6A0945081049E68D8CD19` |
| `WiesbadenSurvivors2-1.1.64-debug-symbols.zip` | 77.194.813 | `7099D0908996C52B4B5909727E6B3EB94D04F2F30F435AE827A4358A40DC164F` |
| `WiesbadenSurvivors2-1.1.64-engine-extras.zip` | 21.828.121 | `AB231A63EAF5A55EA7CA9809634B61ACB293266F9957E7F1B96ED40168F7162D` |
| `WiesbadenSurvivors2-1.1.63-to-1.1.64-Windows-x64-delta.zip` | 415.478.766 | `45B63C01F7EB1AF3C3762657E6B49E0AFEAF0C0AF1D00921802A934661260F5E` |

Die 1.1.64-APK hat Versionscode 81, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat
(`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`).
Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist bytegleich mit der
versionierten APK. Die Prüfsummendateien (`WiesbadenSurvivors2-1.1.64-Windows-x64.sha256`,
`WiesbadenSurvivors2-1.1.64-Android-arm64.sha256`, `SHA256SUMS.txt`) erzeugt
der Veröffentlichungs-Schritt aus denselben Digests.

## Veröffentlichung

1.1.64 wurde über den lokalen Draft-first-Pfad von `Tools/release_all.py` auf
GitHub veröffentlicht: am 24. Dezember 2026 um 14:37:41 CET
(`publishedAt=2026-12-24T13:37:41Z`) als öffentliches Release `latest` mit neun Assets.
Tag `v1.1.64` zeigt auf den Release-Commit
`8e8e091bab994a15d48cc42056b3eda638517efa`. Der Publish-Lauf
(`Build/release_all_1.1.64_publish.log`) prüfte alle neun Assets, die
APK-v2-Signatur, den anonymen QR-Download, `SHA256SUMS.txt` und
`releases/latest = v1.1.64` und endete mit Exit 0 und
`RELEASE_ALL_OK  v1.1.64 verified and public (9 assets)`. Der anschließende
Lauf `--verify-only` endete mit Exit 0 und
`RELEASE_ALL_OK  verified published release v1.1.64`
(`Build/release_all_1.1.64_verify.log`). URL: <https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.64>.
Der Tag-Workflow `Windows release` steht auf dem selbstgehosteten Runner
`WS2-HP-UE59` in `queued`, weil der Runner offline ist.

## Offene Punkte

- **Menschliche Spielprüfung:** Keine vollständige manuelle Runde mit 1.1.64;
  der 20-Wellen-Lauf auf dem Telefon war ein automatisierter Kampagnenbeweis.
- **GROXS:** Flüche sind Text-Sprechblasen (keine Sprachausgabe); die
  Sichtprüfung der Sprechblase im laufenden Gefecht auf dem Telefon steht aus.
- **Gerät:** Kein längerer FPS-/Speicher-/Thermik-Lauf (Soak); der
  In-App-Update-Weg von 1.1.63 auf 1.1.64 wurde nicht durchgespielt.
- **Externe Punkte:** Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten
  Geräten und hörbare Abnahme bleiben offen. Der selbstgehostete Runner
  `WS2-HP-UE59` ist offline; Bau und Veröffentlichung laufen lokal.
