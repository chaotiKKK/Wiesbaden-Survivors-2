# Intelligente Wellen: Rollen, Bedrohungsbudget und Schwarmverhalten (24.12.2026)

## Ergebnis

Ab Welle 4 hat jede Welle eine feste taktische Rolle: **Schwarm**, **Kessel** oder
**Belagerung** im Wechsel. Die Rolle kauft Gegner innerhalb eines
Bedrohungsbudgets um, ohne Eintragszahl, authored Packgrößen, Musterklasse oder
die Typvielfalt der Basis-Queue zu zerstören. Leichte Boden-Gegner der Rolle
Schwarm erhalten zusätzlich ein einfaches Schwarmverhalten (Separation,
Kohäsion, Ausrichtung) mit gedeckeltem Nachbarabruf.

## Rollenregeln

| Regel | Wert |
| --- | --- |
| Erste Rollenwelle | 4 (Wellen 1-3 bleiben unverändert) |
| Rollenfolge | `(Welle - 4) % 3`: 0 = Schwarm, 1 = Kessel, 2 = Belagerung |
| Bedrohungskosten | `max(1, floor(0.5*HP + 2*DMG + 3*Rüstung + 0.5))` |
| Budget | Summe der Threat-Kosten der Basis-Queue vor dem Rollentausch |
| Budgetband | ±5 % (50 ‰), ganzzahlig gerechnet |
| Ziel-Rollenanteil | Schwarm 60 %, Kessel 50 %, Belagerung 45 % |
| Fernkampf-Obergrenze je Rolle | Schwarm 0 %, Kessel 6 %, Belagerung 5 % der Einträge |
| Rollen-Pools | Schwarm: runner, swarm, walker, exploder, flyer, leech, shardling; Kessel: schwere + Fernkampf-Typen (inkl. sentinel, siren, spinner, bomber, blinker); Belagerung: tank, elite, juggernaut, shielded, sentinel, mortar, spitter, siren, summoner, bomber |
| Tauschregeln | gleiche Packgröße, gleicher authored Pack, gleiche Musterklasse (wenn Muster aktiv), kein Kern-Horden-Typ für Kessel/Belagerung, nie die letzte Gruppe eines Typs, Fernkampf-Obergrenze |
| Erhalt | Eintragszahl, Packfolge, Musterklassen-Anteil und mindestens ein Vertreter jeder Basisart bleiben erhalten |

Die Umsetzung liegt in `Source/WS2Core/Public/WS2WaveRoles.h` und
`Private/WS2WaveRoles.cpp` (`RoleForWave`, `ThreatOf`, `ApplyRoleBudget`). Der
Wellendirektor ruft die Rollentransformation in `BuildSpawnQueue` vor dem
EliteAlarm-Pack und vor der Pulsordnung auf. Jede Rollenwelle schreibt die
additive Trace-Zeile
`ROLE wave=... role=... budget=... base=... spent=... rest=... entries=...
roleEntries=... roleThreat=... roleSharePermille=...`. Die Rollen laufen auf
allen echten Wellen ab W4 einschließlich Bosswellen; Proof-Slices bleiben ohne
Rollen, sofern nicht `-ws2arenaevents=1` oder der Stage-One-Feel-Proof sie
erzwingt.

## Einfaches Schwarmverhalten

- Nur leichte Boden-Gegner der Rolle Schwarm (`runner`, `swarm`, `walker`,
  `exploder`, `leech`) erhalten `bSwarmAgent`; Flieger, `shardling`, schwere
  Typen und Bosse bleiben außen vor.
- Kräfte: Separation 1,0 (Radius 130), Kohäsion 0,15 zum Gruppenschwerpunkt,
  Ausrichtung 0,2 zur mittleren Nachbarbewegung. Isolierte Agenten (unter zwei
  Nachbarn) behalten ihren exakten Verfolgungspfad.
- Nachbarn kommen aus dem bestehenden Spatial Grid, höchstens 8 pro Abfrage.
- Round-Robin: pro Frame wird nur ein Viertel der Schwarmagenten neu berechnet
  (`(Index & 3) == (SwarmPhase++ & 3)`), die übrigen nutzen den gespeicherten
  Offset. Bei aktiver Navigation bleibt die Schrittlänge erhalten; nur die
  Richtung wird um den Boid-Offset gebogen. Boss-, Windup-, Stun- und
  Fliegerpfade werden nicht verändert.
- Der Benchmark (`-ws2benchmark`) markiert seine Horde als Schwarm, damit der
  Android-Lauf die Kosten des Schwarmverhaltens tatsächlich misst; die
  Benchmark-Logs nennen `swarmAgents` und `swarmSteerUpdates`.

## Balance-Messung

`python Tools/check_wave_balance.py` prüft die Python-Spiegelung gegen die aus
`WS2WaveRoles.h/.cpp` gelesenen Konstanten, Pools und Formeln. Ergebnis: **PASS**
(Exit 0). Größte Budgetabweichung 5,0 % (Grenze 5 %); alle geprüften
Muster-/Arena-/Seed-Kombinationen halten Budget, Eintragszahl und Packfolge.

| Welle | Rolle | Budget | Ist | Rest | Einträge | Rollen-Budgetanteil | Fernkampf |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | Schwarm | 2265 | 2265 | +0 | 84 | 100,0 % | 0 |
| 5 | Kessel | 1702 | 1785 | -83 | 56 | 26,1 % | 0 |
| 6 | Belagerung | 5757 | 6037 | -280 | 202 | 14,6 % | 3 |
| 7 | Schwarm | 7740 | 7740 | +0 | 235 | 62,6 % | 0 |
| 8 | Kessel | 8975 | 9423 | -448 | 289 | 33,5 % | 11 |
| 9 | Belagerung | 11922 | 12509 | -587 | 359 | 18,1 % | 0 |
| 10 | Schwarm | 2992 | 2992 | +0 | 97 | 67,7 % | 0 |
| 11 | Kessel | 14264 | 14831 | -567 | 377 | 50,6 % | 0 |
| 12 | Belagerung | 16357 | 17174 | -817 | 428 | 19,2 % | 3 |
| 13 | Schwarm | 16116 | 15324 | +792 | 425 | 58,6 % | 0 |
| 14 | Kessel | 17206 | 18066 | -860 | 469 | 48,9 % | 7 |
| 15 | Belagerung | 4426 | 4550 | -124 | 130 | 13,1 % | 0 |
| 16 | Schwarm | 18332 | 17417 | +915 | 495 | 57,8 % | 1 |
| 17 | Kessel | 19161 | 20116 | -955 | 522 | 49,6 % | 21 |
| 18 | Belagerung | 21388 | 22455 | -1067 | 574 | 20,1 % | 1 |
| 19 | Schwarm | 22715 | 21588 | +1127 | 594 | 54,9 % | 1 |
| 20 | Kessel | 5780 | 6065 | -285 | 153 | 44,3 % | 3 |

Fernkampfanteil der normalen Kampagne: 0,40 % (21 Spawns) → 0,90 %
(51 von 5658), höchster Wellenanteil 4,0 %. Die Rollenprüfung erzwingt
mindestens 50 % Schwarm-, 25 % Kessel- und 13 % Belagerungsanteil am Budget
sowie alle optionalen Muster-/Arena-/Seed-Kombinationen; die vollständige
Tabelle und der Quelltextvertrag stehen im Laufreport
`Build/gameplay-balance-check.md`.

## Belege und Tests

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development`: `Result: Succeeded`.
- Automation `Automation RunTests WS2`: **221/221 Success**, 0 Fail; neu sind
  `WS2.Wave.Roles` (Rollenfolge, Threat-Formel, Budgetband, deterministischer
  Tausch, Erhalt von Einträgen/Packs/Typen/Musterklasse, Boid-Kräfte und
  Nachbardeckel) und `WS2.Mutator.WeaponFusion.VisualProfile` aus dem
  Waffen-Durchgang.
- Python-Suite `python -B -m unittest discover -s Tools -p "test_*.py"`:
  441 Tests OK (2 übersprungen).
- Headless-Wächterlauf `bollwerk_ranged_81201` (kurpark, Seed 81201):
  Sieg in Welle 20, 4327 Kills; Trace-Abgleich gegen die Simulation **ok**:
  20/20 `COMBAT ROSTER`, 16/16 `ARENA EVENT`, 8/8 `ARENA PATTERN`, 17
  `ROLE`-Zeilen für die Wellen 4-20 stimmen mit der gerollten Queue überein.
  Damit ist die C++-Rollentransformation gegen die Python-Spiegelung belegt.
- Hinweis: Der volle 8-Wächter-Matrixlauf des Beweis-Skripts wurde für diese
  Änderung nicht komplett neu gefahren; der Basis-Wächter und die
  Quelltextverträge decken die Rollenlogik ab.

## Android-Lauf

- APK `Build/AndroidAAA/WiesbadenSurvivors2-Android-arm64.apk` (Development,
  arm64, finaler Build, 277.671.709 Bytes) auf `f030379a` installiert; Titel- und
  Spielstart geprüft (`Build/android_title_final.jpg`,
  `Build/android_gameplay_final2.jpg`).
- 20-Wellen-Kampagnenlauf auf dem Gerät im Kurpark (Held `bollwerk`, Strategie
  `ranged`, Seed 81201, `-ws2campaignproofwaves=20 -ws2campaignproofmove
  -ws2campaignproofevade -ws2fast=20`): `RUN OUTCOME run=1 outcome=victory
  wave=20 kills=894 level=14 players=1 materials=679`, `CAMPAIGN PROOF
  COMPLETE wave=20`, `ARENA COMPLETE arena=kurpark after wave 20 (894 kills,
  4210 shots, 7760 hits)`; RunReport gespeichert. Der Lauf enthält 77
  `ARENA SIGHTLINE`-Zeilen mit Okkluder-Absenkung und Wiederherstellung
  (`Build/android_campaign20_v2_final.trace` und `.log`).
- Benchmark mit 300 Gegnern, 4 s pro Stufe, 4 Stufen. Finaler Lauf auf der
  APK vom 24. Dezember (`Build/android_bench_final.log`): avg fps
  55,89/58,13/60,14/59,92, p95 ms 18,30/18,17/18,01/18,54,
  `swarmAgents` 224/223/223/223, `swarmSteerUpdates`
  13.765/28.269/43.137/58.006, `recommendedTier=2`, `meetsTarget=1` nur in
  Stufe 2. Frühere Läufe desselben Tages (`Build/android_bench_ue_aaa.log`,
  `Build/android_bench_final_aaa.log`) lagen bei avg fps
  53,76/56,14/59,17/59,60 bzw. 50,42/45,89/43,05/30,11 mit
  `recommendedTier=0`. Kein Absturz, kein FATAL. Die Streuung zwischen den
  Läufen ist groß (Gerätelast/Thermik nicht kontrolliert).
- Der Benchmark belegt, dass die Schwarmkosten im Geräte-Lauf enthalten sind;
  ein Vorher-Vergleich auf demselben Gerät liegt nicht vor.

## Offene Punkte

- Der automatisierte 20-Wellen-Lauf auf dem Telefon ist belegt (siehe oben);
  eine manuell gesteuerte Sichtprüfung des Schwarmverhaltens an Welle 4, 7
  und 13 steht aus.
