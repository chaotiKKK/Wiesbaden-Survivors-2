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

Fazit: Kein neuer Defekt im Kauf selbst. Der Proof meldete falsch:
41/164 war eine alte feste Erwartung, und er verglich erreichte
Stats gegen alle 24, obwohl 5 nie angeboten werden. Das ist jetzt
repariert (siehe Nachtrag unten). Die Waffengrenze 42/168 im leeren
Kontext ist plausibel: ohne Hero-Id filtert der Draw die drei
heldengebundenen Waffen aus. Der Katalog hat 45 Waffen und 180 Stufen.

## 1a. Nachtrag: Shop-Pool datenbasiert getrennt (2026-12-12, abends)

Der Proof leitet jetzt alles aus den Daten ab. Keine feste Zahl
41/164 oder 24 als Pflicht mehr.

- `catalog`: Gesamtzahl aus den Daten, getrennt nach allgemeinen
  Waffen (ohne Hero-Pflicht) und Zahl der anbietbaren Stats
  (nur Stats mit `offerAmount > 0` und `offerEffect`).
  Aktueller Datenstand: 45 Waffen / 180 Stufen gesamt,
  42 / 168 allgemein, 19 anbietbare Stats von 24.
- `offerableGeneral`: Ziehen ohne Hero. Erwartet sind genau die
  allgemeinen Waffen und Stufen. Die drei Hero-Waffen dürfen nicht
  erscheinen.
- `offerableByHero`: Ein Ziehen je gefundenem Hero aus den Daten
  (`sylvia`, `brandmauer_afd`, `brandmauer_cdu`). Erwartet ist die
  allgemeine Menge plus genau die eigene Hero-Waffe.
  Aktuell je Hero 43 Waffen / 172 Stufen.
- Stats: Die fünf Stats ohne Angebot (`eng`, `luck`, `harvest`,
  `xpGain`, `bounce`) werden nicht als Pflicht behandelt. Geprüft
  wird nur, dass alle 19 anbietbaren Stats erscheinen und kein
  anderer Stat erscheint.
- `complete` / `fullPoolOfferable` sind nur wahr, wenn Katalog,
  allgemeine Angebote, Hero-Angebote und Stats zusammenpassen.

Tests, neu oder erweitert:

- `WS2.Gameplay.Merchant.HeroWeapons`: Katalog allgemein gegen
  je Hero getrennt. Prüft alle drei Hero-Waffen mit dem richtigen
  Charakter, und dass ein Charakter nie die Waffe eines anderen
  Charakters sieht. Zuerst Absturz durch unsicheren `TMap[]`-Zugriff
  in der Testlogik, behoben und erneut erfolgreich gelaufen.
- `WS2.Progression.OfferableStats`: Alle anbietbaren Stats erscheinen,
  alle Stats ohne Angebot erscheinen nie.
- Runner-Prüfung (`Tools/run_packaged_proof.py`): Vergleich jetzt
  datenbasiert über die Felder `catalog`, `offerableGeneral` und
  `offerableByHero` aus dem Report. Alte Konstanten bleiben nur für
  alte Reports. Ein synthetischer Gegenfall mit falscher Hero-Stufe
  fällt durch (selbst geprüft, kein Spielbeweis).

Geprüft nach der Reparatur:

- Editor-Build Boss-Baum: `Result: Succeeded` (`Build/shop_editor2.log`).
- Automation einzeln, je `Result={Success}` im Log:
  `WS2.Gameplay.Merchant.HeroWeapons`,
  `WS2.Gameplay.Merchant.SylviaGiftblick`,
  `WS2.Progression.OfferableStats`,
  `WS2.Progression.LevelUpBoard`,
  `WS2.Gameplay.Merchant.OfferProgression`.
- Runner: Python-Compile ok, synthetischer Report mit 45/180,
  allgemein 42/168, je Hero 43/172, Stats 19 von 24 alle PASS.
- Kein gepackter Lauf mit dem neuen Proof-JSON gefahren. Der alte
  Kandidaten-Lauf v2 bleibt ein Beleg mit altem Format.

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

## 3a. Nachtrag: Nur Bossangriffe warnen am Boden (2026-12-12, nachts)

Auftrag: Bodenhinweise nur für Bossangriffe. Reguläre Spawnwarnkreise
sind jetzt entfernt. Die dezenten Boss-Angriffs-Vorwarnungen bleiben.

Entfernt:

- `FWS2WaveSpawnWarning` und `SpawnWarnings` im GameState samt
  Replikation (`WS2GameState.h/.cpp`).
- Erzeugung im `WS2WaveDirector` (bisher `if (!bBossWave)`). Die
  Trace-Zeile heißt jetzt `WAVE SPAWN PLAN` statt
  `WAVE SPAWN WARNING`. Die interne Vorlaufzeit (0,64 s) bleibt;
  sie steuert nur, wann der Beat geplant und freigegeben wird.
- Zeichnung, Farb- und Aktiv-Hilfen und `WAVE SPAWN VIEW` im
  PlayerController, plus `SeenSpawnWarningViews`.

Erhalten:

- Boss-Angriffswarnungen komplett: `BossWarnings` im GameState,
  `BeginBossWarning`/`ResolveBossWarning`, alle Stile (Ring, Fächer,
  Kreuz, Streuung, Ansturm), Randpfeile (`ViewportIngress`) und
  `BOSS WARNING VIEW`-Trace.
- Faire Spawnpositionen ohne Kreis: `TryPlanSpawnBeat` plant weiter
  auf 620-920 Abstand mit weniger genutzter Seite zuerst, prüft
  `CanPlaceSpawn` (Mindestabstand 352, freie Fläche) und lehnt
  Punkte hinter der Kamera oder auf dem Bildschirm ab
  (`MeasureSpawnCamera`). Die Freigabe prüft die Kamera erneut.
  Der Legacy-Pfad (`SpawnWhenReady`) nutzt dieselben Gates.

Belege aus gepackten Läufen (siehe Abschnitt 6): `WAVE SPAWN WARNING`
kommt 0-mal vor, `camera=off` bei allen Freigaben, kein
`camera=onscreen` und kein `camera=behind`. `BOSS WARN START` und
`BOSS WARNING VIEW` laufen weiter.

Kein Screenshot-Beweis für die Boss-Vorwarnung: Die Option
`-ws2bosswarningshot=` schrieb in diesen Läufen kein Bild. Sichtbar
im Log ist nur, dass Pfade gebaut und gezeichnet wurden
(`BOSS WARNING VIEW ... paths=4`).

## 6. Gepackte Läufe nach c8fd7e9 (2026-12-12, nachts)

Windows-Paket gebaut: Shipping-Build gut, Cook gut,
`Dist/Release-1.1.22/Windows/WiesbadenSurvivors2.exe`. Gates vor
jedem Lauf geprüft: kein fremder UE- oder Spielprozess lief.

### Lauf 1: echt, verwundbar, ohne Zeitverkürzung

- Befehl ohne `-ws2fast`, ohne `-ws2invuln`, ohne `-ws2noboss`,
  mit `-ws2full=1`, Kurpark, Leonidas.
- Ergebnis: Niederlage in Welle 3 (`RUN OUTCOME ... defeat wave=3`).
  Das Fenster blieb danach offen stehen. Ich habe es beendet.
- Shops in Welle 1 und 2 liefen. Ein Bosslauf kam nicht zustande.

### Lauf 2: verwundbar, Zeit verkürzt, volle Boss-HP

- Befehl mit `-ws2fast=100`, ohne `-ws2invuln`, ohne `-ws2noboss`,
  mit `-ws2full=1`, Kurpark, Leonidas. Die Wellen sind verkürzt.
  Boss-HP ist voll (kein `-ws2bossproof`).
- Ergebnis: Niederlage in Welle 5. Welle 5 war eine Bosswelle:
  `WAVE CLOCK mode=boss wave=5 bossPhase=1`, Boss bergbahn.
  Neun Boss-Vorwarnungen liefen (Stufe 1, Muster `rails`,
  0,72 s Vorlauf). Danach Stufe 1 ohne Wechsel.
- Spawn-Belege: alle Freigaben `camera=off`, 53 Belege in den
  Läufen 2 und 3 zusammen, 0 auf dem Bildschirm, 0 hinter der
  Kamera. Abstände 625 bis 999.
- Kein Sieg, kein Ergebnis-JSON. Die Datei `arena_kurpark.json`
  wird nur bei Sieg geschrieben (`WriteVictoryReport`).

### Lauf 3: verwundbar, Zeit verkürzt, Bosstest-HP

- Befehl wie Lauf 2, plus `-ws2bossproof=1`: Boss-HP klein
  (600 statt Ziel-HP). Das ist kein Balancetest.
- Ergebnis: Niederlage in Welle 5 gegen denselben Boss.
  Sechs Boss-Vorwarnungen, Stufe 1. Kein Phasenwechsel gemessen.
- Shop-Belege: Käufe in den Wellen 1 bis 4 im Trace.

### Getrennt ausgewiesen

- Echt und verwundbar (wahre Kämpfe): Lauf 1 bis 3. Alle endeten
  mit Niederlage vor einem Boss-Sieg. Kein Lauf erreichte
  Welle 10, 15 oder 20. Kein Zeit-zu-Kill-Wert.
- Beschleunigt und unverwundbar (Proofs): der alte Runner-Lauf
  mit `-ws2fast=100 -ws2invuln=1 -ws2noboss=1` aus dem Kandidaten
  bleibt ein Proof. Er beweist kein Boss-Gefecht.
- Koop: kein neuer Koop-Bosslauf in diesem Schritt gefahren.
  Der LAN-Beweis stammt aus der Kandidaten-Basis.
- Android und Leistung: nicht getestet in diesem Schritt.
  Kein Gerätetest, keine FPS-Messung als Beleg.

Automation nach der Warn-Entfernung, einzeln:

- `WS2.Boss.Warning.ViewportIngress`: Success.
- `WS2.Combat.Boss.PartyDamage`: Success.
- `WS2.Combat.WaveEntry.RimBeats`: Success.
- `WS2.HUD.WaveClock.Modes`: Success (Backup-Log).
- `WS2.Gameplay.Merchant.HeroWeapons`: Success.
- `WS2.Progression.OfferableStats`: kein Abschluss im Log
  dieser Serie. Ein älterer Success im Backup-Log bleibt.
  Offen erneut zu fahren.
- Editor-Build: `Result: Succeeded` (`Build/boss_warn_editor.log`).
- Shipping-Build und Cook: gut (`Build/boss_warn_shipping2.log`,
  `Build/boss_warn_cook.log`).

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
- Shop-Pool: datenbasiert getrennt repariert und getestet (Abschnitt
  1a). Ein gepackter Lauf mit neuem Format steht aus. Das
  Ergebnis-JSON wird nur bei Sieg geschrieben.
- Koop-Bosslauf im Boss-Baum nicht erneut gefahren.
- Android-Gerätetest nicht in diesem Schritt wiederholt.
- Boss-Durchlauf bis Welle 20 mit Sieg fehlt. Die Auto-Spielerin
  stirbt in Welle 5 am ersten Boss. Phasen 2 und 3, Belohnung und
  Finale sind im gepackten Spiel nicht belegt.
- Screenshot der Boss-Vorwarnung fehlt.
- `WS2.Progression.OfferableStats` in dieser Serie ohne
  Abschluss im Log. Erneut fahren.

## 6. Runde 2 (Stand `41349e5`)

Paket: `Dist/Release-1.1.22/Windows/WiesbadenSurvivors2.exe`.
Belege: `Build/bossround2/`. Kein Tag, kein Upload.
Jeder Lauf ist einzeln nach freiem Gate gefahren.

### Funktionsproof, ausdrücklich kein Balance-Beleg

- Schalter: `-ws2fast=100` (Zeit stark verkürzt),
  `-ws2invuln=1` (Spieler nimmt keinen Schaden),
  `-ws2bossproof=1` (Boss-HP = 600 statt Ziel-HP),
  `-ws2full=1`, `-ws2auto=60`, Kurpark, Leonidas.
- Ergebnis: Sieg in Welle 20 (`RUN OUTCOME ... victory wave=20`,
  353 Kills, Level 25). Trace: `Build/bossround2/funcproof/trace.log`.
- Welle 5 (`bergbahn`): Uhr zeigte `bossPhase=1`, dann `=2`,
  dann `=3`. Phasen 1 bis 3 belegt.
- `BOSS REWARD wave=5` genau 1-mal (70 Material, XP 50).
- Danach Shop-Käufe und Welle 6 belegt (`WAVE CLOCK ... wave=6`).
- Welle 10, 15, 20: je `BOSS REWARD` genau 1-mal,
  je Phasen 1 bis 3 in der Uhr sichtbar.
- `WAVE SPAWN WARNING`: 0-mal im Trace.
- Der Shop-Beleg im Proof-Modus kommt aus `SHOP pick`-Zeilen.
  Die Zeile `SHOP intermission` wird im Proof-Modus nicht
  geschrieben. Das ist eine Lücke im Beleg, kein Fehler im Spiel.

### Echte verwundbare Läufe, volle Lebenspunkte, normales Tempo

- Schalter: `-ws2campaignproof`, `-ws2campaignproofmove`,
  `-ws2campaignproofevade`, `-ws2full=1`, `-ws2shoptestsolo=1`.
  Kein `-ws2invuln`, kein `-ws2fast`, kein `-ws2bossproof`.
  Die Hilfe bewegt den Spieler und kauft im Shop.
  Das ist eine Spielhilfe, kein menschlicher Spieler.
- Lauf mit Kiosk-Manni: Niederlage in Welle 2 nach 46,9 s,
  70 Kills. Trace: `Build/bossround2/realrun2/trace.log`.
- Lauf mit Leonidas: Niederlage in Welle 5 nach 148,6 s,
  269 Kills. Welle 5 begann bei 153,41 von 176 HP.
  Die Bosswelle dauerte 21,1 s bis zur Niederlage.
  Trace: `Build/bossround2/realrun3leonidas/trace.log`.
- Kein echter Boss-Sieg. Keine Zeit-zu-Boss-Tod-Messung.
  Die Auto-Spielhilfe ist kein Beweis für menschliches Spiel.

### Koop

- Zwei Versuche ohne Netzwerk-Schalter liefen als zwei
  Einzelspiele. Sie sind kein Koop-Beleg.
  Spuren: `Build/bossround2/coopboss/`,
  `Build/bossround2/coopbossnet/`.
- Der vorhandene LAN-Test mit `-ws2netverify=1` lief getrennt
  und bestand: `LAN SESSION PASS`, beide Seiten 2 Spieler,
  Welle 2 erreicht. Ausgabe: `Build/bossround2/mp-netverify-output.txt`.
  Er hat keine Bosswelle. Er beweist keine Boss-Synchronisation.
- Boss-Synchronisation im Koop ist weiter offen.

### Stat-Test

- `WS2.Progression.OfferableStats`: `Result={Success}`.
- Log: `Build/bossround2/offerablestats.log`.
- Der alte Runner meldete `NO RESULT`. Das direkte Log ist der Beleg.

### Offen nach Runde 2

- Echter verwundbarer Boss-Sieg mit menschlichem Spiel fehlt.
- Koop mit Bosswelle fehlt.
- Android und Leistung: nicht getestet.

### Nachtrag: Koop-Ursache und Boss-Uhr in Welle 11 bis 19

- Koop-Versuch 2 (`coopbossnet`): Der Host meldete seine
  Listenadresse um 00:37:34. Die Zeit bis zum Partner endete
  um 00:39:34. Der Client meldete sich erst um 00:39:38.
  Der Host beurteilte mit `players=1`.
- Das Skript wartet auf die Launcher-Prozessnummer. Das Spiel
  bindet den Port aber unter der Nummer des Shipping-Kindes.
  Darum meldete das Skript `LISTENING=False`, obwohl der Host
  schon bereit war. Das Skript wartete 120 Sekunden und
  startete den Client zu spät.
- Neuer Versuch (`Build/coopretry1/`): Gleiche Schalter,
  längeres Warten (300 s). Der Client trat um 00:51:16 bei
  (`players=2` auf dem Host). Der Client zeigte in Welle 5
  `bossPhase=1/2/3` und `BOSS REWARD wave=5` (Spieler Manni).
  Die Belohnung wird je Spieler gezählt, nicht nur einmal
  im Spiel. Das ist ein Koop-Boss-Beleg nur im Proof-Modus
  (`-ws2bossproof=1`, kleine Boss-HP; `-ws2invuln=1`).
- Boss-Uhr in Welle 11, 13, 14, 16 bis 19: Die Uhr folgt
  jeder lebenden Boss- oder Elite-Figur (`GetBossInfo`
  prüft zuerst Bosse, dann Elite-Figuren). Normale Gegner
  mit der Kennung `elite` oder `juggernaut` setzen die
  Elite-Marke. Spawn-Liste und Spielhilfe erzeugen solche
  Figuren auch ohne Bosswelle. Kein zweiter benannter Boss
  in diesen Wellen: Es gibt nur vier `BOSS REWARD`-Zeilen
  (Welle 5, 10, 15, 20). `AUDIO TRIGGER sfx=boss` folgt
  derselben Boss-oder-Elite-Figur. Kein Restzustand belegt.
- Diese Wellen teilen den Namen `boss` in der Uhr mit den
  echten Bosswellen. Die Uhr unterscheidet die beiden Fälle
  nicht. Das ist eine Anzeige-Frage, kein zweiter Boss.

### Berichtigung zu coopretry1 und neuer Nachweis (coopretry2)

- Die Behauptung in `b02866e` ist falsch. coopretry1 war
  kein gemeinsam gespielter Bosslauf.
- Host (pid 32056): W5-Boss 00:49:31, Belohnung 00:49:52.
  Client-Beitritt erst 00:51:16. Der Host meldete zu lange
  `wave=3` bei 0 Gegnern. Der Client spielte danach allein
  eine zweite W5 mit eigener Belohnung.
- Ursache war kein Replikationsfehler. Der Host startet
  mit `-ws2requirepeer=1` vor dem Beitritt des Clients.
  Jetzt wartet der Host in diesem Proof-Modus auf Spieler 2.
  Nur mit `-ws2netverify=1` und `-ws2requirepeer=1`.
- Neuer Lauf (`Build/coopretry2/`): Beide Seiten teilen die
  Run-ID `A9F420DE44EF93002E322DA082A1E8BE`, serial 1.
  Host bindet 01:25:39. Client tritt 01:25:45 bei.
  `RUN START players=2` um 01:25:45.
  Client `NETVERIFY CLIENT BEGIN players=2 wave=1`.
  Beide Seiten zeigen W5 zur selben Zeit (01:26:05),
  gleiche Kills/Levels/Materialien.
  Host: `BOSS REWARD wave=5 ... before=20 after=90 run=... serial=1`.
  Client: keine zweite `BOSS REWARD` Zeile.
  Materials 20 -> 140 auf beiden Seiten (70 Bossbonus
  plus Shop in W6).
- Das ist ein Koop-Bossbeleg nur im Proof-Modus
  (`-ws2bossproof=1`, kleine Boss-HP; `-ws2invuln=1`).
  Keine Balance-Aussage.
- Skript-Fehler behoben: `run_coop_boss_net.ps1` prüft jetzt
  die Host-Spur (`LAN HOST bind=`) und den UDP-Port ohne
  Launcher-PID. UDP gehört zum Shipping-Kindprozess.
  Ergebnis: `LISTENING=True HOST_TRACE_READY=True`.
- Elite und Boss sind getrennt: `bBossAlive` gilt nur für
  benannte Bosse. `bEliteAlive` gilt für Elite/Juggernaut.
  Die Uhr zeigt `mode=boss` nur mit echtem Boss.
  Anzeige: `BOSS · Name · PHASE n` und `ELITE · Name`.
  `sfx=boss` feuert nur bei echtem Boss.
  Kamera-Ziel bleibt für beide.
- Tests: Editor `Result: Succeeded`, Shipping gut, Cook gut.
  `WS2.HUD.WaveClock.Modes`: Success (Build/coopretry2/waveclock.log).
  Acht Dateien geändert, kein Tag, kein Upload.

## Schritt 1: Echte Bosskämpfe ohne Testhilfen (2026-12-14)

Auftrag: Echte Bosskämpfe ohne `-ws2fast`, ohne `-ws2invuln`
und ohne `-ws2bossproof` in Welle 5, 10, 15 und 20 messen.
Keine Balance-Werte geändert.

Trennung: Diese Läufe stehen getrennt von den Proof-Läufen.
Proof-Läufe mit kleiner Boss-HP oder mit Unverwundbarkeit
gelten nicht als Balance-Nachweis.

### Laufbedingungen

- Spielhilfe: `-ws2campaignproof -ws2campaignproofmove
  -ws2campaignproofevade`. Die Hilfe bewegt die Figur und
  kauft im Shop. Sie ist kein menschlicher Spieler.
- `-ws2campaignproofwaves=20`, `-ws2wavecadencetrace=1`,
  `-ws2damagetrace=1`, `-ws2shot=-1`.
- Arena: Kurpark. Figur: Bollwerk (T.Boehmer). Startwaffe:
  musiknoten Tier 0. Die Hilfe kauft im Shop und steigt auf.
- Trace meldet `invulnerable=0`. Es gibt keinen Tempo-Schalter.
- Neuer vollständiger Lauf (Hauptbeleg, mit genauen Zeiten):
  `Build/bossmeasure_20261214/full2.trace`,
  Log `Build/bossmeasure_20261214/full2.log`.
  Run-ID: `41562C1349BB31EAD344BAAE3632D614`, Spieler: 1.
  Ergebnis: `CAMPAIGN PROOF COMPLETE wave=20`
  bei Spielzeit 973,805 s, 521/521 HP.
  Letzte gemeldete Kills: 2783. Letztes Level: 66.
- Früherer vollständiger Lauf (Altbeleg, nur Grenzen):
  `Build/bossmeasure_20261214/bollwerkfull.trace`,
  Run-ID `744406BD46563FC7C697E280DD35F022`,
  996,589 s, 521/521 HP, 2767 Kills, Level 65.
  Er lief vor der Zeit-Zeilen-Änderung.
  Seine HP-, Schaden- und Belohnungswerte bleiben im Text.
  Die Zeit-Tabelle unten nutzt nur den neuen Lauf.

### Messwerte je Boss (Solo, Kurpark)

| Welle | Boss | Basis-HP | Wirksame HP | Slot-Ziel | Rüstung wirksam | Schaden-Skala | Belohnung |
|---:|---|---:|---:|---:|---:|---:|---|
| 5  | bergbahn | 2600 | 2550 | 3000 | 9,5 | 0,833 | 70 Material, 50 XP |
| 10 | sirenkollektiv | 5400 | 5525 | 6500 | 12,5 | 1,000 | 95 Material, 70 XP |
| 15 | kochbrunnen | 11000 | 15244 | 13000 | 16,0 | 1,143 | 110 Material, 85 XP |
| 20 | marktturm | 27000 | 31200 | 24000 | 21,0 | 1,118 | 200 Material, 160 XP |

- Wirksame HP, Rüstung und Skala stehen in der Log-Zeile
  `BOSS WAVE ... effHp= effArmor= damageScale= slotTarget=`.
- Die Belohnung steht im Trace als `BOSS REWARD ... material=
  before= after= xp=`. Sie wird je Boss genau einmal gezählt.
- Gemessene Materialstände vor/nach der Belohnung im neuen Lauf:
  W5 324 -> 394, W10 1246 -> 1341,
  W15 2981 -> 3091, W20 5125 -> 5325.

### Zeiten

Die Spielzeit steht in `CAMPAIGN PROOF WAVE START/END`.
Phasenwechsel und Boss-Tod stehen jetzt direkt in der Spur
als `BOSS PHASE ... time=` und `BOSS DEATH ... time=`.
Die Uhr ist dieselbe wie bei den Wellen-Zeilen.
Die Tabelle nutzt nur den neuen Lauf `full2`.
Keine Grenzen aus Shop-Zeilen mehr.

Kampfzeit = Wellenstart bis Boss-Tod. Sie enthält
Begleitgegner, nicht nur den Boss. Phase 1 beginnt mit
dem Boss-Auftritt in der Welle. Eine eigene Zeile für den
Auftritt gibt es nicht. Darum steht Phase 1 ohne Zeit.

| Welle | Wellenstart | Phase 2 | Phase 3 | Boss-Tod | Kampfzeit | Wellenende | Schaden in der Welle |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 5  | 128,077 s | 140,087 s | 148,500 s | 155,695 s | 27,618 s | 159,839 s | 184,70 |
| 10 | 390,305 s | 401,297 s | 407,124 s | 412,014 s | 21,709 s | 415,552 s | 99,22 |
| 15 | 676,634 s | 685,725 s | 688,913 s | 692,736 s | 16,102 s | 696,500 s | 74,69 |
| 20 | 956,969 s | 962,953 s | 968,437 s | 973,802 s | 16,833 s | 973,805 s | 26,06 |

- `BOSS DEATH` und `BOSS REWARD` zeigen je Boss denselben
  `time=`-Wert. Geprüft in Welle 5, 10, 15 und 20.
- HP bei den Phasenwechseln (neuer Lauf):
  W5 1581,0 / 2550,0 und 765,0 / 2550,0;
  W10 3536,0 / 5525,0 und 1657,5 / 5525,0;
  W15 9451,2 / 15243,9 und 4573,2 / 15243,9;
  W20 20592,0 / 31200,0 und 9984,0 / 31200,0.
- HP beim Wellenstart im neuen Lauf:
  W5 197/197, W10 305/305, W15 413/413, W20 515/515.
- Schaden in der Welle ist der Spieler-Schaden in dieser
  Welle laut `CAMPAIGN PROOF WAVE END ... damage=`.
  Er trennt Boss-Schaden und Gegner-Schaden nicht.
- Waffe am Ende (Shop-Stand vor Welle 20):
  musiknoten, schrottkanone, tesla, laserzirkel,
  sniper und wrench, je Tier 3.

### Nachtrag: Genaue Spielzeit für Boss-Tod und Phasenwechsel

Drei Ausgabe-Zeilen tragen `time=` mit derselben Uhr
wie `CAMPAIGN PROOF WAVE START/END`
(`GetWorld()->GetTimeSeconds()`). Keine Balance-Werte geändert.

- `BOSS PHASE id= phase= at= pattern= time= hp= maxhp=`
  in `WS2BossAttacks.cpp`. Steht jetzt auch im Trace.
- `BOSS DEATH id= phase= attacks= time=` in `WS2Crowd.cpp`,
  direkt am Boss-Tod.
- `BOSS REWARD ... serial= time=` in `WS2GameMode.cpp`.

Der neue Voll-Lauf oben nutzt diese Zeilen ab Welle 1.
Ein kurzer Prüflauf bis Welle 6 steht in
`Build/bossmeasure_20261214/timecheck.trace`
(W5 Phase 2 bei 139,039 s, Phase 3 bei 152,007 s,
Boss-Tod und Belohnung bei 161,332 s).

### Boss-Schaden je Phase

Die Trace-Zeile `BOSS DAMAGE boss= phase= scale= shot= charge=`
meldet den rechnerischen Trefferwert vor Rüstung und vor
Trefferquote. Solo, Spielerzahl 1.

- W5 bergbahn, Skala 0,833: Phase 1 Schuss 13,00;
  Phase 2 Schuss 12,50; Phase 3 Schuss 14,17. Ansturm 0,00.
- W10 sirenkollektiv, Skala 1,000: Phase 1 Schuss 13,00;
  Phase 2 Schuss 16,00; Phase 3 Schuss 18,00. Ansturm 0,00.
- W15 kochbrunnen, Skala 1,143: Phase 1 Schuss 17,14;
  Phase 2 Ansturm 32,00, Schuss 0,00;
  Phase 3 Schuss 14,40. Ansturm 0,00.
- W20 marktturm, Skala 1,118: Phase 1 Schuss 20,12;
  Phase 2 Schuss 28,16; Phase 3 Schuss 26,82. Ansturm 0,00.

### Phasen

Alle vier Bosse durchlaufen Phase 1 bis 3.
Die Log-Zeile `BOSS PHASE id= phase= at=` meldet den Wechsel.

- bergbahn: Phase 2 bei 62 % (waterjet),
  Phase 3 bei 30 % (cablewhip).
- sirenkollektiv: Phase 2 bei 64 % (crossbeams),
  Phase 3 bei 30 % (wailRings).
- kochbrunnen: Phase 2 bei 62 % (charge),
  Phase 3 bei 30 % (orbitMines).
- marktturm: Phase 2 bei 66 % (spireLasers),
  Phase 3 bei 32 % (stoneRain).

### Weitere echte Läufe an diesem Tag

- Bollwerk, zwei weitere Läufe: W5-Boss je echt besiegt.
  Belohnung je 70 Material und 50 XP. Die Läufe endeten
  vor Welle 10 ohne `CAMPAIGN PROOF END`-Zeile im Trace.
  Sie zählen nur für Welle 5.
- Petra: Niederlage in Welle 5 bei 154,919 s.
  292 Kills, Level 14, 291 Material. Kein Boss-Sieg.
  Trace: `Build/bossmeasure_20261214/petra.trace`.
- Ranger (scharfschuetze): Niederlage in Welle 2
  bei 43,875 s. 88 Kills, Level 6, 118 Material.
  Kein Boss erreicht.
- `brandmauer_afd` fällt ohne Mod-Themenstart auf
  Leonidas zurück. Der Lauf endete in Welle 2.
  Er zählt nicht als Mod-Figur-Lauf.

### Grenzen

- Die Spielhilfe kauft Waffen und Werte automatisch.
  Der volle Lauf endet mit musiknoten Tier 3 und weiteren
  Shop-Waffen auf Tier 3. Das ist kein menschliches Spiel.
- Es gibt nur einen Voll-Lauf über alle vier Bosse.
  Er läuft mit Bollwerk, der zähesten normalen Figur.
- Keine Trennung von Boss-Schaden und Gegner-Schaden
  in der Welle. Der neue Lauf meldet Boss-Tod und
  Phasenwechsel mit genauer Spielzeit.
  Der alte Lauf `bollwerkfull` bleibt nur Altbeleg.
- Keine Aussage zu Koop, Handy oder Tempo auf schwachem Gerät.
- Keine Balance-Werte wurden geändert.
