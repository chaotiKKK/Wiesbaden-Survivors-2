# Android-Geräteprüfung 1.1.48 — Poco `f030379a`

Stand 19. Dezember 2026, 13:31 MEZ. Gerät: Poco F7 Pro (`f030379a`, Modell
`24117RK2CG`, Android 17 / API 37, ABI `arm64-v8a`, physisch 1440×3200,
Override-Dichte 480). Paket `de.wiesbadensurvivors.ws2`, APK
`Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` (323.181.171 Bytes,
SHA-256 `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`).

## Ergebnis

**Teilweise ausgeführt; nach der Installation wurde das Gerät vom USB
getrennt.** Belegt sind Geräteerkennung, APK-Identität und eine erfolgreiche
Installation per `adb install -r` (`Success`). Die Versionsabfrage nach der
Installation, App-Start und Testplan auf dem Gerät konnten nicht mehr
ausgeführt werden, weil `f030379a` direkt danach nicht mehr per USB/ADB
erreichbar war. Der `ANDROID_ARM64_ACCEPTANCE_OK`-Check vor der Installation
prüft laut Skript **nur** Gerät und APK-Datei (read-only), nicht Installation
oder Start; er zählt deshalb nicht als vollständige Geräteabnahme.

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

## Geräte- und APK-Check vor Installation

Befehl:

```bash
python Tools/check_android_arm64_device.py \
  --apk Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk \
  --json Build/android_1.1.48_device/device_check_pre.json
```

Ergebnis (Exit 0):

```text
PASS f030379a: hardware-arm64 (model=24117RK2CG api=37 abi=arm64-v8a abi-list=arm64-v8a bridge=0)
PASS apk: de.wiesbadensurvivors.ws2 1.1.48 (65) minSdk=26 targetSdk=36 native=arm64-v8a 323181171 bytes sha256=861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6
PASS target: physical ARM64 device attached: f030379a
ANDROID_ARM64_ACCEPTANCE_OK
```

Belege: [device_check_pre_1.1.48.txt](device_check_pre_1.1.48.txt),
[device_check_pre_1.1.48.json](device_check_pre_1.1.48.json).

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
- Der erneute `check_android_arm64_device.py`-Lauf nach der Trennung meldete
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` mit leerer Geräteliste (kein Skriptfehler,
  sondern fehlendes USB-Gerät): [device_check_after_disconnect_1.1.48.txt](device_check_after_disconnect_1.1.48.txt),
  [device_check_after_disconnect_1.1.48.json](device_check_after_disconnect_1.1.48.json).
- Vollständiger Stand: [disconnect_1.1.48.txt](disconnect_1.1.48.txt).

Damit fehlt der Nachweis, dass die nach dem `Success`-Installationslauf
installierte App auf dem Gerät tatsächlich `1.1.48` meldet, startet und den
Testplan besteht. Die veröffentlichte APK, Tag `v1.1.48` und das
GitHub-Release wurden nicht verändert.

## Weitere Android-Skripte im Repo

- `Tools/check_android_arm64_device.py` ist der einzige gerätegebundene
  ARM64-Abnahmecheck. Er lief vor der Installation gegen `f030379a` durch
  (Exit 0) und wurde nach dem USB-Verlust erneut ausgeführt; dessen
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` ist die korrekte Folge des fehlenden
  Geräts, kein Skriptfehler.
- `Tools/check_poco_qa.py` prüft ein Windows/Android-QA-Paar mit eigenem
  Receipt und Paket `de.wiesbadensurvivors.ws2.qa`; ein solches Receipt
  existiert im Repo nicht und die veröffentlichte Release-APK ist kein
  QA-Paket. Das Skript ist für diese Release-Abnahme nicht anwendbar.
- `Tools/check_android_release.py --version 1.1.48` ist ein Host-Gate ohne
  Gerätezugriff. Auf dem freigegebenen Stand war es grün
  (`ANDROID_ARTIFACT_OK`, siehe `Docs/Release/v1.1.48/evidence/traces/android_check.log`).
  Im gemeinsamen Arbeitsbaum wird es derzeit durch parallel uncommittete
  Änderungen an `Source/WS2Gameplay/...` mit
  `android-build-fingerprint.json ... code_sha256 does not match` abgewiesen;
  diese Änderungen gehören nicht zu diesem Geräteauftrag und wurden nicht
  angefasst. Dist-APK, Tag und Release blieben unverändert.

## Exakt ausstehende Befehle nach erneutem USB-Verbinden und Entsperren

```bash
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"
mkdir -p Build/android_1.1.48_device
"$ADB" devices -l   # muss "f030379a device" zeigen, nicht "unauthorized" oder leer
"$ADB" -s f030379a shell dumpsys package de.wiesbadensurvivors.ws2 \
  | grep -E 'versionName|versionCode|primaryCpuAbi' \
  | tee Build/android_1.1.48_device/version.txt
# Erwartet: versionName=1.1.48, versionCode=65 ... primaryCpuAbi=arm64-v8a
# Falls noch 1.1.46: "$ADB" -s f030379a install -r Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk

python Tools/check_android_arm64_device.py \
  --apk Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk \
  --json Build/android_1.1.48_device/android-arm64-device-check.json

PKG_PATH=$("$ADB" -s f030379a shell pm path de.wiesbadensurvivors.ws2 | tr -d '\r' | sed 's/^package://')
"$ADB" -s f030379a shell "sha256sum '$PKG_PATH'" \
  | tee Build/android_1.1.48_device/installed_apk.txt
# Erwartet: 861a92a1701682b841bb2e2ff7a051b02071c773ceba2e2267c218f1ac038ce6

"$ADB" -s f030379a logcat -c
"$ADB" -s f030379a shell am start -W \
  -n de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity \
  | tee Build/android_1.1.48_device/start.txt
sleep 15
"$ADB" -s f030379a shell 'dumpsys activity activities | grep -E "topResumedActivity|mResumedActivity"' \
  | tee Build/android_1.1.48_device/activity.txt
"$ADB" -s f030379a exec-out screencap -p > Build/android_1.1.48_device/title.png
"$ADB" -s f030379a logcat -d -v threadtime > Build/android_1.1.48_device/logcat.txt
grep -E 'FATAL EXCEPTION|ANR in|WS2 PERF|LAN |UPL Init' \
  Build/android_1.1.48_device/logcat.txt > Build/android_1.1.48_device/logcat_filtered.txt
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
   `wave1.png`, danach Logcat wie oben sichern und `WAVE 1 start` prüfen.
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
