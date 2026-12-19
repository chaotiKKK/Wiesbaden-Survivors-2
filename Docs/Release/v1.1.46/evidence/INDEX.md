# Belege: Veröffentlichung 1.1.46 (18. Dezember 2026)

Der lokale 1.1.46-Stand wurde über GitHub veröffentlicht. Tag und Pakete
stammen aus demselben Commit; die lokalen Dateien in `Dist` stimmen mit Größe
und SHA-256 der GitHub-API überein.

## Release

- Tag `v1.1.46` (annotiert) zeigt auf Commit
  `b62886d344a5d486508335ea7844882db6eac7fa`
  („1.1.46: Solo-Einstieg, Arena-Auswahl und Touch-Hinweis“).
- GitHub-Release „Wiesbaden Survivors 2 1.1.46“:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.46
- `publishedAt` 2026-12-19T00:16:08Z (01:16:08 MEZ), `isDraft=false`,
  `isPrerelease=false`, GitHub „Latest“ (`traces/release_api.json`).
- Kommando: `python Tools/release_all.py --version 1.1.46 --android-out
  Dist/Android-1.1.46 --skip-build --skip-package --skip-sim` → Exit 0,
  `RELEASE_ALL_OK v1.1.46 published and verified (8 assets)`
  (`traces/publish.log`).
- Unabhängige Nachprüfung: `python Tools/release_all.py --version 1.1.46
  --android-out Dist/Android-1.1.46 --verify-only` → Exit 0,
  `RELEASE_ALL_OK verified published release v1.1.46` (`traces/verify.log`).
- Vor dem Upload: `DOC_ARTIFACTS_OK` (`traces/prepublish_docs_check.log`).

## Hochgeladene Assets (GitHub-API)

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.46-Windows-x64.zip` | 479367203 | `0384779cee0b2b6de2625336272efa42c2384ad9cc0cf8ae720c042e6558b9be` |
| `WiesbadenSurvivors2-1.1.46-Windows-x64.sha256` | 109 | `9aeb973a70192a2e6bf608c979e679a8ba6fdee3662b753724ce49ab809a05a7` |
| `WiesbadenSurvivors2-1.1.46-Android-arm64.apk` | 323169179 | `ae45ea0bea916109e3e24a1f22045f4c7063e4ba8001ea6de9b6449df6eb0757` |
| `WiesbadenSurvivors2-1.1.46-Android-arm64.sha256` | 111 | `82a145df5018ffeee194896b4e613af19a0fbc4aac3151424f930452c93d7851` |
| `WiesbadenSurvivors2-1.1.46-debug-symbols.zip` | 75572330 | `99c673b48efcfeb4fe11d5e565bef7822c55466f682af8ecf94faecf9f121a8d` |
| `WiesbadenSurvivors2-1.1.46-engine-extras.zip` | 21828121 | `7fba264548532ebfaee29a86f872c85e5ebf524fb266a7522e45fc9eca34b644` |
| `SHA256SUMS.txt` | 220 | `5c42372151987dc03a5c4fb40ffad1aa7cc6005cbae3da6fcc1691cdb9f9c08a` |
| `WiesbadenSurvivors2-1.1.45-to-1.1.46-Windows-x64-delta.zip` | 474895019 | `340011c2ddd2519e63ccc65922b00d0ed46cab523d1a3aa2bdb06101f49b62b1` |

- `SHA256SUMS.txt` enthält die Prüfsummen für Windows-ZIP und Android-APK;
  beide Sidecar-Dateien nennen jeweils eine Zeile mit der passenden Prüfsumme.
- Die lokalen Dateien in `Dist` haben dieselben Größen und SHA-256-Werte:
  Windows-ZIP 479.367.203 Bytes, Android-APK 323.169.179 Bytes,
  Debug-Symbole 75.572.330 Bytes, Engine-Extras 21.828.121 Bytes,
  Delta 474.895.019 Bytes.
- Tag `v1.1.45` blieb unverändert auf
  `5e7672c1a6a593af3cbe2e81d56da01b859a2070`; `Dist/Release-1.1.45` und die
  1.1.45-Pakete wurden nicht verändert.

## Dateien in diesem Ordner

- `traces/publish.log`: kompletter Upload-/Prüflauf inkl. Draft, 8 Uploads,
  Veröffentlichung und Verify.
- `traces/verify.log`: unabhängiger `--verify-only`-Lauf nach der
  Veröffentlichung.
- `traces/release_api.json`: GitHub-API-Antwort (`gh release view`) mit
  Assets, Größen, Digest und Zeitstempel.
- `traces/prepublish_docs_check.log`: `DOC_ARTIFACTS_OK` vor dem Upload;
  `traces/docs_check.log`: derselbe Lauf während der Vorbereitung.
- `traces/automation.log`: kompletter Automation-Lauf `WS2` (158/158
  `Success`).
- `traces/local_build_and_sim.log`: Shipping-/Editor-Build, BuildCookRun,
  Windows-Paket, Android-Build, Delta und Update-Simulation 1.1.45 → 1.1.46.
- `traces/windows_verify.log`: `package_windows_release.py --version 1.1.46
  --verify`.
- `traces/android_check.log`: `check_android_release.py --version 1.1.46`.
- `traces/python_tests.log`: Python-Gesamtsuite (283 Tests OK, `skipped=1`).
- `traces/check_wave_balance.log`: Wave-Balance-Prüfung, Exit 0.
- Gerätebelege: [Docs/evidence/android-device-20261218/INDEX.md](../../../evidence/android-device-20261218/INDEX.md).

## Hinweise

- Der Release-Lauf mit `--skip-build --skip-package --skip-sim` nutzte die
  bereits gebauten und geprüften 1.1.46-Pakete; das Delta 1.1.45 → 1.1.46
  erzeugte das Werkzeug aus `Dist/Release-1.1.45` und `Dist/Release-1.1.46`
  (8 geändert, 0 entfernt, 452,9 MiB).
- Der GitHub-Release-Text stammt aus
  [Docs/Release/v1.1.46/NOTIZEN.md](../NOTIZEN.md) (Stand Tag `v1.1.46`); der
  spätere Doku-Nachtrag zum Veröffentlichungsstatus verschiebt den Tag nicht.
- Die 1.1.46-APK wurde auf dem Telefon `24117RK2CG` über 1.1.45 installiert und
  gestartet; die Sichtprüfung der Menüs blieb wegen aktivem Sperrbildschirm
  offen. Details: [Docs/Android-Geraetepruefung-1.1.46.md](../../../Android-Geraetepruefung-1.1.46.md).
