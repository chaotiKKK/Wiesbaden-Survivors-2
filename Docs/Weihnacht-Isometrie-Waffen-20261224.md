# Weihnachtstitel, isometrische Kamera, Arena-Sichtbarkeit und Waffen-Feel (24. Dezember 2026)

Dieser Durchgang setzt den Weihnachtsauftrag um: festlich dekorierter Titlecase,
durchgängige 2,5D-Isometrie in allen Modi, bessere Sichtbarkeit in den Arenen,
Meshy-Bild für den Titlescreen sowie klarere Waffen-, Fusions- und
Bewegungseffekte. Balance, Rezepte und Gegnerdaten bleiben unverändert.

## Titelbild mit Meshy

- `Content/Data/TitleWiesbaden.jpg` blieb unverändert und dient weiter als
  Fallback.
- Das Winterbild `Content/Data/TitleWiesbadenWinter.jpg` (1344×756, JPEG)
  entstand über Meshy **Image to Image** mit dem Modell `nano-banana-3`
  (Task `01a2a77b-ed61-7362-b18e-45ef12c85700`). Prompt: das bestehende
  Key-Art-Motiv mit allen sieben Figuren, Hund, Roller, Bierkasten, Wasserstrahl
  und UFOs erhalten; nur Jahreszeit und Beleuchtung ändern (Schnee, Marktstände,
  Weihnachtsbaum, warme Lichter, Schneefall), ohne Text oder Logos.
- `SWS2TitleBackdrop` in `WS2TitleMenu.cpp` lädt zuerst das Winterbild und
  fällt nur dann auf `TitleWiesbaden.jpg` zurück, wenn die Datei fehlt. Der
  bestehende Slate-Schmuck bleibt darüber: animierter Schneefall, Lichterketten
  über Logo/Menü-Dock, Tannenzweig mit Beeren und Goldstern an der Logo-Platte.
  Alle Deko-Widgets sind `HitTestInvisible` und liegen hinter den Buttons.
- Quellenangabe in `Docs/ASSET_CREDITS.md` ergänzt.

## Isometrische Kamera für alle Modi

`WS2CombatCameraFraming.h` und `AWS2ArenaCamera` nutzen eine feste
perspektivische 2,5D-Ansicht mit einer festen Referenz (Brotato-Best-Effort):

- **Feste Referenz:** Referenz-Arena 1900×1500 (Kurpark aus
  `Content/Data/arenas.json`), Held-Fokus `ReferenceFocusZ = 42 cm`,
  Neigung 55°, Gier 30°, Field-of-View 35°, Distanzfaktor 0,72.
  Daraus folgt für **jede** Arena und **jeden** Modus dieselbe Kamera-Höhe
  **1147,42 cm** und dieselbe Sichtlinien-Distanz zum Helden **1349,47 cm**
  (`CameraWorldLocation`, `FocusRayDistance`). Gegnerzahl, Wellenstand,
  Boss-/Elite-Zustand und Arena-Abmessungen ändern die Höhe nicht mehr.
- **Weitwinkel als Nutzeroption:** `IsometricWideZoom` (Faktor 1,18) bleibt
  eine bewusste, gespeicherte Umschaltung; die alte Einstellung
  `ThirdPersonCamera` wird beim Laden ignoriert und beim nächsten Speichern
  entfernt, sodass alte Profile mit dem Standard-Abstand starten. Der
  Third-Person-Schalter im HUD ist dauerhaft aus (`bThirdPersonCamera = false`).
- **Randklemmung:** Im Innenraum bleibt der Spieler exakt zentriert. Am Rand
  klemmt `ClampFocusToArena` den Fokus so, dass der Spieler im sichtbaren
  Footprint bleibt und die Ansicht höchstens 15 % der sichtbaren Boden-Spannweite
  (`ArenaOverhangFraction`) über eine Arena-Kante hinauszeigt. Ist die Ansicht
  breiter als die Arena, wird die Arena zentriert.
- **FocusZ=42 im Footprint:** `GroundFootprintOffset` verschiebt den
  Kamera-Bodenversatz um `CameraHeight - FocusZ`; die Eckstrahlen fallen von
  der Kamera auf Welt-Höhe `CameraHeight` auf den Boden Z=0. Der Test prüft die
  exakte Verschiebung des Footprints gegenüber `FocusZ=0` und dass der
  Mittelstrahl den Fokus bei Z=42 trifft.
- **Steuerung:** WASD, Touch-Stick und Gamepad werden auf die projizierten
  Bildachsen abgebildet (`ScreenToWorldMovement`), nicht auf die gedrehten
  Weltachsen.
- **Modi:** Solo, Koop/LAN und alle Arenen nutzen dieselbe Kamera-Mathematik;
  `-ws2legacycombatcamera` und `-ws2camerapitch=` bleiben nur als
  Proof-/Debug-Schalter erhalten.

Hinweis: Ein messbarer 1:1-Datensatz zum Brotato-Kameraabstand lag nicht vor.
Die festen Werte oben sind daher eine dokumentierte Best-Effort-Referenz
(feste Neigung/FOV, fixer Abstand, gleiche Spielergröße im Bild, keine
Gegner-/Boss-Zoomstufe, bildrelative Steuerung), kein aus Brotato gemessener
Zahlenwert.

## Arena-Sichtbarkeit

- `WS2CitySightlines.cpp`: hohe Objekte, die Held oder die vier nächsten lebenden
  Gegner verdecken, werden weich abgesenkt statt hart ausgeblendet. Der
  Okkluder-Cache wird pro Arena aufgebaut; Schalter
  `-ws2arenaocclusiontrace` schreibt Diagnosezeilen, `-ws2legacyarenaocclusion`
  stellt das alte Verhalten wieder her.
- Die Geometrie- und Fade-Mathematik (`ObscuresSubject`, `AdvanceOpen`,
  `LoweredHeight`) liegt gemeinsam in `WS2CitySightlinesMath.h` und wird vom
  Laufzeitcode und vom Automationstest `WS2.Arena.Sightlines.OccluderLowering`
  genutzt (Absenkung von vollem Mesh auf 20 cm Cutaway, weiches Öffnen in 80 ms,
  Wiederherstellen in 220 ms, Z-Skalierung proportional).
- `WS2.Arena.Sightlines.OccluderRuntime` prüft zusätzlich den echten
  Laufzeitpfad: registriert einen 400 cm hohen Mesh als Okkluder im `AWS2Arena`,
  lässt ihn bei blockierender Sichtlinie auf Z-Scale 0,2 absenken (20 cm
  Cutaway) und stellt nach Ende der Sichtbehinderung Z-Scale 4,0 wieder her.
  Dafür ist der Okkluder-Loop in `ApplyVisibilityOccluders` gekapselt; die
  Laufzeit ruft ihn aus `UpdateVisibilityOccluders` auf.
- `WS2ArenaAtmosphere.cpp`: gleichmäßiger Boden-Wash durch Radialvignette
  ersetzt, Wolkenschatten von 0,20 auf 0,12 reduziert, damit Effekte und
  Gegnerkonturen auf dem Boden lesbar bleiben.
- `WS2ArenaRimMaterials.cpp`: Stein- und Eisenpaletten der Randkulissen sind
  abgedunkelt, Licht- und Linsenwerte der Laternen aufgehellt; Figuren und
  Effekte heben sich am Arenarand klarer ab, Laternen bleiben als Landmarken
  lesbar.

## Waffen und Fusionen

### Stile und Effekte

`WS2WeaponEffects.cpp` und `WS2FriendlyProjectileRender.cpp`:

- **Feuer (`Ember`, Flammenwerfer, Glutpfeile, Thermoschock):** eigene
  Flammenzungen mit glühendem Kern an Mündung und Einschlag statt des bisherigen
  Wasser-Sprites; Impact-Feuer steigt nach oben, Glutfunken bleiben erhalten.
  Glutpfeile zeigen kurze Flammenzungen am Pfeilaufschlag; Thermoschock ergänzt
  dort zusätzlich Frostsplitter (Element `fire_ice` aus den Rezeptdaten).
- **Wasser (`Water`, Löschwasserstrahl, Schwammfächer):** breiter transparenter
  Strahl mit hellem weiß-cyanfarbenem Druckkern, Flimmersträhnen, Tropfen, Nebel
  und Aufprallschäumen an Gegner und Deckung.
- **Gewitterstrahl (`wasser_tesla`):** gehaltene Waffe, Angriffspose und Projektil-
  bzw. Effektfarbe nutzen den Rezeptstil `Storm`; im Wasserstrahl laufen zwei
  gezackte Blitzschlangen mit Abzweigungen mit. Der Strahl bleibt als Wasser
  erkennbar, die Elektrik ist zusätzlich sichtbar. Die Layerfarbe kommt über
  `WS2WeaponVisual::EffectLayerTint` aus dem übergebenen Effekt-/Rezept-Tint
  (`#2AF0E0`), nicht mehr aus einer festen blauen Blitzfarbe.
- **Frost (`Frost`, Frostkanone, Frostpfeile, Eisschrot):** Eissplitter und
  Nadeln an Mündung und Einschlag; Eisschrot hat ein eigenes Frostkugel-Aussehen
  mit Splitter-Wake.
- **Sturm/Plasma/Gravitation:** gezackte Mündungsbögen, kurze Kettenblitz-Gabeln
  an `Link`, Plasma-Helix am Strahl, eigene Projektile und Farben.
- **Rail:** doppelte Führungsschienen um den Leuchtkern.
- **Toxin:** bestehender Giftblick-Doppelstrahl bleibt; Einschläge zeigen
  aufsteigende Giftbläschen.
- **Sonic, Notes, Directive, Steel, Scatter, Slug, Brass:** behalten ihre
  eigenen Projektilsilhouetten, Mündungs-/Impact-Muster, Klänge und Paletten und
  wurden über die gemeinsame Layer-Logik mit abgedeckt (kein Einheitslook).
- Der Automationstest `WS2.Weapons.Effects.StyleSeparation` prüft, dass die
  sieben geforderten Stile (Feuer, Frost, Blitz, Wasser, Plasma, Rail, Toxin)
  über die Waffen `flamer`, `frost`, `blitzableiter`, `loeschwasser`, `plasma`,
  `railgun`, `giftblick` korrekt auflösen, sieben unterschiedliche Stilfamilien
  und deutlich getrennte Stilfarben besitzen, alle fünf Fusionsrezepte eigene
  Stile, Farben und Element-Akzente liefern und der Gewitterstrahl-Layer den
  Rezept-Tint behält (Fallback auf die Stilfarbe nur ohne FX-Farbe).

### Fusionen: eine Datenquelle

`Content/Data/fusion_recipes.json` ist jetzt auch die einzige Quelle für die
Fusionsdarstellung. Jedes Rezept trägt neben den Gameplay-Feldern:

| Rezept | Stil | Tönung | Look | Mesh |
| --- | --- | --- | --- | --- |
| `dart_thermoschock` | `ember` | `#FFD2A8` | `thermoschock_dart` | `/Game/Art/Weapons/Fused/ThermoschockDarts/model.model` |
| `dart_glut` | `ember` | `#FF6A1A` | `ember_dart` | `/Game/Art/Weapons/Fused/Glutpfeile/model.model` |
| `dart_frost` | `frost` | `#5CB8FF` | `frost_dart` | `/Game/Art/Weapons/Fused/Frostpfeile/model.model` |
| `wasser_tesla` | `storm` | `#2AF0E0` | `storm_stream` | `/Game/Art/Weapons/Fused/Gewitterstrahl/model.model` |
| `schrot_frost` | `frost` | `#B48CFF` | `frost_pellet` | `/Game/Art/Weapons/Fused/Eisschrot/model.model` |

- `WS2WeaponFusion::Recipes()` / `FindRecipe()` liefern die geladenen Rezepte.
  `FRecipe` enthält nun `Tint`, `Look` und `MeshPath`.
- `WS2WeaponVisual::FusionStyleFor`, `FusionTint`, `FusionLook`,
  `FusedMeshPath` und `FusionElementContains` leiten alles daraus ab; die
  frühere Rezept-ID-Tabelle für Stil/Farbe/Mesh ist entfernt. Die 15 Stilnamen
  werden über die Stilprofil-Familien (`TryWeaponStyleFromName`) aufgelöst.
- Die früheren Sonderfälle in `WS2WeaponEffects.cpp` (`dart_thermoschock`,
  `wasser_tesla`), `WS2FriendlyProjectileRender.cpp` (`dart_glut`, `dart_frost`,
  `dart_thermoschock`, `schrot_frost`) und die Rezepttabelle in
  `WS2WeaponMuzzleProof.cpp` sind durch diese Datenlogik ersetzt. Der Renderer
  ordnet nur noch den Look-Namen `ember_dart`, `frost_dart`,
  `thermoschock_dart`, `frost_pellet` einer gezeichneten Silhouette zu; keine
  Rezept-ID steht mehr in den Präsentations-/Renderer-/Proof-Dateien.
- Auch das Upgrade-/Fusionsfeedback in `WS2Core/Private/WS2UpgradeFeel.cpp`
  liest Namen und Akzentfarben aus `fusion_recipes.json` und bildet die
  Embleme aus Basis und Element-Tokens; die duplizierte Rezept-Tabelle ist
  entfernt. Der Automationstest vergleicht jede Upgrade-Farbe mit dem
  JSON-Tint; `Tools/test_weapon_fusion_data.py` schließt die Datei in die
  Rezept-ID-Sperre ein.
- Die Rezeptfarben sind paarweise klar getrennt (Abstand > 0,25 im RGB-Raum);
  insbesondere hat `dart_frost` (`#5CB8FF`, Himmelblau) eine andere Farbe als
  `schrot_frost` (`#B48CFF`, Eisviolett).
- `WS2.Mutator.WeaponFusion.VisualProfile` prüft alle Rezepte aus den Daten
  (Stil, Tönung, Mesh-Pfad, Look, Element-Tokens, paarweise Farbabstände) sowie
  alle 15 Waffenstile (eindeutige Familien, Roundtrip der Stilnamen).
  `Tools/test_weapon_fusion_data.py` prüft Schema, Dateivorhandensein der
  Fusions-Meshes, Farbabstände und dass keine Rezept-ID in den genannten
  Präsentationsdateien hartkodiert ist.

### Glättung von Waffe und Arm

- `AWS2PlayerPawn::UpdateWeaponPresentation` führt eine rein kosmetische
  Waffen-Zielrichtung (`VisualWeaponFacingYaw`): 540°/s beim ruhigen Zielen,
  sofortiges Einrasten beim Waffenwechsel und auf die Schusslinie, sobald
  gefeuert wird. Ring- und Handwaffen sowie getragene Slots folgen dieser
  Richtung; im Schuss rastet die gehaltene Waffe vor dem Emitter-Abgriff ein,
  damit Mündung, Strahl und Projektile exakt auf der Ziellinie liegen.
- Die bestehenden Gait-, Lean-, Bob-, Ausweich-, Treffer- und Recoil-Blends in
  `WS2PlayerCombatPose.cpp` bleiben erhalten; die neue Führung glättet zusätzlich
  das Nachziehen von Waffe und Waffenarm bei schnellen Zielwechseln.

## Abschlusskorrekturen

- **Schusslinie:** Beim Feuern rastet `VisualWeaponFacingYaw` sofort auf die
  Ziellinie ein; `UpdateCarriedWeaponPresentation` läuft erst danach, sodass
  auch Waffen aus Ring- oder Nebenslots ihre Mündung auf der Schusslinie haben.
  Die 540°/s-Glättung wirkt nur noch beim ruhigen Zielen.
- **Dart-Fusionen:** Glut- und Thermoschock-Aufschläge sitzen im
  Dart-Kontaktzweig; der Thermoschock-Frostakzent wird aus dem Rezept-Element
  `fire_ice` abgeleitet.
- **Gewitterstrahl:** `SustainWaterHose` übernimmt den Rezeptstil in
  `Stream->Style`; der Strahl rendert im `bElectricJet`-Pfad mit Blitzkern und
  Rezeptfarbe, und die zusätzlichen Blitzschlangen hängen nur noch am Stil
  `Storm` (nicht an einer Rezept-ID).

## Prüfungen

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development`: **Result:
  Succeeded** (`Build/editor_build_aaa7i.log`).
- Automation `Automation RunTests WS2`: **224/224 Success**, 0 Fail
  (`Build/automation_final.log`). Neu/erweitert:
  - `WS2.Combat.Camera.PlayerCenteredCloser`: prüft über acht Arenen
    (1900×1500, 1700×1400, 1750×1500, 1600×1600, 2100×1350, 1950×1450,
    2200×1700, 2400×1800) und Modus-/Druckzustände (Standard, viele Gegner,
    Boss) identische Höhe 1147,42, identische Sichtlinien-Distanz 1349,47,
    `FocusZ=42`-Footprint-Verschiebung, Weitwinkel 1,18 und begrenzten
    Randüberhang; der Held bleibt an Innen-, Rand- und Eckpositionen im Bild.
  - `WS2.Arena.Sightlines.OccluderLowering`: Okkluder-Erkennung zwischen
    isometrischer Kamera und Held, Nicht-Erkennung seitlich/darüber/darunter,
    weiche Absenkung von vollem Mesh auf 20 cm und Fade-Zeiten.
  - `WS2.Arena.Sightlines.OccluderRuntime`: registrierter
    `AWS2Arena`-Okkluder-Mesh wird über den echten Laufzeit-Loop von Z-Scale
    4,0 auf 0,2 abgesenkt und danach wieder auf 4,0 hergestellt.
  - `WS2.Mutator.WeaponFusion.VisualProfile`: alle fünf Rezepte direkt aus den
    Daten, alle 15 Stile, Farbabstände, Mesh/Look/Element.
  - `WS2.Feel.UpgradeFeel.CatalogAndAudio`: Upgrade-Namen und Akzentfarben
    stimmen mit `fusion_recipes.json` überein.
  - `WS2.Weapons.Effects.StyleSeparation`: sieben Pflichtstile, alle
    Fusionseffekte und der Rezept-Tint des Gewitterstrahl-Layers.
- Python: `Tools/check_lobby_ui.py` **55 Checks OK**
  (`Build/check_lobby_final.log`); `python -B -m unittest discover -s Tools -p
  "test_*.py"` **443 Tests OK (2 übersprungen)** (`Build/unittest_final.log`);
  `Tools/check_wave_balance.py` **PASS**, Exit 0
  (`Build/wave_balance_final.log`); `git diff --check` ohne Beanstandungen.
- **Waffeneffekt-Beleg (Windows-Renderlauf):** vollständiger MuzzleProof-Lauf
  mit `Tools/check_muzzle_proof.py` (Editor, 1280×720, `-ws2effectdensity=full`)
  loggte `MUZZLE PROOF RESULT weapons=48 chains=3 fused=5 shots_requested=70
  shots_verified=70` und der Parser meldet `MUZZLE_PROOF_OK weapons=48/48
  chains=3/3 fused=5/5 shots=70/70 stream_counts=3x2 live_samples=11
  live_max_streams=2 live_max_start_delta=0.000 live_max_tip_delta=0.000`
  (`Saved/WS2/MuzzleProof/muzzle_proof.log`, `Build/muzzle_proof_aaa7c.log`,
  `Build/muzzle_proof_parser_final.log`). 70 Aufnahmen in
  `Saved/WS2/MuzzleProof/shots/`; geprüfte Kontaktbögen:
  `Build/effect_contact/a_fire_frost.jpg`, `b_storm_water.jpg`,
  `c_rail_toxin_fusion.jpg`, `d_storm_fusion_final.jpg` (aus dem finalen Lauf).
  Darin sichtbar: Flammenwerfer (orange Flammenzungen), Frostkanone (blaue
  Eissplitter), Blitzableiter (gelbe Kettenblitze), Löschwasserstrahl
  (weiß-cyaner Strahl), Tesla (Plasma-Blitz), Railgun (doppelte
  Führungsschienen), Giftblick (grüner Doppelstrahl) sowie die Fusionswaffen
  Glutpfeile (orange), Frostpfeile (blau), Thermoschock (heller Dart),
  Gewitterstrahl (Blitzschlangen im Strahl) und Eisschrot (violetter
  Frostsplitter). Die Aufnahmen zeigen gehaltene Modelle, Mündungen und
  Flugprojektile; der Thermoschock-Frostsplitter am Einschlag ist im Flugbild
  nicht einzeln sichtbar und nur über Rezeptdaten/Test abgedeckt.
- **Live-Strahlenprobe:** Der Renderer verankert den gezeichneten Strahl jeden
  Frame an der aktuellen gerenderten Mündung; der Autoritäts-Start wird nur
  beim Druckpuls aktualisiert. Der Proof misst daher den gezeichneten Start
  gegen die Mesh-Spitze (`live_max_start_delta=0.000`) und führt den Abstand
  des alten Pulssamples als Diagnosewert `pulse_lag` mit (nach dem Slot-Wechsel
  bis ca. 84 cm, zwischen Pulsen 4–5 cm durch Waffenbewegung).

## Android-Lauf

- APK: `Build/AndroidAAA/WiesbadenSurvivors2-Android-arm64.apk`
  (**277.671.709 Bytes**, Development, arm64), gebaut mit
  `Tools/package_android.py` (`ANDROID_PACKAGE_EXIT=0`,
  `Build/android_final3.log`), auf Gerät `f030379a` (Xiaomi `24117RK2CG`) per
  `adb install -r` installiert (Version 1.1.63, versionCode 80).
- Titel auf dem Gerät geprüft (`Build/android_title_final.jpg`, aus
  `Build/android_title_final.png`, 3200×1440): Winterbild mit Schnee,
  Weihnachtsbaum, Marktständen, Lichtern, Personen, Hund, Roller, Bierkasten
  und UFOs; Lichterketten und Tannenzweig-Deko sind sichtbar. Kein Dialog
  verdeckt den Titel.
- Spiel auf dem Gerät geprüft (`Build/android_gameplay_final2.jpg`, aus
  `Build/android_gameplay_final2.png`, 3200×1440): Titel → Einzelspieler →
  Leonidas (Feuerwehr) → Kurpark-Start. Sichtbar sind die isometrische
  2,5D-Kamera, HUD, Gegner, Fähigkeits-/Kopfgeld-Elemente und der blaue
  Löschwasserstrahl mit hellem Kern. Das Kamera-Log auf dem Gerät meldet
  `CAMERA centered on player height=1147 pitch=-55 yaw=30`
  (`Build/android_gameplay_final2.log`). Kein FATAL; der kurze Lauf ohne
  Steuerungseingabe endete regulär nach ca. 11 s mit `outcome=defeat`,
  `wave=1`, `kills=4`.
- Benchmark auf der finalen APK (`-ws2benchmark -ws2benchmarkenemies=300
  -ws2benchmarkseconds=4`, 4 Qualitätsstufen, je 300 Gegner und 4 s,
  `Build/android_bench_final.log`):

| Stufe | Qualität / Dichte | avg fps | p95 ms | min fps | meetsTarget | Schwarmagenten | Steuer-Updates |
| ---: | --- | ---: | ---: | ---: | :---: | ---: | ---: |
| 0 | NIEDRIG / MINIMAL | 55,89 | 18,30 | 4,60 | 0 | 224 | 13.765 |
| 1 | MITTEL / REDUZIERT | 58,13 | 18,17 | 4,75 | 0 | 223 | 28.269 |
| 2 | HOCH / VOLL | 60,14 | 18,01 | 46,77 | 1 | 223 | 43.137 |
| 3 | EPISCH / VOLL | 59,92 | 18,54 | 42,55 | 0 | 223 | 58.006 |

  `recommendedTier=2`, `targetFps=60`, kein FATAL. Die niedrigen `minFps` in
  Stufe 0/1 sind Start-Hitches beim Stufenwechsel. Frühere Läufe derselben
  Sitzung streuten stark (siehe `Docs/Wellen-Rollen-20261224.md`); eine
  Geschwindigkeitsverbesserung ist daraus nicht ableitbar.
- **20-Wellen-Kampagnenlauf auf dem Gerät:** Im Kurpark als Held `bollwerk`
  (Strategie `ranged`, Seed 81201) mit `-ws2campaignproofwaves=20`,
  `-ws2campaignproofmove`, `-ws2campaignproofevade` und `-ws2fast=20`:
  `RUN OUTCOME run=1 outcome=victory wave=20 kills=894 level=14 players=1
  materials=679`, `CAMPAIGN PROOF WAVE END wave=20 time=426.831 hp=283.00`,
  `CAMPAIGN PROOF COMPLETE wave=20`, `ARENA COMPLETE arena=kurpark after wave 20
  (894 kills, 4210 shots, 7760 hits)` und gespeicherter RunReport
  (`Build/android_campaign20_v2_final.trace` und `.log`).
- **Okkluder-Trace aus laufender Arena:** Derselbe Lauf schrieb mit
  `-ws2arenaocclusiontrace` **77** `ARENA SIGHTLINE`-Zeilen. Beispiel:
  `ARENA SIGHTLINE arena=kurpark state=lowered subject=-1 block=4 height=20.0
  full=175.0` gefolgt von `state=restored subject=-1 block=4 height=175.0
  full=175.0`; auch Blöcke 5 (160,0 cm) und 8 (130,0 cm) senken ab und
  stellen wieder her. Damit ist die Okkluder-Absenkung auch im laufenden
  Gerätespiel belegt.

## Offene Punkte

- **MuzzleProof-Liveprobe:** Der gezeichnete Strahlstart ist grün geprüft;
  `pulse_lag` zeigt weiterhin, dass der Autoritätspulssample zwischen Pulsen
  und beim Slot-Wechsel der bewegten Mündung nachläuft. Der Renderer nutzt
  diesen alten Start nicht zum Zeichnen.
- Die Meshy-Titelgrafik wurde auf dem Gerät geprüft; der automatisierte
  20-Wellen-Durchlauf auf dem Telefon ist belegt (siehe oben), eine manuelle
  Sichtprüfung aller Wellen und Fusionen steht aus.
- Die Waffenarm-Glättung ist in einem Standbild nicht beurteilbar.
- Der Benchmark streut auf dem Gerät (Start-Hitches, frühere Läufe); eine
  belastbare Performance-Abnahme braucht kontrollierte Kühlung/Last.
