# Boss-Balance Welle 5 – 20. Dezember 2026

Stand: 20. Dezember 2026; Messwerte der Bulwark-Ablation nachgetragen am
22. Dezember 2026 (Endregel der Wellenmuster). Der Fix ist seit Version
1.1.52 veröffentlicht;
Version 1.1.53 (Android-Code 70) ergänzt die Tests für Skip-Pfad und
Trefferfenster sowie die Koop-Nachbesserung. Die offene Lücke aus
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
sicherem Ausweichkandidaten sowie den Salven-Trefferschutz. In 1.1.53 kommen
Assertions für den Blink-Skip-Pfad, das Ablaufen des 0,22-s-Fensters auf der
Projektuhr, den Nicht-Salven-Kontrollschuss und die Koop-Reihenfolge hinzu
(s. Abschnitt „Tests und Nachbesserungen in 1.1.53“). Die Zahl der
Automatisierungstests bleibt 177 (die Assertions wurden in bestehende Tests
eingefügt).

## Ergebnis der 20-Wellen-Proofs

Gleiche Seeds, Strategien und Schalter wie in der Ausgangsmessung; je ein
sauberer Einzellauf pro Trace, Logs und Traces unter
`Build/boss-balance-20261220/` (`r_bollwerk_81201.*`, `s_petra_2026.*`,
Auswertung `analysis_1.1.53.txt`; die Werte sind identisch mit 1.1.52).

| Lauf | Ergebnis | Bergbahn Phase 2/3 (s) | Kills / Level / Material | Welle-5-Schaden | End-HP / Endzeit |
|---|---|---|---|---|---|
| Bollwerk/ranged, Seed 81201 | **Victory W20** | 168,450 / 223,817 | 3979 / 24 / 3802 | 338,706: Projektil 333,291, Kontakt 5,415 | 399,12 HP / 1082,683 s |
| Petra/melee, Seed 2026 | **Victory W20** | 140,283 / 149,617 | 3438 / 21 / 3379 | 78,412: Projektil 44,837, Nahkampf 30,208, Kontakt 3,367 | 277,38 HP / 1079,000 s |

- **Blink-Landungen:** 17 erfolgreiche Sprünge in beiden Läufen (7 bei
  Bollwerk, 10 bei Petra), kein ausgelassener Sprung, kürzester Sprung
  284,1 Einheiten (`moved`, Sprungdistanz). Die Landungsdistanz zum Spieler
  wird in der reproduzierbaren Nachprüfung unten separat geloggt.
- **Boss-Fähigkeiten:** Bergbahn castet `rally` (Phase 1), `mend` (Phase 2)
  und `blink` (Phase 3); die übrigen Bosse (Sirenenkollektiv, Kochbrunnen,
  Marktturm) durchlaufen ihre Phasen wie zuvor. `bulwark` bleibt bei den
  Bossen erhalten, die es weiterhin nutzen.
- **Rest-Schaden in Welle 5:** Bollwerk nimmt weiter Schaden (überwiegend
  Boss-Muster wie Waterjet und Cablewhip, aber nicht mehr als tödlicher
  Salven-Stapel), Petra 78,4. Beide überleben Welle 5 und die gesamte
  Kampagne.

## Prüfungen

| Prüfung (Stand 1.1.53) | Ergebnis |
|---|---|
| Editor-Build (`WiesbadenSurvivors2Editor Win64 Development`) | **Succeeded**, Exit 0 (`Build/boss-balance-20261220/editor_build_1.1.53.log`) |
| Automation `Automation RunTests WS2` | **177/177 Success**, 0 Fehlschläge, Exit 0 (`Build/boss-balance-20261220/automation_full_1.1.53.log`) |
| Automatisierung `WS2.Combat.Boss` | 7/7 Success (`Build/boss-balance-20261220/automation_boss_1.1.53.log`) |
| `python Tools/check_cpp_balance.py` | `balanced`, Exit 0 |
| `python Tools/check_wave_balance.py` | Exit 0, PASS |
| `python Tools/check_progression.py` | Exit 0 |
| 20-Wellen-Kampagnenproofs | **2/2 Victory W20** (Bollwerk und Petra, s. oben) |

## Tests und Nachbesserungen in 1.1.53

- **Blink-Skip-Pfad (`WS2.Combat.Boss.PhaseAbilities`):** In einer
  320 × 320 großen Testarena steht der Spieler in der Mitte; alle zwölf
  Landekandidaten werden in die Arena-Mitte nahe am Spieler geclampt und sind
  damit unsicher. Die Assertions prüfen: Bossposition unverändert,
  `BossAbilityTimer == BlinkRetryDelay` (1,5 s), kein neuer Cast und
  `skipped=no_safe_landing` mit `ability=blink` im Trace. Für die Trace-Prüfung
  kopiert der Test-Hook `WS2PackageTrace::GCaptureLines` jede Zeile von
  `WS2PackageTrace::Write` mit; danach wird die Arena wiederhergestellt
  (`Arena->Configure(OriginalArenaDef)`).
- **0,22-s-Trefferfenster auf der Projektuhr:** Der Salven-Schutz nutzt nicht
  mehr `GetWorld()->GetTimeSeconds()`, sondern `BossVolleyClock`, die nur in
  `UpdateEnemyProjectiles(Dt)` um `max(0, Dt)` voranschreitet und in `ClearAll`
  zurückgesetzt wird. Das Fenster pausiert damit mit dem Spiel und ist ohne
  Schreiben in privaten Zustand testbar: Drei Salvenschüsse im selben Frame
  treffen nur einmal (15 Schaden). Ein weiterer Schuss bei +0,21 s nach dem
  Treffer (Projektuhr 0,41 s < 0,42 s) wird blockiert und verbraucht; 0,02 s
  später (Projektuhr 0,43 s) trifft der nächste Salvenschuss wieder. Damit
  diskriminiert der Test das Fenster auf 0,22 s ± 0,01 s; `BossVolleyHitGuard`
  ist zusätzlich literal auf 0,22 s und `BlinkRetryDelay` literal auf 1,5 s
  gepinnt. Diese Schärfung ist ein Branch-Nachlauf nach Release 1.1.53 (Tag
  `v1.1.53` enthält noch die weitere Fassung +0,10 s/+0,25 s); die
  Produktionslogik ist unverändert.
- **Nicht-Salven-Kontrollschuss:** Zwei gewöhnliche Schüsse (`bBossVolley =
  false`), die im selben Frame überlappen, treffen beide (30 Schaden).
- **Koop-Reihenfolge:** Zwei Spieler überlappen am selben Punkt. Zwei
  Salvenschüsse im selben Frame: Spieler A (zuerst in der Liste) nimmt den
  ersten Treffer und ist danach geschützt; beim zweiten Schuss wird A
  übersprungen und Partner B getroffen. Beide nehmen je einen Treffer, der
  Schuss wird also nicht vor der Prüfung des ungeschützten Partners
  verbraucht. Ohne weiteren Treffer bleibt es beim bisherigen Verbrauch.
- **Aufräumen und Tabelle:** `RemovePlayer`/`PrunePlayers` entfernen
  `BossVolleyNextHitAt`-Einträge ausgeschiedener Spieler (aus 1.1.52-Nachbesserung,
  jetzt Teil von 1.1.53). `BlinkCandidateDegrees` nutzt die Tabelle
  `BlinkCandidateTable[12]` statt eines Switch mit stillem Default;
  Indizes außerhalb des Bereichs liefern weiter 0. Die Konstante
  `BossVolleyHitGuard = 0,22 s` wird im Test mitgeprüft.
- **Messmatrix-Pin (Branch-Nachlauf nach Release 1.1.53):**
  `WS2.Combat.Boss.PhaseAbilities` prüft zusätzlich die gemessene
  Bergbahn-Phasenfolge `rally` / `mend` / `blink` aus der Welle-5-Matrix
  (`only_bulwark_s` und `base_r` in
  [Fernkampf-Messung 19. Dezember 2026](Fernkampf-Messung-20261219.md)).
  Ein Daten-Rückfall auf `bulwark` in Phase 1 fällt damit im Test auf, statt
  erst in einem 20-Wellen-Proof; die Mindestdistanz
  `max(120, 0,75 × BlinkDistance)` ist zusätzlich literal gepinnt.

## Grenzen

- Die Proofs laufen deterministisch (60 Hz, Campaign-Proof-AI). Eine
  manuelle Spielprüfung und die Android-Geräteabnahme (Telefon getrennt)
  stehen weiter aus.
- `bulwark` bleibt bei anderen Bossen unverändert; ob es dort in
  Hand-Situationen zu stark wirkt, ist nicht gemessen.
- **Koop-Nachbesserung und Tests:** Die Nachbesserung aus Commit `95f6927`
  (geschützter Spieler verbraucht den Schuss nicht vor Prüfung eines
  ungeschützten Partners; `BossVolleyNextHitAt` wird bei `RemovePlayer` und
  `PrunePlayers` aufgeräumt) ist ab 1.1.53 enthalten und durch die Tests oben
  abgedeckt. Der Einzelspieler-Fall bleibt identisch: Ohne weiteren Treffer wird
  der Schuss wie bisher verbraucht.

## Nachprüfung 20. Dezember 2026 (reproduzierbar mit Runner)

Der Balance-Fix selbst ist in den vorherigen Commits (u. a. `6af5042`) enthalten
und unverändert. Für die dauerhafte Nachprüfung ergänzt dieser Stand den
getrackten Runner `Tools/run_boss_balance_proofs.py` und loggt beim Blink
zusätzlich `landingDistance` sowie `minLanding` im Trace. Der Runner erzeugt
sämtliche Belege selbst in ein beliebiges Ausgabeverzeichnis und schreibt
`EVIDENCE.txt`, `summary.json` und `commands.log` programmatisch; es gibt keine
manuell zusammengesetzte oder nachbearbeitete Evidence-Datei.

Aufruf aus einem sauberen Checkout:

```bash
python Tools/run_boss_balance_proofs.py <OUT_DIR> [--ue-root D:/Epic-Unreal/UE_5.9]
```

`--ue-root` ist optional (sonst `UE_ROOT`/`WS2_UE_ROOT` oder Standardpfade). Der
Runner baut den Editor, startet beide 20-Wellen-Kampagnen, erzeugt `analysis.txt`
und `blink_trace.txt`, führt die Fernkampf-Proofs, `WS2.Update`,
`WS2.Combat.Boss`, `check_cpp_balance.py`, `check_wave_balance.py` und
`check_progression.py` aus und misst `bulwark` isoliert in
`bulwark_ablation/`. Er endet nur dann mit Exit 0, wenn alle Schritte grün sind.
Die folgenden Zahlen stammen aus einem vollständigen Runner-Lauf:

- **Build, Kampagnen, Fernkampf, Automation, Checks:** Editor-Build **Succeeded**
  (`editor_build.log`); Bollwerk/ranged Seed 81201 **Victory W20** (3979 Kills,
  Level 24, 3802 Material, 399,12 HP, 1082,683 s) und Petra/melee Seed 2026
  **Victory W20** (3438 Kills, Level 21, 3379 Material, 277,38 HP, 1079,000 s)
  = **2/2 Siege** (`r_bollwerk_81201.trace`, `s_petra_2026.trace`,
  `analysis.txt`); Schützen-Proof `cases=5 result=PASS` (5/5) und
  Deckungs-/Ziel-Proof `result=PASS` mit 9/9 bestandenen Fällen
  (`ranged/`); `WS2.Update` **11/11 Success** inkl.
  `WS2.Update.StorageSpace` (`automation_update.log`); `WS2.Combat.Boss`
  **7/7 Success** (`automation_boss.log`); `check_cpp_balance.py` meldet
  `balanced`, `check_wave_balance.py` und `check_progression.py` Exit 0
  (`check_cpp_balance.log`, `check_wave_balance.log`,
  `check_progression.log`).
- **Blink mit geloggter Landungsdistanz:** 17 Blink-Casts in den beiden
  Kampagnen (7 Bollwerk, 10 Petra), 0 `skipped=no_safe_landing`; alle 17 Casts
  enthalten `landingDistance` und `minLanding`, keiner liegt unter dem
  eigenen geforderten Mindestabstand (`unsafe_landing=0`,
  `missing_landing_metric=0`, kleinster Abstand zum eigenen Minimum
  `min_margin=13,8`). Kürzeste geloggte Landungsdistanz zum Spieler: **268,8**;
  der zugehörige Cast forderte mindestens **255,0** (Bergbahn Phase 3), der
  niedrigste geforderte Mindestabstand irgendeines Casts ist **232,5**. Bei
  Bergbahn Phase 3 (7 Casts): **268,8** Landungsdistanz bei gefordertem
  Minimum **255,0** (Abstand **13,8**); kürzester Sprung `moved=284,1`. Die
  vollständigen Trace-Zeilen stehen in `blink_trace.txt`; der Test
  `WS2.Combat.Boss.PhaseAbilities` prüft die Felder, die tatsächliche Landung
  und den Mindestabstand zusätzlich. Der 0,22-s-Salvenschutz verhindert den
  tödlichen Cablewhip-Stapel; Welle-5-Schaden in den Kampagnen: Bollwerk
  338,706 (davon 333,291 Projektil), Petra 78,412 (davon 44,837 Projektil).
- **Isolierte `bulwark`-Messung für Petra:** Der Runner ändert `bergbahn` in
  `Content/Data/bosses.json` temporär auf `bulwark / none / none` und stellt die
  Datei danach byte-genau wieder her (SHA-256 vor/nach gleich in
  `bulwark_ablation/restore_*.txt`). **Nur `bulwark` (Petra, Seed 2026),
  Endstand 22.12.2026:** **Victory W20** (3196 Kills, Level 22, 3578 Material);
  **3 Casts** bei 128,417 s, 136,417 s und 144,517 s; Schild startet bei
  **408**, Pulse gewinnen **459** dazu, Maximalwert **714**, **3 Brüche in
  Welle 5**, insgesamt **867 absorbierter Schaden**; Welle-5-Schaden
  **106,063** (102,446 Melee aus 14 Treffern, 3,617 Kontakt aus 15 Treffern,
  0 Projektil); Phase 2 bei 150,750 s. **Kontrolllauf ohne Fähigkeiten
  (`none / none / none`):** **Victory W20** (3198 Kills, Level 22, 3428
  Material, 283,38 HP bei 1053,117 s); Welle-5-Schaden 20,237 (16,391 Melee
  aus 2 Treffern, 3,846 Kontakt aus 13 Treffern, 0 Projektil); Phase 2 bei
  139,700 s. Die isolierte Messung zeigt direkt **+85,826 Schaden**
  (**5,24×**) und **+11,050 s** bis Phase 2 durch `bulwark`
  (`bulwark_ablation/analysis.txt`, `petra_only_bulwark.trace`,
  `petra_no_abilities.trace`). Der am 20.12. beobachtete Ausgangswechsel
  Sieg→Niederlage war RNG-abhängig: W5 startet mit identischen Werten und
  identischem Roster, die Endregel verschiebt nur die Spawnpositionen über
  die Öffnungswellen; der Runner prüft deshalb Schaden, Brüche und
  Phasenverzögerung statt des Ausgangswechsels. Die globalen
  `bulwark`-Werte und Bergbahn Phase 1 (`rally`) bleiben unverändert; in den
  Hauptkampagnen begegnet Petra `bulwark` weiterhin bei späteren Bossen
  (6 Casts) und gewinnt. Der Automationstest
  `WS2.Combat.Boss.PhaseAbilities` pinnt die Bergbahn-Phasenfolge und die
  Blink-/Salvenregeln.

  **Nachtrag 22.12.2026 (Endstand):** Mit der Wellenmuster-Endregel ändert
  sich die Öffnungsfolge W1–W4 (W2/W3 nur Heavy/Ranged, W4 gemischt) und
  damit der Spawn-RNG-Strom. W5 startet weiterhin mit `hp=139/139` und
  demselben W5-Roster; `petra_only_bulwark` gewinnt deterministisch W20.
  Der kanonische Gesamtlauf `Build/pattern_proof/final_matrix/EVIDENCE.txt`
  endet mit `overall=PASS`.

## Erweiterter Balance-Prüflauf (20. Dezember 2026)

Der Runner prüft standardmäßig eine feste Matrix aus 20 Kampagnen über 7
Helden, alle 7 Arenen, 8 Seeds und alle 4 Bedrohungsstufen. Jede Kampagne muss
Held, Heldname, Arena, Einzelspielerfelder, Strategie und Stufe im Trace
bestätigen. `--baseline-only` bleibt
für die beiden Kurpark-Läufe erhalten. Details, Matrix, Ergebnisse und Tests:
[Balance-Matrix 20. Dezember 2026](Balance-Matrix-20261220.md). Keine
Balancewerte wurden geändert.
