# Release 1.1.63 (Windows und Android)

Stand 24. Dezember 2026. 1.1.63 ist ein Übersichts-, Leistungs- und
Größen-Release ohne Balance- oder Inhaltsänderungen: drei HUD-Profile
(VOLL/KOMPAKT/MINIMAL), Rollenmarker für Fernkampf- und Hilfsgegner,
gepufferte Fähigkeitseingaben, weniger Speicherarbeit pro Frame, Proof-Code
nur in Entwicklungs-Builds und eine Android-Texturgrenze von 1024 Pixeln.
Die Android-APK misst 229.561.327 Bytes. Version 1.1.63,
Android-Versionscode 80.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.63](Release/v1.1.63/NOTIZEN.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.63_local.log`).

## Änderungen

- **HUD-Profile:** `WS2InterfaceStyle` ergänzt `EWS2HudProfile` (`Full`,
  `Compact`, `Minimal`), Persistenz in `GGameUserSettingsIni`
  `[WS2.Interface] HudProfile` sowie Sichtbarkeitsregeln für FPS-Zeile, Tipps,
  Wellenvorschau und Build-Leiste. Die Option `HUD-Profil · <Label>` in
  `WS2PlayerController.cpp` schaltet zyklisch weiter; `VOLL`, `KOMPAKT` und
  `MINIMAL` sind die Anzeigenamen. Auf Mobilgeräten bleibt die FPS-Zeile
  unverändert ausgeblendet.
- **Rollenmarker:** `WS2EnemyRoleMarker.h/.cpp` ordnet Schütze, Spucker,
  Mörser, Heiler und Beschwörer eigene Bodenformen und -farben mit
  Beschriftungen zu; `WS2Crowd.cpp` zeichnet sie über `DrawEnemyRoleMarker`.
  Gewöhnliche Gegner bleiben unverändert.
- **Fähigkeitseingaben:** `FWS2AbilityInput` in `WS2MovementInput.h` puffert
  einen Druck bis 0,15 s vor Ablauf der Abklingzeit (plus 0,10 s Nachlauf) und
  wirkt die Fähigkeit beim Freiwerden einmalig; verdrahtet in
  `WS2PlayerController.cpp`, Tests in `WS2MovementInputTest.cpp`.
- **Leistung:** Inkrementelle Instanzpuffer (`FWS2InstanceFrameBuffer`,
  `SubmitDirectInstance`, `TrimFrameInstances`, `FlushHitFeedbackMeshes`,
  `FlushEnemyDefeatLayers`, `WS2GroundBars::FlushMesh`) in Crowd-, Boss-,
  Gefahren- und Effektdarstellung, HUD-Textzwischenspeicher mit
  Rebuild-Zählern sowie weniger HUD-Zustandskopien in `WS2GameMode` und
  `WS2GameState`.
- **Proof-Code:** 26 Proof-Dateien liegen unter
  `Source/WS2Gameplay/Private/Proof/` und werden für Shipping über
  `WS2Gameplay.Build.cs` (`SkipSourceDirectories`) ausgeblendet;
  `Source/WS2Core/Public/WS2ProofCompat.h` entfernt Proof-Schalter aus den
  Laufzeitdateien. Android-Clang-Fix in `WS2StageThreeAudio.cpp` ohne
  Verhaltensänderung.
- **Android-Texturgrenze:** `Config/DefaultDeviceProfiles.ini` begrenzt 20
  Texturgruppen im Android-Geräteprofil auf `MaxLODSize=1024`; UI, Pixels2D,
  8BitData, 16BitData und Bokeh bleiben unverändert. Die APK sinkt von
  262.246.415 Bytes (1.1.62) auf 229.561.327 Bytes (−32.685.088 Bytes,
  −12,5 %); der Boden ist am Telefon etwas weicher.

## Version und "Was ist neu"

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.63`, `[WS2.ReleaseNotes]`
  `Tag=v1.1.63` mit aktualisiertem Text.
- `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.63`,
  `StoreVersion=80`.
- `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: neuer Eintrag `1.1.63` mit
  vier Zeilen zu HUD-Profilen, Rollenmarkern/Puffer, Leistung/APK-Größe und
  Android-Versionscode 80.
- `Tools/check_android_arm64_device.py`: Standard `1.1.63` (80);
  `Tools/test_check_android_arm64_device.py` entsprechend nachgezogen.

## Prüfungen

- **Python:** 435 Tests OK, 2 umgebungsbedingt übersprungen, Exit 0
  (`Build/python_tests_1163.log`). Die Skips sind der Live-QR-Alias-Test ohne
  `WS2_QR_LIVE_CHECK=1` und der LAN-Session-Test ohne älteren paketierten
  Build. Ein aufgedeckter Race in `Tools/ws2_relay.py` (`host_registered` und
  `guest_left` wurden erst nach der UDP-Antwort emittiert) ist behoben;
  20 Wiederholungen der Relay-Tests waren danach grün.
- **UE-Automation:** `Automation RunTests WS2.` mit **213/213 Success**,
  0 Fehlschlägen, Exit 0 (`Build/automation_full_1163.log`).
- **Balance:** `Tools/weapon_balance.py --check`: `PASS 48 weapons, 240 tiers`;
  `check_cpp_balance.py`: `balanced`; `check_wave_balance.py` und
  `check_progression.py`: Exit 0; `git diff --check`: sauber.
- **Lokaler Gesamtlauf:** Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor
  und BuildCookRun bestanden (`RELEASE_BUILD_OK steps=3`), Windows-Paket mit
  24 Dateien, Android-BuildCookRun bestanden. Download-Budget:
  `DOWNLOAD_SIZE_OK 1.1.63 apk_bytes=229561327 budget_bytes=285000000
  headroom_bytes=55438673`. Delta 1.1.62 → 1.1.63: `PASS` (6 geändert,
  0 entfernt, 100.486.662 Bytes, 95,8 MiB). Update-Simulation 1.1.62 → 1.1.63:
  `PASS` (Download 523.372.635 Bytes, 30 Einträge, Neustart ohne neue
  Anfrage). Log: `Build/release_all_1.1.63_local.log`.
- **Gerätetest:** Poco F7 Pro (`f030379a`, Android 17/API 37, arm64-v8a),
  APK per `adb install -r` über 1.1.62 installiert (`Success`;
  `firstInstallTime` unverändert, `lastUpdateTime` 2026-12-24 05:47:12).
  `python Tools/check_android_arm64_device.py --serial f030379a --apk
  C:/WS2-Android-1.1.63/WiesbadenSurvivors2-Android-arm64.apk
  --observe-seconds 20 --logcat-out Build/android_1.1.63_device/logcat.txt
  --screenshot-dir Build/android_1.1.63_device/shots --json
  Build/android_1.1.63_device/report.json`: Exit 0,
  `ANDROID_ARM64_ACCEPTANCE_OK`; Version 1.1.63 (80), installierter Hash
  `bffb7dd3…2eed7`, Kaltstart `Status=ok` (574 ms), 21,52 s stabiler
  Vordergrund, kein `FATAL EXCEPTION`/ANR. Screenshot:
  `Build/android_1.1.63_device/shots/ws2-01.png` mit Dialog „Was ist neu in
  1.1.63“ und Titel „Version 1.1.63“. Log: `Build/android_1.1.63_device/check.log`.

## Artefakte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.63-Windows-x64.zip` | 419.507.208 | `0A4213B273838E039CE2685E5DF75BCD755C3EA784778ADE657715812A24EF86` |
| `WiesbadenSurvivors2-1.1.63-Android-arm64.apk` | 229.561.327 | `BFFB7DD3BE881C1DDC18671DB8523CDB0A6B348B5ACB97BB878EC8C36312EED7` |
| `WiesbadenSurvivors2-1.1.63-debug-symbols.zip` | 76.959.323 | `331AF37C10385AAEF50CA47AA451DC18579DB845C0E98F16DF76603C1AA7F7D5` |
| `WiesbadenSurvivors2-1.1.63-engine-extras.zip` | 21.828.121 | `63B339A29F34CDE76F16060809FD69D9392507CAE1076502765EDD8E85DB02D4` |
| `WiesbadenSurvivors2-1.1.62-to-1.1.63-Windows-x64-delta.zip` | 100.486.662 | `E32AE8EFCBE9B49CB551716547F742E215873AF7AB797F35F6F2760C26800115` |

Die 1.1.63-APK hat Versionscode 80, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat (`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`).
Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist bytegleich mit der
versionierten APK. Die Prüfsummendateien (`WiesbadenSurvivors2-1.1.63-Windows-x64.sha256`,
`WiesbadenSurvivors2-1.1.63-Android-arm64.sha256`, `SHA256SUMS.txt`) erzeugt
der Veröffentlichungs-Schritt aus denselben Digests.

## Veröffentlichung

1.1.63 wurde über den lokalen Draft-first-Pfad von `Tools/release_all.py` auf
GitHub veröffentlicht: am 24. Dezember 2026 um 06:15:20 CET
(`publishedAt=2026-12-24T05:15:20Z`) als öffentliches Release `latest` mit
neun Assets. Tag `v1.1.63` zeigt auf den Release-Commit
`cd36a3352a39243bb0ffb2f07ec8bc0969b8ddd3`. Der Publish-Lauf
(`Build/release_all_1.1.63_publish.log`) prüfte alle neun Assets, die
APK-v2-Signatur, den anonymen QR-Download, `SHA256SUMS.txt` und
`releases/latest = v1.1.63` und endete mit Exit 0 und
`RELEASE_ALL_OK  v1.1.63 verified and public (9 assets)`. Der anschließende
Lauf `--verify-only` endete mit Exit 0 und
`RELEASE_ALL_OK  verified published release v1.1.63`
(`Build/release_all_1.1.63_verify.log`). URL:
<https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.63>.
Der Tag-Workflow `Windows release` steht auf dem selbstgehosteten Runner
`WS2-HP-UE59` in `queued`, weil der Runner offline ist.

## Offene Punkte

- **Menschliche Spielprüfung:** Keine vollständige Runde mit 1.1.63 von Hand
  gespielt; HUD-Profile, Rollenmarker und Fähigkeitspuffer sind durch
  Automationstests, Gerätekaltstart und Screenshot belegt, nicht durch eine
  ausgiebige Spielrunde.
- **Gerät:** Kein längerer FPS-/Speicher-/Thermik-Lauf (Soak) und keine
  Sichtprüfung der HUD-Profile und Rollenmarker im laufenden Spiel auf dem
  Telefon; der In-App-Update-Weg von 1.1.62 auf 1.1.63 wurde nicht
  durchgespielt (nur `adb install -r`).
- **Externe Punkte:** Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten
  Geräten und hörbare Abnahme bleiben offen. Der selbstgehostete Runner
  `WS2-HP-UE59` ist offline; Bau und Veröffentlichung laufen lokal.
