# Wiesbaden Survivors 2 · 1.1.59 (Windows und Android)

Stand 23. Dezember 2026. 1.1.59 entfernt bewegliche Wände und bewegliche
Pflanztröge aus den Arenen und platziert die Bonuszonen auf dem Boden logisch
am Rand, damit eine klare Übersicht bleibt und man sich auf die Gegner
konzentrieren kann. Außerdem enthält das Update einen optionalen
Kontakt-Schatten unter regulären Gegnern zur besseren Lesbarkeit bei dichten
Wellen. Balance und Spielinhalte bleiben gegenüber 1.1.58 unverändert.
Version 1.1.59, Android-Versionscode 76.

## Das ist neu

### Arenen: bewegliche Wände und Rosen entfernt

- **Bewegliche Wände:** In `arenas.json` ist `movingWalls` für alle sieben
  Arenen auf 0 gesetzt; die Legacy-Zählung in `WS2Arena.cpp` ist ebenfalls 0.
  Die Logik für bewegliche Wände bleibt ungenutzt.
- **Bewegliche Pflanztröge:** Die beweglichen Pflanztröge am Rand des
  Warmer Damm werden in `BuildOpenArenaLayout` übersprungen.
- **Bonuszonen:** `FindOpenRimZone` verteilt Gift- und
  Geschwindigkeitszonen auf acht Randrichtungen statt vier Ecken und hält
  mehr Abstand zwischen den Zonen, damit sie lesbar bleiben und nicht im
  Zentrum liegen.

### Gegner: optionaler Kontakt-Schatten

- **Opt-in:** Neuer Parameter `ws2enemyshadow=1` (oder 2) zeichnet einen
  dunklen Kontakt-Schatten unter reguläre Gegner; Standard 0 ändert nichts
  am Standardlook.
