# Charakter-Import 2026-12-10

## Ergebnis

| Figur | Quelle (SHA-256 gekürzt) | Import |
|---|---|---|
| Jasmin | `Jasmin_Fix_Stand/Walking/Running.glb` (`b0081a37…`, `54364763…`, `63ce3d10…`) | `SK_Jasmin` + `SK_Jasmin_Idle/Walk/Run`, 29 Knochen |
| Ulrike | `Ulrike_Fix_Stand/Walking/Running.glb` (`5c7f0641…`, `1f45de34…`, `98c584ac…`) | `SK_Ulrike` + `SK_Ulrike_Idle/Walk/Run`, 29 Knochen |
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

Die Idle-FBX davor (optional, bereits im Repo):

```
"C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b \
  --python Tools/bake_character_idle.py
```

Der zweite Lauf überschreibt nur `SK_Jasmin_Idle` und `SK_Ulrike_Idle`; der
Importbericht wird vom ersten Lauf geschrieben. Die früher gesetzten, aber
wirkungslosen Optionen `automated_import_should_detect_import_type`,
`import_mesh_lods`, `lod_number` und `auto_compute_lod_distances` sind entfernt;
LODs entstehen bewusst erst danach über `RegenerateLOD`.

## Maßstab: 1.700 m

Die **1.700-m-Fixdateien** werden importiert. Die 1.800-m-Kopien liegen als
vollständiger, benannter Alternativsatz unter
`D:/WS2-Charakter-Fix-20261209/06-1.800-Alternativen/` (Jasmin und Ulrike,
je Stand/Walking/Running/LOD1/LOD2; Faktor `1800/1700`, Hashes in
`SHA256.txt`, Begründung in `README.md`). Verifiziert: Stand-Mesh-Höhe je
1,800 m. Beide Varianten bleiben damit auffindbar; importiert ist 1.700 m.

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
  Reproduktion:

  ```
  "C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b \
    --python Tools/bake_character_idle.py
  ```

  Das Skript schreibt die Ein-Frame-FBX nach `Art/Export/Invasion/Meshy`;
  ein abweichender Byte-Hash ist möglich, weil Blender den FBX-Container neu
  schreibt. Die Pose (ein Frame aus `|Walk`) ist die geprüfte Zusage.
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
(29/29/66), Hand-/Kopfknochen, Asset-Höhe (170 ± 1 uu bzw. 58,6 ± 0,5 uu),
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
| Jasmin | 29 | 170,0 uu | 15.408 / 5.208 / 2.946 |
| Ulrike | 29 | 170,0 uu | 15.480 / 5.203 / 2.998 |
| Henry | 66 | 58,6 uu | 12.559 / 4.393 / 2.527 |

Hinweis: `height_cm` im JSON ist die **Asset-Höhe** (170/170/58,6 uu, aus
`bounds`). Das frühere Laufzeitziel steht getrennt als `runtime_height_cm`
(Jasmin 126, Ulrike 120, Henry 58,6).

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
  „Dreiviertel“ liegt 45° daneben. Der fremde UE-Prozess und `D:/WS2-R114`
  wurden nicht angefasst.

### Build

`Result: Succeeded`, Exit 0. Log `Evidence/build_final.log`, erzeugt aus dem
finalen Quellstand. Die früheren Kamera-Zwischenstände bleiben in
`Evidence/build_front2.log` und `Evidence/build_quarter2.log` als Historie.

## Offen / Grenzen

* Der Idle-Take ist aus einem Walk-Frame gebacken und kein Künstler-Idle;
  die Quellen enthalten keine echte Standanimation. Der Walk-Fallback bleibt
  nur für fehlende oder zu kurze Takes.
* Die generierten LODs sind keine Bindung der separaten Quell-LOD-GLB; sie
  wurden in UE aus LOD0 erzeugt.
* Kein Retarget auf das UE-Mannequin, kein Android-/Paketlauf in diesem
  Durchgang. Porträts, Titelbild, Audio Welle 2 und 1.1.13 bleiben unberührt.
