# Stage Zwei: Bresche, Klang und Haptik (19. Dezember 2026)

Arbeitsstand im selben Arbeitsbaum wie 1.1.49. **Nicht committet, nicht gepusht,
keine Version erhöht, keine Pakete gebaut oder veröffentlicht.** Die sechs
fremden uncommitteten Dateien anderer Sitzungen (`WS2PlayerEvade.cpp`,
`WS2ReleaseUiProof.cpp`, `WS2PlayerPawn.h`, `WS2Hud.cpp`,
`WS2InterfaceStyle.cpp`, `WS2Hud.h`) wurden nicht angefasst. Während der
Arbeit änderten andere Sitzungen zusätzlich `WS2PlayerController.cpp` und
`WS2Hud.cpp` weiter; diese Änderungen stammen nicht von mir. Der Arbeitsstand
umfasst zusätzlich die **sichtbare Bresche-Druckanzeige am Gegner** (Ring plus
kurzer Aufbau-Puls, netzwerkfähig) und die **Balance-Justierung der Schwelle
für schwache Gegner**. Der endgültige Build und der 173er-Testlauf entstanden
mit diesem parallelen Stand.

## 1. Neues Gameplay-System: Bresche und Splitter

Sustained direkter Beschuss baut auf der Deckung eines Gegners **Druck** auf.
Erreicht der Druck die Schwelle, bricht die Deckung: Der Gegner wird
**BRÜCHIG**, nimmt mehr Schaden und ist kurz betäubt. Stirbt ein brüchiger
Gegner, zersplittert er in die Nachbarschaft und baut dort Druck auf. Das
belohnt Zielwechsel, Fokusfeuer und Positioning statt reinem Dauerfeuer.

Reine Regeln in `Source/WS2Core/Public/WS2CombatDepth.h` (Namespace
`WS2CombatDepth`), damit Gameplay, Trace und Tests dieselben Werte nutzen.

### Werte

| Regel | Wert |
|---|---|
| Schwelle normal | `clamp(MaxHp * 0.32, 6, 240)` (`BrescheBaseFraction`, `BrescheMinThreshold`, `BrescheMaxBaseThreshold`) |
| Schwelle Elite | Basis × 1.55 |
| Schwelle Boss | Basis × 2.2 (Ergebnisbereich 6 bis 528) |
| Druck pro direktem Treffer | tatsächlich entzogene HP nach Rüstung/Schild/Markierung (kein Schildanteil, kein Overkill) |
| Krit-Druck | × 1.20 |
| Brüchig-Fenster | 4.0 s, HP-Schaden × 1.30 (nach Rüstung/Schild/Markierung; Schildabsorption bleibt unverstärkt) |
| Bruch-Betäubung | 0.35 s (nur Nicht-Bosse) |
| Druckverfall | ab 2.5 s ohne Treffer: 50 % der Schwelle pro Sekunde |
| Rebreak-Sperre | 2.0 s nach Ende des Brüchig-Fensters |
| Splitter-Radius | 170 Einheiten |
| Splitter-Druck | 35 % der Nachbar-Schwelle pro brüchigem Kill |
| Splitter-Betäubung | 0.15 s (nur Nicht-Bosse, ohne zusätzliche Kamera/Haptik) |
| Druckanzeige-Puls | 0.22 s (`PressurePulseSeconds`, rein visuell) |

### Balance-Entscheidung: schwache Gegner

Mit dem alten Floor 14 lag die Schwelle für schwache Gegner faktisch zu nah
am Tod: Bei `swarm` (18 HP) waren 14 Druck 77,8 % der HP; drei typische
Treffer zu je 30 % Max-HP brachen die Deckung erst im dritten Treffer, als nur
noch 10 % HP übrig waren, und der nächste Treffer tötete. Der Spieler sah das
Brüchig-Fenster dort praktisch nie. Der Floor sinkt deshalb von 14 auf **6**,
während die 32-%-Kurve und alle Elite-/Boss-Multiplikatoren unverändert
bleiben. Damit liegen alle vier schwachen Gegner aus `Content/Data/enemies.json`
auf derselben Kurve:

| Gegner | Max-HP | Schwelle alt (Floor 14) | Schwelle neu | Anteil neu |
|---|---:|---:|---:|---:|
| `swarm` | 18 | 14 (77,8 %) | 6 (Floor) | 33,3 % |
| `runner` | 24 | 14 (58,3 %) | 7,68 | 32,0 % |
| `flyer` | 28 | 14 (50,0 %) | 8,96 | 32,0 % |
| `exploder` | 35 | 14 (40,0 %) | 11,2 | 32,0 % |

Mit einem typischen Treffer zu 30 % Max-HP bricht die Deckung bei allen vier
Gegnern nun im zweiten Treffer, wenn noch 40 % HP übrig sind; der brüchige
Zustand mit ×1,30-Schaden (und ggf. Ketten-Splitter beim Tod) ist also
spürbar, bevor der Gegner stirbt. Die Wirkung selbst bleibt unverändert. Der
Test `WS2.Combat.Bresche.WeakThresholds` liest die HP aus der Datenbank und
belegt für alle vier IDs: Schwelle nahe 32 % (bzw. Floor 6), Bruch vor dem
tödlichen Treffer, Bruch beim zweiten 30-%-Treffer, mindestens 40 % Rest-HP am
Bruch und ausgeblendete Druckanzeige bei Brüchigkeit. Bosse bleiben bei der
Deckelung 240 × 2,2 = 528.

### Ablauf und Integration

- `FEnemy::Bresche` (`FBrescheState`) speichert Schwelle, Druck, Brüchig-Zeit,
  Trefferpause und Sperre. Initialisiert in `SpawnEnemy` und beim Boss-Spawn;
  `DamageEnemy` initialisiert nach, falls ein Gegner ohne Initialisierung
  getroffen wird.
- `UpdateEnemies` ruft `TickBresche` pro Gegner und Tick auf (Verfall, Ende des
  Fensters, Sperre).
- `DamageEnemy` multipliziert den Schaden bei Brüchigkeit mit 1.30 und baut nur
  für direkte Treffer (`!bPeriodic`, entzogene HP > 0, Shooter vorhanden) Druck
  auf; die Druckbasis ist der tatsächlich entzogene HP-Schaden (`RemovedHp`).
  Periodisches DoT (Feuer/Gift) und Arena-Hazard-Schaden bauen keinen Druck auf.
- `BreakBresche` setzt Brüchigkeit, Betäubung (Nicht-Bosse), Krit-Kamera-Impact,
  Krit-Hitstop und die Android-Haptik `BrescheBreak`; im 2D-Audio läuft
  `BrescheBreak` über `MulticastPlaySfx`.
- `KillEnemy` merkt sich vor dem Tod, ob ein Brüchig-Kill eines Nicht-Bosses
  durch einen Spieler vorliegt (kein Arena-Hazard). Auch ein tödlicher Treffer,
  der die Deckung im selben Treffer bricht, zählt als Brüchig-Kill; ein
  tödlicher Treffer unterhalb der Schwelle zersplittert nicht. Bei einem
  Brüchig-Kill erhalten lebende Nicht-Bosse im Radius 170 je 35 % ihrer
  Schwelle als Druck; sofort brechende Nachbarn werden mit `splash=1` markiert. Zusätzlich: `BrescheShatter`-SFX und
  Hitstop `EliteKill`. Bosse zersplittern nicht, können aber brüchig werden
  (ohne Betäubung).
- Status: Neues Bit 32 in `FEnemy::StatusFlags` / `FWS2NetEnemy::StatusFlags`
  (`EnemyStatusBrittle` im Crowd-Code). Das vorhandene Byte trägt das Bit ohne
  Layout-Änderung im LAN-Snapshot; der Client zeigt es über denselben
  Status-Ring wie Gift/Brand/Slow/Markierung/Betäubung.
- Trace: Mit `-ws2combattrace` schreibt `BreakBresche` `BRESCHE BREAK …` und
  `KillEnemy` `BRESCHE SHATTER …` (inkl. `splash`, `breaks`, `radius`).

### Sichtbarkeit

`WS2StatusGlyphs` hat einen sechsten Status `Brittle` mit Label `Brüchig`,
Signatur `shard:3` und drei Balken (offener Wedge mit diagonalem Riss).
`DrawEnemyStatus` führt nun sechs Ring-/Funken-/Glyphen-Ebenen:
brüchig nutzt einen hellen Lavendelring, warmweiße Funken und schnelle
elfenbeinfarbene Splitter, die um den Ring flackern. Die Glyphen sind jetzt
gleichmäßig über `StatusCount` verteilt.

**Druckanzeige (`DrawBreschePressure`):** `RenderEnemy` zeichnet sie auf Host,
Solo und Client für jeden Gegner mit Druck über die bestehenden
Instanz-Ebenen (`EnemyInstanceLayers`). Eine dunkle Stahlspur
(`BrescheTrackLayer`, 12 Segmente) sitzt in einer inneren Bahn unter dem ersten
Statusring. Beide Bahnen leiten sich aus demselben, getesteten Layout-Helfer
`WS2StatusGlyphs::PressureRingLayout(Radius)` ab: Der Statusring behält seine
bisherigen Maße, die Druckbahn bleibt mit festem Abstand (1,6 Einheiten) und
Bandbreite innen frei — auch bei großen Gegnern, Elites und Bossen (geprüfte
Radien 8 bis 60). Der warme Bernsteinbalken (`BrescheFillLayer`) wächst im
Uhrzeigersinn ab 12 Uhr mit dem Druck mit, inklusive teilweisem letztem
Segment und hellem Führungspunkt am Füllrand. Segmentaufteilung und Layout
sind reine, getestete Regeln in der Glyphen-Infrastruktur
(`WS2StatusGlyphs::PressureRingSegments` = 12,
`PressureSegmentCoverage(Fraction, Segment)`).

**Netzwerk und Puls:** Der Druckanteil wird als neues Byte
`FWS2NetEnemy::BreschePct` im bestehenden Gegner-Snapshot repliziert (0 = leer
oder brüchig, 1..255 = 0,4 %..100 %; `EncodePressurePct`/`DecodePressurePct`
und die Puls-/Layout-Helfer liegen in `WS2StatusGlyphs`, der reine Regelfaktor
`PressureFraction` in `WS2CombatDepth`). `StatusFlags` bleibt unverändert
(sechs Bits inklusive Bit 32 für Brüchig). Host und Solo nutzen den exakten
Bruchanteil direkt. Bei jedem Druckzuwachs ohne Bruch (direkter Treffer oder
Splitter-Splash) startet ein kurzer, nicht störender Puls von 0,22 s
(`WS2StatusGlyphs::PressurePulseSeconds`): Auf dem Server setzt `DamageEnemy` bzw. `KillEnemy`
`FEnemy::BrescheFeedback`, `UpdateEnemies` zählt es mit `TickPressurePulse`
herunter; auf dem Client erkennt `BeginClientEnemySnapshot` einen Anstieg von
`BreschePct` je Leben, merkt sich den lokalen Ablauf in
`ClientBreschePulseUntil` und räumt beides beim Retirement des Lebens auf.
`DrawBreschePressure` zeichnet dann vier helle Funken (`BreschePulseLayer`),
die vom Füllrand nach außen wandern, schrumpfen und verblassen. Der Puls ist
rein visuell und ändert kein Gameplay.

**Übergang zu Brüchig:** Beim Bruch setzt die Regel den Druck auf 0 und Bit 32
auf Brüchig; `DrawBreschePressure` blendet die Druckanzeige bei Brüchig-Flag
sofort aus (und `PressureFraction` liefert 0). Im selben Moment erscheint der
bestehende helle Lavendel-Statusring mit Glyphe `Brüchig`, schnellen Splittern,
Bruch-Stun, Kamera-Impact, Hitstop und `BrescheBreak`-Klang. So geht die
Bernstein-Druckanzeige sichtbar in den brüchigen Zustand über, ohne neue
HUD-Dateien oder fremde HUD-Änderungen anzufassen.

## 2. Klang-Schicht: 12 neue Paletten-Cues

`WS2Audio::ESfx` endet jetzt mit `BrescheShatter`. Die Cues werden vollständig
prozedural über die bestehende `WS2AudioPalette` erzeugt (ClipLevel,
RenderSample), haben stabile Trace-Namen in `SfxName` und eine Bus-Policy in
`WS2AudioMix::GetPolicy`. Kein neues Asset, keine Änderung am Weapon-Cue-Bereich.

| Cue | Trace-Name | Länge | Bus | Gain | Intervall | Priorität | Duck |
|---|---|---:|---|---:|---:|---:|---|
| `FlowStageUp` | `flow_stage_up` | 0.20 s | Feedback | -2.0 dB | 0.160 s | 58 | – |
| `ZugabeReady` | `zugabe_ready` | 0.54 s | Feedback | +0.5 dB | 0.200 s | 80 | – |
| `ZugabeSpent` | `zugabe_spent` | 0.36 s | Feedback | -0.5 dB | 0.200 s | 71 | – |
| `ContractChosen` | `contract_chosen` | 0.23 s | Feedback | -3.0 dB | 0.150 s | 45 | – |
| `ContractFulfilled` | `contract_fulfilled` | 0.48 s | Feedback | +0.5 dB | 0.200 s | 78 | – |
| `ContractFailed` | `contract_failed` | 0.34 s | Feedback | -2.5 dB | 0.200 s | 47 | – |
| `BountySpawn` | `bounty_spawn` | 0.44 s | Alert | +2.0 dB | 0.200 s | 86 | 0.25 s |
| `BountyKill` | `bounty_kill` | 0.38 s | Feedback | +0.5 dB | 0.150 s | 79 | – |
| `BountyMiss` | `bounty_miss` | 0.30 s | Feedback | -2.0 dB | 0.200 s | 49 | – |
| `ArenaKill` | `arena_kill` | 0.36 s | Feedback | +0.5 dB | 0.075 s | 73 | – |
| `BrescheBreak` | `bresche_break` | 0.32 s | Feedback | 0.0 dB | 0.085 s | 60 | – |
| `BrescheShatter` | `bresche_shatter` | 0.48 s | Feedback | +1.0 dB | 0.120 s | 74 | – |

Die bestehenden Voice-Limits (Combat 6, Feedback 5, Alert 3) und der
2D-/Listener-Pfad bleiben unverändert. Cues werden über die vorhandenen
Multicast-Wege gespielt (`AWS2GameState::MulticastSfx` bzw. Crowds
`MulticastPlaySfx`), damit LAN-Clients sie ebenfalls hören.

### Auslöser

- **Flow** (`WS2PlayerPawn::RegisterFlowKill`): Stufe 1/2 spielt `FlowStageUp`,
  Stufe 3 (`Zugabe bereit`) spielt `ZugabeReady` plus Haptik `FlowReady`.
  Die alten Ersatz-Cues `Pickup`/`LevelUp` für Flow-Stufen entfallen.
- **Zugabe** (`WS2PlayerPawn::ConsumeFlowZugabe`): spielt `ZugabeSpent`; die
  Haptik `ZugabeSpent` sendet der Zauber in `WS2HeroAbility.cpp`. Der
  bestehende Ability-Klang der Heldenfähigkeit bleibt.
- **Kopfgeld** (`WS2GameMode`): `SpawnBountyElite` → `BountySpawn`;
  `ExpireBounty` mit sichtbarem Toast und laufendem Run → `BountyMiss`;
  `OnEnemyKilled` → `BountyKill` bei rechtzeitigem Kill durch den Spieler,
  `BountyMiss` nur wenn das Kopfgeld beim Kill noch aktiv war (kein Doppel-Cue
  nach Ablauf).
- **Aufträge** (`WS2GameMode`): `SelectWaveContract` → `ContractChosen`;
  `NotifyPlayerDamaged` beim Scheitern von „Ohne Treffer“ → `ContractFailed`;
  `EvaluateWaveContractOnClear` → `ContractFulfilled` bzw. `ContractFailed`.
  Ein gescheiterter „Ohne Treffer“-Auftrag bekommt den Fehler-Cue nur einmal:
  beim auslösenden Treffer; der Wellenabschluss spielt ihn nicht erneut. Dort
  erscheint `ContractFailed` nur für Aufträge, die erst beim Wellenende
  scheitern. `OnEnemyKilled` → `ContractFulfilled`, wenn der Kopfgeld-Auftrag
  dort abgerechnet wird.
- **Arena-Kill** (`OnEnemyKilled`, Hazard und kein Boss) → `ArenaKill`.
- **Priorität in `OnEnemyKilled`**: Auftrag erfüllt > Kopfgeld-Kill >
  Arena-Kill > Kopfgeld verpasst, als reine Regel `WS2Audio::KillHighlightCue`
  in `WS2Audio.h` (Rückgabe `ESfx::Kill` bedeutet „kein Zusatz-Cue“). Sonst
  spielt der bestehende `Kill`-Cue weiter; es entsteht kein doppelter
  Zusatz-Cue.
- **Bresche** (`WS2Crowd`): `BreakBresche` → `BrescheBreak`; brüchiger Kill →
  `BrescheShatter`.

## 3. Haptik

`WS2Haptics::EEvent` hat drei neue Ereignisse vor `Count`:

| Ereignis | Dauer | Name | Auslöser |
|---|---:|---|---|
| `FlowReady` | 60 ms | `flow_ready` | Flow-Stufe 3 erreicht |
| `ZugabeSpent` | 50 ms | `zugabe_spent` | Zugabe verbraucht |
| `BrescheBreak` | 45 ms | `bresche_break` | Deckung eines Gegners bricht (nicht bei Splitter-Nachbrüchen) |

Ein Zauber mit Zugabe sendet genau einen Impuls: `ZugabeSpent` ersetzt den
normalen `Ability`-Impuls in `WS2HeroAbility.cpp`, damit der zweite RPC nicht
an der gemeinsamen 120-ms-Sperre verworfen wird. `ConsumeFlowZugabe` spielt
nur den `ZugabeSpent`-Klang. Die bestehende gemeinsame Sperre von 120 ms
(`MinIntervalSeconds`) und der Schalter in den Einstellungen gelten unverändert. Auf Windows/Desktop bleibt
`WS2Haptics::Trigger` ein No-op; die Tests prüfen Dauer und Namen.

## 4. Geänderte Dateien (eigener Beitrag)

Neu:

- `Source/WS2Core/Public/WS2CombatDepth.h`
- `Source/WS2Gameplay/Private/WS2StageTwoTest.cpp` (reine Bresche-Regeln)
- `Source/WS2Gameplay/Private/WS2BrescheCrowdTest.cpp` (Crowd-Integrationstest)
- `Source/WS2Gameplay/Private/WS2StageTwoAudioTest.cpp` (Cue-Palette und
  Kill-Highlight-Priorität)
- `Docs/Stage-Zwei-Bresche-und-Klang.md`

Geändert:

- `Source/WS2Gameplay/Private/WS2Crowd.cpp`, `Source/WS2Gameplay/Public/WS2Crowd.h`
- `Source/WS2Gameplay/Private/WS2EnemyMotionRender.cpp` (Client-Puls und
  Weitergabe von `BreschePct` an `RenderEnemy`)
- `Source/WS2Gameplay/Private/WS2GameMode.cpp`
- `Source/WS2Gameplay/Private/WS2PlayerPawn.cpp`,
  `Source/WS2Gameplay/Private/WS2HeroAbility.cpp`
- `Source/WS2Gameplay/Public/WS2Audio.h`, `Private/WS2Audio.cpp`,
  `Private/WS2AudioPalette.cpp`, `Private/WS2AudioMix.cpp`
- `Source/WS2Gameplay/Private/WS2Haptics.h`, `Private/WS2Haptics.cpp`
- `Source/WS2Gameplay/Private/WS2StatusGlyphs.h`, `Private/WS2StatusGlyphs.cpp`,
  `Private/WS2StatusGlyphTest.cpp`
- `Source/WS2Gameplay/Private/WS2VideoOptionsTest.cpp`
- `HANDOFF.md`

## 5. Prüfung

- **Editor-Build (endgültiger Stand):**
  `Build.bat WiesbadenSurvivors2Editor Win64 Development` → `Result: Succeeded`,
  `BUILD_RC=0` (Log: `Build/build_bresche_ui_editor2.log`).
- **Automatisierungstests, voller WS2-Lauf (endgültiger Stand):**
  `UnrealEditor-Cmd.exe … -NullRHI -ExecCmds="Automation RunTests WS2" -TestExit="Automation Test Queue Empty"`
  → **173 Tests, 173 `Success`, 0 Fehlschläge**, `Automation Test Queue Empty`,
  `TEST_RC=0` (Log: `Build/automation_bresche_ui_full2.log`). Darunter alle
  172 Tests des vorherigen Stage-Zwei-Stands und die neuen unten genannten
  Prüfungen.
- **Neue und erweiterte Tests in diesem Lauf:**
  - `WS2.Combat.Bresche.BreakAndShatter`: reine Regeln (Schwellen inkl.
    Runner 7,68, Floor 6, Boss-Kappe 528, Krit-Druck, Bruch, 4-s-Fenster,
    Verfall, Rebreak-Sperre, Splitteranteil, Schwelle 0) sowie Druckanzeige
    (`PressureFraction`, Byte-Kodierung 0/64/128/255, monoton, kleiner
    positiver Druck nie 0, `DecodePressurePct`, Puls-Envelope und -Abbau,
    ausgeblendeter Ring bei Brüchigkeit).
  - `WS2.Combat.Bresche.WeakThresholds` (neu): Balance-Beleg für
    `swarm`/`runner`/`flyer`/`exploder` aus `Content/Data/enemies.json`
    (Schwelle ≤ 35 % Max-HP bzw. ≥ 32 %/Floor, Bruch vor dem tödlichen
    Treffer, Bruch beim zweiten 30-%-Treffer, ≥ 40 % Rest-HP am Bruch,
    ×1,30 aktiv, Druckanzeige bei Brüchigkeit 0).
  - `WS2.Combat.Bresche.CrowdIntegration`: echter Pfad über
    `AWS2Crowd::DamageEnemy` und `KillEnemy` in einer Testwelt — Druck aus
    tatsächlich entzogenen HP, Bruch bei Schwelle, 0,35-s-Stun für Nicht-Bosse,
    ×1,30 bei Brüchigkeit, Boss wird brüchig und nimmt ×1,30, aber ohne Stun
    und ohne Splitter beim Tod, DoT und Treffer ohne Shooter bauen keinen
    Druck auf, Ketten-Splitter im Radius 170 mit 0,15-s-Stun und ohne
    HP-Schaden, Gegner außerhalb des Radius unverändert, nicht-brüchiger Tod
    (Schwelle über tödlichem Schaden) ohne Splitter. Zusätzlich Druckanzeige:
    Puls bei Druckzuwachs, `BreschePct` im Snapshot (halb = 128, nach Bruch 0)
    samt Brittle-Bit 32, Splitter-Nachbar 0 + Bit 32, unberührter Nachbar 128,
    Client-Puls-Erkennung bei steigendem Byte, kein Puls bei fallendem/leerem
    Byte und Aufräumen beim Retirement. Direkter Zeichenpfad-Test für
    `DrawBreschePressure` mit drei Test-Ebenen: 12 Spur-Segmente, bei halbem
    Druck 6 Füllbalken + Führungspunkt, 4 Pulsfunken, bei 25 % Führungspunkt
    auf Bildschirm rechts (Uhrzeigersinn), keine Instanzen bei Druck 0 oder
    Brüchig-Flag.
  - `WS2.Audio.StageTwo.CuePalette`: 12 neue Cues, je 3 unterscheidbare
    Varianten mit hörbarem Pegel unter 0,7 s, stabile Trace-Namen, keine
    Weapon-Cues; Prioritätsregel `KillHighlightCue` (Auftrag erfüllt >
    Kopfgeld-Kill > Arena-Kill > Kopfgeld verpasst > regulärer Kill-Cue).
  - `WS2.Audio.FullCoverage`: alle Cues inklusive der 12 neuen.
  - `WS2.Combat.StatusGlyphs.Shapes`: sechs Glyphen inklusive `Brüchig`
    (`shard:3`, Label, Geometrie), Druckring mit 12 Segmenten
    (`PressureRingSegments`, leere/halbe/knapp volle Füllung, teilweises
    letztes Segment, Summe = Füllgrad, Monotonie, ungültige Indizes 0) sowie
    gemeinsames Ringlayout (`PressureRingLayout`: Statusring-Maße unverändert,
    Druckband überlappt den Statusring nicht für Radien 8 bis 60, 0/negativer
    Radius).
  - Bestehender Haptik-Test in `WS2VideoOptionsTest.cpp` um Dauern und Namen
    der drei neuen Ereignisse erweitert.
- **Zwischenläufe und Korrekturen:** Die erste Fassung hatte 170/171 Erfolge;
  der Fehlschlag war eine falsche Testannahme (35 % von 40 sind 14, zwei
  Splashes ab 0 ergeben 28, nicht 40). Im Integrationstest zeigte sich, dass
  ein tödlicher Treffer, der die Schwelle im selben Treffer erreicht, korrekt
  als Bruch und Splitter zählt; der Testfall „nicht brüchig getötet“ nutzt
  deshalb eine Schwelle oberhalb des tödlichen Schadens. Ein
  Compilefehler im Test (privater `Enemies`-Zugriff) wurde über die übliche
  Friend-Freigabe in `WS2Crowd.h` gelöst.
- **Audit-Nachbesserungen (einmalige Abschlussprüfung, danach keine weitere
  Auditrunde):**
  - Doppelter `ContractFailed`-Cue bei „Ohne Treffer“ behoben: Der Cue kommt
    nur beim auslösenden Treffer; der Wellenabschluss sendet ihn nur für
    Aufträge, die erst dort scheitern.
  - `ZugabeSpent` verdrängt nicht mehr die Ability-Haptik: Ein Zauber mit
    Zugabe sendet genau einen Impuls (`ZugabeSpent` statt `Ability`).
  - Tote Grenze (`clamp` 10..640) und ungenutzte Helfer entfernt; Druckbasis
    ist `RemovedHp` statt des Brutto-Schadens (kein Overkill, kein
    Schildabsorptionsanteil).
  - `KillHighlightCue` als reine, getestete Regel ergänzt; doppelter
    `if (NetState)`-Block in `SelectWaveContract` zusammengeführt.
  - Testdateien getrennt (reine Regeln, Crowd-Integration, Audio) und
    fachfremde Prüfungen in die bestehenden Glyphen-/Haptik-Tests verschoben.
- **Audit-Nachbesserungen der Druckanzeige/Balance (einmalige Prüfung, danach
  keine weitere Auditrunde):**
  - Überlappung der Druckbahn mit dem Statusring bei großen Gegnern (ab
    Radius ≈ 21) behoben: gemeinsamer Layout-Helfer `PressureRingLayout` in
    `WS2StatusGlyphs`, Statusring-Maße unverändert, fester Abstand 1,6;
    Überlappungsfreiheit für Radien 8 bis 60 getestet.
  - Füllrichtung im Code auf Uhrzeigersinn ab 12 Uhr korrigiert (vorher lief
    der steigende Winkel gegen den Uhrzeigersinn); Doku und Kommentar stimmen
    jetzt mit dem Code überein.
  - Präsentations-/Netzhelfer (Byte-Kodierung, Puls, Layout) aus dem
    Core-Regelheader `WS2CombatDepth.h` in die Glyphen-Infrastruktur
    `WS2StatusGlyphs` verschoben; `TickPressurePulse` gibt keinen toten Wert
    mehr zurück.
  - Direkter Zeichenpfad-Test für `DrawBreschePressure` ergänzt (Ebenen-Ausgabe
    für Spur/Füllung/Führungspunkt/Pulsfunken, Füllrichtung, keine Instanzen
    bei leerem Druck oder Brüchig-Flag); er läuft jetzt über die echten
    Gegner-Radien (schwache Gegner, Elite, Bossen aus `Content/Data`).)
- `python Tools/check_cpp_balance.py` → `balanced`; `git diff --check` ohne
  Befund (nur Git-Zeilenendehinweise LF/CRLF).
- **Nicht geprüft:** kein Playtest, kein Anhören der neuen Cues (nur
  Synthese-/Coverage-Tests, keine Lautstärke-/Mischbewertung), keine
  Android-Geräteprüfung (Haptik, Audio, Leistung), kein LAN-Test mit zwei
  Clients. Die Druckanzeige ist regel-, snapshot- und client-pulsgetestet und
  kompiliert; der direkte Zeichenpfad-Test und die gemeinsame Layout-Prüfung
  decken jetzt die echten Gegner-Radien (schwache Gegner, Elite, Bossen)
  ab. Sie ist nicht im laufenden Spiel visuell begutachtet (kein
  Screenshot, keine Lesbarkeits-/Überlappungsprüfung im Getümmel, kein
  Render-/Leistungstest der drei zusätzlichen Instanz-Ebenen). Die Werte sind
  regel-, integrier- und bausteingetestet, nicht im Spiel gefühlt oder gehört
  gemessen.

## 6. Offene Punkte und nächste AAA-Ideen

1. **Bresche-Auftrag und Boss-Deckungsphasen:** Ein eigener Wellenauftrag
   („Deckung brechen“) und Boss-Phasen mit eigener Bresche-Schwelle wären
   naheliegende Erweiterungen; der Auftrag braucht einen dritten HUD-Knopf.
2. **Perfect-Evade-Konter:** Ein Konter, der Bresche-Druck verstärkt, passt
   thematisch, liegt aber in `WS2PlayerEvade.cpp` (fremd geändert) und wurde
   deshalb nicht angefasst.
3. **Gesampelte SFX statt Paletten-Synthese:** `ELEVENLABS_API_KEY` ist in
   dieser Umgebung nicht gesetzt; eine ElevenLabs-Suche lieferte keine
   anbindbare Option. Mit eigenem Key lassen sich die 12 Cues als
   `sound-effects`-Assets erzeugen und später gegen die Paletten-Cues tauschen;
   die Cue-Namen und Multicast-Wege sind dafür bereits getrennt.
4. **Geräteabnahme:** Android-Haptik (`FlowReady`, `ZugabeSpent`,
   `BrescheBreak`), Lautstärke der neuen Cues im Getümmel sowie LAN-Sichtbarkeit
   von Bit 32 und `BreschePct` auf zwei Geräten sind offen.
5. **Skill-Recherche (`/find-skills`):** `npx skills find` fand
   `jeffallan/claude-skills@game-developer` (7.7K Installationen, bereits als
   Skill-Text in dieser Sitzung), für Audio
   `playableintelligence/game-creator@add-audio` (1.2K),
   `donchitos/claude-code-game-studios@team-audio` (930) und
   `curiositech/some_claude_skills@sound-engineer` (390). Unreal-spezifische
   Treffer lagen nur bei 1 Installation und wurden daher nicht empfohlen.
   Nichts wurde installiert; die vorhandenen Installationsbefehle lauten z. B.
   `npx skills add jeffallan/claude-skills@game-developer` und
   `npx skills add playableintelligence/game-creator@add-audio`.
