# Leistung und automatische Qualität (18. Dezember 2026)

Dichte Wellen bleiben das teuerste Szenario. Das Spiel hat jetzt eine
automatische Qualitätsstufe mit festem Bildzeit-Ziel von 60 FPS, einen
Optionsschalter dafür und einen reproduzierbaren Benchmark-Lauf mit
Empfehlung und JSON-Beleg.

## Automatische Qualität

- `WS2AutoQuality` (`Source/WS2Gameplay/Public/WS2AutoQuality.h`,
  `Private/WS2AutoQuality.cpp`): Ziel `60 FPS` bzw. `16,667 ms`. Ein reiner
  Controller (`FController`) misst reale Frame-Zeiten mit 2 s Aufwärmzeit,
  1 s Messfenster und 3 s Abkühlzeit. Nach unten geht es bei einem
  Fenster-Mittel über `Ziel * 1,12` (`18,67 ms`), nach oben erst unter
  `Ziel * 0,72` (`12 ms`). Die Hysterese und die Abkühlzeit verhindern ein
  Hin-und-her-Schalten; ein einzelner langer Frame wird auf höchstens 1 s
  begrenzt.
- Vier Stufen bilden die vorhandenen Qualitätsgruppen und die Effektdichte ab:

  | Stufe | Qualität | Effektdichte |
  | --- | --- | --- |
  | 0 | NIEDRIG | MINIMAL |
  | 1 | MITTEL | REDUZIERT |
  | 2 | HOCH | VOLL |
  | 3 | EPISCH | VOLL |

- Persistenz: `[WS2.Graphics] AutoQuality` (`True`/`False`), Standard **AN**.
  `-ws2autoquality=0/1` überschreibt den Wert für einen Lauf.
  `WS2VideoOptions::ResetAll` setzt Auto-Qualität wieder auf AN.
- `WS2EffectDensity::SetLevel(Level)` setzt die Effektdichte direkt und
  speichert sie; `WS2VideoOptions::ApplyAutoQualityTier(Tier)` setzt Qualität
  und Effektdichte gemeinsam, erhält die Render-Skalierung und speichert.
- Laufzeit: `AWS2PlayerController::TickAutoQuality` läuft nur im lokalen,
  aktiven Gameplay (nicht im Menü, Pause, Chat, Ergebnis oder Benchmark). Es
  startet auf der aktuellen Qualitätsstufe, übernimmt eine manuelle
  Qualitätsänderung als neuen Startpunkt und schreibt bei einer Änderung
  `AUTOQUALITY tier=<n> reason=slow|fast avgMs=<ms> quality=<Label> density=<Label>`.
- Optionen unter **BILD UND BEWEGUNG**: Knopf
  `Auto-Qualität · AN · ZIEL 60 FPS` bzw. `· AUS` mit Erklärtext zu den Stufen,
  dem Ziel und dem festen Betrieb bei AUS.
- Benchmark-Läufe sind von der Fokus-Pause ausgenommen
  (`IsFocusPauseDisabled` erkennt `-ws2benchmark`), damit sie aus einem
  Terminal oder Hintergrundprozess nicht anhalten.

## Benchmark-Lauf

- Aufruf: `-ws2benchmark` (oder `-ws2benchmark=1`) mit optional
  `-ws2benchmarkseconds=<1..20>` (Standard 4) und
  `-ws2benchmarkenemies=<20..1200>` (Standard 300). Ein Benchmark macht den
  Spieler unverwundbar, schaltet Screenshots aus und nutzt eine volle Welle.
- `AWS2GameMode::TickBenchmark` friert den Wellendirektor ein, leert pro Stufe
  die Menge und spawnt die dichte Benchmark-Horde neu. So sieht jede Stufe
  dieselbe Gegnerzahl. Jede Stufe hat 0,5 s Beruhigung und dann die gewählte
  Messdauer; gesammelt werden die echten Frame-Zeiten aus `FrameSamples`.
- Reine Auswertung in `WS2Benchmark` (`Public/WS2Benchmark.h`,
  `Private/WS2Benchmark.cpp`): `ComputeStats` liefert Frames, Ø-FPS,
  Ø-Frame-Zeit, p95-Frame-Zeit und minimale FPS; `MeetsTarget` prüft den
  Durchschnitt gegen das Ziel; `RecommendTier` wählt die höchste Stufe, die
  das Ziel erreicht, sonst Stufe 0. `BuildJson` erzeugt den Bericht.
- Der Lauf schreibt `Saved/WS2/benchmark.json`, loggt
  `WS2 BENCHMARK STAGE START`, `WS2 BENCHMARK STAGE DONE` je Stufe und
  `WS2 BENCHMARK COMPLETE recommendedTier=<n> …`, stellt die ursprünglichen
  Qualitätsgruppen, Render-Skalierung, Effektdichte und den Auto-Schalter
  wieder her und beendet sich.
- `benchmark.json` enthält Arena, Gegnerzahl, Sekunden pro Stufe, Ziel,
  Empfehlung, alle vier Stufen mit Messwerten und `meetsTarget`, CPU/GPU sowie
  den Hinweis, dass ein `-nullrhi`-Lauf nur CPU und Game-Thread misst.

## Tests und Belege

- Editor-Build: `RELEASE_BUILD_OK` (`Build/release_editor_autoquality.log`).
- Headless-Automation (`Automation RunTests WS2.`): 137/137 `Success`, 0 `Fail`
  (`Build/automation_autoquality.log`). Neu:
  - `WS2.Options.AutoQuality`: Aufwärmzeit, Messfenster, Absenken bei 20 FPS,
    Abkühlzeit, Hysterese bei 71 FPS (kein Anheben), Anheben bei 100 FPS,
    Grenzen 0/3, Determinismus, Persistenz/Toggle/Reset, direkte Effektdichte
    und Stufenabbildung inkl. Erhalt der Render-Skalierung.
  - `WS2.Benchmark.Policy`: Statistik (ungültige Frames, 50/100 FPS, p95,
    Minimumpfad), Zielprüfung, Empfehlung (höchste bestandene Stufe, sonst 0,
    leer), JSON-Felder.
  - `WS2.Options.ResetAllDefaults` erweitert: Auto-Qualität wird beim
    Zurücksetzen wieder AN.
- Ein bestehender Unity-Namenskonflikt in `WS2StatusGlyphTest.cpp`
  (`Signatures` gegen die gleichnamige Konstante in `WS2StatusGlyphs.cpp`) trat
  durch die geänderte Build-Gruppierung auf und wurde in `GlyphSignatures`
  umbenannt; keine Verhaltensänderung.
- Headless-Proof (`-nullrhi`, `L_Arena?autostart=1?arena=kurpark?hero=leonidas`,
  `-ws2benchmark -ws2benchmarkseconds=1 -ws2benchmarkenemies=100`): Exit 0,
  alle vier Stufen durchlaufen, `recommendedTier=3`; Auszug und JSON unter
  `Docs/evidence/autoquality-20261218/` (`benchmark_proof.json`,
  `benchmark_proof_log.txt`). Der Lauf misst hier etwa 515–528 FPS im
  CPU/Game-Thread; das sind ausdrücklich keine GPU-Werte.
- Python: 208 Tests OK (`Build/python_autoquality.log`).
- `git diff --check` grün; `python Tools/package_windows_release.py
  --check-docs` → `DOC_ARTIFACTS_OK`.

## Offene Grenzen

- Keine echte Messung auf schwächeren Laptops oder Android-Telefonen in diesem
  Lauf. Der Headless-Lauf mit `-nullrhi` misst keine GPU und keine Wärme; die
  FPS-Zahlen sind nur ein Funktionsnachweis, keine Geräteeinordnung.
- Die automatische Stufe nutzt die vorhandenen Qualitätsgruppen und die
  Effektdichte. Eigene Schatten-/Partikel-Budgets je Stufe über diese beiden
  vorhandenen Regler hinaus wurden nicht neu eingeführt; die Effektdichte
  steuert bereits Akzentbudget, Partikelzahl und Sekundäreffekte.
- Gerenderte Sichtprüfung (WARP, 1280×720): `desktop_options_top.png` und
  `desktop_options_autoquality.png` in `Docs/evidence/visual-checks-20261218/`
  zeigen `Auto-Qualität · AN · ZIEL 60 FPS` samt voller Hilfe (`inside=1`,
  `textInside=1`, `OPTIONS PROOF DONE mode=desktop fails=0`). Der WARP-Lauf
  meldete selbst `AUTOQUALITY tier=1 reason=slow avgMs≈165 quality=MITTEL
  density=REDUZIERT` – Software-Rendering, keine Geräteeinordnung. Echte
  Messung auf schwächeren Laptops/Telefonen und Hardware-GPU bleibt offen.
- Der Benchmark speichert die ursprünglichen Einstellungen am Ende zurück;
  bei einem harten Abbruch mitten im Lauf kann die zuletzt gesetzte Stufe
  gespeichert bleiben.
- Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete blieben
  unberührt.
