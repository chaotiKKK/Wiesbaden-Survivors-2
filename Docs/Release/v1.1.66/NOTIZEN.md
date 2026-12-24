# Wiesbaden Survivors 2 · 1.1.66 (Windows und Android)

Stand 24. Dezember 2026. 1.1.66 ist ein Leistungs- und Nachweis-Release ohne
neue Spielinhalte: Die vier Fluch-Symbole werden einmalig beim HUD-Aufbau
geladen statt beim Zeichnen, die Android-Haptik formatiert Trace-Text nur noch
bei aktiver Diagnose, und eine standardmäßig abgeschaltete Frame- und
Haptik-Aufzeichnung belegt die Geräteleistung. Balance, Klänge, Fluchtexte und
Spielinhalte bleiben gegenüber 1.1.65 unverändert. Version 1.1.66,
Android-Versionscode 83. Der lokale Build ist fertig; Veröffentlichung und der
Geräte-Akzeptanzcheck mit der finalen APK stehen aus, weil das Poco F7 Pro
während des Release-Builds die Verbindung verlor.

## Änderungen

### Fluch-Symbole ohne Arbeit im Paint-Pfad

- `Source/WS2Core/Public/WS2CurseLines.h` (neu): gemeinsame Liste der vier
  Fluchtexte und Zuordnung zum Symbol (`Line`, `EmblemIndex`, 1..4), genutzt
  von `WS2HeroAbility.cpp` und `WS2Hud.cpp`.
- `Source/WS2UI/Private/WS2Hud.cpp`: `SWS2PlayerMarker::Construct` ruft
  `PreloadCurseIcons()` einmalig auf und dekodiert
  `Content/Data/Icons/Curses/curse_01.png` bis `curse_04.png` per
  `FImageUtils::ImportFileAsTexture2D`. Die Texturen hält das Widget über
  `TStrongObjectPtr<UTexture2D>`, die Brushes über `TUniquePtr<FSlateBrush>`.
  Im `OnPaint` werden nur noch Kopien der vorgeladenen Brushes gezeichnet:
  kein PNG-Dekodieren, keine Texturerzeugung und kein dauerhaftes
  `AddToRoot` mehr. Die alten Helfer `CurseIconIndex`/`CurseIcon` sind entfernt.

### Haptik-Hotline ohne Trace-Arbeit

- `Source/WS2Gameplay/Public/WS2PackageTrace.h`: `TracePath()` cacht den
  `-ws2trace=`-Pfad, `IsEnabled()` prüft Trace- oder Aufzeichnungsbetrieb.
- `Source/WS2Gameplay/Private/WS2Haptics.cpp`: `SendToAndroidWorker` nimmt
  den Trigger-Zeitpunkt entgegen. Uhrabfragen und `FString::Printf` für
  `HAPTIC ... callUs=...` laufen nur noch, wenn Trace oder Aufzeichnung aktiv
  sind; der JNI-Aufruf `AndroidThunkJava_WS2Vibrate` bleibt unverändert.
  Die Änderung ist auf Android begrenzt; das Haptikverhalten auf Windows
  bleibt erhalten.

### Messaufzeichnung für die Geräteabnahme

- `Source/WS2Gameplay/Public/WS2PerfRecorder.h` und
  `Private/WS2PerfRecorder.cpp` (neu): standardmäßig aus; aktiv nur mit
  `[WS2.Performance] FrameTrace=True` in der internen
  `Saved/Config/Android/GameUserSettings.ini` (Shipping) oder
  `-ws2perftrace` (Development). Schreibt `Saved/WS2/perf_frames.csv`
  (`time_sec,frame_ms,wave,alive,shop,levelup,run,finished`) und
  `Saved/WS2/perf_haptics.csv` (`time_sec,event,duration_ms,usage,call_us`),
  puffert und schreibt asynchron in Blöcken; `AWS2GameMode::EndPlay` schreibt
  Restzeilen synchron. `AWS2GameMode::Tick` ruft `RecordFrame` an der
  vorhandenen Frame-Sample-Stelle auf.
- Ohne Konfigurationsschlüssel ist die Aufzeichnung wirkungslos und ändert
  kein Gameplay.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.66`, `[WS2.ReleaseNotes]`
  `Tag=v1.1.66`; `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.66`,
  `StoreVersion=83`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.66.
- `Tools/check_android_arm64_device.py` und `Tools/test_check_android_arm64_device.py`
  erwarten 1.1.66 (83).
- Windows: Delta 1.1.65 → 1.1.66. Android: neue APK mit Versionscode 83.

## Praxislauf und Belege

**Gemessener Build:** Shipping-Kandidat 1.1.66 (Versionscode 83,
232.591.535 Bytes, SHA-256
`BAC3891AEF97AECE4FC398C30CE114B57DB17AC3E779DB5A669A8B018C65A6FF`) auf dem
Poco F7 Pro (`f030379a`, Android 17/API 37). Der Kandidat entstand aus
demselben Code wie die finale 1.1.66-Release-APK
(`C:/WS2-Android-1.1.66/WiesbadenSurvivors2-Android-arm64.apk`, 232.591.059
Bytes); nach dem Kandidatenbau wurden nur der eingebettete „Was ist neu“-Text
und die Update-Notiz umformuliert. Die finale APK konnte nicht mehr installiert
werden, weil das Gerät während des lokalen Release-Builds USB- und
WLAN-Verbindung verlor.

**Ablauf:** Echter Kaltstart, Navigation per ADB-Touch (EINZELSPIELER →
GROXS → FIGUR BESTÄTIGEN → EINZELSPIELER STARTEN, Neroberg), Kiting per
gehaltenen D-Pad-Eingaben, Fähigkeit per X-Tipp, dichte Touch-Serien per
schnellen Tippfolgen auf „A Feuern“, Shop mit „Fertig“. Die Rohdaten stammen
aus dem Übungslauf `ws2_drive.py practice` (`Build/practice2`); dabei wurden
sechs Fluch-Screenshots während des Gefechts aufgenommen und Touch-Tippserien
ausgelöst. Es ist also **kein screenshotfreier Messlauf**; die Zusatzlast kann
Frame-Zeiten beeinflussen. Interne `GameUserSettings.ini` mit
`FrameTrace=True`; ohne Schlüssel ist die Aufzeichnung aus.

**Ergebnis:** 4083 aktive Kampfframes (`run=1`, `finished=0`, `shop=0`) über
81,03 s, Wellen 1, 2 und Anfang 3; 128 Haptikpulse im aktiven Kampf:
`bresche_break` 55, `touch` 48, `ability` 4, `damage` 20, `flow_ready` 1
(4 weitere Pulse in Shop-/Übergangsframes).

| Gruppe (nach 10 s Aufwärmzeit) | Frames | avg | p95 | p99 | Max | >33,3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Pulse-Frames (Puls im Frame-Intervall) | 112 (116 Pulse) | 16,573 ms | 18,787 ms | 19,591 ms | 22,977 ms | 0 |
| Kern-Frames ohne Haptikaufruf | 3396 | 16,639 ms | 18,239 ms | 19,700 ms | 52,397 ms | 2 |
| 1-s-Fenster mit ≥3 Pulsen | 962 (16 Fenster) | 16,633 ms | 18,161 ms | 19,621 ms | 22,977 ms | 0 |
| 1-s-Fenster ohne Puls | 381 (10 Fenster) | 16,690 ms | 18,151 ms | 20,089 ms | 22,831 ms | 0 |

- Ein Pulse-Frame der Kernphase lag über 20 ms (22,977 ms bei 39,64 s, Welle 2,
  Touch-Puls); kein Pulse-Frame der Kernphase lag über 33 ms. Die zwei Spitzen
  über 33 ms in der Kernphase (52,397 ms bei 69,23 s und 43,015 ms bei
  69,27 s, Welle 3) enthalten keinen Haptikaufruf.
- Aufwärmphase (erste 10 s, 575 Frames): avg 17,441 ms, p95 18,602 ms, Max
  258,010 ms. Der Frame mit 244,837 ms bei 8,216 s **enthält** den Touch-Puls
  (0,774 ms vor dem Sample-Zeitpunkt); er ist der einzige Pulse-Frame über
  33 ms im ganzen Lauf und fiel mit einer Touch-Tippserie und der
  Screenshot-Zusatzlast zusammen. Die Spitzen 258,0 ms (1,25 s), 73,1 ms
  (0,07 s) und 41,6 ms (0,0 s) enthalten keinen Haptikaufruf.
- Damit belegt dieser Praxislauf keine vibrationsfreie Spitze im Aufwärmframe;
  ein screenshotfreier Messlauf auf der finalen Release-APK steht aus (siehe
  Offene Punkte).
- `call_us`: `ability` 12,2–42,9 µs, `touch` 36,8–278,8 µs (Mittel 95,5),
  `damage` 82,2–279,5 µs (Mittel 132,4), `bresche_break` 18,9–1245,8 µs
  (Mittel 162,1; erster Aufruf 1.245,8 µs), `flow_ready` 117,3 µs.

**Fluch-Symbole:** Alle vier Symbole erschienen im Gefecht derselben APK:
Fliege „Бляха-муха!“, Matrjoschka „Твою мать!“, Teufel „Чёрт побери!“ und
Tannenzweig „Да ёлки-палки!“. Volle 3200×1440-Screenshots:
`Docs/evidence/android-perf-20261224/curse_01_fliege.png` bis
`curse_04_tannenzweig.png`. Rohdaten, Auswertung und Treiber liegen im selben
Ordner (`INDEX.md`).

## Prüfungen

- **Editor- und Shipping-Build:** Teil des lokalen Release-Laufs; Shipping,
  Editor und BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3`).
- **UE-Automation `WS2.`:** 224/224 Success, 0 Fehlschläge, Exit 0
  (`Build/automation_1.1.66.log`).
- **Python:** 443 Tests OK, 2 übersprungen, Exit 0
  (`Build/unittest_1.1.66.log`).
- **Lokaler Release-Lauf:** Exit 0 und `RELEASE_ALL_LOCAL_OK` für 1.1.66
  (`Build/release_all_1.1.66_local.log`); Android-BuildCookRun `PASS`,
  Download-Budget `DOWNLOAD_SIZE_OK 1.1.66 apk_bytes=232591059
  budget_bytes=285000000 headroom_bytes=52408941` (eingebettete Spieldaten
  151.302.100 Bytes), Delta 1.1.65 → 1.1.66 `PASS` (6 geändert, 0 entfernt,
  96,5 MiB, 101.157.259 Bytes), Update-Simulation 1.1.65 → 1.1.66 `PASS`
  (Download 530.691.489 Bytes, 30 Einträge, Neustart ohne neue Anfrage).
- **Wächter:** `git diff --check` sauber; `package_windows_release.py
  --check-docs` endete mit `PASS` und `DOC_ARTIFACTS_OK`; `release_all.py
  --verify-only --version 1.1.65 --android-out C:/WS2-Android-1.1.65` endete
  mit `RELEASE_ALL_OK  verified published release v1.1.65`.

## Artefakte (lokal, Veröffentlichung ausstehend)

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.66-Windows-x64.zip` | 427.231.754 | `4E48A255CD021BE27D51EC7E7B7425A5DCF764CC0194B201758BDF646D30353C` |
| `WiesbadenSurvivors2-1.1.66-Android-arm64.apk` | 232.591.059 | `D4E84B5CEB83AD866B36DE80B7E95A707CE6BF37390646E9AF528D052FFA2500` |
| `WiesbadenSurvivors2-1.1.66-debug-symbols.zip` | 76.544.323 | `FB46AC0A0A08C083B1B3E3FFB1E74EC312D557D1593B546D52D3CA9F2EC91F50` |
| `WiesbadenSurvivors2-1.1.66-engine-extras.zip` | 21.828.121 | `91A4B00ED29F56BCBC2752C3F9E0F174E846DA2F46341577DDC68B1A22FDB798` |
| `WiesbadenSurvivors2-1.1.65-to-1.1.66-Windows-x64-delta.zip` | 101.157.259 | `E765B906F29FE5F00D81556BA8D98379833EB8C9B9750A64888CED8B7349BD9A` |

Die 1.1.66-APK hat Versionscode 83, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat. 1.1.65 bleibt das veröffentlichte `latest`; dessen
GitHub-Release-Body und `Docs/Release/v1.1.65/NOTIZEN.md` sind deckungsgleich
(LOD-Vertices, 1024er-Geräteprofil gegenüber 2048er-Cook) und
`release_all.py --verify-only --version 1.1.65` läuft durch.

## Offene Punkte

- **Finale 1.1.66-APK auf dem Gerät:** Der Praxislauf und die Screenshots
  stammen vom Shipping-Kandidaten mit identischem Code und gleicher
  Versionsnummer; die finale Release-APK wurde gebaut, konnte aber nicht mehr
  installiert und gemessen werden, weil das Poco F7 Pro USB- und WLAN-Kontakt
  verlor. `check_android_arm64_device.py` mit der finalen APK endete deshalb
  mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (`FAIL target: requested serial
  f030379a is not attached`; die APK-Identität 1.1.66/83, 232.591.059 Bytes,
  SHA-256 `d4e84b5c…ffa2500` war PASS; `Build/android_1.1.66_device/check.log`).
  Der finale Gerätelauf und `ANDROID_ARM64_ACCEPTANCE_OK` stehen bis zum
  erneuten Anschließen aus.
- **Sauberer Messlauf:** Die Rohdaten enthalten sechs Screenshots während des
  Gefechts und Touch-Tippserien; der Frame mit 244,8 ms bei 8,2 s enthält
  einen Touch-Puls an seinem Ende. Ein screenshotfreier Messlauf auf der
  finalen Release-APK fehlt deshalb.
- **Veröffentlichung 1.1.66:** Der Quellstand wird auf dem Branch
  `ws2/gamefeel-1.1.25-20261214` als Commit gesichert; Tag `v1.1.66`, Publish
  und `release_all.py --verify-only --version 1.1.66` stehen bis zur finalen
  Geräteabnahme aus.
- **Kein neues Verhalten:** Keine menschliche Spielprüfung mit 1.1.66, kein
  Soak-/Thermik-Lauf, kein durchgespielter In-App-Update-Weg auf dem Telefon;
  asynchrone Haptik nur auf dem Poco F7 Pro (Android 17) geprüft. Öffentlicher
  Relay-Server, LAN-Prüfung mit zwei echten Geräten und hörbare Abnahme bleiben
  offen; Runner `WS2-HP-UE59` ist offline.
