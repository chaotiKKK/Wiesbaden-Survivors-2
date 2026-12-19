# Android-Geräteprüfung 1.1.48 — Poco `f030379a`

Stand 19. Dezember 2026, 13:45 MEZ. Gerät: Poco F7 Pro (`f030379a`, Modell
`24117RK2CG`, Android 17 / API 37, ABI `arm64-v8a`, physisch 1440×3200,
Override-Dichte 480). Paket `de.wiesbadensurvivors.ws2`, APK
`Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` (323.181.171 Bytes,
SHA-256 `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`).

## Ergebnis

**Teilweise ausgeführt; das Gerät ist seit der Installation vom USB
getrennt.** Belegt sind Geräteerkennung, APK-Identität, eine erfolgreiche
Installation per `adb install -r` (`Success`) und der Nachweis, dass der
geschärfte Abnahmecheck ohne Gerät korrekt mit
`ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1) endet. Nicht belegt sind weiterhin
die Versionsabfrage nach der Installation (`versionName=1.1.48`,
`versionCode=65`), der Hash des installierten APK, der reale App-Start, der
Vordergrund-/Crash-Nachweis und die manuelle Sichtprüfung auf dem Telefon.

Das Abnahmeskript `Tools/check_android_arm64_device.py` wurde am 19. Dezember
2026 geschärft: Es meldet `ANDROID_ARM64_ACCEPTANCE_OK` (Exit 0) nur noch,
wenn Gerät, lokale APK, installierte Version/Code/ABI, installierter
APK-SHA256, ein realer Kaltstart (`am force-stop`, `am start -W`), ein
15-Sekunden-Vordergrundfenster mit stabilem Prozess und ein leeres
Crash-/ANR-Fenster nachgewiesen sind. Der früher dokumentierte Lauf mit
`ANDROID_ARM64_ACCEPTANCE_OK` (vor der Installation) stammt vom damaligen
read-only Skriptstand und ist **kein** Installations- oder Startnachweis.

## Ausgangsstand auf dem Gerät (vor Installation)

`adb -s f030379a shell dumpsys package de.wiesbadensurvivors.ws2`:

- `versionName=1.1.46`, `versionCode=63 minSdk=26 targetSdk=36`
- `primaryCpuAbi=arm64-v8a`
- `firstInstallTime=2026-12-09 19:53:40`, `lastUpdateTime=2026-12-19 00:48:49`

Geräteeigenschaften: Android 17, API 37, `arm64-v8a`, kein
`ro.dalvik.vm.native.bridge` (`0`), kein Emulator. Belege:
[package_before_1.1.48.txt](package_before_1.1.48.txt),
[device_props_1.1.48.txt](device_props_1.1.48.txt),
[adb_devices_before_1.1.48.txt](adb_devices_before_1.1.48.txt).

## Historischer Geräte-/APK-Check vor Installation (alter Skriptstand)

Dieser Lauf nutzte die frühere read-only Version von
`Tools/check_android_arm64_device.py`. Sie prüfte nur Gerät und APK-Datei und
konnte mit `ANDROID_ARM64_ACCEPTANCE_OK` enden, ohne Installation oder Start
zu prüfen. Der Lauf ist als historischer Ausgangsbeleg erhalten; die aktuelle
Skriptversion verlangt die vollständige Nachweiskette.

```bash
python Tools/check_android_arm64_device.py \
  --apk Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk \
  --json Build/android_1.1.48_device/device_check_pre.json
```

Ergebnis damals (Exit 0):

```text
PASS f030379a: hardware-arm64 (model=24117RK2CG api=37 abi=arm64-v8a abi-list=arm64-v8a bridge=0)
PASS apk: de.wiesbadensurvivors.ws2 1.1.48 (65) minSdk=26 targetSdk=36 native=arm64-v8a 323181171 bytes sha256=861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6
PASS target: physical ARM64 device attached: f030379a
ANDROID_ARM64_ACCEPTANCE_OK
```

Belege: [device_check_pre_1.1.48.txt](device_check_pre_1.1.48.txt),
[device_check_pre_1.1.48.json](device_check_pre_1.1.48.json),
[android_arm64_device.log](../../Release/v1.1.48/evidence/traces/android_arm64_device.log).

## Geschärfter Abnahmecheck (aktueller Skriptstand)

`python Tools/check_android_arm64_device.py` ist der einzige vollständige
physische ARM64-Abnahmecheck. Standardmäßig erwartet er die veröffentlichte
APK `Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` und damit
`versionName=1.1.48`, `versionCode=65` sowie den Hash
`861a92a1701682b841bb2e2ff7a051b02071c773ceba2e2267c218f1ac038ce6`.

Ablauf und Nachweise:

1. Physikalisches, nicht übersetztes `arm64-v8a`-Gerät (kein Emulator, keine
   NDK-/Houdini-Translation) auswählen; mehrere Geräte brauchen `--serial`.
2. Lokale APK-Identität prüfen: Paket, Version 1.1.48 (65), `arm64-v8a`,
   minSdk 26, targetSdk 36, Größe und SHA-256.
3. Installierte App per `dumpsys package de.wiesbadensurvivors.ws2` prüfen:
   `versionName=1.1.48`, `versionCode=65`, `primaryCpuAbi=arm64-v8a`.
4. Installierten APK-Pfad per `pm path` auflösen und den SHA-256 auf dem
   Gerät per `sha256sum` mit der veröffentlichten APK vergleichen. Ohne
   Vergleichshash (z. B. `--apk none` ohne `--expected-sha256`) gibt es kein
   PASS (`ANDROID_ARM64_ACCEPTANCE_HASH_NOT_VERIFIED`).
5. Die App per `am force-stop` stoppen, `logcat -c` leeren und per
   `am start -W -n de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity`
   kalt starten. `Status: ok`, Startzeitpunkt und Aktivität werden gespeichert.
6. 15 Sekunden (Standard, `--observe-seconds`) alle 2 Sekunden Vordergrund-
   Aktivität (`topResumedActivity`/`mResumedActivity`) und PID prüfen. Die App
   muss durchgehend im Vordergrund bleiben; ein PID-Wechsel, Prozessende oder
   Verlassen des Vordergrunds führt zu `..._NOT_STABLE` bzw. `..._CRASH_DETECTED`.
7. Logcat und Crash-Buffer nach dem Beobachtungsfenster auf `FATAL EXCEPTION`
   oder `ANR in de.wiesbadensurvivors.ws2` prüfen.

Differenzierte Urteile (alle Nicht-OK-Fälle: Exit 1, kein PASS):

| Urteil | Bedeutung |
| --- | --- |
| `ANDROID_ARM64_ACCEPTANCE_OK` | Nur Exit 0; alle Nachweise oben sind vorhanden. |
| `ANDROID_ARM64_ACCEPTANCE_BLOCKED` | Kein physisches ARM64-Gerät, nicht verbunden/entsperrt, mehrere Geräte ohne `--serial` oder Wunsch-Serial fehlt. |
| `ANDROID_ARM64_ACCEPTANCE_EMULATOR_ONLY` | Nur ein Emulator gefunden; keine physische Abnahme. |
| `ANDROID_ARM64_ACCEPTANCE_APK_FAILED` | Lokale APK fehlt, falsche Version/Code/ABI oder Hash passt nicht zur Erwartung. |
| `ANDROID_ARM64_ACCEPTANCE_APP_NOT_INSTALLED` | Paket fehlt oder `dumpsys package` liefert keine Version. |
| `ANDROID_ARM64_ACCEPTANCE_VERSION_MISMATCH` | Installierte Version/Code ist nicht 1.1.48 (65). |
| `ANDROID_ARM64_ACCEPTANCE_ABI_MISMATCH` | Installiertes `primaryCpuAbi` ist nicht `arm64-v8a`. |
| `ANDROID_ARM64_ACCEPTANCE_HASH_FAILED` / `..._HASH_MISMATCH` | Hash auf dem Gerät nicht lesbar bzw. verschieden zur veröffentlichten APK. |
| `ANDROID_ARM64_ACCEPTANCE_HASH_NOT_VERIFIED` | Kein Vergleichshash vorhanden; kein vollständiges PASS. |
| `ANDROID_ARM64_ACCEPTANCE_DEVICE_QUERY_FAILED` | Geräteabfrage (`dumpsys`/`pm`/PID/Vordergrund) schlug fehl. |
| `ANDROID_ARM64_ACCEPTANCE_LOGCAT_FAILED` / `..._CRASH_CHECK_FAILED` | Crash-/ANR-Fenster konnte nicht sauber aufgesetzt oder gelesen werden. |
| `ANDROID_ARM64_ACCEPTANCE_START_FAILED` | `am force-stop` oder `am start -W` schlug fehl bzw. `Status` war nicht `ok`. |
| `ANDROID_ARM64_ACCEPTANCE_NOT_FOREGROUND` | App erreichte innerhalb des Start-Timeouts keinen Vordergrund. |
| `ANDROID_ARM64_ACCEPTANCE_NOT_STABLE` | App verließ den Vordergrund oder PID wechselte im Beobachtungsfenster. |
| `ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED` | `FATAL EXCEPTION`/ANR für das Paket im Crash-/Logcat-Fenster gefunden. |

Vertragstests: `python -m unittest Tools.test_check_android_arm64_device -v`
→ 22 Tests OK (Exit 0), inklusive PASS nur mit Version/Hash/Start/Vordergrund/
keinem Crash sowie Fehlerfälle für fehlendes Gerät, alte Version, falsche ABI,
Hash-Abweichung, Startfehler, Vordergrundverlust, PID-Wechsel, Crash/ANR und
fehlenden Vergleichshash. Beleg:
[acceptance_tests_1.1.48.txt](acceptance_tests_1.1.48.txt) und
[android_arm64_acceptance_tests.log](../../Release/v1.1.48/evidence/traces/android_arm64_acceptance_tests.log).

Realer Lauf ohne Gerät am 19. Dezember 2026, 13:45 MEZ (APK-Identität PASS,
danach Blocker, Exit 1):

```text
ANDROID_ARM64_DEVICE_CHECK adb=C:\Users\HP\AppData\Local\Android\Sdk\platform-tools\adb.exe
PASS apk: de.wiesbadensurvivors.ws2 1.1.48 (65) minSdk=26 targetSdk=36 native=arm64-v8a 323181171 bytes sha256=861a92a1701682b841bb2e2ff7a051b02071c773ceba2e2267c218f1ac038ce6
FAIL target: no physical ARM64 device attached (adb devices returned 0 device(s))
INFO next: connect/unlock the physical ARM64 phone over USB and verify it with 'adb devices -l'
ANDROID_ARM64_ACCEPTANCE_BLOCKED
exit_code=1
```

Belege: [acceptance_no_device_1.1.48.txt](acceptance_no_device_1.1.48.txt),
[acceptance_no_device_1.1.48.json](acceptance_no_device_1.1.48.json),
[android_arm64_acceptance_no_device.log](../../Release/v1.1.48/evidence/traces/android_arm64_acceptance_no_device.log).

## Installation 1.1.48

Befehl:

```bash
adb -s f030379a install -r Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk
```

Ausgabe (Exit 0, 14 Sekunden):

```text
Performing Streamed Install
Success
```

Beleg: [install_1.1.48.txt](install_1.1.48.txt).

## Verbindungsabbruch und Blocker

Unmittelbar nach dem Installationslauf war das Telefon nicht mehr am USB-Bus
enumeriert:

- `adb devices -l` lieferte eine leere Geräteliste.
- Windows-PnP führte die bekannten Poco-/ADB-Instanzen
  (`USB\VID_2717&PID_FF48\F030379A`, `VID_18D1&PID_4E11\F030379A`) nur noch
  mit `Present=False`.
- Das Telefon war im WLAN weiter per Ping erreichbar (`192.168.1.157`),
  aber `adb connect 192.168.1.157:5555` wurde abgelehnt
  (`Verbindung verweigert`, Fehler 10061); kabelloses Debugging ist nicht
  aktiv. Ein ADB-Server-Neustart und neun Abfragen über 45 Sekunden änderten
  nichts. Ein ADB-Watcher lief vom 19. Dezember 2026, 13:20:57 bis
  13:31:22 MEZ (Abfrage alle 5 s) und fand kein Gerät.
- Erneute Anschlussversuche am 19. Dezember 2026 um 13:33, 13:43 und 13:45
  MEZ: `adb devices -l` weiter leer, `adb connect 192.168.1.157:5555` weiter
  verweigert (Fehler 10061), Ping erfolgreich (6–164 ms), keine
  VID_2717-/VID_18D1-PnP-Instanz vorhanden. Beleg:
  [reconnect_attempts_1.1.48.txt](reconnect_attempts_1.1.48.txt),
  [android_device_reconnect_attempts.log](../../Release/v1.1.48/evidence/traces/android_device_reconnect_attempts.log).
- Der damalige read-only Lauf nach der Trennung meldete
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` mit leerer Geräteliste (kein Skriptfehler,
  sondern fehlendes USB-Gerät): [device_check_after_disconnect_1.1.48.txt](device_check_after_disconnect_1.1.48.txt),
  [device_check_after_disconnect_1.1.48.json](device_check_after_disconnect_1.1.48.json).
  Der geschärfte Lauf ohne Gerät vom 19. Dezember 2026, 13:45 MEZ bestätigt
  dasselbe mit Exit 1 (siehe oben).
- Vollständiger Stand: [disconnect_1.1.48.txt](disconnect_1.1.48.txt).

Damit fehlt weiterhin der Nachweis, dass die nach dem `Success`-Installationslauf
installierte App auf dem Gerät tatsächlich `1.1.48` meldet, startet und den
Testplan besteht. Die veröffentlichte APK, Tag `v1.1.48` und das
GitHub-Release wurden nicht verändert. Es fehlen nur noch der physische
Geräteanschluss und die Geräte-/Sichtprüfung durch den Nutzer; die
Host-Skripte sind geschärft und getestet.

## Weitere Android-Skripte im Repo

- `Tools/check_android_arm64_device.py`: vollständiger Abnahmecheck wie oben.
  Ohne Gerät endet er mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` und Exit 1; ein
  reiner Gerätefund oder eine reine Versionsdetektion ergibt nie
  `ANDROID_ARM64_ACCEPTANCE_OK`.
- `Tools/test_check_android_arm64_device.py`: 22 Vertragstests für Parsing,
  Geräteklassifikation (inklusive übersetztem Emulator), PASS-Nachweiskette
  und alle Fehler-/Blockerpfade; ohne Gerät ausführbar.
- `Tools/check_poco_qa.py`: **Teilziel, keine volle Abnahme.** Es prüft ein
  Windows/Android-QA-Paar mit eigenem Receipt für Paket
  `de.wiesbadensurvivors.ws2.qa` und vergleicht die installierten APK-Hashes
  des stabilen und QA-Pakets (Paket-Erhalt). Es prüft nicht `versionName`/
  `versionCode` der stabilen App, startet sie nicht, beobachtet keinen
  Vordergrund und prüft kein Crash-/ANR-Fenster; außerdem existiert im Repo
  kein QA-Receipt. Es ist daher weder anwendbar noch Ersatz für die
  ARM64-Abnahme.
- `Tools/check_android_release.py --version 1.1.48`: Host-Gate für die
  APK-Datei ohne Gerätezugriff; kein Geräte- oder Startnachweis. Auf dem
  freigegebenen Stand war es grün (`ANDROID_ARTIFACT_OK`, siehe
  `Docs/Release/v1.1.48/evidence/traces/android_check.log`). Im gemeinsamen
  Arbeitsbaum wird es derzeit durch parallel uncommittete Änderungen an
  `Source/WS2Gameplay/...` mit
  `android-build-fingerprint.json ... code_sha256 does not match` abgewiesen;
  diese Änderungen gehören nicht zu diesem Geräteauftrag und wurden nicht
  angefasst. Dist-APK, Tag und Release blieben unverändert.

## Exakt ausstehende Befehle nach erneutem USB-Verbinden und Entsperren

```bash
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"
mkdir -p Build/android_1.1.48_device
"$ADB" devices -l   # muss "f030379a device" zeigen, nicht "unauthorized" oder leer
# Optional erneut kabellos versuchen (Telefon im WLAN 192.168.1.157):
"$ADB" connect 192.168.1.157:5555

"$ADB" -s f030379a shell dumpsys package de.wiesbadensurvivors.ws2 \
  | grep -E 'versionName|versionCode|primaryCpuAbi' \
  | tee Build/android_1.1.48_device/version.txt
# Erwartet: versionName=1.1.48, versionCode=65 ... primaryCpuAbi=arm64-v8a
# Falls noch 1.1.46: "$ADB" -s f030379a install -r Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk

python Tools/check_android_arm64_device.py \
  --apk Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk \
  --json Build/android_1.1.48_device/android-arm64-acceptance.json \
  --logcat-out Build/android_1.1.48_device/acceptance-logcat.txt
# Exit 0 + ANDROID_ARM64_ACCEPTANCE_OK nur bei Version 1.1.48/65, ABI arm64-v8a,
# installiertem APK-Hash 861a92a1...8ce6, Status: ok, 15 s stabilem Vordergrund
# und keinem FATAL EXCEPTION/ANR im Beobachtungsfenster.
# Sonst Exit 1 mit differenziertem Urteil (z. B. ANDROID_ARM64_ACCEPTANCE_VERSION_MISMATCH,
# ..._HASH_MISMATCH, ..._START_FAILED, ..._NOT_STABLE, ..._CRASH_DETECTED).

# Zusatzbelege/Screenshot nach dem Lauf (App bleibt im Vordergrund):
"$ADB" -s f030379a shell 'dumpsys activity activities | grep -E "topResumedActivity|mResumedActivity"' \
  | tee Build/android_1.1.48_device/activity.txt
"$ADB" -s f030379a exec-out screencap -p > Build/android_1.1.48_device/title.png
grep -E 'FATAL EXCEPTION|ANR in|WS2 PERF|LAN |UPL Init' \
  Build/android_1.1.48_device/acceptance-logcat.txt > Build/android_1.1.48_device/logcat_filtered.txt
```

## Exakte verbleibende manuelle Sichtprüfung auf dem Telefon

1. `EINZELSPIELER` auf dem Titelbildschirm antippen und Screenshot ablegen:
   `"$ADB" -s f030379a exec-out screencap -p > Build/android_1.1.48_device/solo.png`.
   Prüfen: Kopf `EINZELSPIELER`, Untertitel `FIGUR UND ARENA WÄHLEN`, kein
   `Team-Bonus` und keine lange Host-/Relay-/LAN-Anleitung.
2. Arena-Knopf antippen: erwartet Reihenfolge z. B. `NEROBERG-ARENA` →
   `KURPARK` → `INNENSTADT`; `PARTIE STARTEN` muss ohne langes Scrollen
   erreichbar sein. Screenshot `solo_arena.png`.
3. `PARTIE STARTEN`, in Welle 1 prüfen: `ERSTE SCHRITTE` zeigt
   `BEWEGUNG · Stick / Steuerkreuz` (nicht `WASD`); Touch-Joystick und
   Aktionsknöpfe reagieren; Gegner und HUD sind sichtbar. Screenshot
   `wave1.png`, danach Logcat sichern und `WAVE 1 start` prüfen.
4. Pause über das Touch-Menü öffnen, fortsetzen, Home-Taste und Rückkehr in die
   App prüfen (kein Neustart, kein schwarzes Bild); Screenshot `resume.png`.
5. Optional für die vollständige Geräteabnahme: 10-Minuten-Lauf mit
   `dumpsys meminfo de.wiesbadensurvivors.ws2` vorher/nachher, `WS2 PERF` im
   Logcat, LAN mit Windows-Host im selben WLAN
   (`Docs/LAN_VALIDATION_RUNBOOK.md`), In-App-Update am Telefon, hörbare
   Audio-/Barrierefreiheitsprüfung. Diese Punkte bleiben offen, bis sie auf
   dem Gerät real ausgeführt sind.

Nach jedem Schritt die erzeugten Dateien unter `Build/android_1.1.48_device/`
ablegen und die Ergebnisse dieses Dokuments aktualisieren. Die
Handler-Prüfung auf dem Host (`Tools/check_android_release.py`) ist kein
Ersatz für diese Geräteprüfung.
