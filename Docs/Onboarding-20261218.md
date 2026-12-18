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
  ausgeblendet, sobald der Laden offen ist oder ein Ergebnis vorliegt. Sie ist
  nicht dauerhaft gespeichert und erscheint in jeder neuen Runde erneut.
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

## Offene Grenzen

- Keine gerenderte Sichtprüfung der neuen Hinweiskarte, des ersten Laden-Hinweises
  und der zwei neuen Ergebniszeilen in diesem Lauf (kein Screenshot, kein echter
  Durchlauf mit neuem Spielstand). Die Automation prüft Texte und die
  laufweite Waffenauswahl, aber keine Pixel/Bildschirmgrößen. Beim nächsten
  sichtbaren Lauf auf Desktop und Touch prüfen: Karte in Welle 1 ohne Überlappung
  mit den oberen HUD-Karten, erster Laden-Hinweis, Ergebnisbild bei Niederlage
  und Sieg mit langen Arena-/Waffennamen.
- Die „beste Waffe“ zählt bestätigten Waffenschaden der ganzen Runde; bei
  Brandmauer- oder Sonderwaffen ohne Katalogeintrag wird die ID als Name
  gezeigt. Keine Änderung an Schaden, Katalog oder bestehenden Kampfberichten.
- Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete blieben
  unberührt.
