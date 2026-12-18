# Belege: Endlosmodus, tägliche Herausforderung und Boss-Telegramme (18. Dezember 2026)

Stand: finaler Editor-Build nach dem Callout-Fix (`WrapTextAt_Lambda` für den
Konterhinweis), 1.1.43, keine Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43` oder veröffentlichten Paketen.

## Automatisierte Prüfungen

- `build_editor.log`: `PASS editor`, `RELEASE_BUILD_OK steps=1 attempts=1`,
  Exit 0 (`python Tools/release_build.py --version 1.1.43 --step editor
  --ue-root D:/Epic-Unreal/UE_5.9`).
- `automation.log`: `Automation RunTests WS2.` →
  `Automation Test Queue Empty 144 tests performed`, **144 `Success`**, 0
  `Fail`, Exit 0. Enthalten u. a. `WS2.Gameplay.RunModes.DailySeed`,
  `WS2.Combat.DamageNumbers.Bundle` und `WS2.Hud.OffscreenIndicators`.
- `python_tests.log`: `Ran 242 tests ... OK (skipped=1)`.

## Headless-Spieltest

- `endless_run.log`, `endless_run.trace.log`: Endlos-Lauf mit
  `-ws2runmode=endless -ws2runseed=20261218 -ws2wavecadenceproof=19
  -ws2fast=100 -ws2auto=60 -ws2quit=30 -ws2noboss=1 -ws2invuln=1` in
  getrenntem `-UserDir`. Trace: `RUN MODE mode=endless seed=20261218 date=-
  hero=Leonidas arena=kurpark`, `RUN MODE endless seed=20261218 ceiling=999`,
  Wellen 19/20/21, `WAVE CLOCK mode=timed seconds=6.00 wave=21`; danach
  `WS2 auto-quit at 30.0s (avg 818.8 fps, peak 70 enemies)`. Kein
  `RUN OUTCOME`, kein Victory, kein `ARENA COMPLETE`.
- `daily_run1.log`, `daily_run2.log` (plus `.trace.log`): Zwei tägliche Läufe
  mit `-ws2runmode=daily -ws2fast=100 -ws2auto=60 -ws2quit=10` in getrennten
  `-UserDir`-Ordnern. Beide: `RUN MODE mode=daily seed=1323782819
  date=2026-12-18 hero=Leonidas arena=kurpark`, Run-ID
  `5753324D6F6465524EE752A3B118AD5C`, `SHOP open wave=1 rerolls=0
  offers=[weapon | Schaumfächer] [item | Zeitschleife] [item |
  Arbeitshandschuhe] [item | Analysebrille]`.

## WARP-Sichtprüfung

Alle Läufe: `UnrealEditor.exe ... -game -RenderOffscreen -dx12 -sm6 -WARP
-AllowSoftwareRendering -NoVSync -ForceRes -ResX=1280 -ResY=720`, getrennte
`-UserDir`-Ordner, 960×540-Vorschau nur zur Sichtung in `Build/rm_previews`
(kein Commit).

- **Titel:** `warp/title_main.png` zeigt in der zweiten Titelzeile
  `ENDLOSMODUS` und `TÄGLICH`; `warp/title_proof.log`/`.trace.log`:
  `TITLE PROOF MENU READY`, `TITLE PROOF DONE fails=0`, `TITLE PROOF QUIT`.
- **Daily-HUD:** `warp/daily_hud2.png` zeigt `WELLE 1 · TÄGLICH`, die
  Meta-Zeile `TÄGLICH 2026-12-18 · Seed 1323782819 · Heute 1` und
  `GEGNER 15 / max 15`; `warp/daily_run2.log`:
  `WS2 screenshot requested ... at 9.0s (arena=kurpark)`,
  `WS2 auto-quit at 12.1s (avg 10.9 fps, peak 19 enemies)`. Trace
  `warp/daily_run2.trace.log`: `OFFSCREEN ARROWS count=1..6 threats=1..6`.
- **Boss-Callout und Offscreen-Pfeile:** `warp/boss_warning_hud.png` zeigt
  `GEYSIRE · 0,3 s` und `Nicht stehen bleiben` vollständig in der Karte sowie
  Offscreen-Chevrons am unteren Rand; `warp/boss_warning_run.log`:
  `BOSS WARNING DEMO result=PASS boss=thermalquelle phase=1 players=1`,
  `BOSS WARNING SHOT role=SOLO serial=1 pattern=geysers paths=4
  remaining=0.324`. Trace `warp/boss_warning_run.trace.log`:
  `OFFSCREEN ARROWS count=3 threats=3` bis `count=5 threats=6`.
  Erste Aufnahme derselben Probe zeigte den zweizeiligen Hinweis unten aus der
  Karte laufend; nach `WrapTextAt_Lambda` in `WS2Hud.cpp` erneut gerendert und
  als `Nicht stehen bleiben` einzeilig in der Karte gesichtet.

## Grenzen

WARP-Software-Rendering statt Hardware-GPU (2–11 fps), kein physisches
Touch-/Android-Gerät, keine Hörabnahme, kein echtes Zwei-Geräte-WLAN. Die
Sichtprüfung deckt Titelmenü, Daily-HUD, Boss-Callout mit `GEYSIRE` und
Offscreen-Pfeile ab; weitere Warnlabel sind über den Automationstest belegt.
