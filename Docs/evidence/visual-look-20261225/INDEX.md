# Sichtbelege Grafik-Politur 1.1.69 (25. Dezember 2026)

Belege zur 1.1.69-Grafikpolitur in der Arena `kurpark` (Held `leonidas`,
1920×1080, Software-Rendering WARP wie in den bisherigen Belegen). Alle
Aufnahmen entstehen im Entwicklungs-Build mit `-game -RenderOffscreen -dx12
-sm6 -WARP -AllowSoftwareRendering -ForceRes -ResX=1920 -ResY=1080` und
`L_Arena?autostart=1?arena=kurpark?hero=leonidas`.

## Dateien

| Datei | Inhalt |
| --- | --- |
| `kurpark_before_1.1.68_t6.jpg` | Stand 1.1.68 (ohne Grafikpolitur), `-ws2shot=6` |
| `kurpark_after_1.1.69_t6.jpg` | Stand 1.1.69 final, gleiche Argumente, `-ws2shot=6` |
| `compare_kurpark_1.1.68_vs_1.1.69_t6.jpg` | Übereinander: oben 1.1.68, unten 1.1.69 (gleiche Argumente) |
| `kurpark_after_1.1.69_t16.jpg` | Stand 1.1.69 final, `-ws2shot=16 -ws2quit=20` (Texturen voll gestreamt) |
| `look_trace.txt` | Trace-Zeilen `ARENA AMBIENCE … fog=1` und `CAMERA LOOK …` des 1.1.69-Laufs |

Hinweis: Die `t=6`-Bilder sind wegen Texturstreaming noch unscharf. Für die
Bewertung der Optik dient `kurpark_after_1.1.69_t16.jpg`.

## Messwerte (`-ws2shot=6`, gleiche Argumente, 1.1.68 → 1.1.69)

- Vollbild-Helligkeit (L): Mittel 103,41 → 102,94, Standardabweichung 40,72 → 39,21.
- Arena-Ausschnitt (300,380)–(1600,900): Mittel 125,41 → 123,09, Standardabweichung 37,11 → 35,97.
- Mittlere absolute RGB-Differenz im Arena-Ausschnitt: 3,55 / 2,24 / 1,38.
- `kurpark_after_1.1.69_t16.jpg` (finaler Build): Arena-Ausschnitt Mittel 127,45, Standardabweichung 30,39.

Die Wirkung ist bewusst dezent: Die Arena bleibt eine helle, flächige
Unlit-Optik mit klarer Gegnerlesbarkeit. Die Messwerte sind das Netto-Ergebnis
aus leicht nachgeschärfter Filmkurve, selektivem Bloom (nur helle Pixel) und
Höhennebel; eine Aufteilung je Verfahren ist aus diesem Bildpaar nicht
ablesbar. Der t=16-Wert des finalen Builds liegt höher als der t=6-Wert, weil
später gestreamte Texturen den Ausschnitt heller und schärfer machen; dieser
Vergleich ist nicht 1:1. Das Bodenrauschen ist als Funktion geprüft; in der
1920×1080-Aufnahme ist es mit bloßem Auge kaum zu unterscheiden.

## Trace (Auszug, 1.1.69)

```text
ARENA AMBIENCE arena=kurpark wind=2 fountains=2 spray=72 ripples=6 clouds=3 fog=1
CAMERA LOOK tonemap=aces bloom=0.60 threshold=0.10 film=0.92/0.50/0.30
```

## Automatisierte Prüfung

`WS2.Visual.Look.FilmicBloom`, `WS2.Visual.Look.SurfaceNoise` und
`WS2.Visual.Look.ArenaFog` sind Teil der UE-Automation `WS2.` (237 Tests,
0 Fehler, `Build/automation_1.1.69.log`). Sie prüfen die exakten Look-Werte der
Arena-Kamera (FilmSlope 0.92, FilmToe 0.50, FilmShoulder 0.30, BloomIntensity
0.60, BloomThreshold 0.10; ACES-Kurve `ToneCurveAmount 1.0` und
`SceneFringeIntensity 0` sind Engine-Standard und bleiben aktiv), die
Bodenrausch-Funktion (`WS2SurfaceNoise`: Wertebereich, Determinismus, Alpha- und
Farbverschiebung) sowie Nebel-Dichte nach Formel `0.10 + 0.20 × HazeDensity`,
Höhenabfall 0.12, Startabstand 1000, Deckkraft 0.35, Cutoff 0, Nebelfarbe,
eine zweite Stimmung (`rheinufer`), Idempotenz (kein zweiter Nebel), das
Entfernen des Nebels in `EndPlay` und das Fehlen des Nebels im Proberaum
(`schlicht`).

## Bewusste Grenzen

Normal-Mapping, Roughness-Karte, Umgebungsverdeckung, Subsurface Scattering,
Parallax-Occlusion und weiche gerichtete Schatten wurden geprüft und nicht
eingebaut: Die Arena verwendet unlit-Materialien ohne dynamische Licht- und
Schattenberechnung; diese Verfahren hätten dort keine oder nur eine
störende Wirkung und würden die helle, lesbare Farbpalette verwässern.
