# Balance-Matrix – Helden, Arenen und Bedrohungsstufen (20. Dezember 2026)

Stand: 20. Dezember 2026, Branch-Nachlauf nach 1.1.54. Dieser Beitrag ändert
keine Spiel- oder Balancewerte. Er erweitert den automatischen
Balance-Prüflauf auf mehr Helden, alle sieben Arenen und alle vier
Bedrohungsstufen und sichert die Matrix mit Tests ab. Die Computer-Läufe
ersetzen keine manuelle Testrunde mit Menschen.

## Aufruf und Umfang

```bash
python Tools/run_boss_balance_proofs.py <OUT_DIR> [--ue-root D:/Epic-Unreal/UE_5.9] [--baseline-only]
```

Der Standardlauf startet eine feste Matrix aus **20 deterministischen
20-Wellen-Kampagnen** (60 Hz, fester Seed, feste Strategie):

- **7 Helden:** Bollwerk, Petra, Sylvia, Greta, Leonidas, Marleen, Ranger.
- **7 Arenen:** Kurpark, Innenstadt, Neroberg, Rheinufer, Schlachthof,
  Warmerdamm, Labor.
- **8 Seeds:** 2026, 1101, 1102, 1103, 1104, 1105, 1204, 81201.
- **4 Bedrohungsstufen:** NORMAL, SCHWER, ALBTRAUM, MEISTER.

`--baseline-only` führt weiterhin genau die beiden veröffentlichten
Kurpark-Läufe aus (Bollwerk/ranged Seed 81201 und Petra/melee Seed 2026). Im
Standardlauf bleiben diese beiden als Wächter erhalten.

Jede Kampagne muss sauber enden und ihr Trace muss die angeforderten Werte
bestätigen: Held (`PLAYER JOIN`), Heldname und Arena sowie Einzelspielerfelder
`players=1 full=1` (`RUN START`), Strategie (`CAMPAIGN PROOF LOADOUT`) und
Bedrohungsstufe (`RUN THREAT`). Der Trace schreibt `RUN THREAT` seit diesem
Beitrag auch für NORMAL. Erst mit passender Identität und passender Erwartung
zählt eine Kampagne als bestanden. Ein Ergebnis zählt nur mit gültigem
Outcome (`victory` oder `defeat`) und einer Welle zwischen 1 und 20.

- **8 Wächterläufe** müssen Welle 20 gewinnen (`victory` in Welle 20). Jede
  Arena hat mindestens einen solchen Wächterlauf.
- **12 Erkundungsproben** haben eine Mindestwellen-Grenze
  (`any(min_wave=N)`): Ein Sieg oder eine Niederlage in Welle N oder später
  besteht; ein früherer Abbruch oder eine fehlende Trace-Bestätigung fällt
  durch. Die Grenzen sind Regressionsschutz, keine Aussage, dass die Stufe
  damit gewinnbar wäre. Die neun Proben auf SCHWER, ALBTRAUM und MEISTER
  verteilen sich auf Kurpark, Rheinufer und Schlachthof sowie auf Bollwerk,
  Petra, Sylvia und Greta; jede höhere Stufe hat eine Probe außerhalb
  Kurparks und mit einem Helden außerhalb des Baseline-Duos.

## Feste Matrix

| Kampagne | Held/Strategie | Arena | Stufe | Seed | Erwartung |
| --- | --- | --- | --- | ---: | --- |
| `bollwerk_ranged_81201` | Bollwerk/ranged | Kurpark | NORMAL | 81201 | Sieg W20 |
| `petra_melee_2026` | Petra/melee | Kurpark | NORMAL | 2026 | Sieg W20 |
| `bollwerk_ranged_innenstadt_t0_81201` | Bollwerk/ranged | Innenstadt | NORMAL | 81201 | Sieg W20 |
| `bollwerk_ranged_neroberg_t0_81201` | Bollwerk/ranged | Neroberg | NORMAL | 81201 | Sieg W20 |
| `sylvia_ranged_rheinufer_t0_1102` | Sylvia/ranged | Rheinufer | NORMAL | 1102 | Sieg W20 |
| `greta_melee_schlachthof_t0_1104` | Greta/melee | Schlachthof | NORMAL | 1104 | Sieg W20 |
| `greta_melee_warmerdamm_t0_1204` | Greta/melee | Warmerdamm | NORMAL | 1204 | Sieg W20 |
| `greta_melee_labor_t0_1104` | Greta/melee | Labor | NORMAL | 1104 | Sieg W20 |
| `leonidas_ranged_innenstadt_t0_1101` | Leonidas/ranged | Innenstadt | NORMAL | 1101 | Probe, mindestens W5 |
| `marleen_ranged_labor_t0_1105` | Marleen/ranged | Labor | NORMAL | 1105 | Probe, mindestens W5 |
| `scharfschuetze_ranged_warmerdamm_t0_1103` | Ranger/ranged | Warmerdamm | NORMAL | 1103 | Probe, mindestens W5 |
| `bollwerk_ranged_kurpark_t1_81201` | Bollwerk/ranged | Kurpark | SCHWER | 81201 | Probe, mindestens W5 |
| `petra_melee_kurpark_t1_2026` | Petra/melee | Kurpark | SCHWER | 2026 | Probe, mindestens W12 |
| `sylvia_ranged_rheinufer_t1_1102` | Sylvia/ranged | Rheinufer | SCHWER | 1102 | Probe, mindestens W5 |
| `bollwerk_ranged_kurpark_t2_81201` | Bollwerk/ranged | Kurpark | ALBTRAUM | 81201 | Probe, mindestens W5 |
| `petra_melee_kurpark_t2_2026` | Petra/melee | Kurpark | ALBTRAUM | 2026 | Probe, mindestens W5 |
| `greta_melee_schlachthof_t2_1104` | Greta/melee | Schlachthof | ALBTRAUM | 1104 | Probe, mindestens W5 |
| `bollwerk_ranged_kurpark_t3_81201` | Bollwerk/ranged | Kurpark | MEISTER | 81201 | Probe, mindestens W5 |
| `petra_melee_kurpark_t3_2026` | Petra/melee | Kurpark | MEISTER | 2026 | Probe, mindestens W5 |
| `greta_melee_schlachthof_t3_1104` | Greta/melee | Schlachthof | MEISTER | 1104 | Probe, mindestens W5 |

## Ergebnisse

Lauf am 20. Dezember 2026:
`python Tools/run_boss_balance_proofs.py Build/balance-matrix-20261220/runner_final --ue-root D:/Epic-Unreal/UE_5.9`.
Ergebnis: **overall=PASS**, **20/20 Kampagnen bestanden** (8 Siege, 12 Niederlagen),
jede mit `identity=1` und `expected=1`. Die Evidenz steht in `EVIDENCE.txt`,
die Detailauswertung in `summary.json`.

| Kampagne | Ergebnis | Kills / Level / Material |
| --- | --- | --- |
| `bollwerk_ranged_81201` | Sieg W20 | 3979 / 24 / 3802 |
| `petra_melee_2026` | Sieg W20 | 3438 / 21 / 3379 |
| `bollwerk_ranged_innenstadt_t0_81201` | Sieg W20 | 4348 / 26 / 4672 |
| `bollwerk_ranged_neroberg_t0_81201` | Sieg W20 | 3903 / 24 / 3996 |
| `sylvia_ranged_rheinufer_t0_1102` | Sieg W20 | 3779 / 24 / 3421 |
| `greta_melee_schlachthof_t0_1104` | Sieg W20 | 3804 / 26 / 4937 |
| `greta_melee_warmerdamm_t0_1204` | Sieg W20 | 3600 / 24 / 5770 |
| `greta_melee_labor_t0_1104` | Sieg W20 | 3786 / 28 / 5883 |
| `leonidas_ranged_innenstadt_t0_1101` | Niederlage W5 (Probe, mind. W5) | 138 / 5 / 22 |
| `marleen_ranged_labor_t0_1105` | Niederlage W5 (Probe, mind. W5) | 83 / 5 / 120 |
| `scharfschuetze_ranged_warmerdamm_t0_1103` | Niederlage W5 (Probe, mind. W5) | 223 / 6 / 343 |
| `bollwerk_ranged_kurpark_t1_81201` | Niederlage W5 (Probe, mind. W5) | 207 / 6 / 205 |
| `petra_melee_kurpark_t1_2026` | Niederlage W12 (Probe, mind. W12) | 1055 / 11 / 550 |
| `sylvia_ranged_rheinufer_t1_1102` | Niederlage W5 (Probe, mind. W5) | 238 / 6 / 272 |
| `bollwerk_ranged_kurpark_t2_81201` | Niederlage W5 (Probe, mind. W5) | 139 / 5 / 92 |
| `petra_melee_kurpark_t2_2026` | Niederlage W5 (Probe, mind. W5) | 91 / 4 / 72 |
| `greta_melee_schlachthof_t2_1104` | Niederlage W5 (Probe, mind. W5) | 113 / 5 / 84 |
| `bollwerk_ranged_kurpark_t3_81201` | Niederlage W5 (Probe, mind. W5) | 41 / 2 / 45 |
| `petra_melee_kurpark_t3_2026` | Niederlage W5 (Probe, mind. W5) | 109 / 4 / 201 |
| `greta_melee_schlachthof_t3_1104` | Niederlage W5 (Probe, mind. W5) | 66 / 4 / 100 |

Alle 8 Wächterläufe gewinnen Welle 20. Alle 12 Niederlagen gehören zu
Erkundungsproben und bestehen über ihre Mindestwelle; keine Probe fällt unter
ihre Grenze.

## Befunde

- **Alle 7 Arenen sind abgedeckt:** Jede Arena hat mindestens einen
  W20-Wächterlauf. Vier Helden tragen die 8 Siege: Bollwerk gewinnt Kurpark,
  Innenstadt und Neroberg (Seed 81201), Greta gewinnt Schlachthof und Labor
  (Seed 1104) sowie Warmerdamm (Seed 1204), Sylvia gewinnt Rheinufer (Seed
  1102) und Petra gewinnt Kurpark (Seed 2026).
- **Drei weitere Helden im NORMAL:** Leonidas auf Innenstadt, Marleen auf
  Labor und Ranger auf Warmerdamm verlieren in Welle 5. Die Matrix hält diese
  bekannten Ausreißer als Probe mit Mindestwelle 5 fest. Ein Sieg für diese
  Kombinationen ist nicht belegt.
- **Höhere Bedrohungsstufen:** Die neun Proben decken Kurpark, Rheinufer und
  Schlachthof sowie Bollwerk, Petra, Sylvia und Greta ab. Auf SCHWER erreicht
  Petra auf Kurpark Welle 12 (1055 Kills, Level 11); Bollwerk (Kurpark) und
  Sylvia (Rheinufer) verlieren in Welle 5. Auf ALBTRAUM und MEISTER verlieren
  Bollwerk und Petra auf Kurpark sowie Greta auf Schlachthof jeweils in Welle
  5. Kein Proof-Bot gewinnt eine höhere Stufe; die Matrix belegt dort nur
  Identität und Mindestwelle, keine Gewinnbarkeit.
- **Offener Zeit-Ausreißer aus der Vormessung:** Greta/melee auf Schlachthof
  in SCHWER startete Welle 20 bei 5107,6 s Simulationszeit, lief aber im
  360-s-Zeitlimit nicht fertig und wurde abgebrochen. Der Lauf ist deshalb
  nicht in der festen Matrix; eine längere Prüfung dieses Falls bleibt offen.
- **Gesamtbild:** Der NORMAL-Siegpfad ist über alle Arenen und mehrere Helden
  belegt. Höhere Stufen und weitere Helden bleiben offene Balance-Lücken, die
  die Matrix jetzt sichtbar und regressionsfest macht.

## Tests und Prüfungen

Die 19 Python-Tests in `Tools/test_run_boss_balance_proofs.py` decken jetzt ab:

- Matrix-Validierung: unbekannter Held oder unbekannte Arena, Mod-Held im
  Standardlauf, ungültige Strategie, Seed oder Stufe, ungültige Erwartungen,
  doppelte Schlüssel oder Dateinamen sowie leere Matrix.
- Abdeckung der festen Matrix: 7 Helden, 7 Arenen, 8 Seeds, alle 4
  Bedrohungsstufen, 8 Wächterläufe und je Arena mindestens ein Wächterlauf;
  außerdem 12 Proben sowie für jede höhere Stufe mindestens eine Probe
  außerhalb Kurparks und mit einem Helden außerhalb des Baseline-Duos.
- Kommandozeile: Held, Arena, Stufe, Seed, Strategie und Trace-Pfad sowie die
  Orbit-Schalter nur für Nahkampf.
- Trace-Identität: falscher Held, falscher Heldname in `RUN START`, falsche
  Arena, `players=2`, `full=0`, falsche Strategie, falsche Stufe, fehlende
  Stufe oder fehlender Held werden abgelehnt; `RUN THREAT` wird auch für
  NORMAL geparst.
- Erwartungsregeln: Wächter brauchen Sieg in W20; Proben bestehen ab ihrer
  Mindestwelle, auch bei Niederlage; frühere Niederlagen, fehlende
  Ergebnisse, unbekannte Outcome-Werte und Wellen außerhalb 1–20 fallen durch.
- Laufprüfung und Evidenz: Rückgabecode, Timeout, Fehler beim Prozessstart,
  alte Trace-/Log-Dateien, temporäres `Saved`-Verzeichnis, Identität,
  Erwartung sowie `EVIDENCE.txt` mit allen Matrixzeilen und der Abdeckungszeile.

- Python: `py -3 -m unittest Tools.test_run_boss_balance_proofs -v` →
  **19 Tests OK**.
- Editor-Build: **PASS** (6,4 s). Die C++-Änderung schreibt `RUN THREAT`
  nur zusätzlich in den Trace; Gameplay und Balance bleiben unverändert.
- Trace-Marker: `RUN THREAT tier=0 name=NORMAL` ist in `r_bollwerk_81201.trace`
  und `s_petra_2026.trace` bestätigt; alle 20 Läufe haben `identity=1` und
  `expected=1`, inklusive Heldname, Arena und `players=1 full=1` in `RUN START`.
- Blink: **PASS**, 105 Casts, 0 übersprungen; kleinste Landungsdistanz 214,9
  bei geforderten 210,0 (Marge 4,9); Bergbahn Phase 3 mit 24 Casts: 262,0
  bei geforderten 255,0 (Marge 7,0).
- Ranged: **PASS** (Shooter-Proof 5 Fälle, Cover- und Ziel-Proof 9/9 Fälle).
- Automation: `WS2.Update` **11/11**, `WS2.Combat.Boss` **7/7**.
- Balance- und Fortschrittschecks: `check_cpp_balance.py` **balanced/PASS**,
  `check_wave_balance.py` **PASS**, `check_progression.py` **PASS**.
- Bulwark-Ablation (Endstand 22.12.2026 mit der Wellenmuster-Endregel):
  **PASS**; `petra_only_bulwark` gewinnt W20 (3 Casts, 3 Schildbrüche in W5,
  867 absorbierter Schaden), die Kontrolle gewinnt W20 mit 0 Casts. Der
  Runner prüft den messbaren Effekt: W5-Schaden 106,063 gegen 20,237
  (+85,826; 5,24×) und Phase 2 bei 150,750 s gegen 139,700 s (+11,050 s).
  `Content/Data/bosses.json` ist vor und nach jedem Lauf bytegleich und
  `git diff` dazu sauber; siehe `Docs/Remaining-Points-20261218.md` und
  `Build/pattern_proof/final_matrix/EVIDENCE.txt`.
- Evidenz: `EVIDENCE.txt` mit `overall=PASS`, `summary.json` mit
  `all_passed=true`; Logs und Traces liegen lokal unter
  `Build/balance-matrix-20261220/runner_final/` (gitignoriert).

## Grenzen

- Die Läufe sind deterministische Computer-Proofs mit fester Strategie. Andere
  Seeds, Strategien oder menschliche Spielweise können abweichen.
- Die 12 Erkundungsproben bestehen über ihre Mindestwellen-Grenze, obwohl sie
  aktuell nicht gewinnen. Das ist gewollt: Die Matrix zeigt diese Lücken
  sichtbar an, ohne einen Sieg zu erfinden oder einen bekannten Ausreißer als
  freigegebene Balance zu verklären.
- `ALBTRAUM` und `MEISTER` werden vom Proof-Bot derzeit nicht gewonnen. Die
  Proben belegen nur, dass die Läufe mit korrekter Identität bis zur
  dokumentierten Welle kommen.
- Keine Spiel- oder Balancewerte, keine Pakete und kein Release wurden in
  diesem Beitrag geändert.
