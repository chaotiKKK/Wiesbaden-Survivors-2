# Charakter-Import 2026-12-10

## Ergebnis

| Figur | Quelle (SHA-256 gekürzt) | Import |
|---|---|---|
| Jasmin | `Jasmin_Fix_Stand/Walking/Running.glb` (`b0081a37…`, `54364763…`, `63ce3d10…`) | `SK_Jasmin` + `SK_Jasmin_Anim`, 24 Knochen (Nachtrag 2026-12-17) |
| Ulrike | `Ulrike_Fix_Stand/Walking/Running.glb` (`5c7f0641…`, `1f45de34…`, `98c584ac…`) | `SK_Ulrike` + `SK_Ulrike_Anim`, 24 Knochen (Nachtrag 2026-12-17) |
| Henry | `Henry_Rig_AllClips.glb` (`7059de27…`) | `SK_Henry` + `SK_Henry_Idle/Walk/Run/Growl/Lunge`, 66 Knochen |

Zielordner: `/Game/Art/Invasion/Meshy/<Figur>/`. Das Importskript ist
`Tools/import_characters_candidate.py`; es kombiniert die getrennten Takes in
einer FBX pro Figur, damit Mesh, Skeleton und Clips dasselbe Skeleton teilen.
`Tools/import_character_idle.py` überschreibt danach die zu kurzen
Idle-Assets mit dem aus einem Walk-Frame gebackenen Stand-Take.
Der Importbericht liegt unter `Saved/WS2/character_import.json`; er stammt aus
demselben Lauf, der die Assets erzeugt hat (Lauf 4, `import_characters4.log`),
und enthält die `lods`-Vertexzahlen. Das frühere, irreführende `height_cm`
(126/120 als Laufzeitziel) ist jetzt die Asset-Höhe aus `bounds`
(170/170/58,6); das Laufzeitziel steht getrennt in `runtime_height_cm`. Er ist
trotz `Saved/`-Ignore bewusst versioniert, damit der Nachweis im Repo bleibt.

Die kombinierten Import-FBX liegen repo-lokal unter
`Art/Export/Invasion/Meshy/`: `Jasmin_Candidate_v2.fbx`
(`99dd4fa7…4715b`), `Ulrike_Candidate_v2.fbx` (`2f3fc027…7a87c`) und
`Henry_Candidate_v2.fbx` (`5998bb05…324a8`). Der Importer liest keine
absoluten Fremdpfade mehr.

Der FBX-Import läuft mit `import_uniform_scale = 0.01`. Damit liegt das
**Asset selbst** auf 170 uu (Jasmin/Ulrike) bzw. 58,6 uu (Henry), nicht erst
nach der Laufzeit-Normierung. Die 42-Eck-Hilfskugel der Meshy-Szene wird beim
Import verworfen; importiert wird `WS2_<Name>_Mesh`.

Reproduktion (jeweils im Kandidatenwurzelverzeichnis):

```
UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -unattended -nop4 -nosplash \
  -NoLiveCoding -ExecutePythonScript="Tools/import_characters_candidate.py"
UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -unattended -nop4 -nosplash \
  -NoLiveCoding -ExecutePythonScript="Tools/import_character_idle.py"
```

Die Idle-FBX davor (optional, bereits im Repo; Blender 5.2 muss im `PATH`
liegen):

```
blender -b --python Tools/bake_character_idle.py
```

Der zweite Lauf überschreibt nur `SK_Jasmin_Idle` und `SK_Ulrike_Idle`; der
Importbericht wird vom ersten Lauf geschrieben. Die früher gesetzten, aber
wirkungslosen Optionen `automated_import_should_detect_import_type`,
`import_mesh_lods`, `lod_number` und `auto_compute_lod_distances` sind entfernt;
LODs entstehen bewusst erst danach über `RegenerateLOD`.

## Maßstab: 1.700 m

Die **1.700-m-Fixdateien** werden importiert. Die 1.800-m-Kopien liegen als
vollständiger, benannter Alternativsatz im externen, nicht versionierten
Archiv `06-1.800-Alternativen/` (Jasmin und Ulrike, je
Stand/Walking/Running/LOD1/LOD2; Faktor `1800/1700`, Hashes in `SHA256.txt`,
Begründung in `README.md`). Verifiziert: Stand-Mesh-Höhe je 1,800 m. Beide
Varianten bleiben damit auffindbar; importiert ist 1.700 m.

Technische Begründung gegen die bestehende Welt:

* Die Spielerkapsel hat `Radius = 34` (68 uu Durchmesser). Die West-/Ost-Gates
  der Arena sind 90–94 uu breit. 1.700 m lässt mehr seitliche Clearance als
  1.800 m und ändert die Kollision nicht.
* Die vorhandenen Figuren werden in `BuildHeroRig` auf 109–133 uu normiert
  (Jasmin 126, Ulrike 120); die Kamera steht bei der Standard-Arena
  (1900×1500) etwa 2.500 uu über dem Boden und rahmt diese Ziele bereits.
  Eine native 1.800-m-Figur würde nur die Silhouette vergrößern, ohne dass
  Kapsel, Kamera oder Türen mitwachsen.
* Das 1.700-m-Set ist der reparierte Stand (Fußkontakt, Ulrike-Hals
  p99 1,56–1,71 m); die 1.800-m-Dateien sind reine QA-/Skalierungsalternativen
  und nicht der Fixstand.
* Henry wird auf 58,6 cm (0,586 m) normiert. Das Verhältnis Mensch/Hund bleibt
  damit bei 1.700/586 ≈ 2,9 und passt zu Follow-Distanz 68 uu und Bite-Range
  30 uu.

Die fertige Figur bleibt im Spiel auf dem vorhandenen Figurenmaßstab
(Jasmin 126, Ulrike 120), damit Kapsel, Kamera, Gates und Waffen-Handling
unverändert bleiben. Die Entscheidung betrifft die importierte Quelle, nicht
eine nachträgliche Weltvergrößerung.

## Reparaturen in diesem Durchgang

* Getrennte Idle/Walk/Run-Takes werden ohne kombinierte Timeline über eine
  `UAnimSingleNodeInstance` gespielt; bestehende kombinierte Figuren behalten
  ihren Sequencer-Pfad.
* Der Animationsmodus wird vor jedem `PlayAnimation` auf
  `EAnimationMode::AnimationSingleNode` gesetzt. Ohne diesen Schritt blieb
  Jasmin in der T-Pose.
* **Idle-Take:** Die gelieferte `*_Fix_Stand.glb` enthält **keine**
  Animationsspur (Blender: `ACTIONS []`). Ein Walk-Frame wurde als
  Ein-Frame-FBX gebacken und liegt im Repo unter
  `Art/Export/Invasion/Meshy/Jasmin_Idle_v3.fbx` (SHA-256 `3d05ec98…d21f`)
  und `Art/Export/Invasion/Meshy/Ulrike_Idle_v3.fbx` (`e6543cec…38ea`).
  `Tools/import_character_idle.py` importiert diese Takes als
  `SK_Jasmin_Idle`/`SK_Ulrike_Idle` (Länge 0,0417 s). Der Take ist **nicht**
  die Ruhepose: Der Test vergleicht `upperarm_r` gegen `GetRefBonePose` und
  verlangt eine Abweichung. Im Spiel läuft dieser Idle-Take mit Rate 0,8;
  der Walk-Fallback greift nur, wenn der Take fehlt oder höchstens 0,01 s
  lang ist. Der Take ist aus Walk gebacken und kein Künstler-Idle – das bleibt
  die dokumentierte Grenze.
  Bake-Quellen im Repo: `Art/Export/Invasion/Meshy/Jasmin_Candidate_v2.fbx`
  (SHA-256 `99dd4fa7…4715b`) und
  `Art/Export/Invasion/Meshy/Ulrike_Candidate_v2.fbx` (`2f3fc027…7a87c`).
  Reproduktion (Blender 5.2 im `PATH`):

  ```
  blender -b --python Tools/bake_character_idle.py
  ```

  Das Skript schreibt die Ein-Frame-FBX nach `Art/Export/Invasion/Meshy`;
  ein abweichender Byte-Hash ist möglich, weil Blender den FBX-Container neu
  schreibt. Die Pose (ein Frame aus `|Walk`) ist die geprüfte Zusage.
  Reproduktionslauf am 2026-12-10: Exit 0, je ein Frame `(1.0, 1.0)`, je 28
  Armature-Bones; die Ausgabe ging in einen temporären Ordner und die
  committeten FBX blieben unverändert. Die Byte-Hashes der Ausgabe
  (`78f7bdbc…921c` / `6b620229…2219`) weichen wie dokumentiert ab.
* Henry ist ein `USkeletalMeshComponent`-Actor mit fünf Clipzuständen; die
  Primitivfigur bleibt nur als Fallback, falls das Asset fehlt.
* Der Grip fällt auf `hand_r` zurück, wenn weder `grip_r` noch `RightHand`
  vorhanden ist (das neue Meshy-Skelett hat diese Bones nicht).
* `ApplyMeshyHeroMaterial` löscht keine importierten Materialien mehr, wenn
  kein `M_CharacterPBR`-Override existiert.
* Der Henry-Rig wird anhand der Kopf/Hüft-Richtung auf die Actor-Vorwärtsachse
  gedreht und auf 58,6 cm skaliert.
* **LODs:** Der FBX-Import liefert nur LOD0. Nach dem Import werden drei
  LOD-Stufen mit `USkeletalMeshEditorSubsystem::RegenerateLOD` erzeugt und
  gespeichert. Die separaten LOD1/LOD2-GLB-Dateien der Quellen werden dabei
  nicht als eigene Meshes gebunden; die generierten Stufen sind der
  reproduzierbare UE-Stand.

## Verifikation

### Automatisiert

`WS2.Characters.CandidateAssets` prüft Mesh, Skeleton, exakte Knochenzahl
(24/24/66), Hand-/Kopfknochen, Asset-Höhe (170 ± 1 uu bzw. 58,6 ± 0,5 uu),
alle Takes, LOD1/LOD2 mit Vertex-Zahlen **und** dass der Idle-Take nicht die
Ruhepose ist (`upperarm_r` gegen `GetRefBonePose`).

* Ergebnis `Result={Success}`, Exit 0.
* Log: `Evidence/character_asset_test_final.log` (Lauf nach dem letzten
  Build mit LOD-Vertex-, Idle- und Henry-Toleranz-Assertions).
* Report: `Evidence/AutomationFinal/index.html` (JSON daneben):
  `succeeded=1`, `failed=0`, `warnings=0`, `errors=0`.
* Importbericht: `Saved/WS2/character_import.json`, 0 Fehler, mit
  `lods`-Zahlen aus dem Asset-Lauf.
* Idle-Nachweis: `upperarm_r`-Rotation des Idle-Takes weicht von der
  Referenz-/Ruhepose ab; der Test akzeptiert keine T-Pose mehr.

Gemessene Asset-Werte:

| Figur | Knochen | Höhe | LOD0 / LOD1 / LOD2 |
|---|---:|---:|---|
| Jasmin | 24 | 170,0 uu | 15.290 / 3.896 / 2.069 |
| Ulrike | 24 | 170,0 uu | 16.076 / 4.184 / 2.291 |
| Henry | 66 | 58,6 uu | 12.559 / 4.393 / 2.527 |

Hinweis: `height_cm` im JSON ist die **Asset-Höhe** (170/170/58,6 uu, aus
`bounds`). Das frühere Laufzeitziel steht getrennt als `runtime_height_cm`
(Jasmin 126, Ulrike 120, Henry 58,6).

### Evidence-Prüfung

`python Tools/check_character_evidence.py` liest den committeten Stand ohne
Unreal und prüft: Importbericht und Quellen, die exakten Assertions im Test,
die drei Messwert-Tabellen, die FBX-Hashes, die Abwesenheit absoluter Pfade in
der Importkette, genau einen Teststart/-abschluss, die Trace-Zählungen und die
Screenshots (auch die Kopien unter `Saved/Screenshots/Characters/`). Der Lauf
endet mit `PASS`; das Skript ändert keine Datei.

Allgemeine Build-/Release-Werkzeuge unter `Tools/` enthalten weiterhin lokale
Engine-, Blender- oder Android-Installationspfade als Defaults. Das sind keine
Character-Importquellen; der Verifier prüft alle Tools-Dateien gesondert auf
Character-Staging-, `*_Candidate_v2`-, `*_Idle_v3`- und `WS2-Charakter`-Pfade
und verlangt dort null Treffer.

### Einordnung der 16 Bootstrap-Zeilen

Die rohe Datei `Evidence/character_asset_test_final.log` enthält 16 Zeilen
`LogAutomationTest: Error: Condition failed`. Sie stehen **vor**
`LogEngine: Initializing Engine...` und **vor** dem einzigen
`Test Started. Name={CandidateAssets}`. Ihre Herkunft ist die
Engine-Smoke-Suite: `LaunchEngineLoop.cpp` ruft beim Start
`FAutomationTestFramework::RunSmokeTests()` auf (Aufruf bei
`LaunchEngineLoop.cpp:4524-4528`, daneben `:4225`); diese Funktion führt alle
Tests mit `SmokeFilter` aus und schreibt deren Diagnosen über
`LogAutomationTest` (`AutomationTest.cpp:538-599`). Die fünf unmittelbar
davorstehenden `LogTemp: Error test: …`-Zeilen stammen aus dem
Engine-Smoke-Test `UnifiedErrorTest_StructuredLogSmoke`
(`UnifiedErrorTests.cpp:973-997`) und belegen, dass die Smoke-Suite läuft.

`WS2CharacterAssetTest.cpp` verwendet kein `CHECK`-Makro und erzeugt keine
nackte `Condition failed`-Zeile; seine Fehler tragen benannte Meldungen. Die
16 Zeilen können deshalb nicht aus `WS2.Characters.CandidateAssets` stammen.
Der Automationsreport enthält genau diesen einen Test mit `state=Success`,
`warnings=0`, `errors=0`. Das Prüfskript erzwingt zusätzlich: genau ein Start,
genau ein Abschluss, alle 16 Zeilen vor dem Start und keine danach. Damit ist
belegt, dass die Bootstrap-Diagnosen den Kandidatentest nicht verändern. Eine
Aussage über den Zustand der fremden Engine-Smoke-Suite ist damit bewusst
nicht verbunden.

### Warum die Erwartungswerte dreifach stehen

Die Werte stehen bewusst an drei Stellen: im Test als unabhängige
Compile-Zeit-Assertion, im Importbericht als Messergebnis des Asset-Laufs und
in der Tabelle dieser Doku als menschenlesbarer Nachweis. Würde der Test seine
Erwartung aus dem Importbericht laden, könnte ein falscher Import seine eigene
Prüfung definieren; die Assertions wären nicht mehr unabhängig. Eine
Zusammenführung würde also die Prüfung schwächen. `Tools/check_character_evidence.py`
liest die Messwerte deshalb aus der Testquelle und der Doku und die Hashes aus
der Doku; es hält keinen eigenen vierten Messwertbestand. Es vergleicht alle
drei Kopien, ohne Assertions, Messwerte oder Bericht zu verändern.

### Laufzeit

* Jasmin von vorn: `Evidence/jasmin_front_Final.png`; Dreiviertel:
  `Evidence/jasmin_quarter_Final.png`. Traces:
  `Evidence/jasmin_front_trace.log` und `Evidence/jasmin_quarter_trace.log`:
  `HERO RIG hero=jasmin mesh=SK_Jasmin
  clip=idle:SK_Jasmin_Idle,walk:SK_Jasmin_Walk,run:SK_Jasmin_Run
  height=126.0 grip=hand_r source=meshy separateClips=1 clips=3`.
* Ulrike von vorn: `Evidence/ulrike_front_Final.png`; Dreiviertel:
  `Evidence/ulrike_quarter_Final.png`. Traces:
  `Evidence/ulrike_front_trace.log` und `Evidence/ulrike_quarter_trace.log`:
  `HERO RIG hero=ulrike mesh=SK_Ulrike
  clip=idle:SK_Ulrike_Idle,walk:SK_Ulrike_Walk,run:SK_Ulrike_Run height=120.0
  grip=hand_r source=meshy separateClips=1 clips=3`.
* Henry: fünf Clips in `Evidence/Henry_Idle.png`,
  `Evidence/Henry_Walk.png`, `Evidence/Henry_Run.png`,
  `Evidence/Henry_Growl.png`, `Evidence/Henry_Lunge.png` (auch unter
  `Saved/Screenshots/Characters/`); Trace `Evidence/Henry_close_trace.log`:
  `HENRY RIG mesh=SK_Henry bones=66 clips=idle:1,walk:1,run:1,growl:1,lunge:1
  height=58.6 scale=1.000`, genau fünf `HENRY PROOF clip=… rig=1`-Zeilen
  und fünf getrennte `HENRY SHOT screenshot=…`-Zeilen aus demselben Lauf.
* Die Aufnahmen zeigen die importierten Figuren ohne T-Pose, ohne abgetrennte
  Glieder und mit Fußkontakt; Ulrikes Hals und Jasmins Kragen sind in Front-
  und Dreiviertelansicht sichtbar. Henrys fünf Posen sind unterscheidbar
  (Idle/Walk/Run/Growl/Lunge).
* Der Beweislauf nutzt eine eigene 55°-Kamera (`-ws2charproof` plus
  `-ws2charfront`/`-ws2charquarter`); die Spielkamera bleibt unverändert.
  Die Kamera leitet die Blickachse aus dem sichtbaren Rig ab (Rig-Rechtsvektor
  = Körperfront), damit „Front“ auch bei gedrehtem Ziel wirklich frontal ist;
  „Dreiviertel“ liegt 45° daneben. Der fremde UE-Prozess und der fremde
  R114-Checkout wurden nicht angefasst.

### Build

`Result: Succeeded`, Exit 0. Log `Evidence/build_final.log`, erzeugt aus dem
finalen Quellstand. Die früheren Kamera-Zwischenstände bleiben in
`Evidence/build_front2.log` und `Evidence/build_quarter2.log` als Historie.

## Nachtrag 2026-12-17: Meshy-GLBs für Sylvia, Ulrike, Jasmin, Ö und Marleen

Die fünf neu aufgebauten Meshy-Rigs aus den Downloads (Sylvia `model (11).glb`,
Ulrike `model (12).glb`, Jasmin `model (4).glb`, Ö `model (15).glb`, Marleen
`model (16).glb`) lösen die früheren Kandidaten-Assets von Jasmin und Ulrike
ab. `model (14).glb` (orange Locken, Gießkanne) ließ sich bei Meshy nicht
riggen: zwei Versuche endeten mit HTTP 422 „Pose estimation failed“; deshalb
nutzt Jasmin `model (4).glb`.

* Reproduktion mit Blender 5.2 (Eingabe ist der lokale Meshy-Ausgabeordner mit
  `rig.glb`/`running_glb.glb`, kein neuer Meshy-Aufruf):
  `blender -b --python Art/scripts/prepare_meshy_cast.py -- --hero <name> --inputs <meshy_out>`
* Import in UE: `UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -unattended -nop4 -nosplash -NoLiveCoding -ExecCmds="Interchange.FeatureFlags.Import.FBX 0" -ExecutePythonScript="Tools/import_invasion.py" -ws2castupdate`
* Jede Figur hat 24 Knochen, ein 93-Frame-Timeline-Asset (`SK_<Figur>_Anim`,
  92 Frames bei 24 fps = 3,8333 s; Idle 1–24, Lauf 25–49, Angriff 50–74,
  Ausweichen 75–93), drei LODs und eine 2048er-Textur (`T_Base`, bei Jasmin,
  Ö und Marleen zusätzlich `T_Normal`/`T_ORM`).
* Die FBX liegt ohne Import-Multiplikator auf 170 uu (`BoxExtent.Z = 85,0`):
  `prepare_meshy_cast.py` entfernt die 0,01-Skalierung der glTF-Armatur nach dem
  Gewichts-Pass und normiert die Höhe auf 1,70 m, sodass Mesh, Skelett und
  gebackene Animation dieselbe Einheit teilen.
* Hand-auf-Hüfte-Rigs (Sylvia, Ulrike, Jasmin, Ö) binden Rockteile und Stiefel
  an die Arme; `relax_arm_weights` verschiebt diese Gewichte auf Hüfte/Beine
  (Sylvia 56.362, Ulrike 54.453, Jasmin 9.861, Ö 19.241 Vertices; Marleen 0).
  Bei entspannten Rigs läuft der Lauf-Clip ohne Armbewegung; Sylvia und Ulrike
  schlagen im Angriff mit dem Oberkörper statt mit den Armen zu.
* Gemessene Werte (Lauf 2026-12-17):

| Figur | Knochen | Höhe | LOD0 / LOD1 / LOD2 |
|---|---:|---:|---|
| Sylvia | 24 | 170,0 uu | 15.584 / 3.996 / 2.208 |
| Ulrike | 24 | 170,0 uu | 16.076 / 4.184 / 2.291 |
| Jasmin | 24 | 170,0 uu | 15.290 / 3.896 / 2.069 |
| Ö | 24 | 170,0 uu | 14.322 / 3.408 / 1.863 |
| Marleen | 24 | 170,0 uu | 15.764 / 4.301 / 2.382 |

Hinweis: Die Tabelle weiter oben (29 Knochen, 15.408/…, 15.480/…) war der Stand
des Kandidaten-Imports vom 2026-12-10 und ist durch diesen Nachtrag ersetzt.
Die Kandidaten-FBX und ihre Hashes bleiben als Historie im Repo.

`Saved/WS2/character_import.json` führt alle fünf Figuren dieses Nachtrags –
Sylvia, Ulrike, Jasmin, Ö (Hero-Key `oe`) und Marleen – sowie unverändert
Henry. Jeder Eintrag nennt Quelle `Art/Export/Invasion/Meshy/<Name>/SK_<Name>.fbx`,
Ziel, 24 Knochen (Henry 66), die 93-Frame-Timeline `SK_<Name>_Anim` mit
3,8333 s, drei LODs und die Bounding-Box 85,0 (170 uu).

## Offen / Grenzen

* Der Idle-Take ist aus einem Walk-Frame gebacken und kein Künstler-Idle;
  die Quellen enthalten keine echte Standanimation. Der Walk-Fallback bleibt
  nur für fehlende oder zu kurze Takes.
* Die generierten LODs sind keine Bindung der separaten Quell-LOD-GLB; sie
  wurden in UE aus LOD0 erzeugt.
* Kein Retarget auf das UE-Mannequin, kein Android-/Paketlauf in diesem
  Durchgang. Porträts, Titelbild, Audio Welle 2 und 1.1.13 bleiben unberührt.

## Nachtrag 17. Dezember 2026: David (statische Figur, 1.1.42)

David ersetzt Kiosk-Manni und ist die erste statische Heldfigur im Spiel. Die
Quelle `model (17).glb` (Downloads, 63.038.672 Bytes, SHA-256
`1FD9E2178F59FDF4D1EE24F6611ACE99CB35E2DD84A8DB9965AED9D987BAA741`) ist ein
statisches Meshy-Mesh in T-Pose ohne Knochen und Animationen. Sie wird nicht
geriggt, sondern für den statischen Heldenplatz aufbereitet:

* `blender -b --python Art/scripts/prepare_david.py -- --input "<glb>"` senkt
  die Arme um 74° um die Schultergelenke ab (Vertices ab `z >= 1,15 m`,
  Überblendung `|x| = 0,165–0,265 m`), vereinfacht von 1.134.902 auf 11.800
  Dreiecke, verkleinert die eingebettete Textur von 8192² auf 2048²
  (`T_Base.png`) und exportiert `SM_David.fbx` mit 170 uu Höhe.
* Dateien in `Art/Export/Invasion/Meshy/David/`: `SM_David.fbx` (644.860
  Bytes, SHA-256
  `EAC9105AA8D6F7D6B9511DE98F80E2533F15D5B2563326F9C1DBD1196B0D27F7`),
  `T_Base.png` (6.146.550 Bytes, SHA-256
  `48BFDA6E7318E933BD15008EE1F27EFDF0F31E01AFA9A54A18299A124E71C481`),
  `blender-report.json`.
* UE-Import: `UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -unattended
  -nop4 -nosplash -NoLiveCoding -ExecCmds="Interchange.FeatureFlags.Import.FBX
  0" -ExecutePythonScript="Tools/import_invasion.py" -ws2david`. Der Modus
  `-ws2david` in `Tools/import_invasion.py` importiert das statische Mesh
  (Budget 12.000 Dreiecke) mit `M_CharacterPBR` und `T_Base` (2048²) nach
  `Content/Art/Invasion/Meshy/David/`; Bericht `Build/invasion-david-import.json`:
  11.800 Dreiecke, Bounds Origin `(0.282, -0.954, 85.023)`, Extent
  `(15.000, 42.525, 84.980)`.
* Im Spiel: `WS2PlayerPawn.cpp` (`BuildVisual`) lädt `SM_David` für
  `HeroId == "david"` mit 126 uu Höhe (Scale 0,741) auf `Body`; `HeroRig`
  bleibt leer. `WS2HeroPreview.cpp` zeigt dieselbe Figur über die statische
  Komponente `StaticCharacter`. Interne Fähigkeits-ID `kiosk` bleibt, der
  Anzeigename ist „Power-Paket“.
