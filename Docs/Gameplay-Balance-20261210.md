# Gameplay/Balance 10. Dezember 2026 – Volleys und Rüstungs-Untergrenze

Arbeitsbaum: `D:/WS2-Gameplay-20261210`, Branch `ws2/gameplay-20261210`,
Basis `428ec1d` (1.1.14). Getrennt von Figuren-, Touch-, Audio- und
Release-Arbeit.

## Ausgangslage (belegt, nicht neu gemessen)

`Docs/Playtest-Wellen-1-20.md` hält zwei belegte Ursachen fest:

1. **Flache Salven.** Shooter-Bolt (6), Sirene (14 pro Schuss), Wächter (12),
   Spiral (5) und Bomber (15) nutzten kein `EnemyDamageScale`. Sie blieben von
   Welle 3 bis Welle 20 gleich, während Kontakt und Melee mit der Welle
   wuchsen. `DamagePerWave` war dadurch für diese Treffer kein Hebel.
2. **Rüstung neutralisiert kleine Waffen.** `Remaining − 0,30 · Rüstung` ergab
   bei 2 Schaden gegen Panzer-Rüstung 7 genau 0. Die Kettenkanone T0 und andere
   schwache Stufen konnten Panzer, Elite und Koloss gar nicht verletzen.

Ein separater Chat arbeitet uncommittet im Figuren-Baum an Welle 1–3
(`Docs/Balance-Wellen-1-3.md`, 20/60-Hz-Waffenläufe). Diese Arbeit wird hier
**nicht** wiederholt und nicht überschrieben.

## Änderung

| Datei | Änderung |
| --- | --- |
| `Source/WS2Gameplay/Private/WS2WaveCadence.h/.cpp` | neue Funktion `WS2::WaveCadence::VolleyDamage(FlatDamage, DamageScale)`; klemmt negative Werte auf 0 |
| `Source/WS2Gameplay/Private/WS2Crowd.cpp` | Ranged-Schuss nutzt `VolleyDamage(..., Enemy.DamageScale)` |
| `Source/WS2Gameplay/Private/WS2EnemyShooter.cpp` | Sirenen-/Wächter-/Spiral-Salve und Bolt/Bomber nutzen `VolleyDamage(..., Enemy.DamageScale)` |
| `Source/WS2Gameplay/Private/WS2Crowd.cpp` | `ArmorMinDamageShare = 0,15`; `MitigateEnemyDamage` gibt mindestens 15 % des Treffers frei |
| `Source/WS2Gameplay/Private/WS2VolleyScalingTest.cpp` | neuer UE-Automation-Test `WS2.Combat.WaveEntry.VolleyScaling` |

`Enemy.DamageScale` wird beim Spawn bereits aus `EnemyDamageScale(Welle, Partysize)`
gesetzt. Die Salven folgen damit derselben Kurve wie Kontakt und Melee, ohne
neue Zahlen. Die Basiswerte pro Gegnertyp bleiben unverändert.

Ergebnis am Beispiel: Bolt 6 → 10,5 in Welle 20 (8,2 % von 128 HP), Sirene
14 → 24,5 (19,1 %). Kein einzelner später Salvenschuss tötet sofort.

## Prüfung der 15-%-Untergrenze (frischer Blick, 10.12.)

Der Prüfer las bisher nur `Data/enemies.csv` und nahm 12 als höchste Rüstung.
Das war falsch: `Data/bosses.csv` geht bis **22** (Marktturm). Der Prüfer liest
jetzt beide Tabellen und prüft 160 Waffenstufen gegen jede Rüstung im Bestand
(0, 4, 5, 6, 7, 9, 10, 11, 12, 13, 16, 18, 20, 22).

**Was die Untergrenze repariert (Stufen mit genau 0 Schaden):**

| Rüstung | 0 vorher | 0 nachher |
| ---: | ---: | ---: |
| 7 (Panzer) | 2 | 0 |
| 12 (Koloss) | 4 | 0 |
| 16 (Kochbrunnen-Golem) | 7 | 0 |
| 22 (Marktturm) | 15 | 0 |

**Was sie nicht tut:**

- Sie nerft nichts: jeder Treffer über 15 % bleibt unverändert (Prüfer prüft das).
- Sie überbufft nichts: das Ergebnis liegt nie über dem rohen Treffer.
- Rüstung bleibt Hebel. Bei Rüstung 22 behält der kleinste Treffer (2) 15 %,
der größte (112) 94 %. Bei Rüstung 12 sind es 15 % gegen 97 %.
- Sie hebt nur an, was unter ihr liegt: gegen Rüstung 22 genau 21 Stufen, alle
exakt auf 15 % (z. B. Kettenkanone T0 2 → 0,30, vorher 0,00; Flammer T0 3 →
0,45; Schrotflinte T0 5 → 0,75 pro Pellet).

**Grenze des Kompromisses.** Eine prozentuale Untergrenze belohnt das
Dauerfeuer. Bei Rüstung 22 liegt Kettenkanone T0 mit 2,73 DPS vor Dienstpistole
T0 mit 2,15 DPS; ohne Untergrenze wäre sie 0. Der Kipppunkt liegt rechnerisch
bei `Rüstung ≥ 0,85 · Treffer / 0,30`, für den 8-Treffer-Pistolenschuss also ab
Rüstung 22,7 – nur am oberen Bossende. Absolut bleiben beide bei 2–3 DPS weit
unter Kettenkanone T3 (67,5 DPS gegen Rüstung 22).

**Fazit:** 15 % machen schwache Waffen fair im Sinne von "keine Stufe ist
neutralisiert", und Rüstung belohnt weiter den schweren Treffer. Sie machen
eine T0-Waffe nicht tragfähig gegen einen Boss – das bleibt Aufgabe des
Stufenaufstiegs. Wellen 1–3 sind nicht betroffen: der Schlurfer hat Rüstung 0,
die erste Rüstung kommt mit dem Panzer ab Welle 5.

## Prüfungen

**Ausgeführt (Simulation, keine Engine):**

```bash
python Tools/check_wave_balance.py --out Build/gameplay-balance-check.md
```

Ergebnis `PASS`, Exit 0. Geprüft: Kurve wächst von Welle 1 zu 20, alle drei
Volley-Stellen nutzen `VolleyDamage`, Kontaktschaden ist bei 20 Hz und 60 Hz
gleich (53,57 / 53,57 in Welle 3), Schützen-Salven 10/10 in 19 s, keine der 160
Waffenstufen wird von Rüstung bis 22 neutralisiert, die Untergrenze hebt nur
Treffer unter ihr an und nerft oder überbufft keinen Treffer, und Rüstung trennt
weiter leichten von schwerem Treffer. Sirene und Bolt bleiben unter ihren
Anteilen am Start-Pool.

Der Bericht trennt ausdrücklich: Formel- und Datenprüfung, kein Auto-Zielen,
kein Trefferbild, keine Android-Messung.

**Ausgeführt (Engine, 10.12. 11:20–11:22):**

- Gate: `UE59_BUILD_ENV_OK`, 47,4 GiB frei auf D:.
- Von 11:15 bis 11:20 lief ein fremder echter Playtest im selben Arbeitsbaum
  (`-game`, PID 32904). Solange er die Modul-DLL hielt, brach UnrealBuildTool mit
  "Unable to build while Live Coding is active" ab. Der Prozess wurde nicht
  beendet; nach seinem Ende um 11:20:30 war das Fenster frei.
- Build: `Build.bat WiesbadenSurvivors2Editor Win64 Development` →
  `Result: Succeeded`, 3 Unity-Blöcke neu kompiliert, `UnrealEditor-WS2Gameplay.dll`
  gelinkt (37,8 s).
- `Automation RunTests WS2.Combat.WaveEntry.VolleyScaling+WS2.Combat.Armor.Mitigation`
  (`-nullrhi -unattended`): **2 Tests, 2 Erfolg, 0 Fehler, Exit 0**.
  Bericht: `Build/AutomationReports/armor-floor/index.json`.
- Die 16 Zeilen `LogAutomationTest: Error: Condition failed` beim Start stehen
  auch im Lauf von 10:08 (16×) und kommen nicht aus diesen Tests.

**Nicht ausgeführt:** ein eigener echter Wellenlauf mit Trefferbild. Der fremde
Playtest endete in Welle 1 (20 Kills), also vor dem ersten gepanzerten Gegner
(Panzer ab Welle 5). Er belegt die Untergrenze nicht.

## Offen

- Welle 20 ließ laut `Docs/Playtest-Wellen-1-20.md` 64 Queue-Einträge ungespawnt
  (Spawn-Durchsatz und Wellenende). Nicht angefasst, braucht einen echten Lauf.
- Mörser (10), Zünder-Explosion (12) und Boss-Ladestoß bleiben flach. Bewusst
  offen, weil sie eigene Waffen-/Boss-Abstimmung brauchen.
- Bewegung, Waffenlesbarkeit, Impacteffekte und Performance wurden nicht
  geprüft; dafür fehlt ein Engine-/Gerätelauf.
- Zahlen im echten Spiel (Trefferbild, gefühlte Gefahr in Welle 2–3) sind mit
  dieser Änderung nicht belegt; sie müssen im nächsten Build gemessen werden.
