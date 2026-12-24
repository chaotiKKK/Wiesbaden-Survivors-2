# Release 1.1.65 — Meshy-GROXS, Fluch-Symbole und mobile Vibrationsleistung

Stand 24. Dezember 2026. 1.1.65 ist ein Meshy- und Mobil-Performance-Release.
GROXS wurde mit Meshy neu modelliert (Image to 3D, Rigging, Animation) und
seine vier russischen Flüche zeigen eigene Meshy-Bildsymbole in der
HUD-Sprechblase. Auf Android laufen Vibrationspulse jetzt asynchron auf einem
eigenen Java-Arbeitsthread, und der kurze globale Treffer-Zeitstopp entfällt
auf dem Telefon. Balance, Klänge, Fluchtexte und die übrigen Spielinhalte
bleiben gegenüber 1.1.64 unverändert. Version 1.1.65, Android-Versionscode 82.

## Änderungen

### GROXS (Meshy)

- Neues riggtes Modell `SK_GROXS` (11.800 Dreiecke, LOD-Vertices 9.387 / 3.880 /
  2.058, 28 Knochen, 93 Frames = 3,8333 s, Material `M_CharacterPBR`) mit
  PBR-Texturen `T_Base`, `T_Normal`, `T_ORM` (2048²). Pipeline: Meshy Text to
  Image (`nano-banana-3`) → Image to 3D (`meshy-t2.5`, PBR `meshy-7`) →
  Mixamo-Rigging → Animation `RunFast`.
- Aufbereitung mit `Art/scripts/prepare_meshy_cast.py`: `mixamorig:`-Präfix
  aus Knochen und Vertex-Gruppen entfernt (Spiel erwartet `RightHand`,
  `RightFoot`, `RightToeBase`, `Head`, `Spine2`), Arm-Glättung für GROXS
  übersprungen (sie zerstörte die kräftigen Unterarmgewichte und erzeugte
  1.855 verschobene Vertices mit gestreckter Geometrie; jetzt 0), PBR-Texturen
  verpflichtend. Import über `Tools/import_invasion.py -ws2grox`; Bericht
  `Build/invasion-grox-import.json`.
- Spielanbindung: `bollwerk` lädt `GROXS` (`BuildHeroRig` in
  `WS2PlayerCombatPose.cpp`, `ShowHero` in `WS2HeroPreview.cpp`), Referenzhöhe
  148. Figuren-ID `bollwerk` bleibt für Speicherstände, Beweise und Tests
  unverändert. Blender-Turnaround: `Art/Renders/GROXS_sheet.png`.

### Fluch-Symbole (Meshy)

- Vier Symbole mit Meshy Text to Image (`nano-banana-3`) als 160×160-RGBA-PNGs
  in `Content/Data/Icons/Curses/curse_01.png` bis `curse_04.png` (Fliege,
  Matrjoschka, Teufel, Tannenzweig).
- `Source/WS2UI/Private/WS2Hud.cpp`: `CurseIconIndex`/`CurseIcon` erkennen die
  vier russischen Fluchtexte; die Sprechblase in `SWS2PlayerMarker` zeichnet
  bei Flüchen ein gelbes Feld (`#FFD21F`) mit schwarzem Rand und schwarzer
  Schrift sowie das Symbol links. Jasmins Sprüche behalten die Creme-Blase.
  Keine Sprachausgabe; Texte und Mechanik unverändert.

### Mobile-Leistung: Haptik und Trefferstopp

- `Source/WS2Gameplay/Android/WS2StudioSplash_UPL.xml`:
  `AndroidThunkJava_WS2Vibrate` stellt die Pulse nur noch in einen
  `HandlerThread("WS2Haptics")` ein. `Vibrator` und `VibrationAttributes`
  (API 31+ über `VibratorManager`, `USAGE_GAME`) werden zwischengespeichert.
  Ein `AtomicInteger` mit `removeCallbacks`/`post` setzt den neuesten Puls
  durch (Latest-wins); überholte Pulse entfallen. Keine Vibrator-Binder-IPC
  mehr auf dem Spiel- oder Render-Thread.
- `Source/WS2Gameplay/Private/WS2Haptics.cpp/.h`: JNI-`jmethodID` wird
  zwischengespeichert; neues Ereignis `Touch` (12 ms, 80 ms Abstand) und
  `TriggerTouch` für das Touch-Overlay (`WS2TouchControls.cpp`, ersetzt
  `TriggerMobileHaptics`); Bresche-Pulse mit 300 ms Abstand; Trace `HAPTIC`
  führt `callUs` (Dauer des JNI-Aufrufs in µs). Schalter im Layout und Pause
  gelten weiter.
- `Source/WS2Gameplay/Private/WS2GameMode.cpp`: `RequestHitStop` ist auf
  Android (`#if !PLATFORM_ANDROID`) übersprungen; der globale 15-%-Zeitstopp
  bei Treffern entfällt auf dem Telefon, Kamera-Kick und Klang bleiben.
  Windows behält den Trefferstopp.
- Tests: `WS2VideoOptionsTest.cpp` prüft Bresche 300 ms, Touch 12 ms/80 ms,
  Layout-Schalter und Pause.

### Version

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.65`, `[WS2.ReleaseNotes]`
  `Tag=v1.1.65`.
- `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.65`,
  `StoreVersion=82`.
- `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag 1.1.65.
- `Tools/check_android_arm64_device.py`: Standard 1.1.65 (82);
  `Tools/test_check_android_arm64_device.py` nachgezogen.

## Prüfungen

- **Editor-Build:** `Result: Succeeded`, `RELEASE_BUILD_OK steps=1`
  (`Build/editor_build_1.1.65.log`).
- **Python:** 443 Tests OK, 2 übersprungen (`Build/unittest_1.1.65.log`);
  `Tools/test_check_android_arm64_device.py` 43 Tests OK
  (`Build/unittest_device_check_1.1.65.log`).
- **Wächter:** `check_lobby_ui.py` `LOBBY_UI_CHECK_OK checks=55`
  (`Build/lobby_1.1.65.log`), `check_wave_balance.py` Exit 0
  (`Build/wave_balance_1.1.65.log`), `git diff --check` sauber.
- **UE-Automation:** 224/224 Success, 0 Fehlschläge,
  `Automation Test Queue Empty 224 tests performed`
  (`Build/automation_1.1.65.log`).
- **GROXS-Modell:** UE-Importbericht `Build/invasion-grox-import.json` und
  UE-Prüfung bestätigen Skelett, Animation (3,8333 s), ein Material und
  0 verschobene Vertices nach dem Rig-Fix; Blender-Turnaround
  `Art/Renders/GROXS_sheet.png` ohne gestreckte Arme.
- **Sichtprüfung Fluchblase am Telefon (Entwicklungs-APK 1.1.65/82):** Der
  Kurpark-Lauf als GROXS löste bei `ws2abilityautocast=2` die Fähigkeit
  **Russische Fluchtirade** aus und schrieb `ABILITY SHOT REQUEST role=SOLO
  playerId=256 name=Russische Fluchtirade shape=3 paths=2 cooldown=12.000 ...`
  (`Build/meshy_grox/phone_short.log`). Die Aufnahme
  `Build/meshy_grox/phone_grox_curse.png` (1600×720) zeigt GROXS mit gelbem
  RAM-Shirt, die gelb-schwarze Sprechblase „Бляха-муха!“ mit Fliegen-Symbol,
  HUD-Name GROXS und die Fähigkeitsleiste.
- **Haptik-Trace am Telefon:** Im kurzen Lauf
  (`Build/meshy_grox/grox_short.trace`) stehen 6 `HAPTIC`-Zeilen mit
  `callUs` zwischen 103 und 1.245 µs (erster Aufruf 1.245 µs, danach 103–276
  µs); keine `HIT STOP`- oder `SLOWMO`-Zeilen.
- **Android-Kampagnenlauf (Entwicklungs-APK):** 20 Wellen Kurpark als GROXS
  (`hero=bollwerk`, Strategie `ranged`, Seed 81201, `ws2fast=20`) auf dem Poco
  F7 Pro (`f030379a`): `RUN OUTCOME run=1 outcome=victory wave=20 kills=885
  level=14 players=1 materials=620`, `CAMPAIGN PROOF WAVE END wave=20
  time=354.554 hp=273.00 maxhp=273.00 damage=0.00`, `CAMPAIGN PROOF COMPLETE
  wave=20` und `ARENA COMPLETE arena=kurpark after wave 20 (885 kills, 3640
  shots, 6361 hits)`. Der Lauf lief von 15:23:51 bis 15:29:45 (354 s) ohne
  `FATAL EXCEPTION`. Belege: `Build/meshy_grox/android_campaign20_1165.trace`
  und `Build/meshy_grox/phone_campaign20.log`; der Trace enthält **379**
  `HAPTIC`-Zeilen (`bresche_break` 334, Mittel 125 µs, 59–602 µs;
  `weapon_upgrade` 26, 150 µs, 79–410 µs; `flow_ready` 14, 122 µs, 58–200 µs;
  `level_up` 5, 224 µs, 98–615 µs – alle unter 1 ms), **94**
  `ARENA SIGHTLINE`-Zeilen und keine `HIT STOP`-/`SLOWMO`-Zeilen.
- **Leistungsmessung (Entwicklungs-APK):** Benchmark im Kurpark mit 300
  Gegnern und 4 s je Stufe (`Build/meshy_grox/phone_benchmark.json`): avg fps
  57,24 (Stufe 0) / 59,98 (1) / 59,86 (2) / 59,85 (3), p95 18,10–18,44 ms;
  Stufe 0 hat einen Start-Hitch (minFps 5,51). Die Sitzung ist kein
  Vorher/Nachher-Vergleich; die frühere 1.1.63-Messung streute ebenfalls.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.65
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.65
  --sim-work D:/WS2-Update-Sim-1.1.65 --zen-cache C:/WS2-Android-Zen-1.1.51
  --stop-after-sim` endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.65_local.log`). Shipping, Editor und BuildCookRun
  `PASS` (`RELEASE_BUILD_OK steps=3`); Windows-Paket 24 Dateien;
  Android-BuildCookRun `PASS`; Download-Budget `DOWNLOAD_SIZE_OK 1.1.65
  apk_bytes=232587499 budget_bytes=285000000 headroom_bytes=52412501`
  (eingebettete Spieldaten 151.302.083 Bytes); Delta 1.1.64 → 1.1.65 `PASS`
  (8 geändert, 0 entfernt, 403,2 MiB, 422.753.225 Bytes); Update-Simulation
  1.1.64 → 1.1.65 `PASS` (Download 530.739.443 Bytes, 30 Einträge, Neustart
  ohne neue Anfrage).
- **Gerätetest 1.1.65 (Release-APK):** Poco F7 Pro (`f030379a`, Android
  17/API 37, arm64-v8a): 1.1.65/82 per `adb install -r` installiert
  (`Success`). `check_android_arm64_device.py --serial f030379a --apk
  C:/WS2-Android-1.1.65/WiesbadenSurvivors2-Android-arm64.apk
  --observe-seconds 20 ...` endete mit Exit 0 und `ANDROID_ARM64_ACCEPTANCE_OK`:
  Paket, Version 1.1.65 (82), APK-Hash `c1fb9ae7…ba204e31`, Kaltstart
  `Status=ok` (WaitTime 568 ms, TotalTime 564 ms), 21,46 s stabiler
  Vordergrund, kein `FATAL EXCEPTION`/ANR. Der Screenshot
  `Build/android_1.1.65_device/shots/ws2-01.png` zeigt „Was ist neu in
  1.1.65“ und „Version 1.1.65“. Belege: `Build/android_1.1.65_device/`.

## Artefakte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.65-Windows-x64.zip` | 427.225.764 | `1E1BA333C120CE779B60C4453081302C32979D44EF4953CFB8A92148735ED6B8` |
| `WiesbadenSurvivors2-1.1.65-Android-arm64.apk` | 232.587.499 | `C1FB9AE7EEB7436BF6009CA5B9A0B2709D28CE395BB54DE69CF1D8F2BA204E31` |
| `WiesbadenSurvivors2-1.1.65-debug-symbols.zip` | 76.597.403 | `16F494A585AAC7C0E1A9CB086FA4C5B74C6370526375AE989959FF6F5F69ADC2` |
| `WiesbadenSurvivors2-1.1.65-engine-extras.zip` | 21.828.121 | `C5BCA39F845B133E758EFDF8253E6631E785619944041AA0452BA1C7BD395C45` |
| `WiesbadenSurvivors2-1.1.64-to-1.1.65-Windows-x64-delta.zip` | 422.753.225 | `2F8192972A04050BC135BAF9A1FDA19099A57A390A77F34FD565CB2B3F442E3C` |

Die 1.1.65-APK hat Versionscode 82, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat
(`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`).
Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist bytegleich mit der
versionierten APK. Die Prüfsummendateien erzeugt der
Veröffentlichungs-Schritt aus denselben Digests.

## Veröffentlichung

1.1.65 wurde über den lokalen Draft-first-Pfad von `Tools/release_all.py` auf
GitHub veröffentlicht: am 24. Dezember 2026 um 16:03:56 CET
(`publishedAt=2026-12-24T15:03:56Z`) als öffentliches Release `latest` mit neun
Assets. Tag `v1.1.65` zeigt auf den Release-Commit
`28f3412590fdf719586d1a602274d2d3752225f9`. Der Publish-Lauf
(`Build/release_all_1.1.65_publish.log`) prüfte alle neun Assets, die
APK-v2-Signatur, den anonymen QR-Download, `SHA256SUMS.txt` und
`releases/latest = v1.1.65` und endete mit Exit 0 und
`RELEASE_ALL_OK  v1.1.65 verified and public (9 assets)`. Der anschließende
Lauf `--verify-only` endete mit Exit 0 und
`RELEASE_ALL_OK  verified published release v1.1.65`
(`Build/release_all_1.1.65_verify.log`). URL:
<https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65>.
Der Tag-Workflow `Windows release` steht auf dem selbstgehosteten Runner
`WS2-HP-UE59` in `queued`, weil der Runner offline ist.

## Offene Punkte

- **Menschliche Spielprüfung:** Keine vollständige manuelle Runde mit 1.1.65;
  der 20-Wellen-Lauf auf dem Telefon war ein automatisierter Kampagnenbeweis.
- **Build-Trennung:** Kampagnenlauf, Fluchaufnahme und Benchmark liefen mit der
  Entwicklungs-APK (gleicher Versionsstand 1.1.65/82); die finale Release-APK
  wurde beim Gerätecheck bis zum Titel beobachtet und nicht im Gefecht gespielt.
- **Vibration auf anderer Hardware:** Die asynchrone Haptik wurde auf dem Poco
  F7 Pro (Android 17) geprüft; andere Hersteller und Android-Versionen können
  Vibrationssysteme anders takten.
- **Gerät:** Kein längerer FPS-/Speicher-/Thermik-Lauf (Soak); der
  In-App-Update-Weg von 1.1.64 auf 1.1.65 wurde nicht auf dem Telefon
  durchgespielt.
- **Externe Punkte:** Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten
  Geräten und hörbare Abnahme bleiben offen. Der selbstgehostete Runner
  `WS2-HP-UE59` ist offline; Bau und Veröffentlichung laufen lokal.
