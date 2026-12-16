# Combat-Balancing: Waffen, Gegner-HP und Nahkampf-Horden (2026-12-16)

> **Abgrenzung (TTK- und Horden-Nachtrag 16. Dezember 2026):** Die Tabellen und Messläufe in
> diesem Bericht dokumentieren den veröffentlichten 1.1.30-Stand (Elite-Wache
> 205 HP, Kolosswache 208 HP, Panzer 126 HP, TTK-Grenzen 45 s/60 s). Im bereinigten Quellstand
> gelten zusätzlich die engeren Grenzen und HP-Werte aus dem
> [Nachtrag TTK-Spielbarkeit](#nachtrag-ttk-spielbarkeit-quellstand-16-dezember-2026)
> sowie die Zusammensetzung und der Wellendruck aus dem
> [Nachtrag Horden-Pass](#nachtrag-horden-pass-quellstand-16-dezember-2026)
> (Range-Gewichte, Nahkampf-Packs, Wellen-Picks, `MaxAliveCap` 1024). Der
> [Nachtrag Spät-Horden-HP 1.1.32](#nachtrag-spät-horden-hp-1132-16-dezember-2026)
> belegt den veröffentlichten 1.1.32-Stand.

## Ergebnis in Kurzform

Alle Vorher-Werte in diesem Bericht beziehen sich auf den ersten 1.1.30-Build
(den Stand vor dem letzten Balancing-Schritt); die Release-Notizen nennen
zusätzlich die Gesamtwerte gegenüber 1.1.28.

- **Waffen:** Alle 45 Waffen in allen 4 Stufen (180/180 Stufen) machen 22 % weniger Schaden (`×0,78`); Feuerraten, Krit-Werte und Projektilzahlen bleiben unverändert.
- **Gegner-HP:** Die 27 Gegnertypen außer der Brut haben rund 35 % mehr Basis-HP (`×1,35`, auf ganze HP gerundet; tatsächlicher Faktor 1,33–1,38). Der Schwarm-Brut (bisher 8 HP) steigt überproportional auf 18 HP (`×2,25`), damit er nicht von jedem Treffer fällt.
- **Zusammensetzung:** Die Gewichte aller 7 Fernkampf-Typen sinken auf ein Fünftel (`×0,2`), die drei Horden-Kerntypen Läufer/Brut/Walker steigen um 60 % (`×1,6`), Support-Typen sinken auf 60 % (`×0,6`). Pack-Größen, Mindestwellen und Wellenlängen bleiben gegenüber dem ersten 1.1.30-Build unverändert.
- **Messlauf (Kurpark, Petra/Nahkampf, 20 Wellen, ohne Bosse, normaler Shop, deterministisch 60 Hz):** Welle 1 steigt die mittlere Time-to-Kill von **0,775 s auf 3,022 s** (×3,9), die mittleren Treffer pro Kill von **1,16 auf 2,10**, Ein-Schuss-Kills von **58/69 (84 %) auf 1/40 (2,5 %, ein kritischer Hammer-Treffer)**. Über 20 Wellen sinken die Kills von 1.351 auf 814 (−40 %), die Zahl lebender Gegner am Wellenende steigt von 615 auf 641 (Alive-Cap 640; der Wert zählt auch beschworene Gegner).
- **Zusammensetzung im Log:** Der höchste Fernkampf-Anteil sinkt von 4,1 % (Welle 17, 18/437) auf 0,9 % (Welle 10, 3/321); in Welle 17 sinkt er von 4,1 % auf 0,4 % (2/478). In Welle 20 stehen 772 Nahkämpfer zu 2 Fernkämpfern und 19 Support (vorher 644 / 18 / 31).
- **Kein regulärer Ein-Schuss-Kill mehr:** Der stärkste nicht-kritische T0-Einzeltreffer ist der Vorschlaghammer mit 26,91 → 20,99 Schaden; mit Petras +10 % Nahkampf sind das 23,09 und damit weniger als die schwächste Welle-1-Gegner-HP von 23,4 (Brut). Der eine verbliebene 1-Treffer-Kill in Welle 1 ist ein Hammer-Krit (36,9 Schaden auf 31,2-HP-Läufer).

## Balancing-Änderungen

Die Balance-Werte wurden ausschließlich in `Content/Data/enemies.json` und `Content/Data/weapons.json` geändert; `Data/enemies.csv` und `Data/weapons.csv` wurden daraus synchronisiert. Die Health-Kurve (`HealthBase=1.30`, `HealthPerWave=0.26` in `WS2WaveCadence.cpp`) und die Pack-Größen blieben gegenüber dem ersten 1.1.30-Build unverändert. Zusätzlich kamen nur Mess-Logging und die Anhebung von `MaxAliveCap` auf 896 hinzu (siehe Grenzen).

### 1. Waffen-Schaden (alle 45 Waffen, alle 4 Tiers)

Jeder Schadenswert in `Content/Data/weapons.json` wurde mit `0,78` multipliziert (gerundet auf 2 Nachkommastellen; Faktor der 180 Stufen liegt zwischen 0,779 und 0,782). Cooldown, Crit-Chance, Crit-Schaden und Extras sind unverändert.

| Waffe | T0 vorher | T0 nachher | T3 vorher | T3 nachher |
|---|---:|---:|---:|---:|
| `pistol` | 5.80 | 4.52 | 24.50 | 19.11 |
| `smg` | 2.90 | 2.26 | 13.00 | 10.14 |
| `shotgun` | 3.60 | 2.81 | 15.10 | 11.78 |
| `chaingun` | 1.40 | 1.09 | 8.60 | 6.71 |
| `sniper` | 15.80 | 12.32 | 66.20 | 51.64 |
| `medgun` | 4.30 | 3.35 | 18.70 | 14.59 |
| `shredder` | 5.00 | 3.90 | 22.30 | 17.39 |
| `knife` | 9.05 | 7.06 | 24.20 | 18.88 |
| `spear` | 12.64 | 9.86 | 34.60 | 26.99 |
| `hammer` | 26.91 | 20.99 | 74.17 | 57.85 |
| `wrench` | 8.11 | 6.33 | 22.50 | 17.55 |
| `chopper` | 17.94 | 13.99 | 49.00 | 38.22 |
| `nunchaku` | 9.83 | 7.67 | 27.10 | 21.14 |
| `flamer` | 2.20 | 1.72 | 10.80 | 8.42 |
| `railgun` | 18.00 | 14.04 | 64.80 | 50.54 |
| `plasma` | 5.80 | 4.52 | 25.20 | 19.66 |
| `sonic` | 3.60 | 2.81 | 18.00 | 14.04 |
| `loeschwasser` | 3.60 | 2.81 | 18.70 | 14.59 |
| `musiknoten` | 11.50 | 8.97 | 44.60 | 34.79 |
| `nagler` | 5.00 | 3.90 | 20.90 | 16.30 |
| `schrottkanone` | 2.88 | 2.25 | 12.48 | 9.73 |
| `bierwerfer` | 11.50 | 8.97 | 49.00 | 38.22 |
| `magnetmine` | 15.80 | 12.32 | 67.70 | 52.81 |
| `taubenschwarm` | 5.40 | 4.21 | 22.20 | 17.32 |
| `kettensaege` | 6.40 | 4.99 | 18.70 | 14.59 |
| `laserzirkel` | 3.60 | 2.81 | 14.40 | 11.23 |
| `blitzableiter` | 7.90 | 6.16 | 33.80 | 26.36 |
| `ratschlaege` | 7.20 | 5.62 | 30.20 | 23.56 |
| `gravgun` | 10.80 | 8.42 | 43.20 | 33.70 |
| `tesla` | 5.80 | 4.52 | 24.50 | 19.11 |
| `frost` | 8.60 | 6.71 | 36.00 | 28.08 |
| `spore` | 4.30 | 3.35 | 18.70 | 14.59 |
| `photon` | 13.00 | 10.14 | 54.00 | 42.12 |
| `arc` | 7.20 | 5.62 | 32.40 | 25.27 |
| `needle` | 2.20 | 1.72 | 10.80 | 8.42 |
| `vortex` | 1.40 | 1.09 | 5.80 | 4.52 |
| `starfall` | 6.72 | 5.24 | 26.40 | 20.59 |
| `leg_rheingold` | 5.52 | 4.31 | 22.95 | 17.90 |
| `leg_neroberg` | 6.50 | 5.07 | 27.40 | 21.37 |
| `leg_thermal` | 7.20 | 5.62 | 32.40 | 25.27 |
| `dart` | 3.60 | 2.81 | 15.10 | 11.78 |
| `getraenkekisten` | 10.80 | 8.42 | 33.10 | 25.82 |
| `giftblick` | 8.00 | 6.24 | 24.00 | 18.72 |
| `brandmauer_schildstoss` | 17.94 | 13.99 | 48.40 | 37.75 |
| `brandmauer_ordnungsgewehr` | 17.30 | 13.49 | 70.60 | 55.07 |

### 2. Gegner-HP und Spawn-Gewichte (alle 28 Typen)

Kategorie: `range` = zählt als Fernkampf, `support` = Support, sonst `melee`. `minW` und `pack` sind gegenüber dem ersten 1.1.30-Build unverändert.

| Gegner | Kategorie | HP vorher | HP nachher | Faktor | Gewicht vorher | Gewicht nachher | minW | Pack |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| `runner` | melee | 18 | 24 | ×1.33 | 58 | 93 | 1 | 2 |
| `swarm` | melee | 8 | 18 | ×2.25 | 52 | 83 | 1 | 3 |
| `walker` | melee | 32 | 43 | ×1.34 | 46 | 74 | 1 | 2 |
| `flyer` | melee | 21 | 28 | ×1.33 | 12 | 12 | 3 | 1 |
| `shooter` | range | 27 | 36 | ×1.33 | 3 | 0.6 | 3 | 1 |
| `spitter` | range | 35 | 47 | ×1.34 | 2 | 0.4 | 5 | 1 |
| `exploder` | melee | 26 | 35 | ×1.35 | 24 | 26 | 4 | 1 |
| `charger` | melee | 54 | 73 | ×1.35 | 24 | 26 | 6 | 2 |
| `tank` | melee | 93 | 126 | ×1.35 | 20 | 22 | 5 | 1 |
| `healer` | support | 42 | 57 | ×1.36 | 6 | 4 | 7 | 1 |
| `shielder` | support | 64 | 86 | ×1.34 | 9 | 5 | 8 | 1 |
| `summoner` | support | 70 | 95 | ×1.36 | 6 | 4 | 9 | 1 |
| `elite` | melee | 152 | 205 | ×1.35 | 10 | 11 | 11 | 1 |
| `ghost` | melee | 48 | 65 | ×1.35 | 12 | 13 | 12 | 2 |
| `spliter` | melee | 38 | 51 | ×1.34 | 18 | 20 | 7 | 2 |
| `shardling` | melee | 13 | 18 | ×1.38 | 6 | 6 | 999 | 1 |
| `shielded` | melee | 74 | 100 | ×1.35 | 14 | 15 | 9 | 1 |
| `blinker` | melee | 38 | 51 | ×1.34 | 6 | 7 | 10 | 1 |
| `vampire` | melee | 54 | 73 | ×1.35 | 12 | 13 | 12 | 2 |
| `spinner` | range | 45 | 61 | ×1.36 | 3 | 0.6 | 4 | 1 |
| `mortar` | range | 54 | 73 | ×1.35 | 2 | 0.4 | 6 | 1 |
| `weaver` | support | 38 | 51 | ×1.34 | 6 | 4 | 5 | 1 |
| `sentinel` | range | 83 | 112 | ×1.35 | 1 | 0.2 | 8 | 1 |
| `leech` | melee | 35 | 47 | ×1.34 | 10 | 11 | 6 | 2 |
| `bomber` | range | 42 | 57 | ×1.36 | 3 | 0.6 | 7 | 1 |
| `mirror` | melee | 58 | 78 | ×1.34 | 6 | 7 | 9 | 1 |
| `juggernaut` | melee | 154 | 208 | ×1.35 | 10 | 11 | 11 | 1 |
| `siren` | range | 64 | 86 | ×1.34 | 2 | 0.4 | 10 | 1 |

**Gewichtsregeln (gegenüber dem ersten 1.1.30-Build):** Fernkampf (`shooter`, `spitter`, `spinner`, `mortar`, `sentinel`, `siren`, `bomber`) ×0,2, auf eine Nachkommastelle gerundet; Horden-Kern (`runner`, `swarm`, `walker`) ×1,6 und Support (`healer`, `shielder`, `summoner`, `weaver`) ×0,6, jeweils auf ganze Zahlen gerundet; die übrigen Nahkämpfer ×1,1, auf ganze Zahlen gerundet. Ausnahme: `flyer` (12) und `shardling` (6) bleiben unverändert.

## Messaufbau

Beide Läufe nutzten exakt dasselbe Kommando, denselben Seed (deterministischer Campaign-Proof bei festen 60 Hz), dieselbe Arena und denselben Helden mit normalem Shop (kein `nobuy`, kein Fixed-Loadout):

```
UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject "L_Arena?autostart=1?arena=kurpark?hero=petra" -game -nullrhi -unattended -nosound -nosplash \
  -saveddirsuffix=ws2combatbase (vorher) bzw. ws2combatafter (nachher)   -abslog=Build/combat_before.log (vorher) bzw. Build/combat_after.log (nachher) \
  -ws2campaignproof -ws2campaignproofmove -ws2campaignproofevade -ws2campaignproofdeterministic \
  -ws2campaignprooffixedhz=60 -ws2hero=petra -ws2campaignproofstrategy=melee -ws2campaignproofwaves=20 \
  -ws2noboss=1 -ws2invuln=1 -ws2shot=-1   -ws2trace=Build/combat_before.trace (vorher) bzw. Build/combat_after.trace (nachher) \
  -ws2wavecadencetrace=1 -ws2combattrace
```

- **Instrumentierung:** `COMBAT ROSTER wave=…` loggt einmal pro Welle die tatsächlich geplante Queue (Gesamtzahl, Nahkampf/Fernkampf/Support, HP-Skala, HP-Bereich und Stückzahl/HP je Typ). `COMBAT KILL wave=… id=… maxhp=… ttk=… life=… hits=…` loggt jeden Nicht-Boss-Kill mit Todeszeit, HP und Trefferzahl. Beide Ausgaben sind reines Logging hinter `-ws2combattrace` bzw. `-ws2wavecadencetrace=1` und ändern kein Gameplay. Implementiert in `WS2WaveDirector.cpp` (Roster) und `WS2Crowd.cpp`/`WS2Crowd.h` (Spawn-/Hit-Zeitpunkte, Kill-Log).
- **Rohdaten:** `Build/combat_before.trace` (PID 39884, `RUN_EXIT:0`, `CAMPAIGN PROOF END wave=20`) und `Build/combat_after.trace` (PID 9048, `RUN_EXIT:0`, `CAMPAIGN PROOF END wave=20`), ausgewertet mit `Build/analyze_combat_trace.py`.
- **Hinweis zu den Bossen:** `-ws2noboss=1` blendet die Boss-Begleitungen aus, damit der Lauf nicht an einem Boss-Stall hängen bleibt und alle 20 normalen Wellen messbar sind. Aussagen gelten für normale Wellen, nicht für Bosskämpfe.
- **Hinweis zur Unverwundbarkeit:** `-ws2invuln=1` verhindert einen vorzeitigen Tod des Messhelden; gemessen werden Kampfdauer und Gegnerdurchsatz, nicht die Überlebensfähigkeit.

## Evidenz A: Gegnerzusammensetzung und HP pro Welle (aus `COMBAT ROSTER`)

Werte sind die Queue-Inhalte der Welle (Anzahl; Prozent der Queue). Vorher/Nachher aus den echten Läufen, nicht aus einer Simulation.

| Welle | Queue v | Nahkampf v | Fernkampf v | Support v | Queue n | Nahkampf n | Fernkampf n | Support n | HP min–max v | HP min–max n |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|---|
| 1 | 118 | 118 (100.0 %) | 0 (0.0 %) | 0 (0.0 %) | 118 | 118 (100.0 %) | 0 (0.0 %) | 0 (0.0 %) | 10.4–41.6 | 23.4–55.9 |
| 2 | 129 | 129 (100.0 %) | 0 (0.0 %) | 0 (0.0 %) | 129 | 129 (100.0 %) | 0 (0.0 %) | 0 (0.0 %) | 12.5–49.9 | 28.1–67.1 |
| 3 | 131 | 130 (99.2 %) | 1 (0.8 %) | 0 (0.0 %) | 135 | 135 (100.0 %) | 0 (0.0 %) | 0 (0.0 %) | 14.6–58.2 | 32.8–78.3 |
| 4 | 148 | 145 (98.0 %) | 3 (2.0 %) | 0 (0.0 %) | 159 | 158 (99.4 %) | 1 (0.6 %) | 0 (0.0 %) | 16.6–93.6 | 37.4–89.4 |
| 5 | 155 | 153 (98.7 %) | 2 (1.3 %) | 0 (0.0 %) | 162 | 162 (100.0 %) | 0 (0.0 %) | 0 (0.0 %) | 18.7–217.6 | 42.1–294.8 |
| 6 | 191 | 185 (96.9 %) | 6 (3.1 %) | 0 (0.0 %) | 195 | 192 (98.5 %) | 0 (0.0 %) | 3 (1.5 %) | 20.8–241.8 | 46.8–327.6 |
| 7 | 207 | 197 (95.2 %) | 3 (1.4 %) | 7 (3.4 %) | 225 | 222 (98.7 %) | 1 (0.4 %) | 2 (0.9 %) | 22.9–266.0 | 51.5–360.4 |
| 8 | 266 | 252 (94.7 %) | 6 (2.3 %) | 8 (3.0 %) | 295 | 293 (99.3 %) | 1 (0.3 %) | 1 (0.3 %) | 25.0–290.2 | 56.2–393.1 |
| 9 | 279 | 257 (92.1 %) | 4 (1.4 %) | 18 (6.5 %) | 314 | 307 (97.8 %) | 0 (0.0 %) | 7 (2.2 %) | 27.0–314.3 | 60.8–425.9 |
| 10 | 307 | 283 (92.2 %) | 6 (2.0 %) | 18 (5.9 %) | 321 | 305 (95.0 %) | 3 (0.9 %) | 13 (4.0 %) | 29.1–338.5 | 65.5–458.6 |
| 11 | 303 | 279 (92.1 %) | 6 (2.0 %) | 18 (5.9 %) | 331 | 320 (96.7 %) | 3 (0.9 %) | 8 (2.4 %) | 31.2–600.6 | 70.2–811.2 |
| 12 | 341 | 323 (94.7 %) | 9 (2.6 %) | 9 (2.6 %) | 363 | 356 (98.1 %) | 1 (0.3 %) | 6 (1.7 %) | 33.3–640.6 | 74.9–865.3 |
| 13 | 360 | 343 (95.3 %) | 6 (1.7 %) | 11 (3.1 %) | 400 | 392 (98.0 %) | 1 (0.2 %) | 7 (1.8 %) | 35.4–680.7 | 79.6–919.4 |
| 14 | 381 | 364 (95.5 %) | 7 (1.8 %) | 10 (2.6 %) | 408 | 395 (96.8 %) | 2 (0.5 %) | 11 (2.7 %) | 37.4–720.7 | 84.2–973.4 |
| 15 | 385 | 356 (92.5 %) | 9 (2.3 %) | 20 (5.2 %) | 416 | 404 (97.1 %) | 1 (0.2 %) | 11 (2.6 %) | 39.5–760.8 | 88.9–1027.5 |
| 16 | 418 | 391 (93.5 %) | 12 (2.9 %) | 15 (3.6 %) | 440 | 430 (97.7 %) | 4 (0.9 %) | 6 (1.4 %) | 41.6–800.8 | 93.6–1081.6 |
| 17 | 437 | 408 (93.4 %) | 18 (4.1 %) | 11 (2.5 %) | 478 | 471 (98.5 %) | 2 (0.4 %) | 5 (1.0 %) | 43.7–840.8 | 98.3–1135.7 |
| 18 | 426 | 394 (92.5 %) | 14 (3.3 %) | 18 (4.2 %) | 483 | 472 (97.7 %) | 1 (0.2 %) | 10 (2.1 %) | 45.8–880.9 | 103.0–1189.8 |
| 19 | 470 | 440 (93.6 %) | 11 (2.3 %) | 19 (4.0 %) | 503 | 497 (98.8 %) | 2 (0.4 %) | 4 (0.8 %) | 47.8–920.9 | 107.6–1243.8 |
| 20 | 693 | 644 (92.9 %) | 18 (2.6 %) | 31 (4.5 %) | 793 | 772 (97.4 %) | 2 (0.3 %) | 19 (2.4 %) | 49.9–961.0 | 112.3–1297.9 |
| **Σ 1–20** | **6145** | **5791 (94.2 %)** | **141 (2.3 %)** | **213 (3.5 %)** | **6668** | **6530 (97.9 %)** | **25 (0.4 %)** | **113 (1.7 %)** | | |

**Typverteilung der Wellen mit den meisten Gegnern (Auszug, vollständig in den Trace-Dateien):**

| Welle | Vorher (Typen) | Nachher (Typen) |
|---:|---|---|
| 1 | runner:36@23.4, swarm:54@10.4, walker:28@41.6 | runner:36@31.2, swarm:54@23.4, walker:28@55.9 |
| 5 | exploder:10@60.8, flyer:4@49.1, runner:38@42.1, shooter:2@63.2, swarm:69@18.7, tank:8@217.6, walker:24@74.9 | exploder:12@81.9, flyer:2@65.5, runner:48@56.2, swarm:69@42.1, tank:3@294.8, walker:28@100.6 |
| 10 | blinker:2@138.3, charger:24@196.6, exploder:12@94.6, flyer:3@76.4, healer:5@152.9, leech:16@127.4, mirror:1@211.1, mortar:3@196.6, runner:56@65.5, shielded:5@269.4, shielder:4@233.0, shooter:1@98.3, siren:1@233.0, spitter:1@127.4, spliter:28@138.3, summoner:5@254.8, swarm:75@29.1, tank:11@338.5, walker:50@116.5, weaver:4@138.3 | blinker:3@185.6, charger:20@265.7, exploder:10@127.4, flyer:4@101.9, healer:2@207.5, leech:2@171.1, mirror:2@283.9, mortar:1@265.7, runner:68@87.4, shielded:7@364.0, shielder:1@313.0, spinner:2@222.0, spliter:10@185.6, summoner:7@345.8, swarm:108@65.5, tank:13@458.6, walker:58@156.5, weaver:3@185.6 |
| 17 | blinker:3@207.5, bomber:5@229.3, charger:20@294.8, elite:4@829.9, exploder:14@142.0, flyer:5@114.7, ghost:8@262.1, healer:5@229.3, juggernaut:8@840.8, leech:18@191.1, mirror:3@316.7, mortar:1@294.8, runner:80@98.3, sentinel:2@453.2, shielded:12@404.0, shielder:4@349.4, shooter:2@147.4, siren:5@349.4, spitter:3@191.1, spliter:26@207.5, summoner:1@382.2, swarm:111@43.7, tank:8@507.8, vampire:14@294.8, walker:74@174.7, weaver:1@207.5 | charger:20@398.6, elite:8@1119.3, exploder:10@191.1, flyer:5@152.9, ghost:12@354.9, healer:1@311.2, juggernaut:11@1135.7, leech:22@256.6, mirror:3@425.9, mortar:1@398.6, runner:98@131.0, shielded:8@546.0, shielder:2@469.6, spinner:1@333.1, spliter:26@278.5, summoner:1@518.7, swarm:147@98.3, tank:5@688.0, vampire:12@398.6, walker:84@234.8, weaver:1@278.5 |
| 20 | blinker:13@237.1, bomber:5@262.1, charger:40@337.0, elite:4@948.5, exploder:32@162.2, flyer:18@131.0, ghost:38@299.5, healer:7@262.1, juggernaut:16@961.0, leech:22@218.4, mirror:9@361.9, mortar:3@337.0, runner:106@112.3, shielded:17@461.8, shielder:9@399.4, shooter:5@168.5, siren:2@399.4, spinner:3@280.8, spliter:28@237.1, summoner:5@436.8, swarm:141@49.9, tank:20@580.3, vampire:20@337.0, walker:120@199.7, weaver:10@237.1 | blinker:6@318.2, bomber:2@355.7, charger:40@455.5, elite:9@1279.2, exploder:19@218.4, flyer:12@174.7, ghost:10@405.6, healer:5@355.7, juggernaut:13@1297.9, leech:18@293.3, mirror:11@486.7, runner:126@149.8, shielded:13@624.0, shielder:8@536.6, spliter:50@318.2, summoner:3@592.8, swarm:255@112.3, tank:12@786.2, vampire:34@455.5, walker:144@268.3, weaver:3@318.2 |

Beispiele für neue effektive HP (`Basis-HP × HealthScale`):

| Typ | Welle 1 (×1,30) vorher → nachher | Welle 10 (×3,64) vorher → nachher | Welle 20 (×6,24) vorher → nachher |
|---|---:|---:|---:|
| `swarm` | 10.4 → 23.4 | 29.1 → 65.5 | 49.9 → 112.3 |
| `runner` | 23.4 → 31.2 | 65.5 → 87.4 | 112.3 → 149.8 |
| `walker` | 41.6 → 55.9 | 116.5 → 156.5 | 199.7 → 268.3 |
| `shooter` | 35.1 → 46.8 | 98.3 → 131.0 | 168.5 → 224.6 |
| `tank` | 120.9 → 163.8 | 338.5 → 458.6 | 580.3 → 786.2 |
| `juggernaut` | 200.2 → 270.4 | 560.6 → 757.1 | 961.0 → 1297.9 |

## Evidenz B: Time-to-Kill, Treffer pro Kill, Ein-Schuss-Kills und Schüsse pro Kill (aus `COMBAT KILL` / `WEAPON STATS`)

Definitionen: `TTK` = Zeit vom ersten Treffer bis zum Tod (Mittelwert), `Hits` = Treffer bis zum Tod (Mittelwert), `1-Hit` = Kills mit höchstens einem Treffer, `Schüsse/Kill` = abgegebene Waffenschüsse der Welle geteilt durch Waffen-Kills der Welle. **Exploder-Selbstzerstörungen sind hier nicht als Waffen-Kills gezählt** (sonst würden sie die TTK mit 0 s verfälschen); die Schusszählung selbst ist wellenbasiert und umfasst alle in der Welle abgegebenen Schüsse, der Nenner für `Schüsse/Kill` sind die Waffen-Kills ohne Exploder.

| Welle | Kills v | Kills n | TTK v (s) | TTK n (s) | Hits v | Hits n | 1-Hit v | 1-Hit n | Schüsse/Kill v | Schüsse/Kill n |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 69 | 40 | 0.775 | 3.022 | 1.16 | 2.10 | 58 | 1 | 0.19 | 0.33 |
| 2 | 82 | 57 | 0.789 | 4.070 | 1.10 | 2.11 | 74 | 0 | 0.20 | 0.28 |
| 3 | 98 | 80 | 1.408 | 5.891 | 1.31 | 2.39 | 68 | 0 | 0.20 | 0.25 |
| 4 | 89 | 92 | 1.720 | 4.533 | 1.56 | 2.40 | 47 | 8 | 0.27 | 0.26 |
| 5 | 113 | 89 | 2.424 | 5.356 | 1.70 | 2.71 | 47 | 0 | 0.25 | 0.31 |
| 6 | 122 | 100 | 6.269 | 9.854 | 2.09 | 3.06 | 41 | 0 | 0.25 | 0.30 |
| 7 | 73 | 29 | 2.775 | 8.005 | 2.22 | 4.03 | 30 | 0 | 0.47 | 1.17 |
| 8 | 90 | 94 | 1.242 | 12.977 | 1.31 | 3.59 | 73 | 0 | 0.42 | 0.40 |
| 9 | 31 | 4 | 1.052 | 1.442 | 1.68 | 2 | 16 | 2 | 1.35 | 10.25 |
| 10 | 65 | 26 | 1.254 | 5.061 | 1.45 | 2.58 | 42 | 4 | 0.65 | 1.58 |
| 11 | 33 | 7 | 3.243 | 7.607 | 2.06 | 1.71 | 11 | 4 | 1.21 | 6.00 |
| 12 | 44 | 3 | 3.863 | 11.248 | 2.23 | 4.67 | 15 | 0 | 0.93 | 13.33 |
| 13 | 47 | 14 | 1.934 | 7.641 | 2.09 | 3.36 | 10 | 5 | 0.87 | 2.93 |
| 14 | 55 | 3 | 4.968 | 0.000 | 2.27 | 1 | 1 | 3 | 0.76 | 13.67 |
| 15 | 33 | 21 | 3.580 | 2.846 | 1.85 | 1.52 | 11 | 17 | 1.27 | 2.00 |
| 16 | 39 | 2 | 4.779 | 2.215 | 2.49 | 3 | 4 | 0 | 1.05 | 21.00 |
| 17 | 11 | 8 | 4.508 | 1.835 | 2.82 | 1.38 | 0 | 6 | 3.73 | 5.25 |
| 18 | 36 | 4 | 2.508 | 2.462 | 1.67 | 2 | 16 | 3 | 1.17 | 10.50 |
| 19 | 34 | 1 | 3.111 | 12.658 | 2.29 | 6 | 7 | 0 | 1.24 | 41.00 |
| 20 | 45 | 16 | 2.507 | 2.741 | 1.53 | 1.38 | 23 | 11 | 1.38 | 3.94 |

### Kernzahlen Welle 1–3 (keine Exploder, keine gespawnten Shardlings; reine Erstwellen-Gegner)

| Kennzahl | Welle 1 vorher | Welle 1 nachher | Welle 2 vorher | Welle 2 nachher | Welle 3 vorher | Welle 3 nachher |
|---|---:|---:|---:|---:|---:|---:|
| Waffen-Kills | 69 | 40 | 82 | 57 | 98 | 80 |
| Ø TTK (s) | 0.775 | 3.022 | 0.789 | 4.070 | 1.408 | 5.891 |
| Ø Treffer/Kill | 1.16 | 2.10 | 1.10 | 2.11 | 1.31 | 2.39 |
| 1-Treffer-Kills | 58 | 1 | 74 | 0 | 68 | 0 |
| Schüsse/Kill | 0.19 | 0.33 | 0.20 | 0.28 | 0.20 | 0.25 |

### Aggregat

| Kennzahl | Vorher | Nachher | Veränderung |
|---|---:|---:|---:|
| Kills gesamt (inkl. Exploder) | 1351 | 814 | −40 % |
| Waffen-Kills gesamt (ohne Exploder) | 1209 | 690 | −43 % |
| Waffen-Kills Wellen 1–8 | 736 | 581 | -155 |
| Ø TTK Wellen 1–8 (gewichtet) | 2.394 s | 7.152 s | ×2.99 |
| Ø Treffer/Kill Wellen 1–8 | 1.58 | 2.78 | ×1.76 |
| 1-Treffer-Kills Wellen 1–8 | 438/736 (59.5 %) | 9/581 (1.5 %) | −97 % Anteil |
| Ø TTK Wellen 1–20 (gewichtet) | 2.631 s | 6.713 s | ×2.55 |
| Ø Treffer/Kill Wellen 1–20 | 1.73 | 2.69 | ×1.55 |

Die Einzelwerte der späten Wellen (ab ca. Welle 9) haben kleinere Stichproben und werden von Nahkampf-Kills an heranstürmenden Schwärmen, Spliter-Shardlings und Explodern geprägt; der Nahkampf-Held mit begrenzter Reichweite tötet kaum noch Fernkämpfer, was den Rückgang der Kills und die hohe Zahl lebender Gegner erklärt. Die saubersten TTK-Vergleiche sind Welle 1–3 (alle Gegner laufen in den Nahkampf) sowie das Aggregat Welle 1–8.

### Nicht-kritische Ein-Schuss-Prüfung

Stärkster T0-Einzeltreffer nicht-kritisch: Vorschlaghammer 26,91 → **20,99** Basisschaden; mit Petras Nahkampf-Bonus (+10 %) 23,09. Schwächster Welle-1-Gegner ist die Brut mit 8 → 18 Basis-HP, also 10,4 → **23,4** effektiver HP. Damit liegt selbst der stärkste T0-Nahkampf-Treffer unter der schwächsten Gegner-HP; alle anderen T0-Waffen liegen deutlich darunter (z. B. Pistole 5,80 → 4,52; Scharfschütze 15,80 → 12,32; Schrotflinte 3,60 → 2,81 pro Pellet). Kritische Treffer können weiterhin Einzelziele töten; im Nachher-Lauf war das in Welle 1 genau 1 von 40 Kills (Hammer-Krit auf Läufer) gegenüber 58 von 69 vorher.

## Reproduktion

```
python Build/apply_combat_balance.py          # wendet HP/Gewichte/Waffenschaden an und synchronisiert CSVs (bereits angewendet)
python Build/analyze_combat_trace.py Build/combat_before.trace Build/combat_after.trace
python Build/make_combat_report.py            # erzeugt diesen Bericht neu
```

## Grenzen und offene Punkte

- Keine Bosskämpfe vermessen (`-ws2noboss=1`); Bosse und ihre Begleitwellen können separat geprüft werden.
- Keine Aussage zur Überlebensfähigkeit, weil der Messheld unverwundbar war (`-ws2invuln=1`).
- Die späten Wellen 9–20 haben wegen des Nahkampf-Helden und der überlebenden Horde wenig Waffen-Kills; für diese Wellen ist die Zusammensetzung (Evidenz A) und die Killsumme aussagekräftiger als die TTK-Einzelwerte.
- Spliter-Shardlings spawnen im bestehenden Code mit HP-Skala 1 (13 → 18 HP statt wellenskaliert); das ist vorbestehendes Verhalten und wurde nicht verändert.
- `Tools/check_wave_balance.py` war vor diesem Pass auf dem Stand der Vorgänger-Balance (andere Gewichte, Packs und TTK-Grenzen). Er ist jetzt auf den Stand 2026-12-16 gebracht: neue Pins für alle 28 Gegner-HP und -Gewichte, aktuelle Pack-Größen (`runner/swarm/walker/charger/ghost/spliter/vampire/leech`), gepinnte frühe Wellen (118/129/135), Boss-off-Welle 20 mit 793 Einträgen sowie an die neue Balance angepasste TTK-Obergrenzen. Die Prüflogik (Datenabgleich JSON↔CSV, Spawn-Simulation, Mehrheiten, Monotonie, Wachstumsvergleiche) bleibt erhalten und erkennt echte Abweichungen weiter.
- `MaxAliveCap` in `WS2WaveDirector.cpp` steigt von 640 auf 896, weil der Check die Alive-Cap-Deckung auch für die Boss-off-Welle 20 prüft (793 Queue + 20 Headroom = 813). Die normale Kampagne bleibt unberührt: dort ist die größte Queue 497 (Welle 19), der effektive Cap folgt weiter aus Queue + 20 (maximal 517). Der Messlauf oben wurde noch mit Cap 640 aufgezeichnet.
- Der Balancing-Check läuft mit dem neuen Stand grün (`python Tools/check_wave_balance.py`, Exit 0).

## Prüfungen (alle am 2026-12-16 nach der Datenänderung)

| Prüfung | Kommando / Beleg | Ergebnis |
|---|---|---|
| Editor-Build | `Build.bat WiesbadenSurvivors2Editor Win64 Development` → `Build/combat_build_final.log` | `Result: Succeeded`, `BUILD_EXIT:0` |
| Titeltest 1280×720 | `UnrealEditor.exe … L_Arena -game -RenderOffscreen … -ForceRes -ResX=1280 -ResY=720 -ws2uitest -ws2uitestseedload -saveddirsuffix=ws2uitest1280` → `Build/uitest_load_1280.log` | alle Checks PASS, `EXIT:0` (12 Buttons, 12 Hover, 12 Klicks, Fokusfolge Solo→Multiplayer→Brandmauer→Fusion→Load, Load nicht übersprungen, Laden wiederhergestellt und gestartet, Fokus-Screenshots 1280×720) |
| Titeltest 1024×768 | analog mit `-ResX=1024 -ResY=768 -saveddirsuffix=ws2uitest1024` → `Build/uitest_load_1024.log` | alle Checks PASS, `EXIT:0` (12/12 Hover/Klicks, Fokusfolge inkl. Load, Laden wiederhergestellt und gestartet, Fokus-Screenshots 1024×768) |
| UI-Verifikation | `python Build/verify_title_uitest_load.py` | `VERIFY_EXIT:0`, alle PASS-Zeilen für beide Auflösungen |
| Glyphen | `Build/check_title_font.py` (99 Glyphen, 0 fehlend) und Scan aller vier Lauf-Logs nach `Could not find Glyph`/`LastResort` | 0 Treffer, keine Fehlglyphen-/LastResort-Warnungen |
| Echte Saves/Config | SHA-256 vor/nach (`Build/save_before.txt`, `Build/save_after.txt`): `WS2Profile.sav`, `WS2SoloRun.sav`, `WS2SoloRunBackup.sav`, `GameUserSettings.ini` | byte-identisch, unverändert; Tests liefen nur mit isolierten `-saveddirsuffix`-Ordnern und den Temp-Ausgaben `Saved_ws2uitest1280`, `Saved_ws2uitest1024`, `Saved_ws2combatbase`, `Saved_ws2combatafter` (danach gelöscht) |
| CSV-Sync | `Data/enemies.csv` (28 Zeilen, HP/Gewichte geprüft), `Data/weapons.csv` (180 Zeilen) | 28/28 bzw. 180/180, 0 Abweichungen zu JSON |
| Diff-Hygiene | `git diff --check` | Exit 0, keine Whitespace-Fehler; kein Commit/Push, keine Meshy-Arbeit |

## Nachtrag TTK-Spielbarkeit (Quellstand, 16. Dezember 2026)

Die im vorliegenden Bericht dokumentierten TTK-Grenzen (`MAX_TTK_OUTLIER = 45 s`,
`WAVE_TIER_TTK_MAX = 60 s`) und Gegner-HP (Elite-Wache 205, Kolosswache 208,
Panzer 126) gehören zum veröffentlichten 1.1.30-Paket. Der bereinigte
Quellstand zieht die Grenzen enger und senkt gezielt die Basis-HP der drei
schweren Einzelziele; in diesem Schritt bleiben alle übrigen Gegner-, Spawn-
und Waffendaten unverändert (die späteren Änderungen stehen im Nachtrag
Horden-Pass).

- **Grenzen:** `MAX_TTK_OUTLIER = 30 s` (Welle 20, Pistole T3) und
  `WAVE_TIER_TTK_MAX = 40 s` (wellengerechte Pistole, schlechtester Typ/Welle).
- **Gegner-HP:** Elite-Wache 205 → 145, Kolosswache 208 → 140, Panzer
  126 → 120 (Basis-HP; Rüstung bleibt 9, 12 bzw. 7).
- **Neue TTK-Werte** (Pistole, ohne Crit/Boni, mit Rüstung): Kolosswache
  W11 T2 36,71 s (alt 54,54 s), W12 T2 39,16 s (alt 58,18 s), W20 T3 28,16 s
  (alt 41,84 s); Elite-Wache W11 T2 34,25 s (alt 48,43 s), W12 T2 36,54 s
  (alt 51,66 s), W20 T3 27,57 s (alt 38,98 s); Panzer W7 T1 39,37 s
  (alt 41,34 s), W10 T2 24,82 s (alt 26,06 s), W20 T3 22,01 s (alt 23,11 s).
- **Ergebnis:** `python Tools/check_wave_balance.py` endet mit Exit 0; der
  langsamste Kill mit wellengerechter Pistole ist der Panzer in Welle 7 (T1)
  mit 39,37 s, dahinter die Kolosswache in Welle 12 (T2) mit 39,16 s (Grenze
  40 s). Der schwerste Typ in Welle 20 ist die Kolosswache mit 28,16 s (Grenze
  30 s). Monotonie- und Wachstumsprüfungen bleiben erfüllt. Editor-Build
  `RELEASE_BUILD_OK` (`Build/editor_build_1.1.30_ttk.log`), Guardian-Test
  `Result={Success}` (`Build/automation_guardian_ttk.log`), Doku-Check
  `DOC_ARTIFACTS_OK` (`Build/docs_check_ttk.log`), `git diff --check` Exit 0.
- **Abgrenzung:** Die veröffentlichten 1.1.30-Pakete bleiben unverändert
  (205/208 HP, alte Grenzen). Der Nachtrag ändert neben diesem Bericht nur
  `Content/Data/enemies.json`, `Data/enemies.csv` und
  `Tools/check_wave_balance.py` im Quellstand.

## Nachtrag Horden-Pass (Quellstand, 16. Dezember 2026)

Der Horden-Pass baut auf dem TTK-Nachtrag auf und verändert nur die
Gegnerzusammensetzung und den Wellendruck. Waffen- und Gegner-Schadenswerte
sowie Gegner-HP bleiben unverändert; die TTK-Grenzen 30 s/40 s bleiben grün.

**Geänderte Quelldaten:**

- **Gewichte** (`Content/Data/enemies.json`, `Data/enemies.csv`):
  `runner` 93 → 130, `swarm` 83 → 120, `walker` 74 → 100, `charger` 26 → 30,
  `spliter` 20 → 24; Range: `shooter` 0,6 → 0,3, `spitter` 0,4 → 0,2,
  `spinner` 0,6 → 0,3, `mortar` 0,4 → 0,2, `sentinel` 0,2 → 0,1,
  `bomber` 0,6 → 0,3, `siren` 0,4 → 0,2.
- **Packs** (Daten): `charger`, `ghost`, `leech`, `spliter`, `vampire`
  jeweils 2 → 3; `runner` 2, `swarm` 3, `walker` 2 und alle übrigen Packs
  bleiben unverändert.
- **Wellen-Picks** (`WS2WaveCadence.cpp`): `StandardRosterPicks`
  43 + 7·Welle → 50 + 8·Welle; `BossAccompanimentPicks` 24/36/48/64 →
  28/42/56/75 (Wellenbereiche 1–5/6–10/11–15/16–20).
- **Alive-Cap** (`WS2WaveDirector.cpp`): `MaxAliveCap` 896 → 1024.
- **Tests** (`WS2WaveEntryTest.cpp`): Pack-Erwartungen und Pins auf den neuen
  Stand gezogen (u. a. `QueuePicks(9, …) = 183`, Boss-Welle 42,
  `StandardRosterPicks`: W1 58, 2P W1 93, W5 2P 130, W5 solo 90, W9 183,
  W20 473, Clamp 1096; `ReferencePicks = 122`, Boss-Begleitung 28/75/105,
  `QueuePicks` W5 = 28).
- **Abgeleitete Artefakte:** `Data/enemies.csv` ist mit `enemies.json`
  synchron (28/28 Zeilen; HP, Gewicht, Pack geprüft). Der Balance-Check
  simuliert die alte und die neue Quelle mit Seed 1984 und prüft zusätzlich
  die alten Trace-Queues der Wellen 1–5 (67/77/85/86/25) sowie den Stand vor
  dem Horden-Pass (W1–W3 118/129/135, Boss-off W20 793).
- **Nebenbefund:** Die Test-Pins in `Tools/test_melee_balance_data.py` und
  die DPS-Untergrenzen in `Tools/weapon_balance.py` wurden an den Waffenstand
  nach dem ×0,78-Pass angepasst (7,06/20,99/4,99; Bänder 1,6/2,7/4,2/6,3 als
  Untergrenze). Keine Waffen- oder Gegnerwerte wurden dabei geändert.

### Gegnerzusammensetzung und Druck pro Welle

Exakte Simulation von `BuildSpawnQueue` (Cadence-Picks, Bosswellen-Begleitung,
Packs aus den Daten). `Kern-Horde` = `runner` + `swarm` + `walker`,
`Mehrfach-Pack` = Spawns aus Packs mit Größe ≥ 2. `Fernkampf alt (Sim.)` ist
die deterministische Vergleichssimulation mit den alten Gewichten/Packs; der
frühere echte Messlauf nennt 141/6.145 (2,3 %) Range-Spawns. Support-Typen
zählen in keiner der beiden Nahkampf-/Range-Spalten.

| Welle | Fenster | Spawns vorher | Spawns neu | Faktor | Spawns/s vorher | Spawns/s neu | Nahkampf vorher | Nahkampf neu | Kern-Horde vorher | Kern-Horde neu | Fernkampf vorher | Fernkampf neu | Fernkampf alt (Sim.) | Mehrfach-Pack vorher | Mehrfach-Pack neu | Alive-Cap |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 20 s | 118 | 138 | 1.17x | 5.90 | 6.90 | 118 | 138 | 118 | 138 | 0 (0.0%) | 0 (0.0%) | 1 (1.5%) | 118 | 138 | 320 |
| 2 | 25 s | 129 | 147 | 1.14x | 5.16 | 5.88 | 129 | 147 | 129 | 147 | 0 (0.0%) | 0 (0.0%) | 1 (1.3%) | 129 | 147 | 320 |
| 3 | 30 s | 135 | 162 | 1.20x | 4.50 | 5.40 | 135 | 162 | 127 | 154 | 0 (0.0%) | 0 (0.0%) | 14 (16.5%) | 127 | 154 | 320 |
| 4 | 35 s | 159 | 184 | 1.16x | 4.54 | 5.26 | 158 | 184 | 150 | 178 | 1 (0.6%) | 0 (0.0%) | 17 (19.8%) | 150 | 178 | 320 |
| 5 | 40 s | 49 | 62 | 1.27x | 1.23 | 1.55 | 49 | 62 | 43 | 59 | 0 (0.0%) | 0 (0.0%) | 6 (24.0%) | 43 | 59 | 320 |
| 6 | 45 s | 195 | 246 | 1.26x | 4.33 | 5.47 | 193 | 243 | 154 | 193 | 0 (0.0%) | 1 (0.4%) | 24 (22.4%) | 178 | 229 | 320 |
| 7 | 50 s | 238 | 282 | 1.18x | 4.76 | 5.64 | 236 | 279 | 179 | 208 | 0 (0.0%) | 1 (0.4%) | 46 (36.8%) | 223 | 256 | 320 |
| 8 | 55 s | 286 | 362 | 1.27x | 5.20 | 6.58 | 279 | 356 | 206 | 282 | 4 (1.4%) | 1 (0.3%) | 45 (29.8%) | 264 | 336 | 382 |
| 9 | 60 s | 325 | 386 | 1.19x | 5.42 | 6.43 | 319 | 382 | 247 | 268 | 1 (0.3%) | 1 (0.3%) | 44 (25.7%) | 297 | 346 | 406 |
| 10 | 60 s | 69 | 91 | 1.32x | 1.15 | 1.52 | 69 | 90 | 43 | 68 | 0 (0.0%) | 0 (0.0%) | 8 (20.0%) | 61 | 83 | 320 |
| 11 | 60 s | 344 | 423 | 1.23x | 5.73 | 7.05 | 335 | 411 | 230 | 295 | 2 (0.6%) | 0 (0.0%) | 42 (21.3%) | 292 | 364 | 443 |
| 12 | 60 s | 350 | 461 | 1.32x | 5.83 | 7.68 | 343 | 458 | 220 | 328 | 1 (0.3%) | 0 (0.0%) | 55 (26.4%) | 288 | 412 | 481 |
| 13 | 60 s | 380 | 493 | 1.30x | 6.33 | 8.22 | 373 | 484 | 265 | 350 | 1 (0.3%) | 1 (0.2%) | 60 (27.3%) | 321 | 440 | 513 |
| 14 | 60 s | 420 | 519 | 1.24x | 7.00 | 8.65 | 410 | 512 | 293 | 363 | 1 (0.2%) | 0 (0.0%) | 62 (27.1%) | 369 | 462 | 539 |
| 15 | 60 s | 91 | 111 | 1.22x | 1.52 | 1.85 | 87 | 109 | 62 | 78 | 1 (1.1%) | 0 (0.0%) | 9 (17.0%) | 76 | 96 | 320 |
| 16 | 60 s | 443 | 559 | 1.26x | 7.38 | 9.32 | 430 | 552 | 303 | 380 | 2 (0.5%) | 1 (0.2%) | 61 (24.2%) | 377 | 497 | 579 |
| 17 | 60 s | 466 | 612 | 1.31x | 7.77 | 10.20 | 455 | 609 | 306 | 407 | 2 (0.4%) | 1 (0.2%) | 56 (21.6%) | 402 | 551 | 632 |
| 18 | 60 s | 492 | 607 | 1.23x | 8.20 | 10.12 | 481 | 592 | 335 | 395 | 4 (0.8%) | 0 (0.0%) | 59 (21.7%) | 425 | 530 | 627 |
| 19 | 60 s | 497 | 614 | 1.24x | 8.28 | 10.23 | 490 | 605 | 323 | 433 | 1 (0.2%) | 1 (0.2%) | 63 (22.7%) | 425 | 535 | 634 |
| 20 | 90 s | 127 | 165 | 1.30x | 1.41 | 1.83 | 124 | 164 | 81 | 108 | 0 (0.0%) | 0 (0.0%) | 18 (26.9%) | 115 | 150 | 320 |

**Kennzahlen:** Normale Kampagne 5.313 → 6.624 Spawns (+24,7 %), jede Welle
strikt mehr Spawns, Mehrfach-Pack-Horden und Kern-Horde (Faktor 1,14–1,32,
Obergrenze 1,35). Range-Spawns 21 (0,40 %) → 8 (0,12 %); höchster
Wellenanteil 1,4 % → 0,4 %; jede Welle mindestens 20 % relativ unter der
alten Vergleichslage. Kern-Horde 3.814 → 4.832 (+26,7 %); Mehrfach-Pack-Spawns
4.680 → 5.963 (90,0 % aller Spawns). Variante ohne Bosse: Welle 20
90 s volle Queue 793 → 992; maximale Queue 992, Alive-Cap 1.012 < 1.024,
alle Wellen halten Queue + 20 ≤ 1.024. Normale Kampagne: maximale Queue 614,
Alive-Cap höchstens 634.

**TTK unverändert grün:** Welle 20 Kolosswache 28,16 s (Grenze 30 s);
langsamster Kill mit wellengerechter Pistole bleibt Panzer Welle 7/T1 mit
39,37 s (Grenze 40 s; Kolosswache W12/T2 39,16 s).

**Prüfungen:** Balance-Check Exit 0 (`Build/balance_check_horde.log`, Report
`Build/gameplay-balance-check.md`); Editor-Build `RELEASE_BUILD_OK`
(`Build/editor_build_1.1.30_horde.log`); `WS2.Combat.WaveEntry.RimBeats` und
`WS2.Combat.Boss.GuardianAura` je `Result={Success}`
(`Build/automation_waveentry_horde.log`, `Build/automation_guardian_horde.log`);
221 Python-Tests (1 übersprungen; 73 relevante in `Build/pytest_horde.log`)
grün (`Build/pytest_all_horde.log`); `weapon_balance.py --check` PASS 45 Waffen /
180 Stufen; Doku-Check `DOC_ARTIFACTS_OK` (`Build/docs_check_horde.log`);
`git diff --check` Exit 0.

**Grenze und Abgrenzung:** Berechnete Werte und Quelltext-/Datenprüfung, kein
Auto-Zielen, kein Trefferbild, keine Android-Messung; ein echter Spiel-, Render-
oder LAN-Test für die Wellen 1–20 bleibt offen. Die veröffentlichten
1.1.30-Pakete bleiben unverändert (alte Gewichte, Packs, Picks, `MaxAliveCap`
896, HP 205/208/126); der Horden-Pass liegt nur im Quellstand vor.

---

## Nachtrag Proof-Läufe finaler Build (e39, 16. Dezember 2026)

Dieser Nachtrag belegt den Endstand auf **einem** finalen Build: Editor-Build
`Build/editor_build_early37.log` (Exit 0), Läufe `e39_*` mit demselben Binary;
gegenüber e37 wurde nur `Build/playtest_horde_20261216/run_batch.sh` um
`-ws2invuln=0` ergänzt. Kein Waffen- oder Gegner-HP-Wert wurde in dieser Runde
geändert; `Content/Data/weapons.json` hat keinen Diff, die vorhandenen Diffs in
`Content/Data/enemies.json`/`Data/enemies.csv` stammen aus dem früheren
Arbeitsstand und wurden nicht angefasst. Kein Commit, kein Push, keine
Release-Änderung.

### Tragende Läufe, Flags und Seeds

Gemeinsame Flags aller vier Läufe (aus `run_batch.sh`):
`L_Arena?autostart=1?arena=kurpark?hero=<hero> -game -nullrhi -unattended -nosound -nosplash -saveddirsuffix=ws2horde_<id> -ws2invuln=0 -ws2campaignproof -ws2campaignproofmove -ws2campaignproofevade -ws2campaignproofdeterministic -ws2campaignprooffixedhz=60 -ws2campaignproofrunseed=81201 -ws2hero=<hero> -ws2campaignproofstrategy=<strat> -ws2campaignproofwaves=20 -ws2shot=-1 -ws2trace=<trace> -ws2wavecadencetrace=1 -ws2damagetrace=1 -ws2combattrace`.
Kein `-ws2noboss`, kein `-ws2fast`. Nahkampf zusätzlich:
`-ws2prooforbitang=2.0 -ws2prooforbitradius=220 -ws2proofbossorbitang=2.0`.
`CAMPAIGN PROOF START` belegt `invulnerable=0`, `move=1`, `last=20`.

| Lauf | Held | Strategie | Seed | Ergebnis | COMPLETE | Kills | Level | Material |
|---|---|---|---:|---|---|---|---:|---:|
| `e39_r_bollwerk_81201` | Bollwerk | ranged | 81201 | victory | wave=20, hp=363.38, time=1071.550 | 3308 | 22 | 3043 |
| `e39_r_bollwerk_81201b` | Bollwerk | ranged | 81201 | victory | wave=20, hp=363.38, time=1071.550 | 3308 | 22 | 3043 |
| `e39_m_greta_81201_r220` | Greta | melee | 81201 | victory | wave=20, hp=357.38, time=1015.967 | 3501 | 21 | 2565 |
| `e39_m_petra_81201_r220` | Petra | melee | 81201 | victory | wave=20, hp=361.12, time=1103.033 | 3770 | 23 | 3339 |

**Determinismus:** `e39_r_bollwerk_81201` und `e39_r_bollwerk_81201b` haben
identischen Seed und identische Flags. Nach Entfernen von PID/Wanduhr-Audio/
`WS2 GUNPLAY`/Omenbert-ID und Sortieren der beiden `PLAYER JOIN`-Zeilen (zwei
Callbacks, Reihenfolge kann tauschen) sind **26.180 Trace-Zeilen mit 0
Unterschieden** gleich; 20/20 `WAVE END`, 4/4 `BOSS DEATH`, `COMPLETE` und
`RUN OUTCOME` sind identisch (`Build/playtest_horde_20261216/determinism_e39.txt`).
Boss-Tode ranged: `bergbahn` 211.933 s/488 Treffer, `sirenkollektiv` 472.017 s/
394, `kochbrunnen` 773.317 s/507, `marktturm` 1071.533 s/927.

### Blockauswertung Fernkampf (Bollwerk, ranged, Seed 81201)

| Block | Zeit s | Kills | Spawns | Kill/s | Spawn/s | Schaden | Normale Treffer ø (Median) | Normale TTK ø s (Median) | 1-Treffer % | Boss (Treffer / TTK s / Phasen / Angriffe) | Überlebende Ende | Range-Anteil |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|---:|
| 1–4 | 123.40 | 98 | 319 | 0.794 | 2.585 | 7.26 | 6.02 (6.0) | 5.24 (3.55) | 1.0 | – | 221 (69.3 %) | 0.0 % |
| 5–9 | 319.58 | 581 | 1238 | 1.818 | 3.874 | 113.57 | 7.37 (6.0) | 7.10 (3.05) | 1.5 | `bergbahn` 488 / 88.50 / 3 / 41 | 657 (53.1 %) | 0.1 % |
| 10–14 | 286.37 | 963 | 1648 | 3.363 | 5.755 | 553.22 | 5.42 (5.0) | 3.59 (1.53) | 6.2 | `sirenkollektiv` 394 / 29.00 / 3 / 14 | 685 (41.6 %) | 0.0 % |
| 15–19 | 302.55 | 1571 | 1816 | 5.193 | 6.002 | 199.02 | 5.32 (4.0) | 2.41 (1.37) | 5.2 | `kochbrunnen` 507 / 43.93 / 3 / 23 | 245 (13.5 %) | 0.1 % |
| 20 | 39.62 | 91 | 97 | 2.297 | 2.448 | 279.06 | 3.92 (3.0) | 1.44 (0.73) | 9.9 | `marktturm` 927 / 39.60 / 3 / 19 | 6 (6.2 %) | 0.0 % |

### Blockauswertung Nahkampf (Greta, melee, Seed 81201)

| Block | Zeit s | Kills | Spawns | Kill/s | Spawn/s | Schaden | Normale Treffer ø (Median) | Normale TTK ø s (Median) | 1-Treffer % | Boss (Treffer / TTK s / Phasen / Angriffe) | Überlebende Ende | Range-Anteil |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|---:|---:|
| 1–4 | 123.40 | 115 | 319 | 0.932 | 2.585 | 36.65 | 4.55 (4.0) | 5.70 (3.62) | 2.6 | – | 204 (63.9 %) | 0.0 % |
| 5–9 | 272.47 | 804 | 1200 | 2.951 | 4.404 | 669.17 | 4.45 (4.0) | 5.30 (3.25) | 0.9 | `bergbahn` 293 / 42.00 / 3 / 20 | 396 (33.0 %) | 0.1 % |
| 10–14 | 289.65 | 946 | 1737 | 3.266 | 5.997 | 3339.85 | 4.38 (4.0) | 5.49 (3.33) | 4.2 | `sirenkollektiv` 254 / 33.50 / 3 / 16 | 791 (45.5 %) | 0.0 % |
| 15–19 | 299.30 | 1569 | 1896 | 5.242 | 6.335 | 1482.75 | 3.56 (3.0) | 2.93 (0.33) | 8.3 | `kochbrunnen` 354 / 39.45 / 3 / 20 | 327 (17.2 %) | 0.1 % |
| 20 | 31.12 | 63 | 82 | 2.025 | 2.635 | 96.62 | 2.57 (2.0) | 0.24 (0.15) | 27.0 | `marktturm` 350 / 31.08 / 3 / 15 | 19 (23.2 %) | 0.0 % |

Zweiter Nahkampf-Lauf Petra (Seed 81201, gleiche Flags): COMPLETE wave=20,
hp=361.12, time=1103.033; Kills/Spawns 131/319, 804/1177, 1078/1718, 1505/1856,
248/263; Schaden 40.13/661.52/2507.20/1751.38/158.93; normale Treffer
3.40/4.04/4.21/3.39/2.81; normale TTK 4.84/5.84/4.89/3.54/1.06 s; Bosse
`bergbahn` 213/32.08 s, `sirenkollektiv` 211/28.87 s, `kochbrunnen` 337/33.48 s,
`marktturm` 361/139.93 s; Überlebende 58.9/31.7/37.3/18.9/5.7 %; Range-Anteil
0.0/0.1/0.0/0.1/0.0 %. Vollständige Zeilen:
`Docs/Combat-Balancing-2026-12-16-blocks.csv`; Läufe:
`Docs/Combat-Balancing-2026-12-16-runs.csv`.

### Urteil mit Zahlen

- **Waffen:** Früh und mittig nicht zu stark: normale Gegner brauchen im Schnitt
  4.55–7.37 Treffer und 3.59–7.10 s TTK (Ein-Treffer-Anteil 0.9–6.2 %). Bosse
  sind zäh: 254–927 Treffer und 29.0–88.5 s TTK über drei Phasen. **Spät sind
  Waffen gegen normale Horden zu stark:** Welle 20 TTK 1.44 s (ranged) bzw.
  0.24 s (melee), Ein-Treffer-Anteil 9.9 % bzw. 27.0 %; 15–19 melee Median
  0.33 s. Das Urteil lautet daher: nicht flächendeckend zu stark, aber normale
  Spätgegner sterben zu schnell.
- **Gegner-HP:** Früh/mittig fordernd (5.2–7.1 s TTK, 4.4–7.4 Treffer), spät für
  normale Gegner zu schwach (TTK < 1.5 s, bis 27 % Ein-Treffer-Kills). Bosse
  wirken fordernd, nicht zäh im Sinne von „unendlich“: 29–88.5 s TTK bei
  14–41 Bossangriffen. Der erlittene Schaden ist ungleich verteilt: ranged
  7.26 → 553.22 → 199.02 → 279.06, melee 36.65 → 669.17 → 3339.85 → 1482.75 →
  96.62; der Druck liegt in 10–19, nicht in 1–4.
- **Nahkampf-Horden:** Der Range-Anteil liegt über alle Blöcke bei **0.0–0.1 %**
  (0–3 Range-Picks pro Block, Welle 20: 0). Die Spawn-Rate liegt bei 2.4–6.3/s,
  die Kill-Rate in jedem Block darunter (Kill/Spawn 0.31–0.87 ranged,
  0.36–0.83 melee); am Wellenende überleben 6.2–69.3 % (ranged) bzw. 17.2–63.9 %
  (melee). Die Horden sind also real und müssen gekitet werden; Fernkampf-Gegner
  sind praktisch verschwunden. Das erfüllt „mehr Horden, weniger Range“; wer
  wieder etwas mehr Range-Druck will, müsste die Range-Gewichte leicht anheben.

### Bereits angepasste Werte (Datei, alt → neu)

- `Source/WS2Gameplay/Private/WS2WaveCadence.cpp`: `StandardRosterPicks`
  `SoloCount = 43 + WaveIndex * 7` → `(WaveIndex <= 4 ? 16 : 32) + WaveIndex * 8`
  (W1 24, W5 72, W9 156, W20 432 Solo-Picks bei 60/90 s).
- `Source/WS2Gameplay/Private/WS2Progression.h`: `NextLevelXp(L)`
  `55 + 25*L` → `L <= 4 ? 10 + 10*L : 55 + 25*L` (L1 20, L2 30, L3 40, L4 50,
  L5 180).
- `Source/WS2Gameplay/Private/WS2GameMode.cpp`: `StartRun` setzt explizit
  `Level=1, Xp=0, XpNext=NextLevelXp(1)`; im deterministischen Proof
  `FMath::RandInit(ProofRunSeed)`; `RequestHitStop` früh zurück;
  `BossWaveClearAt` nutzt im Proof Weltzeit statt `FPlatformTime::Seconds()`
  (Shop-/Wellenstart-Jitter behoben).
- `Source/WS2Gameplay/Private/WS2CampaignProof.cpp`: Debug-Logs `KITE/BOSS/TIME`
  hinter `-ws2proofdebug` (Standard aus); `COMPLETE` wird auch bei Victory
  geloggt; Harness: `RangedSafeRadius` marktturm 170 / sirenkollektiv 150 / sonst
  330; `FanRadius` sirenkollektiv 150 / pull 330 / sonst 260;
  `ProofAddThreatRange` ranged 72, melee 72; Melee-Marktturm `SafeRotationRate=0`;
  direkte Bewegung während aktiver Boss-Warnung; `OrbitRadiusSetting` Default
  182 (Clamp 60–500), `InnerRadius = max(100, OrbitRadius*0.72)`.
- `Source/WS2Gameplay/Private/WS2Crowd.cpp`: `FindProofFocusTarget` priorisiert
  Schildquellen (`shielded`/`aura`) mit
  `ShieldRange = min(Reach, max(AddThreatRange, 520))`; Pull-Weltkoordinaten-Fix;
  `BOSS DEATH` loggt zusätzlich `hits=<Enemy.HitCount>`.
- `Source/WS2Gameplay/Private/WS2WeaponComponent.cpp`: `IsProofClearCloseAdds`
  nutzt `GetProofAddThreatRange()` statt fester Reichweite.
- `Source/WS2Gameplay/Public/WS2PlayerPawn.h`: `ProofAddThreatRange` (Default 0)
  und `SetProofBossFocus(..., AddThreatRange)`.
- `Source/WS2Gameplay/Private/WS2PlayerController.cpp`: Shop-Regression lokal
  behoben (`IsShopInventoryOpen()`-Gates aus `PickShop`/`RerollShop` entfernt).
- `Source/WS2Gameplay/Private/WS2WaveEntryTest.cpp`: Pins auf neue Formel
  (QueuePicks9 156, W1 24, W1/2P 38, W5/2P 104, W99/9P 1002, W5 72, W9 156,
  W20 432); mittlerer Ankunftsabstand 0.3561 s ±0.005; 36 Beats; Beat-Tempo
  60/36 = 1.667 s ±0.02.

### Vorgeschlagene Werte (nicht angewendet)

- `WS2WaveCadence.cpp`: `HealthPerWave` 0.26 → 0.30 für normale Gegner (nicht
  Bosse), um die späte normale TTK von 0.24–1.44 s anzuheben und den
  Ein-Treffer-Anteil in Welle 20 unter 10 % zu drücken.
- Falls Range-Gegner wieder sichtbarer sein sollen: Range-Gewichte von 0.2 auf
  0.3 anheben (Ziel 1–2 % Anteil statt 0.0–0.1 %); Horden-Gewichte unverändert.
- Frühphase: erlittener Schaden in 1–4 ist mit 7.26 (ranged) / 36.65 (melee)
  niedrig; optional `OpeningDamageFactor` 0.60 → 0.65, nur wenn mehr Frühdruck
  gewünscht ist.

### Prüfungen und Grenzen

- `WS2.Combat.WaveEntry.RimBeats`: **Result={Success}** auf e37/e39
  (`Build/playtest_horde_20261216/waveentry_test_e37.log`).
- `Tools/check_wave_balance.py`: Exit 0 (`check_wave_balance.log`).
- `Tools/check_progression.py`: Exit 1 mit 4 Fehlern; identische Ausgabe auf
  unverändertem HEAD-Stand (isolierter Vergleichslauf in `/tmp/ws2_prog_head`,
  Logs `check_progression_head.log` und `check_progression_current.log`, Diff
  nur im Report-Pfad). Die 4 Fehler sind damit belegt vorbestehend:
  „legacy damage build does not reproduce…“, „balanced/damage/mobility: a
  wave-1 runner needs 2.37/2.07/2.50 s to die“.
- Debug-Spam: In allen e39-Traces **0** Zeilen `CAMPAIGN PROOF KITE/BOSS/TIME`;
  Ergebnis-Marker (`WAVE END`, `BOSS DEATH`, `COMPLETE`, `OUTCOME`) bleiben.
- Grenzen: Proof-Bot mit fester Strategie und Seed 81201, keine menschliche
  Reaktion, keine Grafik-/Android-Messung; Aussagen gelten für diese Läufe.

---

## Nachtrag Hordenpuls-Proof finaler Build (16. Dezember 2026, 18:56)

Der finale Quellstand enthält zusätzlich den Hordenpuls: `WS2WaveCadence.cpp`
baut 2 Pulse in Welle 1–2 und 3 Pulse ab Welle 3 mit Pausen von 1,25–3,00 s;
der letzte Schub ist ein reiner Nahkampfblock (100 % Nahkampf, Dichte bis
15,98 Gegner/s). `WS2WaveDirector.cpp` nutzt Pulsfenster und Catch-up-Beats,
`OrderQueueForPulses` ordnet die Queue. Die e39-Proofs oben liefen vor diesem
Pulsstand; dieser Nachtrag belegt den finalen Stand. Kein Commit, kein Push,
keine Release-Änderung.

**Prüfungen:** Editor-Build `Result: Succeeded`
(`Build/playtest_horde_20261216/final_pulse_20261216/build_editor.log`);
`python Tools/check_wave_balance.py` Exit 0 (`check_wave_balance.log`,
`gameplay-balance-check.md`): Pulszahl, Pausen, Dichte, 100-%-Nahkampfblock und
Rückstau OK; HP-Faktor Welle 1 1,30×, Welle 10 3,64×, Welle 20 6,24×
(Basis-HP ×1,35; Range-Gewichte 0,1–0,3); `WS2.Combat.WaveEntry.RimBeats`
**Result={Success}**, 1 Test (`waveentry_test.log`).

**Finale Proof-Läufe** (alle `invulnerable=0`, `move=1`, `last=20`, ohne
`-ws2noboss`/`-ws2fast`; Nahkampf zusätzlich `-ws2prooforbitang=2.0`,
`-ws2prooforbitradius=220`, `-ws2proofbossorbitang=2.0`):

| Lauf | Held | Strategie | Seed | Ergebnis | COMPLETE | Normale Kills | Level | Material | Start-HP | Max. Einzeltreffer |
|---|---|---|---:|---|---|---:|---:|---:|---:|---|
| `final_pulse_20261216/r_bollwerk_81201` | Bollwerk | ranged | 81201 | victory | wave=20, hp=338.42, time=1099.050 | 3732 (+4 Bosse) | 23 | 3628 | 125.00 | 20.59 (Projektil W20) |
| `final_pulse_20261216/s_petra_2026` | Petra | melee | 2026 | victory | wave=20, hp=383.12, time=1022.983 | 4960 (+4 Bosse) | 27 | 5257 | 115.00 | 14.67 (Projektil W10) |

Boss-Tode Ranged: `bergbahn` 231.333 s, `sirenkollektiv` 492.050 s,
`kochbrunnen` 799.717 s, `marktturm` 1099.033 s. Boss-Tode Melee: `bergbahn`
148.000 s, `sirenkollektiv` 404.567 s, `kochbrunnen` 693.183 s, `marktturm`
1022.950 s. Kein Einzeltreffer tötet den Spieler (Maximaltreffer 20,59 bzw.
14,67 gegen Start-HP 125 bzw. 115 und End-HP 338,42 bzw. 383,12).

**Zusammensetzung:** Roster beider Läufe 5730 Picks: 5658 Nahkampf (98,7 %),
68 Support (1,2 %), 4 Fernkampf (0,07 %). Höchster Wellenanteil Fernkampf:
Welle 7 mit 0,42 % (1/238); Welle 20 mit 0/158. Die Puls-Simulation prüft 16
normale Wellen: letzter Schub 100 % Nahkampf, Fernkampfanteil 0,0–0,4 %,
2–3 Pulse, Pausen 1,25–3,00 s.

**Blockauswertung (normale Gegner):**

| Lauf | Block | Zeit s | Kills/Spawns | Schaden | Ø Treffer | Ø TTK s | 1-Treffer % | Range % |
|---|---|---:|---|---:|---:|---:|---:|---:|
| Ranged | 1–4 | 123.40 | 89/319 | 81.29 | 6.57 | 6.46 | 2.2 | 0.0 |
| Ranged | 5–9 | 338.97 | 609/1261 | 891.13 | 8.13 | 7.35 | 1.6 | 0.1 |
| Ranged | 10–14 | 287.63 | 1027/1792 | 1395.08 | 5.81 | 3.51 | 5.2 | 0.0 |
| Ranged | 15–19 | 308.92 | 1920/2354 | 611.83 | 5.41 | 2.46 | 5.6 | 0.1 |
| Ranged | 20 | 40.10 | 87/98 | 297.86 | 4.46 | 1.60 | 6.9 | 0.0 |
| Melee | 1–4 | 124.63 | 209/319 | 137.38 | 4.32 | 3.14 | 1.0 | 0.0 |
| Melee | 5–9 | 251.95 | 985/1155 | 2411.12 | 5.05 | 2.50 | 5.0 | 0.1 |
| Melee | 10–14 | 288.42 | 1462/1780 | 3627.65 | 5.54 | 2.68 | 2.9 | 0.0 |
| Melee | 15–19 | 288.00 | 2145/2268 | 1601.90 | 4.04 | 0.98 | 8.7 | 0.1 |
| Melee | 20 | 69.95 | 159/198 | 195.08 | 3.47 | 0.72 | 11.3 | 0.0 |

**Urteil:** Beide Strategien gewinnen Welle 20 auf dem finalen Build. Gegner-HP
und TTK steigen deutlich (Frühphase 3,14–6,46 s TTK, 1-Treffer 1,0–2,2 %); der
Fernkampf ist mit 0,07 % im Roster und maximal 0,42 % in einer Welle eine klare
Minderheit; die Wellen bestehen aus 98,7 % Nahkampf, der letzte Puls ist ein
kiterbarer Nahkampfblock; kein Oneshot gegen den Spieler. Grenze: Der alte
Nahkampf-Proof mit Seed 81201 und Orbit-Strategie verliert auf dem Puls-Build in
Welle 5–7; Petra gewinnt mit Seed 2026. Proof-Bot mit fester Strategie, kein
menschlicher Spieltest.

---

## Nachtrag Spät-Horden-HP 1.1.32 (16. Dezember 2026)

1.1.32 ändert nur die späten Wellen ab Welle 13. Basis-HP, Basis-HP-Kurve,
Waffenwerte, Spawn-Gewichte und die Frühphase bleiben gegenüber 1.1.31 gleich.

### Änderung

- `WS2WaveCadence.cpp`/`.h`: `EnemyHealthScaleFor(BaseHp, Wave, PlayerCount)`
  addiert für Horden-Typen mit Basis-HP <= 100 ab Welle 13 zusätzlich +5 % HP je
  Welle (Welle 13: +5 %, Welle 20: +40 %). `IsLateHordeWave(Wave)` liefert ab
  Welle 13 `true`. Schwere Einzelziele (`tank` 120, `elite` 145, `juggernaut`
  140) bleiben auf der Basiskurve.
- `WS2WaveDirector.cpp` nutzt `EnemyHealthScaleFor` für Spawn und Trace.
- `WS2Crowd.cpp`: beschworene Splitterlinge (`shardling`) nutzen ab Welle 13
  Wellen-HP und Wellen-Schaden. In Welle 1–12 bleiben sie bei 18 HP und
  Schaden 1,0 wie in 1.1.31. Boss-Adds bleiben unskaliert (100/112/140 HP).
- `WS2WaveEntryTest.cpp` prüft die neue Stufe. `Tools/check_wave_balance.py`
  bildet die Spät-Horden-Stufe nach; der Bericht nennt +5 % je Welle ab Welle 13.
- Build-Kollision behoben: anonyme Konstanten in
  `WS2ImpactMotionSettings.cpp` und `WS2EffectDensitySettings.cpp` umbenannt
  (sonst C2374/C2086 im Unity-Build).

### Verworfene Zwischenstände (gemessen, nicht übernommen)

| Versuch | Änderung | Messung | Entscheidung |
|---|---|---|---|
| tune1 | `HealthPerWave` 0,35 plus Basis-HP-Shifts | Ranged verliert W5 (102 Kills, 155,7 s); Melee gewinnt W20 (4864 Kills, 1096,6 s) | verworfen, Frühphase zu hart |
| tune2 | Spät-Horden +5 %/Welle, aber Splitterlinge ab W9 skaliert | Ranged verliert W10 (726 Kills, 491,5 s); Melee gewinnt W20 (4933 Kills, 1050,4 s) | verworfen, W9/10-Splitterlinge 18 → 60 HP |
| tune4 | Boss-Adds ab W13 voll skaliert | Ranged verliert W20 (1802,2 s) | verworfen, Bosskampf blockiert |
| tune5 | Boss-Adds mit 35 % Anteil an der Skalierung | Melee bleibt in W20 über 500 s in Bossphase 1 (Schild-Adds 370,8 HP) | verworfen, Schildkampf blockiert |
| tune6 | Spät-Horden +7 %/Welle | Ranged verliert W13 (1414 Kills); Melee gewinnt W20 | verworfen, zu hart ab W13 |
| **Endstand** | **Spät-Horden +5 %/Welle, Splitterlinge erst ab W13, Boss-Adds unskaliert** | **beide Proof-Läufe gewinnen W20** | **übernommen** |

### Finale Proof-Läufe (Quellstand 1.1.32, 16. Dezember 2026)

Flags: `-ws2invuln=0 -ws2campaignproof -ws2campaignproofmove
-ws2campaignproofevade -ws2campaignproofdeterministic -ws2campaignprooffixedhz=60
-ws2campaignproofwaves=20 -ws2shot=-1 -ws2wavecadencetrace=1 -ws2damagetrace=1
-ws2combattrace`; Arena `kurpark`; Ranged Seed 81201, Melee Seed 2026 mit
`-ws2prooforbitang=2.0 -ws2prooforbitradius=220 -ws2proofbossorbitang=2.0`.
Logs: `Build/playtest_horde_20261216/final_v1132_20261216/`, Auswertung
`audit_final_v1132.txt`.

| Lauf | Held | Strategie | Ergebnis | Kills (normal + Bosse) | Level | HP am Ende | Zeit s |
|---|---|---|---|---:|---:|---:|---:|
| `r_bollwerk_81201` | Bollwerk | ranged | victory wave=20 | 3498 + 4 | 22 | 357,60/368,20 | 1095,35 |
| `s_petra_2026` | Petra | melee | victory wave=20 | 4765 + 4 | 26 | 371,12/371,12 | 983,20 |

Boss-Tode Ranged: `bergbahn` 231,333 s, `sirenkollektiv` 492,050 s,
`kochbrunnen` 797,550 s, `marktturm` 1095,333 s. Boss-Tode Melee: `bergbahn`
148,000 s, `sirenkollektiv` 404,567 s, `kochbrunnen` 693,000 s, `marktturm`
983,167 s.

**Zusammensetzung (Roster beider Läufe):** 5730 Picks, davon 5658 Nahkampf
(98,74 %), 68 Support (1,19 %) und 4 Fernkampf (0,070 %). Höchster
Fernkampfanteil einer Welle: 0,42 % in W7 (1/238); W20: 0/158. Nahkampf-Horden
stellen damit 98,7 % aller Spawns.

**Blockauswertung normale Gegner (Treffer / TTK / 1-Treffer-Anteil):**

| Lauf | Block | n | Ø Treffer | Ø TTK s | 1-Treffer |
|---|---|---:|---:|---:|---:|
| Ranged | 1–4 | 89 | 6,57 | 6,32 | 2,2 % |
| Ranged | 5–9 | 609 | 8,13 | 7,23 | 1,6 % |
| Ranged | 10–14 | 1026 | 6,03 | 3,40 | 4,5 % |
| Ranged | 15–19 | 1685 | 6,13 | 2,92 | 4,1 % |
| Ranged | 20 | 89 | 5,52 | 1,61 | 2,2 % |
| Ranged | gesamt | 3498 | 6,45 | 3,86 | 3,7 % |
| Melee | 1–4 | 209 | 4,32 | 3,11 | 1,0 % |
| Melee | 5–9 | 985 | 5,05 | 2,37 | 5,0 % |
| Melee | 10–14 | 1430 | 5,58 | 2,83 | 2,7 % |
| Melee | 15–19 | 2087 | 4,71 | 1,30 | 4,2 % |
| Melee | 20 | 54 | 3,78 | 0,28 | 9,3 % |
| Melee | gesamt | 4765 | 5,02 | 2,05 | 3,8 % |

**Vergleich zu 1.1.31 (gleiche Seeds, Auswertung `audit_v1131.txt`):**

- Melee Block 15–19: Kills 2145 → 2087, Ø Treffer 4,04 → 4,71, Ø TTK
  0,88 → 1,30 s (+48 %), 1-Treffer 8,7 % → 4,2 %. W20: 1-Treffer 11,3 % →
  9,3 %, Ø Treffer 3,47 → 3,78. Der W20-Lauf war mit 30,4 s und 54 Kills kurz
  (Boss starb nach 14 Angriffen mit dem +92-%-Schadensbuild); die W20-TTK von
  0,28 s hat nur eine kleine Stichprobe und ist nicht mit dem 70-s-Lauf aus
  1.1.31 vergleichbar. Die robuste Spätphase ist Block 15–19.
- Ranged Block 15–19: Ø Treffer 5,41 → 6,13, Ø TTK 2,29 → 2,92 s,
  1-Treffer 5,6 % → 4,1 %. W20: Ø Treffer 4,46 → 5,52, Ø TTK 1,45 → 1,61 s,
  1-Treffer 6,9 % → 2,2 %.
- Splitterlinge: Ranged gesamt 1,36 → 2,67 Treffer, 1-Treffer-Anteil 70–84 % →
  32,6 % (14 von 43 stammen aus Welle 9–12 mit 18 HP). In Wellen ab 13 sind
  Splitterlinge skaliert; in W20 kamen keine vor.
- Gesamtschaden genommen: Ranged 3277,19 → 3402,15; Melee 7973,13 →
  8231,84. Beide Läufe gewinnen weiter.

**Waffenanteile und Schaden im Verhältnis zur Gegner-HP (normale Kills):**

| Lauf | Waffenschaden | Gegner-HP der Kills | Verhältnis | Kills mit Waffen-Credit |
|---|---:|---:|---:|---:|
| Ranged | 1.103.462 | 603.745,9 | 182,8 % | 3469/3498 (99,2 %) |
| Melee | 1.244.714 | 884.336,0 | 140,8 % | 4660/4765 (97,8 %) |

- Ranged Schadensanteile: Schienenkanone 27,7 %, Noten-Sturm 25,6 %,
  Blitzableiter 12,1 %, Löschwasserstrahl 12,0 %, Plasmawerfer 11,6 %,
  Schrottkanone 11,1 %.
- Melee Schadensanteile: Nunchaku 27,6 %, Kettensäge 23,1 %, Vorschlaghammer
  18,4 %, Rundumhacker 10,9 %, Taschenmesser 10,4 %, Schraubenschlüssel 9,6 %.
- Keine einzelne Waffe trägt den Lauf allein: Die beste Waffe hat 27,7 %
  (Ranged) bzw. 27,6 % (Melee) Anteil; beide Läufe verteilen den Schaden auf
  sechs Waffen. Das Verhältnis Waffenschaden zu Gegner-HP liegt über 100 %, weil
  es auch Boss- und Support-Schaden enthält. Der Roster-HP-Pool beider Läufe
  beträgt 1.146.515,5 (1.1.31: 999.464); die Kill-HP der normalen Kills beträgt
  603.745,9 (Ranged) bzw. 884.336,0 (Melee).

**Prüfungen:** Editor-Build `Result: Succeeded`
(`Build/playtest_horde_20261216/build_final_stdout.log`); `python
Tools/check_wave_balance.py --out
Build/playtest_horde_20261216/final_balance.md` Exit 0 (W20 Schlurfer 9,83 s,
Juggernaut 28,16 s, Basis-Kurve W20 6,24×); `git diff --check` sauber.

**Grenzen:** Der W20-Melee-Lauf hat nur 54 Kills in 30,4 s; die W20-Einzel-TTK
ist deshalb schwach belastbar. Proof-Bot mit fester Strategie, kein
menschlicher Spieltest; Android und LAN nicht auf Geräten geprüft.
