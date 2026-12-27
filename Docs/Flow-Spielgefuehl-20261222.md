# Flow-Spielgefühl (22. Dezember 2026)

Auftrag „Gameplay, Grafik und Spielspaß verbessern“: Das bestehende
Flow-System (schnelle Kills → Stufe 1–3 → freie Zugabe) meldet sich jetzt in
allen drei Bereichen. Die Balance bleibt unverändert; `Content/Data/bosses.json`,
`Content/Data/weapons.json` und `Content/Data/fusion_recipes.json` wurden nicht
angefasst. Es gibt keine neuen Binär-Assets. Ein anschließender Review-Durchgang
hat die Design- und Beleglücken geschlossen (eine Quelle je Regel, gemeinsamer
Bodenbalken-Baukasten, Laufzeit-Check für innen/außen am Magneten), ohne das
sichtbare Verhalten zu ändern.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2FlowFeel.h` und `WS2FlowFeel.cpp` sind die einzige
Quelle für Magnet, Bodenaura und Callout. Die Aura-Tabelle (`FAuraStyle`)
steuert jetzt die komplette Geometrie: Sichtbarkeit, Akzent- und
Konturfarbe, Bodenhöhe, Radius, Bogenzahl, Bogenlücke, Balken je Bogen,
Balkenbreite und -höhe, Überlappung, Konturverbreiterung und -zversatz,
Kronen-Balken (Anzahl, Innen-/Außenradius, Breite, Z, Höhe, Winkelversatz),
Drehgeschwindigkeit und Puls. `AWS2PlayerPawn.cpp` enthält keine eigenen
Aura-Maße mehr. Es gibt keine neuen Gameplay-Regeln: Schaden, Abklingzeiten,
Kosten und Belohnungen bleiben gleich.

| Stufe | Magnetradius | Magnetgeschwindigkeit | Bodenaura (aus `AuraStyle`) | Callout |
| --- | --- | --- | --- | --- |
| 0 | 330 | 900 | keine (Standardzeile, unsichtbar) | – |
| 1 | 395 | 990 | 3 Bögen, Lücke 0,46 rad, 5 Balken/Bogen, Radius 66, Breite 3,8, Blau (0,42/0,78/1,00), Puls 4 % bei 1,6 Hz | `IM FLUSS · STUFE 1/3` |
| 2 | 460 | 1.080 | 6 Bögen, Lücke 0,30 rad, 4 Balken/Bogen, Radius 76, Breite 4,6, Violett (0,70/0,46/1,00), Puls 7 % bei 2,0 Hz | `IM FLUSS · STUFE 2/3` |
| 3 | 525 | 1.170 | 1 Bogen ohne Lücke (Vollring), 18 Balken, Radius 86, Breite 5,4, Magenta (1,00/0,45/0,82), dazu 4 Kronen-Balken (Radius +9 bis +25, Breite 5,0, Z 0,03, Höhe 0,10, Versatz π/4), Puls 14 % bei 2,4 Hz | keiner; das vorhandene Zugabe-Banner übernimmt |

Seit 1.1.73 kommen die drei Stufenfarben aus `WS2GroundMarkers`
(`FlowStage1`–`FlowStage3`): Blau, Violett und Magenta. Die übrigen Aura-Maße
unten sind unverändert.

Gemeinsame Aura-Werte aller sichtbaren Stufen: Balkenhöhe 0,035, Überlappung
0,08 der Bogenstufe, Konturfarbe (0,015/0,02/0,03), Kontur +2,4 breiter und
0,04 tiefer als der Akzentbalken, Boden-Z 8,2, Drehung 0,35 rad/s.

`MaxStage` ist ein Alias auf `WS2StageOne::MaxFlowStage` (einzige Quelle für
die Stufenzahl), der Callout-Bereich kommt aus `CalloutFirstStage = 1` und
`CalloutLastStage = MaxStage - 1`; `IsCalloutStage` prüft nur diesen Bereich.
Zwei `static_assert` in `WS2FlowFeel.cpp` sichern beides beim Bauen ab.
Die Aktivregel des Callouts steht einmal in `WS2FlowFeel::IsCalloutActive`
(lokaler Controller, laufende Welle, kein Shop, kein Niedergang, Ergebnis
`InProgress`). Der Controller ruft sie auf, das HUD liest nur den Timer.

Die Callout-Unterzeile lautet `Kette %d · noch %d bis ZUGABE` (Ziel ist die
bestehende Schwelle 15), Dauer 1,4 s, Einblenden 0,12 s, Ausblenden 0,35 s,
Deckkraft 0,95. Mit „Weniger Blitze“ sinkt die Pulsstärke auf 35 %, die
Callout-Deckkraft auf höchstens 0,72; der Callout bleibt sichtbar.

## Gameplay: Magnet wächst mit dem Flow

`AWS2Crowd::UpdatePickups` zieht Material-Pickups mit
`WS2FlowFeel::PickupMagnetRadius(FlowStage)` und
`WS2FlowFeel::PickupMagnetSpeed(FlowStage)` des nächstgelegenen Spielers an.
Die Aufnahmedistanz (55) bleibt gleich. Die Wirtschaft ändert sich nicht:
Nicht eingesammelte Pickups werden weiterhin beim Ablauf über
`PreserveExpiredPickup` dem nächsten Spieler gutgeschrieben und bei
Wellenabschluss ausgezahlt. Der Laufzeit-Test `WS2.Combat.WavePickup.FlowMagnet`
belegt mit echtem `AWS2Crowd::UpdatePickups`: Stufe 0 zieht einen Drop bei 300
(innerhalb des verbreiterten Radius 330, früher außerhalb von 280) ein und
bezahlt ihn; ein Drop bei 360 (außerhalb) bleibt bis kurz vor Ablauf liegen,
verschwindet dann ohne Auszahlung und wird erst bei Wellenabschluss
gutgeschrieben; ein Drop bei 500 bleibt auf Stufe 0 liegen und wird auf
Stufe 3 (Radius 525, Tempo 1.170) ohne Ablauf eingesammelt.
`WS2.Combat.WavePickup.Expiry` setzt seine Ablauf-Pickups auf
`PickupMagnetRadius(0) + 30` (360 statt 300), damit sie außerhalb des größeren
Magneten liegen und weiterhin echte Abläufe prüfen.

## Grafik: Bodenaura um den Helden

`AWS2PlayerPawn` legt beim ersten Bedarf zwei `UInstancedStaticMeshComponent`s
an (`FlowAuraOutline` dunkle Kontur, `FlowAuraAccent` Akzentfarbe; Basiswürfel
`/Engine/BasicShapes/Cube`, Material `/Game/Art/M_WS2Color` mit MID-Parameter
`Color`). `UpdateFlowAura` läuft direkt nach `UpdateFlowLight` in
`AWS2PlayerPawn::Tick`, setzt beide Ebenen auf `Style.GroundZ` und rendert
die Stufe ausschließlich aus `WS2FlowFeel::AuraStyle` (Bögen, Balken,
Kronen-Balken, Puls über `AuraPulse`); bei jedem Stufenwechsel werden Akzent-
und Konturfarbe aus der aktiven Tabellenzeile in die beiden MIDs geschrieben. Die Geometrie kommt aus dem neuen
gemeinsamen Bodenbalken-Baukasten `Source/WS2Gameplay/Public/WS2GroundBars.h`
und `WS2GroundBars.cpp` (`CreateMesh`, `FlushMesh`, `Polar`, `Segment`,
`AddBar`, `AddArc`); `WS2CoopSignalsRender.cpp` nutzt denselben Baukasten
statt seiner früheren eigenen Kopien (Standardwerte 2,6/0,05 entsprechen den
Koop-Signalen, die Flow-Tabelle übergibt 2,4/0,04). Die Aura folgt dem Helden,
rotiert mit `Style.RotationSpeed` und ist ausgeblendet, wenn der Spieler
liegt, der Shop offen ist, keine Welle läuft, das Run-Ergebnis feststeht oder
der Prozess ein Dedicated Server ist. Beim Ausblenden werden die Instanzen
geleert und die Stufe zurückgesetzt.

## Spaß/HUD: kurzer Callout bei Stufe 1 und 2

`AWS2PlayerController` führt den lokalen Zustandsautomaten
`WS2FlowFeel::FCalloutState FlowCallout` in `RefreshHudState()` mit der
Kettenlänge des lokalen Pawns (`GetFlowChainKills()`) und Echtzeit-Delta
(`FApp::GetDeltaTime()`, max. 0,25 s). Hitstop und Proof-Zeitlupe dehnen den
Callout damit nicht. Die Aktivregel liegt nur an dieser einen Stelle:
Der Controller ruft `WS2FlowFeel::IsCalloutActive(...)` mit
`IsLocalController()`, `Outcome == InProgress`, `bWaveActive`, `!bShopOpen`
und `!bPlayerDown` auf und übergibt das Ergebnis an
`AdvanceCallout(..., bActive)`; bei `false` leert `AdvanceCallout`
`FlowCalloutTime`, Text und Unterzeile. Ein
Stufenaufstieg startet den Callout neu, ein Aufstieg auf Stufe 3 leert ihn
(Banner `DEINE ZUGABE IST BEREIT` erscheint ohnehin), ein Stufenabfall (auch
2 → 1) leert ihn sofort. `SWS2Hud::FlowCalloutVisible()` prüft nur noch
`FlowCalloutTime > 0` und vorhandenen Text und wiederholt keine der
Controller-Bedingungen. Die Felder `FlowChainKills`, `FlowCalloutText`,
`FlowCalloutSubline`, `FlowCalloutColor`, `FlowCalloutTime` und
`FlowCalloutDuration` liegen in `FWS2RunState` und werden von
`BuildHudState` zurückgesetzt. `SWS2Hud` zeigt die Karte oben mittig zwischen
Koop-Signal-Banner und Arena-Intro (dunkler Rahmen mit Akzentstreifen, Titel
und Unterzeile, `HitTestInvisible`/`Collapsed`). `FlowChainKills` ist
`UPROPERTY(Replicated)` mit `DOREPLIFETIME` neben `FlowStage` und
`FlowProgress`, damit auch LAN- und Relay-Clients die echte Kette
(`Kette n · noch x bis ZUGABE`) statt `Kette 0` anzeigen.

## Tests und Belege

- `WS2.Combat.Flow.FeelRulesAndCallout`: gemeinsame Stufenzahl und
  Callout-Bereich, Wahrheitstabelle für `IsCalloutActive` (lokal/laufend ohne
  Shop/Niedergang aktiv; Shop, Niedergang, inaktive Welle, beendeter Run und
  Nicht-Host jeweils inaktiv), Magnet-Tabelle sowie Aura-Tabelle inklusive
  gepinnter Altwerte (Radius 66/76/86, Lücken 0,46/0,30, Segmente 5/4/18,
  Breiten 3,8/4,6/5,4, Farben, Boden 8,2, Kontur 0,015/0,02/0,03 mit +2,4 und
  −0,04, Balkenhöhe 0,035, Überlappung 0,08, Drehung 0,35, Kronen-Balken
  9/25/5,0/Z 0,03/Höhe 0,10/Versatz π/4, Puls 0,04/1,6 · 0,07/2,0 ·
  0,14/2,4), Puls mit/ohne „Wenige Blitze“, Callout-Texte, Hüllkurven,
  Zustandsautomat (Aufstieg, Verbleib, Ablauf, Stufe 3, Sprung, Abfall 2 → 1,
  Inaktivität, neuer Run), `CPF_Net`-Prüfung für `FlowChainKills` sowie
  `SWS2Hud` auf Desktop und Touch: sichtbar bei Timer > 0 und auch dann,
  wenn Shop-/Niedergang-Flags im HUD-Zustand gesetzt sind (das HUD prüft nur
  `FlowCalloutTime`), versteckt bei geleertem Timer, ReduceFlash-Deckkraft.
- `WS2.Combat.Flow.FeelWorldAura`: echte Testwelt mit `AWS2GameState` und
  `AWS2PlayerPawn`; prüft, dass ohne Welle/auf Stufe 0 keine Aura entsteht,
  die Balkenzahl je Stufe gleich `ArcCount * SegmentsPerArc` (plus
  `CrownPips` auf Stufe 3) aus der Tabelle ist, Boden-Z gleich
  `AuraStyle.GroundZ`, Akzent- und Kontur-Materialfarbe auf allen drei Stufen
  gleich den Tabellenwerten, Balkenbreite, Konturverbreiterung,
  Kontur-Zversatz, Balkenhöhe und Kronen-Balkenbreite (aus den
  Instanz-Transformationen) gleich den Tabellenwerten, Position am Pawn sowie
  Ausblenden in Shop und Niederlage.
- `WS2.Combat.WavePickup.FlowMagnet`: Laufzeit-Check mit echtem
  `AWS2Crowd::UpdatePickups` für den verbreiterten Magnetradius (Drop bei 300
  wird auf Stufe 0 gezogen und bezahlt), das Ablaufen außerhalb (Drop bei 360
  bleibt bis kurz vor Ablauf, läuft dann ohne Auszahlung ab und wird erst
  bei Wellenabschluss gutgeschrieben) und den Stufenunterschied (Drop bei 500
  bleibt auf Stufe 0 liegen, wird auf Stufe 3 gezogen).
- `WS2.Combat.WavePickup.Expiry` wurde auf Ablageplätze `PickupMagnetRadius(0)
  + 30` (360 statt 300) umgestellt, damit die Ablauf-Pfade trotz größerem
  Grundmagneten weiterhin echte Abläufe prüfen.
- `WS2.Feel.CoopSignals.*` (unverändert) deckt den mitgenutzten
  `WS2GroundBars`-Baukasten über die echten Koop-Signal-Cues ab.
- Ergebnis: Editor-Build `Result: Succeeded` (`Build/p14_build.log`);
  vollständige Automation `WS2.` **208/208 Success**, 0 Fehlschläge
  (`Build/p14_auto_full.log`, inklusive `FeelRulesAndCallout`,
  `FeelWorldAura`, `WavePickup.FlowMagnet`, `WavePickup.Expiry` und der
  Koop-Signal-Tests); Python `Ran 434 tests ... OK (skipped=2)`
  (`Build/p14_python_tests.log`); `check_download_size.py` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655 budget_bytes=350000000
  headroom_bytes=26689345`; `git diff --check` sauber (nur CRLF-Hinweise);
  `bosses.json`, `weapons.json`, `fusion_recipes.json` unverändert.
- Sicht-Belege (Endstand `Build/p14_build.log`): `stageone`-Proof lief auf
  Desktop (1920×1080, PID 15444) und Touch (1280×720,
  `-ws2touchcontrols -ws2mobilehudproof`, PID 30688) mit je eigenem
  `-UserDir` und leerem Trace vor dem Lauf; beide enden mit
  `STAGE ONE HUD PROOF DONE result=PASS fails=0` (die letzte Trace-Zeile ist
danach das reguläre `LOGOUT WS2PlayerController_0`). Die Prüfungen
  `flow_callout1`, `flow_callout1_sub`, `flow_callout2`, `flow_callout2_sub`
  und `flow_callout3_hidden` sind alle `pass=1`. Desktop: Callout bei
  (861,5 / 20) bzw. (860 / 20), Touch bei (541 / 8) bzw. (539,5 / 8),
  jeweils `inside=1 fits=1`. Die drei Screenshots je Gerät wurden am
  22. Dezember 2026 per Auge geprüft; seit 1.1.73 lauten die Stufenfarben
  Blau, Violett und Magenta (Stufe 3 mit Zugabe-Banner):
  Aura liegt wie zuvor am Boden um den Helden, Kontur hebt sie vom Pflaster
  ab, Callout überdeckt keine andere Karte.
- Belege: `Docs/evidence/flow-spielgefuehl-20261222/INDEX.md`.

## Grenzen

- Keine echte Android-Hardware und kein Gamepad-Lauf in dieser Runde; der
  Touch-Beleg ist der Offscreen-Desktop-Renderer mit Touch-HUD.
- Die Aura ist reine Anzeige (keine Kollision, kein Schatten); auf Geräten
  mit sehr niedriger Effektdichte bleibt sie bewusst schlicht (maximal 24
  Balken je Ebene).
- Die Mobilescreenshots zeigen im Proof-Zustand weiterhin die großen
  Kopfgeld-/Elite-Karten über der Spielfigur; das ist die bestehende
  Mobile-Layoutlage des Proofs und nicht durch diese Änderung entstanden.
- Die Koop-Signale in `WS2CoopSignalsRender.cpp` behalten ihre eigenen
  Konstanten für Boden-Z 8,1 und Balkenstärke 0,035; nur die
  Balkengeometrie (Segment, Polar, Bogen, Kontur, Flush, Mesh-Anlage) ist
  geteilt.
