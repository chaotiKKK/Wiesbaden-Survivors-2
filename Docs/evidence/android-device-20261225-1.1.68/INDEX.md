# Android-ARM64-Abnahme 1.1.68 (Poco F7 Pro) — blockiert, 25. Dezember 2026

Auftrag: Poco F7 Pro per ADB verbinden und die Android-ARM64-Abnahme für
1.1.68 durchführen (APK-Hash, Kaltstart, Vordergrund, Crash/ANR).

## Ergebnis

`ANDROID_ARM64_ACCEPTANCE_BLOCKED`, Exit 1. Das Gerät war nicht per ADB
erreichbar. APK-Identität ist geprüft; Kaltstart, Vordergrund und Crash/ANR
konnten nicht geprüft werden.

## APK (lokal geprüft, PASS)

- Datei: `D:/WS2-Android-1.1.68/WiesbadenSurvivors2-Android-arm64.apk`
- Größe: 232.942.891 Bytes
- SHA-256: `f957af8e848a27f220e0ae71ba153a76fa70fa90417323f92b8fd605567676bc`
  (stimmt mit `android-package.json` des Builds überein)
- Paket `de.wiesbadensurvivors.ws2`, Version 1.1.68 (85), minSdk 26,
  targetSdk 36, native `arm64-v8a`

## Gerätezustand

- `adb devices -l`: leer.
- PnP: Poco-Eintrag `USB\VID_2717&PID_FF48\F030379A` vorhanden, aber
  `Present=False`, Problem `CM_PROB_PHANTOM` (Code 45: nicht angeschlossen).
- Ping auf 192.168.1.157: 2 von 2 Paketen beantwortet; das Telefon ist im
  WLAN, aber `adb connect 192.168.1.157:5555` wird abgelehnt (Zeitüberschreitung).
- Port-5555-Scan über 192.168.0.0/24 und 192.168.1.0/24: kein offener Port.
- `adb mdns services`: keine Dienste. `adb kill-server/start-server`,
  `adb reconnect offline`, `pnputil /scan-devices` ohne Erfolg.

## Dateien

- `check.log`: Lauf von `Tools/check_android_arm64_device.py` mit
  `--expected-version 1.1.68 --expected-version-code 85 --serial f030379a`.
- `report.json`: JSON-Bericht des Laufs (`verdict=ANDROID_ARM64_ACCEPTANCE_BLOCKED`).
- `device_offline.txt`: Gerätezustand zum Zeitpunkt des Laufs.

Offen: Telefon per USB anschließen (ADB-Debugging erlauben) oder WLAN-ADB
einschalten. Danach denselben Checker-Befehl wiederholen; nur
`ANDROID_ARM64_ACCEPTANCE_OK` (Exit 0) gilt als Abnahme.
