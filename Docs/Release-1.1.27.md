# FPS-Anzeige, Effektdichte, Android-Haptik und Versionshinweis – 1.1.27 (Windows und Android)

Branch `ws2/gamefeel-1.1.25-20261214`, Basis ist das veröffentlichte Release
1.1.26. Version 1.1.27, Android-Versionscode 44 (vorher 43).
Stand: 15. Dezember 2026.

## Neu in 1.1.27

- **FPS-Anzeige mit Zwei-Sekunden-Mittel.** Die Optionen zeigen oben in
  „Bild und Bewegung“ live `FPS · 58 (Ø 2 s)`, vor den ersten Bildern
  `FPS · -- (Ø 2 s)`. Die Messung läuft lokal im Spiel und wird nicht
  protokolliert oder übertragen.
- **Effektdichte wählbar.** Der Knopf `Effektdichte · VOLL/REDUZIERT/MINIMAL`
  schaltet die sichtbare Effektarbeit in `RenderWeaponEffects` herunter:
  Akzentbudget 48/24/12, weniger Fan-Partikel (1/2/1), Cover-Strahlen 3/2/1,
  Sweep-Stücke 10/6/4 und Wasser-Tropfen 5/3/2; der zweite Impact-Sprite nur
  bei VOLL, Akzent-Segmente bei MINIMAL gesperrt. Schaden, Trefferprüfung,
  Projektile und die beiden Löschwasserströme bleiben unverändert. Die Wahl
  wird in `[WS2.Presentation] EffectDensity` gespeichert; `-ws2effectdensity=`
  erzwingt einen Wert. „Alle Einstellungen zurücksetzen“ stellt VOLL her.
- **Render-Skalierung korrekt beschriftet.** UE 5.9 speichert auf einem frischen
  Profil `ResolutionQuality=0` als Projekt-Standard (`r.ScreenPercentage.Default`,
  hier 100 %). Die Anzeige las das bisher als 0 %. Jetzt liest
  `WS2VideoOptions::ResolutionScalePercent()` den Rohwert über
  `GetResolutionScaleInformationEx()` und zeigt 100 %; der erste Klick auf
  `CycleResolutionScale()` wählt 85 %.
- **Kurze Android-Haptik.** Vier Ereignisse lösen kurze Impulse aus: Schaden
  35 ms, perfektes Ausweichen 55 ms, Fähigkeit 45 ms, Stufenaufstieg 65 ms.
  Alle Ereignisse teilen mindestens 120 ms Abstand; Pause und Menü unterdrücken
  die Haptik. Der Schalter `Haptik · AN/AUS` erscheint nur auf Android, ist
  standardmäßig an und wird unter `[WS2.Presentation] Haptics` gespeichert.
  Android nutzt `Vibrator`/`VibrationEffect` mit der Berechtigung `VIBRATE`;
  auf Windows ist die Haptik ein No-op.
- **„Was ist neu“ einmalig beim Start.** Nach einem Update auf 1.1.27 öffnet
  das Titelmenü einmalig ein Fenster „Was ist neu in 1.1.27“ mit vier kurzen
  Zeilen. OK oder Escape schließt es, speichert die Version unter
  `[WS2.Update] SeenVersion` und setzt den Fokus zurück auf Einzelspieler.
  Der Text steht in einer kleinen Tabelle im Code; es gibt keine Netzabfrage.
  Der Titel-Knopf „Was ist neu“ öffnet denselben Dialog auch nach dem
  Schließen erneut (vorher zeigte er die alte Release-Notes-Seite mit
  „Version 1.1.26“); für Versionen ohne Tabelleneintrag bleibt die bisherige
  Release-Notes-Seite als Rückfall erhalten.
- **Automatische Mündungsprüfung.** `Tools/check_muzzle_proof.py` startet den
  Proof selbst oder prüft mit `--log` ein vorhandenes Log. Es prüft 45 Waffen,
  3 Kettenwaffen, 5 Fusionsrezepte, die Wasserfähigkeit, je zwei Strahlen in
  beiden Testimpulsen und in der laufenden Welle, den Waffenwechsel im Strahl
  und 60 eindeutige Aufnahmen. Ausgabe: `MUZZLE_PROOF_OK ...` mit Exit 0 oder
  `MUZZLE_PROOF_FAIL ...` mit Exit 1. `Tools/test_muzzle_proof.py` prüft
  Parser und CLI mit einem gültigen und mehreren fehlerhaften Logs. Der Parser
  verlangt bei Fernkampf-Kinds zusätzlich `flash=1` und bei `kind=stream`
  `stream=1`.
- **Mündungsfeuer und Mündungsquelle nachgezogen.** Die Railgun sendet vor dem
  Beam ein `Muzzle`-Cue und zeigt damit als Hitscan-Waffe Mündungsfeuer. Der
  Mündungssprite sitzt am Rohr statt davor: `Fx.Start + Direction *
  (-Length * 0.22 + Motion * 3.0)` statt `+Length * 0.32 + Motion * 7.0`.
  `FWS2WeaponMuzzleProof` ist auch im Shipping-Build enthalten
  (`-ws2muzzleproof=1`), wartet 2,20 s nach Start und fragt Waffen-Nahaufnahmen
  12 ms nach dem Schuss an; damit entstehen keine schwarzen Frühbilder und der
  kurze Blitz wird nicht verpasst. Der Waffenring bleibt kompakt (Radius 56 cm,
  Höhe 60 cm, Skalierung 0,72).

## Prüfungen

- Editor-Build: `Result: Succeeded` (auch nach dem Render-Skalierungs-Fix,
  `Build/editor_ui_fix.log`, und nach dem Titel-Knopf-Fix,
  `Build/editor_title_whatsnew.log`).
- Windows-Shipping-Build und BuildCookRun nach den letzten Waffenänderungen,
  dem Render-Skalierungs-Fix und dem Titel-Knopf-Fix: `PASS`,
  `BUILD SUCCESSFUL`, `RELEASE_BUILD_OK steps=3`
  (`Build/release_build_ui.log`, `Build/release_build_title_whatsnew.log`,
  `Build/package_windows_title_whatsnew.log`).
- Unreal-Automation: frühere Suite 109 Tests, alle `Success`, 0 `Fail`; neu sind
  `WS2.Options.EffectDensity` und `WS2.WhatsNew.OncePerVersion`. Beleg:
  `Saved/WS2/MuzzleProof/automation_full_1.1.27.log`. Nach den letzten
  Waffenänderungen: `WS2.Combat.Muzzle.ResolvedMovement` `Success` (inkl.
  Railgun-Muzzle-Cue; `Build/automation_muzzle_focus.log`). Nach dem
  Render-Skalierungs-Fix: `WS2.Options.ResolutionScaleCycle` (inkl.
  Frischprofil-Fall `ResolutionQuality=0` → 100 %, erster Klick 85 %) und
  `WS2.Options.ResetAllDefaults` `Success` (`Build/automation_ui_fix.log`).
  Nach dem Titel-Knopf-Fix zusätzlich `WS2.WhatsNew.OncePerVersion` (inkl.
  `TitleButtonOpensDialog`), `WS2.Options.EffectDensity`,
  `WS2.Options.ResolutionScaleCycle` und `WS2.Options.ResetAllDefaults` alle
  `Success` (`Build/automation_title_whatsnew.log`).
- Mündungs-Prüflauf am entpackten Paket, 1280×720 mit sichtbarem Fenster:
  Exit 0, 29,2 s, 60/60 Aufnahmen, 0 schwarze Bilder, Parser
  `MUZZLE_PROOF_OK weapons=45/45 chains=3/3 fused=5/5 shots=60/60
  stream_counts=3x2 live_samples=12 live_max_streams=2
  live_max_start_delta=0.712 live_max_tip_delta=0.000`. Log:
  `Build/smoke-1.1.27/visual/muzzle_proof.log`.
- Sichtprüfung aus demselben Paket mit sichtbarem Fenster: 45 Waffen-Shots
  (31 mit Mündungsfeuer, 1 Wasserstrahl, 13 ohne Mündungsfeuer by design),
  3 Kettenwaffen, 5 Fusionen, Spezialbilder mit zwei getrennten
  Löschwasserstrahlen und kompaktem Ring, 20 Live-Frames bei
  Normalgeschwindigkeit ohne Unverwundbarkeit. Zuordnung:
  `Build/smoke-1.1.27/visual/index.md`.
- Sichtprüfung der neuen Oberflächen im finalen Paket (zwei Läufe mit
  demselben frischen Profil, sichtbares 1280×720-Fenster, regulär über
  „Beenden“ geschlossen, Exit 0): „Was ist neu in 1.1.27“ erscheint beim
  ersten Start vollständig lesbar; der Titel-Knopf „Was ist neu“ öffnet den
  Dialog nach dem Schließen erneut (Escape schließt ihn wieder); der
  Effektdichte-Knopf zeigt den vollen Zyklus `VOLL` → `REDUZIERT` →
  `MINIMAL` → `VOLL` mit gespeicherten Profilwerten
  `EffectDensity=reduced/minimal/full` und `Render-Skalierung · 100 %`; beim
  zweiten Start erscheint kein automatischer Dialog, über den Titel-Knopf ist
  er weiter erreichbar. FPS-Zeile live beobachtet (`444`, `470`, `465`, `459`,
  `464 (Ø 2 s)`). Belege: `Build/smoke-1.1.27/ui/index.md`.
- Paket-Smoke-Test aus dem entpackten Windows-ZIP: Exit 0, 10,2 s, Solo bis
  Welle 2 (Kampfberichte Welle 1 und 2, LOGOUT), Manifest 24/24 OK, keine
  Fatal-Marker. Beleg: `Build/smoke-1.1.27/report.json`.
- Python-Tests: 25 Tests bestanden
  (`Tools.test_muzzle_proof` und `Tools.test_android_update_install`).
- Windows-Paket: `--verify` und `--check-docs` bestanden.
- Update-Simulation von 1.1.26 auf 1.1.27 gegen einen lokalen Feed:
  `stage`, `check`, `download`, `verify`, `paired`, `install` und `restart`
  bestanden, danach kein zweiter Download. Beleg:
  `Build/update-sim-1.1.26-to-1.1.27.json`.
- Android ARM64 Shipping (ETC2) aus demselben Stand neu gebaut und verifiziert,
  `Android package verified`, Version 1.1.27, Versionscode 44,
  Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, v2-Signatur;
  `Tools/check_android_release.py` bestanden.

## Build und Pakete

- Windows-Shipping-Build und BuildCookRun mit Unreal Engine 5.9 aus diesem
  Stand, Staging `Dist/Release-1.1.27`.
- Windows-Paket: 24 Payload-Dateien, `WiesbadenSurvivors2-1.1.27.zip`,
  zusätzlich Debug-Symbole und Engine-Extras.
- Android-APK: `Dist/Android-1.1.27/WiesbadenSurvivors2-Android-arm64.apk`,
  versioniert als `Dist/WiesbadenSurvivors2-1.1.27-Android-arm64.apk` mit
  `.sha256`-Sidecar.

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.27.zip` | 449.582.278 | `7D3524041780BD5A9AB32DA20A970D0D3EE71A51DC215B2C2DE0749768D476CE` |
| `WiesbadenSurvivors2-1.1.27-debug-symbols.zip` | 74.538.347 | `651D19D9ECE3563C673DAB2731ED055500252E2A837A690735FE0D72F4D207A2` |
| `WiesbadenSurvivors2-1.1.27-engine-extras.zip` | 21.828.121 | `45D2E8CA77E0DF1FA21ED47EB08FD73B687509C7448019C65573B9238DE99DA4` |
| `WiesbadenSurvivors2-1.1.27-Android-arm64.apk` | 292.552.075 | `2A70C0DCB1AA98A628650D7CB8DE032FBA8D3F2FB943FA077BCFE242F0E4111B` |

## Veröffentlicht

Version 1.1.27 ist seit 15. Dezember 2026, 11:49, öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.27

Tag `v1.1.27` zeigt auf `b34d4ef` im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein. Das Release steht auf GitHub unter
„Latest“.

## Nicht geprüft und Grenzen

- Die Haptik ist auf keinem Android-Gerät getestet. Der Schalter und die
  Mindestabstände sind durch Automationstests abgedeckt; die tatsächliche
  Vibration und die Berechtigungsabfrage auf einem Gerät stehen aus.
- Kein Installationstest der APK auf einem Gerät, kein Android-LAN-Test, kein
  Test mit zwei echten Rechnern.
- Die Sichtprüfung der Oberflächen ist auf Windows und 1280×720 beschränkt;
  Android-Darstellung und Haptik wurden nicht auf einem Gerät gesichtet.
  Beide UI-Läufe wurden regulär über „Beenden“ geschlossen; ein gewaltsames
  Beenden wurde nicht als Persistenznachweis geprüft.
- Der normale Live-Lauf ohne `-ws2fast`/`-ws2invuln` zeigt den Start-Schlauch
  in Welle 1. Die Zwei-Schlauch-Bilder stammen aus dem Proof-Lauf mit
  sichtbarem Fenster (Wellen pausiert, Held unverwundbar) und aus dessen
  laufender Live-Phase.
- Keine Leistungsmessung der Effektdichte auf Zielgeräten.
