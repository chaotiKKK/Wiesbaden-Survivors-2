# Release 1.1.72

Kurznotiz zur Veröffentlichung: 1.1.72 entfernt die letzten gelben Kreise auf
dem Boden (Goldring beim perfekten Ausweichen, goldene Heldkreise) und
verbessert die Release-Werkzeuge (`Tools/bump_release.py`, vollständige
CI-Gates). Details: [Docs/Release/v1.1.72/NOTIZEN.md](Release/v1.1.72/NOTIZEN.md).

## Artefakte 1.1.72

Endstand aus dem Release-Lauf vom 26. Dezember 2026:

- Windows-ZIP: 427.578.875 Bytes, SHA-256
  `6c66b897d9b6033638c6ccb4167615fb1cc3dfa7ae37625c7c66aa8f95338b9c`.
- Android-APK: 232.953.311 Bytes, SHA-256
  `4898bfdb8b3b401beed47181a8bbbcc36480db346307b10ca56841057b3644c3`.
- Delta 1.1.71 → 1.1.72: 101.504.368 Bytes, SHA-256
  `6d6f3cae3abfef9fcc4002dc7f84461f5417be9d63943fd8bebb07f30d476f1e`.
- Debug-Symbole: 76.814.959 Bytes; Engine-Extras: 21.828.121 Bytes;
  Update-Simulation: 531.331.049 Bytes, 30 Einträge, kein neuer Download nach
  Neustart.
- Tests: Python-Tests (462 Tests OK, 2 Umgebungs-Skips), UE-Automation
  `WS2.Combat.Evade` (2 Tests, 0 Fehler), `Tools/bump_release.py --check`
  `VERSION_SYNC_OK 1.1.72 (89)`, `Tools/package_windows_release.py --check-docs`
  `DOC_ARTIFACTS_OK`, `Tools/check_release_workflow.py`
  `RELEASE_WORKFLOW_PREFLIGHT_OK`.
- Lokaler Lauf: `RELEASE_ALL_OK v1.1.72 verified and public (9 assets)`;
  `DOWNLOAD_SIZE_OK 1.1.72 apk_bytes=232953311 budget_bytes=285000000
  headroom_bytes=52046689`; Veröffentlichung als GitHub-Release `v1.1.72`
  (Latest).

### Android-APK 1.1.72

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.72-Android-arm64.apk` | 232.953.311 | `4898bfdb8b3b401beed47181a8bbbcc36480db346307b10ca56841057b3644c3` |

Paket `de.wiesbadensurvivors.ws2`, Version 1.1.72, Versionscode 89, minSdk 26,
targetSdk 36, native `arm64-v8a`, v2-Signatur mit dem Release-Signer.
