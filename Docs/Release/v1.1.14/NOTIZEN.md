# Wiesbaden Survivors 2 – Version 1.1.14

Veröffentlicht am 10. Dezember 2026.

## Neu

- **Android-Paket aus der App installieren.** Die App öffnet eine geprüfte APK
  über einen eigenen Dateianbieter (FileProvider) im Android-Paketinstaller.
  Dafür kommen die Install-Berechtigung und feste Update-Pfade hinzu.
  (Übernommen aus dem Installer-Stand `2292c35`.)
- Die Touch-Steuerung aus 1.1.13 ist enthalten.

## Technische Angaben

- `ProjectVersion=1.1.14`, `VersionDisplayName=1.1.14`, `StoreVersion=31`
  (versionCode 31, Vorversion 30).
- Paketname unverändert: `de.wiesbadensurvivors.ws2`.
- Windows und Android stammen aus demselben Quellstand.

## Noch offen

- **Kein Test auf einem Android-Gerät.** Installation aus der App, Start,
  Touch-Steuerung und Mehrspieler wurden auf keinem Gerät geprüft.
- Die Update-Simulation läuft mit demselben Build auf beiden Seiten und einem
  Versions-Override; sie ersetzt keinen echten Wechsel von 1.1.13 auf 1.1.14
  auf einem Gerät.
- Hinweis für Installationen ohne Play Store: Die APK weiterhin nur aus der
  offiziellen Release-Seite laden.
