# Release 1.1.73

Kurznotiz zur Veröffentlichung: 1.1.73 entfernt die letzten gelben und
amber-farbenen Boden- und Zielmarkierungen, bündelt alle Markierungsfarben in
der zentralen Palette `WS2GroundMarkers` und sichert das mit automatisierten
Tests ab. Details: [Docs/Release/v1.1.73/NOTIZEN.md](Release/v1.1.73/NOTIZEN.md).

## Artefakte 1.1.73

Endstand aus dem Release-Lauf vom 26. Dezember 2026:

- Windows-ZIP: 427.578.220 Bytes, SHA-256
  `5bc182fafdab3dfae0a3ef205c95c8302057948c7d02dd06ff8477aada1715ec`.
- Android-APK: 232.954.271 Bytes, SHA-256
  `0804fe5beb55b60c143292148583426023edfe19aafa58a15f4664de67000d53`.
- Delta 1.1.72 → 1.1.73: 101.503.711 Bytes, SHA-256
  `ee54b382e8d38a53758e821e6e8d6a81756273679c24ee637419c5238ddbca0e`.
- Debug-Symbole: 76.716.474 Bytes; Engine-Extras: 21.828.121 Bytes;
  Update-Simulation: 531.239.308 Bytes, 30 Einträge, kein neuer Download nach
  Neustart.
- Tests: Python-Tests (369 Tests OK, 1 Umgebungs-Skip;
  `Build/unittest_1.1.73.log`); UE-Automation 20 Tests in 9 Gruppen (Flow,
  Evade, Clarity, GroundMarkers, CombatReadability, DangerLanguage,
  BossSignatures, CoopSignals, UpgradeFeel), 0 Fehler
  (`Build/automation_marker_suites_1.1.73.log`; Einzelläufe
  `Build/automation_evade_1.1.73.log`, `Build/automation_markers_1.1.73.log`);
  `Tools/bump_release.py --check` `VERSION_SYNC_OK 1.1.73 (90)`,
  `Tools/package_windows_release.py --check-docs` `DOC_ARTIFACTS_OK`,
  `Tools/check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`,
  `Tools/check_android_release.py --version 1.1.73` `ANDROID_ARTIFACT_OK`.
- GitHub-CI auf Tag `v1.1.73` (Commit `baf8506`): `Python-Tests` Lauf
  `51984476710` `success` (16 Testmodule inkl. `Tools.test_marker_palette`);
  `Windows release` Lauf `51984740444` abgebrochen, weil der selbst gehostete
  Runner `WS2-HP-UE59` offline ist. Der Tag wurde nach dem Testfix für die
  Flow-Aura-Erwartungen auf `baf8506` gesetzt; die Release-Binärdateien sind
  unverändert und der Lauf `--verify-only` bestätigte sie.
- Lokaler Lauf: `RELEASE_ALL_OK v1.1.73 verified and public (9 assets)`;
  `DOWNLOAD_SIZE_OK 1.1.73 apk_bytes=232954271 budget_bytes=285000000
  headroom_bytes=52045729`; Veröffentlichung als GitHub-Release `v1.1.73`
  (Latest).

### Android-APK 1.1.73

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.73-Android-arm64.apk` | 232.954.271 | `0804fe5beb55b60c143292148583426023edfe19aafa58a15f4664de67000d53` |

Paket `de.wiesbadensurvivors.ws2`, Version 1.1.73, Versionscode 90, minSdk 26,
targetSdk 36, native `arm64-v8a`, v2-Signatur mit dem Release-Signer.
