# Boss-Balance Welle 5 – 20. Dezember 2026

Stand: 20. Dezember 2026, Version 1.1.52 (veröffentlicht, Android-Code 69).
Die offene Lücke aus
[Fernkampf-Messung 19. Dezember 2026](Fernkampf-Messung-20261219.md) ist
behoben: Die 20-Wellen-Kampagnenproofs gewinnen wieder **2/2**.

## Ausgangslage

Auf dem Stand nach 1.1.51 endeten die beiden deterministischen
20-Wellen-Proofs 0/2 in Welle 5 gegen `bergbahn` (Logs und Ablation unter
`Build/ranged-measurement-20261219/`):

- **Bollwerk/ranged (Seed 81201):** `blink` in Phase 3 sprang in die
  Arena-Ecke, der Boss landete geclampt auf dem Spieler, und der
  `cablewhip`-Ring traf mit 9/9 Strahlen in einem Frame (89,61 Schaden).
- **Petra/melee (Seed 2026):** `bulwark` in Phase 1 absorbierte 867 Schild,
  verlängerte Phase 1 um 9,1 s; Petra starb beim Phasenwechsel an
  Nahkampf/Weber-Kontakt.
- **Nicht ursächlich:** `mend` allein gewann, und regulärer Fernkampf kommt in
  Welle 5 nicht vor (`ranged=0` im Roster).

## Änderungen

1. **Bergbahn Phase 1: `rally` statt `bulwark`** (`Content/Data/bosses.json`,
   Zeile 283). Alle drei Bergbahn-Phasen bleiben verschieden
   (`rally` / `mend` / `blink`), alle vier Boss-Fähigkeiten kommen im Spiel
   weiterhin vor. Die globalen `bulwark`-Werte blieben unverändert
   (Start 16/18/20 %, Cap 28/32/36 %); ein Test mit reduzierten Werten
   (10/12/14 % Start, 18/22/26 % Cap) löste die Niederlagen nicht und wurde
   zurückgebaut.
2. **Sichere Blink-Landungen** (`Source/WS2Core/Public/WS2BossAbilities.h`,
   `Source/WS2Gameplay/Private/WS2BossAttacks.cpp`): `blink` prüft bis zu
   zwölf Kandidatenwinkel um den Spieler (zuerst die beiden Flanken ±90°,
   dann ±120°, ±60°, 180°, ±150°, ±30°, 0°), klemmt jeden Kandidaten über
   `Arena->ResolveCircle` und akzeptiert nur eine Landung mit
   Mindestabstand `max(120, 0,75 × BlinkDistance)` zum Spieler und
   mindestens 4 Einheiten Bewegung. Findet sich kein sicherer Punkt, wird
   der Sprung ausgelassen (`skipped=no_safe_landing` im Trace) und nach
   `BlinkRetryDelay = 1,5 s` erneut versucht.
3. **Trefferschutz für Boss-Salven** (`Source/WS2Gameplay/Public/WS2Crowd.h`,
   `Source/WS2Gameplay/Private/WS2Crowd.cpp`,
   `Source/WS2Gameplay/Private/WS2BossAttacks.cpp`): Schüsse aus
   Boss-Mustern tragen `FEnemyShot::bBossVolley`
   (`ResolveBossWarning` → `FireEnemyShot(..., false, true)`). In
   `UpdateEnemyProjectiles` trifft ein Boss-Volley denselben Spieler nur
   einmal pro `BossVolleyHitGuard = 0,22 s`; weitere Treffer im Fenster
   werden verbraucht, ohne Schaden zu machen. Die Sperrkarte
   `BossVolleyNextHitAt` wird in `ClearAll` zurückgesetzt. Reguläre
   Schützen-, Spitter- und Bomber-Bolzen sind nicht betroffen.

Die Tests in `Source/WS2Gameplay/Private/WS2BossPhaseAbilitiesTest.cpp`
prüfen die Kandidatenwinkel und die Mindestdistanz, einen Eck-Blink mit
sicherem Ausweichkandidaten sowie den Salven-Trefferschutz. Die Zahl der
Automatisierungstests bleibt 177 (die Assertions wurden in bestehende Tests
eingefügt).

## Ergebnis der 20-Wellen-Proofs

Gleiche Seeds, Strategien und Schalter wie in der Ausgangsmessung; je ein
sauberer Einzellauf pro Trace, Logs und Traces unter
`Build/boss-balance-20261220/` (`r_bollwerk_81201.*`, `s_petra_2026.*`,
Auswertung `analysis.txt`).

| Lauf | Ergebnis | Bergbahn Phase 2/3 (s) | Kills / Level / Material | Welle-5-Schaden | End-HP / Endzeit |
|---|---|---|---|---|---|
| Bollwerk/ranged, Seed 81201 | **Victory W20** | 168,450 / 223,817 | 3979 / 24 / 3802 | 338,706: Projektil 333,291, Kontakt 5,415 | 399,12 HP / 1082,683 s |
| Petra/melee, Seed 2026 | **Victory W20** | 140,283 / 149,617 | 3438 / 21 / 3379 | 78,412: Projektil 44,837, Nahkampf 30,208, Kontakt 3,367 | 277,38 HP / 1079,000 s |

- **Blink-Landungen:** 17 erfolgreiche Sprünge in beiden Läufen (7 bei
  Bollwerk, 10 bei Petra), kein ausgelassener Sprung, kürzeste Landung
  284,1 Einheiten vom Boss-Ursprung. Die geclampten Ecken-Sprünge auf den
  Spieler kommen nicht mehr vor.
- **Boss-Fähigkeiten:** Bergbahn castet `rally` (Phase 1), `mend` (Phase 2)
  und `blink` (Phase 3); die übrigen Bosse (Sirenenkollektiv, Kochbrunnen,
  Marktturm) durchlaufen ihre Phasen wie zuvor. `bulwark` bleibt bei den
  Bossen erhalten, die es weiterhin nutzen.
- **Rest-Schaden in Welle 5:** Bollwerk nimmt weiter Schaden (überwiegend
  Boss-Muster wie Waterjet und Cablewhip, aber nicht mehr als tödlicher
  Salven-Stapel), Petra 78,4. Beide überleben Welle 5 und die gesamte
  Kampagne.

## Prüfungen

| Prüfung | Ergebnis |
|---|---|
| Editor-Build (`WiesbadenSurvivors2Editor Win64 Development`) | **Succeeded**, Exit 0 (`Build/boss-balance-20261220/editor_build.log`) |
| Automation `Automation RunTests WS2` | **177/177 Success**, 0 Fehlschläge, Exit 0 (`Build/boss-balance-20261220/automation_full.log`) |
| Automatisierung `WS2.Combat.Boss` | 7/7 Success (`Build/boss-balance-20261220/automation_boss.log`) |
| `python Tools/check_cpp_balance.py` | `balanced` (`Build/boss-balance-20261220/check_cpp_balance.log`) |
| `python Tools/check_wave_balance.py` | Exit 0, PASS (`Build/boss-balance-20261220/check_wave_balance.log`) |
| `python Tools/check_progression.py` | Exit 0 (`Build/boss-balance-20261220/check_progression.log`) |
| 20-Wellen-Kampagnenproofs | **2/2 Victory W20** (Bollwerk und Petra, s. oben) |

## Grenzen

- Die Proofs laufen deterministisch (60 Hz, Campaign-Proof-AI). Eine
  manuelle Spielprüfung und die Android-Geräteabnahme (Telefon getrennt)
  stehen weiter aus.
- `bulwark` bleibt bei anderen Bossen unverändert; ob es dort in
  Hand-Situationen zu stark wirkt, ist nicht gemessen.
- **Nachbesserung nach Veröffentlichung:** Ein Nachfolge-Commit nach `f98e350`
  (nicht Teil des Tags `v1.1.52`) prüft bei einem Boss-Salvenschuss zuerst
  alle überlappenden Spieler: Ein noch geschützter Spieler wird übersprungen,
  damit ein ungeschützter Koop-Partner im selben Frame getroffen werden kann;
  wurde niemand getroffen, wird der Schuss wie bisher verbraucht (der
  Einzelspieler-Fall bleibt identisch). Außerdem entfernt
  `RemovePlayer`/`PrunePlayers` die Sperrkarte für ausgeschiedene Spieler. Dazu
  kommt ein Kontrolltest, dass gewöhnliche Schüsse im selben Frame weiterhin
  beide treffen; Editor-Build Succeeded, `WS2.Combat.Boss` 7/7 Success
  (`Build/boss-balance-20261220/automation_boss4.log`).
