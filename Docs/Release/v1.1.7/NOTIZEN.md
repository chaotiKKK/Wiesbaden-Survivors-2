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
Audio samt Musikschalter, Schriftgröße, Farbkorrektur, Kameraeffekte, V-Sync,
Bildrate und Tasten auf die Standardwerte und meldet das auf dem Bildschirm.

## Menüs

- Der Titelbildschirm hat einen eigenen Punkt **Steuerung**. Er zeigt Tastatur-
  und Gamepad-Belegung als Liste mit deutschen Tastennamen (Leertaste,
  Umschalt links, Schulter links, Gamepad Y). Änderungen bleiben in den
  Optionen.
- Das Pause-Menü zeigt jetzt den Modus (`SOLO` oder `LAN-KOOP · n SPIELER`),
  den Stand der Runde (Welle, Arena, Level, Kills, Material) und die aktuellen
  Tasten für Feuern, Ausweichen und Fähigkeit. Damit beantwortet der
  Pausenbildschirm die Frage „wie spiele ich?“ ohne Umweg über die Optionen.
  Auf Android nennt er statt der Tasten den Stick, das automatische Feuer und
  die Knöpfe rechts.

## Prüfstand

- Editor-Build: `Result: Succeeded`.
- 53 Automationstests der Suite `WS2.` bestehen, darunter alle sechs
  `WS2.Update`-Tests.
- Das gepackte Windows-Spiel fragt den Test-Feed ab und meldet sich dabei als
  `WiesbadenSurvivors2/1.1.7`; die Abfrage läuft also aus dem Paket selbst.
- Bildschirmfotos aus dem gepackten 1.1.7-Build: `Saved/MenuProof/` (Titel,
  Steuerung, Optionen, Pause; das Pausenbild zeigt Welle, Kills und Material).
- Update-Weg 1.1.6 → 1.1.7 mit `Tools/update_cycle_sim.py` gegen das gepackte
  Windows-Paket: alle sieben Schritte bestehen (`stage`, `check`, `download`,
  `verify`, `paired`, `install`, `restart`), Exit 0. Der Lauf entpackt das
  geprüfte ZIP über die Installation und startet danach erneut; der zweite
  Start fragt den Feed ab und lädt nichts nach.

## Pakete

| Plattform | Datei | Größe | SHA-256 |
| --- | --- | --- | --- |
| Windows x64 | `WiesbadenSurvivors2-1.1.7-Windows-x64.zip` | 423.838.978 B | `33f15ced89db9b1ed2d18a315c56b24cf86390dfa09a3c6882f463d4f24d1d47` |
| Android ARM64 | `WiesbadenSurvivors2-1.1.7-Android-arm64.apk` | 266.810.925 B | `9dfa88f35bb7c761d9d34967a9b361384657ead03801cb494d53813b2d0b8368` |

Die Prüfsummen stehen auch in `SHA256SUMS.txt` am Release.

## Updateprüfung

Der Update-Dienst prüft wie bisher die feste Repository-Wurzel und verlangt ein
Paketpaar aus Windows-ZIP und versionierter Android-APK. Der Rehearsal-Lauf
nutzt die dokumentierten Schalter `-ws2updateapi=`, `-ws2updatedlbase=` und
`-ws2localversion=`; die Ergebnisse stehen im Arbeitsordner des Laufs unter
`D:/WS2-Update-Sim/update-report.json`.
