# Rundenfortschritt und Abschluss (22. Dezember 2026)

Punkt 6 der Ausbaurangfolge ist umgesetzt: Der laufende Wellenfortschritt einer
Runde und der Abschluss mit Profil-Bilanz stehen jetzt auf einer gemeinsamen
Datenbasis und sind im HUD, im Ergebnisbild und über die echten Spielpfade
sichtbar. Die Balance bleibt unverändert; `Content/Data/bosses.json`,
`Content/Data/weapons.json` und `Content/Data/fusion_recipes.json` wurden
nicht angefasst. Es gibt keine neuen Binär-Assets und keinen neuen Audio-Cue:
Der Abschluss nutzt weiterhin die bestehenden Multicast-Cues `Win`/`Defeat`
aus `FinishRun`.

## Gemeinsames Fortschrittsmodell

`Source/WS2Core/Public/WS2RunProgress.h` und `WS2RunProgress.cpp` enthalten die
einzige Quelle für Wellenziel, Boss-Meilensteine, Fortschrittsbalken und
Abschlusstexte:

- `DefaultWaveTarget(Mode)`: 20 Wellen für Standard/Täglich, 999 als Decke für
  Endlos.
- `NextBossWave(WavesCleared, WaveTarget, Mode)`: nächste Boss-Welle nach den
  geschafften Wellen (5, 10, 15, 20 im Standard/Täglich; in Endlos alle fünf
  Wellen weiter); `0`, sobald das Ziel erreicht ist.
- `ProgressFraction(...)`: Anteil geschaffte Wellen am Ziel (0..1), bei Sieg
  immer 1; in Endlos steigt der Balken monoton (`Cleared / (Cleared + 5)`),
  damit er nach einer Bosswelle nicht zurückspringt.
- `BuildTrackLine(..., bCompact)`: eine Zeile für Wellenkarte und Ergebnisbild,
  z. B. `WELLEN 7/20 · Nächster Boss: Welle 10`, auf Touch kompakt
  `7/20 · Boss 10`, bei Zielerreichung `WELLEN 20/20 · Arena abgeschlossen`,
  auf der letzten Welle `WELLEN 19/20 · Letzte Welle: Arena-Abschluss`, für
  Täglich `TAGESLAUF 5/20 · Nächster Boss: Welle 10`, für Endlos
  `ENDLOS · 7 Wellen · Nächster Boss: Welle 10`.
- `BuildCompletionLine(...)`: verbindet Wellenstand mit der Profil-Bilanz:
  `Fortschritt · 20/20 Wellen · Profil-Level 3 auf 11 · +420 Meisterschaft ·
  Neue Bestwelle · Neu freigeschaltet: … · Arena-Medaille: Bronze`. Die Stufe
  wird mit `auf` statt mit einem Pfeilzeichen geschrieben, weil die HUD-Schrift
  `AtkinsonHyperlegibleNext` kein `→`-Glyph enthält und sonst ein
  Ersatz-Kästchen zeigt. Bei unveränderter Stufe entfällt die Level-Angabe;
  ohne Profilwertung (z. B. Kurzlauf) bleibt die reine Wellenzeile.

Die Profil-Bilanz wird nicht mehr auf Kopien nachgebildet: `CommitProfile`
ist die einzige Quelle. Es merkt sich Bestwelle und Medaille vor der
Aktualisierung, führt die echten Profiländerungen über `WS2RunModes` und
`WS2Mastery` aus und schreibt neue Bestwelle, Meisterschafts-XP und eine in
diesem Lauf neu errungene oder verbesserte Medaille (`MedalAfter >
MedalBefore`, sonst `0`) direkt in den Run-State. `bRunSummaryNewBest` und
`bRunSummaryProfileApplied` werden erst durch diesen tatsächlichen Commit
gesetzt.

## Zustand und Replikation

`FWS2RunState` (`WS2RunState.h`) trägt `WavesCleared`, `WaveTarget`,
`RunBestWaveBefore`, `RunSummaryXpGain`, `RunSummaryMedal`,
`bRunSummaryNewBest`, `bRunSummaryProfileApplied`, `RunUnlockedArenas`,
`ProfileLevelBefore` und `ProfileLevel`. Der `AWS2GameState` repliziert die
rohen Felder `WavesCleared`, `WaveTarget`, `RunBestWaveBefore`,
`RunSummaryXpGain`, `RunSummaryMedal`, `bRunSummaryNewBest` und
`bRunSummaryProfileApplied`; alle sieben sind in `GetLifetimeReplicatedProps`
registriert. `AWS2GameState::BuildHudState` übernimmt sie und berechnet daraus
`ProfileLevelBefore = ProfileLevel(BestWaveBefore)`, `ProfileLevel` sowie die
neu freigeschalteten Arena-Namen (Vergleich der freigeschalteten Arenen vor
und nach dem Lauf über `WS2ArenaProgression::CollectUnlockedArenas`, nur
Standard, nicht Brandmauer).

## Auslösepfade

- **StartRun:** setzt `WavesCleared`, Ziel und Abschlussbilanz zurück und
  übernimmt nach `Director->StartSlice` das echte Wellenziel
  (`Director->GetMaxWave()`, Fallback `DefaultWaveTarget(RunMode)`). Beim
  Laden eines Solo-Spielstands setzt `RestoreSoloCheckpoint` die bereits
  geschafften Wellen auf `NextWave - 1`.
- **OnWaveCleared:** erhöht `State.WavesCleared = max(WavesCleared, State.Wave)`
  genau einmal pro Welle (der bestehende `BossWaveClearedSeen`-Schutz bleibt
  erhalten); ein doppelter Aufruf zählt nicht doppelt. Bosswellen-Sonderpfad
  und `CompleteWaveClear` bleiben unverändert.
- **FinishRun:** setzt die Bilanzfelder zurück und ruft `CommitProfile`;
  dieses aktualisiert das Profil, füllt die echten Ergebniswerte in den
  Run-State und speichert das Profil (im Automationstest ohne Disk-Schreibzugriff).
  `RunSummaryMedal` wird nur bei einem Standard-Sieg mit neuer oder
  verbesserter Medaille gesetzt. `UpdateNetState` kopiert alle Fortschritts-
  und Bilanzfelder in den `AWS2GameState`.
- **RestartFinishedRun:** setzt den State über `FWS2RunState()` und `StartRun`
  vollständig zurück; der neue Lauf startet wieder bei 0 mit frischem Ziel.
- **BuildHudState:** liefert für Host und Clients denselben HUD-Snapshot
  (Fortschritt, Bilanz, freigeschaltete Arenen).

## HUD und Ergebnisbild

- **Wellenkarte:** unter dem Timer sitzt ein schmaler Fortschrittsbalken
  (`SProgressBar`, `WS2InterfaceStyle::ProgressFill()`, Belohnungsgrün
  `RewardColor`) mit der
  Track-Zeile darunter (`RunProgressText`, auf Touch kompakt). Die Zeile zeigt
  dauerhaft geschaffte Wellen, Ziel und nächste Boss-Welle; in Shop und
  Ergebnis wird der Balken ausgeblendet.
- **Ergebnispanel:** zwischen den Run-Statistiken und der bestehenden Zielzeile
  erscheinen ein Fortschrittsbalken in der Ergebnis-Farbe (`RunResultColor`),
  die Track-Zeile (`ResultProgressText`) und die Abschlussbilanz
  (`ResultSummaryText`): Profil-Level vorher auf nachher, Meisterschafts-XP,
  neue Bestwelle/Tagesrekord, neu freigeschaltete Arenen und Arena-Medaille.
  Die bestehenden Zeilen Ziel, beste Waffe, Todes-Coach, Tageskarte und die
  Buttons „Erneut spielen“/„Zum Hauptmenü“ bleiben erhalten.
- **LowVision/Touch:** dieselben Texte und Slate-Bausteine mit den
  bestehenden Schrift- und Layout-Helfern (`HudFont`, `FitMobileCenterLabel`,
  `bMobileLayout`); Dev-Getter: `GetRunProgressTextForTest`,
  `GetRunProgressFractionForTest`, `GetResultProgressTextForTest`,
  `GetResultSummaryTextForTest`.

## Sichtprüfung Desktop und Touch (22. Dezember 2026)

Im laufenden Spiel wurden zwölf Einzel-Screenshots mit isolierten `-UserDir`-Ordnern
über die echte Offscreen-/WARP-Darstellung aufgenommen (`-RenderOffscreen
-dx12 -sm6 -WARP -AllowSoftwareRendering`): Desktop 1280×720, Touch 1600×720
mit `-ws2touchcontrols -ws2mobilehudproof -ws2interfacescale=100`. Die
Wellenkarten stammen aus `WS2ReleaseUiProof` (`-ws2proof=shot`, Kurpark):
Welle 1 (0/20) sowie mit dem Kampf-Proof-Bot (`-ws2noboss=1 -ws2invuln=1
-ws2campaignproof -ws2campaignproofmove -ws2campaignproofevade
-ws2campaignproofstrategy=ranged -ws2campaignproofrunseed=1146
-ws2wavequeue=16 -ws2fast=10 -ws2noevents -ws2threat=1`) Welle 6 (5/20, 25 %;
`-ws2campaignproofwaves=6 -ws2wavecap=6 -ws2proofdelay=33`) und Welle 20
(19/20, 95 %, längste Zeile mit Arena-Abschluss; `-ws2campaignproofwaves=20
-ws2proofslowmo=0.05 -ws2proofslowmowave=20` mit `-ws2proofdelay=160` auf
Desktop bzw. `165` auf Touch). Die Ergebnispanels stammen aus
`WS2RunOutcomeProof` (`victory_quick` bzw. `solo`, jeweils `result=PASS`);
auf Touch zusätzlich mit 135 % Textskalierung (`-ws2textpercentproof=135`,
Log: `WS2 TEXT PERCENT PROOF requested=135 applied=135 (not saved)`). Belege:
`Docs/evidence/rundenfortschritt-20261222/{desktop,touch}/wave_card.png`,
`wave_card_progress.png`, `wave_card_high.png`, `victory_result.png`,
`defeat_result.png` sowie `touch/victory_result_135.png` und
`touch/defeat_result_135.png`; Logs und Stdout unter
`Build/progress-visual-20261222/<lauf>/engine.log` bzw. `stdout.log`; eine
Übersicht mit Startparametern steht in
`Docs/evidence/rundenfortschritt-20261222/INDEX.md`.

Gefundene und behobene Darstellungsprobleme:

- **Überlappung in allen Ergebnispanels:** Die neue Track-Zeile lag auf der
  ersten Zeile der Abschlussbilanz; auf Desktop-Niederlage lag zusätzlich die
  Zielzeile auf der umgebrochenen zweiten Bilanzzeile. Ursache: Beide
  `STextBlock`s hingen ohne feste Breite in einer verschachtelten
  `SVerticalBox`, sodass Slate die Umbruchhöhe vor dem nächsten Slot nicht
  reservierte. In `Source/WS2UI/Private/WS2Hud.cpp` stehen `ResultProgressText`
  und `ResultSummaryText` jetzt wie die bestehenden Zeilen in eigenen
  `SBox.WidthOverride(680.f)`-Kapseln mit `WrapTextAt(680.f)`.
- **Todes-Coach auf Touch:** Der Tipp lief einzeilig über den Rand und wurde
  horizontal abgeschnitten. `LayoutDeathCause` und `LayoutDeathTip` haben
  jetzt `WrapTextAt(656.f)`; der Tipp bricht auf zwei Zeilen um.
- **Fehlendes Pfeil-Glyph:** In der Abschlussbilanz wurde `Profil-Level 1 → 11`
  als Ersatz-Kästchen dargestellt, weil die HUD-Schrift kein `→`-Glyph
  enthält. `BuildCompletionLine` schreibt jetzt `Profil-Level 1 auf 11`
  (`Source/WS2Core/Private/WS2RunProgress.cpp`), die Erwartungen in
  `WS2RunProgressTest.cpp` sind angepasst.
- **Todes-Coach bei 135 % Textskalierung (Touch):** Bei 135 % brach der Tipp
  auf drei Zeilen um; die dritte Zeile (`% Abklingzeit zurück`) wurde unten
  abgeschnitten, weil die gemessene Höhe des Textblocks in der `SBorder`-Karte
  um einige Pixel kleiner war als die tatsächlich gezeichnete dreizeilige
  Texthöhe. `LayoutDeathTip` hat jetzt `.Margin(FMargin(0.f, 0.f, 0.f, 10.f))`;
  der untere Rand zählt zur gewünschten Höhe, ohne die Umbruchbreite (656) zu
  ändern. `LayoutDeathCoach` steht auf `.WidthOverride(660.f)`, passend zur
  Innenbreite der Karte (680 abzüglich 2×10 Padding). Der Tipp ist damit bei
  100 % und 135 % vollständig sichtbar.

Nachkontrolle auf dem Stand `Build/p9_build3.log` (Einzel-Sichtprüfung): In den damals zwölf
Screenshots sind Überlappungen und abgeschnittene Texte weg. Die Touch-Panels
passen bei 1600×720 samt zweizeiliger „Beste Waffe“-Zeile und Buttons ins
Bild; bei 135 % skaliert das Panel über `SScaleBox` (`ScaleToFit`, `DownOnly`)
passend herunter, alle Zeilen und Buttons bleiben vollständig sichtbar. Der
Todes-Coach-Tipp ist auf Touch bei 100 % (zweizeilig) und 135 % (dreizeilig,
`% Abklingzeit zurück`) vollständig lesbar, der Level-Sprung rendert ohne
Kästchen. Die Wellenkarte zeigt bei Welle 1 (0/20) erwartungsgemäß nur die
dunkle Balkenspur; bei Welle 6 (5/20, 25 %) und Welle 20 (19/20, 95 %) ist der
Belohnungsgrün-Balken auf Desktop und Touch korrekt gefüllt. Bei Welle 20
passt die längste Zeile vollständig in die Karte: Desktop
`WELLEN 19/20 · Letzte Welle: Arena-Abschluss`, Touch `19/20 · Boss 20`. Der
volle Balken (100 %) ist zusätzlich in beiden Siegpanels zu sehen.

## Live-Koop mit zwei Prozessen (22. Dezember 2026)

Punkt 6 wurde in einer echten Zwei-Spieler-Koop-Runde geprüft: zwei getrennte
Spielprozesse auf einem PC, Host (Desktop, 1280×720) und Client (Touch,
1600×720, 135 % Textskalierung), verbunden über Loopback
(`-ws2testjoin=127.0.0.1:7793`), jeder mit eigenem `-UserDir` und ohne
Berührung der echten `Saved/SaveGames`. Der Host nutzt
`-ws2runoutcomeproof=coop -ws2requirepeer=1` und wartet über den Peer-Gate in
`StartPlay` (`bRequirePeerBeforeRun`, auch für `final` mit `-ws2requirepeer`),
bis der Gast beigetreten ist; danach laufen echte Koop-Wellen mit 123 Kills,
Boss-Abschluss 5 → 10 → 20 (`Director->StartWave` + `OnWaveCleared(true)`) und
natürlichem Sieg über `BossWaveClearAt`. Der Client startet über
`L_Arena?arena=kurpark` (ohne `autostart=1`), damit kein lokaler Vorlauf vor
dem Beitritt entsteht; `-ws2requirepeer=1` steht nur in der Host-Kommandozeile.
`WS2PlayerController` loggt `RUN PROGRESS VIEW` mit allen Feldern und den
sichtbaren Texten sowie `RUN PROGRESS SHOT`; der Host prüft Profil und
Netzstände (`RUN COOP PROOF PROGRESS/HOST_HUD/VICTORY/CLIENT_VERDICT/
CLIENT_ACCEPTED/RESULT`).

**Zweiseitiges Urteil über die bestehende Verbindung.** Der Client berechnet in
`UpdateRunOutcomeProof` (`WS2PlayerController.cpp`) sein Urteil aus dem eigenen
replizierten HUD-Stand und den tatsächlich angezeigten HUD-Texten
(`GetRunProgressTextForTest`, `GetResultProgressTextForTest`,
`GetResultSummaryTextForTest`, `GetRunProgressFractionForTest`) und sendet es
als `ServerSubmitCoopProofVerdict` (Server-RPC auf dem bestehenden
PlayerController) an den Host: Laufnummer, Urteil, Wave, Cleared, Target,
BestBefore, Best, LevelBefore, Level, XpGain, NewBest, Applied, Medal,
Fraction, Track-, ResultTrack- und Summary-Text sowie die tatsächlich
angezeigten, umgebrochenen Anzeige-Texte `progressDisplay`
(`GetResultProgressDisplayTextForTest` = `ResultProgressDisplayText()`) und
`summaryDisplay` (`GetResultSummaryDisplayTextForTest` =
`ResultSummaryDisplayText()`). Der Server-RPC akzeptiert nur Controller mit
`AWS2PlayerState::Slot == 1`; `ReceiveCoopProofClientVerdict` ist one-shot und
ignoriert spätere Urteile. Der Client loggt dazu
`RUN COOP PROOF CLIENT result=PASS clientOk=1 sent=1 override=[] ...` mit genau
diesen Werten und Texten inklusive `progressDisplay`/`summaryDisplay`
(Zeilenumbrüche als `\n` geloggt). Der Host loggt den Empfang in
`RUN COOP PROOF CLIENT_VERDICT received=1 result=PASS ...`; im Schritt
`CoopStepAwaitClientVerdict` wartet er höchstens 8 s auf das Urteil und
vergleicht es feldweise mit seinem autoritativen `BuildHudState`-Stand:
`resultTrack` und Abschlussbilanz exakt, Track in Desktop- oder Touch-Form und
die Anzeige-Texte nach Entfernen aller Leerzeichen/Zeilenumbrüche gegen die
erwarteten Texte (jedes Wort muss in der umgebrochenen Anzeige enthalten sein).
Erst danach loggt er `RUN COOP PROOF CLIENT_ACCEPTED ... displayMatch=1` und
beendet den Lauf mit `Finish(true, ...)`. Die `Finish`-Sperre setzt jedes PASS
ohne empfangenes PASS-Urteil auf FAIL zurück. Fehlergründe:
`client_verdict_missing` (Urteil fehlt oder kommt nicht rechtzeitig),
`client_verdict_failed` (Client meldet FAIL) und `client_verdict_hud_mismatch`
(Werte oder Texte weichen ab). Die Test-Overrides `-ws2coopverdict=fail`,
`suppress` und `mismatch` werden nur in Nicht-Shipping-Builds geparst und
verändert.

**Normaler Endstand-Lauf (`Build/p11_build.log`, `Build/coop_run_stdout.log`):**
Host: `RUN COOP PROOF CLIENT_VERDICT received=1 result=PASS run=1 wave=20
cleared=20 target=20 ... fraction=1.000 track=[20/20 · Arena geschafft]
resultTrack=[WELLEN 20/20 · Arena abgeschlossen] summary=[...]
progressDisplay=[WELLEN 20/20 · Arena\nabgeschlossen]
summaryDisplay=[Fortschritt · 20/20 Wellen ·\nProfil-Level 1 auf 11 · +223\n...
· Arena-Medaille: Bronze]`, danach `RUN COOP PROOF CLIENT_ACCEPTED run=1
clientResult=PASS displayMatch=1 ...` und `RUN COOP PROOF RESULT mode=coop
result=PASS reason=coop_progress_and_summary_client_confirmed run=1
outcome=victory wave=20 cleared=20 target=20 players=2 kills=123 profileRuns=1
bestWave=20 bestBefore=0 levelBefore=1 level=11 xpGain=223 newBest=1 applied=1
medal=1 profileMedal=1 clientVerdictReceived=1 clientVerdictPass=1
clientVerdictRun=1 ...`. Client: `RUN COOP PROOF CLIENT result=PASS clientOk=1
sent=1 override=[] run=1 outcome=victory wave=20 cleared=20 target=20
bestBefore=0 best=20 levelBefore=1 level=11 xp=223 newBest=1 applied=1 medal=1
fraction=1.000 track=[20/20 · Arena geschafft] resultTrack=[WELLEN 20/20 ·
Arena abgeschlossen] summary=[Fortschritt · 20/20 Wellen · Profil-Level 1 auf
11 · +223 Meisterschaft · Neue Bestwelle · Neu freigeschaltet: INNENSTADT,
SCHLACHTHOF, FORSCHUNGSLABOR, RHEINUFER, WARMER DAMM, NEROBERG-ARENA ·
Arena-Medaille: Bronze] progressDisplay=[WELLEN 20/20 · Arena\nabgeschlossen]
summaryDisplay=[...]`. Profil gespeichert mit `runs=1 bestWave=20
kills=123 mastery=Leonidas masteryXp=223 medals=1`. In allen fünf
`RUN PROGRESS VIEW`-Ständen (Welle 1, 5, 10, 20 und Ergebnis) stimmten die
numerischen Felder (`run, outcome, wave, cleared, target, fraction, bestBefore,
best, levelBefore, level, xp, newBest, applied, medal, unlocked`) zwischen Host
und Client exakt überein; `resultTrack` und Abschlussbilanz sind identisch. Die
laufende Track-Zeile unterscheidet sich nur beabsichtigt als Desktop-/Touch-
Kurzform (`WELLEN 5/20 · Nächster Boss: Welle 10` bzw. `5/20 · Boss 10`,
`WELLEN 20/20 · Arena abgeschlossen` bzw. `20/20 · Arena geschafft`). Der Host
zeigt im Siegpanel `Erneut spielen` und `Zum Hauptmenü`, der Gast erwartungsgemäß
`Warte auf den Gastgeber.` und nur `Zum Hauptmenü`.

**Negativläufe (dasselbe Skript, nur Client-Flag):**
- `-ws2coopverdict=fail`: Client loggt `RUN COOP PROOF CLIENT result=FAIL
  clientOk=1 sent=1 override=[fail] ...`; Host loggt `RUN COOP PROOF
  CLIENT_VERDICT received=1 result=FAIL ...` und `RUN COOP PROOF RESULT mode=coop
  result=FAIL reason=client_verdict_failed ... clientVerdictReceived=1
  clientVerdictPass=0 clientVerdictRun=1`. Rohlogs
  `Build/coop-proof-negative-fail/{host,client}.log`, Stdout
  `Build/coop_fail_stdout.log`, Marker
  `Docs/evidence/rundenfortschritt-20261222/coop/negative_fail_{host,client}_markers.log`.
- `-ws2coopverdict=suppress`: Client loggt `RUN COOP PROOF CLIENT result=SUPPRESSED
  clientOk=1 sent=0 override=[suppress] ...` und sendet keinen RPC; der Host
  meldet nach dem 8-s-Timeout `RUN COOP PROOF RESULT mode=coop result=FAIL
  reason=client_verdict_missing ... clientVerdictReceived=0 clientVerdictPass=0
  clientVerdictRun=0` (keine `CLIENT_VERDICT`-Zeile im Host-Log). Rohlogs
  `Build/coop-proof-negative-suppress/{host,client}.log`, Stdout
  `Build/coop_suppress_stdout.log`, Marker
  `Docs/evidence/rundenfortschritt-20261222/coop/negative_suppress_{host,client}_markers.log`.
- `-ws2coopverdict=mismatch`: Client meldet `result=PASS clientOk=1 sent=1
  override=[mismatch]`, verfälscht aber den gesendeten `summaryDisplay` um
  `[forced mismatch]`; der Host empfängt `CLIENT_VERDICT received=1 result=PASS`
  und lehnt die Anzeige-Prüfung ab: `RUN COOP PROOF RESULT mode=coop result=FAIL
  reason=client_verdict_hud_mismatch ... clientVerdictReceived=1
  clientVerdictPass=1 clientVerdictRun=1`. Rohlogs
  `Build/coop-proof-negative-mismatch/{host,client}.log`, Stdout
  `Build/coop_mismatch_stdout.log`, Marker
  `Docs/evidence/rundenfortschritt-20261222/coop/negative_mismatch_{host,client}_markers.log`.

Gefundene und behobene Host/Client-Abweichung: Im 135-%-Touch-Ergebnispanel
verdeckte die Zielzeile die letzte Bilanzzeile (`Arena-Medaille: Bronze`);
Ursache war die zu knappe Höhenreservierung von `STextBlock` für mehrzeilige
Texte bei skalierter Schrift. In `Source/WS2UI/Private/WS2Hud.cpp` und
`Public/WS2Hud.h` werden Fortschritt, Bilanz, Ziel und Beste Waffe jetzt vorab
auf 640 px umbrochen (`WrapHudTextToWidth`, `AutoWrapText(false)`, eigene
`*DisplayText()`-Methoden) und die Karten reservieren bei `TextPercent() > 100`
über `MeasureWrappedHudTextHeight` (2,25 × Glyphenhöhe je Zeile + 6, gemessen
mit `Measure("Ag")`) genug Höhe; bei 100 % bleibt das kompakte Desktop-Layout
unverändert. Die 135-%-Touch-Siegaufnahme
`Docs/evidence/rundenfortschritt-20261222/touch/victory_result_135.png` wurde
auf dem Endstand neu aufgenommen; der Koop-Client zeigt die vollständige Bilanz
ohne Überlappung (`Docs/evidence/rundenfortschritt-20261222/coop/
client_result.png`).

Koop-Belege (Endstand `Build/p11_build.log`):
`Docs/evidence/rundenfortschritt-20261222/coop/host_wave5.png` (1280×720,
1.184.011 B), `client_wave5.png` (1600×720, 1.030.078 B), `host_result.png`
(1280×720, 660.356 B), `client_result.png` (1600×720, 831.668 B) sowie die
gefilterten Marker `host-markers.log` (5.651 B), `client-markers.log`
(3.160 B) und die sechs Negativ-Marker (`negative_flag`-Paare für `fail`,
`suppress`, `mismatch`; siehe oben); Rohlogs
`Build/coop-progress-20261222/{host,client}.log` und
`Build/coop-proof-negative-{fail,suppress,mismatch}/{host,client}.log`.
Endstand-Prüfungen
auf `Build/p11_build.log`: Editor-Build `Result: Succeeded`
(`Build/p11_build.log`), Automation `WS2.` **205/205 Success**, 0 Fehlschläge
(`Build/p11_auto_full.log`, darunter `WS2.Progress.` 4/4), Python
`Ran 434 tests ... OK (skipped=2)` (`Build/p11_python.log`),
`check_download_size.py --version 1.1.54 --dist Dist` → `DOWNLOAD_SIZE_OK
1.1.54 apk_bytes=323310655 budget_bytes=350000000 headroom_bytes=26689345`
(`Build/p11_size.log`), `git diff --check` sauber (Exit 0, nur CRLF-Hinweise,
`Build/p11_diffcheck.log`), `bosses.json`, `weapons.json` und
`fusion_recipes.json` unverändert (Diff Exit 0, `Build/p11_json_diff.log`).
Grenze: Der Koop-Test lief als zwei getrennte Prozesse auf einem PC über
Loopback, nicht mit einem physischen zweiten Gerät; das echte Telefon und
andere Textskalierungen als 100 %/135 % bleiben ungeprüft.

## Tests und Belege

- `WS2.Progress.ModelAndReplication`: prüft `DefaultWaveTarget`,
  Boss-Meilensteine, `ProgressFraction` (auch den monotonen Endlos-Verlauf),
  alle Track-Zeilen (Desktop, kompakt, Sieg, letzte Welle, Täglich, Endlos),
  die Abschlusstexte inkl. Level-Angabe (`auf`), Rekord, Freischaltung und
  Medaille
  sowie Tagesrekord-Wortlaut, `CPF_Net`-Flags der sieben GameState-Felder,
  deren Registrierung in `GetLifetimeReplicatedProps` nach
  `SetUpRuntimeReplicationData()` sowie die Defaultwerte des Run-States.
- `WS2.Progress.RuntimeFlow`: startet echte Runden über
  `AWS2GameMode::StartRun` (echte Actor-/State-/HUD-Objekte) und durchläuft
  die echten Pfade `OnWaveStarted` → `OnWaveCleared` (Boss-Wellen 5 und 10,
  doppelter Aufruf zählt nicht doppelt), die finale Bosswelle 20 über
  `Director->StartWave(20)` → `OnWaveCleared(true)` → `CompleteWaveClear` →
  `OnSliceComplete` → `FinishRun(Victory)` sowie eine echte Niederlage über
  `Director->StartWave(8)` → `Pawn->bDown` → `OnPlayerDown` →
  `FinishRun(Defeat)`. Geprüft werden Run-State, `UpdateNetState`,
  `BuildHudState`, Desktop- und Touch-HUD (Wellenkarte 0/20, 5/20, 10/20,
  20/20; Ergebnis-Track, Balkenanteil, Abschlussbilanz). `FinishRun` ruft das
  echte `CommitProfile` mit einem lokalen Testprofil auf; geprüft werden die
  tatsächlichen Profiländerungen (Runs, TotalKills, BestWave, BestKills,
  BestArena, bArenaCleared, ArenaMedals, HeroMasteryXp), die daraus
  berechneten Felder in Run-State, `UpdateNetState`, `BuildHudState`
  (Level-Spanne, neu freigeschaltete Arena-Namen) und die vollständige
  Abschlussbilanz im Desktop- und Touch-HUD. Bei der echten Niederlage über
  `OnPlayerDown` bleiben die geschafften Wellen erhalten, das Profil wird
  aktualisiert und eine bereits vorhandene Medaille wird nicht als neuer
  Lauf-Erfolg gemeldet. Damit beim Test kein echter Spielstand geschrieben
  wird, setzt der Friend-Zugriff die nur in `WITH_DEV_AUTOMATION_TESTS`
  vorhandene Storage-Weiche `bSkipProfileStorage`; `CommitProfile` selbst
  bleibt für den Produktionspfad unverändert.
- `WS2.Progress.RestartFinishedRun`: startet einen echten Lauf und beendet ihn
  über die echten Pfade `Director->StartWave(20)` → `OnWaveCleared(true)` →
  `CompleteBossClear` → `FinishRun(Victory)` mit Testprofil und gesetztem
  `bSkipProfileStorage`. Vor dem Neustart prüft der Test die nichtleeren
  Fortschritts- und Bilanzfelder (`WavesCleared = 20`, `RunBestWaveBefore = 4`,
  `RunSummaryXpGain = 220`, `RunSummaryMedal = 1`, `bRunSummaryNewBest` und
  `bRunSummaryProfileApplied` aktiv) samt `NetState`. Dann ruft er das echte
  `AWS2GameMode::RestartFinishedRun` auf. Danach sind `WavesCleared`,
  `RunBestWaveBefore`, `RunSummaryXpGain` und `RunSummaryMedal` wieder `0`,
  `bRunSummaryNewBest` und `bRunSummaryProfileApplied` wieder `false`,
  `Outcome = InProgress`, `Wave = 1`, Director-Welle `1`, `WaveTarget = 20`,
  ein neuer besessener Spieler-Pawn vorhanden; `NetState`, `BuildHudState` und
  die Wellenkarte (`WELLEN 0/20 · Nächster Boss: Welle 5`) sind konsistent.
  Die Replikationsregistrierung der sieben Felder wird in diesem Test erneut
  vollständig geprüft. Die bestehende Speicher-Weiche `bSkipProfileStorage`
  und das Unterdrücken der Ergebnisberichte über `bVictoryReportWritten`
  verhindern jeden Disk-Schreibzugriff.
- `WS2.Progress.SoloResume`: erzeugt einen Checkpoint über
  `CaptureSoloCheckpoint`, legt ihn als `PendingSoloCheckpoint` ab und startet
  den echten Pfad `StartRun` → `RestoreSoloCheckpoint`. Für `NextWave = 8`
  setzt der Pfad `WavesCleared = 7`, `Wave = 7`, Director-Welle `7` und
  `WaveTarget = 20`; Materialien, Kills und Level werden übernommen, die
  Bilanzfelder bleiben leer. `NetState`, `BuildHudState` und HUD stimmen
  überein (Desktop `WELLEN 7/20 · Nächster Boss: Welle 10`, Balken 35 %,
  Touch `7/20 · Boss 10`). Der Checkpoint wird vorher mit
  `IsValidForCurrentData()` als gültig geprüft. Der Randfall `NextWave = 1`
  nutzt einen gültigen LAN-Continuation-Checkpoint (`bLanContinuation = true`,
  ebenfalls per `IsValidForCurrentData()` geprüft) und setzt
  `WavesCleared = 0` (nicht `-1`), `Wave = 0`, Director-Welle `0` und Ziel
  `20`; die Wellenkarte zeigt `WELLEN 0/20 · Nächster Boss: Welle 5`. Auch
  dieser Test schreibt keine Speicherdateien.
- Ergebnis (Stand der Einzel-Sichtprüfung, Build `p9_build3`): Editor-Build
  `Result: Succeeded` (`Build/p9_build3.log`); vollständige Automation `WS2.`
  **205/205 Success**, 0 Fehlschläge (`Build/p9_auto_full.log`, darunter
  `WS2.Progress.` 4/4 und `WS2.UI.Layout.` 2/2); Python
  `Ran 434 tests in 23.010s ... OK (skipped=2)` (`Build/p9_python.log`);
  `check_download_size.py --version 1.1.54 --dist Dist` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655 budget_bytes=350000000
  headroom_bytes=26689345` (`Build/p9_size.log`); `git diff --check` sauber
  (Exit 0, nur CRLF-Hinweise, `Build/p9_diffcheck.log`); `bosses.json`,
  `weapons.json` und `fusion_recipes.json` unverändert (Diff Exit 0).
- Build-Hinweis: Neue Testdatei `WS2RunProgressTest.cpp` mit eigenem
  Friend-Zugriff `FWS2RunProgressTestAccess` in `WS2GameMode.h` und
  `WS2PlayerPawn.h`; keine bestehende Testhilfe umbenannt. Die
  Storage-Weiche `bSkipProfileStorage` ist auf `WITH_DEV_AUTOMATION_TESTS`
  begrenzt und wird nur vom Automationstest gesetzt. Für den Restart-Test
  erhält der Fixture-Controller einen `AWS2PlayerState`, damit
  `RestartFinishedRun` den Spieler über den echten Controller-/Slot-Pfad neu
  anlegt; das Unterdrücken von `WriteVictoryReport` nutzt das bestehende Feld
  `bVictoryReportWritten`, damit kein Bericht auf Disk geschrieben wird.
- Sichtprüfung und Grenzen: Die zwölf damaligen Einzel-Screenshots wurden im laufenden Spiel
  über die Offscreen-/WARP-Darstellung auf Desktop (1280×720) und Touch
  (1600×720, HUD-Flags, 100 % Schnittstellenskalierung) gesichtet; auf Touch
  zusätzlich mit 135 % Textskalierung (Sieg und Niederlage). Ein echtes Telefon
  sowie andere Touch-Skalierungen oder Textgrößen als 100 % und 135 % wurden
  nicht geprüft. Ein physischer Zwei-Geräte-Lauf wurde nicht durchgeführt; der
  Live-Koop ist über zwei getrennte Prozesse auf einem PC (Loopback) belegt, siehe
  Abschnitt „Live-Koop mit zwei Prozessen“; die Replikation ist über die
  registrierten Felder und `BuildHudState` abgesichert.

## Offene Rangfolgepunkte

Alle Punkte 1–6 der Ausbaurangfolge sind umgesetzt; es gibt keine offenen
Punkte mehr.
