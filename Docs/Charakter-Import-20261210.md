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
Der Importbericht liegt unter `Saved/WS2/character_import.json`.

Der FBX-Import läuft mit `import_uniform_scale = 0.01`. Damit liegt das
**Asset selbst** auf 170 uu (Jasmin/Ulrike) bzw. 58,6 uu (Henry), nicht erst
nach der Laufzeit-Normierung. Die 42-Eck-Hilfskugel der Meshy-Szene wird beim
Import verworfen; importiert wird `WS2_<Name>_Mesh`.

## Maßstab: 1.700 m

Die **1.700-m-Fixdateien** werden importiert. Die 1.800-m-Kopien bleiben
unverändert als Alternativen auf `D:/WS2-Charakter-Fix-20261209`.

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
* **Idle-Ersatz:** Die gelieferte `*_Fix_Stand.glb` enthält **keine**
 Animationsspur (Blender: `ACTIONS []`), nur die Ruhepose. Der importierte
  Idle-Take ist deshalb 0,042 s lang und entspricht der T-Pose. Im Spiel wird
  im Stand der Walk-Take mit Rate 0,25 abgespielt, sobald der Idle-Take
  kürzer als 0,1 s ist; beim Gehen/Laufen greift die normale Gait-Auswahl.
  Das ist ein bewusster Fallback, kein verdeckter Rig-Fehler.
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

`WS2.Characters.CandidateAssets` prüft Mesh, Skeleton, Knochenzahl,
Hand-/Kopfknochen, Asset-Höhe, alle Takes **und drei LODs**.

* Ergebnis `Result={Success}`, Exit 0.
* Log: `D:/WS2-Candidate-20261210/character_asset_test4.log`.
* Report: `Saved/WS2/Automation4/`.
* Importbericht: `Saved/WS2/character_import.json`, 0 Fehler.

Gemessene Asset-Werte:

| Figur | Knochen | Höhe | LOD0 / LOD1 / LOD2 |
|---|---:|---:|---|
| Jasmin | 29 | 170,0 uu | 15.408 / 5.208 / 2.946 |
| Ulrike | 29 | 170,0 uu | 15.480 / 5.203 / 2.998 |
| Henry | 66 | 58,6 uu | 12.559 / 4.393 / 2.527 |

### Laufzeit

* Jasmin: `Evidence/Jasmin_Close_Final.png`, `Evidence/jasmin_close_final_runtime.log`.
  Trace: `Evidence/jasmin_final_trace.log`: `HERO RIG hero=jasmin
  mesh=SK_Jasmin clip=idle:SK_Jasmin_Idle,walk:SK_Jasmin_Walk,run:SK_Jasmin_Run
  height=126.0 grip=hand_r source=meshy separateClips=1 clips=3`.
* Ulrike: `Evidence/Ulrike_Close_Final.png`, `Evidence/ulrike_final_trace.log`:
  `HERO RIG hero=ulrike mesh=SK_Ulrike
  clip=idle:SK_Ulrike_Idle,walk:SK_Ulrike_Walk,run:SK_Ulrike_Run height=120.0
  grip=hand_r source=meshy separateClips=1 clips=3`.
* Henry: fünf Clips in `Saved/Screenshots/Characters/Henry_Idle|Walk|Run|Growl|
  Lunge.png`; Trace `Evidence/Henry_close_trace.log`:
  `HENRY RIG mesh=SK_Henry bones=66 clips=idle:1,walk:1,run:1,growl:1,lunge:1
  height=58.6 scale=1.000` und fünf `HENRY PROOF clip=… rig=1`-Zeilen.
* Alle Aufnahmen zeigen die Figuren ohne T-Pose, ohne abgetrennte Glieder und
  mit Fußkontakt. Henrys fünf Posen sind in den Bildern unterscheidbar
  (Idle/Walk/Run/Growl/Lunge).
* Der Beweislauf nutzt eine eigene 55°-Kamera (`-ws2charproof`); die
  Spielkamera bleibt unverändert. Der fremde UE-Prozess und `D:/WS2-R114`
  wurden nicht angefasst.

### Build

`Result: Succeeded`, Exit 0, Log
`D:/WS2-Candidate-20261210/build_lodtest.log`.

## Offen / Grenzen

* Ein Idle-Take mit echter Standanimation fehlt in den Quellen; der
  Walk-Fallback ist dokumentiert und sichtbar geprüft, aber kein
  Künstler-Idle.
* Die generierten LODs sind keine Bindung der separaten Quell-LOD-GLB; sie
  wurden in UE aus LOD0 erzeugt.
* Kein Retarget auf das UE-Mannequin, kein Android-/Paketlauf in diesem
  Durchgang. Porträts, Titelbild, Audio Welle 2 und 1.1.13 bleiben unberührt.
