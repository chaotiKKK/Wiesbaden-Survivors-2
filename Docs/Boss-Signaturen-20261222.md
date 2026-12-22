# Boss-Signaturen (22. Dezember 2026)

Punkt 2 der Ausbaurangfolge ist umgesetzt: Jeder der acht benannten Bosse hat
einen eigenen Auftritt, ein eigenes Boden-Emblem, eine eigene Akzentfarbe,
einen eigenen prozeduralen Klang und ein eigenes Bewegungs- und Körpermuster.
Die Balance bleibt unverändert: `Content/Data/bosses.json` wurde nicht
angefasst; Leben, Tempo, Radius, Schaden, Phasen und Fähigkeiten stammen
weiterhin ausschließlich aus der Datenbank.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2BossSignatures.h` und `WS2BossSignatures.cpp`
enthalten die einzige Signaturtabelle (`WS2BossSignatures::FSignature`,
8 Einträge, `Validate()` prüft Eindeutigkeit und Datenbankzuordnung):

| Boss | Signatur | Bewegung | Emblem | Akzent | Klang |
| --- | --- | --- | --- | --- | --- |
| `kurhaus` | Koloss-Tritt | Stomp: kurze Schulterstöße (4,4 Hz, 0,18) | Kronentor | Goldorange | `boss_sig_kurhaus` |
| `nerobahn` | Wurmlauf | Slither: breites Schlangenweben (2,35 Hz, 0,52, Drall 0,16) | Windung | Mintgrün | `boss_sig_nerobahn` |
| `kochbrunnen` | Kesselgang | KettleSway: langsames Kesselschaukeln (1,05 Hz, 0,30) | Kesselkranz | Orange | `boss_sig_kochbrunnen` |
| `rogueki` | Daten-Slip | GlitchStep: gestuftes Zickzack (5,8 Hz, 0,44, scharfe Flanken 11) | Datenraster | Pink | `boss_sig_rogueki` |
| `bergbahn` | Schienenfahrt | RailJink: hartes Umspringen zwischen Schienen (1,3 Hz, 0,50, Flanken 16) | Schienenpaar | Eisblau | `boss_sig_bergbahn` |
| `sirenkollektiv` | Chor-Kreisen | ChoirOrbit: weiter Orbit mit Drall 0,58 (1,55 Hz, 0,62) | Chorbogen | Lavendel | `boss_sig_sirenkollektiv` |
| `thermalquelle` | Dampfstoß | SteamSurge: Druckstöße mit engem Wobble (3,45 Hz, 0,26, Flanken 2,8) | Geysirstern | Warmgelb | `boss_sig_thermalquelle` |
| `marktturm` | Glocken-Prozession | Procession: langsames Pendel (0,72 Hz, 0,22) | Turmglocke | Blauviolett | `boss_sig_marktturm` |

Jede Signatur hat außerdem eigene Körperwerte für Atmung, Schrittakt,
Körperneigung, Rollen, Drehrate (bei `rogueki` als gestufter Scan), Yaw-Schwanken,
Emblemradius, Emblemdrehung und Pulsstärke.

## Umsetzung in den Systemen

- **Bewegung (Gameplay):** `AWS2Crowd::UpdateEnemies` ersetzt den geraden
  Boss-Chase durch `WS2BossSignatures::MoveDirection`. Das Ergebnis ist ein
  Einheitsvektor; der Schritt bleibt exakt `Speed * ArenaSpeedMul * Dt`
  (keine Tempodaten geändert). Die Signaturrichtung wird bei gerader
  Navigationsroute voll auf den Navigationsschritt gelegt, auf
  Hindernisrouten mit halber Stärke, damit die Pfadführung Vorrang behält.
  Der direkte Anteil bleibt positiv, der Boss erreicht den Spieler weiterhin.
- **Körper und Laufbild:** `RenderEnemy` nutzt die Signaturwerte für Gait,
  Atmung, Stomp/Schritt, Vorwärtsneigung, Yaw-Schwanken und den Drehscan
  nicht-gemalter Bosse. Der Intro-/Phasenpuls skaliert Größe und Höhe des
  Bosses kurzzeitig; mit „Weniger Blitze“ wird der Puls über
  `WS2Danger::ReduceFlashPulseScale` gedämpft.
- **Boden-Emblem und Puls:** `Source/WS2Gameplay/Private/WS2BossSignatureRender.cpp`
  zeichnet über neun vorab angelegte instanzierte Ebenen (eine dunkle Kontur,
  acht Akzentfarben) ein dauerhaftes, langsam drehendes Grundsiegel je Boss
  (Kronentor, Windung, Kesselkranz, Datenraster, Schienenpaar, Chorbogen,
  Geysirstern, Turmglocke). Jeder Cue zeichnet zusätzlich einen expandierenden
  gestrichelten Puls mit vier Außenkerben. Die Ebenen liegen flach auf dem
  Boden (Z 7,5), damit Status, Bresche, Elite und die Gefahrensprache aus
  Punkt 1 nicht überlagert werden. „Weniger Blitze“ dünnt Puls und Zusatzring
  aus, ohne das Emblem zu entfernen.
- **Audio:** Acht neue prozedurale Cues am Ende von `WS2Audio::ESfx`
  (`BossSigKurhaus` … `BossSigMarktturm`), jeweils mit eigenem Klangbild,
  eigener Länge, eigenem Trace-Namen, eigenem Eintrag in der Palette und
  eigener Alert-Policy (`WS2AudioMix.cpp`, Priorität 84–86, Ducking 0,24–0,32).
  Abgespielt über den bestehenden `MulticastPlaySfx`-Weg bei Spawn (Intro) und
  Phasenwechsel.
- **Koop-Replikation:** Neue replizierte Liste `BossSignatureCues` auf
  `AWS2Crowd` (`FWS2BossSignatureCue`: Serial, BossIndex, Kind 0/1, Phase,
  Weltursprung, Start-/Endzeit) mit `DOREPLIFETIME`, Ablauf in `Tick` und
  `ForceNetUpdate`. Der Client zeichnet Embleme aus den vorhandenen
  `NetEnemies`-Zeilen (`BossIndex` war bereits repliziert) und Pulse aus den
  replizierten Cues. Server und Client teilen dieselbe Signaturtabelle.
- **HUD und Einstellungen:** `AWS2GameState` repliziert `BossSignatureName`;
  `AWS2GameMode` füllt das Feld aus `GetActiveBossSignatureName()`;
  `FWS2RunState` und `SWS2Hud::BossText()` zeigen den Signaturnamen neben dem
  Bossnamen. „Weniger Blitze“ (bestehende Einstellung) dämpft Puls und
  Körperpuls; Touch- und Gamepad-Steuerung sind nicht betroffen, weil keine
  Eingabe geändert wurde.

## Tests und Belege

- `WS2.Visual.BossSignatures.CatalogAndAudio`: prüft die Tabelle über
  `Validate()`, eindeutige Bewegungen/Embleme/Farben/Cue-Namen, die Zuordnung
  aller acht Slots zu gültigen neuen Audio-Cues, hörbare und untereinander
  verschiedene Takes (≤ 0,7 s) sowie unterschiedliche laterale Kurven aller
  Boss-Paare bei Einheitsgeschwindigkeit.
- `WS2.Visual.BossSignatures.Runtime`: nutzt die echten Pfade
  `SpawnBoss`, `UpdateBoss` (Phasenwechsel), `UpdateEnemies` (Bewegung),
  `UpdateNetSnapshot` und `ClearAll`. Geprüft werden Intro-Cue, Phasen-Cue,
  BossIndex im Koop-Snapshot, HUD-Signaturname im replizierten Zustand,
  Bewegungsrichtung und -schritt je Boss sowie unveränderte Datenbankwerte
  (Leben, Tempo, Radius, Schaden).
- Ergebnis: Editor-Build `Result: Succeeded`; vollständige Automation `WS2.`
  **192/192 Success**; Python `Ran 434 tests ... OK (skipped=2)`;
  `check_download_size.py` grün; `git diff --check` sauber;
  `Content/Data/bosses.json` unverändert. Kein neues Binär-Asset.
- Ein Sicht-Screenshot des laufenden Renderbildes wurde nicht erstellt; die
  Darstellung von Emblemen, Puls und Körper-Gait ist daher nicht per Auge
  geprüft, nur über Build, Logik- und Automationspfade.
