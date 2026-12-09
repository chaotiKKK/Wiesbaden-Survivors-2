# Wiesbaden Survivors 2 · 1.1.7

Produktkennung `1.1.7`, Android `VersionDisplayName` 1.1.7 und `StoreVersion` 24.

## Einstellungen

Die Optionsseite ist jetzt in Karten gegliedert statt in eine lange Liste:

- **Audio** – Gesamt, Musik, Effekte und der Musikschalter.
- **Lesbarkeit und Farben** – Schriftgröße und Farbkorrektur.
- **Bild und Bewegung** – Kameraeffekte, Anzeigemodus, **V-Sync** und
  **Bildrate** (60, 120, 144 oder unbegrenzt). Die beiden neuen Schalter wirken
  sofort und werden in den Spielereinstellungen gespeichert.
- **Tastatur und Gamepad** – alle Belegungen mit „Standardtasten
  wiederherstellen“.

Neu ist **Alle Einstellungen zurücksetzen** am Seitenende. Ein Klick stellt
Audio, Schriftgröße, Farbkorrektur, Kameraeffekte, V-Sync, Bildrate und Tasten
auf die Standardwerte und meldet das auf dem Bildschirm.

## Menüs

- Der Titelbildschirm hat einen eigenen Punkt **Steuerung**. Er zeigt Tastatur-
  und Gamepad-Belegung als Liste mit deutschen Tastennamen (Leertaste,
  Umschalt links, Schulter links, Gamepad Y). Änderungen bleiben in den
  Optionen.
- Das Pause-Menü zeigt jetzt den Modus (`SOLO` oder `LAN-KOOP · n SPIELER`),
  den Stand der Runde (Welle, Arena, Level, Kills, Material) und die aktuellen
  Tasten für Feuern, Ausweichen und Fähigkeit. Damit beantwortet der
  Pausenbildschirm die Frage „wie spiele ich?“ ohne Umweg über die Optionen.

## Prüfstand

- Editor-Build: `Result: Succeeded`.
- 53 Automationstests der Suite `WS2.` bestehen, darunter alle sechs
  `WS2.Update`-Tests.
- Das gepackte Windows-Spiel fragt den Test-Feed ab und meldet sich dabei als
  `WiesbadenSurvivors2/1.1.7`; die Abfrage läuft also aus dem Paket selbst.
- Bildschirmfotos aus dem laufenden Spiel: `Saved/MenuProof/` (Titel, Optionen
  oben und unten, Steuerung, Pause).
- Update-Weg 1.1.6 → 1.1.7 mit `Tools/update_cycle_sim.py` gegen das gepackte
  Windows-Paket: alle sieben Schritte bestehen (`stage`, `check`, `download`,
  `verify`, `paired`, `install`, `restart`), Exit 0. Der Lauf entpackt das
  geprüfte ZIP über die Installation und startet danach erneut; der zweite
  Start fragt den Feed ab und lädt nichts nach.

## Pakete

| Plattform | Datei | Größe | SHA-256 |
| --- | --- | --- | --- |
| Windows x64 | `D:/WS2-1.1.7-Build/WiesbadenSurvivors2-1.1.7-Windows-x64.zip` | 423.838.616 B | `4645d49410112b2ae115bd8dd73ace2ed5e805cdf5c0e9b14f31399e1d999e53` |
| Android ARM64 | `D:/WS2-Android-1.1.7/WiesbadenSurvivors2-Android-arm64.apk` | 266.807.689 B | `81d7a0a3d8c22dca561c8e7fbcfcb962e432b69bb37b0aaa61243b360b7e2a93` |

## Updateprüfung

Der Update-Dienst prüft wie bisher die feste Repository-Wurzel und verlangt ein
Paketpaar aus Windows-ZIP und versionierter Android-APK. Der Rehearsal-Lauf
nutzt die dokumentierten Schalter `-ws2updateapi=`, `-ws2updatedlbase=` und
`-ws2localversion=`; die Ergebnisse stehen in `update-report.json`.
