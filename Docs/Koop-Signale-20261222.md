# Koop-Signale (22. Dezember 2026)

Punkt 4 der Ausbaurangfolge ist umgesetzt: Aktionen und Zustände von
Mitspielern sind klarer sichtbar und hörbar. Die Balance bleibt unverändert;
`Content/Data/bosses.json`, `Content/Data/weapons.json` und
`Content/Data/fusion_recipes.json` wurden nicht angefasst. Es gibt keine neuen
Binär-Assets.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2CoopSignals.h` und `WS2CoopSignals.cpp` enthalten die
einzige Präsentationstabelle (`Validate()` prüft Reihenfolge, eindeutige
IDs/Labels/Cue-Namen/Embleme, Akzentabstände, Puls-, Dauer- und Slotfarben):

| Art | Label | Emblem | Akzent | Puls | Dauer | Audio-Cue |
| --- | --- | --- | --- | --- | --- | --- |
| `Down` | K. O. | `DownCross` | Rot | 1,20 | 2,60 s | `coop_down` |
| `Revive` | WIEDER DA | `RevivePlus` | Grün | 0,98 | 1,60 s | `coop_revive` |
| `Ready` | BEREIT | `ReadyCheck` | Hellblau | 0,92 | 1,40 s | `coop_ready` |
| `Slap` | SCHELLE | `SlapRings` | Rose | 1,08 | 1,15 s | `coop_slap` |
| `Ability` | FÄHIGKEIT | `AbilityBurst` | Lavendel | 0,95 | 1,10 s | `coop_ability` |
| `ZugabeReady` | ZUGABE BEREIT | `ZugabeReadyCrown` | Türkis | 1,22 | 1,90 s | `coop_zugabe_ready` |
| `Zugabe` | ZUGABE | `ZugabeFlare` | helles Magenta | 1,25 | 1,65 s | `coop_zugabe` |
| `Evade` | AUSWEICHEN | `EvadeSwish` | Eisweiß | 0,88 | 1,00 s | `coop_evade` |

Dazu kommen vier feste Slotfarben (`SlotColor(0..3)`: Lavendel, Cyan, Pink,
Grün) für Partyleiste, Bodenring und Randpfeil, die gemeinsamen Texte
(`BuildHeadline`, `BuildSubline`, `BuildPartyState`, `BuildDownMarkerLabel`),
die Puls-/Banner-Hüllkurven und die Dämpfung für „Weniger Blitze“
(`ReduceFlashPulseScale = 0,35`, Banner-Deckkraft 0,72; der Cue bleibt sichtbar).
`DownReviveSeconds = 3,2` ist die einzige Quelle für Wiederbelebungszeit in
Signal, HUD und echtem Respawn-Timer. Sprachregeln: eigene Aktionen sprechen
mit „DU …“, Mitspieler-Aktionen mit dem Heldnamen (z. B. „LEONIDAS IST
AUSGESCHALTET“, „LEONIDAS: ZUGABE BEREIT“, „SYLVIA WEICHT PERFEKT AUS“).
Die HUD-Unterzeile der Fähigkeit nennt den Fähigkeitsnamen im Original
(`Löschstrahl`).

## Auslösepfade im Gameplay

`AWS2GameMode::ShowCoopSignal(Kind, Pawn, Detail, TargetSlot)` setzt die
aktiven Signalfelder, emittiert den Welt-Cue auf `AWS2Crowd` und multicastet
den lokalen Audio-Cue über `AWS2GameState::MulticastCoopSignal`. Es wird
ausschließlich aus den echten Pfaden aufgerufen:

- **Down:** `AWS2PlayerPawn::ApplyContactDamage` → `OnPlayerDown` speichert den
  Respawn-Timer mit `WS2CoopSignals::DownReviveSeconds` (3,2 s) und zeigt
  `Down` mit Heldnamen.
- **Revive:** Die Respawn-Schleife in `AWS2GameMode::Tick` ruft nach
  `ReviveAt()` `ShowCoopSignal(Revive, DownedPawn)` auf.
- **Ready:** `AWS2GameMode::SkipShop` zeigt `Ready` für den fertigen Spieler.
- **Slap:** `AWS2GameMode::TryShopSlap` ermittelt das Ziel, spielt weiter
  `ClientPlayShopSlap` beim Empfänger und zeigt `Slap` mit Ziel-Heldnamen
  (Detail „Sylvia“ → „AN SYLVIA“) sowie Ziel-Slot.
- **Ability / Zugabe:** `AWS2PlayerPawn::TryHeroAbility` zeigt nach
  erfolgreichem Einsatz `Ability` bzw. bei verbrauchter Zugabe `Zugabe` mit
  dem Fähigkeitsnamen als Detail.
- **ZugabeReady:** `AWS2PlayerPawn::RegisterFlowKill` zeigt `ZugabeReady` nur
  beim Aufstieg auf die höchste Flow-Stufe; weitere Kills wiederholen den Cue
  nicht.
- **Evade:** `AWS2PlayerPawn::TryPerfectEvade` zeigt `Evade` beim gelungenen
  perfekten Ausweichen.
- `StartRun` und `OpenShop` setzen ein aktives Signal zurück; die Restzeit
  läuft in `UpdateState` ab.

## HUD und Hinweise

- **Partyleiste:** `SWS2Hud` zeichnet in der oberen linken Karte ein Panel mit
  bis zu vier Zeilen (Slot-Farbstreifen, Name bzw. `DU · Held`, `LP`-Werte,
  Status `K. O. · x.x s` / `BEREIT` / `ZUGABE` / `SHOP`, dünner LP-Balken).
  Es erscheint nur bei `PartyRows.Num() > 1` – auf Desktop, Touch/Mobil und
  bei aktivierter Sehhilfe/LowVision. Die bisherigen `PartyLines` bleiben
  unverändert.
- **Signal-Banner:** Im oberen HUD-Stapel (`LayoutTopStack`) erscheint über
  der Wellenkarte ein dunkles Banner mit Headline, Unterzeile und Akzentfarbe,
  mit Ein-/Ausblendung und „Weniger Blitze“-Deckkraft. Es liegt in der
  replizierten `AWS2GameState`-Signalspur und wird in `BuildHudState` je Slot
  in Text, Farbe und `bCoopSignalSelf` übersetzt.
- **Shop-Warteschirm:** Bei `bWaitingForShopPeers` und mehreren Spielern zeigt
  der Wartebereich eine Statuszeile aus allen Party-Zeilen (z. B.
  `DU · Leonidas BEREIT · Sylvia SHOP`) auf Desktop und Touch.
- **Randpfeil:** `AWS2GameState::GetCoopMarkers` liefert nicht-lokale
  Mitspieler mit `bDown` (Down zuerst) oder `bZugabeReady` samt Weltposition
  und Restzeit. `AWS2PlayerController::GatherAbilityCuePaths` zeichnet für
  niedergeschlagene Mitspieler außerhalb des Bildes einen Randpfeil in
  Slotfarbe mit Beschriftung `K. O. · x.x s`; die Aufnahme in die
  Early-Return-Bedingung stellt sicher, dass der Pfeil auch ohne andere
  Cues erscheint. Der Mitspieler-Pfeil wird vor den Gegner-/Gefahr-Pfeilen
  gesetzt und behält damit an derselben Bildkante den Vorrang; diese
  überspringen den belegten Pfeilansatz.

## Welt-Cues und dauerhafte Marker

`Source/WS2Gameplay/Private/WS2CoopSignalsRender.cpp` legt über
`InitCoopSignalMeshes` 13 instanzierte Ebenen an (1 Kontur, 8 Arten, 4 Slots,
`/Engine/BasicShapes/Cube` mit `/Game/Art/M_WS2Color`): für jeden transienten
Cue Bodenring, Art-Emblem, arttypische Lichtbalken (z. B. X für Down,
Pfeile für Revive, Ringe für Slap, Fanfare für Zugabe, Schwung für Evade) und
Slot-Ring; „Weniger Blitze“ dämpft Puls und Balkenhöhe. Zusätzlich zeichnet
derselbe Renderer nur in einer aktiven Koop-Runde (`bRunStarted`, Ergebnis
`InProgress`, mindestens zwei Spieler) je Spieler aus `NetState->Players`
einen Slot-Bodenring, bei `bDown` einen roten Down-Ring mit X und
Fortschrittsbogen (`ReviveAt - CoopSignalNow()`) und bei `bZugabeReady` einen
türkisfarbenen Ring mit vier Pips. Solo-Runden behalten ihre bisherige Darstellung,
und auf dem Ergebnisscreen werden die Instanzen geleert. Ohne aktive Cues und
ohne Marker kehrt der Renderer vor jeder Pufferreservierung zurück. Server und
Client nutzen dieselbe Zeit- und Tabellenlogik; `AWS2Crowd::CoopSignalCues`
wird über `DOREPLIFETIME` repliziert, auf beiden Seiten
gepruned/gerendert und in `ClearAll` geleert; die Finished-Run-Ausgänge des
Server-Ticks rufen den Renderer zum Aufräumen auf.

## Audio

Acht neue prozedurale Cues am Ende von `WS2Audio::ESfx`
(`CoopSignalDown` … `CoopSignalEvade`, Trace-Namen `coop_down` …
`coop_evade`), jeweils drei hörbare, untereinander verschiedene Takes
(≤ 0,7 s) mit eigener Mix-Policy (`CoopSignalDown` auf Alert, die übrigen auf
Feedback) und Aufnahme in `WS2.Audio.FullCoverage`
(`CueCount = CoopSignalEvade + 1`). `WS2Audio::CoopSignalCue(Index)` und
`IsCoopSignalCue` sind die gemeinsamen Helfer. Das Unreliable-Multicast
`MulticastCoopSignal` filtert je Client über
`WS2CoopSignals::ShouldPlayCueForLocal`: eigene Down-/Revive-/Fähigkeits-/
Zugabe-/Evade-Cues werden übersprungen (dafür gibt es eigenes Feedback),
eigene Ready-/Slap-Bestätigungen laufen, und das Schellen-Ziel überspringt den
gemeinsamen Cue, weil es bereits den Treffer (`HitMelee`) erhält; dritte
Spieler hören ihn. Dedizierte Server bleiben stumm.

## Koop-Replikation

`FWS2CoopPlayer` trägt zusätzlich `WorldPos` und `bZugabeReady` (gefüllt in
`UpdateNetState` aus der Pawn-Position bzw. `IsFlowZugabeReady()`). Der
replizierte `AWS2GameState` trägt `CoopSignalKind`, `CoopSignalSlot`,
`CoopSignalSubject`, `CoopSignalDetail`, `CoopSignalTime` und
`CoopSignalDuration`; `BuildHudState` füllt daraus `CoopSignalText`,
`CoopSignalSubline`, `CoopSignalColor`, `bCoopSignalSelf` und die
`FWS2PartyRow`-Liste (inkl. `ReviveSecondsLeft = ReviveAt - Serverzeit`).
`AWS2Crowd::CoopSignalCues` überträgt die Welt-Cues.

## Tests und Belege

- `WS2.Feel.CoopSignals.CatalogAndAudio`: `Validate()`, alle acht Arten,
  Texte (eigene/Mitspieler, Slap-Ziel, Fähigkeitsname, Zugabe, leere
  Subjekte), Party-/Marker-Labels, Puls- und Banner-Hüllkurven mit/ohne
  „Weniger Blitze“, die lokalen Abspielregeln, alle acht Audio-Cues
  (Zuordnung, Trace-Name, Hörbarkeit, Dauer, verschiedene Takes) sowie die
  `CPF_Net`-Flags und Strukturfelder.
- `WS2.Feel.CoopSignals.WorldCueAndReduceFlash`: legt die 13 Ebenen über
  `InitCoopSignalMeshes` an, emittiert einen Schellen-Cue, prüft Cue-Felder,
  Art-/Slot-Ebene, Instanzen und Balkenhöhe mit/ohne „Weniger Blitze“ sowie
  die dauerhaften Down-/Zugabe-/Slot-Marker sowie das Ausblenden im Solo- und
  Beendet-Zustand; `ClearAll` leert Cues und Instanzen.
- `WS2.Feel.CoopSignals.ShopPaths`: startet eine echte Zwei-Spieler-Runde
  (Leonidas + Sylvia, echte `AWS2GameMode`/`AWS2Crowd`/Arena), öffnet den
  Shop und durchläuft `SkipShop`, `TryShopSlap` und `SkipShop` des zweiten
  Spielers; prüft Signalfelder, Welt-Cues, `UpdateNetState`/`BuildHudState`,
  Party-Zeilen, Banner, `SWS2Hud` (Desktop, Touch, LowVision, „Weniger
  Blitze“) samt Partyleiste, Wartestatus und Ablauf.
- `WS2.Feel.CoopSignals.CombatPaths`: nutzt die echten Kampfpfade
  `ApplyContactDamage` → `OnPlayerDown` (Down), die Revive-Schleife in
  `GameMode::Tick` (Revive), `TryHeroAbility` (Ability und Zugabe),
  `RegisterFlowKill` (ZugabeReady, ohne Wiederholung), `TryHeroAbility` mit
  verbrauchter Zugabe sowie `BeginEvade` + `ApplyContactDamage`
  (perfektes Ausweichen); prüft jeweils Signalfelder, Welt-Cues, Countdown,
  `GetCoopMarkers`, HUD-Texte und Partyleisten.
- Ergebnis: Editor-Build `Result: Succeeded`; fokussiert
  `WS2.Feel.CoopSignals` **4/4 Success**; vollständige Automation `WS2.`
  **199/199 Success**, 0 Fehlschläge; Python `Ran 434 tests ... OK
  (skipped=2)`; `check_download_size.py` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655 budget_bytes=350000000
  headroom_bytes=26689345`; `git diff --check` sauber (nur CRLF-Hinweise);
  neue Dateien ohne Trailing-Whitespace und ohne Debug-/Proof-Bezeichner.
- Ein Sicht-Screenshot von Partyleiste, Signal-Banner, Welt-Cue und
  Randpfeil wurde nicht erstellt; die Darstellung ist über Build, Logik und
  Automationspfade geprüft, nicht per Auge. Touch- und Gamepad-Wege für Slap
  und Fertig nutzen die bestehenden Controller-/Serverpfade; die Buttons
  selbst wurden nicht per Klick automatisiert.

## Offene Rangfolgepunkte

Umgesetzt sind die Punkte 1–4. Offen bleiben:

5. **Arena-Atmosphäre:** Arenen stärker über Atmosphäre und
   Wiedererkennbarkeit unterscheiden.
6. **Fortschritt sichtbar abschließen:** Fortschritt und Abschluss einer
   Runde klarer zusammenführen.
