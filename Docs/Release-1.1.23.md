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
| `WiesbadenSurvivors2-1.1.23-Android-arm64.apk` | 270.966.775 | `226E6C56221AEE6BF4EEC2EB82A236140A8AD4D0D1BDDEC558BDA1132546546F` |

- Paketname `de.wiesbadensurvivors.ws2`, Versionscode 40,
  minSdk 26, targetSdk 36.
- Windows: `WiesbadenSurvivors2-1.1.23.zip`,
  SHA-256 `1E26222E5464F164C5BD7D0F2798B6B6772F2BFA8B879F1178F7C33886CAA9A9`.
- Tests: Editor, Shipping und Cook gut.
  `WS2.HUD.WaveClock.Modes` Success, mit Elite-Fall.
  Windows-Paketprüfung PASS. Android `BUILD SUCCESSFUL`,
  Signatur v2 geprüft im Paketbeleg.
- Proofhilfen sind kein Balancetest: Bossproof nutzt kleine
  Boss-HP, Unverwundbarkeit und schnelles Tempo.
- Bekannte Grenzen: kein Android-Gerätetest in diesem Schritt,
  kein Update-Test auf Hardware, kein Zweigeräte-LAN.
  Koop-Beleg ist ein Modus mit zwei Prozessen auf einem PC.
- Kein Tag, kein Upload in diesem Schritt.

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
