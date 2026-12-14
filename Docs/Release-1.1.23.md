# Family-&-Friends-Beta 1.1.23 (Windows und Android)

- Kandidat aus Commit `12b1461` (Bosswellen), zusammengeführt
  mit dem 1.1.22-Proof-Fix (`daf32be`). Version 1.1.23,
  Android Versionscode 40. Vorgänger auf dem Gerät:
  1.1.22 / Code 39.
- Neu: Bosswellen 5, 10, 15 und 20 mit Phasen und je einer
  Belohnung. Boss und Elite sind getrennt in Uhr, Ton,
  Anzeige und Kamera.
- Koop: Im Proof-Modus wartet der Host auf Spieler 2.
  Nachweis coopretry2 mit gemeinsamer Run-ID.

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.23-Android-arm64.apk` | 270.967.523 | `CCE139FA248B15455BB03B695C80359C499129B77D081158C9C93706D078225E` |

- Paketname `de.wiesbadensurvivors.ws2`, Versionscode 40,
  minSdk 26, targetSdk 36.
- Windows: `WiesbadenSurvivors2-1.1.23.zip`,
  SHA-256 `257C93D12E7DC2497B27044D991643F80FE8C3F5285EDA9B14FC72177CC1F065`.
- Tests: Editor, Shipping und Cook gut.
  `WS2.HUD.WaveClock.Modes` Success, mit Elite-Fall.
  Windows-Paketprüfung PASS. Android `BUILD SUCCESSFUL`,
  Signatur v2 geprüft im Paketbeleg.
- Proofhilfen sind kein Balancetest: Bossproof nutzt kleine
  Boss-HP, Unverwundbarkeit und schnelles Tempo.
- Bekannte Grenzen: kein Android-Gerätetest in diesem Schritt,
  kein Update-Test auf Hardware, kein Zweigeräte-LAN.
  Koop-Beleg ist ein Modus mit zwei Prozessen auf einem PC.
- Veröffentlicht als reguläres GitHub-Release mit Tag
  `v1.1.23`. Das Release ist Latest, kein Pre-Release
  und kein Entwurf. Siehe Abschnitt Veröffentlichung.

## Paketprüfungen 1.1.23

- Windows Solo aus dem Paket: `RESULT PASS`, 20/20 Wellen,
  Exit 0 nach 183 s. Beleg: `Build/familybeta/packaged-proof.log`
  und `packaged-proof-report.json`.
- Windows Koop aus dem Paket: Host und Client PASS,
  gemeinsamer Stand Welle 5, Endpunkt 192.168.1.100:7777.
  Beleg: `Build/familybeta/packaged-mp-merged.json`.
  Das ist Netverify bis Welle 5, kein Bossbeleg.
  Der Bosswellen-Koopbeleg bleibt coopretry2 (Proof-Modus).
- Windows-Paketprüfung: PASS (24 Dateien, manifest 33).
- Android: `ANDROID_ARTIFACT_OK` mit Version 1.1.23,
  Code 40, arm64. Signatur v2 im Paketbeleg geprüft.
- Nicht geprüft: Android auf echtem Gerät, Update
  1.1.22 nach 1.1.23 auf Hardware, zwei echte Geräte,
  Leistung auf Android. Nur als gebaut melden.
- Proofhilfen (Bossproof, Unverwundbarkeit, schnelles
  Tempo) sind kein Balancetest.

## Veröffentlichung

- Tag `v1.1.23` auf Commit `edbfd33`. Codebasis der
  Pakete ist `6547c48`. Der Tag zeigt auf die Doku.
- GitHub-Release:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.23
- Titel: Wiesbaden Survivors 2 – Family-&-Friends-Beta 1.1.23.
- Das Release ist regulär, kein Pre-Release, kein Entwurf.
  `/releases/latest` zeigt auf `v1.1.23`.
- Der feste Alias
  `WiesbadenSurvivors2-Android-arm64.apk` verweist auf
  die neue APK. Android-QR-Link liefert 1.1.23.
- Dateien nach Upload erneut herunterladen und Hash
  gegen lokal vergleichen: Windows und Android stimmen
  überein. Windows SHA-256
  `257C93D12E7DC2497B27044D991643F80FE8C3F5285EDA9B14FC72177CC1F065`.
  Android SHA-256
  `CCE139FA248B15455BB03B695C80359C499129B77D081158C9C93706D078225E`.
- Grenzen bleiben: kein Test auf echtem Handy,
  kein Update-Test auf Hardware, kein LAN mit zwei
  echten Geräten (Windows und Android), keine
  Android-Leistungsmessung, kein Boss-Balancing.
- Titel-Alpha und Waffenfusion sind nicht enthalten.

## Korrektur nach Review (Commit 506606b)

- Der Boss-Startton folgte dem falschen Merkmal. Lebte
  eine Elite, als der Boss kam, fehlte der Ton.
- Die Aufnahme für den Boss wurde jeden Takt neu
  gestellt. Sie konnte nicht auslösen.
- Beide Fehler sind behoben. Neuer Test:
  `WS2.Combat.BossEliteEdge` Success.
  `WS2.HUD.WaveClock.Modes` weiter Success.
- Windows und Android sind aus `506606b` neu gebaut.
  Neue Hashes stehen oben in der Tabelle und im Text.
  Die alten Hashes gelten nicht mehr.

## Korrektur 2 nach Review (Commit 6547c48)

- Der alte Code (Stand 12b1461) nutzte ein Merkmal für das
  erste Ziel. Ton nur für echten Boss. Foto einmalig ab
  dem ersten Ziel, Elite oder Boss.
- Die Korrektur 506606b ließ nur die Elite zu und stellte
  die Zeit jeden Takt neu. Das ist falsch.
- Jetzt: getrennte Hilfe FWS2BossEdgeTracker.
  Ton folgt nur dem Boss. Foto folgt dem ersten Ziel.
  Die Zeit von 1,4 Sekunden läuft einmal ab.
- Test WS2.Combat.BossEliteEdge deckt ab: Elite bleibt,
  Elite zu Boss, Boss zuerst, Zeitablauf.
- Windows und Android sind aus 6547c48 neu gebaut.
  Neue Hashes stehen oben. Die Koop-Prüfung lief mit
  der finalen Windows-Version: PASS, beide Seiten
  bis Welle 5, Endpunkt 192.168.1.100:7777.
