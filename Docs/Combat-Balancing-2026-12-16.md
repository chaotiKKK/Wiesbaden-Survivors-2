# Combat-Balancing: Waffen, Gegner-HP und Nahkampf-Horden (2026-12-16)

## Ergebnis in Kurzform

- **Waffen:** Alle 45 Waffen in allen 4 Stufen (180/180 Stufen) machen 22 % weniger Schaden (`×0,78`); Feuerraten, Krit-Werte und Projektilzahlen bleiben unverändert.
- **Gegner-HP:** Alle 28 Gegnertypen haben 35 % mehr Basis-HP (`×1,35`); der Schwarm-Brut (bisher 8 HP) steigt überproportional auf 18 HP (`×2,25`), damit er nicht von jedem Treffer fällt.
- **Zusammensetzung:** Die Gewichte aller 7 Fernkampf-Typen sinken auf ein Fünftel (`×0,2`), die drei Horden-Kerntypen Läufer/Brut/Walker steigen um 60 % (`×1,6`), Support-Typen sinken auf 60 % (`×0,6`). Pack-Größen, Mindestwellen und Wellenlängen bleiben unverändert.
- **Messlauf (Kurpark, Petra/Nahkampf, 20 Wellen, ohne Bosse, normaler Shop, deterministisch 60 Hz):** Welle 1 steigt die mittlere Time-to-Kill von **0,775 s auf 3,022 s** (×3,9), die mittleren Treffer pro Kill von **1,16 auf 2,10**, Ein-Schuss-Kills von **58/69 (84 %) auf 1/40 (2,5 %, ein kritischer Hammer-Treffer)**. Über 20 Wellen sinken die Kills von 1.351 auf 814 (−40 %), die Zahl lebender Gegner am Wellenende steigt von 615 auf 641 (Alive-Cap 640).
- **Zusammensetzung im Log:** Der Fernkampf-Anteil sinkt in der Spitze von 4,1 % (Welle 17, 18/437) auf 0,4 % (Welle 17, 2/478). In Welle 20 stehen 772 Nahkämpfer zu 2 Fernkämpfern und 19 Support (vorher 644 / 18 / 31).
- **Kein regulärer Ein-Schuss-Kill mehr:** Der stärkste nicht-kritische T0-Einzeltreffer ist der Vorschlaghammer mit 26,91 → 20,99 Schaden; mit Petras +10 % Nahkampf sind das 23,09 und damit weniger als die schwächste Welle-1-Gegner-HP von 23,4 (Brut). Der eine verbliebene 1-Treffer-Kill in Welle 1 ist ein Hammer-Krit (36,9 Schaden auf 31,2-HP-Läufer).

## Balancing-Änderungen

Geändert wurden ausschließlich die Daten in `Content/Data/enemies.json` und `Content/Data/weapons.json`; `Data/enemies.csv` und `Data/weapons.csv` wurden daraus synchronisiert. Die Health-Kurve (`HealthBase=1.30`, `HealthPerWave=0.26` in `WS2WaveCadence.cpp`) und die Pack-Größen blieben unangetastet.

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

Kategorie: `range` = zählt als Fernkampf, `support` = Support, sonst `melee`. `minW` und `pack` sind unverändert.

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

**Gewichtsregeln:** Fernkampf (`shooter`, `spitter`, `spinner`, `mortar`, `sentinel`, `siren`, `bomber`) ×0,2; Horden-Kern (`runner`, `swarm`, `walker`) ×1,6; Support (`healer`, `shielder`, `summoner`, `weaver`) ×0,6; übrige Nahkämpfer ×1,1 (Ergebnisse auf 1 Nachkommastelle gerundet).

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
