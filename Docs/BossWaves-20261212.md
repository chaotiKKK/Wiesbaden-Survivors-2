# Bosswellen 5/10/15/20 — Stand 2026-12-12

Baum: `D:/WS2-BossWaves-20261212`, Zweig `ws2/boss-waves-20261212`, Basis
`bf4e5d3` (Release-Kandidat 1.1.22, unverändert sauber).
Kein Tag, kein Upload. Kandidatenbaum `D:/WS2-ReleaseCandidate-20261212`
wurde nicht angefasst.

## Inhalt

- Kampagne (20 Wellen): Bosse genau in Wellen 5, 10, 15 und 20,
  Finale in Welle 20. Andere Wellen bleiben regulär.
- Kurze Proof-Läufe ohne Kampagnenlänge behalten das alte Muster
  „letzte Welle(n)“.
- Arenaeigene Bosse zuerst, danach Rotation aus allen acht
  dreiphasigen Bossen. Kurpark hat keinen eigenen Boss und bekommt
  den Fallback aus der globalen Rotation.
- HP-Skalierung je Bosswelle: 0,62 (W5), 1,0 (W10), 1,55 (W15), 2,25 (W20).
  Schaden: 0,70 / 1,0 / 1,25 / 1,55. Rüstung: -3 / 0 / +4 / +8.
  Party-Rampe bleibt separat bestehen.
- Begleitspawn begrenzt: 24 Picks (W5), 36 (W10), 48 (W15), 64 (W20),
  plus 10 je weiterem Spieler (max. 4). Bosswellen enden weiter erst
  mit dem Bosstod; die Begleitung läuft über die normale Spawn-Queue.
- Bodenwarnungen kommen nur noch aus Bossattacken: Begleit-Boden auf
  Bosswellen bekommt keinen Spawn-Warnkreis mehr. Reguläre Wellen
  behalten ihre Spawn-Warnungen.
- Koop: Boss-Spawn läuft nur auf der Autorität. Belohnung wird je
  Welle und Boss einmal vergeben (`BossRewardSeen`); im Koop bleibt
  die vorhandene Pro-Spieler-Materiallogik aktiv. Shop-Öffnung je
  Welle einmal (`bShopOpenedForWave`), Sieg/Boss-Wave-Clear genau
  einmal (`BossWaveClearedSeen` plus vorhandene Guards).

## Geprüft

- Editor-Build: `Result: Succeeded` (`Build/boss_editor2.log`), nach
  der Warnungsänderung erneut gebaut und erneut erfolgreich.
- Automation (einzeln, Ergebnis im Log `Saved/Logs/WiesbadenSurvivors2.log`,
  `Result={Success}`):
  - `WS2.Combat.WaveEntry.RimBeats` — neue Slot-, Skalierungs-,
    Begleit- und Nicht-Bosswellen-Erwartungen.
  - `WS2.HUD.WaveClock.Modes`
  - `WS2.Combat.Boss.PartyDamage`
  - `WS2.Navigation.BossClearance.BodyRadius`
  - `WS2.Combat.WaveReport.Capture` (Kampfbericht aus dem Kandidaten
    bleibt unverändert)
- Crowd-Fix geprüft: `SpawnBoss` setzt wieder `bAlive = true` und
  `Phase = 0`; `SpawnEnemy` behält seine eigene Rüstung ohne Bonus.

## Nicht geprüft / offen

- Kein completes Durchspiel der Wellen 1–20 im gepackten Build.
  Kurzkampagnen-, deaktivierte-Bosse- (`-ws2noboss=1`) und
  Phasen-/Finale-Durchläufe sind nur über die Cadence-Tests abgedeckt,
  nicht als echte Laufzeiten bewiesen.
- Keine Balance-Messung am Gerät: die Skalen sind rationale
  Startwerte (Anker W10 = 1,0), keine gemessenen Zeit-zu-Kill-Werte.
- Koop/LAN im Boss-Baum nicht erneut gefahren. Der LAN-Beweis stammt
  aus dem Kandidatenbaum (gilt für Basis `bf4e5d3`).
- Windows-Paket für den Boss-Baum: nicht gebaut (Version bleibt
  Kandidatenstand 1.1.22; kein neues Paket ohne Freigabe).
- Android: kein Gerät/`adb` verfügbar — keine Sicht-, Install- oder
  Update-Tests möglich. APK aus dem Kandidaten bleibt unbeeinflusst.
- Performance auf Android-Hardware nicht gemessen; nur die
  Begrenzung der Picks ist codeseitig abgesichert.
