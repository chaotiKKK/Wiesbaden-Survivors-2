# Gegner-Schieben behoben, Auto-Zielsuche und Shop-Rerolls – 1.1.35 (Windows und Android)

Stand 17. Dezember 2026. 1.1.35 ist ein Hotfix auf 1.1.34.

## Was neu ist

- **Gegner schieben behoben.** Gegner werden nicht mehr durch Spielerbewegung
  verschoben oder seitlich um die Spielfigur verteilt. Die Spielfigur wird
  weiterhin an lebenden Gegnern gebremst und gleitet an ihnen entlang;
  Gegner stoppen am Kontakt, statt vom Spieler weggeschoben zu werden
  (`AWS2Crowd::ClampEnemyStepAgainstPlayer`, `AWS2Crowd::ResolvePlayerAgainstEnemies`).
  Die Regression prüft sechs stehende Gegner im Ring über 20 Ticks: maximale
  Bewegung und Seitwärtsversatz höchstens 0,01 px, Spieler stoppt am Kontakt.
- **Auto-Zielsuche.** Waffen und Blickrichtung nutzen dieselbe Zielsuche:
  Bosse werden mit +120 px, Eliten mit +80 px und Gegner unter 25 % Leben mit
  +40 px bevorzugt; das aktuelle Ziel bleibt mit 15 % Hysterese und 0,15 s
  Mindestabstand stabil. Tote, zu weit entfernte oder durch Wände verdeckte
  Ziele werden sofort ersetzt. Ohne gültige Sichtlinie fällt kein Schuss;
  Dart-Salven halten ihr Ziel bis zum Wurfende.
- **Shop-Rerolls.** Jeder Spieler hat pro Shop eigene Reroll-Kosten: Basis
  `5 + 2 × Welle`, danach +50 % je weiterem Reroll, gedeckelt bei 500
  Material. Der Preis steht im HUD vor dem Klick fest. Host und Gast rechnen
  getrennt ab; eine volle Reservierung blockiert den Reroll ohne Abbuchung.
- **Erhalten aus 1.1.34.** Titelbildschirm mit Wiesbadener Skyline,
  einheitliches UI-Design, Jasmin und Henry, Buttonmapping, Touch-Layout,
  dunkle Projektil-Konturen und später Horden-Schub ab Welle 16 bleiben
  enthalten.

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
Sidecar und in `SHA256SUMS.txt` bei. Die Veröffentlichung erfolgt mit Tag
`v1.1.35` auf GitHub; die sieben Assets werden über die API mit Größe und
SHA-256 geprüft.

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
