# Wiesbaden Survivors 2 · 1.1.10

Produktkennung `1.1.10`, Android `VersionDisplayName` 1.1.10 und `StoreVersion` 27.

## Was sich ändert

- Der Release läuft jetzt mit **einem Befehl** (`Tools/release_all.py`): Build,
  Windows-ZIP, Android-APK, Update-Simulation, Upload und API-Prüfung.
- Neue Releases entstehen als **Draft**. Alle Dateien werden hochgeladen und
  geprüft, bevor das Release öffentlich wird. Eine öffentliche Release ohne
  ZIP oder APK ist damit ausgeschlossen.
- Netzfehler beim Upload (DNS, Verbindungsabbruch, Zeitüberschreitung, 5xx)
  werden automatisch wiederholt. Eine halb geladene Datei wird ersetzt.
- Die Abschlussprüfung vergleicht Größe und SHA-256 jedes Assets mit der
  GitHub-API. `SHA256SUMS.txt` und die beiden `.sha256`-Dateien werden
  zusätzlich geprüft.
- Am Spielinhalt ändert sich nichts: Einstellungen und Menüs bleiben wie in
  1.1.9.

## Prüfstand

- 66 Tool-Tests bestehen, darunter der Retry-, Draft- und Prüfpfad.
- Update-Simulation 1.1.9 → 1.1.10: 7 von 7 Schritten.
- Der Release wird nach dem Publish erneut per API geprüft.

Die Prüfsummen stehen in `SHA256SUMS.txt` am Release.
