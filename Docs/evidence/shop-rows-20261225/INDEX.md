# Gerenderte Sichtprüfung: Laden mit 8-Zeilen-Item

Echte Slate-Screenshots aus dem laufenden Spiel (UnrealEditor-Cmd, `-game -RenderOffscreen -dx12 -sm6 -WARP`,
Proof-Modus `-ws2proof=shoprows`), erzeugt mit `python Tools/shop_rows_visual_proof.py --publish`.
Frisches Benutzerverzeichnis je Lauf, keine Handbearbeitung der Bilder.

## Was die Bilder zeigen

| Layout | Datei | Inhalt |
| --- | --- | --- |
| Desktop 1280x720 | `desktop/shoprows_desktop_normal.png` | Laden mit 4 Karten, Zeilen 4/2/3/3, kein Deckel, alle Karten gleich hoch |
| Desktop 1280x720 | `desktop/shoprows_desktop_top.png` | 8-Zeilen-Item (`halbgott`) am Scrollanfang, Karten 1-3 unverändert |
| Desktop 1280x720 | `desktop/shoprows_desktop_scrolled.png` | nach echtem `ScrollToEnd()`, achte Zeile (Lebensraub) sichtbar, Scrollbalken sichtbar; ganze Kartenreihe um 81 px gescrollt |
| Mobil 1600x720 | `mobile/shoprows_mobile_normal.png` | Laden im Touch-HUD, Zeilen 4/2/3/3 |
| Mobil 1600x720 | `mobile/shoprows_mobile_top.png` | 8-Zeilen-Item am Scrollanfang, Karten 1-3 unverändert |
| Mobil 1600x720 | `mobile/shoprows_mobile_scrolled.png` | nach echtem `ScrollToEnd()`, achte Zeile sichtbar, Scrollbalken sichtbar; ganze Kartenreihe um 140 px gescrollt |

Alle vier Karten liegen in einer gemeinsamen Scrollfläche. Beim Scrollen wandert die ganze Kartenreihe mit:
Die Karten 1-3 behalten Höhe und Inhalt, werden oben aber vom Scrollbereich angeschnitten (Desktop 81 px,
Mobil 140 px). Das ist das tatsächliche Scroll-Aussehen des Ladens. Am Scrollanfang (`top`) zeigt die
8-Zeilen-Karte die Zeilen bis Lebensraub, Preis und Vormerken liegen unterhalb des sichtbaren Bereichs;
die Karten 1-3 zeigen dort vollständig Preis und Vormerken.

Je Layout liegt in `<layout>/proof_log.txt` der Auszug des Spiel-Logs (Geometrie, Zeilen, Scrollweg,
Scrollbalken, Screenshot-Größen) und in `<layout>/run_command.txt` die Kommandozeile.
`checks.txt` enthält alle maschinell geprüften Punkte inklusive Bildvergleich (Karten 1-3 zwischen
`normal` und `top` sowie `top` und `scrolled`; 8-Zeilen-Spalte zwischen `top` und `scrolled`).

## Messwerte aus dem Proof-Log

| Layout | Zeilen normal | Zeilen tall | Deckel tall | Skala rel normal/tall | Scrollweg |
| --- | --- | --- | --- | --- | --- |
| desktop | 4,2,3,3 | 8,2,3,3 | 517.4 | 1.000 / 1.000 | 81.0 px |
| mobile | 4,2,3,3 | 8,2,3,3 | 336.9 | 1.483 / 1.483 | 139.9 px |

## Prüfungen

Alle Punkte in `checks.txt` sind mit PASS bestanden. Geprüft werden:

- Log: Setup, Viewportgröße, Zeilenzahlen (4/2/3/3 normal, 8/2/3/3 tall), Deckel nur im Tall-Zustand,
  unveränderte Kartenhöhen/Oberkanten der Karten 1-3, alle 8 Zeilen inkl. Lebensraub, Scroll-Offset am Ende,
  Zeile 8 innerhalb des Scrollbereichs, Scrollbalken gefunden und gehovert, Screenshot-Größen, kein FAIL.
- Bilder: PNG-Größe, nicht leer, Karten 1-3 zwischen `normal` und `top` unverändert (mit Toleranz für
  den schmaleren Kartenplatz durch den Scrollbalken), Karten 1-3 zwischen `top` und `scrolled` nur um
  den geloggten Scrollweg nach oben verschoben, 8-Zeilen-Spalte zwischen `top` und `scrolled` sichtbar
  verändert, Tall-Karte höher als die Normalkarte.

Hinweis: Der Desktop-Proof nutzt die Standard-HUD-Skalierung bei 1280x720, Mobil das Touch-HUD
(`-ws2touchcontrols -ws2mobilehudproof`) bei 1600x720. Die echte Android-Abnahme auf dem Poco F7 Pro
ist damit nicht ersetzt.
