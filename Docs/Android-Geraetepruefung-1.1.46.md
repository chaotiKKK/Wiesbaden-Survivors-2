# Android-Geräteprüfung 1.1.46 (physisches ARM64-Telefon)

Stand 18. Dezember 2026. Geprüft wurde auf dem angeschlossenen Telefon
`f030379a`:

- Modell `24117RK2CG`, Android 17, API 37, ABI `arm64-v8a`
- physische Größe 1440×3200, Override-Dichte 480 (physisch 600), Landschaft
  3200×1440
- Paket `de.wiesbadensurvivors.ws2`, ADB aus dem Android-SDK

`python Tools/check_android_arm64_device.py` meldet
`ANDROID_ARM64_ACCEPTANCE_OK`.

## 1. Baseline 1.1.45: drei Befunde auf dem Gerät

Die 1.1.45-APK wurde per `adb install -r` installiert (`versionName=1.1.45`,
`versionCode=62`) und gestartet. Auf dem Titelbildschirm wurde
`EINZELSPIELER` angetippt und eine Solo-Runde bis zum Ergebnis gespielt. Ohne
Absturz, aber mit drei sichtbaren UX-Fehlern:

1. Der Solo-Bildschirm hieß `PARTIE EINRICHTEN` mit Untertitel
   `VERSION 1.1.45 - ONLINE / LAN KOOP - 2 BIS 4 SPIELER` und zeigte
   `Team-Bonus` beim Helden.
2. Die lange Gastgeber-/Relay-/LAN-Anleitung schob den Startknopf aus dem
   ersten Bild; er war erst nach Scrollen erreichbar.
3. Die Erste-Schritte-Karte zeigte in Welle 1 `BEWEGUNG · W A S D`.

Belege (verkleinerte Screenshots, Logs):
[Docs/evidence/android-device-20261218/INDEX.md](evidence/android-device-20261218/INDEX.md).
Rohdaten liegen lokal unter `Build/android_1.1.45_device/`.

## 2. 1.1.46: Installation, Update und Start

Die 1.1.46-APK (`323.169.179` Bytes, SHA-256
`AE45EA0BEA916109E3E24A1F22045F4C7063E4BA8001EA6DE9B6449DF6EB0757`) wurde
mit `adb install -r` über 1.1.45 installiert.

- Installation: `Success` (`install.txt`)
- Paket: `versionName=1.1.46`, `versionCode=63`, minSdk 26, targetSdk 36
- Daten erhalten: `firstInstallTime=2026-12-09 19:53:40`,
  `lastUpdateTime=2026-12-19 00:48:49` (`package_info.txt`)
- Start: `am start -W ... SplashActivity` → `Status: ok`, `WaitTime: 421`,
  `GameActivity` resumed (`start.txt`)
- Prozess: PID 32754 lief als Vordergrundprozess; Logcat zeigt
  `AdrenoGLES-0`-Initialisierung (OpenGL ES, Adreno-Treiber 0762.49), den
  Vordergrundprozess, 90/120-Hz-Anzeige und keinen `FATAL EXCEPTION`/`ANR`
  für `de.wiesbadensurvivors.ws2` (`app_logcat_filtered.txt`).

## 3. Offene Sichtprüfung

Während des etwa 30-minütigen Android-Cooks wurde der Sperrbildschirm des
Telefons aktiv (`showing=true`, `mCurrentFocus=NotificationShade`). Ein
Screenshot nach dem Start zeigt einen schwarzen Bildschirm mit Ladekreis
(`screen_locked_1.1.46.png`); der Schlaf-/Sperrbildschirm ließ sich per
`input keyevent KEYCODE_WAKEUP`, Wischen und `KEYCODE_MENU` nicht sicher
entriegeln. Ein PIN/Passwort wurde nicht umgangen.

Damit ist auf dem Gerät belegt: Update von 1.1.45 auf 1.1.46 ohne
Datenverlust, korrekte Version, Start und Vordergrundprozess ohne Absturz.
**Nicht auf dem Gerät gesehen:** die neuen Menütexte, die Arena-Schaltfläche
und der Touch-Hinweis `Stick / Steuerkreuz` in 1.1.46. Diese Punkte sind
durch den Editor-Build, den Automationstest `WS2.UI.Lobby.ArenaSelection`,
den angepassten Test `WS2.UI.Onboarding.Hints` und Quelltextprüfung
abgesichert.

## 4. Nächster Geräteschritt

Nach dem Entsperren des Telefons: App starten, `EINZELSPIELER` öffnen und
prüfen:

- Kopf `EINZELSPIELER`, Untertitel `FIGUR UND ARENA WÄHLEN`, kein
  `Team-Bonus`, keine Host-/Relay-/LAN-Anleitung;
- Arena-Knopf zeigt den aktuellen Arena-Namen, tippen wechselt z. B.
  `NEROBERG-ARENA` → `KURPARK` → `INNENSTADT` …;
- `PARTIE STARTEN` ohne langes Scrollen erreichbar;
- in Welle 1 zeigt `ERSTE SCHRITTE` den Hinweis
  `BEWEGUNG · Stick / Steuerkreuz` und nicht `WASD`.
