# Schadenszahlen und Horden-Balance – 1.1.31 (Windows und Android)

Stand 16. Dezember 2026. 1.1.31 baut auf dem veröffentlichten 1.1.30 auf und
liefert den bereinigten Quellstand: Schadenszahlen über Gegnern, die
Balance-Änderungen aus der Horden-Mission, das bereinigte Titelmenü ohne
Tanzmodus und die helleren Arena-Böden. Die veröffentlichten 1.1.30-Pakete
bleiben unverändert.

## Schadenszahlen

- **Anzeige.** Jeder echte Treffer erzeugt eine Zahl über dem getroffenen
  Gegner. Normaler Schaden ist weiß `(1, 1, 1)`, Krit-Schaden ist gelb
  `(1, 0.86, 0.16)`. Beide haben eine schwarze Kontur; Krit-Zahlen sind etwas
  größer. Die Zahl steigt kurz auf und blendet in 0,78 s aus.
- **Bündelung.** Treffer auf denselben Gegner innerhalb von 0,09 s und 48
  Welteinheiten werden addiert. Brand-Ticks (`bPeriodic`) erzeugen keine Zahl.
  Höchstens 96 Zahlen werden gleichzeitig gehalten.
- **Mehrspieler.** `AWS2Crowd::DamageEnemy` sendet auf dem Server
  `MulticastDamageNumber(WorldLocation, Amount, bCrit, Radius)` (unreliable).
  Jeder Client sammelt die Zahlen lokal; `AWS2PlayerController::GatherDamageNumbers`
  projiziert die Weltposition in den Viewport, `SWS2Hud::PaintDamageNumbers`
  zeichnet sie mit `FSlateFontInfo::OutlineSettings`.
- **Sichtbeleg.** `Build/damage_numbers_proof_20261216/shipping_damage_numbers.png`
  (1280×720) zeigt den gepackten Shipping-Build
  (`Dist/Release-1.1.31/Windows/WiesbadenSurvivors2.exe`) mit mehreren weißen
  „5“-Zahlen und einer gelben „8“, alle mit schwarzer Kontur über Gegnern.
  `Build/damage_numbers_proof_20261216/damage_numbers.png` zeigt den Zustand im
  Editor-Spiel mit Protokoll
  `DAMAGE NUMBER CAPTURE file=.../damage_numbers.png normal=1 crit=1 normalAge=0.00 critAge=0.13`
  (`Build/damage_numbers_proof_20261216/run.log`).

## Balance und Quellstand

- **Waffen.** Alle 45 Waffen in allen vier Stufen (180/180 Stufen) machen
  ×0,78 Schaden; gegenüber 1.1.28 im Schnitt rund 58 %.
- **Gegner-HP.** Gegenüber 1.1.28 etwa das 2,12- bis 2,25-Fache (im Schnitt
  ×2,16); Brut ×3,6. Elite-Wache 145, Kolosswache 140, Panzer 120 Basis-HP.
- **Gegnerschaden.** Bei 23 von 28 Typen um 1 bis 3 Punkte erhöht.
- **Horden.** Wellen-Picks 50 + 8·Welle, Boss-Begleitung 28/42/56/75,
  `MaxAliveCap` 1024. Range-Gewichte 0,1–0,3; Packs von `charger`, `ghost`,
  `leech`, `spliter` und `vampire` auf 3; Kern-Horden `runner`/`swarm`/`walker`
  auf 130/120/100. Im 20-Wellen-Check: 6.624 Spawns (vorher 5.313, +24,7 %),
  Fernkampf-Anteil 0,12 % (vorher 0,40 %), Kern-Horden +26,7 %.
- **Titel und Böden.** Tanzmodus entfernt; Meshy-Titelgrafiken (Logo, Button,
  Panel, Wolke, Sonne) und Atkinson Hyperlegible Bold; hellere Böden in allen
  sieben Schauplätzen.
- **Stabilität.** Guardian-Aura schützt auch den Boss; Android-Startfix bleibt
  enthalten. Details zur Balance stehen in
  [Combat-Balancing-2026-12-16.md](Combat-Balancing-2026-12-16.md).

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.31.zip` | 454222692 | `479917E3EEAC5FF2A1B739119A1A33B9552E1080B794A8968B22C042D6643A20` |
| `WiesbadenSurvivors2-1.1.31-debug-symbols.zip` | 75664123 | `97F5152331E92105E7BEA0741F23BF2EFEF1516EE2D7F77C807985900F777C68` |
| `WiesbadenSurvivors2-1.1.31-engine-extras.zip` | 21828121 | `6EB3D9678B2B44E072D7455E002B0EE3FB625CBFBEE68941ADE3CA0FFFC48C5C` |
| `WiesbadenSurvivors2-1.1.31.sha256` | 319 | `AECE9F0DD696E963D84C2A06EAF5FF0E4CEB7B6B0F8861B7A92F01C509C875F9` |
| `WiesbadenSurvivors2-1.1.31-Android-arm64.apk` | 297.284.911 | `B22394927078926076E85717BDD547989D6661A5E0CD810461A1E7F95FC03E09` |

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/ubt_damagenum_today.log`, sowie im
  Release-Lauf `Build/release_all_1.1.31_local.log`).
- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3`, `BUILD SUCCESSFUL`,
  `AutomationTool exiting with ExitCode=0` (`Build/release_all_1.1.31_local.log`),
  Ausgabe `Dist/Release-1.1.31/Windows/WiesbadenSurvivors2.exe`.
- Windows-Paket: `--verify` bestanden (`Build/package_verify_1.1.31.log`),
  33 Dateien im Staging-Manifest, 24 im Hauptarchiv, 3 Debug, 6 Engine-Extras;
  `WiesbadenSurvivors2-1.1.31.sha256` stimmt mit den drei Archiven überein.
- Android-Build: `Android package verified`, `BUILD SUCCESSFUL`,
  `AutomationTool exiting with ExitCode=0` (`D:/WS2-Android-1.1.31/android-build.log`),
  APK 297.284.911 Bytes, SHA-256
  `B22394927078926076E85717BDD547989D6661A5E0CD810461A1E7F95FC03E09`,
  Versionscode 48, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.
- Update-Simulation 1.1.30 → 1.1.31: bestanden, `RELEASE_ALL_LOCAL_OK local
  steps passed for v1.1.31 (not published)` (`Build/release_all_1.1.31_local.log`).
- Sichtbeleg Schadenszahlen: `shipping_damage_numbers.png` (Shipping-Build) und
  `damage_numbers.png` mit `run.log` (Editor-Spiel), siehe oben.
- Veröffentlichung: `RELEASE_ALL_OK v1.1.31 published and verified (7 assets)`
  (`Build/release_all_1.1.31_publish.log`); Release-URL
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.31 .

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, aber kein Nachweis
  echten Spielspaßes. Die Werte brauchen eine Spielrunde mit echten Spielern.
- Die Multicast-Übertragung an LAN-Clients ist kompiliert, aber nicht mit zwei
  Geräten geprüft.
- Android ist für 1.1.31 nicht auf einem Gerät geprüft.
- Kein Test über zwei echte Netze in diesem Lauf.
