# Arena-Atmosphäre (22. Dezember 2026)

Punkt 5 der Ausbaurangfolge ist umgesetzt: Die sieben Arenen unterscheiden
sich deutlicher über Atmosphäre, Lichtstimmung, Bewegung und Klang und sind
dadurch besser wiedererkennbar. Die Balance bleibt unverändert;
`Content/Data/bosses.json`, `Content/Data/weapons.json` und
`Content/Data/fusion_recipes.json` wurden nicht angefasst. Es gibt keine
neuen Binär-Assets; die Welt-Motive nutzen `/Engine/BasicShapes/Sphere` mit
`/Game/Art/M_WS2Color`.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2ArenaAtmosphere.h` und `WS2ArenaAtmosphere.cpp`
enthalten die einzige Präsentationstabelle in der Reihenfolge von
`arenas.json` (`Validate()` prüft Reihenfolge, Slot-/Motiv-Zuordnung,
eindeutige IDs/Labels/Taglines/Cue-Namen/Motive, Cue-Präfix `arena_mood_`,
Wertebereiche, Helligkeit und Mindestabstände von Akzent-, Motiv-, Dunst- und
Schattenfarben):

| Arena | Label | Tagline | Motiv | Motes | Akzent |
| --- | --- | --- | --- | --- | --- |
| `kurpark` | Brunnennebel | Morgennebel über Rasen und Brunnen | `Pollen` | 36 | `#5dff9b` |
| `innenstadt` | Fassadenlicht | Warmes Licht zwischen Gründerzeitfassaden | `WindowGlow` | 30 | `#ffe27a` |
| `schlachthof` | Kesseldampf | Dampf, Glut und rote Hallen | `SteamEmbers` | 40 | `#ff6a3d` |
| `labor` | Röhrenflackern | Kalte Schleusen und flackernde Röhren | `LabSparks` | 32 | `#a06bff` |
| `rheinufer` | Uferwind | Salzige Gischt und ferne Kräne | `RiverMist` | 28 | `#39e6ff` |
| `warmerdamm` | Abendgold | Goldenes Licht über der Promenade | `EveningGold` | 34 | `#ffd23e` |
| `neroberg` | Rosenwind | Rosenblüten über dunstiger Höhe | `SummitPetals` | 32 | `#ff2e88` |

Die Akzentfarben sind die direkten RGB/255-Werte der `accent`-Hexwerte aus
`arenas.json` (dieselbe Umrechnung wie beim Ground-Tint in `WS2Arena.cpp`).
Jede Arena hat zusätzlich eigene Motiv-, Dunst- und Schattenfarben, eine
eine Dunstdichte und eine Schattenfarbe (die Schattendichte ist fest 0,20),
Motengröße, Driftweite, Basishöhe/Streuung und eine gemeinsame Intro-Dauer
von 4,6 s. Helfer: `Find`, `FindOrFallback` (fällt auf `kurpark` zurück),
`IndexFor`, `MotifKey`, `BuildMoodLine` (`Label · Tagline`),
`BuildLobbyMoodLine` (Zeile zur gewählten Arena-ID bzw. leer),
`BuildIntroTitle` (`Arena-Name · Label`, auch vom HUD genutzt) und
`IntroOpacity` (Fade-in 0,35 s, Fade-out 0,65 s, Deckkraftdeckel 0,90 bei
„Weniger Blitze“).

## Welt-Atmosphäre

`Source/WS2Gameplay/Private/WS2ArenaMoodRender.cpp` legt über
`AWS2Arena::BuildArenaMood` eine instanzierte Ebene `ArenaMoodMotes` an
(keine Kollision, keine Navigation, keine Gameplay-Blöcke, keine Gefahren).
Die Anker werden deterministisch aus `FWS2Rng(StrCrc32(Id + "_mood"))`
innerhalb der Arenafläche erzeugt; die sieben Motive bewegen dieselben Motes
unterschiedlich:

- **Pollen:** langsames Schweben und sanftes Pulsieren in der Höhe.
- **WindowGlow:** horizontales Wandern flacher, warmscheinender Scheiben.
- **SteamEmbers:** aufsteigende Glut mit senkrechtem Flackern und Schrumpfen.
- **LabSparks:** sprunghafte Funken in diskreten Schritten mit Flackern.
- **RiverMist:** weite, langsame Nebelschwaden in Bodennähe.
- **EveningGold:** goldene Glühpunkte mit wellenförmigem Aufleuchten.
- **SummitPetals:** fallende, seitlich treibende und drehende Blütenblätter.

`AnimateArenaMood(double)` läuft innerhalb des bestehenden 30-Hz-Throttles
von `AnimateAtmosphere`, bricht ohne Motes sofort ab, begrenzt die Zeit auf
3600 s und aktualisiert die vorab reservierten Transform-Arrays per
`BatchUpdateInstancesTransforms` ohne Allokationen im Leerlauf. „Weniger
Blitze“ dämpft bei den flackernden Motiven (`SteamEmbers`, `LabSparks`,
`EveningGold`) Flackern, Sprungweite bzw. Aufleuchten; die ruhigen Motive
bleiben unverändert und alle Motes bleiben sichtbar. `BuildAtmosphere` ruft
`BuildArenaMood()` auf und tönt die vorhandenen Wolken (`RimClouds` /
`CloudShadows`) mit Dunst-/Schattenfarbe und Dunstdichte der Arena; das
Labor bleibt wie bisher wolkenlos. Legacy-Layout
(`-ws2legacyarenalayout`) und Dedicated-Server überspringen die Mood-Ebene.
Der Trace-Eintrag `ARENA MOOD arena=… label=… motif=… motes=… haze=…` belegt
Aufbau und Wolkenstatus.

## Auslösepfade, HUD und Lobby

- **SpawnWorld:** `AWS2GameMode::SpawnWorld` setzt `ArenaMoodLabel`,
  `ArenaMoodTagline`, `ArenaMoodColor` und `ArenaIntroDuration` aus
  `FindOrFallback(ArenaDef->Id)`.
- **StartRun:** setzt dieselben Felder, lädt `ArenaIntroTime =
  IntroDuration` und sendet `AWS2GameState::MulticastArenaIntro(Mood.Slot)`
  (Reliable, NetMulticast; validiert Slot 0..6, spielt lokal
  `WS2Audio::ArenaMoodCue(Slot)`, Dedicated-Server bleiben stumm). Die
  gemeinsamen Zustandsfelder setzt `ApplyArenaMoodState` in SpawnWorld und
  StartRun.
- **Laufzeit:** `UpdateState` zählt `ArenaIntroTime` herunter;
  `UpdateNetState` kopiert alle fünf Felder in den replizierten
  `AWS2GameState` (`ArenaMoodLabel`, `ArenaMoodTagline`, `ArenaMoodColor`,
  `ArenaIntroTime`, `ArenaIntroDuration`; alle fünf Felder sind in
  `GetLifetimeReplicatedProps` registriert). `BuildHudState` übernimmt sie und
  füllt bei leerem Label aus der replizierten `ArenaId` nach.
- **HUD:** Die Wellenkarte zeigt dauerhaft unter dem Arena-Namen das
  Mood-Label (z. B. `Brunnennebel`) in Akzentfarbe. Beim Run-Start erscheint
  im oberen Stapel über der Wellenkarte eine Intro-Karte mit Akzentstreifen,
  Titel `Arena-Name · Label`, Tagline und Fade über `IntroOpacity`; sie
  verschwindet bei Shop, Ergebnis und abgelaufenem Timer. Desktop, Touch und
  Sehhilfe/LowVision nutzen denselben HUD-Aufbau; „Weniger Blitze“ deckelt
  die Deckkraft. Dev-Getter: `IsArenaIntroVisible`,
  `GetArenaIntroTitleForTest`, `GetArenaIntroSublineForTest`,
  `GetArenaIntroColorForTest`, `GetArenaMoodLineForTest`,
  `GetArenaMoodColorForTest`.
- **Lobby:** `ShowPartyMenu` zeigt unter der ARENA-Auswahl die Zeile
  `Label · Tagline` der gewählten Arena über `BuildLobbyMoodLine` (nur bei
  bekannter Arena-ID sichtbar).

## Audio

Sieben neue prozedurale Cues am Ende von `WS2Audio::ESfx` nach
`CoopSignalEvade`: `ArenaMoodKurpark`, `ArenaMoodInnenstadt`,
`ArenaMoodSchlachthof`, `ArenaMoodLabor`, `ArenaMoodRheinufer`,
`ArenaMoodWarmerdamm`, `ArenaMoodNeroberg` (Enum-Gesamtzahl 187 < 256),
Trace-Namen `arena_mood_kurpark` … `arena_mood_neroberg`. Jeder Cue hat drei
unterschiedliche Takes (≤ 1 s), eine Feedback-Mix-Policy mit Priorität 93–95
und Duck-Hold 0,16–0,20 s; `WS2Audio::IsArenaMoodCue`/`ArenaMoodCue` sind die
gemeinsamen Helfer. `WS2.Audio.FullCoverage` prüft bis
`ESfx::ArenaMoodNeroberg`.

## Tests und Belege

- `WS2.Visual.ArenaAtmosphere.CatalogAndAudio`: prüft `Validate()`, die
  Eins-zu-eins-Zuordnung zu `Db.Arenas`, Labels/Taglines/Motivschlüssel,
  Akzente gegen `arenas.json`, eindeutige Mood-Zeilen und Motivfarben,
  Intro-Titel, alle sieben Audio-Cues (Slot-Zuordnung, Trace-Name, drei
  unterschiedliche hörbare Takes, Dauer), `CPF_Net`-Flags der fünf
  GameState-Felder, deren Registrierung in `GetLifetimeReplicatedProps`,
  Existenz und Reliable-/Multicast-Flags von `MulticastArenaIntro`,
  Fade-Hüllkurve mit/ohne „Weniger Blitze“, Lobby-Auswahlzeile über
  `BuildLobbyMoodLine` sowie unbekannte Arena-IDs und Fallback.
- `WS2.Visual.ArenaAtmosphere.Runtime`: startet eine echte Runde über
  `AWS2GameMode::StartRun` (echte Actor-/State-/HUD-Objekte) und prüft
  Mood-Felder und Intro-Timer in Run-State, Net-State und HUD-State, den
  Multicast-Aufruf (inkl. ungültiger Slots -1/7 und eines echten
  `NM_DedicatedServer`-Testworlds mit NetDriver und `RunAsDedicated`, der
  früh zurückkehrt) samt erhaltenem Run-Zustand, den Timer-Ablauf über
  `UpdateState`/`UpdateNetState`, das HUD auf Desktop, Touch, LowVision und
  mit „Weniger Blitze“ (Titel, Tagline, Akzent, Sichtbarkeit, Dauerlabel in
  der Wellenkarte, Ausblenden bei Shop/Ergebnis/Ablauf). Danach durchläuft
  er für alle sieben Arenen `BuildAtmosphere`/`AnimateAtmosphere` mit echten
  `AWS2Arena`-Objekten und liest die Transformationen direkt aus der ISM
  (`GetInstanceTransform`, also nach `BatchUpdateInstancesTransforms`):
  keine Gameplay-Blöcke oder Gefahren, eigene Mote-Anzahl/Farbe je Arena,
  Wolken-Regel (Labor ohne Wolken), Bewegung über die Zeit, Mote-Höhe,
  Kollisionsfreiheit, unveränderte Instanzanzahl und „Weniger Blitze“-
  Dämpfung nur bei den flackernden Motiven; zusätzlich unterscheiden sich
  Bewegung und Mote-Anzahl zwischen zwei Arenen.
- Ergebnis: Editor-Build `Result: Succeeded`; fokussiert
  `WS2.Visual.ArenaAtmosphere` **2/2 Success**; vollständige Automation
  `WS2.` **201/201 Success**, 0 Fehlschläge; Python `Ran 434 tests ... OK
  (skipped=2)`; `check_download_size.py` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655 budget_bytes=350000000
  headroom_bytes=26689345`; `git diff --check` sauber (nur CRLF-Hinweise);
  neue Dateien ohne Trailing-Whitespace und ohne Debug-/Proof-Bezeichner;
  `bosses.json`, `weapons.json` und `fusion_recipes.json` unverändert.
- Build-Hinweis: Durch die neuen Quelldateien wurde die Unity-Gruppierung
  neu sortiert; dabei kollidierten die lokalen Testhelfer `Nearly` in
  `WS2BossArenaBehaviorTest.cpp` und `WS2BossPhaseAbilitiesTest.cpp`. Der
  Helfer in `WS2BossArenaBehaviorTest.cpp` heißt jetzt `BossArenaNearly`
  (reine Umbenennung, kein Verhaltenswechsel). `WS2PlayerPawn.h` erhielt
  `friend struct FWS2ArenaAtmosphereTestAccess;`.
- Ein Sicht-Screenshot von Intro-Karte, Wellenkarten-Label, Lobby-Zeile,
  Wolken-Tönung und den sieben Welt-Motiven wurde nicht erstellt; die
  Darstellung ist über Build, Logik, HUD-Zustände und die echten
  Build-/Animate-Pfade geprüft, nicht per Auge. Touch-, Gamepad- und
  Mehrspieler-Wege nutzen die bestehenden HUD-, Lobby- und
  Multicast-Pfade; ein Live-Koop-Lauf mit zwei Geräten wurde nicht
  durchgeführt.

## Offene Rangfolgepunkte

Umgesetzt sind die Punkte 1–5. Offen bleibt:

6. **Fortschritt sichtbar abschließen:** Fortschritt und Abschluss einer
   Runde klarer zusammenführen.
