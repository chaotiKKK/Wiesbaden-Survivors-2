# Gegner-Schieben behoben, Auto-Zielsuche und Shop-Rerolls – 1.1.35 (Windows und Android)

Stand 17. Dezember 2026. 1.1.35 ist ein Hotfix auf dem veröffentlichten 1.1.34
und bündelt den Gegner-Schiebe-Fix, die gemeinsame Auto-Zielsuche und die
gestaffelten Shop-Reroll-Preise.

## Änderungen

- **Gegner schieben behoben.** `AWS2Crowd::UpdateEnemies` nutzt keine
  Kessel-Steuerung mehr; `ApplyKesselGaps` und `ConstrainToPlayer` sind
  entfernt. `ClampEnemyStepAgainstPlayer` stoppt Gegner am Kontakt mit der
  Spielfigur, ohne sie wegzuschieben. `ResolvePlayerAgainstEnemies` bremst die
  Spielfigur weiterhin an lebenden Gegnern und lässt sie abgleiten. Die
  Ring-Regression in `WS2.Movement.EnemyBlock` stellt sechs Gegner mit
  Geschwindigkeit 0 im Abstand 200 px um den Spieler, führt 20 Ticks aus und
  prüft maximale Gegnerbewegung und Seitwärtsversatz ≤ 0,01 px sowie den
  Spielerstopp am Kontakt.
- **Auto-Zielsuche.** Neue gemeinsame Regeln in `WS2AutoAim.h`:
  Zielwert = Distanz minus Prioritätsbonus (Boss 120 px, Elite 80 px, unter
  25 % Leben 40 px, aktuelles Ziel 60 px). Ein Wechsel erfolgt nur bei
  mindestens 15 % besserem Wert und 0,15 s Mindestabstand; ungültige Ziele
  (tot, außer Reichweite, keine Sichtlinie) werden sofort ersetzt. Ein
  Salvenlock von 0,20 s hält Dart-Ziele bis zum Wurfende. 
  `AWS2Crowd::FindAutoAimTarget` prüft die Sichtlinie mit Projektil-Freiraum;
  `FireFromInput` und `FireProofOnce` geben ohne gültiges Ziel keinen Schuss ab.
  Spielerblick und Waffen nutzen dieselbe Auswahl; Pierce-Ziele erhalten
  35 px Bonus je durchschossenem Gegner.
- **Shop-Rerolls.** `FWS2RunState::ShopRerollCost` kostet `5 + 2 × Welle` und
  steigt pro Reroll im selben Shop um 50 %, gedeckelt auf 500 Material; der
  Skalierungswert wird vor der Ganzzahl-Rundung geklemmt. `ShopRerolls` wird
  pro Spieler und Shop geführt, im LAN-HUD übertragen und bei jedem neuen Shop
  zurückgesetzt. Der HUD-Preis steht vor dem Klick fest; Gast und Host rechnen
  getrennt ab; eine volle Reservierung blockiert den Reroll ohne Abbuchung.
- **Erhalten aus 1.1.34.** Titelbildschirm mit Wiesbadener Skyline,
  einheitliches UI-Design, Jasmin und Henry, Buttonmapping, Touch-Layout,
  dunkle Projektil-Konturen und später Horden-Schub ab Welle 16.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/release_all_1.1.35_local.log`).
- Automationstests: **120 von 120 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.35.log`, Zeilen 2408 und 5197). Unter anderem
  `WS2.Movement.EnemyBlock` mit der Ring-Regression (Zeile 3420),
  `WS2.Combat.AutoAim` (3210), `WS2.Combat.Melee.RangeAndImpact` (2933),
  `WS2.Combat.Boss.ArenaStates` (2679) und
  `WS2.Network.Intermission.IndividualRewardsAndShop` (3774).
- Windows Shipping, Editor und BuildCookRun: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`,
  `BUILD SUCCESSFUL` (`Build/release_all_1.1.35_local.log`), Ausgabe
  `Dist/Release-1.1.35/Windows/WiesbadenSurvivors2.exe`.
- Android ARM64 Shipping: `Android package verified`
  (`D:/WS2-Android-1.1.35/WiesbadenSurvivors2-Android-arm64.apk`, Version
  1.1.35, Versionscode 52, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36).
- Update-Simulation 1.1.34 → 1.1.35: bestanden, Download, SHA-256 und
  Installation geprüft (`RELEASE_ALL_LOCAL_OK`, noch nicht veröffentlicht).

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.35.zip` | 454.761.237 | `D3A6449FBEE89AAFBA56D5E9E3FBB969CB75EF04BE9741C69982A6F6C4922AC0` |
| `WiesbadenSurvivors2-1.1.35-debug-symbols.zip` | 75.483.947 | `66AD426B93DFED7821A7D64CE5812368EA107249A5F13D958FE87A0589EDBE1E` |
| `WiesbadenSurvivors2-1.1.35-engine-extras.zip` | 21.828.121 | `FDB9B98779749C649E4072CA673DFBDA84DC1FA32D12BD5D2EB58519BA991C1E` |
| `WiesbadenSurvivors2-1.1.35.sha256` | 319 | `A9E6900BC6105CD4057699F9FF1925E4A6B3B6953434AA3B0636D8EE602869A1` |
| `WiesbadenSurvivors2-1.1.35-Android-arm64.apk` | 297.852.871 | `44B500EC609FBEAD817EB748FBDE634EB1936BD3AD3390DB92BAE804E438F89` |

Android: Versionscode 52, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.35-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.35-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.35 published and verified (7 assets)`
  (`Build/release_all_1.1.35_publish.log`, Exit 0).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.35
- Sieben Assets über die API geprüft: Größe und SHA-256 stimmen mit den lokalen
  Dateien überein (Windows, Android, Debug-Symbole, Engine-Extras, Prüfsummen).

## Bekannte Grenzen

- **Kein Android-Gerätetest für 1.1.35.** Die Änderungen wurden im
  Windows-Editor und über Automationstests geprüft, nicht auf einem Handy.
- Die Gegner-Kollision und die Zielsuche sind über Automationstests und
  Quelltext belegt, nicht über einen neuen menschlichen Spieltest. Fliegende
  Gegner und laufende Boss-Angriffe blockieren die Spielfigur weiterhin nicht.
- Im LAN gleitet die lokale Vorhersage an den zuletzt replizierten
  Gegner-Positionen entlang; der Server bleibt maßgeblich.
- Der GitHub-Workflow `windows-release.yml` bleibt auf dem selbst gehosteten
  `unreal-5.8`-Runner stehen und wurde nicht ausgeführt; gebaut und
  veröffentlicht wurde lokal mit UE 5.9 über `Tools/release_all.py`.
