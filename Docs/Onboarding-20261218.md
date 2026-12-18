# Einstieg und Wiedereinstieg (18. Dezember 2026)

Neue Spieler bekommen in Welle 1 kurze feste Hinweise zu Bewegung, Laden,
Schutzbereich und Zweitwaffe. Das Ergebnisbild („Runde verloren“ und „Arena
geschafft“) zeigt jetzt konkretes Ziel, Fortschritt und die beste Waffe der
Runde.

## Erste Hinweise in Welle 1

- `WS2HudStyle::OnboardingHint` (`WS2Hud.h/.cpp`) erzeugt eine kompakte Karte
  `ERSTE SCHRITTE` mit vier Zeilen:
  - `BEWEGUNG · <Tastenbelegung>` (Desktop z. B. `WASD / Pfeiltasten`, Touch
    nutzt den übergebenen Stick-Hinweis),
  - `LADEN · Zwischen den Wellen öffnet der Händler`,
  - `SCHUTZBEREICH · Zwischen den Wellen bist du sicher` (die Pause zwischen
    Wellen ist laut `AWS2GameMode::UpdateState` für alle Spieler sicher, bis die
    nächste Welle startet),
  - `ZWEITWAFFE · Im Laden kaufen; sie kämpft automatisch mit` bzw.
    `ZWEITWAFFE · aktiv: <Name>`, sobald eine Zweitwaffe ausgerüstet ist.
- Die Karte wird im oberen mittleren Stapel nur in Welle 1 angezeigt und
  ausgeblendet, sobald der Laden offen ist oder ein Ergebnis vorliegt.
  Seit 1.1.45 hat sie den Knopf **„Tipp ausblenden“**: Ein Klick blendet sie
  sofort aus und speichert `WS2.Interface/OnboardingHidden`; die Option
  `EINSTEIGER-TIPPS · AN/AUS` schaltet sie wieder ein oder aus, und
  „Auf Standard zurücksetzen“ löscht die Entscheidung. Vor 1.1.45 war die
  Karte nicht dauerhaft gespeichert und erschien in jeder neuen Runde erneut.
- `WS2HudStyle::FirstShopHint`: Im ersten Laden (`Welle 1`, kein Stufenaufstieg,
  noch keine Zweitwaffe) steht über den Angeboten:
  `ERSTER LADEN · Kauf eine Zweitwaffe oder ein Angebot. Mit Fertig geht es weiter.`
  Nach dem Kauf einer Zweitwaffe verschwindet der Hinweis.

## Ergebnisbild: Ziel und beste Waffe

- `AWS2Crowd` führt jetzt zusätzlich zu den Wellenwerten eine laufweite
  Schadenssumme pro Waffe (`RunWeaponDamageByWeaponId`), die beim Wellenwechsel
  nicht zurückgesetzt wird, sondern nur beim Rundenstart
  (`ResetForRun`). `GetRunBestWeapon` liefert die Waffe mit dem höchsten
  bestätigten Schaden (bei Gleichstand alphabetisch nach ID) samt Anzeigename.
- `AWS2GameMode::UpdateNetState` schreibt die beste Waffe pro Spieler in die
  neuen replizierten Felder `FWS2CoopPlayer::RunBestWeaponName` und
  `RunBestWeaponDamage`; `AWS2GameState::BuildHudState` übernimmt sie zusammen
  mit Profil-Fortschritt (`ProfileLevel`, `BestWave`), nächster Arena
  (`NextArenaName`, `NextArenaLevel`) und Brandmauer-Kennung in `FWS2RunState`.
- Das Ergebnisbild zeigt unter den drei Kennzahlen zwei neue Zeilen:
  - `Ziel · Nächste Arena: <Name> ab Level <n> · Profil-Level <p> · Bestwelle <b>`
    (bzw. `Ziel · Alle Arenen freigeschaltet …` oder `Ziel · Brandmauer-Arena …`),
  - `Beste Waffe: <Name> · <Schaden> Schaden`; ohne erfassten Schaden
    `Beste Waffe: noch kein Schaden erfasst (<aktuelle Waffe>)`.
- Reine Formatierung in `WS2HudStyle::DefeatGoalSummary` und
  `WS2HudStyle::BestWeaponSummary`, damit Tests und HUD denselben Text nutzen.

## Tests und Belege

- Editor-Build: `RELEASE_BUILD_OK` (`Build/release_editor_onboarding.log`).
- Headless-Automation (`UnrealEditor-Cmd.exe -NullRHI`, `Automation RunTests
  WS2.`): 135/135 `Success`, 0 `Fail`. Neu:
  - `WS2.UI.Onboarding.Hints`: prüft Titel, Bewegung, Laden, Schutzbereich und
    Zweitwaffe auf Desktop/Mobil sowie den Text des ersten Ladens.
  - `WS2.UI.Result.Summary`: prüft Ziel mit nächster Arena und Level,
    Freischaltung, Brandmauer-Fall, beste Waffe mit Schaden sowie die
    Fallback-Texte ohne Schaden.
  - `WS2.Combat.WaveReport.Capture` erweitert: die laufweite beste Waffe bleibt
    nach dem Wellenwechsel erhalten und nennt die richtige Waffe samt Namen.
- Python: 208 Tests OK (`Build/python_onboarding.log`).
- `git diff --check` grün; `python Tools/package_windows_release.py
  --check-docs` → `DOC_ARTIFACTS_OK`.
- Belege: `Docs/evidence/onboarding-20261218/`.
- Gerenderte Sichtprüfung (Editor-Build, WARP, 1280×720):
  `Docs/evidence/visual-checks-20261218/hud/hud_wave1_desktop.png` zeigt in
  Welle 1 die Karte `ERSTE SCHRITTE` (BEWEGUNG · W A S D, LADEN,
  SCHUTZBEREICH, ZWEITWAFFE) vollständig unter den oberen HUD-Karten ohne
  Überlappung. Der erste Laden-Hinweis `ERSTER LADEN · Kauf eine Zweitwaffe
  oder ein Angebot. Mit Fertig geht es weiter.` ist in
  `Docs/evidence/hero_weapons-20261218/hud_shots/david_shop.png` sichtbar.
  Ergebnisbilder (`outcome/defeat_result.png`, `victory_result.png`,
  `defeat_result_touch.png`, `victory_result_touch.png`) zeigen Ziel- und
  Beste-Waffe-Zeile inkl. langer Texte ohne Überlappung mit den Knöpfen; Logs
  `RUN OUTCOME SHOT` und `RUN OUTCOME PROOF RESULT mode=solo|victory_quick
  result=PASS`. Die Sichtprüfung fand zuvor überlappende Umbruchzeilen im
  Ergebnisbild und behob sie in `WS2Hud.cpp` (feste Breite 680 px plus
  `WrapTextAt(680)`).

## Offene Grenzen

- Die Sichtprüfung lief offscreen per WARP (Software-D3D12) auf dem Desktop,
  nicht auf einem Touch-Gerät; die Touch-Ergebnisbilder wurden mit
  `-ws2touchcontrols` im Editor gerendert (1280×720), nicht mit echtem Finger
  bedient. Echte Geräte-/Hardware-GPU-Prüfung bleibt offen. Der erste
  Laden-Hinweis wurde im vorhandenen WARP-Laden-Screenshot (`david_shop.png`)
  gesichtet, nicht in einem neuen Lauf mit frischem Spielstand.
- Die „beste Waffe“ zählt bestätigten Waffenschaden der ganzen Runde; bei
  Brandmauer- oder Sonderwaffen ohne Katalogeintrag wird die ID als Name
  gezeigt. Keine Änderung an Schaden, Katalog oder bestehenden Kampfberichten.
- Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete blieben
  unberührt.
