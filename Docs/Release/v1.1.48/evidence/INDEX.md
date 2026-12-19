# Belege Release-Kandidat 1.1.48

Stand 19. Dezember 2026. 1.1.48 wurde lokal gebaut und geprüft, ist aber
**nicht veröffentlicht**: kein Tag `v1.1.48`, kein Push, kein GitHub-Lauf und
kein Upload. Die 1.1.47-Pakete, der Tag `v1.1.47` und seine Belege blieben
unverändert. `Dist` und die drei `DIST_ARTIFACTS`-Blöcke beschreiben den lokal
gebauten 1.1.48-Kandidaten.

## Bau, Pakete und Update-Simulation

- [Lokaler Build und Simulation](traces/local_build_and_sim.log):
  `release_all.py --version 1.1.48 --ue-root D:/Epic-Unreal/UE_5.9
  --android-out C:/WS2-Android-1.1.48 --sim-work C:/WS2-Update-Sim-1.1.48
  --zen-cache C:/WS2-Android-Zen-1.1.48 --stop-after-sim` → Exit 0,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.48 (not published)`.
  `PASS shipping`, `PASS editor`, `PASS buildcookrun`, `PASS archive`,
  `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`; Windows-Paket 24/3/6
  Dateien (581,8/261,7/49,0 MiB roh); `PASS Android BuildCookRun` (30m 01s),
  `Android package verified`; Delta 1.1.47 → 1.1.48 `PASS` (6 geändert,
  0 entfernt, 95,8 MiB); Update-Simulation 1.1.47 → 1.1.48 `PASS`
  (Download 581.840.195 Bytes, SHA-256
  `9c54e31b82def73dccbbe986c593a12d1077334ed5b0b318cce1a5d422077923`,
  Installation 30 Einträge, Neustart ohne neue Download-Anfrage).
- [Erster Buildversuch: UBT-Log-Lock](traces/local_build_attempt1_ubt_log_lock.log):
  Exit 6 vor Buildbeginn, weil ein fremder `PaxAeternaEditor`-UBT-Lauf
  `C:\Users\HP\AppData\Local\UnrealBuildTool\Log.txt` belegte. Der zweite Lauf
  startete nach Freigabe von UBT und lief vollständig durch; in den fremden
  Prozess wurde nicht eingegriffen.
- [Windows-Verifikation](traces/windows_verify.log):
  `package_windows_release.py --version 1.1.48 --verify` → Exit 0,
  `PASS staged manifest files=33`, ZIP/Debug/Extras/Sidecar `PASS`
  (`Dist/WiesbadenSurvivors2-1.1.48.zip` 479.371.638 Bytes
  `EE798F5F…65C7`, Debug 75.565.049 Bytes `C3CAEF40…7EA3`, Extras
  21.828.121 Bytes `91326580…5F85`, Sidecar 319 Bytes `1B384DA1…C744`).
- [Android-Verifikation](traces/android_check.log):
  `check_android_release.py --version 1.1.48` → `ANDROID_ARTIFACT_OK 1.1.48
  arm64-v8a 323179191
  081EFF767CFD8BC72B5DAF3546153DEBC3F0D3EAAC82293C8CC99E90F73C960E`;
  Paket `de.wiesbadensurvivors.ws2`, Versionscode 65, minSdk 26, targetSdk 36,
  Signatur v2 gültig; Spiegel in `Dist/Android-1.1.48/` und Root-Alias.
- [Docs/Hashes](traces/docs_check.log):
  `package_windows_release.py --version 1.1.48 --check-docs` →
  `DOC_ARTIFACTS_OK`; `README.md`, `AGENTS.md` und
  `Docs/LAN_VALIDATION_RUNBOOK.md` passen zu den realen `Dist`-Dateien.
- [Speicherbereinigung](traces/dist_cleanup.log):
  Vor dem Lauf 8,46 GiB frei auf `D:`; 130 Altdateien mit 16,915 GiB
  eindeutigem Inhalt nach Abgleich von Name, Größe und SHA-256 mit
  öffentlichen GitHub-Releases gelöscht, danach 25,378 GiB frei;
  `check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9 --android` →
  `UE59_BUILD_ENV_OK`. 1.1.47, 1.1.48, `SHA256SUMS.txt` und 49 nicht
  öffentliche Altdateien blieben erhalten. Vollständiges Manifest:
  [cleanup-manifest-applied.json](traces/cleanup-manifest-applied.json).
- [Dist-Wiederherstellung](traces/dist_restore_1_1_48.log): `Dist` war
  außerhalb dieses Laufs entfernt worden. Die 1.1.48-Pakete wurden aus
  `Saved/StagedBuilds/Windows`, `C:/WS2-Android-1.1.48` und dem öffentlichen
  1.1.47-Release bytegenau neu erzeugt; alle Größen und SHA-256-Werte stimmen.
  `--verify`, `--check-docs`, `check_android_release.py` und
  `check_release_workflow.py` sind grün. Die ebenfalls extern entfernten
  1.1.47-Dateien und 49 nicht öffentlichen Altdateien wurden nicht
  wiederhergestellt; das öffentliche GitHub-Release v1.1.47 ist unverändert.

## Tests und Preflight

- [CI-/Python-Suite](traces/python_tests.log): `Ran 310 tests in 25.999s`,
  `OK (skipped=2)`.
- [Release-Tests](traces/release_flow_tests.log): `ReleaseAllTests` 27 Tests
  OK; [1.1.47-UX-/Versionsgate](traces/release_147_ux_tests.log): 4 Tests OK.
- [Release-Workflow-Preflight](traces/release_workflow_check.log):
  `RELEASE_WORKFLOW_PREFLIGHT_OK`; 184 Skripte, 12 Draft-Dry-Run-Szenarien,
  Doku-Blöcke passen zu `Dist` 1.1.48, Android-Gate für 1.1.48 vollständig
  gelaufen.
- [Geräteprüfung](traces/android_arm64_device.log):
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein physisches ARM64-Gerät und kein
  nutzbarer Emulator angeschlossen).
- [Diff-Check](traces/git_diff_check.log): Exit 0; die fünf fremden
  Worktree-Dateien blieben ungestaged und unverändert.

## Runner

- [GitHub-Runner](traces/github_runner.log): Runner `WS2-HP-UE59` ist mit
  Version 2.339.1 und den Labels `self-hosted`, `Windows`, `X64`,
  `unreal-5.9`, `gpu` registriert und online; Verzeichnis
  `C:/WS2-Actions-Runner`. Er läuft in der Benutzersitzung und muss nach einem
  Neustart über `run.cmd` gestartet werden.

## Nicht ausgeführt

Kein Tag `v1.1.48`, kein Push, kein Upload, kein GitHub-Actions-Lauf und keine
Abnahme auf einem physischen ARM64-Telefon. Ein Lauf auf dem registrierten
`unreal-5.9`-Runner steht aus. Details und offene Schritte:
[Docs/Release-1.1.48.md](../../Release-1.1.48.md).
