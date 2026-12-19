# Belege: Veröffentlichung 1.1.47 (18. Dezember 2026)

Der lokale 1.1.47-Stand wurde mit allen Prüfgates gebaut und geprüft. Tag und
Pakete stammen aus demselben Commit; die lokalen Dateien in `Dist` werden nach
dem Upload mit Größe und SHA-256 der GitHub-API abgeglichen.

## Release

PENDING_RELEASE_EVIDENCE

## Lokale Prüfläufe

- Automation: `Automation RunTests WS2` → **161/161 `Success`**, 0 `Fail`,
  Exit 0 (`traces/automation.log`), inklusive `WS2.Audio.FullCoverage`,
  `WS2.Audio.VolumeMix`, `WS2.Audio.RecordedMusicAssets`, erweitertem
  `WS2.Options.LowVision` und den LAN-UX-Regeltests in
  `WS2.Network.Lobby.StartEligibility`.
- Editor-Build: `release_build.py --version 1.1.47 --step editor` → Exit 0,
  `RELEASE_BUILD_OK` (`traces/editor_build.log`).
- Lokaler Release-Lauf: `release_all.py --version 1.1.47 --ue-root
  D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.47 --sim-work
  C:/WS2-Update-Sim-1.1.47 --zen-cache C:/WS2-Android-Zen-1.1.47
  --stop-after-sim` → Exit 0, Shipping/Editor/BuildCookRun `PASS`,
  `PASS Android BuildCookRun`, `Android package verified`, Delta 1.1.46 →
  1.1.47 `PASS` (8 geändert, 0 entfernt, 452,9 MiB), Update-Simulation
  1.1.46 → 1.1.47 `PASS`, `RELEASE_ALL_LOCAL_OK local steps passed for
  v1.1.47 (not published)` (`traces/local_build_and_sim.log`).
- Windows-Paket: `package_windows_release.py --version 1.1.47 --verify` →
  Exit 0, 33 Manifestdateien, Windows-ZIP 24 Dateien (581,8 MiB roh, 457,2 MiB
  ZIP), Debug-Symbole 3 Dateien (261,9 MiB roh, 72,2 MiB ZIP), Engine-Extras
  6 Dateien (49,0 MiB roh, 20,8 MiB ZIP), Sidecar `PASS`
  (`traces/windows_verify.log`).
- Docs: `package_windows_release.py --version 1.1.47 --check-docs` →
  `DOC_ARTIFACTS_OK` (`traces/prepublish_docs_check.log`).
- Android: `check_android_release.py --version 1.1.47` →
  `ANDROID_ARTIFACT_OK 1.1.47 arm64-v8a 323178899
  29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`
  (`traces/android_check.log`); Paket `de.wiesbadensurvivors.ws2`,
  Versionscode 64, minSdk 26, targetSdk 36, Signatur v2 gültig.
- Release-Workflow: `check_release_workflow.py` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK` (`traces/release_workflow_check.log`).
- Python-Gesamtsuite: `Ran 287 tests in 24.357s`, `OK (skipped=1)`
  (`traces/python_tests.log`), inklusive `Tools/test_release_147_ux.py`;
  `check_lobby_ui.py` → `LOBBY_UI_CHECK_OK checks=52`
  (`traces/check_lobby_ui.log`); `check_touch_controls.py` →
  `TOUCH_CONTROLS_CHECK_OK controls=10 tests=6`
  (`traces/check_touch_controls.log`); `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers` (`traces/weapon_balance.log`);
  `check_wave_balance.py` Exit 0 (`traces/check_wave_balance.log`);
  `validate_brandmauer_mod.py` OK (`traces/validate_brandmauer_mod.log`);
  `check_progression.py` Exit 0 (`traces/check_progression.log`);
  `git diff --check` Exit 0 (`traces/git_diff_check.log`).
- Geräteprüfung: `check_android_arm64_device.py` →
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein physisches ARM64-Telefon und kein
  emulatorfähiges Ziel angeschlossen, `traces/android_arm64_device.log`).

## Dateien in diesem Ordner

- `traces/local_build_and_sim.log`: Shipping-/Editor-Build, BuildCookRun,
  Windows-Paket, Android-Build, Delta und Update-Simulation 1.1.46 → 1.1.47.
- `traces/automation.log`: kompletter Automation-Lauf `WS2` (161/161
  `Success`).
- `traces/editor_build.log`: Editor-Build `RELEASE_BUILD_OK`.
- `traces/windows_verify.log`: `package_windows_release.py --version 1.1.47
  --verify`.
- `traces/android_check.log`: `check_android_release.py --version 1.1.47`.
- `traces/release_workflow_check.log`: `check_release_workflow.py`.
- `traces/prepublish_docs_check.log`: `DOC_ARTIFACTS_OK` vor dem Upload.
- `traces/python_tests.log`: Python-Gesamtsuite (287 Tests OK, `skipped=1`).
- `traces/check_lobby_ui.log`, `traces/check_touch_controls.log`,
  `traces/weapon_balance.log`, `traces/check_wave_balance.log`,
  `traces/validate_brandmauer_mod.log`, `traces/check_progression.log`,
  `traces/git_diff_check.log`: statische und Balance-Prüfungen.
- `traces/android_arm64_device.log`: Gerätegrenze (blockiert, kein Gerät).
- `traces/publish.log`, `traces/verify.log`, `traces/release_api.json`:
  Upload-/Prüflauf, unabhängige Nachprüfung und GitHub-API-Antwort (nach der
  Veröffentlichung ergänzt).

## Geräteabhängig offen

- **LAN mit zwei echten Geräten:** Windows-Host und Android-Gast im selben
  WLAN, zwei Wellen, Lobby/Kick/Reconnect und Spawn-Synchronität mit Logs auf
  beiden Geräten; die LAN-Beitritts-UX ist logisch/statisch geprüft, aber nicht
  auf zwei Geräten gesichtet.
- **Leistung, Bildrate und Wärme auf dem Telefon:** Messreihe über drei Wellen
  mit Frame-Zeiten und Temperatur, Auto-Qualität und Startstufe.
- **In-App-Update auf physischem Gerät:** Update-Suche, Download, Fortschritt,
  Wiederaufnahme und Neustart über den Update-Banner; Update-Simulation
  1.1.46 → 1.1.47 und Desktop-Pfad sind belegt.
- **Hörbare Audio- und Barrierefreiheitsabnahme:** Lautstärke-/Balanceprüfung
  auf Telefonlautsprecher, Laptop und Kopfhörern; Linkshänder-/140-%-HUD-Lauf
  sowie Kontrast- und Blitzprüfung im Gefecht.
- **Sichtprüfung am Telefon:** 1.1.47 wurde nicht auf einem ARM64-Telefon
  installiert oder gesichtet (kein Gerät angeschlossen); die
  Gerätebelege der 1.1.46-Fassung bleiben unter
  [Docs/evidence/android-device-20261218/INDEX.md](../../../evidence/android-device-20261218/INDEX.md)
  und [Docs/Android-Geraetepruefung-1.1.46.md](../../../Android-Geraetepruefung-1.1.46.md).
