# Boss-Review zu 38e87e1 — Nachtrag 2026-12-12

Baum: `D:/WS2-BossWaves-20261212`. Basis vorher: `38e87e1`.
Kandidat `D:/WS2-ReleaseCandidate-20261212` wurde nicht geändert.
Kein fremder Prozess wurde gestört. Vor jedem UE-Start lief kein
Unreal-Prozess.

## 1. Shop-Pool-FAIL aus 1.1.22 (zuerst geprüft)

Befund aus `Saved/WS2/packaged_release/arena_kurpark.json` (Lauf v2):

- Daten melden: Waffen 45, Stufen 180, Items 44, Stats 24, Elemente 5.
- Erwartung im Code (`WS2GameMode.cpp`, `BuildShopPoolProofJson`)
  und im Runner: Waffen 41, Stufen 164.
- `offerable` meldet 42 / 168 / 44 / 19 / 5 statt 42 / 168 / 44 / 24 / 5.

Ursachen, aus den Daten geprüft:

1. Waffen: `Content/Data/weapons.json` hat in Basis `e3c86e7` und im
   Kandidaten 45 Waffen mit je 4 Stufen = 180. Die Zahl 41/164 ist
   eine alte Erwartung. Sie wurde nicht weggetestet.
   Zusätzlich haben 3 Waffen ein `requiredHero`
   (`giftblick`, `brandmauer_schildstoss`, `brandmauer_ordnungsgewehr`).
   Der Proof zieht ohne Hero-Kontext. Darum sind nur 42 Waffen und
   168 Stufen erreichbar. Das ist eine echte Grenze des Proofs,
   kein Zufall.
2. Stats: 5 Stats haben kein `offerAmount`/`offerEffect` in
   `stats.json` (`eng`, `luck`, `harvest`, `xpGain`, `bounce`).
   Sie können nie auf einer Level-Karte erscheinen. Darum 19 statt 24.
   Der Kommentar in `WS2Progression.cpp` sagt das selbst.

Fazit: Kein neuer Defekt im Kauf selbst. Zwei offene Punkte bleiben:
Die Erwartung 41/164 im Code und im Runner ist falsch zum Datenstand.
Der Proof meldet fälschlich „alle Stats erreichbar“, obwohl 5 Stats
nie angeboten werden und 3 Waffen einen Hero brauchen. Empfehlung:
Erwartung aus den Daten ableiten (Waffen gesamt, Waffen ohne
Hero-Pflicht getrennt) und Stats ohne Angebot gesondert zählen.
Bewusst nicht in diesem Boss-Commit geändert.

## 2. Boss-Normalisierung (statt pauschaler Multiplikatoren)

Problem aus dem Review, bestätigt: Rotation nach Datenbank-Index plus
ein Multiplikator je Welle kehrt die Schwierigkeit um
(z. B. Neroberg W5 13.640 HP, W10 2.600 HP).

Neu in `WS2WaveCadence`:

- Ziel-HP je Slot für alle Bosse gleich: W5 3.000, W10 6.500,
  W15 13.000, W20 24.000 (Solo, vor Party-Rampe).
- Kleiner Charakter-Faktor: `clamp(sqrt(BaseHP/8000), 0,85, 1,30)`.
  Starke Bosse werden früh gedämpft, schwache spät angehoben.
  Das Band je Slot bleibt unter dem Abstand zum nächsten Slot.
- Schaden-Ziel je Slot: 20 / 26 / 32 / 38. Daraus ein Schaden-Scale
  je Boss, plus Party-Rampe. Phasen-Schüsse nutzen denselben Scale
  über `Enemy.DamageScale` (bestehende Logik, Test PartyDamage).
- Rüstung: wirksam = 50 % Slot-Ziel (8/12/16/20) + 50 % Basis-Rüstung.
  `SpawnBoss` bekommt jetzt die wirksame Rüstung direkt
  (`EffectiveArmor`, Default -1 = Basis). Werte >= 0 sind absolut.
- Auswahl nach Stärke sortiert: schwächster eigener Boss zuerst,
  stärkster eigener Boss im Finale. Zwei eigene Bosse:
  schwach, stark, schwach, stark. Ein eigener Boss:
  eigen, schwächster global, stärkster global, eigen.
  Kurpark-Fallback: schwächster, unteres Drittel, oberes Drittel,
  stärkster aus allen acht.
- Kurze Proof-Läufe ohne Kampagnenlänge behalten den alten Pfad
  (pauschaler Scale, kleine Proof-HP bleibt möglich).

Effektive Werte (Solo, gerundet), Beispiele:

- Neroberg: W5 bergbahn 2.550 HP / Rüstung 9,5 — W10 rogueki
  8.450 HP / 16 — W15 bergbahn 11.050 HP / 13,5 —
  W20 rogueki 31.200 HP / 20. Steigend trotz Wechsel.
- Innenstadt: W5 kurhaus 2.550 HP — W10 marktturm 8.450 HP —
  W15 kurhaus 11.050 HP — W20 marktturm 31.200 HP.
- Kurpark (Fallback): W5 bergbahn 2.550 — W10 sirenkollektiv 5.525 —
  W15 kochbrunnen 15.244 — W20 marktturm 31.200 HP.

Die Log-Zeile `BOSS WAVE ...` meldet jetzt zusätzlich
`effArmor`, `effHp` und `slotTarget`, damit echte Läufe prüfbar sind.

## 3. Bodenwarnungen geprüft

- Reguläre Wellen: `WS2WaveDirector` legt je Spawn-Beat
  `SpawnWarnings` an (Kreis am Boden, Replikation über GameState).
  Codepfad unverändert aktiv, wenn `bBossWave == false`.
- Bosswellen: Begleit-Spawns bekommen keinen Warnkreis
  (`if (!bBossWave)`). Boss-Angriffe behalten ihre eigenen
  Warnungen über `BeginBossWarning` im Crowd-Code.
- Sichtprüfung der gerenderten Kreise steht aus. Der Kandidaten-
  Proof-Lauf v2 hatte Bosse aus (`-ws2noboss=1`), daher gibt es
  dort keine `BOSS WAVE`-Zeile. Kein Screenshot-Beweis für Kreise.

## 4. Geprüft

- Editor-Build Boss-Baum: `Result: Succeeded` (`Build/boss_editor3.log`).
- Automation einzeln, je `Result={Success}` im Log:
  `WS2.Combat.WaveEntry.RimBeats` (inkl. neue Normalisierungs-Checks:
  Slot-Band, Anstieg der Slot-Minima, Schaden/Rüstung, Party-Rampe),
  `WS2.Combat.Boss.PartyDamage`, `WS2.HUD.WaveClock.Modes`.
- Echte Läufe als Belege: Kandidat Solo-Proof v2 (Welle-15- und
  Welle-20-Berichte im Trace, Ergebnis 20/20, Bosse aus) und die
  früheren Boss-/LAN-Proofs der Basis. Ein gepackter Boss-Durchlauf
  1–20 im Boss-Baum steht noch aus.

## 5. Offen

- Keine gemessene Balance: Zielwerte sind rationale Anker, keine
  Zeit-zu-Kill-Messung. Verwundbare Testläufe (echte Bossläufe mit
  Log `effHp`) fehlen noch für den Boss-Baum.
- Shop-Pool-Erwartung 41/164 und Proof-Grenzen (Hero-Waffen,
  Stats ohne Angebot) sind dokumentiert, aber nicht repariert.
- Koop-Bosslauf im Boss-Baum nicht erneut gefahren.
- Android-Gerätetest nicht in diesem Schritt wiederholt.
