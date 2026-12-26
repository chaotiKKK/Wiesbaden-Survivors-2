# Release 1.1.71

Kurznotiz zur Veröffentlichung: 1.1.71 ist ein Wartungsupdate. Spiel, Balance
und Bedienung bleiben wie in 1.1.70. Die Release-Werkzeuge sind verbessert:
der Schalter `--draft-only` und der Ersatz-Runner über
`RELEASE_RUNNER_LABELS`. Details:
[Docs/Release/v1.1.71/NOTIZEN.md](Release/v1.1.71/NOTIZEN.md).

## Artefakte 1.1.71

Endstand aus dem Release-Lauf vom 26. Dezember 2026:

- Windows-ZIP: 427.577.845 Bytes, SHA-256
  `b0821ca34060de95b11470ef6203815b68d35c5f5e465f03d6ddc834f29add5e`.
- Android-APK: 232.953.395 Bytes, SHA-256
  `c29b7719a7ef8cc17da91590c65ff28c1f286fb7ecca72fcd58e470b8b7e1538`.
- Delta 1.1.70 → 1.1.71: 101.503.336 Bytes, SHA-256
  `dc334f60cbaecd8513093e92e3fa34853ed67e160c7b380c7d4827a3e0411dce`.
- Debug-Symbole: 76.773.838 Bytes; Engine-Extras: 21.828.121 Bytes;
  Update-Simulation: 531.277.262 Bytes, 30 Einträge, kein neuer Download nach
  Neustart.
- Tests: Python-Tests (Release-Flow, Runner-Fallback, Android-Abnahme,
  UX und weitere) grün; `Tools/check_release_workflow.py`
  `RELEASE_WORKFLOW_PREFLIGHT_OK`.
- Lokaler Lauf: `RELEASE_ALL_OK v1.1.71 verified and public (9 assets)`;
  `DOWNLOAD_SIZE_OK 1.1.71 apk_bytes=232953395 budget_bytes=285000000
  headroom_bytes=52046605`; Veröffentlichung als GitHub-Release `v1.1.71`
  (Latest).

### Android-APK 1.1.71

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.71-Android-arm64.apk` | 232.953.395 | `c29b7719a7ef8cc17da91590c65ff28c1f286fb7ecca72fcd58e470b8b7e1538` |

Paket `de.wiesbadensurvivors.ws2`, Version 1.1.71, Versionscode 88, minSdk 26,
targetSdk 36, native `arm64-v8a`, v2-Signatur mit dem Release-Signer.
