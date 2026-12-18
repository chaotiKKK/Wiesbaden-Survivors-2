# Belege: Lokaler Bestwert für Endlosmodus und tägliche Herausforderung (18. Dezember 2026)

Nachprüfung zu Punkt 3, 1.1.43, ohne Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43` oder veröffentlichten Paketen.

## Automatisierte Prüfungen

- `build_editor_localbest.log`: `PASS editor`, `RELEASE_BUILD_OK steps=1
  attempts=1`, Exit 0
  (`python Tools/release_build.py --version 1.1.43 --step editor
  --ue-root D:/Epic-Unreal/UE_5.9`).
- `automation_localbest.log`: `Automation RunTests WS2.Gameplay.RunModes` →
  `Automation Test Queue Empty 2 tests performed`, **2 `Success`**, 0 `Fail`,
  Exit 0. Enthalten: `WS2.Gameplay.RunModes.DailySeed` und
  `WS2.Gameplay.RunModes.LocalBest` (höhere Welle gewinnt, gleiche Welle mit
  mehr Kills gewinnt, niedrigere Welle ändert nichts, Daily-Bestwert startet
  an einem neuen UTC-Tag neu).

## Kurzer Spieltest (Headless, getrennte `-UserDir`)

- `daily_best_proof.log`/`.trace.log`: `-ws2runmode=daily
  -ws2runoutcomeproof=solo -ws2fast=6 -ws2noboss=1 -UserDir=<frisch>`.
  `PROFILE loaded: ... dailyDate=- dailyBestWave=0`; `RUN MODE mode=daily
  seed=1323782819 date=2026-12-18 hero=Leonidas arena=kurpark`;
  `PROFILE saved: mode=2 seed=1323782819 bestWave=0 bestKills=0 runs=1
  endlessBestWave=0 dailyDate=2026-12-18 dailyBestWave=1`;
  `RUN OUTCOME PROOF HELD mode=solo ... storedBest=1 dailyDate=2026-12-18
  endlessBest=0 dailyBest=1`; `RUN OUTCOME PROOF RESULT mode=solo result=PASS
  reason=terminal_held_and_clean_run_restarted`. Der Prozess beendet sich ohne
  Screenshot-Schalter nicht selbst und wurde nach `PASS` per Timeout gestoppt.
- `daily_best_reload.log`/`.trace.log`: zweiter Prozess mit demselben
  `-UserDir`, `-ws2runmode=daily -ws2fast=100 -ws2auto=60 -ws2quit=8`.
  `PROFILE loaded: bestWave=0 bestKills=0 runs=1 totalKills=1
  endlessBestWave=0 dailyDate=2026-12-18 dailyBestWave=1`;
  `RUN MODE mode=daily seed=1323782819 date=2026-12-18 hero=Leonidas
  arena=kurpark`; `WS2 auto-quit at 8.0s`, Exit 0. Der lokale Bestwert bleibt
  also über einen Neustart erhalten und der Tages-Seed ist unverändert.
- `endless_best_proof.log`/`.trace.log`: `-ws2runmode=endless
  -ws2runseed=20261218 -ws2runoutcomeproof=solo -ws2fast=6 -ws2noboss=1
  -UserDir=<frisch>`. `RUN MODE mode=endless seed=20261218 ...`;
  `PROFILE saved: mode=1 seed=20261218 ... endlessBestWave=1 dailyDate=-
  dailyBestWave=0`; `RUN OUTCOME PROOF HELD mode=solo ... storedBest=1
  dailyDate=- endlessBest=1 dailyBest=0`; `RUN OUTCOME PROOF RESULT mode=solo
  result=PASS ...`. Der Prozess wurde nach `PASS` per `timeout 25s` beendet
  (Exit 124).

## Grenzen

Headless `-NullRHI` ohne Sichtprüfung; kein physisches Gerät. Die
Daily-Bestwert-Anzeige im HUD/Ergebnisbild ist über den früheren WARP-Beleg
(`Docs/evidence/runmodes-telegraphs-20261218/`) und den Automationstest
abgedeckt.
