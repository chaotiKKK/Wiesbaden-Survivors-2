# Belege: Veröffentlichung 1.1.45 (18. Dezember 2026)

Der lokale 1.1.45-Stand wurde über GitHub veröffentlicht. Spielcode und Pakete
wurden dafür nicht neu gebaut; die vorhandenen Pakete stimmen mit den
dokumentierten Größen und SHA-256-Werten überein.

## Release

- Tag `v1.1.45` (annotiert) zeigt auf Commit
  `5e7672c1a6a593af3cbe2e81d56da01b859a2070` („1.1.45: Release-Notizen für
  Veröffentlichung vorbereiten“).
- GitHub-Release „Wiesbaden Survivors 2 1.1.45“:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.45
- `publishedAt` 2026-12-18T22:50:01Z (23:50:01 MEZ), `isDraft=false`,
  `isPrerelease=false`, GitHub „Latest“ (`traces/release_api.json`).
- Kommando: `python Tools/release_all.py --version 1.1.45 --android-out
  Dist/Android-1.1.45 --skip-build --skip-package --skip-sim` → Exit 0,
  `RELEASE_ALL_OK v1.1.45 published and verified (8 assets)`
  (`traces/publish.log`).
- Unabhängige Nachprüfung: `python Tools/release_all.py --version 1.1.45
  --android-out Dist/Android-1.1.45 --verify-only` → Exit 0,
  `RELEASE_ALL_OK verified published release v1.1.45` (`traces/verify.log`).

## Hochgeladene Assets (GitHub-API)

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.45-Windows-x64.zip` | 479358056 | `082106f3d8adfa8899d20ffccc0e992abaf6f935dd9c8e5447f1060ae99b01f3` |
| `WiesbadenSurvivors2-1.1.45-Windows-x64.sha256` | 109 | `74d066868d2ae1302bb5301141656bf1dfa06f542b2e3ac9d1dfaeebb39bb254` |
| `WiesbadenSurvivors2-1.1.45-Android-arm64.apk` | 323169651 | `3ac8dfa28792db8d698c937f5bc034e7cf9d8f58a3fd435fa3e7d804d9966ac2` |
| `WiesbadenSurvivors2-1.1.45-Android-arm64.sha256` | 111 | `8d7dd4709998b6712e24aee58c489573ccc2d3c4f983bf1cbe92b75fc6404a3c` |
| `WiesbadenSurvivors2-1.1.45-debug-symbols.zip` | 75883859 | `8a1d30b41fb158daba3c94eb02b070e607ec775b2b7fb8831a3c15410bd1c60a` |
| `WiesbadenSurvivors2-1.1.45-engine-extras.zip` | 21828121 | `757860ca710d2b51cf201465992e745091b2a59615c6b3f6f69dd5721d2183d0` |
| `SHA256SUMS.txt` | 220 | `0594def5b27ff199f0dcdbf69ececcb7c047869afdf35689f337c900c6fab32e` |
| `WiesbadenSurvivors2-1.1.44-to-1.1.45-Windows-x64-delta.zip` | 100436908 | `b5bc057f93e2b512aec1c1832ae357c2b5e24f5971e0f608a83fc1138ea331ba` |

- `SHA256SUMS.txt` enthält die Prüfsummen für Windows-ZIP und Android-APK;
  beide Sidecar-Dateien nennen jeweils eine Zeile mit der passenden Prüfsumme.
- Die lokalen Dateien in `Dist/` haben dieselben Größen und SHA-256-Werte:
  Windows-ZIP 479.358.056 Bytes, Android-APK 323.169.651 Bytes,
  Debug-Symbole 75.883.859 Bytes, Engine-Extras 21.828.121 Bytes,
  Delta 100.436.908 Bytes.

## Dateien in diesem Ordner

- `traces/publish.log`: kompletter Upload-/Prüflauf inkl. Draft, 8 Uploads,
  Veröffentlichung und Verify.
- `traces/verify.log`: unabhängiger `--verify-only`-Lauf nach der
  Veröffentlichung.
- `traces/release_api.json`: GitHub-API-Antwort (`gh release view`) mit
  Assets, Größen, Digest und Zeitstempel.
- `traces/prepublish_docs_check.log`: `DOC_ARTIFACTS_OK` vor dem Upload.

## Hinweise

- Der Lauf mit `--skip-build --skip-package --skip-sim` nutzte die bereits
  gebauten und geprüften 1.1.45-Pakete; das Delta 1.1.44 → 1.1.45 wurde vom
  Werkzeug automatisch aus den gestagten Release-Ordnern erzeugt.
- Der GitHub-Release-Text stammt aus
  [Docs/Release/v1.1.45/NOTIZEN.md](../NOTIZEN.md) (Stand Tag `v1.1.45`);
  der spätere Doku-Nachtrag zum Veröffentlichungsstatus verschiebt den Tag
  nicht.
- Der Windows-Relay-Server wurde live geprüft und separat behoben; die
  Belege dazu stehen unter
  [Docs/evidence/relay-live-20261218/INDEX.md](../../../evidence/relay-live-20261218/INDEX.md).
