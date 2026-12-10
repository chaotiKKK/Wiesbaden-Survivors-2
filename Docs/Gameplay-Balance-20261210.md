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

## Prüfungen

**Ausgeführt (Simulation, keine Engine):**

```bash
python Tools/check_wave_balance.py --out Build/gameplay-balance-check.md
```

Ergebnis `PASS`, Exit 0. Geprüft: Kurve wächst von Welle 1 zu 20, alle drei
Volley-Stellen nutzen `VolleyDamage`, Kontaktschaden ist bei 20 Hz und 60 Hz
gleich (53,57 / 53,57 in Welle 3), Schützen-Salven 10/10 in 19 s, keine
Waffenstufe wird von Rüstung 12 neutralisiert, Sirene und Bolt bleiben unter
ihren Anteilen am Start-Pool.

Der Bericht trennt ausdrücklich: Formel- und Datenprüfung, kein Auto-Zielen,
kein Trefferbild, keine Android-Messung.

**Nicht ausgeführt (Engine):** `Automation RunTests WS2.Combat.WaveEntry.VolleyScaling`
und ein echter Wellenlauf. Grund: D: hatte zur Messung 17 GiB frei, das
UE-5.9-Gate verlangt 20 GiB; zusätzlich lief ein fremder UBT-Prozess. Es wurde
kein Unreal-Prozess gestartet oder beendet.

## Offen

- Welle 20 ließ laut `Docs/Playtest-Wellen-1-20.md` 64 Queue-Einträge ungespawnt
  (Spawn-Durchsatz und Wellenende). Nicht angefasst, braucht einen echten Lauf.
- Mörser (10), Zünder-Explosion (12) und Boss-Ladestoß bleiben flach. Bewusst
  offen, weil sie eigene Waffen-/Boss-Abstimmung brauchen.
- Bewegung, Waffenlesbarkeit, Impacteffekte und Performance wurden nicht
  geprüft; dafür fehlt ein Engine-/Gerätelauf.
- Zahlen im echten Spiel (Trefferbild, gefühlte Gefahr in Welle 2–3) sind mit
  dieser Änderung nicht belegt; sie müssen im nächsten Build gemessen werden.
