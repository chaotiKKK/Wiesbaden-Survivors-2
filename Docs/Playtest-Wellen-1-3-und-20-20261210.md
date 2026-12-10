# Echter Wellenlauf 1–3 und 20 auf Windows (10. Dezember 2026)

Arbeitsbaum `D:/WS2-R114`, Branch `ws2/release-1.1.14`, HEAD `0d87bea`.
Gerendertes Fenster 1600 × 900, Standard-Wellenzeit (kein `-ws2fast`, kein
`-ws2auto`), echter Spielprozess mit Tastatureingabe durch ein Skript.
Windows 11, Ryzen AI 7 350 / Radeon 860M, 31 GB RAM.

Grenze vorweg: Die Eingabe kommt von einem Skript (Rundlauf D/W/A/S, Sprint,
Taste 0 überspringt den Shop, Taste 1 nimmt eine Karte). Das ist **kein
menschlicher Playtest**: kein Zielen mit der Maus, kein bewusstes Ausweichen,
kein Einkauf. Welle 20 wurde als Prüfstand gestartet (`-ws2wavecadenceproof=20`),
also ohne Upgrades aus dem normalen Spielverlauf.

## Läufe

| Lauf | Zeit | Ergebnis | Kills | Level | Material |
| --- | --- | --- | ---: | ---: | ---: |
| A: Welle 1–3 | 11:38:20–11:40:04 | Niederlage in Welle 3 nach 26 s | 114 | 7 | 160 |
| B: Welle 20, unverwundbar | 11:41:06–11:42:37 | Welle 20 per Timer beendet | 13 | 3 | 66 |
| C: Welle 20, normal | 11:43:41–11:43:52 | Niederlage nach 11 s | 0 | 1 | 46 |

## Tempo und Wellen

| Welle | Dauer | Queue | Höchste gleichzeitig | FPS Durchschnitt |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 20 s (geschafft) | 67 | 33 | 138–210 |
| 2 | 25 s (geschafft) | 77 | 43 | 192–240 |
| 3 | 30 s (Tod nach 26 s) | 85 | 43 | 183–196 |
| 20 | 90 s (Timer) | 444 | 329 | 167–191 |

Welle 1 startete 11:38:20, Welle 2 um 11:38:58 (38 s später: 20 s Welle + 18 s
Shop), Welle 3 um 11:39:38 (40 s später). Die FPS lagen bei 167–240. Ein
einmaliger Ausreißer von 1,4 fps in Welle 1 (t = 18 s) ist ein Lade-/Shader-Hitch,
kein Dauerwert; der kleinste Dauerwert in Welle 20 war 30,1 fps bei 329 Gegnern.

Spawn-Reste in Welle 20: 319 von 444 gespawnt, **125 blieben in der Queue**,
46 `unsafe`-Drops. Spawns je 15 s: 70 / 69 / 55 / 75 / 50 / **0**. Ab t = 75 s
kam kein Gegner mehr, weil der Alive-Cap 320 erreicht war. Das ist der bereits
dokumentierte offene Punkt, nicht neu und nicht geändert.

## Trefferbild

**Spieler nimmt Schaden** (30 Treffer in Welle 1–3, 247,46 Schaden gesamt):

| Welle | Treffer | Schaden | davon Projektil |
| ---: | ---: | ---: | ---: |
| 1 | 7 | 41,97 | 2 × 10,62 |
| 2 | 4 | 21,86 | 2 × 10,89 |
| 3 | 19 | 183,63 | 17 Treffer, 183,6 |

Welle 3 tötet mit 17 Projekttreffern in 26 s bei 146 maximalen LP. Kontakt
macht 0,05–0,16 je Tick (7 Treffer, 0,37 gesamt), ist also kein Killer.

**Die Wellenrampe erreicht die Salven wirklich** (aus den Trefferwerten
zurückgerechnet, Wellenfaktor 1,18 / 1,24 / 1,75):

| Flachwert | Welle 1 | Welle 3 | Welle 20 |
| ---: | ---: | ---: | ---: |
| 9 | 10,62 | – | 15,75 |
| 12 | – | – | 21,00 |
| 18 | – | – | 31,50 |

Der Trace nennt den Schützen nicht, darum sind hier nur die zurückgerechneten
Flachwerte belegt, keine Gegnernamen.

**Trefferzeichen und Lesbarkeit** (Bilder in `Build/playtest-20261210/`):

- `shots-r114-w13/damage.png`: Treffer auf den Spieler, rote Kreuzmarken und
  rote Trefferwäsche, HUD 111/122 LP, Welle 1 mit 21/23 Gegnern.
- `shots-r114-w13/shot-113852-08.png`: Welle 1 geschafft, Stufenaufstieg mit
  drei Karten (Explosionsgröße, Durchschlag, Rückstoß), 38 Kills.
- `shots-r114-w13/shot-114008-25.png`: Niederlage, 0/146 LP, 114 Kills, 183 fps.
- `shots-r114-w20-invuln/shot-114230-16.png`: Welle 20, 326/326 Gegnern, FPS 156.
  Die Gegner sind eine **geschlossene Masse**; einzelne Typen sind nicht mehr zu
  trennen. Über der Masse steht „KOLOSSWACHE · PHASE 1 · 100 %“, obwohl der
  Start-Log `bossWave=0` meldet. Der bekannte HUD-Punkt ist damit erneut belegt.

Trefferfeedback-Zähler in Welle 20: 1171 / 152 / 19 Treffer je Stufe, höchstens
8 / 8 / 2 Marken gleichzeitig sichtbar. Im 5-Sekunden-Sample war keine Marke
aktiv, das ist kein Widerspruch, sondern der Abtastzeitpunkt.

**Waffenwirkung:** In den Wellen 1–3 feuert der Löschstrahl 217-mal, trifft 1114-mal
und tötet 114-mal (5,1 Treffer je Schuss, 0,10 Kills je Treffer). In Welle 20
sind es 2353 Treffer für 13 Kills. Die Startwaffe trägt Welle 20 nicht.

## Gefundene Punkte

1. **Volley-Rampe wirkt im echten Lauf.** Gleicher Flachwert wächst von Welle 1
   zu Welle 20 um 48 % (9 → 10,62 / 15,75).
2. **Gefahr ab Welle 3 ist belegt.** 17 Projekttreffer in 26 s töten trotz
   Level 7 und 146 LP.
3. **Welle 20 verliert 125 von 444 Gegnern** an den Alive-Cap; 46 Spawns
   scheitern an `unsafe`. Ab t = 75 s kommt nichts mehr nach.
4. **Boss-Balken ohne Boss** in Welle 20 (`bossWave=0`, HUD „PHASE 1 · 100 %“).
5. **Lesbarkeit bei 326 Gegnern:** eine Masse, keine Typen erkennbar.
6. **Welle 20 ohne Upgrades ist nicht spielbar** (Tod nach 11 s, 0 Kills). Das
   ist ein Prüfstand-Ergebnis, kein Balancing-Urteil.

## Belege

`Build/playtest-20261210/`:

- `r114-w13-game.log`, `r114-w13.trace.log`, `shots-r114-w13/` (32 Bilder)
- `r114-w20-invuln-game.log`, `r114-w20-invuln.trace.log`, `shots-r114-w20-invuln/` (19 Bilder)
- `r114-w20-real-game.log`, `r114-w20-real.trace.log`, `shots-r114-w20-real/`
- Startskripte: `run-w13.ps1`, `run20.ps1` (nur Tastatureingabe ins eigene Fenster)

Der Ordner `Build/` ist nicht versioniert. Die Zahlen in diesem Bericht stammen
aus diesen Dateien, nicht aus einer Schätzung.
