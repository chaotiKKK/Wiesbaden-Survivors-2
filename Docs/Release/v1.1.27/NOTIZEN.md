# Wiesbaden Survivors 2 – Version 1.1.27

**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.27/WiesbadenSurvivors2-1.1.27-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.27/WiesbadenSurvivors2-1.1.27-Android-arm64.apk)**

Stand: 15. Dezember 2026.

## Änderungen

- **FPS-Anzeige.** In „Bild und Bewegung“ steht live `FPS · 58 (Ø 2 s)` mit
  einem Mittel über zwei Sekunden. Vor den ersten Bildern erscheint
  `FPS · -- (Ø 2 s)`.
- **Effektdichte.** `Effektdichte · VOLL/REDUZIERT/MINIMAL` verringert nur die
  sichtbare Effektarbeit (Akzente, Funken, Tropfen, Cover-Strahlen). Schaden,
  Projektile und die beiden Löschwasserströme bleiben gleich. Die Wahl wird
  gespeichert und von „Alle Einstellungen zurücksetzen“ auf VOLL gestellt.
- **Render-Skalierung.** Auf einem frischen Profil zeigt der Knopf jetzt `100 %`
  statt `0 %`; der erste Klick wählt 85 %.
- **Android-Haptik.** Schaden, perfektes Ausweichen, Fähigkeit und
  Stufenaufstieg lösen kurze Vibrationen aus (35 bis 65 ms, mindestens 120 ms
  Abstand). Pause und Menü unterdrücken sie. Der Schalter `Haptik · AN/AUS`
  ist nur auf Android sichtbar und standardmäßig an. Auf Windows passiert
  nichts.
- **„Was ist neu“ einmalig.** Nach dem Update öffnet das Titelmenü einmalig
  vier kurze Hinweise zu 1.1.27. OK oder Escape schließt das Fenster und
  speichert die Version; beim nächsten Start erscheint es nicht wieder. Der
  Titel-Knopf „Was ist neu“ öffnet denselben Dialog auch nach dem Schließen
  erneut (vorher zeigte er die alten Hinweise zu 1.1.26).
- **Automatische Mündungsprüfung.** `Tools/check_muzzle_proof.py` startet den
  Proof oder prüft ein vorhandenes Log und meldet `MUZZLE_PROOF_OK` oder
  `MUZZLE_PROOF_FAIL`.
- **Mündungsfeuer und Löschwasser.** Die Railgun zeigt jetzt Mündungsfeuer; der
  Blitz sitzt am Rohr statt davor. Im Paket-Proof liegen 45/45 Waffen, 3/3
  Kettenwaffen und 5/5 Fusionen an ihrer Mündung; zwei Löschwasserwaffen zeigen
  zwei getrennte Strahlen. Der Ring bleibt kompakt (Radius 56, Höhe 60, Größe
  0,72).

Die ausführliche Einordnung steht in
[Docs/Release-1.1.27.md](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/blob/v1.1.27/Docs/Release-1.1.27.md).

## Noch nicht enthalten

- Kein Internet-Matchmaking. Die Version nutzt weiterhin LAN.
- Android-Haptik ist gebaut, aber auf keinem Gerät getestet.
- Kein Test mit zwei echten Rechnern oder einem Android-Gerät.
- Die Oberflächen wurden im sichtbaren Windows-Fenster gesichtet: voller
  Effektdichte-Zyklus, erneutes Öffnen und Schließen von „Was ist neu“ über
  den Titel-Knopf sowie zweiter Start mit demselben Profil. Nicht geprüft:
  Android-Darstellung und Haptik auf einem Gerät.
- Keine Leistungsmessung der Effektdichte auf Zielgeräten.

## Prüfstatus

Windows und Android wurden lokal mit Unreal Engine 5.9 aus demselben Stand
gebaut.

- Editor- und Windows-Shipping-Build: `Result: Succeeded` (nach dem
  Titel-Knopf-Fix: `Build/editor_title_whatsnew.log`,
  `Build/release_build_title_whatsnew.log`). Windows BuildCookRun:
  `BUILD SUCCESSFUL` (`RELEASE_BUILD_OK steps=3`,
  `Build/package_windows_title_whatsnew.log`).
- Android ARM64 Shipping: aus demselben Stand neu gebaut, `Android package
  verified`, Version 1.1.27, Versionscode 44, Paket
  `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, v2-Signatur.
  `Tools/check_android_release.py` bestanden.
- Unreal-Automation: 109 Tests, alle `Success` (Beleg
  `Saved/WS2/MuzzleProof/automation_full_1.1.27.log`). Neu:
  `WS2.Options.EffectDensity` und `WS2.WhatsNew.OncePerVersion`. Nach den
  letzten Waffenänderungen: `WS2.Combat.Muzzle.ResolvedMovement` `Success`.
  Nach dem Render-Skalierungs-Fix: `WS2.Options.ResolutionScaleCycle` (inkl.
  Frischprofil-Fall) und `WS2.Options.ResetAllDefaults` `Success`
  (`Build/automation_ui_fix.log`). Nach dem Titel-Knopf-Fix:
  `WS2.WhatsNew.OncePerVersion` (inkl. `TitleButtonOpensDialog`),
  `WS2.Options.EffectDensity`, `WS2.Options.ResolutionScaleCycle` und
  `WS2.Options.ResetAllDefaults` alle `Success`
  (`Build/automation_title_whatsnew.log`).
- Mündungsprüfung am entpackten Paket mit sichtbarem Fenster: 60 Aufnahmen,
  60 geprüft, 0 schwarze Bilder, Exit 0. 45/45 Waffen, 3/3 Kettenwaffen, 5/5
  Fusionsrezepte, zwei Strahlen in beiden Testimpulsen und in der laufenden
  Welle, Waffenwechsel im Strahl, `live_max_start_delta=0.712`,
  `max_tip_delta=0.000`. Belege: `Build/smoke-1.1.27/visual/index.md` und
  `muzzle_proof.log`.
- Sichtprüfung: 45 Waffen-Shots, 3 Ketten, 5 Fusionen, Spezialbilder mit zwei
  getrennten Löschwasserstrahlen und kompaktem Ring, 20 Live-Frames bei
  Normalgeschwindigkeit ohne Unverwundbarkeit. Im sichtbaren Fenster, zwei
  Läufe mit demselben frischen Profil: „Was ist neu in 1.1.27“ beim ersten
  Start, erneutes Öffnen und Schließen über den Titel-Knopf, voller
  Effektdichte-Zyklus VOLL→REDUZIERT→MINIMAL→VOLL mit Profilwerten
  `reduced/minimal/full`, `Render-Skalierung · 100 %`, FPS-Zeile live;
  zweiter Start ohne automatischen Dialog, Dialog über den Titel-Knopf
  erreichbar (`Build/smoke-1.1.27/ui/index.md`).
- Paket-Smoke-Test: Solo bis Welle 2, Exit 0, Manifest 24/24 OK
  (`Build/smoke-1.1.27/report.json`).
- Python: 25 Tests bestanden (`Tools.test_muzzle_proof` und
  `Tools.test_android_update_install`).
- Windows-Paket: `--verify` und `--check-docs` bestanden.
- Update-Simulation von 1.1.26 auf 1.1.27 gegen einen lokalen Feed: `stage`,
  `check`, `download`, `verify`, `paired`, `install` und `restart` bestanden,
  danach kein zweiter Download. Beleg:
  `Build/update-sim-1.1.26-to-1.1.27.json`.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.27.zip` | 449582278 | `7D3524041780BD5A9AB32DA20A970D0D3EE71A51DC215B2C2DE0749768D476CE` |
| `WiesbadenSurvivors2-1.1.27-debug-symbols.zip` | 74538347 | `651D19D9ECE3563C673DAB2731ED055500252E2A837A690735FE0D72F4D207A2` |
| `WiesbadenSurvivors2-1.1.27-engine-extras.zip` | 21828121 | `45D2E8CA77E0DF1FA21ED47EB08FD73B687509C7448019C65573B9238DE99DA4` |
| `WiesbadenSurvivors2-1.1.27-Android-arm64.apk` | 292552075 | `2A70C0DCB1AA98A628650D7CB8DE032FBA8D3F2FB943FA077BCFE242F0E4111B` |
