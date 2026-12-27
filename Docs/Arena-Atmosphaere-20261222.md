# Arena-Atmosphäre (22. Dezember 2026)

Punkt 5 der Ausbaurangfolge ist umgesetzt: Die Arenen unterscheiden sich
über Atmosphäre, Lichtstimmung und Klang und sind dadurch besser
wiedererkennbar. Die bewegten Ambienteeffekte (Pollen, Funken, Blütenblätter
usw.) wurden aus Performance-Gründen entfernt; es gibt keine eigene
Mood-Ebene mehr. Die Balance bleibt
unverändert; `Content/Data/bosses.json`, `Content/Data/weapons.json` und
`Content/Data/fusion_recipes.json` wurden nicht angefasst. Der achte
Eintrag `proberaum` ist eine schlichte Arena mit Theme `schlicht`, ohne
Gebäude, Gegenstände, Wolken, Dunst oder Klang.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2ArenaAtmosphere.h` und `WS2ArenaAtmosphere.cpp`
enthalten die einzige Präsentationstabelle in der Reihenfolge von
`arenas.json` (`Validate()` prüft Reihenfolge, Slot-Zuordnung, eindeutige
IDs/Labels/Taglines/Cue-Namen, Cue-Präfix `arena_mood_` für Arenen mit Cue,
Wertebereiche, Helligkeit und Mindestabstände von Akzent-, Dunst- und
Schattenfarben):

| Arena | Label | Tagline | Akzent |
| --- | --- | --- | --- |
| `kurpark` | Brunnennebel | Morgennebel über Rasen und Brunnen | `#5dff9b` |
| `innenstadt` | Fassadenlicht | Rosiges Licht zwischen Gründerzeitfassaden | `#ff9ec7` |
| `schlachthof` | Kesseldampf | Dampf, Glut und rote Hallen | `#ff6a3d` |
| `labor` | Röhrenflackern | Kalte Schleusen und flackernde Röhren | `#a06bff` |
| `rheinufer` | Uferwind | Salzige Gischt und ferne Kräne | `#39e6ff` |
| `warmerdamm` | Abendrose | Rosiges Licht über der Promenade | `#ff61ad` |
| `neroberg` | Rosenwind | Rosenblüten über dunstiger Höhe | `#ff2e88` |
| `proberaum` | Klarer Boden | Nur Boden und Rand – nichts bewegt sich | `#7fd4ff` |

Die Akzentfarben sind die direkten RGB/255-Werte der `accent`-Hexwerte aus
`arenas.json` (dieselbe Umrechnung wie beim Ground-Tint in `WS2Arena.cpp`).
Seit 1.1.73 sind die Akzente von Innenstadt und Warmer Damm auf Rosen-Töne
umgestellt und mit `arenas.json` abgeglichen; Gelb und Amber kommen nicht
mehr vor.
Jede Arena hat zusätzlich eigene Dunst- und Schattenfarben, eine Dunstdichte
und eine gemeinsame Intro-Dauer von 4,6 s. Nur `proberaum` hat keinen
eigenen Intro-Cue (`bCue = false`). Helfer: `Find`, `FindOrFallback` (fällt
auf `kurpark` zurück), `IndexFor`, `HasCue`, `BuildMoodLine`
(`Label · Tagline`), `BuildLobbyMoodLine` (Zeile zur gewählten Arena-ID bzw.
leer), `BuildIntroTitle` (`Arena-Name · Label`, auch vom HUD genutzt) und
`IntroOpacity` (Fade-in 0,35 s, Fade-out 0,65 s, Deckkraftdeckel 0,90 bei
„Weniger Blitze“).

## Welt-Atmosphäre

Es gibt keine bewegten Ambienteeffekte und keine eigene Mood-Ebene mehr.
`AWS2Arena::BuildAtmosphere` tönt für alle Arenen außer `labor` und
`proberaum` die vorhandenen Wolkenbänder (`RimClouds` / `CloudShadows`) mit
Dunst-/Schattenfarbe und Dunstdichte der Arena; `AnimateAtmosphere` bewegt
diese Wolken und die Brunnenanimationen. Der `proberaum` überspringt
`BuildAtmosphere` vollständig (keine Wolken, kein Dunst, keine Brunnen) und
zeichnet nur Boden, Randkollision und Rahmen.
Legacy-Layout (`-ws2legacyarenalayout`) und Dedicated-Server überspringen die
Wolken-Ebene.

## Auslösepfade, HUD und Lobby

- **SpawnWorld:** `AWS2GameMode::SpawnWorld` setzt `ArenaMoodLabel`,
  `ArenaMoodTagline`, `ArenaMoodColor` und `ArenaIntroDuration` aus
  `FindOrFallback(ArenaDef->Id)`.
- **StartRun:** setzt dieselben Felder, lädt `ArenaIntroTime =
  IntroDuration` und sendet `AWS2GameState::MulticastArenaIntro(Mood.Slot)`
  (Reliable, NetMulticast; prüft `HasCue(Slot)`, spielt lokal
  `WS2Audio::ArenaMoodCue(Slot)`, Dedicated-Server bleiben stumm; der
  Proberaum sendet keinen Cue). Die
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
  Eins-zu-eins-Zuordnung zu `Db.Arenas`, Labels/Taglines, Akzente gegen
  `arenas.json`, eindeutige Mood-Zeilen, Intro-Titel, die sieben Audio-Cues
  der Arenen mit Cue (Slot-Zuordnung, Trace-Name, drei unterschiedliche
  hörbare Takes, Dauer), `CPF_Net`-Flags der fünf GameState-Felder, deren
  Registrierung in `GetLifetimeReplicatedProps`, Existenz und
  Reliable-/Multicast-Flags von `MulticastArenaIntro`, Fade-Hüllkurve
  mit/ohne „Weniger Blitze“, Lobby-Auswahlzeile über `BuildLobbyMoodLine`
  sowie unbekannte Arena-IDs und Fallback. `WS2.Arena.Rules.Catalog` prüft
  die Sonderregel-Tabelle, den Proberaum-Text und den Regel-Helfer.
- `WS2.Visual.ArenaAtmosphere.Runtime`: startet eine echte Runde über
  `AWS2GameMode::StartRun` (echte Actor-/State-/HUD-Objekte) und prüft
  Mood-Felder und Intro-Timer in Run-State, Net-State und HUD-State, den
  Multicast-Aufruf (inkl. ungültiger Slots -1/7 und eines echten
  `NM_DedicatedServer`-Testworlds mit NetDriver und `RunAsDedicated`, der
  früh zurückkehrt) samt erhaltenem Run-Zustand, den Timer-Ablauf über
  `UpdateState`/`UpdateNetState`, das HUD auf Desktop, Touch, LowVision und
  mit „Weniger Blitze“ (Titel, Tagline, Akzent, Sichtbarkeit, Dauerlabel in
  der Wellenkarte, Ausblenden bei Shop/Ergebnis/Ablauf). Danach durchläuft
  er für alle Arenen `BuildAtmosphere`/`AnimateAtmosphere` mit echten
  `AWS2Arena`-Objekten: keine Gameplay-Blöcke oder Gefahren, Wolken-Regel
  (Labor und Proberaum ohne Wolken) und unveränderte Instanzanzahl.
  `WS2.Arena.Rules.Runtime` baut echte Spielmodus-Welten über `SpawnWorld`
  und `StartRun` für Warmerdamm (+12 Startmaterialien, Regelzeile,
  Replikation, Erhalt nach `RestartFinishedRun`), Innenstadt (ein
  Gratis-Reroll ohne Materialabzug) sowie Neroberg/Labor
  (Gegner-Multiplikatoren am laufenden Wellendirektor).
- Ergebnis: Editor-Build `Result: Succeeded`; vollständige Automation
  `WS2.` **233/233 Success**, 0 Fehlschläge; Python `Ran 443 tests ... OK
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
- Die Darstellung ist über Build, Logik, HUD-Zustände und die echten
  Build-/Animate-Pfade geprüft. Für den Proberaum und das Titelbild gibt
  es Proof-Screenshots unter `Build/mission_proof/`. Touch-, Gamepad- und
  Mehrspieler-Wege nutzen die bestehenden HUD-, Lobby- und
  Multicast-Pfade; ein Live-Koop-Lauf mit zwei Geräten wurde nicht
  durchgeführt.

## Offene Rangfolgepunkte

Umgesetzt sind die Punkte 1–5. Offen bleibt:

6. **Fortschritt sichtbar abschließen:** Fortschritt und Abschluss einer
   Runde klarer zusammenführen.
