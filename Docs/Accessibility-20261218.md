# Statusanzeigen und Barrierefreiheit (18. Dezember 2026)

Statusanzeigen auf dem Bodenring sind jetzt zusätzlich zur Farbe und den
Partikeln an festen Formen erkennbar. Eine neue Option „Weniger Blitzen“ dämpft
Vollbild-Blitze. Die bestehende Option für Kameraeffekte deckt Kamerawackeln ab;
die linkshändige Touch-Anordnung war bereits vorhanden und ist geprüft.

## Feste Statusformen am Bodenring

- Neu `WS2StatusGlyphs.h/.cpp` (Gameplay, privat): reine, zeitunabhängige
  Geometrie in der Bodenebene (X = Bild oben, Y = Bild rechts) und feste
  Signaturen für die fünf Status:
  - Gift: drei Punkte (`pips:3`)
  - Brand: Dreieck (`triangle:3`)
  - Verlangsamung: Quadrat (`square:4`)
  - Markierung: Kreuz (`cross:2`)
  - Betäubung: zwei parallele Balken (`equals:2`)
- `AWS2Crowd::EnsureEnemyStatusMeshes` legt zusätzlich fünf Instanced-Layer
  `EnemyStatusGlyphLayers` (Cube, hellere Ringfarbe) an. `DrawEnemyStatus`
  zeichnet die Form jedes aktiven Status an einem festen Winkel des Rings
  (`Type * 72°`), aufrecht in Bildkoordinaten und ohne Zeitterm; Ringbalken und
  Partikel bleiben wie bisher in Farbe und Bewegung erhalten. Die Formen sind
  monochrom unterscheidbar und bleiben auch auf kleinen Bildschirmen lesbar.
- Die bestehende Statusfarbe und die Partikel bleiben unverändert; die Formen
  sind eine zusätzliche, immer sichtbare Unterscheidung.

## Option „Weniger Blitzen“

- `WS2InterfaceStyle::ReduceFlashEnabled`, `SetReduceFlashEnabled`,
  `FlashScale` (1,0 normal, 0,2 bei „Weniger Blitzen“) und `FlashAlpha`
  (skaliert einen Vollbild-Alphawert) in `WS2UI`.
- Gespeichert unter `[WS2.Interface] ReduceFlash` in
  `GGameUserSettingsIni`; `WS2VideoOptions::ResetAll` setzt die Option zurück.
- HUD (`WS2Hud.cpp`): Treffer-Vollbild (`PaintHurtOverlay`, Tint und
  Herzschlag-Rahmen) sowie der Laden-Schelle-Blitz (`OnPaint`) laufen über
  `FlashAlpha`. Damit sind Blitze bei „Weniger Blitzen“ auf ein Fünftel
  gedämpft, bleiben aber schwach sichtbar.
- Optionen (`WS2PlayerController.cpp`, Karte `LESBARKEIT UND FARBEN`): Knopf
  `Weniger Blitzen · AN/AUS` plus Erklärungstext. Der Text nennt auch die
  Kamerawackel-Einstellung und die festen Statusformen.

## Kamerawackeln und Linkshänder-Touch

- **Kamerawackeln:** Die bestehende Einstellung `KAMERAEFFEKTE VOLL`,
  `KAMERAEFFEKTE REDUZIERT` (Skala 0,40) und `KAMERAEFFEKTE AUS` (Skala 0) in
  `WS2ImpactMotion` skaliert alle Kamerastöße in `WS2ArenaCamera` (Impact,
  Treffer, Laden-Schelle), außerdem Gegner-Auflösung und Titelbewegung. Der
  Erklärungstext bei „Weniger Blitzen“ verweist jetzt ausdrücklich darauf.
  Neuer Automationstest `WS2.Options.CameraEffectsScale` prüft, dass die
  aktive Skala zum Modus-Label passt.
- **Linkshänder-Touch:** `WS2Touch::FLayout::bLeftHanded` wird unter
  `[WS2.Touch] LeftHanded` gespeichert, tauscht im Overlay D-Pad und
  Gesichtsknöpfe samt Randausrichtung und ist in den Optionen als
  `Touch-Hand · Linkshänder/Rechtshänder` umschaltbar. Keine Codeänderung in
  diesem Schritt; `WS2.Input.Touch.Config` (Round-Trip inkl.
  `bLeftHanded`) ist grün.

## Tests und Belege

- Editor-Build: `RELEASE_BUILD_OK` (`Build/release_editor_accessibility.log`).
- Headless-Automation (`UnrealEditor-Cmd.exe -NullRHI`, `Automation RunTests
  WS2.`): 133/133 `Success`, 0 `Fail`. Neu:
  - `WS2.Combat.StatusGlyphs.Shapes`: fünf unterschiedliche Signaturen und
    Labels, erwartete Balkenzahlen 3/3/4/2/2, Gift nur kurze Pip-Segmente,
    übrige Formen lange Balken, Koordinaten im Einheitsquadrat, deterministische
    und zeitunabhängige Geometrie.
  - `WS2.Options.ReduceFlash`: Standard aus (Skala 1, Alpha unverändert), an
    (Skala 0,2, `FlashAlpha(0,43) = 0,086`), Persistenz in
    `[WS2.Interface] ReduceFlash`, aus schreibt wieder `false`.
  - `WS2.Options.CameraEffectsScale`: Skala passt zu
    `KAMERAEFFEKTE VOLL/REDUZIERT/AUS` (1/0,4/0).
  - Erweitert `WS2.Options.ResetAllDefaults`: „Weniger Blitzen“ wird
    zurückgesetzt.
- Python: 208 Tests OK (`Build/python_accessibility.log`).
- `git diff --check` grün; `python Tools/package_windows_release.py
  --check-docs` → `DOC_ARTIFACTS_OK`.
- Belege: `Docs/evidence/accessibility-20261218/`.
- Gerenderte Sichtprüfung (Editor-Build, WARP, 1280×720, getrenntes `-UserDir`):
  `Docs/evidence/visual-checks-20261218/hud/status_glyphs.png` zeigt fünf
  Panzer mit Gift (drei Punkte), Brand (Dreieck), Verlangsamung (Quadrat),
  Markierung (Kreuz) und Betäubung (zwei Balken); Log
  `STATUS PROOF SETUP result=PASS spawned=5`. Die Options-Screenshots zeigen
  `Weniger Blitzen`, die volle Statusformen-Hilfe und `KAMERAEFFEKTE`
  (`OPTIONS PROOF DONE mode=desktop fails=0`, `inside=1`, `textInside=1`).
  Touch: `options_touch.png` und `options_touch_left.png` zeigen
  `TOUCH-LAYOUT` und `Touch-Hand` von `Rechtshänder` auf `Linkshänder`
  (`OPTIONS PROOF TOUCH HAND before=0 after=1 result=PASS`, Config
  `[WS2.Touch] LeftHanded=True`). `hud/touch_hud_left.png` zeigt die
  linkshändige Anordnung (Gesichtsknöpfe links, D-Pad rechts);
  `hud/touch_hud_right.png` ist die rechtshändige Basis.

## Offene Grenzen

- Die Sichtprüfung lief offscreen per WARP (Software-D3D12), nicht auf einem
  Touch-Gerät. Keine Graustufen-/Farbsehschwäche-Simulation, kein
  Blitzvergleich im laufenden Gefecht und keine Linkshänder-Bedienung mit
  echtem Finger. Die Sichtprüfung fand zuvor einen Layoutfehler: Linkshändig
  rutschten beide Knopfgruppen zur Bildmitte und überdeckten die
  Erste-Schritte-Karte; `WS2TouchControls.cpp` hält die Gruppen jetzt an den
  äußeren Rändern und tauscht nur ihre Seiten.
- Keine Änderung an bestehenden Statusfarben/Partikeln, kein neues
  Kamerawackel-Verhalten (die vorhandene Option wurde nur deutlicher verknüpft
  und getestet).
- Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete blieben
  unberührt.
