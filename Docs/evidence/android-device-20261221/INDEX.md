# Belege: Rang-9-Abnahme Android 1.1.54 (Branch-Build) am 21. Dezember 2026

Physisches Telefon `f030379a` (Poco F7 Pro, Modell `24117RK2CG`, Android 17 /
API 37, `arm64-v8a`, Display 3200×1440 im Querformat). Abgenommen wurde ein
frischer Android-Shipping-Build des Branch-Arbeitsstands (Version 1.1.54,
Versionscode 71, nicht veröffentlicht):

- APK: `C:/WS2-Android-1.1.54-rank9/WiesbadenSurvivors2-Android-arm64.apk`,
  262.072.635 Bytes, SHA-256
  `766baa12f4e584df4289f1962e462777a3f6e39e20bca117d3f030ff24ab2167`.
  `check_download_size.py --android-dir C:/WS2-Android-1.1.54-rank9` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=262072635 budget_bytes=285000000
  headroom_bytes=22927365`; Bau-Log
  `Build/rank9-device-20261221/package_android_rank9.log`
  (`Android BuildCookRun PASS`, `Android package verified`).

## Überblick

| Lauf | Skriptstand | Ordner | Ergebnis | Screenshots |
| --- | --- | --- | --- | --- |
| Lauf 3 (21.12.2026, ab 09:10) | finales Skript (kein `gfxinfo`-Fallback; `find_crash_hits` mit Wortgrenze) | `run3_final/` | `ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0, alle 13 Checks `true`, `errors=[]` | 9 (3 Skript, 6 eigene) |
| Lauf 2 (21.12.2026, ab 07:47), Historie | gehärtetes Skript vor dem Audit-Ausbau (Perf.json-Frische; `gfxinfo`-Fallback vorhanden, nie genutzt) | `run2_gehaertet/` | `ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0, alle 13 Checks `true`, `errors=[]` | 9 (3 Skript, 6 eigene) |
| Lauf 1 (21.12.2026, ab 06:49), Historie | Skript mit Perf.json-FPS-Quelle, vor der Härtung | Hauptordner dieses Verzeichnisses | `ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0 | 12 (3 Skript, 9 eigene) |

Die Dateien im Hauptordner sowie `shots/` und `phone/` gehören zu Lauf 1; Lauf 2
liegt in `run2_gehaertet/`, Lauf 3 in `run3_final/`. Zusammen 30 PNG (9 vom
Skript, 21 eigene Aufnahmen). Alle drei Läufe nutzen dieselbe Branch-APK 1.1.54
(71) mit SHA-256 `766baa12…2167`; der APK-Absatz oben gilt für alle. Der
Fehlversuch 1 von Lauf 3 (`ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED` durch fünf
Fehlalarme) liegt außerhalb der Belegzählung unter
`Build/rank9-device-20261221/run3_attempt1_false_positive/`.

## Lauf 3: 21. Dezember 2026, finales Skript (`run3_final/`)

Befehl (Exit 0, Berichtszeit 09:09:54 Ortszeit; kein Update-Test, die
Branch-APK war bereits installiert, `installed_hash` wurde geprüft):

```bash
py -3 Tools/check_android_arm64_device.py --serial f030379a \
  --apk C:/WS2-Android-1.1.54-rank9/WiesbadenSurvivors2-Android-arm64.apk \
  --observe-seconds 15 --duration-seconds 1800 --metrics-interval 10 \
  --screenshot-dir Docs/evidence/android-device-20261221/run3_final/shots \
  --screenshot-count 3 --screenshot-interval 5 \
  --logcat-out Docs/evidence/android-device-20261221/run3_final/logcat.txt \
  --json Docs/evidence/android-device-20261221/run3_final/acceptance.json
```

Ergebnis (`run3_final/acceptance.json`, `acceptance_run.log`):
**`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0**, alle Prüfungen `true` (`apk`,
`installed`, `version`, `installed_abi`, `installed_hash`, `force_stop`,
`start`, `crash_check`, `foreground`, `screenshots`, `soak`, `soak_metrics`,
`soak_crash`), `errors=[]`.

- APK: 1.1.54 (71), `arm64-v8a`, 262.072.635 Bytes, SHA-256 `766baa12…2167`;
  `installed_hash` = `766baa12…2167`. Paketdaten unverändert:
  `firstInstallTime=2026-12-09 19:53:40`, `lastUpdateTime=2026-12-21 06:49:51`,
  `dataDir=/data/user/0/de.wiesbadensurvivors.ws2`.
- Kaltstart: `Status: ok`, `TotalTime: 561` ms, `WaitTime: 564` ms,
  `GameActivity`; Vordergrund PID 27300, erstes Signal nach 0,25 s, 17,34 s
  beobachtet (9 Proben), kein Wechsel; Crash-Check 0 Treffer.
- Dauerlauf: 1800 s geplant, 2066,13 s gelaufen, 900 Vordergrund-/PID-Proben,
  181 Messproben, kein Vordergrundverlust, kein PID-Wechsel, keine
  Abfragefehler, 0 Crash-/ANR-Treffer, `missing_metrics=[]`.
- **FPS-Nachweis (finales Gate):** Jede der 181 Messproben speichert
  `perf_json_fps` und `perf_json_t`. 167 Proben zählten als FPS
  (`fps_source=perf_json`); bei keiner ist `t` gleich der Vorprobe. **Keine**
  gezählte Probe hat `fps_source=gfxinfo*`; `gfxinfo` blieb konstant 8
  HWUI-Frames. 14 Proben blieben ohne FPS: die erste Probe (Vergleichsbasis)
  und 13 Proben mit gegenüber der Vorprobe unverändertem `t`. Über alle 181
  Proben kamen 6 verschiedene `t`-Werte vor (Resets bei Neustarts).
- FPS-Werte (167): Minimum 28,2, Maximum 61,72, Mittel 45,2 (45,16), Median
  47,16 (`acceptance.json`: `fps_avg=45.2`, `fps_min=28.2`).
- Ablauf der Partie: Solo-Start ca. 09:11:00 (`EINZELSPIELER` → Figur
  bestätigen → `EINZELSPIELER STARTEN`, Leonidas, NEROBERG-ARENA, Welle 1);
  Automatik 09:11:21–09:45:05 mit 117 Neustarts nach `Runde verloren`, alle
  endeten in Welle 1; Ladehänger beim Start drückten `minFps` der kurzen Läufe
  bis auf 3,06 (eigene Reihe: 3,06–56,43). Die App blieb durchgehend im
  Vordergrund und ohne Crash.
- Eigener Mitschrieb `run3_final/perf_series.jsonl` (295 Zeilen: 176
  Perf.json-Proben 09:11:23–09:45:01, 117 `DEATH_RESTART`-Marken bis 09:44:49,
  `DRIVER_START` 09:11:21, `DRIVER_DONE` 09:45:05 mit `deaths=117`): `avgFps`
  28,2–62,17 (Mittel 44,69), 117 `t`-Rücksprünge, keine Folgeprobe mit
  unverändertem `t`.
- Speicher: PSS 473.553–605.689 kB; erste Probe 517.729 kB, letzte 591.801 kB.
- Wärme: Akkutemperatur 35,9–37,2 °C; Thermalstatus in allen 181 Proben 0;
  Sensorwerte wie zuvor (16 von 68 `mValue`-Einträgen gespeichert).
- `perf_before.json`: `Perf.json` vor dem Lauf (`t=158`, vom Fehlversuch 1).
  `perf_final.json` (Aufnahme nach dem Lauf): `t=28`, `avgFps=29,98`,
  `minFps=3,35`, Welle 1.
- Spielstände vor/nach dem Lauf (`saves_before.sha256`, `saves_after.sha256`):
  `WS2SoloRun.sav` und `WS2SoloRunBackup.sav` bytegleich; `WS2Profile.sav`
  geändert (`f1f1f93b…eeee` → `8c5d64ec…a0af`) durch die gespielten Runden.
- Gerät nach dem Lauf: Einstellungen unverändert (`accelerometer_rotation=1`,
  `user_rotation=0`, `pointer_location=0`), App per `am force-stop` beendet,
  kein PID, NovaLauncher im Vordergrund (`after_force_stop.txt`).
- Screenshots Lauf 3 (9 PNG, 3200×1440): `shots/ws2-01..03.png` (vom Skript;
  bytegleich mit `phone/01_title.png`, Titelbild mit `Version 1.1.54`); in
  `phone/`: `01_title.png`, `02_solo_lobby.png` (Solo-Lobby, Leonidas),
  `03_solo_confirm.png` (`ARENA NEROBERG-ARENA`, `SPIELMODUS
  EINZELSPIELER`), `04_run_start.png` (Welle 1, 36/110 LP, 16 Gegner, Elite
  `Spiegelgänger`), `soak_gameplay_01.png` (Welle 1, 116/119 LP, 17 s,
  5 Gegner, Elite `Spiegelgänger`), `soak_defeat.png` (`Runde verloren`,
  Welle 1, 4 besiegt, Level 1, `TODES-COACH Läufer-Nahkampf · 3 Schaden`,
  `Erneut spielen`).
- Weitere Dateien in `run3_final/`: `acceptance.json`,
  `acceptance_run.log`, `logcat.txt` (8.441 Zeilen), `perf_series.jsonl`,
  `perf_before.json`, `perf_final.json`, `package_before.txt`,
  `package_after.txt`, `battery_before.txt`, `battery_after.txt`,
  `saves_before.sha256`, `saves_after.sha256`, `adb_devices.txt`,
  `phone_settings_before.txt`, `phone_settings_after.txt`,
  `after_force_stop.txt`, `helpers/soak_drive_run3.py` (Steuerskript der
  Automatik; Original in `Build/rank9-device-20261221/`).
- **Fehlversuch 1 von Lauf 3** (08:32:53–09:07:53): Der Lauf selbst lief
  vollständig (181 Messproben, 163 `perf_json`-FPS, 0 `gfxinfo`-FPS, kein
  Crash), endete aber mit `ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED`: Fünf
  `ActivityManager: Slow operation: … startProcess: …`-Zeilen um 08:32:55
  (rund 1 s nach dem Kaltstart) trafen die Blocksuche über den Teilstring
  `Process: ` in `startProcess:`. Behoben in `find_crash_hits` (Wortgrenze vor
  `Process:`, `\bANR in\b`; Test
  `test_find_crash_hits_ignores_activity_manager_slow_startprocess`), danach
  bestand Lauf 3 (Versuch 2). Archiv:
  `Build/rank9-device-20261221/run3_attempt1_false_positive/` (nicht in den
  Screenshot-Zahlen enthalten).

## Lauf 2: 21. Dezember 2026, gehärtetes Skript vor dem Audit-Ausbau (`run2_gehaertet/`, Historie)

Befehl (Exit 0, Berichtszeit 07:47:08 Ortszeit; kein Update-Test, die
Branch-APK war aus Lauf 1 installiert, `installed_hash` wurde geprüft):

```bash
py -3 Tools/check_android_arm64_device.py --serial f030379a \
  --apk C:/WS2-Android-1.1.54-rank9/WiesbadenSurvivors2-Android-arm64.apk \
  --observe-seconds 15 --duration-seconds 1800 --metrics-interval 10 \
  --screenshot-dir Docs/evidence/android-device-20261221/run2_gehaertet/shots \
  --screenshot-count 3 --screenshot-interval 5 \
  --logcat-out Docs/evidence/android-device-20261221/run2_gehaertet/logcat.txt \
  --json Docs/evidence/android-device-20261221/run2_gehaertet/acceptance.json
```

Ergebnis (`run2_gehaertet/acceptance.json`, `acceptance_run.log`):
**`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0**, alle Prüfungen `true` (`apk`,
`installed`, `version`, `installed_abi`, `installed_hash`, `force_stop`,
`start`, `crash_check`, `foreground`, `screenshots`, `soak`, `soak_metrics`,
`soak_crash`), `errors=[]`.

- APK: 1.1.54 (71), `arm64-v8a`, 262.072.635 Bytes, SHA-256 `766baa12…2167`;
  `installed_hash` = `766baa12…2167`. Paketdaten unverändert:
  `firstInstallTime=2026-12-09 19:53:40`, `lastUpdateTime=2026-12-21 06:49:51`,
  `dataDir=/data/user/0/de.wiesbadensurvivors.ws2`.
- Kaltstart: `Status: ok`, `TotalTime: 575` ms, `WaitTime: 578` ms,
  `GameActivity`; Vordergrund PID 31526, erstes Signal nach 0,19 s, 17,29 s
  beobachtet (9 Proben), kein Wechsel; Crash-Check 0 Treffer.
- Dauerlauf: 1800 s geplant, 2041,66 s gelaufen, 900 Vordergrund-/PID-Proben,
  181 Messproben, kein Vordergrundverlust, kein PID-Wechsel, keine
  Abfragefehler, 0 Crash-/ANR-Treffer, `missing_metrics=[]`.
- **FPS-Nachweis (fortgeschriebene `Perf.json`):** Jede der 181 Messproben
  speichert `perf_json_fps` und `perf_json_t` (in Lauf 2 neu im Bericht). Das
  gehärtete Gate übernahm 167 Proben als FPS (`fps_source=perf_json`); bei
  keiner dieser 167 ist `t` gleich der Vorprobe, jeder Wert stammt also aus
  einer neu geschriebenen Datei. 14 Proben blieben ohne FPS: die erste Probe
  (Vergleichsbasis, `t=33`) und 13 Proben mit gegenüber der Vorprobe
  unverändertem `t`; das Gate verwarf sie, statt sie mitzuzählen. Über alle
  181 Proben kamen 27 verschiedene `t`-Werte vor (Resets bei Neustarts).
  `gfxinfo` zählte konstant 8 HWUI-Frames (Delta 0) und lieferte keine FPS.
- FPS-Werte (167): Minimum 28,2, Maximum 61,88, Mittel 54,6 (54,64), Median
  58,16 (`acceptance.json`: `fps_avg=54.6`, `fps_min=28.2`).
- Ablauf der Partie: Solo-Start ca. 07:48:40 (`EINZELSPIELER` → Figur
  bestätigen → `EINZELSPIELER STARTEN`, Leonidas, NEROBERG-ARENA, Welle 1);
  Automatik 07:49:06–08:17:26 mit 105 Neustarts nach `Runde verloren`, alle
  endeten in Welle 1; Ladehänger beim Start drückten `minFps` der kurzen
  Läufe bis auf 3,03 (eigene Reihe: 3,03–54,62). Die App blieb durchgehend im
  Vordergrund und ohne Crash.
- Eigener Mitschrieb `run2_gehaertet/perf_series.jsonl` (264 Zeilen: 157
  Perf.json-Proben 07:49:07–08:17:23, 105 `DEATH_RESTART`-Marken,
  `DRIVER_START` 07:49:06, `DRIVER_DONE` 08:17:26 mit `deaths=105`): `avgFps`
  28,2–61,88 (Mittel 55,43), 104 `t`-Rücksprünge, keine Folgeprobe mit
  unverändertem `t`.
- Speicher: PSS 486.433–619.346 kB; erste Probe 513.936 kB, letzte 591.386 kB.
- Wärme: Akkutemperatur 34,2–37,3 °C; Thermalstatus in allen 181 Proben 0;
  Sensorwerte wie in Lauf 1 (16 von 68 `mValue`-Einträgen gespeichert).
- `perf_before.json`: `Perf.json` vor dem Lauf (`t=43`, `avgFps=56,26`).
  `perf_final.json` (Aufnahme nach dem Lauf auf der Niederlagen-Karte):
  `t=298`, `avgFps=29,97`, `minFps=3,6`, Welle 1.
- Spielstände vor/nach dem Lauf (`saves_before.sha256`, `saves_after.sha256`):
  `WS2SoloRun.sav` und `WS2SoloRunBackup.sav` bytegleich; `WS2Profile.sav`
  geändert (`286e505a…2ab0` → `2778195a…fe78`) durch die gespielten Runden.
- Gerät nach dem Lauf: Einstellungen unverändert (`accelerometer_rotation=1`,
  `user_rotation=0`, `pointer_location=0`), App per `am force-stop` beendet,
  kein PID, NovaLauncher im Vordergrund (`after_force_stop.txt`).
- Screenshots Lauf 2 (9 PNG, 3200×1440): `shots/ws2-01..03.png` (vom Skript;
  bytegleich mit `phone/01_title.png`, Titelbild mit `Version 1.1.54`); in
  `phone/`: `01_title.png`, `02_solo_lobby.png` (Solo-Lobby, Leonidas),
  `03_solo_confirm.png` (`ARENA NEROBERG-ARENA`, `SPIELMODUS
  EINZELSPIELER`), `04_run_start.png` (Welle 1, 36/110 LP, 16 Gegner, Elite
  `Spiegelgänger`), `soak_gameplay_01.png` (Welle 1, 116/119 LP, 5 Gegner,
  Elite), `soak_defeat.png` (`Runde verloren`, Welle 1, 4 besiegt, Level 1,
  `TODES-COACH Schürfer-Nahkampf · 5 Schaden`, `Erneut spielen`).
- Weitere Dateien in `run2_gehaertet/`: `acceptance.json`,
  `acceptance_run.log`, `logcat.txt` (6.470 Zeilen), `perf_series.jsonl`,
  `perf_before.json`, `perf_final.json`, `package_before.txt`,
  `package_after.txt`, `battery_before.txt`, `battery_after.txt`,
  `saves_before.sha256`, `saves_after.sha256`, `adb_devices.txt`,
  `phone_settings_before.txt`, `phone_settings_after.txt`,
  `after_force_stop.txt`, `helpers/soak_drive_run2.py` (Steuerskript der
  Automatik; Original in `Build/rank9-device-20261221/`).

## Lauf 1: 21. Dezember 2026 früh, Skript vor der Gate-Härtung (Historie)

- Alt-APK für den Update-Test: veröffentlichte 1.1.53,
  `C:/WS2-Android-1.1.53-old/WiesbadenSurvivors2-1.1.53-Android-arm64.apk`,
  323.302.007 Bytes, SHA-256
  `b5cc0aed1f5e12201ae4dc37e4577b62d8a0521feff0255946c9f1e00669460b`.
- Befehl (Exit 0):

  ```bash
  py -3 Tools/check_android_arm64_device.py --serial f030379a \
    --apk C:/WS2-Android-1.1.54-rank9/WiesbadenSurvivors2-Android-arm64.apk \
    --update-from-apk C:/WS2-Android-1.1.53-old/WiesbadenSurvivors2-1.1.53-Android-arm64.apk \
    --observe-seconds 15 --duration-seconds 1800 --metrics-interval 10 \
    --screenshot-dir Docs/evidence/android-device-20261221/shots \
    --screenshot-count 3 --screenshot-interval 5 \
    --logcat-out Docs/evidence/android-device-20261221/logcat.txt \
    --json Docs/evidence/android-device-20261221/acceptance.json
  ```

### Ergebnis (Lauf 1)

**`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0** (`acceptance.json`,
`acceptance_run.log`). Alle Prüfungen `true`, `errors=[]`:

| Prüfung | Ergebnis |
| --- | --- |
| `apk` | 1.1.54 (71), `arm64-v8a`, 262.072.635 Bytes, SHA-256 `766baa12…2167` |
| `update` | 1.1.53 (70) → 1.1.54 (71), beide Installationen `Success`, Daten erhalten |
| `installed` / `version` / `installed_abi` | 1.1.54 (71), `primaryCpuAbi=arm64-v8a` |
| `installed_hash` | Geräte-`base.apk` = `766baa12…2167` (wie lokale Branch-APK) |
| `force_stop`, `start` | `Status: ok`, Kaltstart (`LaunchState: COLD`), `TotalTime: 611` ms, `WaitTime: 613` ms |
| `foreground` | `GameActivity`, PID 3756, erstes Vordergrund-Signal nach 0,12 s, 17,16 s beobachtet, 9 Proben, kein Wechsel |
| `crash_check` | 0 Treffer (`FATAL EXCEPTION`/ANR) im Beobachtungsfenster |
| `screenshots` | 3 PNG in `shots/` |
| `soak` | 1800 s geplant, 2036,7 s gelaufen, 900 Vordergrund-/PID-Proben, 181 Messproben (alle 10 s), kein Vordergrundverlust, kein PID-Wechsel, keine Abfragefehler |
| `soak_crash` | 0 Crash-/ANR-Treffer im gesamten Dauerlauf |
| `soak_metrics` | Speicher, Wärme und FPS vollständig (fehlende Werte: keine) |

### Update-Ablauf mit Alt-APK und Branch-APK

- `adb install -r -d` der 1.1.53: `Performing Streamed Install` / `Success`.
- `adb install -r` der Branch-1.1.54 darüber: `Success`.
- `firstInstallTime` vorher und nachher `2026-12-09 19:53:40`; `dataDir`
  vorher und nachher `/data/user/0/de.wiesbadensurvivors.ws2`;
  `lastUpdateTime` danach `2026-12-21 06:49:51`.
- Spielstände vor/nach dem Update (`saves_before_update.sha256`,
  `saves_after_update.sha256`): `WS2SoloRun.sav` (`e1e8a739…c254`) und
  `WS2SoloRunBackup.sav` (`f0eeaa9c…bc60`) bytegleich; `WS2Profile.sav` änderte
  sich (`782f197e…548d` → `eb85896e…c7b9`; die Vorher-Aufnahme lag noch während
  des laufenden Probelaufs). Der Titelbildschirm zeigte nach dem Update
  unverändert den Ladehinweis `Welle 5 · Leonidas · NEROBERG-ARENA` und
  `Version 1.1.54` (Screenshot `phone/02_title_after_update.png`).
- Der Ablauf prüft die Installation per `adb`; der In-App-Update-Weg
  (Hinweis, WLAN-Download, Speicherprüfung, Systemdialog) wurde nicht
  durchlaufen (offener Punkt).

### Dauerlauf Lauf 1 (30 min)

- Start 06:50:38 (Solo-Partie aus dem Titel: `EINZELSPIELER` → Figur
  bestätigen → `EINZELSPIELER STARTEN`, Leonidas, NEROBERG-ARENA, Welle 1).
  Die App blieb bis zum Ende des Laufs (ca. 07:24) im Vordergrund, PID 3756
  unverändert.
- **FPS (Skript, `fps_source=perf_json` in allen 181 Proben):** Minimum
  28,08, Maximum 61,43, Mittel 48,3, Median 54,7. Quelle ist die spieleigene
  Datei `Saved/WS2/Perf.json` (alle 5 s geschrieben, `avgFps` je Lauf).
- **Eigener Perf.json-Mitschnitt** (`perf_series.jsonl`, 190 Proben,
  06:52:31–07:26:11): In den 49 Proben vor dem Start der Automatik
  (06:52:31–07:00:37) lag `avgFps` bei 59,86–61,32 (Mittel 60,06). Darin
  liegen der erste Solo-Lauf (ab 06:50:38; die Niederlagen-Karte war um ca.
  06:54:30 zu sehen, `t` zählte auf der Karte bis 338 s um 06:56:16 weiter),
  ein manueller Neustart um 06:56:19 (`t` sprang von 338 auf 8) und die
  folgende Niederlagen-Karte. Die Ladehänger beim Run-Start drückten `minFps`
  des ersten Laufs auf 3,62–3,76. Ab 07:00:37 steuerte ein Automat die Partie
  (Feuern halten, Joystick-Wisch, nach `Runde verloren` Tipp auf
  `Erneut spielen`); bis 07:26:11 protokollierte er 94 Neustarts
  (`DEATH_RESTART`; zusammen mit dem manuellen Neustart 95 `t`-Rücksprünge).
  Die kurzen Runden endeten jeweils in Welle 1; ihre Rundendurchschnitte lagen
  zwischen 28,22 und 60,94 (Mittel 43,47), weil jeder Neustart Ladehänger
  enthält. Die App blieb auch dabei durchgehend im Vordergrund und ohne Crash.
- **Speicher:** PSS 516.397–606.259 kB (ca. 504–592 MiB); erste Probe
  564.940 kB, letzte Probe 597.358 kB.
- **Wärme:** Akkutemperatur 36,4–37,4 °C; Thermalstatus in allen 181 Proben
  0 (`NONE`); rohe HAL-Werte `mValue` 31,2–89,9. Das Gerät meldet 68
  `mValue`-Einträge; der Parser speichert die ersten 16 je Probe.
  Akkupegel 64 % vorher und nachher (Netzbetrieb).
- Crash-/ANR-Prüfung: 0 Treffer im Beobachtungsfenster und im Dauerlauf;
  `logcat.txt` ist der Auszug aus dem 15-s-Beobachtungsfenster.

### Skriptkorrekturen und Gate-Härtung (alle Läufe)

- **Shipping-Guard (Branch-Build):** Für den Shipping-Build des Branches
  mussten Dev-Getter und GameMode-Proof-Methoden in `WS2ReleaseUiProof.cpp`
  sowie das im Shipping nicht deklarierte `GetMobileRecipeCount()` in
  `WS2Hud.cpp` korrigiert werden. Geändert in
  `Source/WS2UI/Public/WS2Hud.h` (`GetMobileRecipeCount` aus dem
  Shipping-Guard verschoben), `Source/WS2UI/Private/WS2Hud.cpp`
  (`GetMobileRecipeNameForPage` shipping-guarded) und
  `Source/WS2Gameplay/Private/WS2ReleaseUiProof.cpp` (Mobile-Proof-Helfer und
  `TickMobileHudStateProof` shipping-guarded, Shipping-Stub). Danach lief der
  BuildCookRun durch (Log `Build/rank9-device-20261221/package_android_rank9.log`:
  `Result: Succeeded`, `Success - 0 error(s), 0 warning(s)`; ein Protokoll des
  fehlgeschlagenen Vorlaufs liegt nicht vor).
- **FPS-Quelle im Abnahmeskript:** Das Shipping-Build schreibt kein
  `WS2 PERF` in Logcat, und `dumpsys gfxinfo` zählte im Lauf nur HWUI-Frames
  (konstant 8 → Delta 0). `Tools/check_android_arm64_device.py` liest daher
  zusätzlich
  `files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/WS2/Perf.json`
  per `run-as` (nur wenn lesbar; Logcat `WS2 PERF` hat Vorrang) und setzt
  `fps_source=perf_json`. `gfxinfo`-Frames sind reine Informationsfelder und
  zählen nie als FPS. Nachgehärtet: Ein `Perf.json`-Wert zählt erst, wenn sich
  `t` gegenüber der Vorprobe geändert hat (die erste Probe ist nur
  Vergleichsbasis); eine eingefrorene `Perf.json` (gleiches `t`) gilt als
  fehlende FPS. Lauf 1 entstand mit der Perf.json-Fassung davor und speicherte
  `t` nicht im Bericht. Erwartung, nicht belegt: Die Nachhärtung hätte Lauf 1
  nach seiner eigenen Reihe (dort wechselt `t` bei jeder Folgeprobe, 95
  Rücksprünge auf 190 Zeilen) ebenfalls bestanden; nur die erste Probe wäre
  Vergleichsbasis geblieben. Lauf 2 lief mit der gehärteten Fassung vor dem
  Audit-Ausbau durch (14 ungezählte Proben: Vergleichsbasis und 13-mal
  unverändertes `t`; `gfxinfo` konstant 8, nie als FPS genutzt). Dass ein
  veraltetes `Perf.json` auch bei laufendem HWUI-Zähler nicht als FPS
  durchgeht, sichert seit dem Audit der Verzicht auf den `gfxinfo`-Fallback.
  Lauf 3 lief mit der finalen Fassung durch: 167 `perf_json`-Proben, 0
  `gfxinfo`-Proben.
- **Crash-Fehlalarm:** Der erste Abnahmeversuch brach mit
  `ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED` ab, weil Xiaomis `SmartPower`-Zeile
  `de.wiesbadensurvivors.ws2/10681(0): died->visible(381ms)` als „died"
  gewertet wurde. `find_crash_hits` verlangt jetzt eine Prozess-Todes- oder
  Crash-Aussage (`Process <pkg> ... has died/died/crashed`, `has died`,
  `app crash`, `crash(ed)`) und ignoriert Zustandsübergänge wie
  `died->visible`. Der erste Versuch liegt in
  `Build/rank9-device-20261221/attempt1_false_positive/`.
- **Zweiter Crash-Fehlalarm (Lauf 3, Versuch 1):** Fünf
  `ActivityManager: Slow operation: … startProcess: …`-Zeilen rund 1 s nach
  dem Kaltstart galten als Crash, weil die Blocksuche `"Process: "` als
  Teilstring von `startProcess:` traf und die Paketzeile im Umfeld lag.
  `find_crash_hits` verlangt jetzt eine Wortgrenze vor `Process:` und
  `\bANR in\b`; Test
  `test_find_crash_hits_ignores_activity_manager_slow_startprocess`.
  Archiv: `Build/rank9-device-20261221/run3_attempt1_false_positive/`;
  Versuch 2 bestand mit `ANDROID_ARM64_ACCEPTANCE_OK`. Nach demselben Audit
  weiter gehärtet: Ein Crash-Block mit `Process: <anderes Paket>` zählt nur
  für dieses Paket (fremde App-Crashes im Umfeld lösen keinen Treffer mehr
  aus), und native Tombstones (`>>> <pkg> <<<` samt vorheriger
  `Fatal signal`-Zeile) werden erkannt. Lauf 3 lief mit dem Stand davor; sein
  `logcat.txt` und die übrigen Beleg-Logs ergeben mit dem aktuellen Matcher
  ebenfalls 0 Treffer.
- Tests: `py -3 Tools/test_check_android_arm64_device.py` → **40 Tests OK**
  (neu: `parse_perf_json`,
  `test_soak_reads_game_fps_from_perf_json_when_logcat_has_none`,
  `test_soak_rejects_frozen_perf_json_and_constant_gfxinfo`,
  `test_soak_rejects_stale_perf_json_even_with_animating_gfxinfo`,
  `test_soak_rejects_repeated_perf_json_t_then_accepts_change`,
  `test_find_crash_hits_detects_process_death_but_ignores_smartpower_state`,
  `test_find_crash_hits_ignores_activity_manager_slow_startprocess`,
  `test_find_crash_hits_ignores_other_app_crash_with_package_in_window`,
  `test_find_crash_hits_detects_native_tombstone_for_package`).
  Der Positivtest prüft, dass die erste Probe Vergleichsbasis bleibt und erst
  die Probe mit geändertem `t` als `perf_json`-FPS zählt; ein weiterer Test
  belegt, dass ein veraltetes `Perf.json` auch bei steigendem `gfxinfo`-Zähler
  als fehlende FPS endet.

### Screenshots (Lauf 1, 12 PNG)

`shots/` (vom Abnahmeskript, PNG 3200×1440):

- `ws2-01.png`: Titel nach dem Update (`Version 1.1.54`, Ladehinweis
  `Welle 5 · Leonidas · NEROBERG-ARENA`).
- `ws2-02.png`: Titel, gleicher Stand.
- `ws2-03.png`: Solo-Lobby `EINZELSPIELER · FIGUR UND ARENA WÄHLEN`
  (Leonidas, Figurenseite 1).

`phone/` (eigene Aufnahmen, PNG 3200×1440):

- `01_title_before_update.png`: Titel mit Branch-APK vor dem Update-Test
  (Ladehinweis `Welle 5 · Leonidas · NEROBERG-ARENA`).
- `02_title_after_update.png`: Titel nach 1.1.53 → 1.1.54, gleicher
  Ladehinweis, `Version 1.1.54`.
- `03_solo_lobby.png`: `EINZELSPIELER`, Figur Leonidas, `Waffenfusion · AN`
  war im Titel aktiv.
- `04_solo_confirm.png`: Figur bestätigt, `ARENA NEROBERG-ARENA`,
  `SPIELMODUS EINZELSPIELER`, Knopf `EINZELSPIELER STARTEN`.
- `05_run_start.png`: laufende Welle 1 mit HUD (LP, Flow, Gegner, Material),
  Touch-Steuerung (Joystick, Wischen, `Vorwärts/Links/Rechts/Rückwärts`,
  `L Ausweichen`, `X Fähigkeit`, `A Feuern`, `B Schießen`, `R Neuladen`,
  `Y`, `Menü`).
- `soak_gameplay_01.png`: Welle 1, 119/119 LP, 5 Gegner, Elite `Spiegelgänger`.
- `soak_gameplay_02.png`: Welle 1, 53/110 LP, 12 Gegner, Kampf am Elite
  (`BESIEGT 2`).
- `soak_gameplay_03.png`: Welle 1, 119/119 LP, 17 s.
- `soak_defeat.png`: `Runde verloren` (Welle 1, 3 besiegt, Level 1,
  `TODES-COACH`, Knöpfe `Erneut spielen` / `Zum Hauptmenü`).

### Weitere Dateien (Lauf 1)

- `acceptance.json`, `acceptance_run.log`: Bericht und Konsolenausgabe des
  Abnahmeskripts (Exit 0).
- `logcat.txt`: Logcat-Auszug aus dem Beobachtungsfenster.
- `perf_series.jsonl`: Perf.json-Proben mit Zeitstempel und
  `DEATH_RESTART`-Marken der Steuerung.
- `perf_final.json`: letzte Perf.json auf dem Telefon (t=43 s, avgFps 56,26,
  minFps 3,07, Welle 1, `cpu=24117RK2CG`, `gpu=Adreno (TM) 750`).
- `package_before_update.txt`, `package_after_update_and_soak.txt`:
  Paketdaten vor dem Update und nach dem Dauerlauf.
- `saves_before_update.sha256`, `saves_after_update.sha256`,
  `saves_before_update.ls.txt`: Spielstand-Prüfsummen.
- `adb_devices.txt`, `navigate.log`, `phone_settings_before.txt`,
  `phone_settings_after.txt`, `after_force_stop.txt`: Gerät, Menüsteuerung,
  Telefoneinstellungen (Autodrehung wieder `1`, `user_rotation=0`,
  `pointer_location=0`; `stay_on_while_plugged_in=15` unverändert) und Zustand
  nach dem Beenden (Launcher im Vordergrund).
- Steuer-/Hilfsskripte und Protokolle: `Build/rank9-device-20261221/`
  (`navigate_to_run.sh`, `soak_drive.sh`, `soak_drive2.py`,
  `acceptance_run.log`, `perf_series.jsonl`, `attempt1_false_positive/`).
  Kopien der drei Skripte liegen in `helpers/` (geräte-/rechnerspezifische
  Pfade, nicht als Repo-Werkzeug gedacht).

## Offene Punkte

- **Geraetegebundene Punkte:** Erledigt und belegt sind der `fused-held-*`-Proof
  auf dem Telefon (22. Dezember 2026 23:58), die Nachpruefung der Layout-Fixes
  am Geraet, der Logcat-Abschluss (Kaltstart nur mit APK-Kommandozeile) und
  das Zuruecksetzen der Telefoneinstellungen (22./23. Dezember 2026); Belege:
  `Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md` und
  `Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`.
  Geraetegebunden offen bleibt nur das In-App-Update. Status an der einen
  Stelle `Docs/evidence/phone-abnahme-20261221/INDEX.md` unter
  `Offene Punkte (Stand 23. Dezember 2026)`. Haptik mit `USAGE_GAME`, der
  LAN-Koop mit Windows-Gast und die Sichtpruefung der Figuren- und
  Fused-Texturen (inklusive der drei gehaltenen Dart-Modelle) sind belegt.
- **Menschliche Testrunde** (Rang 1) bleibt offen. Die automatisierte
  Steuerung hielt keine Runde ueber Welle 1 hinaus am Leben (Lauf 1: 94, Lauf 2:
  105, Lauf 3: 117 kurze Neustarts, jeweils in Welle 1); das ist keine
  Spielbarkeits-Abnahme.
- **Nur ein Gerät:** Poco F7 Pro (Adreno 750, Android 17); keine Aussage ueber
  andere ARM64-Geraete.
- **Nicht gesichtete Ansichten:** Optionen, Shop, Fusion, Level-up und
  Pause wurden in keinem der drei Laufe auf dem Telefon geöffnet; gesichtet
  sind Titel, Solo-Lobby, Solo-Bestaetigung, Spielstart, Gameplay und
  Niederlagen-Karte.
