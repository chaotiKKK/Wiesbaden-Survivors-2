# Progression und Shop: Ursachen, Kurve, Prüfwerte (10.12.2026)

Arbeitsbaum `D:/WS2-Progression-20261210`, Branch `ws2/progression-20261210`,
Basis `0d87bea` (Gameplay-/Balance-Stand von 11:22). Getrennt von
`D:/WS2-Gameplay-20261210` (dort uncommittete Arbeit eines anderen Chats),
`D:/WS2-W20-20261210` (Spawn-Cap, nicht angefasst) und `D:/WS2-R114`.

## 1. Was das Problem verursacht (aus Quellen und Messungen, nicht neu gespielt)

| # | Ursache | Beleg |
| ---: | --- | --- |
| 1 | Das Stufenbrett zog drei **aufeinanderfolgende** Katalogzeilen: `Db.Stats[(Seed + Offset) % N]`. Aufeinanderfolgende Zeilen sind z. B. `dmgP, melee, ranged` oder `atkSpd, crit, critDmg`. Damit kamen immer dieselben Nachbar-Karten, und jede gab die **volle** Menge. | alter Code `WS2GameMode.cpp` `DrawLevelRewardOffers`, `BuildStatOffer` |
| 2 | Stufenkarten kosteten nichts und hatten **keine Grenze**: `AbilityPct += Amount` bzw. `this->*Member += Amount`. | `WS2PlayerPawn.cpp:866` (vorher) |
| 3 | Jede Stufe gab zusätzlich **+1 % Schaden und +6 Leben** ohne Grenze. Bei Stufe 74 sind das +73 % Schaden, unabhängig von den Karten. | `WS2GameMode.cpp` `AddKill` (vorher) |
| 4 | Bewegungstempo war `430 * (1 + SpeedPct/100)` ohne Obergrenze; die gemessene Gruppe C hatte nach 68 Karten weit über +100 % Tempo. | `WS2PlayerPawn.cpp` `ApplyMovementStep` |
| 5 | Ausrüstungspreise waren **fest** (18–140), nur Waffen stiegen mit der Welle. Übrig: 6.544 Material in Welle 20. | `WS2MerchantDraw.cpp` `ItemPrice` (vorher), Messung Gruppe C |

Gemessene Folge (Gruppe C, echter Lauf): 3.509 Kills, Stufe 74, 68 Stufenkarten,
gefährlichster Abschnitt Welle 8–11, Welle 20 mit Restmaterial 6.544. Gruppe A/B
(ohne bzw. mit einem Kauf) starben dagegen in Welle 1 bzw. 3 – der Unterschied
zwischen „Stehen reicht“ und „Stehen stirbt“ war die Zahl der kostenlosen Karten.

## 2. Die neue Kurve

Neu: `Source/WS2Gameplay/Private/WS2Progression.h/.cpp` – eine Stelle für alle
Regeln, reine Funktionen ohne Welt.

- **Wiederholung schwächt ab:** die n-te Karte einer Eigenschaft gibt
  `OfferAmount * max(0,30; 0,72^(n-1))`. Fünf Schadenskarten ergeben 29,1 statt 50.
- **Obergrenzen** (harte Grenze, jeder positive Gewinn wird gekappt):
  Tempo 30 %, Angriffstempo 100 %, Schaden 150 %, Fernkampf/Nahkampf je 100 %,
  Elementar 120 %, Krit 60 Punkte, Kritschaden 200 %, Reichweite 50 %,
  Rüstung 15, Ausweichen 60, Lebensraub 40 %, Rückstoß 100 %, Regeneration 12/s,
  Explosionsgröße 100 %, Durchschlag 4, Abpraller 2, Technik 60, Glück 150,
  Ernte 40, EP-Gewinn 50 %, Fähigkeitsstufe 5, Fähigkeits-Abklingzeit 40 %.
  Leben hat **keine** Obergrenze.
- **Stufenbrett:** drei Karten, je eine aus **Angriff**, **Verteidigung/Bewegung**
  und **Nutzen**; innerhalb der Gruppe gezogen mit dem vorhandenen `FWS2Rng`,
  gleicher Seed → gleiches Brett. Eine Eigenschaft an ihrer Obergrenze wird nicht
  mehr angeboten. Jede Karte nennt ihren **echten** Betrag („+7,2 % Schaden“).
  Die Gruppen enthalten nur Eigenschaften mit `offerAmount` in `stats.json`
  (`eng`, `luck`, `harvest`, `xpGain`, `bounce` haben keinen und erscheinen nie):
  Angriff 10 (`dmgP`, `atkSpd`, `ranged`, `melee`, `elem`, `crit`, `critDmg`,
  `pierce`, `expSize`, `abilityRank`), Verteidigung 6 (`maxHp`, `hpRegen`,
  `armor`, `dodge`, `speed`, `lifesteal`), Nutzen 3 (`range`, `knock`,
  `abilityCdMod`). Jede Gruppe hat mindestens drei Karten, sonst wäre ihre Karte
  immer dieselbe.
- **Stufenbonus:** +1 % Schaden und +6 Leben laufen jetzt durch `ApplyStat`, also
  durch dieselbe Grenze. Kein Bypass mehr.
- **Shop:** Ausrüstung kostet `Preis * (1 + 0,06 * (Welle-1))` (130 → 278 in
  Welle 20). Waffenpreise bleiben wie bisher (`+2 je Welle`).
- **Kein Kauf ohne Wirkung:** `ApplyItemStats` meldet, wie viele Eigenschaften
  wirklich gestiegen sind. Ist der ganze Block an der Obergrenze, bucht der Shop
  nichts („AM MAXIMUM“). Eine Stufenkarte an der Grenze wird ebenso abgelehnt.
- **Heldenbonus:** `RefreshWeaponLoadout` merkt sich nur den **angewandten** Teil
  eines Bonus. Vorher hätte ein gekappter Bonus beim Entfernen zu viel abgezogen.
- **Koopl** (LAN): gleicher Seed für alle, aber Betrag und Obergrenze je Käufer.
  Ein Gast hängt nicht an der Abschwächung des Hosts.

Geänderte Dateien: `WS2Progression.h/.cpp` (neu), `WS2ProgressionTest.cpp` (neu),
`WS2GameMode.cpp`, `WS2PlayerPawn.h/.cpp`, `WS2MerchantDraw.cpp`,
`WS2MerchantDrawTest.cpp` (Erwartungen an den neuen Wellenpreis),
`Tools/check_progression.py` (neu), diese Datei.

## 3. Geprüfte Werte

`python Tools/check_progression.py` → **PASS**, Exit 0. Bericht:
`Build/progression-check.md` (gitignored). Simuliert mit den **gemessenen** 68 Karten
eines echten Laufs. Hinweis 17.12.2026: Das Werkzeug liest inzwischen die
Spät-Horden-HP der 1.1.36-Balance und den aktuellen Spawnplan; die Tabellen in
diesem Abschnitt beschreiben den ursprünglichen 10.12.-Stand.

### Drei Builds nach 68 Karten

| Build | Schaden % neu | alt | Angriffstempo % neu | alt | Tempo % neu | alt |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| ausgewogen | 99 | 113 | 22 | 30 | 26 | 40 |
| Schaden | 111 | 153 | 35 | 70 | 0 | 0 |
| Bewegung/Verteidigung | 73 | 73 | 0 | 0 | **30** | **120** |

„alt“ = bisherige Regel (volle Menge, keine Grenze) auf derselben Kartenfolge.

### Stehenbleiben, nur Stufenkarten und Startwaffe

| Welle | Ankünfte/s | Quelle | Kills/s ausgewogen | Kills/s Schaden | Kills/s Bewegung |
| ---: | ---: | --- | ---: | ---: | ---: |
| 1 | 3,35 | gemessen | 1,63 | 1,86 | 1,54 |
| 2 | 3,08 | gemessen | 1,62 | 1,92 | 1,34 |
| 3 | 2,83 | gemessen | 1,47 | 1,60 | 1,09 |
| 8 | 3,08 | geschätzt | 1,80 | 2,71 | 1,20 |
| 13 | 3,94 | geschätzt | 2,38 | **3,84** | 1,32 |
| 20 | 4,93 | gemessen | 2,03 | 3,62 | 0,96 |

Alte Regel auf derselben Folge: Welle 3 1,63; Welle 8 3,57 (über 3,08);
Welle 13 7,37 (über 3,94); Welle 20 11,20 (über 4,93) – dort kippt Stehenbleiben.

Der engste Punkt ist Welle 13 (3,84 gegen 3,94). Grund: die Ankunftsrate für
Wellen 8 und 13 ist **geschätzt** (gemessen sind nur 1, 2, 3, 20). Ein echter
Welle-13-Spieler hat zusätzlich Waffen – das ist genau der verdiente Teil.

### Verdienter Sieg mit der gemessenen Ausrüstung

19 Käufe, sechs Waffen (Pistole T4, Sonic T4, Messer T4, Frost T4, Löschwasser T3,
MP T2) bei 4,93 Ankünften/s und 133 Ø-Gegner-HP:

| Build | Kills/s mit Ausrüstung |
| --- | ---: |
| ausgewogen | 13,14 |
| Schaden | 23,44 |
| Bewegung/Verteidigung | 6,17 |

Welle 20 lässt sich also weiter gewinnen – aber mit gekaufter Ausrüstung, nicht
durch kostenlose Karten allein.

### Wellen 1–3, Taktung

- Ein Welle-1-Läufer stirbt in jedem Build in unter 1,5 s (Startwaffe): Welle 1
  bleibt Lernphase.
- Drei Kontakte eines Welle-3-Schlurfer-Treffers töten einen Steher mit 146 LP in
  2,7 s. Spätes Ausweichen bleibt in Welle 2–3 gefährlich (schon belegt: R114-Lauf
  Welle 3 = 183,63 Schaden in 19 Treffern, 17 davon Projektile, Tod nach 26 s).
- Kontaktschaden 3 s: 53,57 bei 20 Hz und 53,57 bei 60 Hz; Schützen-Salven in 19 s:
  10 und 10. Kein Bildratenvorteil.

### Shop

| Größe | Welle 1 | Welle 20 |
| --- | ---: | ---: |
| Ø Ausrüstungspreis | 60 | 128 |
| Käufe für 6.544 Restmaterial | 110 | 51 |

## 4. Gegner-HP, DPS und Dichte: Abgleich ohne Änderung

- Gegner-HP `1,22 + 0,18*(Welle-1)` → 4,64× in Welle 20; Gegner-Schaden
  `1,18 + 0,03*(Welle-1)` → 1,75×. Beide bleiben **unverändert**: die Kurve wächst
  langsamer als die Gegner-HP, also verschärft die Änderung das Spiel nicht zusätzlich.
- Dichte und Spawn-Cap bleiben **unangetastet** – das ist die offene Aufgabe aus
  `VORSCHLAG-W20-SPAWNS-20261210.md` im W20-Chat, hier nicht doppelt bearbeitet.
- LAN: `PartyHealthScale` (1,09 je Spieler) und `PartyDamageScale` (1,06) bleiben
  gleich; die Stufenboni sind je Spieler. **Nicht getestet** – kein LAN-Lauf.

## 5. Simulation und echte Tests, klar getrennt

**Ausgeführt:**
- `python Tools/check_progression.py` → PASS (Formeln, Daten, Verdrahtung;
  stehender Spieler; 20/60 Hz; Preise). Das ist eine **Simulation**.

**Nicht ausgeführt (Gründe):**
- **Kompilierung und UE-Automation** (`WS2.Progression.StatCeilings`,
  `WS2.Progression.LevelUpBoard`, `WS2.Progression.NoRunaway` sowie die
  angepassten Merchant-Tests): nicht gebaut. Grund: D: hatte bei der Arbeit
  16,9–18,4 GiB frei, das Gate `check_ue59_build_env.py` verlangt 20 GiB; zusätzlich
  lief ein fremder `UnrealEditor` (PID 44884, Start 12:29) mit Live Coding. Kein
  fremder Prozess wurde beendet, kein Fenster erzwungen.
- **Echter Spieltest, Bild, Android, LAN:** nicht gelaufen. Damit ist der
  **Spielspaß nicht belegt**; belegt sind nur Kurve, Grenzen und Verdrahtung.

## 6. Offen

1. Editor bauen und die drei neuen UE-Tests plus `WS2.Gameplay.Merchant.*` in einem
   freigegebenen Fenster fahren (D: ≥ 20 GiB, kein fremder UE-Prozess).
2. Echter Wellenlauf mit den neuen Karten (Welle 1–3, 8, 13, 20) und mit Einkauf;
   Trefferbild und Tempo vergleichen, nicht nur Zahlen.
3. Android: Karten lesbar (längere Effekttexte mit Dezimalbetrag) und
   Preiswachstum im Shop auf kleinem Bildschirm prüfen.
4. LAN: zwei Spieler, unterschiedliche Kartenzahl, gleiche Karten-IDs prüfen.
5. **(behoben 19.12.2026)** Stufenkarten-Zähler (`StatPickCounts`) liegen jetzt in
   `FWS2SoloPawnCheckpoint`, werden validiert (bekannte Eigenschaft, 0..100000),
   mitgespeichert und beim Fortsetzen sowie in der LAN-Fortsetzung
   wiederhergestellt. Alte Checkpoints ohne das Feld laden mit leerer Zählung.
   `WS2.Solo.Checkpoint.PickDecay` prüft, dass eine fortgesetzte Runde weiter
   abgeschwächte Karten erhält.
6. **(LAN-Worst-Case, 19.12.2026)** `WS2.LAN.HostContinuation.WorstCase`
   konstruiert einen gültigen LAN-Checkpoint mit allen 24 Stats am Obergrenzwert,
   allen 24 `StatPickCounts` (68 Karten je Stat als realistisches Kampagnen-
   Maximum; der int32-Wert 100000 hat dieselbe Bytegröße), sechs voll
   fusionierten Waffen (24 Zutaten) und maximalem Fortschrittslog: `ShopPicks`
   füllt die neue Validierungsgrenze von 8192 Zeichen (409 Einträge
   `item:bollwerkplatte;` plus ein 12-Zeichen-Eintrag `item:kaffee;`, zusammen
   410 Shop-Einträge). Der tagged Snapshot braucht **14666 Bytes** und überschritt
   damit die alte 8192-Byte-Grenze. `ShopPicks` ist jetzt in
   `IsValidForCurrentData` auf `MaxShopPicksChars = 8192` begrenzt; größere Logs
   werden abgelehnt und erzeugen keinen LAN-Snapshot.
   `UWS2SoloCheckpoint::MaxLanContinuationBytes` liegt bei **16384** (vorher
   8192): 1718 Bytes Reserve für den geprüften Worst Case, ohne Feldformat oder
   LAN-RPC zu ändern; bestehende Checkpoints mit normalem Log bleiben lesbar.
   Der Test prüft jedes Fortschritts-, Pawn- und Waffenfeld im Roundtrip sowie
   alle sechs Slots mit 18 Donoren und die Stat-Zähler beim Restore in einen
   Gast-Pawn. Die Zählergrenze 100000 (und 100001 als ungültig) prüft
   `WS2.Solo.Checkpoint.TierFive`.
7. Welle-13-Ankunftsrate echt messen, um die geschätzte Zahl zu ersetzen.
