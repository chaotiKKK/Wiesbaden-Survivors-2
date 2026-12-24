# Android-Praxislauf 1.1.66 (Shipping-Kandidat, Poco F7 Pro)

Stand 24. Dezember 2026. Dieser Ordner dokumentiert einen echten Gefechtslauf
der 1.1.66-Shipping-APK auf dem Poco F7 Pro (`f030379a`, Modell `24117RK2CG`,
Android 17/API 37, arm64-v8a, 3200×1440) mit Frame-Zeit- und
Haptik-Aufzeichnung sowie die vier Fluch-Symbol-Screenshots. **Es ist kein
sauberer, screenshotfreier Messlauf und nicht die finale Release-APK.**

## Build und Herkunft der Rohdaten

- **APK:** Shipping-Kandidat 1.1.66 (Versionscode 83), Paket
  `de.wiesbadensurvivors.ws2`,
  `C:/WS2-Android-1.1.66-cand2/WiesbadenSurvivors2-Android-arm64.apk`,
  232.591.535 Bytes, SHA-256
  `BAC3891AEF97AECE4FC398C30CE114B57DB17AC3E779DB5A669A8B018C65A6FF`. Der
  Kandidat entstand aus demselben Code wie die finale 1.1.66-Release-APK
  (`C:/WS2-Android-1.1.66/...`, 232.591.059 Bytes); danach wurden nur der
  eingebettete „Was ist neu“-Text und die Update-Notiz umformuliert.
- **Rohdaten:** `perf_frames.csv` und `perf_haptics.csv` sind der Lauf
  `python Build/ws2_drive.py practice --out Build/practice2 --seconds 70`
  (Log: `drive_candidate.log`). Dieser Lauf war ein Übungslauf mit
  **sechs Screenshots der Fluchblasen während des Gefechts** (cast_1 bis
  cast_6, davon sechs volle `screencap`-Aufnahmen samt Vorschaubildern auf dem
  Host) und Touch-Tippserien; diese Zusatzlast kann Frame-Zeiten beeinflussen.
  Ein screenshotfreier Messlauf war geplant, konnte aber nicht mehr gefahren
  werden, weil das Poco F7 Pro danach USB- und WLAN-Verbindung verlor.
- **Messkonfiguration:** interne
  `Saved/Config/Android/GameUserSettings.ini` mit
  `[WS2.Performance] FrameTrace=True` (Shipping ignoriert externe
  `Saved`-Pfade; per `run-as` geprüft). Ohne diesen Schlüssel ist die
  Aufzeichnung aus.
- **Ablauf des Laufs:** Echter Kaltstart der Shipping-APK, ADB-Touch-Navigation
  EINZELSPIELER → GROXS → FIGUR BESTÄTIGEN → EINZELSPIELER STARTEN
  (Neroberg), Kiting per gehaltenen D-Pad-Eingaben, Fähigkeit per X-Tipp,
  Touch-Tippserien auf „A Feuern“, Shop mit „Fertig“.

## Zeitvertrag der Aufzeichnung

- `perf_frames.csv`: `time_sec` ist der Sample-Zeitpunkt am Anfang von
  `AWS2GameMode::Tick`; `frame_ms` ist die Dauer seit dem vorherigen Sample.
  Die Zeile `(t, ms)` beschreibt damit das Arbeitsintervall `[t - ms, t]`.
- `perf_haptics.csv`: `time_sec` ist der Zeitpunkt des Haptikaufrufs
  (`FPlatformTime::Seconds()` in `WS2Haptics::Trigger`/`TriggerTouch`). Ein
  Puls wird dem Frame zugeordnet, dessen Intervall `[t - ms, t]` seinen
  Zeitstempel enthält (erste Zeile mit `time_sec >= T`, mit
  `t - ms <= T <= t`). `analyze_perf.py` sortiert beide Dateien vorher nach
  Zeit, weil die asynchronen Schreibblöcke des Recorders in beliebiger
  Reihenfolge im Rohfile landen können.
- Pulse, die nicht in aktiven Kampfframes liegen (`run=1`, `finished=0`,
  `shop=0`), werden getrennt gezählt und nicht für die Kampftabelle benutzt.

## Ergebnis des Praxislaufs (mit Screenshot-Zusatzlast)

Aktiver Kampf: 4083 Frames über 81,03 s, Wellen 1, 2 und Anfang von Welle 3.
128 Haptikpulse im aktiven Kampf: `bresche_break` 55, `touch` 48, `ability` 4,
`damage` 20, `flow_ready` 1. Vier weitere Pulse liegen in Shop-/Übergangsframes
(`weapon_upgrade` 2, `level_up` 1, `damage` 1).

Kernphase nach 10 s Aufwärmzeit (3508 Frames; 116 Pulse in 112 Pulse-Frames):

| Gruppe | Frames | avg | p50 | p95 | p99 | Max | >20 ms | >33,3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Pulse-Frames (Puls im Frame-Intervall) | 112 | 16,573 ms | 16,862 ms | 18,787 ms | 19,591 ms | 22,977 ms | 1 | 0 |
| Kern-Frames ohne Haptikaufruf | 3396 | 16,639 ms | 16,654 ms | 18,239 ms | 19,700 ms | 52,397 ms | 28 | 2 |
| 1-s-Fenster mit ≥3 Pulsen | 962 (16 Fenster) | 16,633 ms | 16,662 ms | 18,161 ms | 19,621 ms | 22,977 ms | 8 | 0 |
| 1-s-Fenster ohne Puls | 381 (10 Fenster) | 16,690 ms | 16,745 ms | 18,151 ms | 20,089 ms | 22,831 ms | 4 | 0 |

- Die Kernphase zeigt keinen Pulse-Frame über 33 ms; der größte Pulse-Frame
  misst 22,977 ms (Touch-Puls bei 39,64 s in Welle 2, 18 lebende Gegner).
- Die zwei Kern-Spitzen über 33 ms liegen in Welle 3 (52,397 ms bei 69,23 s
  und 43,015 ms bei 69,27 s, je 7 lebende Gegner); in beiden Frames läuft
  kein Haptikaufruf.
- **Aufwärmphase (erste 10 s, 575 Frames):** avg 17,441 ms, p95 18,602 ms,
  Max 258,010 ms. Spitzen: 258,010 ms bei 1,25 s (kein Puls im Frame),
  244,837 ms bei 8,216 s, 73,105 ms bei 0,07 s und 41,621 ms bei 0,0 s.
  Der 244,837-ms-Frame **enthält** den Touch-Puls bei 8,216 s (Puls 0,774 ms
  vor dem Sample-Zeitpunkt, `call_us` rund 100 µs). Dieser Frame ist der
  einzige Pulse-Frame über 33 ms im gesamten Lauf; der Lauf hatte zu diesem
  Zeitpunkt zusätzlich eine Touch-Tippserie und Screenshot-Zusatzlast. Eine
  kausale Zuordnung ist damit nicht belegt; ein screenshotfreier Lauf fehlt.
- **Alle Spitzen >33 ms im aktiven Kampf:** 6; davon 1 Pulse-Frame (der
  Aufwärmframe bei 8,216 s) und 5 ohne Haptikaufruf.
- **`call_us` (Dauer des JNI-Aufrufs auf der Spielseite):** `ability`
  12,2–42,9 µs, `touch` 36,8–278,8 µs (Mittel 95,5), `damage` 82,2–279,5 µs
  (Mittel 132,4), `bresche_break` 18,9–1245,8 µs (Mittel 162,1; erster Aufruf
  1.245,8 µs), `flow_ready` 117,3 µs.

## Fluch-Symbole (gleicher Lauf)

Alle vier Fluch-Symbole erschienen im echten Gefecht der Shipping-APK als
gelb-schwarze Sprechblase mit HUD „GROXS“:

| Symbol | Text | Screenshot |
| --- | --- | --- |
| Fliege | „Бляха-муха!“ | `curse_01_fliege.png` |
| Matrjoschka | „Твою мать!“ | `curse_02_matrjoschka.png` |
| Teufel | „Чёрт побери!“ | `curse_03_teufel.png` |
| Tannenzweig | „Да ёлки-палки!“ | `curse_04_tannenzweig.png` |

Die PNGs sind volle 3200×1440-Aufnahmen; die gleichnamigen JPGs zeigen den
Ausschnitt um die Sprechblase.

## Dateien

- `perf_frames.csv`, `perf_haptics.csv` – Rohdaten des Praxislaufs (Welle 1–3).
- `analysis.json`, `analysis.txt` – Auswertung mit `analyze_perf.py`
  (Frame-Zuordnung per Intervall-Containment, sortierte Rohdaten).
- `ws2_drive.py`, `analyze_perf.py` – Treiber und Auswerteskript.
- `drive_candidate.log` – Ablaufprotokoll des Laufs (zeigt die sechs
  Screenshots und die Tippserien).
- `curse_*.png`, `curse_*.jpg` – Sichtbelege der vier Fluch-Symbole.

## Grenze

1. Die Rohdaten enthalten Screenshot- und Zusatzlast und sind kein sauberer
   Messlauf.
2. Die finale Release-APK
   (`C:/WS2-Android-1.1.66/WiesbadenSurvivors2-Android-arm64.apk`,
   232.591.059 Bytes, SHA-256
   `D4E84B5CEB83AD866B36DE80B7E95A707CE6BF37390646E9AF528D052FFA2500`) wurde
   gebaut, aber nicht mehr auf dem Gerät installiert: Das Poco F7 Pro verlor
   während des lokalen Release-Builds USB- und WLAN-Verbindung (`adb devices`
   leer, kein PnP-Gerät mit `VID_2717`/`VID_18D1`; `adb kill-server/start-server`,
   `adb reconnect`, `pnputil /scan-devices` ohne Erfolg). Der finale
   Gerätelauf, ein screenshotfreier Messlauf und `check_android_arm64_device.py`
   (`ANDROID_ARM64_ACCEPTANCE_OK` für 1.1.66/83) stehen aus; der Check endete
   mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (`FAIL target: requested serial
   f030379a is not attached`; APK-Identität PASS, `Build/android_1.1.66_device/check.log`).
