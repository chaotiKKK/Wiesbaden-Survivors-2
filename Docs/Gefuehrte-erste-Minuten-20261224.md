# Geführte erste Minuten (24. Dezember 2026)

Ein frisches Profil erlebt im ersten Lauf einen kurzen, festen Ablauf aus vier
Schritten. Jeder Schritt ist eine knappe Ein-Satz-Anweisung mit sichtbarem
Fortschritt und bestätigt sich nur durch die echte Spielhandlung. Die Balance
bleibt unverändert; Kampfwerte, Gegner und Wellen wurden nicht angefasst.

## Schritte und Texte

| Schritt | Anweisung (Desktop) | Bestätigt durch |
| --- | --- | --- |
| 1/4 | `BEWEGUNG · Bewege dich mit WASD / Pfeiltasten.` | echte Bewegung des Spieler-Pawns im Lauf (mindestens 150 Einheiten waagerecht) |
| 2/4 | `MATERIAL · Sammle Material ein, das Gegner fallen lassen.` | echte Materialaufnahme über `AWS2GameMode::CollectMaterials` |
| 3/4 | `LADEN · Nach der Welle öffnet der Händler den Laden.` | echtes Öffnen des Händlerladens (`OpenShop(false)`) |
| 4/4 | `FUSION · Kombiniere im Laden zwei Waffen zu einer Fusion.` | echte Waffenfusion über `FuseShopWeapons` |

Die Reihenfolge ist fest: Eine spätere Handlung zählt nicht, solange der
vorherige Schritt offen ist. Auf Touch-Geräten lautet Schritt 1
`BEWEGUNG · Bewege dich mit Stick / Steuerkreuz.` Die Kopfzeile zeigt
`ERSTE SCHRITTE · n/4`, dazu läuft ein Fortschrittsbalken mit dem Anteil
erledigter Schritte. Die Texte und Regeln liegen zentral in
`Source/WS2Core/Public/WS2FirstSteps.h` und `WS2FirstSteps.cpp`.

## Anzeige

- **Außerhalb des Ladens:** eigene Karte in der oberen HUD-Mitte (auch im
  Touch-Layout) mit Kopfzeile, Balken, Satz und Knopf `Überspringen`.
- **Im Laden:** kompakte Zeile im Ladenkopf mit Fortschritt, Satz und Knopf
  `Überspringen`, damit die Laden- und Fusionsschritte sichtbar bleiben.
- Nach dem letzten Schritt oder nach `Überspringen` verschwindet die Anzeige
  dauerhaft.
- Die bestehende Karte `ERSTE SCHRITTE` mit `Tipp ausblenden` und
  `Tipp anzeigen` bleibt unverändert. Solange der geführte Ablauf aktiv ist,
  wird sie nicht zusätzlich angezeigt; danach arbeitet sie wie bisher.
- Die Option `EINSTEIGER-TIPPS · AUS` und die HUD-Profile `KOMPAKT`/`MINIMAL`
  blenden den geführten Ablauf aus, ohne seinen Fortschritt zu verändern.
  `Auf Standard zurücksetzen` stellt die Anzeige wieder her.

## Speicherung und Eignung

Das Profil (`UWS2SaveGame`) speichert `FirstStepsMask` (erledigte Schritte),
`bFirstStepsDone` (abgeschlossen oder übersprungen) und `FirstStepsVersion`.
Jeder erledigte Schritt, der Abschluss und das Überspringen schreiben den
Spielstand sofort. Export und Import (`ws2-profile-1`) tragen die drei Felder
mit; alte Exporte starten ohne Fortschritt.

- Ein **frisches Profil** (kein Lauf, keine Bestwelle) startet den Ablauf.
- Ein **neu gestartetes Spiel mit demselben Profil** setzt beim offenen Schritt
  fort; erledigte Schritte werden nicht erneut gezeigt.
- **Abgeschlossen oder übersprungen** bedeutet dauerhaft: kein erneuter Ablauf.
- **Alte Profile** mit mindestens einem Lauf oder einer Bestwelle werden beim
  Laden als erfahren markiert und sehen den Ablauf nie.
- Der Ablauf gilt nur für den lokalen Spieler des Hosts bzw. Einzelspielers;
  reine Gäste über LAN/Relay sehen ihn nicht. Proof-Läufe (`bProofMode`) sind
  ausgenommen, damit bestehende Proof-Ausgaben und Screenshots unverändert
  bleiben.

## Tests und Build

- `WS2.UI.FirstSteps.Model`: Schrittfolge, Reihenfolge, Texte, Fortschritt,
  Eignung, Altprofil-Umstellung, Export/Import.
- `WS2.UI.FirstSteps.Hud`: Karte und Ladenzeile, kein doppelter Tipp, Ablauf
  nach dem letzten Schritt, `Überspringen` gebunden, Optionen und HUD-Profile,
  Touch-Layout.
- `WS2.UI.FirstSteps.Runtime`: echter `AWS2GameMode` mit echtem Profile-Objekt:
  falsche Reihenfolge zählt nicht, echte Bewegung (kleine Bewegung zählt nicht),
  echte Materialaufnahme, Neustart mit übertragenem Profil setzt fort, echter
  Laden, echte Fusion, Abschluss beendet dauerhaft, Überspringen dauerhaft.
- Editor-Build `Result: Succeeded`; Automation `WS2` **219/219 Success**, 0
  Fehlschläge; Python **441 Tests OK** (`skipped=2`); `git diff --check` sauber.
- Grenzen: Die HUD-Karte und die Ladenzeile wurden per Automation geprüft, aber
  nicht in einem gerenderten Screenshot gesichtet; ein physisches Touch-Gerät
  stand nicht zur Verfügung.
