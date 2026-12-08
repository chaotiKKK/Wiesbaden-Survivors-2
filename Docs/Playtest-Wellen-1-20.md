# Playtest Wellen 1–20 — HealthPerWave / DamagePerWave

Zweck: belegen, **wo Gegner zu lange halten** und **wo der Schaden kippt**, damit
`HealthPerWave` (aktuell **0,18**) und `DamagePerWave` (aktuell **0,03**) in
`Source/WS2Gameplay/Private/WS2WaveCadence.cpp:34–38` gezielt justiert werden
können. Dieses Dokument nennt die Befunde; die Tabellen stehen in der Ausgabe
von `Tools/playtest_waves.py`. Wellen 1–20 heißt hier **bosslos**: Welle 20 ist
im Produkt die Boss-Welle, aber ohne Spieler-Zielen kann ein Headless-Lauf den
Boss nicht töten; die 90-s-Endwelle ist deshalb die bosslose Variante
(`-ws2noboss=1`). Der gemessene Pass vom 6. Dezember 2026 steht unten.

## Läufe und Reproduktion

Die Headless-Läufe starten die Arena `kurpark`, Held `leonidas` (200 HP,
Startwaffe `loeschwasser`), ohne Bosse, ohne Spielereingabe; `-ws2auto` fährt
Shop und Wellenwechsel automatisch. Lauf D ist eine alte Aufnahme (Build 0.2.0)
und dient nur als Größenordnung, nicht als Beleg für den aktuellen Stand.

| Lauf | Kommandozeilen-Kern | Zweck | Beleg |
|---|---|---|---|
| A | `-ws2full=1 -ws2fast=100 -ws2auto=60 -ws2quit=150 -ws2noboss=1 -ws2invuln=1 -ws2wavecadencetrace=1 -ws2damagetrace=1` | alle 20 Wellen, Struktur/Spawns | `Build/playtest_full.log`, `Build/playtest_full.trace.log` |
| B | wie A, aber **ohne** `-ws2invuln=1`, `-ws2quit=45` | echter eingehender Schaden, Überlebensfenster | `Build/playtest_damage.log`, `Build/playtest_damage.trace.log` |
| C | wie A, aber **ohne** `-ws2fast`, Standard-Cadence, `-ws2quit=1050` (exakt im Skelett unten) | echte 20–90-s-Wellen, Standard-Roster Welle 1–17 voll, 18 abgeschnitten | `Build/playtest_standard.log`, `Build/playtest_standard.trace.log` |
| E | wie C, aber `-ws2wavecadenceproof=19`, `-ws2quit=260` | Welle 19/20 real-zeitig, gleicher `StartWave`-Pfad | `Build/playtest_s19.log`, `Build/playtest_s19.trace.log` |
| D | historische Spielspur (Mensch, 4.12.2026, **Build 0.2.0**, Held Ranger) | nur Größenordnung: Treffer/HP-Kurve Welle 1–10 einer alten Version | `Build/ranged-warnings/final/campaign/events.trace` |

Kanonischer Lauf C (A/B/E unterscheiden sich nur in den Flags der Tabelle; die
Trace-/Log-Pfade stehen dort):

```bash
EXE="C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe"
P="C:/Users/HP/.config/freebuff-desktop/local-projects/8bca0768-4b09-46b6-a759-12c2f59f0cf8"
"$EXE" "$P/WiesbadenSurvivors2.uproject" "L_Arena?autostart=1?arena=kurpark" \
  -game -nullrhi -unattended -nosound -nosplash -abslog="$P/Build/playtest_standard.log" \
  -ws2full=1 -ws2wavecadence=standard -ws2auto=60 -ws2quit=1050 -ws2noboss=1 \
  -ws2shot=-1 -ws2invuln=1 -ws2trace="$P/Build/playtest_standard.trace.log" \
  -ws2wavecadencetrace=1 -ws2damagetrace=1
```

**Tabellenquelle.** Alle Tabellen und Markerlisten zu Kurve/HP/TTK,
Kontakt/Melee, Roster/Spawns, Treffern und historischer Spur erzeugt:

```bash
# A + B + D
python Tools/playtest_waves.py \
  --trace Build/playtest_full.trace.log \
  --damage Build/playtest_damage.trace.log \
  --campaign Build/ranged-warnings/final/campaign/events.trace
# C (Welle 1–18, Standard-Cadence)
python Tools/playtest_waves.py --trace Build/playtest_standard.trace.log
# E (Welle 19/20, Cadence-Fixture)
python Tools/playtest_waves.py --trace Build/playtest_s19.trace.log
```

`--trace` nimmt absichtlich nur einen Lauf; der C-Aufruf deckt Welle 1–18, der
E-Aufruf Welle 19/20. Wegen des Default-`--damage` geben C/E zusätzlich die
B-Treffer aus; für Roster und Spawns zählt der Trace-Abschnitt. Das Werkzeug
startet keine Läufe, sondern liest `WS2WaveCadence.cpp`, `Data/enemies.csv`,
`Data/weapons.csv` und die Traces; so bleiben Doku und Code synchron. Die Ausgabe ist die **einzige Quelle der
Mess-Tabellen**; dieses Dokument wiederholt keine Messzeilen. Die Vorher-Werte
des Passes sind aus `1,22 + 0,49·(Welle−1)` und dem Rüstungsfaktor `0,5` exakt
rekonstruierbar, die Nachher-Werte aus der aktuellen Skriptausgabe.

Hinweis: `-ws2fast=100` wird intern auf `PaceScale = 0,1` geklemmt
(`WS2WaveDirector.cpp:151–166`), also **10×** kürzere Wellen, nicht 100×. Die
Nominaldauern 20…60…90 s werden zu 2…6…9 s; dadurch enden späte Wellen, bevor
die Queue leergespawnt ist. `-ws2auto` (Proof-Modus) erzwingt im schnellen Lauf
`legacy` statt `standard`; Lauf C hebt das mit `-ws2wavecadence=standard` auf.

## Befunde

### A/B/D — Struktur, Treffer, Größenordnung

- **A (20 Wellen, 10×):** Queue 21 → 168, Spawns 4 → 71. Ab Welle 14
  stagnieren die Spawns bei ~71, Welle 20 bei 60; Ursache ist das gekürzte
  2–9-s-Fenster (W14–19 je 6 s, W20 9 s), **kein** Balancing-Effekt. Neue Typen ab W5/6 (Tank, Leech, Charger), ab W10
  (Sirene, Wächter) und ab W14 (Kolosswache); den Abschluss macht der Timer
  (Boss-Zweig aus).
- **B (ohne Unverwundbarkeit):** Welle 1–8 vollständig überlebt, Welle 9 nach
  3 s per Auto-Quit. MaxHp vor Welle 7 auf 212; Treffer nur `projectile 6,0`
  (W7 212→206, W8 206→200), kein Kontakt-Treffer, kein Down.
- **D (Build 0.2.0, nur Größenordnung):** 32 echte Pawn-Treffer (die 65 Zeilen
  enthalten zusätzlich 32 HUD-`VIEW`-Cues und 1 `SHOT`-Marke). Welle 1
  `contact ≈0,01` pro Tick, W3 `6`, W4 `8`, W5 `6`, W6 `10`, W7–10 je `15`;
  Spieler-HP 103,6–174,0. Der Sprung 6 → 15 passt zur heutigen Code-Formel
  (`Xp·2`) und entsteht durch neue Gegnertypen, nicht durch `DamagePerWave`.

### C/E — echte Roster- und Spawn-Verteilung

Lauf C fuhr Welle 1–17 vollständig und Welle 18 zur Hälfte (Auto-Quit bei
151/265 Spawns). Welle 19/20 kamen über das Cadence-Fixture aus demselben
`StartWave`-Pfad: W19 287/287, W20 437 Queue / 373 Spawns; 64 Einträge blieben
offen (Aufschlüsselung unter Grenzen). Welle 19 lief 60 s, Welle 20 95,4 s. Bis Welle 17 wurde **jede Queue vollständig
gespawnt** (Spawns = Queue), anders als in A, wo das 10×-Fenster die Queue
abschneidet — für Druck und Balancing zählt C/E, nicht A.

Neue Gegnertypen im Standard-Roster: W1 runner/walker/swarm/shooter, W3 flyer,
W4 exploder/spinner, W5 tank/spitter/weaver, W6 charger/leech/mortar, W7
bomber/spliter/healer, W8 sentinel/shielder, W9 mirror/summoner/shielded, W10
siren/blinker, W11 elite/juggernaut, W12 ghost/vampire. Die vollständigen
Typen-/Spawn-Zahlen stehen in der Trace-Tabelle der Skriptausgabe.

### HealthPerWave: Ausgangsstand (0,49)

`EnemyHealthScale = 1,22 + 0,49·(Welle−1)` (W1 1,22×, W20 10,53×, **8,6-fach**).
HP und TTK sind aus dem exakten Spawn-Pfad (`Enemy.MaxHp = Def.Hp ·
HealthScale`, `WS2Crowd.cpp:1204`) und der Rüstungs-Mitigation (`Remaining −
0,5·Rüstung`; heute `MitigateEnemyDamage`, `WS2Crowd.cpp:3510–3513`, Aufruf
`3539`) berechnet; Roster und Spawn sind durch C/E belegt, einen
Spieler-Treffer auf diese Gegner gibt es in keinem Headless-Lauf (kein
Auto-Zielen). TTK-Referenzen ohne Crit (Waffe `loeschwasser`): **T0** 6 / 0,30 s
= 20 DPS, **T1** 10 / 0,28 s = 35,7, **T2** 16 / 0,26 s = 61,5, **T3** 26 / 0,24 s
= 108,3. Panzer-Rüstung 7, Elite 9, Koloss 12; Heilung/Schild nicht eingerechnet.
Die vollständige **Nachher**-Tabelle (HP und TTK Panzer/Elite, 0,18) steht in
der Skriptausgabe; die Vorher-Zeilen (0,49) folgen aus der Formel oben.

Marker (>5 s Haltezeit, mit Rüstung):

- **Schlurfer (Walker): @T0 ab Welle 9** (102,8 HP → 5,1 s); @T2/T3 nie.
- **Panzer (erster Spawn W5): @T0 ab W5** (184 HP, 8,3 effektive DPS → 22 s),
  @T2 **ab W7** (5,0 s), @T3 **ab W16** (5,3 s).
- **Elite (erster Spawn W11): @T0 ab W11** (581 HP → 116 s), @T2 ab W11 (13,1 s),
  @T3 ab W11 (6,5 s). Die reine HP-Kurve läge für T2/T3 bei W4/W9; der erste
  Spawn entscheidet.
- **Koloss (erster Spawn W11; Lauf A W14): @T0 0 Schaden/Treffer** (Rüstung 12
  ≥ 12 Schaden, nie killbar), @T2 ab W11 (15,3 s), @T3 ab W11 (7,1 s).
- Ohne Rüstung überschreitet Elite @T2 die 5 s schon in Welle 6 (348,6 HP ÷
  61,5 = 5,7 s); die Rüstung hebt die T0-Haltezeit auf das Vierfache
  (6→1,5 Schaden/Treffer), T2 auf ×1,39, T3 auf ×1,21.

Fazit Hold: Das Problem ist **HealthPerWave 0,49** gegen eine Spieler-DPS-Kurve,
die pro Waffe nur 20 → 108 DPS (5,4×) wächst, während die Gegner-HP 8,6× steigen.
Mit Startwaffe hält der Schlurfer ab Welle 9 und der Panzer ab seinem ersten
Spawn (W5) länger als 5 s; die Elite ab Welle 11 (T0 116 s, T2 13,1 s, T3 6,5 s).
Ab Welle 11 kommt der Koloss ins Standard-Roster (A: W14), gegen den T0 **0
Schaden** macht — er ist mit Startwaffe dauerhaft unkillbar. Dazu kommt die
flache Rüstungs-Mitigation, die kleine Waffen fast neutralisiert (Elite 1,5
statt 6 Schaden pro Treffer).

### Nachher-Messung nach dem Pass

Angewendet wurden zwei unabhängig gemessene Ursachen: `HealthPerWave 0,18`
statt 0,49 in `WS2WaveCadence.cpp` und `ArmorMitigationPerPoint 0,30` statt 0,5
in `WS2Crowd.cpp`. 0,18 bringt Elite T3 in Welle 20 unter 5 s; 0,30 setzt den
Startwaffen-Treffer gegen 12 Rüstung nicht mehr auf 0. Waffenwerte und
eingehende Schadenskurve blieben unverändert.

Kernwerte (vollständige Nachher-Tabelle in der Skriptausgabe):

- Elite T3 W20 **11,2 → 4,5 s**, Elite T2 W20 **22,6 → 8,6 s**.
- Panzer T3 W20 **6,5 → 2,7 s**, Panzer T2 W20 **12,7 → 5,0 s**.
- Koloss T3 W20 **7,1 → 4,8 s**; Startwaffe am Koloss **2,4 statt 0 Schaden**
  pro Treffer, TTK „nie“ → 36,2 s beim ersten Spawn (W11) bzw. 55,7 s in W20.
- Alle 80 Tabellenvergleiche (20 Wellen × Panzer/Elite × T2/T3) sind gleich
  oder besser; auch alle 60 T0-Vergleiche (20 Wellen × Elite/Panzer/Koloss)
  sind gleich oder besser. Kein T3-Marker der vier verfolgten Typen liegt
  nachher über 5 s.
- Die T2-Marker für Elite/Koloss ab W11 und Panzer ab W20 bleiben bestehen,
  sind aber deutlich gesunken und keine neue Ausreißerwelle.
- Die Startwaffe bleibt gegen die späte Kolosswache schwach; das ist bewusst
  keine T0-Zielmarke, sondern eine Verbesserung von „nie“ auf 36–56 s.

Die Kontakt-/Melee-Schadenswerte sind unverändert, weil weder `DamagePerWave`
noch Gegner-Schadenswerte angefasst wurden.

### Wo der Schaden kippt (DamagePerWave 0,03)

`EnemyDamageScale = 1,18 + 0,03·(Welle−1)` (1,18× → 1,75×, **nur +48 %**) wirkt
auf `Enemy.Damage` (Kontakt-Ticks und Melee-Schwünge; `WS2Crowd.cpp:1208`,
`WS2CrowdMelee.cpp:133`). Alles andere nutzt eigene, **nicht** mit
`DamagePerWave` skalierte Werte:

- Shooter/Spitter-Bolt: fest **6** (`WS2EnemyShooter.cpp:19`, `107`).
- Ranged/Bomber: `max(6, Xp·2 + Dmg)` (`WS2Crowd.cpp:2452`) — Shooter 6, Bomber 15.
- Sirene/Wächter/Spiral: `max(5, Xp·2)` (`WS2Crowd.cpp:2457–2470`) — Sirene
  **14 × 10 Schuss = 140**, Wächter **12 × 8 = 96**, Spiral 5 × 8 = 40.
- Mörser: **fester Treffer 10** (`WS2EnemyMortar.cpp:17`, `160`).
- Exploder: `max(12, Enemy.Damage + 8)` = **12 konstant** — der Zünder hat
  `dmg=0` (`Data/enemies.csv`), also wirkt `DamagePerWave` hier nicht.
- Boss-Ladestoß: `max(16, Enemy.Damage)` mit `Enemy.Damage = Def.Dmg` **ohne**
  Scale (`WS2Crowd.cpp:1293`, `WS2BossAttacks.cpp:154`) — 22/24/28/32 je Boss,
  ebenfalls konstant.

Kontakt-DPS am Körper für Nicht-Melee-Gegner (`Enemy.Damage · 1,8`, Rüstung des
Spielers nicht eingerechnet): W1 → W20 Panzer 27,6 → 41,0, Elite 38,2 → 56,7,
Koloss 34,0 → 50,4; Melee-Schwung Schlurfer 9,4 → 14,0, Läufer 7,1 → 10,5. Die
Fünfer-Tabelle (W1/5/10/15/20) steht in der Skriptausgabe. Schlurfer und Läufer
nutzen Melee-Schwünge (Wert pro Treffer, `WS2CrowdMelee.cpp:133`); der
Kontakt-Zweig ist für sie gesperrt (`WS2Crowd.cpp:2405`).

Der **Kipp-Punkt ist die Zusammensetzung, nicht der Multiplikator**: Ab Welle 10
treten Sirene (140 pro Salve = **70 %** von 200 HP) und Wächter (96 = 48 %) auf,
und zwar im Standard-Roster gleich mehrfach: Welle 10 **6 Sirenen** (840 Punkte
Salve = 4,2× Spieler-HP), Welle 11 8 (5,6×), Welle 15 10 (7×), Welle 19 14
(9,8×), Welle 20 13 (9,1×) plus 5 Wächter, 21 Mörser, 23 Panzer. `DamagePerWave`
steigt im selben Zeitraum nur von 1,45× auf 1,75×. Genau das zeigt die
historische Spur D: 15 pro Projektil ab Welle 7, aber kein
`DamagePerWave`-Wachstum dahinter. `DamagePerWave` ist damit kein sinnvoller
Justierhebel für den gefühlten Schaden — der kommt aus neuen Gegnertypen und
deren flachen Salven. Die 14er-Sirenen-Salve kann bei enger Position fast
treffen; schon 3 von 10 Treffern sind 42 Punkte (21 % HP).

## Justage: Punkt 1 und 2 angewendet, Rest offen

1. **HealthPerWave senken (angewendet).** Ziel war Elite-TTK ≤5 s bei T3 in
   Welle 20. Dafür muss die Health-Scale auf ~4,7 statt 10,53 — also
   `HealthPerWave ≈ 0,18`. Der Wert trifft 4,5 s und hält auch Koloss/Panzer T3
   unter 5 s. Der Kompromiss 0,22–0,26 wurde verworfen, weil er die 5-s-Marke
   bei Elite T3 nicht erreicht; ein Cap wäre ein größerer Eingriff in die Kurve
   und wurde verworfen, nicht als eigener Lauf umgesetzt.
2. **Rüstung entschärfen (angewendet).** Elite 9/Koloss 12 gegen T0 (6 Schaden)
   machten den Koloss faktisch unverwundbar. Der Faktor `0,5·Rüstung` pro
   Treffer liegt jetzt bei **0,30**; damit macht die Startwaffe 2,4 Schaden pro
   Treffer und der Koloss ist killbar (wenn auch langsam). Die Alternative
   „Rüstung ab Welle 10 nicht weiter erhöhen“ wurde nicht zusätzlich getestet.
3. **DamagePerWave ehrlich machen:** Entweder die flachen Salven (Bolt 6,
   Sirene 14, Wächter 12, Bomber 15) mit `EnemyDamageScale` multiplizieren und
   den Slope leicht anheben (**0,06–0,08**), oder `DamagePerWave` bewusst als
   reine Kontakt-/Melee-Kurve dokumentieren und die Bedrohung über Anzahl/Salven
   steuern. Exploder-Blast (12 konstant, Zünder `dmg=0`) und Boss-Ladestoß
   (22–32 je Boss, ohne Scale) würden auch bei steilerem Slope nicht mitwachsen.
   Ein Slope von 0,03 bei nur +48 % über 20 Wellen ist zu flach, um „kippen“ zu
   können; gleichzeitig sind 140-Punkte-Sirenen-Salven bei 200 HP schon ohne
   Slope ein Zwei-Treffer-Tod.
4. **Spieler-HP gegenprüfen:** 200 Basis-HP bei 41–57 Kontakt-DPS in Welle 20
   ist ok, aber Sirenen-/Wächter-Salven umgehen die Kontakt-Kurve komplett.
   Wenn `DamagePerWave` der Hebel sein soll, müssen diese Salven mitskalieren,
   sonst bleibt der Spike konstant.

## Grenzen

- Kein Spieler-Zielen/Schießen im Headless-Lauf: TTK ist aus HP, Rüstung und
  Referenz-DPS **berechnet**, nicht im Spiel gestoppt. Die echten Trefferzahlen
  (Lauf B/D) belegen nur eingehenden Schaden und HP, keine Haltezeiten. Lauf D
  ist zusätzlich Build 0.2.0 und nur eine Größenordnung.
- Lauf A lief im Proof-Modus `legacy`; `-ws2fast` kürzt Wellen auf 10× und
  verhindert das Leerspawen später Queues. Lauf C/E (Standard, real-zeit)
  liefern die echte Roster-/Spawn-Verteilung; Welle 18 ist abgeschnitten,
  Welle 19/20 kommen aus dem Fixture, das exakt `StartWave(TargetWave)` aufruft.
- Welle-20-Rest: 64 Einträge blieben ungespawnt (31 mit Fehlversuch, der in der
  Queue bleibt; mindestens 33 ohne Versuch, da ein Eintrag mehrfach scheitern
  kann). Beim Wellenende verschwinden sie ohne Trace-Zeile; wer die
  Spawn-Auslastung auswerten will, muss das im Blick behalten.
- Kein Boss, keine Sicht-/Screenshot-Prüfung, keine Session mit menschlichem
  Input; Rendersicht und Gefühl sind nicht geprüft. Welle 20 ist im Produkt die
  Boss-Welle; ohne Spieler-Zielen stirbt der Boss nie, deshalb liefen alle
  Headless-Läufe mit `-ws2noboss=1` und die 90-s-Endwelle ist die bosslose
  Variante — die Boss-Endwelle selbst ist nicht abgedeckt.
- Umgebung meldet beim Start `Package ... has been saved with a newer engine
  version` (UE-5.9-Assets in 5.8) — reine Lade-Warnungen, kein Bezug zum
  Balancing.
