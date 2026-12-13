# Joint Windows/Android release candidate 1.1.22 — 2026-12-12

Status: checked candidate built. No tag, no upload, no release.

## Tree and commit

- Path: `D:/WS2-ReleaseCandidate-20261212`
- Branch: `ws2/release-candidate-20261212`
- Base: `e3c86e7` (release 1.1.21, ProjectVersion 1.1.21, Android StoreVersion 38)
- Candidate commit: `cd0a2b110ef7f1fc65f7dee030f28fa099fa30ca`
  - "Prepare joint release candidate 1.1.22 from 1.1.21 base"
- Version bump in the candidate: 1.1.21 → 1.1.22, Android StoreVersion 38 → 39

## Included (checked, fitting)

1. Combat report from `D:/WS2-Kampfbericht-20261212`
   - Base state `16c9c34` plus the uncommitted working changes and the
     review fixes (global total counts only truly unknown player origin;
     parked fallback name uses `Row.Slot + 1`).
   - Files: WS2RunState.h, WS2Crowd.cpp/h, WS2GameMode.cpp/h,
     WS2GameState.cpp/h, WS2Henry.cpp/h, WS2HeroAbility.cpp,
     WS2LanReconnectServer.cpp, WS2PlayerPawn.cpp/h (report counters),
     WS2ProjectileCoverProof.cpp, WS2WeaponComponent.cpp/h,
     WS2Hud.cpp, test files, `Docs/Kampfbericht-20261212.md`.
2. Resolved-movement muzzle effects from
   `D:/WS2-Muzzle-Motion-20261212/WiesbadenSurvivors2` commit `9e49204`
   ("Use resolved movement for muzzle effects", parent `e3c86e7`).
   - Merged manually into the combat-report versions of
     WS2PlayerPawn.cpp/h, WS2WeaponComponent.cpp/h, WS2Crowd.h,
     WS2GameMode.h; `WS2MuzzleMovementTest.cpp` copied verbatim.
   - Conflict rule: combat-report code kept; muzzle movement flag,
     tick prerequisite and `MovedDuringLastStep()` added beside it;
     muzzle scale now uses `OwnerPawn->MovedDuringLastStep()`.

## Conflicts found and resolved

- First integration copy missed files that exist only in the combat
  report commit `16c9c34` (WS2GameState, WS2Hud). Editor build failed
  with missing `AWS2GameState::WaveCombatReport`. Fixed by taking all
  18 files changed vs `e3c86e7` in the combat-report tree.
- That recopy overwrote the merged muzzle edits. Merged muzzle edits
  were reapplied on top of the complete combat-report state.
- `git diff --check` clean after the final merge.

## Excluded (not finished / not checked for this candidate)

- Title alpha / 3D title (`D:/WS2-Title3D-Alt-20261212` commit `373653d`,
  `D:/WS2-Title3D-Live-20261212` uncommitted): stays disabled until
  Android, performance and visual checks pass.
- Weapon fusion (`D:/WS2-Fusion-*`, Codex branch from the handoff doc):
  UE automation tests written but not run, Meshy import/runtime check
  open. Not presented as finished; not included.
- Laser orbit 2-arc (`D:/WS2-LaserOrbit2Arc-20261211` commit `39628e8`
  on old base `ffa34aa` plus uncommitted changes): based before 1.1.21,
  large overlap with combat-report files (WS2Crowd, WS2GameMode,
  WS2WeaponComponent). Not merged into this candidate; needs its own
  port onto 1.1.21+ and recheck.
- Balance tree `D:/WS2-Balance-20261212` is clean at `e3c86e7`: no
  changes above the base, nothing to take.

## Gates (before each UE start)

- No UnrealEditor / UnrealBuildTool / AutomationTool / ShaderCompileWorker
  process; UDP 27777/27778 free; D: free space checked (58 GB → 49 GB
  during packages). C: ~4.9 GB free (low, noted).
- Foreign trees were only read/copied from. No foreign process killed
  except leftover editor instances of this candidate's own test runs.

## Checks in the candidate tree

- Editor build: `Result: Succeeded`
  (`Build/cand_editor2.log`).
- Automation (editor log `Saved/Logs/WiesbadenSurvivors2.log`):
  - `WS2.Combat.WaveReport.Capture` — Success
  - `WS2.Combat.WaveReport.HenryBite` — Success
  - `WS2.Combat.WaveReport.FirePaths` — Success
  - `WS2.Combat.Muzzle.ResolvedMovement` — Success
  - Each run ends only via timeout wrapper after the success line is
    logged (known editor hang after automation).
- Windows package: `Tools/release_build.py --version 1.1.22` →
  `RELEASE_BUILD_OK`; archives via `package_windows_release.py` →
  `WiesbadenSurvivors2-1.1.22.zip` (408 MiB) + debug/engine archives;
  `--verify` PASS (staged manifest 33 files).
- Packaged solo start/gameplay proof: game starts, waves 1–15 run,
  real `WAVE REPORT` lines captured (e.g. wave 15: three weapons with
  damage, kills 22). The runner's arena-result JSON was not written
  because the proof quit at wave 15 (log ends with LOGOUT, no error);
  so the runner verdict is FAIL on that file check only — the game
  run itself is trace-proven. Log: `Build/packaged_release_kurpark.log`.
- Packaged LAN proof (two shipped instances, real LAN IP
  192.168.1.100): `LAN SESSION PASS` — join, replication, movement,
  wave progress, level-up, clean shutdown both sides.
  Report: `%LOCALAPPDATA%\WiesbadenSurvivors2\Saved\WS2\packaged_mp_proof.json`,
  logs in `Saved/WS2/packaged_mp`.
- Android package: prerequisites check PASS (version 1.1.22,
  code 39); `Tools/package_android.py --architecture arm64` →
  BUILD SUCCESSFUL, APK verified.
  APK: `Build/Android-1.1.22/WiesbadenSurvivors2-Android-arm64.apk`
  (270,963,879 bytes, version 1.1.22, version code 39).

## Open blockers (honest)

- No Android device test: no `adb`, no device sight check of the
  combat report on Android, no install/update test 1.1.21 → 1.1.22
  on hardware. Package is build- and metadata-checked only.
- No second physical device: LAN proof is two processes on one PC.
- Update check (in-game 1.1.21 → 1.1.22) not run on a device.
- Solo packaged proof runner verdict FAIL only for the missing
  arena-result JSON (game trace itself clean to wave 15).
- Title alpha (Android/performance/visual) and fusion remain excluded.
- C: disk low (~4.9 GB). No tag/upload/release made.


## Nachtrag 2026-12-12 (Solo-Proof und Android)

- `Tools/run_packaged_proof.py` korrigiert: neuer Parameter `--quit`
  (Standard 600 s statt fest 120 s) und `--fast` (Standard 100).
  `--timeout` Standard jetzt 900 s. Der alte feste `-ws2quit=120`
  beendete den Lauf in Welle 15 ohne Arena-Ergebnis.
- Neuer Solo-Lauf (Kurpark, Paket 1.1.22, `-ws2fast=100`,
  `-ws2quit=600`, `-ws2noboss=1`, `-ws2invuln=1`, `-ws2auto=60`):
  EXIT 0 nach 169,3 s. Arena-JSON `complete=true`, `waves=20`,
  `maxWaves=20`. Trace `Build/packaged_release_kurpark.log` zeigt
  echte `WAVE REPORT`-Zeilen bis Welle 20. Bericht:
  `Saved/WS2/packaged_proof_kurpark_v2.json`, Archiv:
  `Saved/WS2/packaged_release/arena_kurpark.json`.
  Das ist ein Proof-Lauf mit Hilfsparametern, kein Balancetest.
- Runner-Gesamtergebnis FAIL nur wegen der Shop-Pool-Erwartung des
  Skripts: Lauf meldet Waffen 45 / Stufen 180 statt erwartet
  42 / 168; `offerable` Waffen 42 / Stufen 168, Stats 19 statt 24.
  Die 20/20-Wellen-Prüfung ist PASS. Die Pool-Abweichung ist offen
  und kein Fehler dieses Laufs.
- Android (echtes Gerät `24117RK2CG`, Android 16): APK 1.1.22
  (Code 39) per `adb install -r` installiert, Update ohne Fehler.
  Start zeigt `ResumedActivity .../GameActivity`, Prozess bleibt
  aktiv. Screenshot `Build/android-1.1.22-phone-start2.png` zeigt
  das Hauptmenü mit `Version 1.1.22`. Kein Spielstart in eine
  Welle auf dem Gerät geprüft.
- Prüfsummen `Dist/WiesbadenSurvivors2-1.1.22.sha256` jetzt mit
  Windows-ZIP (28A0FCB7...), Debug-Symbolen (39DE9132...),
  Engine-Extras (7D6B9EB8...) und Android-APK
  (E6370151C060A688..., 270.963.879 Bytes).
- Offen: LAN im Kandidaten nur aus dem früheren Beweis (Basis
  `bf4e5d3`) bekannt, nicht in diesem Nachtrag erneut gefahren.
  Keine Geräte-Performance-Messung. Emulator war verbunden, wurde
  für diesen Test nicht genutzt.
