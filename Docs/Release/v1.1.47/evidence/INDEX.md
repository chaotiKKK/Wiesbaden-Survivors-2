# Belege: Veröffentlichung 1.1.47 (18. Dezember 2026)

Der lokale 1.1.47-Stand wurde mit allen Prüfgates gebaut und geprüft. Tag und
Pakete stammen aus demselben Commit; die lokalen Dateien in `Dist` werden nach
dem Upload mit Größe und SHA-256 der GitHub-API abgeglichen.

## Release

- Tag `v1.1.47` (annotiert) zeigt auf Commit
  `58fba2f14367303907068d7d537e3707342aaf8e`
  („1.1.47: Audio-, Barrierefreiheits- und LAN-UX-Verbesserungen“).
- GitHub-Release „Wiesbaden Survivors 2 1.1.47“:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.47
- `publishedAt` 2026-12-19T01:33:30Z (02:33:30 MEZ), `isDraft=false`,
  `isPrerelease=false`; `releases/latest` liefert `v1.1.47`
  (`traces/release_api.json`, `traces/release_latest_api.json`).
- Kommando: `python Tools/release_all.py --version 1.1.47 --android-out
  Dist/Android-1.1.47 --skip-build --skip-package --skip-sim` → Exit 0,
  `RELEASE_ALL_OK v1.1.47 published and verified (8 assets)`
  (`traces/publish.log`).
- Unabhängige Nachprüfung: `python Tools/release_all.py --version 1.1.47
  --android-out Dist/Android-1.1.47 --verify-only` → Exit 0,
  `RELEASE_ALL_OK verified published release v1.1.47` (`traces/verify.log`).
- Vor dem Upload: `DOC_ARTIFACTS_OK` (`traces/prepublish_docs_check.log`).
- **Nachtrag QR-Code (19. Dezember 2026):** Das feste Alias-Asset
  `WiesbadenSurvivors2-Android-arm64.apk` fehlte (QR-URL → HTTP 404). Es wurde
  dem Release v1.1.47 hinzugefügt; die QR-URL liefert anonym HTTP 200,
  323.178.899 Bytes und SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`.
  `release_all.py --verify-only` prüft seither neun Assets
  (`traces/verify_qrfix.log`, `traces/qr_download_check.log`,
  `traces/release_api_qrfix.json`, `traces/release_flow_tests_qrfix.log`,
  `traces/python_tests_qrfix.log`).
- **Decode-Beweis QR-Code (19. Dezember 2026):**
  `Tools/test_android_download_qr.py` zeichnet `WS2AndroidDownloadQr::Rows`
  mit der Slate-Logik aus `WS2TitleMenu.cpp` (Module 2, 3 und 6) und dekodiert
  das Bild mit `zxing-cpp 3.2.2` exakt zur Alias-URL
  `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk`.
  Der Test prüft auch `WS2Share.cpp` (gleiche `WS2AndroidDownloadQr::Url` für
  Teilen/Kopieren/Telegram) und ist im Workflow `Python-Tests` mit
  `pillow`/`qrcode`/`zxing-cpp` verankert. Live-Lauf mit
  `WS2_QR_LIVE_CHECK=1`: `QR_LIVE_OK http=200 bytes=323178899
  sha256=29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`;
  Gesamtsuite 292 Tests OK (`skipped=2`). Belege:
  [qr_alias_render.png](qr_alias_render.png) (183×183, per `zxing-cpp`
  dekodiert), `traces/qr_decode_live.log`,
  `traces/qr_proof_png_decode.log`, `traces/qr_module_test_default.log`,
  `traces/python_tests_qrdecode.log`.

## Hochgeladene Assets (GitHub-API)

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.47-Windows-x64.zip` | 479370428 | `65E25A23F0738BD2CAFA79F3F88D62C30695CA00D3AB049C18834502DBAD55C3` |
| `WiesbadenSurvivors2-1.1.47-Windows-x64.sha256` | 109 | `D9BAF70C96708B40A3F739E6C800FC710AEC85BB29294D2997559E699FF639A2` |
| `WiesbadenSurvivors2-1.1.47-Android-arm64.apk` | 323178899 | `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias, nachgetragen) | 323178899 | `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F` |
| `WiesbadenSurvivors2-1.1.47-Android-arm64.sha256` | 111 | `284103415FC4DDDCB1A7B0EC96C476BA893D097752541C72C5D2E4C856843B89` |
| `WiesbadenSurvivors2-1.1.47-debug-symbols.zip` | 75706674 | `EC5F0415B990E6555228A0DD39ADA5994ADA94EB2EAE59ACED6D6CEFA31B97E1` |
| `WiesbadenSurvivors2-1.1.47-engine-extras.zip` | 21828121 | `27D47717F1613471E5313E524BB517AE834F77F30E141547EC3A35021F8D1831` |
| `SHA256SUMS.txt` | 220 | `800CBD8F9DB37A09FA8D0DC957BF2463D70D459C06668C502D2723969ACEE3AA` |
| `WiesbadenSurvivors2-1.1.46-to-1.1.47-Windows-x64-delta.zip` | 474898240 | `BF81EB96E2709E42ED2C09086F3DEFA5E3D5FC7777A73FFED34E69761850E366` |

- `SHA256SUMS.txt` enthält die Prüfsummen für Windows-ZIP und Android-APK;
  beide Sidecar-Dateien nennen jeweils eine Zeile mit der passenden Prüfsumme.
- Die lokalen Dateien in `Dist` haben dieselben Größen und SHA-256-Werte:
  Windows-ZIP 479.370.428 Bytes, Android-APK 323.178.899 Bytes,
  Debug-Symbole 75.706.674 Bytes, Engine-Extras 21.828.121 Bytes,
  Delta 474.898.240 Bytes.
- Tag `v1.1.46` blieb unverändert auf
  `b62886d344a5d486508335ea7844882db6eac7fa`; `Dist/Release-1.1.46` und die
  1.1.46-Pakete wurden nicht verändert.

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
- `traces/publish.log`, `traces/verify.log`, `traces/release_api.json`,
  `traces/release_latest_api.json`: Upload-/Prüflauf, unabhängige Nachprüfung,
  GitHub-API-Antwort und `releases/latest`-Antwort (nach der Veröffentlichung
  ergänzt).
- `traces/verify_qrfix.log`, `traces/qr_download_check.log`,
  `traces/release_api_qrfix.json`, `traces/release_flow_tests_qrfix.log`,
  `traces/python_tests_qrfix.log`: QR-Nachtrag mit Pflicht-Alias, anonymem
  Download und Nachprüfung (neun Assets).
- `traces/qr_decode_live.log`, `traces/qr_proof_png_decode.log`,
  `traces/qr_module_test_default.log`, `traces/python_tests_qrdecode.log` und
  [qr_alias_render.png](qr_alias_render.png): Decode der vom Client-Code
  gerenderten QR-Matrix mit `zxing-cpp`, Live-Download mit Prüfsumme,
  Standard-Testlauf und Python-Gesamtsuite (292 Tests OK, `skipped=2`).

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
