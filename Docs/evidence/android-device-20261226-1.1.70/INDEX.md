# Android-ARM64-Abnahme 1.1.70 (Poco F7 Pro) — bestanden, 26. Dezember 2026

Auftrag: Die Android-ARM64-Abnahme für die Shipping-APK 1.1.70 auf dem Poco F7
Pro durchführen (Gerät, APK-Identität, Installation, Upgrade, Kaltstart,
Vordergrund, Crash/ANR) und die Belege sichern.

## Ergebnis

Zwei Läufe von `Tools/check_android_arm64_device.py` enden mit
`ANDROID_ARM64_ACCEPTANCE_OK` und Exit 0. Ein dritter Nachweis ist die
Installation der neuen APK über die installierte 1.1.69 (`adb install -r`,
`Success`).

## Gerät

- Serial `f030379a`, Poco F7 Pro (`24117RK2CG`, `zorn_global`), physisches
  ARM64-Gerät, Android 17 / API 37, `arm64-v8a`.
- Vor der Abnahme war Version 1.1.69 (86) installiert
  (`lastUpdateTime=2026-12-25 20:32:46`).

## APK

- Datei: `D:/WS2-Android-1.1.70/WiesbadenSurvivors2-Android-arm64.apk`
- Größe: 232.951.727 Bytes
- SHA-256:
  `dff8f689636e86aba1e4bb9b717772e802bd2c4665aede2f46f703895ee7bc73`
- Paket `de.wiesbadensurvivors.ws2`, Version 1.1.70, Versionscode 87,
  minSdk 26, targetSdk 36, native `arm64-v8a`, v2-Signatur mit dem
  Release-Signer `34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`.
- Quelle des Builds: `python Tools/release_all.py --version 1.1.70 --ue-root
  D:/Epic-Unreal/UE_5.9 --stop-after-sim` (Android-BuildCookRun `PASS`,
  `Build/release_all_1.1.70_final_local.log`).

## Läufe

1. **Installation über 1.1.69:** `adb -s f030379a install -r
   D:/WS2-Android-1.1.70/WiesbadenSurvivors2-Android-arm64.apk` →
   `Performing Streamed Install`, `Success`, Exit 0 (`adb_install.log`).
2. **Frischer Gerätecheck (installierte 1.1.70):**
   `python Tools/check_android_arm64_device.py --serial f030379a --apk
   D:/WS2-Android-1.1.70/WiesbadenSurvivors2-Android-arm64.apk
   --expected-version 1.1.70 --expected-version-code 87 --json
   Build/android_1.1.70_device/report.json --logcat-out
   Build/android_1.1.70_device/logcat.txt --screenshot-dir
   Build/android_1.1.70_device` → `ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0
   (`check_fresh_install.log`, `report_fresh_install.json`, `ws2-01.png`).
   - `PASS apk`: 1.1.70 (87), minSdk=26, targetSdk=36, native arm64-v8a,
     232951727 Bytes, SHA-256 passend.
   - `PASS installed`: versionName=1.1.70, versionCode=87,
     primaryCpuAbi=arm64-v8a; `PASS installed-hash`.
   - `PASS start`: `WaitTime=586ms TotalTime=580ms`, Activity
     `de.wiesbadensurvivors.ws2/com.epicgames.unreal.GameActivity`.
   - `PASS foreground`: `first_foreground=0.26s observed=17.15s samples=9`.
   - `PASS crash-check`: kein `FATAL EXCEPTION`/ANR im Fenster 17,15 s.
   - `PASS screenshots`: 1 Datei (`ws2-01.png`).
3. **Upgrade-Pfad mit Beibehaltung der Daten:**
   `python Tools/check_android_arm64_device.py` mit
   `--update-from-apk D:/WS2-Android-1.1.69/WiesbadenSurvivors2-1.1.69-Android-arm64.apk` →
   `ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0 (`check_update_from_1.1.69.log`,
   `report_update_from_1.1.69.json`).
   - `PASS update: 1.1.69 (86) -> 1.1.70 (87), data preserved
     (firstInstallTime=2026-12-09 19:53:40)`.
   - Danach `PASS installed`, `PASS installed-hash`, `PASS start`
     (`WaitTime=548ms TotalTime=544ms`), `PASS foreground`
     (`first_foreground=0.11s observed=17.19s samples=9`),
     `PASS crash-check` (kein `FATAL EXCEPTION`/ANR).

## Dateien

- `adb_install.log`: Installation der 1.1.70-APK über 1.1.69.
- `check_fresh_install.log`, `report_fresh_install.json`: Lauf 2 (Gerät,
  APK, installierte Version, Kaltstart, Vordergrund, Crash/ANR).
- `ws2-01.png`: Bildschirmfoto nach dem Kaltstart der 1.1.70-App.
- `check_update_from_1.1.69.log`, `report_update_from_1.1.69.json`: Lauf 3
  (Upgrade 1.1.69 → 1.1.70 mit erhaltenen Daten).
- Die vollen Logcat-Dateien liegen lokal unter
  `Build/android_1.1.70_device/logcat.txt` und
  `Build/android_1.1.70_device_update/logcat.txt` (nicht versioniert).

## Nicht enthalten

Der Gerätecheck prüft Gerät, APK, Installation, Upgrade, Kaltstart,
Vordergrund und Crash/ANR. Eine **menschliche Testrunde** (Spielgefühl,
Hörbarkeit der BINKA-40-Musik, Flash-Empfänger, LAN-Koop auf zwei Geräten)
führt der Agent nicht durch; sie bleibt der nächste Schritt des Nutzers.
