# Belege: Android-Geräteprüfung 18. Dezember 2026

Telefon `f030379a` (`24117RK2CG`, Android 17, API 37, `arm64-v8a`,
1440×3200 physisch, Override-Dichte 480). Bericht:
[Docs/Android-Geraetepruefung-1.1.46.md](../../Android-Geraetepruefung-1.1.46.md).
Rohdaten der 1.1.45-Sitzung: `Build/android_1.1.45_device/`; Rohdaten der
1.1.46-Sitzung: `Build/android_1.1.46_device/`.

## baseline_1.1.45

Verkleinerte Screenshots (max. 1280 px) und Logs der 1.1.45-APK auf dem
Telefon, mit denen die drei UX-Fehler gefunden wurden:

- `title_1.1.45.png`: Titelbildschirm mit `EINZELSPIELER` und Version 1.1.45.
- `solo_party_1.1.45.png`: Solo-Bildschirm mit Kopf `PARTIE EINRICHTEN`,
  Untertitel `ONLINE / LAN KOOP - 2 BIS 4 SPIELER` und `Team-Bonus`.
- `solo_party_help_1.1.45.png`: lange Host-/Relay-/LAN-Anleitung; der
  Startknopf lag außerhalb des ersten Bildes.
- `gameplay_wasd_1.1.45.png`: Erste-Schritte-Karte in Welle 1 mit
  `BEWEGUNG · W A S D`.
- `gameplay_result_1.1.45.png`: später Spielstand/Ergebnisbild ohne Absturz.
- `start.txt`, `app_logcat.txt`: Start und Logcat der 1.1.45-Sitzung.

## release_1.1.46

Nachweise der 1.1.46-APK auf demselben Telefon:

- `install.txt`: `adb install -r` → `Success`.
- `version.txt`: `versionName=1.1.46`, `versionCode=63`.
- `package_info.txt`: `firstInstallTime=2026-12-09 19:53:40`,
  `lastUpdateTime=2026-12-19 00:48:49` (Update über 1.1.45, Daten erhalten).
- `start.txt`: Start der `SplashActivity` → `Status: ok`, `WaitTime: 421`,
  `GameActivity` gestartet.
- `pid.txt`: Prozess-ID 32754 während der Sitzung.
- `app_logcat_filtered.txt`: gefilterte Logcat-Zeilen zu PID 32754, Unreal,
  Vulkan/OpenGL, `de.wiesbadensurvivors.ws2`; AdrenoGLES-Initialisierung,
  Vordergrundprozess, kein `FATAL EXCEPTION`/`ANR`.
- `screen_locked_1.1.46.png`: Screenshot des aktiven Sperrbildschirms
  (schwarz mit Ladekreis); deshalb keine Sichtprüfung der 1.1.46-Menüs auf
  dem Gerät möglich. Kein PIN/Passwort umgangen.
