# Release 1.1.66 — Fluch-Symbole vorgeladen, Haptik-Hotline ohne Trace-Arbeit, Geräte-Praxislauf

Stand 24. Dezember 2026. 1.1.66 ist ein Leistungs- und Nachweis-Release ohne
neue Spielinhalte. Die vier Fluch-Symbole von GROXS werden einmalig beim
HUD-Aufbau vorgeladen, die Android-Haptik formatiert Trace-Text nur noch bei
aktiver Diagnose, und eine standardmäßig abgeschaltete Frame-/Haptik-Aufzeichnung
belegt die Leistung der Shipping-APK im Gefecht. Balance, Klänge, Fluchtexte
und Spielinhalte bleiben gegenüber 1.1.65 unverändert. Version 1.1.66,
Android-Versionscode 83. Der lokale Build ist fertig; Veröffentlichung und
finaler Geräte-Akzeptanzcheck stehen aus, weil das Poco F7 Pro die Verbindung
verlor.

## Änderungen

### Fluch-Symbole (kein Dekodieren im Paint-Pfad)

- `Source/WS2Core/Public/WS2CurseLines.h` (neu): `WS2Curses::Count = 4`,
  `WS2Curses::Line(int32)` und `WS2Curses::EmblemIndex(const FString&)` teilen
  die vier russischen Fluchtexte und ihre Symbolnummer zwischen
  `Source/WS2Gameplay/Private/WS2HeroAbility.cpp` und
  `Source/WS2UI/Private/WS2Hud.cpp`.
- `Source/WS2UI/Private/WS2Hud.cpp`: `SWS2PlayerMarker::Construct` ruft
  `PreloadCurseIcons()` auf und dekodiert `Content/Data/Icons/Curses/curse_01.png`
  bis `curse_04.png` einmalig per `FImageUtils::ImportFileAsTexture2D`.
  Gespeichert werden `TStrongObjectPtr<UTexture2D> CurseTextures[4]` und
  `TUniquePtr<FSlateBrush> CurseBrushes[4]`; `OnPaint` nutzt nur noch
  `CurseBrush(WS2Curses::EmblemIndex(Speech))`. Die früheren Helfer
  `CurseIconIndex`/`CurseIcon` mit statischem Cache und `AddToRoot()` sind
  entfernt; beim Widget-Abbau werden Textur und Brush freigegeben.

### Haptik-Hotline

- `Source/WS2Gameplay/Public/WS2PackageTrace.h`: `TracePath()` parst
  `-ws2trace=` einmalig, `IsEnabled()` meldet aktiven Trace oder
  Aufzeichnungsbetrieb; `Write` nutzt den gecachten Pfad.
- `Source/WS2Gameplay/Private/WS2Haptics.cpp`: `SendToAndroidWorker` erhält
  `TriggerSeconds`. Nur wenn `WS2PackageTrace::IsEnabled()` oder
  `WS2PerfRecorder::IsEnabled()` gilt, werden Startzeit, `CallUs` und der
  Trace-String `HAPTIC event=... callUs=...` gebildet. Der JNI-Aufruf
  `AndroidThunkJava_WS2Vibrate` und alle Gates (Bresche 300 ms, Touch
  12 ms/80 ms, gemeinsame 120 ms) bleiben unverändert. Auf Windows ändert sich
  nichts.

### Aufzeichnung für die Geräteabnahme

- `Source/WS2Gameplay/Public/WS2PerfRecorder.h` und
  `Private/WS2PerfRecorder.cpp` (neu): `IsEnabled()` liest einmalig
  `[WS2.Performance] FrameTrace=True` aus `GGameUserSettingsIni` oder
  `-ws2perftrace`. Schreibt nach `Saved/WS2/perf_frames.csv`
  (`time_sec,frame_ms,wave,alive,shop,levelup,run,finished`) und
  `perf_haptics.csv` (`time_sec,event,duration_ms,usage,call_us`), puffert
  180 Frames bzw. 16 Pulse und schließt asynchron an; `FlushBlocking()` in
  `AWS2GameMode::EndPlay` schreibt Restzeilen synchron.
- `Source/WS2Gameplay/Private/WS2GameMode.cpp`: `RecordFrame` direkt nach
  `FrameSamples.Add`, `FlushBlocking` in `EndPlay`.

### Version

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.66`, `[WS2.ReleaseNotes]`
  `Tag=v1.1.66`; `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.66`,
  `StoreVersion=83`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.66.
- `Tools/check_android_arm64_device.py`: Standard 1.1.66 (83);
  `Tools/test_check_android_arm64_device.py` nachgezogen.

## Praxislauf und Nachweise

- **Gerät:** Poco F7 Pro (`f030379a`, `24117RK2CG`, Android 17/API 37,
  arm64-v8a, 3200×1440).
- **Gemessener Build:** Shipping-Kandidat 1.1.66/83 (`C:/WS2-Android-1.1.66-cand2`,
  232.591.535 Bytes, SHA-256
  `BAC3891AEF97AECE4FC398C30CE114B57DB17AC3E779DB5A669A8B018C65A6FF`), Code
  und Versionsnummer identisch mit der finalen Release-APK; nach dem
  Kandidatenbau wurden nur der „Was ist neu“-Text und die Update-Notiz
  umformuliert.
- **Praxislauf (nicht screenshotfrei):** 81,03 s aktiver Kampf (Wellen 1, 2,
  Anfang 3), 4083 Frames, 128 Haptikpulse (`bresche_break` 55, `touch` 48,
  `ability` 4, `damage` 20, `flow_ready` 1; dazu 4 Pulse in
  Shop-/Übergangsframes). Die Rohdaten stammen aus `ws2_drive.py practice`
  (`Build/practice2`) mit sechs Fluch-Screenshots während des Gefechts und
  Touch-Tippserien; diese Zusatzlast kann Frame-Zeiten beeinflussen.
  Aufzeichnung per `[WS2.Performance] FrameTrace=True` in der internen
  `GameUserSettings.ini`.
- **Kernphase nach 10 s Aufwärmzeit (3508 Frames):** 112 Pulse-Frames
  (116 Pulse im Frame-Intervall) avg 16,573 ms / p95 18,787 ms / p99
  19,591 ms / Max 22,977 ms (1 über 20 ms, 0 über 33 ms); 3396 Frames ohne
  Haptikaufruf avg 16,639 ms / p95 18,239 ms / p99 19,700 ms / Max 52,397 ms.
  1-s-Fenster mit ≥3 Pulsen (16 Fenster, 962 Frames) avg 16,633 ms / p95
  18,161 ms / Max 22,977 ms; ruhige 1-s-Fenster ohne Puls (10 Fenster, 381
  Frames) avg 16,690 ms / p95 18,151 ms / Max 22,831 ms; keine Spitze über
  33 ms in beiden Gruppen.
- **Einordnung der Spitzen:** Aufwärmphase (erste 10 s, 575 Frames) avg
  17,441 ms, p95 18,602 ms, Max 258,010 ms; Spitzen 258,0 ms bei 1,25 s,
  244,8 ms bei 8,22 s, 73,1 ms bei 0,07 s und 41,6 ms bei 0,0 s. Der
  244,8-ms-Frame **enthält** den Touch-Puls bei 8,22 s (0,774 ms vor dem
  Sample-Zeitpunkt) und ist der einzige Pulse-Frame über 33 ms im Lauf; er
  fiel mit einer Touch-Tippserie und der Screenshot-Zusatzlast zusammen. Die
  übrigen Spitzen über 33 ms in der Kernphase: 52,397 ms bei 69,23 s und
  43,015 ms bei 69,27 s (Welle 3, 7 Gegner), ohne Haptikaufruf.
- **`call_us`:** `ability` 12,2–42,9 µs, `touch` 36,8–278,8 µs (Mittel 95,5),
  `damage` 82,2–279,5 µs (Mittel 132,4), `bresche_break` 18,9–1245,8 µs
  (Mittel 162,1), `flow_ready` 117,3 µs.
- **Fluch-Symbole:** Vier volle 3200×1440-Screenshots aus einem Lauf derselben
  APK: `Docs/evidence/android-perf-20261224/curse_01_fliege.png` (Бляха-муха!),
  `curse_02_matrjoschka.png` (Твою мать!), `curse_03_teufel.png` (Чёрт побери!),
  `curse_04_tannenzweig.png` (Да ёлки-палки!). Dazu `INDEX.md`, Roh-CSVs,
  `analysis.json` und die Skripte `ws2_drive.py`/`analyze_perf.py`.

## Prüfungen

- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.66
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.66
  --sim-work D:/WS2-Update-Sim-1.1.66 --zen-cache C:/WS2-Android-Zen-1.1.51
  --stop-after-sim` endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.66_local.log`); Shipping, Editor und BuildCookRun
  `PASS` (`RELEASE_BUILD_OK steps=3`); Android-BuildCookRun `PASS`;
  Download-Budget `DOWNLOAD_SIZE_OK 1.1.66 apk_bytes=232591059
  budget_bytes=285000000 headroom_bytes=52408941` (eingebettete Spieldaten
  151.302.100 Bytes); Delta 1.1.65 → 1.1.66 `PASS` (6 geändert, 0 entfernt,
  96,5 MiB, 101.157.259 Bytes); Update-Simulation 1.1.65 → 1.1.66 `PASS`
  (530.691.489 Bytes, 30 Einträge, Neustart ohne neue Anfrage).
- **UE-Automation:** 224/224 Success, 0 Fehlschläge, Exit 0
  (`Build/automation_1.1.66.log`).
- **Python:** 443 Tests OK, 2 übersprungen, Exit 0
  (`Build/unittest_1.1.66.log`); `git diff --check` sauber.
- **Doku-Gate:** `python Tools/package_windows_release.py --check-docs` endete
  mit `PASS` und `DOC_ARTIFACTS_OK`; die `DIST_ARTIFACTS`-Blöcke in `README.md`,
  `AGENTS.md` und `Docs/LAN_VALIDATION_RUNBOOK.md` führen die 1.1.66-Pakete aus
  `Dist`.
- **1.1.65 bleibt unverändert veröffentlicht:** `Docs/Release/v1.1.65/NOTIZEN.md`
  und GitHub-Body nennen LOD-Vertices (9.387 / 3.880 / 2.058) und die
  Texturgrenze korrekt (1024 im Android-Geräteprofil, 2048er-Cook). Der
  Verify-Lauf für 1.1.65 mit `--android-out C:/WS2-Android-1.1.65` endete mit
  `RELEASE_ALL_OK  verified published release v1.1.65`.

## Artefakte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.66-Windows-x64.zip` | 427.231.754 | `4E48A255CD021BE27D51EC7E7B7425A5DCF764CC0194B201758BDF646D30353C` |
| `WiesbadenSurvivors2-1.1.66-Android-arm64.apk` | 232.591.059 | `D4E84B5CEB83AD866B36DE80B7E95A707CE6BF37390646E9AF528D052FFA2500` |
| `WiesbadenSurvivors2-1.1.66-debug-symbols.zip` | 76.544.323 | `FB46AC0A0A08C083B1B3E3FFB1E74EC312D557D1593B546D52D3CA9F2EC91F50` |
| `WiesbadenSurvivors2-1.1.66-engine-extras.zip` | 21.828.121 | `91A4B00ED29F56BCBC2752C3F9E0F174E846DA2F46341577DDC68B1A22FDB798` |
| `WiesbadenSurvivors2-1.1.65-to-1.1.66-Windows-x64-delta.zip` | 101.157.259 | `E765B906F29FE5F00D81556BA8D98379833EB8C9B9750A64888CED8B7349BD9A` |

Die 1.1.66-APK hat Versionscode 83, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat.

## Offene Punkte

- **Finale 1.1.66-APK auf dem Gerät:** Nach dem lokalen Release-Build verlor
  das Poco F7 Pro USB- und WLAN-Verbindung (`adb devices` leer, kein
  PnP-Gerät mit `VID_2717`/`VID_18D1`, Ping fehlgeschlagen; ADB-Neustart und
  PnP-Rescan ohne Erfolg). Die finale APK (`C:/WS2-Android-1.1.66/...`) ist
  gebaut, wurde aber nicht mehr installiert; finaler Gerätelauf, Screenshot-
  Lauf mit der finalen APK und `ANDROID_ARM64_ACCEPTANCE_OK` für 1.1.66/83
  stehen aus. `check_android_arm64_device.py` endete mit
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (`FAIL target: requested serial f030379a
  is not attached`), nachdem es die APK-Identität (1.1.66/83, 232.591.059
  Bytes, SHA-256 `d4e84b5c…ffa2500`) mit PASS geprüft hatte
  (`Build/android_1.1.66_device/check.log`).
- **Sauberer Messlauf:** Die CSV-Rohdaten enthalten sechs Screenshots während
  des Gefechts und Touch-Tippserien; der Frame mit 244,8 ms bei 8,2 s enthält
  einen Touch-Puls an seinem Ende. Ein screenshotfreier Messlauf auf der
  finalen Release-APK fehlt.
- **Veröffentlichung:** Der Quellstand wird auf dem Branch
  `ws2/gamefeel-1.1.25-20261214` als Commit gesichert; Tag `v1.1.66`, Publish
  und `release_all.py --verify-only --version 1.1.66` stehen bis zur finalen
  Geräteabnahme aus. 1.1.65 bleibt `latest`.
- **Allgemein:** Keine menschliche Spielprüfung mit 1.1.66, kein
  Soak-/Thermik-Lauf, kein In-App-Update-Weg 1.1.65 → 1.1.66 auf dem Telefon;
  Haptik nur auf Poco F7 Pro (Android 17) geprüft. Öffentlicher Relay-Server,
  LAN-Prüfung mit zwei echten Geräten und hörbare Abnahme bleiben offen;
  Runner `WS2-HP-UE59` ist offline.
