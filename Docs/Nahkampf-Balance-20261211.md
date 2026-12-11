# Nahkampf-Balancing: Kandidat vom 11.12.2026

Stand basiert auf `1a2e094` und ist ein erster Balancing-Vorschlag, noch kein durch Spieltests belegtes Endergebnis. Die Reichweite ist in Unreal-Einheiten vom Spielermittelpunkt angegeben; der Kollisionsradius des Gegners zählt weiterhin dazu. Der gleiche Reichweiten- und Winkelwert steuert den Treffertest und die visuelle Schlagspur. Kadenz und Schlagwinkel bleiben unverändert.

| Waffe | Reichweite vorher → nachher | Basisschaden vorher → nachher |
|---|---:|---:|
| Messer | 210 → 120 | 10 → 8 |
| Speer | 210 → 165 | 14 → 11,2 |
| Hammer | 210 → 145 | 26 → 20,8 |
| Schraubenschlüssel | 210 → 130 | 9 → 7,2 |
| Hackbeil | 210 → 150 | 20 → 16 |
| Nunchaku | 210 → 135 | 11 → 8,8 |
| Kettensäge | 210 → 125 | 9 → 6,3 |
| Brandmauer-Schildstoß | 210 → 145 | 20 → 16 |

Alle vier Stufen erhalten 20 % weniger Grundschaden, die mit 0,18 s besonders schnelle Kettensäge 30 %. Der Nahkampf-Reichweitenmultiplikator wird auf 0,5 bis 1,5 begrenzt; das bestehende allgemeine Fortschrittslimit für den Reichweitenwert liegt bereits bei +50 %. Fernkampf nutzt weiterhin 470 × Reichweitenmultiplikator und seine Daten sind unverändert.

Die Reichweitenvorgabe liegt als `meleeRange` in den Waffendaten; fehlt sie, gilt ein Rückfallwert von 145. Der Bereich der Datenbasis wird auf 60 bis 180 begrenzt. Bestehende Spielstände enthalten keine neue Pflichtinformation und werden nicht umgeschrieben. Die Wirkung auf Waffen mit hohen Boni muss im Spiel bewertet werden.

## Prüfen

- Ausgeführt: `python -B -m unittest Tools.test_melee_balance_data -v` und Vergleich aller 37 Nicht-Nahkampf-Datensätze mit dem Basisstand; beide erfolgreich.
- Im vollständigen UE-5.9-Arbeitsstand nach dem Integrieren: Editor kompilieren und Automation `WS2.Combat.Melee.RangeAndImpact` ausführen. Der Test prüft Reichweite, aufgewerteten Fernkampf, Treffer am Körperrand, Fehlschläge außerhalb und hinter dem Bogen sowie die Parameter der Schlagspur. Er ist bisher weder kompiliert noch ausgeführt.
- Anschließend Nahkampf in dichten Wellen und mit ausgebauter Reichweite auf Windows und Android spielen; Koop und Synchronität ebenfalls prüfen. Visuelles Treffergefühl, Performance und Paketverhalten sind bisher unbestätigt.
