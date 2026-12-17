# Tauben, Waffenhaltung und Darts – Stand 10. Dezember 2026

Arbeitsbaum: `D:/WS2-Tauben-20261210/WiesbadenSurvivors2`
Branch: `ws2/tauben-waffen-20261210`, Basis `0d87bea` (Gameplay-Baum, sauberer Stand)
Engine: UE 5.9, **kein Unreal-Build und kein Unreal-Lauf in diesem Stand** (Live-Coding-Sperre durch fremden Editor PID 25548; D: unter dem 20-GiB-Gate).

Dieser Stand setzt die Nutzerprioritäten vom 10.12.2026, 12:23/12:25 um, soweit das
ohne exklusives Unreal-Fenster und ohne Gerät belegbar ist. Er ändert keine fremden
Arbeitsbäume und beendet keine fremden Prozesse.

## 1. Höchstens drei Tauben gleichzeitig

**Vorher:** `taubenschwarm` schoss je Auslösung 3 bis 6 Projektile (`pellets` in
`Data/weapons.csv`, Stufen 0–3). Es gab keine Obergrenze über Auslösungen hinweg und
keine gemeinsame Grenze für zwei Spieler.

**Jetzt:**

- `Source/WS2Gameplay/Public/WS2Crowd.h`: `AWS2Crowd::MaxVisibleDoves = 3` und
  `LiveDoveCount()`.
- `Source/WS2Gameplay/Private/WS2Crowd.cpp`: `SpawnProjectileEx` zählt vor dem Spawn
  alle noch fliegenden Tauben (`LiveDoveCount`), bildet `Budget = 3 - live` und kürzt
  die Anzahl auf dieses Budget. Ist das Budget 0, wird nichts gespawnt. Die Grenze
  gilt damit über alle Auslösungen, alle Waffen und beide Spieler; sie sitzt auf der
  Autorität, weil nur die Autorität Projektile erzeugt.
- `Source/WS2Gameplay/Private/WS2WeaponComponent.cpp`: nur `taubenschwarm` setzt
  `EWS2ProjectileSilhouette::Dove`.
- `Source/WS2Gameplay/Public/WS2WeaponVisualTypes.h`: neuer Wert `Dove` (am Ende der
  Enum, damit bestehende replizierte Werte gleich bleiben).
- `Source/WS2Gameplay/Private/WS2FriendlyProjectileRender.cpp`: eigener Tauben-Look aus
  drei Teilen (Rumpf plus zwei Flügel), gedämpftes Taubengrau, höchstens drei Teile je
  Taube. Kein neuer Textur- oder Mesh-Ladevorgang; die vorhandene Instancing-Bahn wird
  weiterbenutzt.

**LAN:** Der Host spawnt und kappt; Gäste sehen die replizierten Zeilen
(`FWS2NetProjectile.Silhouette`) und rechnen nichts nach. Es gibt also keine zweite,
abweichende Grenze auf dem Client.

## 2. Automatisches Zielen nur in Reichweite

- `WS2WeaponComponent.cpp`: `TargetRange` ist jetzt die Waffenreichweite. Nur der
  dauerhafte Wasserstrahl behält `Range * 1.4f`, weil seine Schadenslinie dort endet,
  wo sie gezeichnet wird.
- `WS2PlayerPawn.cpp` (`FindTarget`): statt fester 1400 Einheiten gilt
  `Weapon->GetRange()`. Das ist der Wert, den Waffe und Anzeige ohnehin benutzen.
- Manueller Dartwurf (`FireFromInput`): Zielhilfe nur noch innerhalb `GetRange()`,
  nicht mehr 2500 Einheiten weit.

## 3. Natürliche Waffenhaltung und -drehung

- Ohne Gegner in Reichweite folgt die Blickrichtung (und damit die gehaltene Waffe)
  der letzten echten Bewegungsrichtung (`LastMoveDirection` in `ApplyMovementStep`).
  Vorher blieb die Figur in die alte Richtung stehen.
- Die Blickrichtung dreht mit begrenzter Rate (900°/s, `LastAimAt`) auf das Ziel,
  statt in einem Bild seitlich zu springen. Bei 20 Hz sind das 45° je Bild, bei 60 Hz
  15°. Die Trefferlogik ist unverändert: `FireAt` bekommt weiter die Zielposition
  direkt übergeben, nicht die geglättete Blickrichtung.
- Nur die Autorität rechnet `FindTarget`; der Gast bekommt `AimDir` repliziert.

## 4. Darts lesbar

- `WS2FriendlyProjectileRender.cpp`: Der Dart-Look besteht jetzt aus dem vorhandenen
  `SM_WS2Starter_dart`-Körper und **einer** kurzen, schwachen Spur dahinter
  (Helligkeit 0,44, Länge 20 Einheiten). Die Teile dürfen einzeln ein eigenes Mesh
  nennen (`FProjectilePart::OwnMesh`), die Helligkeit entscheidet jetzt unabhängig vom
  Autor-Mesh über die Spur-Größe. Damit bleibt der Pfeil schlank und die Fluglinie
  lesbar; es gibt keine Wolke und keinen Blitz.
- Einschlag und Bullseye waren bereits vorhanden und bleiben unverändert: Der
  Dart-Einschlag zeichnet einen Punktkontakt mit zwei kurzen Splitter-Glints
  (`WS2WeaponEffects.cpp`, `bDartContact`), die Zwölf-Pfeile-Ultimate zeichnet zwölf
  eigene Bahnen, einen Bullseye-Ring und das Wort `BULLSEYE`
  (`WS2PlayerController.cpp`, `DartVolley`/`Bullseye`). Flugzeit 0,28 s, Bullseye
  0,85 s (`Source/WS2Core/Public/WS2Dart.h`).

## 5. Geprüft (wirklich ausgeführt)

`python Tools/check_doves_and_darts.py` → **RESULT PASS**, Exit 0 (am 17.12.2026
auf den Stand 1.1.36 nachgezogen; alle Prüfungen inklusive T4-Taubenstufe bestehen).
Bericht: `Build/doves-darts-check.md` (nicht versioniert).

Belegt durch diesen Lauf:

| Bereich | Ergebnis |
| --- | --- |
| Tauben-Obergrenze, Quelle | genau eine Konstante `MaxVisibleDoves = 3`, Kappung und Abbruch bei Budget 0 im Spawnpfad, Zählung über alle Projektile |
| Tauben-Obergrenze, Zahlen | Stufen 0–3 (3/4/5/6 Pellets, 0,62–0,50 s): Spitze **3** bei einem Spieler, Spitze **3** bei zwei Spielern mit versetzten Auslösungen, 20 und 60 Hz |
| Autoziel | `TargetRange` = Waffenreichweite, nur der Strahl behält 1,4×; 470er Waffe zielt nicht auf 480, zielt auf 460; alte 1400 Einheiten sind aus `FindTarget` entfernt |
| Drehung | begrenzte Rate vorhanden, Bewegungsrichtung als Rückfall vorhanden |
| Darts 20/60 Hz | Ankunftszeit-Differenz 16,7–33,3 ms, jeweils innerhalb eines 20-Hz-Bildes; Positionsfehler 12,5–21,0 Einheiten gegenüber 23,8–31,0 Einheiten je 20-Hz-Schritt |
| Ultimate | 12 Bahnen, gemeinsame Flugzeit für Ankündigung, Einschlag und Fenster |
| Grafikbudget | Taube 3 Teile, Dart 2 Teile, kein neuer Texturlader, weiterhin höchstens 3 Teile je Geschoß |

## 6. **Nicht** geprüft (ehrlich offen)

- **Kein Unreal-Build und kein Compile.** Es lief kein exklusives Unreal-Fenster; in
  der Koordinationsdatei sind fremde Editoren, Cooks und Live Coding vermerkt. Die
  C++-Änderungen sind damit **nicht kompiliert** und nicht gestartet.
- **Kein Laufzeittest** im Spiel: keine echten Tauben im Bild, keine Sichtprüfung der
  Waffenhaltung, kein Dartflug mit Bild.
- **Kein LAN-Test** mit zwei Prozessen oder zwei Geräten.
- **Kein Android-Build, keine APK, kein Gerät.**
- Die Zahlen in Abschnitt 5 sind Formel- und Quellprüfungen, keine Messung im Spiel.

## 7. Automatischer Beweis (-ws2dovetrace / -ws2doveproof)

Zusätzlich zum statischen Prüfskript gibt es jetzt einen echten Laufbeweis,
der im Spiel selbst geschrieben wird:

- `Source/WS2Gameplay/Private/WS2DoveProof.cpp`, gesteuert von
  `AWS2Crowd::StepDoveProof()` (aufgerufen aus `AWS2Crowd::Tick()`).
- Flag: `-ws2doveproof` (zusätzlich `-ws2trace=<datei>` für die Zeilen).
- Phase 1 (6 s, ein oder zwei Spieler): beide Spieler bekommen `taubenschwarm`
  Stufe 3 (6 Pellets). Jeder schießt auf einen Dummy in 430 Einheiten
  Entfernung. Das Protokoll zählt fliegende Tauben pro Bild und verlangt
  `max <= 3`. Mindestens eine Folgeauslösung muss wegen Budget 0 verweigert
  worden sein (`capped > 0`).
- Phase 2 (2,5 s): Waffe auf `pistol` (Reichweite 470), Dummy auf genau
  480 Einheiten. Erwartung: keine einzige Auslösung.
- Phase 3 (1,5 s): Dummy auf 460 Einheiten. Erwartung: mindestens eine
  Auslösung.
- Ergebniszeile: `DOVE PROOF RESULT PASS maxDoves=3 limit=3 far=480 ...`.

Startskript: `Tools/run_dove_proof.py` (Solo- und LAN-Phase, liest die
`-ws2trace`-Dateien aus und gibt `DOVE_PROOF_OK` / `DOVE_PROOF_FAILED` aus).

## 8. Schaden je Sekunde unter der Drei-Tauben-Grenze

Die Grenze ist eine Lesbarkeitsregel, nicht eine Schadensregel. Weil jede
Auslösung 4 bis 6 Pellets anfordert, aber nur drei gleichzeitig fliegen dürfen,
verliert die höhere Stufe rohen Schaden je Sekunde:

| Stufe | Pellets angefordert | Schaden | Cooldown | DPS ohne Grenze | DPS mit Grenze | Änderung |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | 3 | 9 | 0,62 s | 43,5 | 43,5 | 0 % |
| 1 | 4 | 14 | 0,58 s | 96,6 | 72,4 | −25 % |
| 2 | 5 | 23 | 0,54 s | 213,0 | 127,8 | −40 % |
| 3 | 6 | 37 | 0,50 s | 444,0 | 222,0 | −50 % |

Modell: `DPS = Schaden × min(Pellets, 3) / Cooldown`. Die Flugzeit der Tauben
(0,4–0,6 s) ist kürzer als der Cooldown, deshalb begrenzt der Cooldown, nicht
 die Flugzeit. Die Tauben zielen homing (3,2–4,2), treffen also auf bewegte
 Ziele häufiger als starre Projektile; die Tabelle zeigt den Rohwert.

Folge: Wer die höhere Stufe nicht schwächen will, muss den Schaden pro Taube
oder den Cooldown nachjustieren (z. B. Stufe 3 Schaden 37 → 74 bei 3 Tauben,
 oder Cooldown 0,50 → 0,25 s). Das ist eine Balance-Entscheidung, die hier
 nicht ohne Nutzerfreigabe umgesetzt wird.

Zusätzlich wurde ein Fehler behoben: `UWS2WeaponComponent::FireAt` setzte
`Hits` und `LastBehavior` auf die angeforderten Pellets (`Pellets`), nicht auf
die wirklich gespawnten Tauben. `SpawnProjectileEx` gibt jetzt die wirklich
 gespawnte Anzahl zurück; `Hits` und `LastBehavior` (jetzt mit `spawned=`)
 nutzen diesen Wert. Heilung über `TierData.Heal * Hits` skaliert damit nicht
 mehr mit nicht-existenten Tauben.

## 9. Testplan für das nächste freie Fenster

```text
# 1. Speicher- und Prozess-Gate (nicht umgehen)
python Tools/check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9

# 2. Editor-Build
"D:/Epic-Unreal/UE_5.9/Engine/Build/BatchFiles/Build.bat" WiesbadenSurvivors2Editor Win64 Development -Project="D:/WS2-Tauben-20261210/WiesbadenSurvivors2/WiesbadenSurvivors2.uproject"

# 3. Tauben sichtbar prüfen (gerendert, Trace an)
UnrealEditor.exe WiesbadenSurvivors2.uproject "L_Arena?autostart=1?arena=kurpark" -game -ws2dovetrace -ws2weaponvisualtrace -ws2darttrace

# 4. LAN-Beweis wie im Projekt üblich
python Tools/run_packaged_mp_proof.py
```

Abzunehmen ist dabei:

1. `DOVE CAP live=<n> requested=<m> budget=<k>` erscheint, `live` bleibt ≤ 3, auch bei
   zwei Spielern und bei mehreren Auslösungen hintereinander.
2. Ein Gegner bei 480 Einheiten löst mit einer 470er Waffe keinen Schuss aus; ab 470
   nach innen schon.
3. Die Figur dreht beim Laufen in die Laufrichtung, sobald nichts in Reichweite ist,
   und zieht bei einem Ziel in Reichweite sichtbar nach, ohne Sprung.
4. Ein Dart ist im Flug als schlanker Pfeil mit kurzer Spur zu erkennen, Einschlag
   ohne Wolke; die Ultimate zeigt zwölf Bahnen und einen Bullseye-Ring.
5. Android: dieselben Punkte auf dem Gerät, Dauerbildrate vor/nach dem Vergleich.

## 10. Übergabe

Die Änderungen liegen **uncommittet** im Arbeitsbaum (die Projektregel in `AGENTS.md`
verbietet Commits ohne ausdrückliche Freigabe). Als Sicherung liegt ein Patch daneben:

```text
git diff > D:/WS2-Tauben-20261210/ws2-tauben-waffen-20261210.diff
```

Übernahme in den Hauptstand:

```text
git -C D:/WS2-Gameplay-20261210 fetch D:/WS2-Tauben-20261210/WiesbadenSurvivors2 ws2/tauben-waffen-20261210
git -C <Zielbaum> merge --ff-only ws2/tauben-waffen-20261210   # oder cherry-pick der Dateien
```

Berührte Dateien: `WS2Crowd.h`, `WS2Crowd.cpp`, `WS2WeaponComponent.cpp`,
`WS2PlayerPawn.h`, `WS2PlayerPawn.cpp`, `WS2WeaponVisualTypes.h`,
`WS2FriendlyProjectileRender.cpp`, neu `Tools/check_doves_and_darts.py`.
