# Belege Release 1.1.48

Stand 19. Dezember 2026. 1.1.48 ist **veröffentlicht**: Tag `v1.1.48` zeigt
auf Commit `574cae2ac7c41151a5fb6ea1ec59f12a5d09c159`, der GitHub-Tag-Lauf
`50479498219` war erfolgreich, und das
[GitHub-Release v1.1.48](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.48)
ist öffentlich und `latest` mit neun Assets. Die 1.1.47-Pakete, der Tag
`v1.1.47` und seine Belege blieben unverändert. `Dist` und die drei
`DIST_ARTIFACTS`-Blöcke beschreiben inzwischen die veröffentlichten
Workflow-Pakete; die früheren Werte des lokalen Kandidatenlaufs weichen leicht
ab und stehen in den Build-Logs.

## GitHub-Tag-Lauf und Veröffentlichung

- [Release-API](traces/release_api.json): `tag_name=v1.1.48`, `draft=false`,
  `prerelease=false`, `published_at=2026-12-19T11:35:34Z`, neun Assets, alle
  `state=uploaded`; Windows-ZIP 479.373.294 Bytes
  `0705357DB5919A97198B0DE5F7210558AF60CA86C50468CFBE2DF8C5B22E613F`,
  Android-APK 323.181.171 Bytes
  `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`,
  QR-Alias mit gleichem Hash und gleicher Größe, Delta 474.901.106 Bytes
  `181C92AF240D1785C13C5B6FC3892177605CD7B2013DBD35D518047333A86532`.
- [Latest-API](traces/release_latest_api.json): `releases/latest` liefert
  `v1.1.48` mit derselben Release-ID.
- [Tag-Workflow-Lauf](traces/github_release_run.log): Lauf
  [`50479498219`](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50479498219)
  auf `574cae2…` war erfolgreich (50m26s); `PASS shipping`, `PASS editor`,
  `PASS buildcookrun`, `PASS archive`, `PASS Android BuildCookRun`,
  `Android package verified`, `PASS delta … (8 changed, 0 removed,
  452.9 MiB)`, neun Uploads, `VERIFY draft release v1.1.48`,
  `PASS APK signature … (v2, package=de.wiesbadensurvivors.ws2,
  version=1.1.48, arm64)`, `PUBLISH v1.1.48`, `PASS release is public:
  v1.1.48`, `PASS releases/latest = v1.1.48`,
  `RELEASE_ALL_OK  v1.1.48 verified and public (9 assets)`.
- [Öffentliche Prüfsummenprüfung](traces/verify_public.log): die von GitHub
  geladenen Dateien `SHA256SUMS.txt`,
  `WiesbadenSurvivors2-1.1.48-Windows-x64.sha256` und
  `WiesbadenSurvivors2-1.1.48-Android-arm64.sha256` stimmen bytegenau mit den
  API-Digests überein; `SHA256SUMS.txt` und beide Sidecars nennen die
  API-Digests von Windows-ZIP und Android-APK; der QR-Alias ist bytegleich mit
  der versionierten APK; `RELEASE_PUBLIC_OK tag=v1.1.48 assets=9
  published_at=2026-12-19T11:35:34Z latest=v1.1.48`.
- **`Dist` nach Veröffentlichung:** [Dist-Prüfung](traces/dist_published_checks.log):
  `package_windows_release.py --version 1.1.48 --verify` → Exit 0,
  `PASS staged manifest files=33`, ZIP/Debug/Extras/Sidecar `PASS`;
  `check_android_release.py --version 1.1.48` → `ANDROID_ARTIFACT_OK 1.1.48
  arm64-v8a 323181171
  861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`;
  `package_windows_release.py --version 1.1.48 --check-docs` →
  `DOC_ARTIFACTS_OK` (4 Dist-Artefakte passen zu `README.md`, `AGENTS.md`,
  `Docs/LAN_VALIDATION_RUNBOOK.md`).
- **Korrekturhistorie:** Lauf `50476965988` brach an einer
  Python-3.14-`SyntaxWarning` in `Tools/unreal_step.py` ab (behoben in
  `a7a6f0e`); Lauf `50478293387` an der Ablehnung eines
  GitHub-Actions-Installationstokens in `Tools/release_all.py` (behoben in
  `574cae2`, zwei neue Tests). Der dritte Lauf `50479498219` war erfolgreich.

## Bau, Pakete und Update-Simulation

Die Build- und Simulationsbelege stammen aus dem lokalen Kandidatenlauf; seine
`Dist`-Werte wurden nach der Veröffentlichung durch die Workflow-Pakete ersetzt
(siehe oben). Die Verifikationen unten prüfen den abgeglichenen `Dist`-Stand.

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
  (`Dist/WiesbadenSurvivors2-1.1.48.zip` 479.373.294 Bytes
  `0705357D…613F`, Debug 75.613.122 Bytes `332C51DA…9DE9`, Extras
  21.828.121 Bytes `91326580…5F85`, Sidecar 319 Bytes `E29D171D…90FE`).
- [Android-Verifikation](traces/android_check.log):
  `check_android_release.py --version 1.1.48` → `ANDROID_ARTIFACT_OK 1.1.48
  arm64-v8a 323181171
  861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`;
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

- [CI-/Python-Suite](traces/python_tests.log): `Ran 318 tests in 48.595s`,
  `OK (skipped=2)`.
- [Release-Tests](traces/release_flow_tests.log): Release-Flow-Suite
  `Ran 86 tests in 9.384s`, OK; [ReleaseAllTests](traces/release_all_tests.log):
  29 Tests OK; [1.1.47-UX-/Versionsgate](traces/release_147_ux_tests.log):
  4 Tests OK.
- [Release-Workflow-Preflight](traces/release_workflow_check.log):
  `RELEASE_WORKFLOW_PREFLIGHT_OK`; 184 Skripte, 12 Draft-Dry-Run-Szenarien,
  Doku-Blöcke passen zu `Dist` 1.1.48, Android-Gate für 1.1.48 vollständig
  gelaufen.
- [Veröffentlichte Release-Prüfung](traces/release_verify_only.log):
  `release_all.py --version 1.1.48 --android-out C:/WS2-Android-1.1.48
  --verify-only` → Exit 0, `RELEASE_ALL_OK  verified published release
  v1.1.48` (neun Assets, Größen, SHA-256, Sidecars und APK-v2-Signatur).
- [Geräteprüfung, alter read-only Lauf](traces/android_arm64_device.log): vor
  der Installation `ANDROID_ARM64_ACCEPTANCE_OK` (`f030379a` hardware-arm64,
  APK 1.1.48 (65) `861A…8CE6`); der damalige read-only Check belegte nur Gerät
  und APK-Datei. Danach [`adb install -r` → `Success`](traces/android_install_1.1.48.log)
  (Exit 0, 14 s); unmittelbar anschließend war das Gerät vom USB getrennt
  ([Blocker und Check danach](traces/android_device_post_disconnect.log),
  [Watcher](traces/android_device_watch_1.1.48.log),
  [erneute Anschlussversuche 13:45](traces/android_device_reconnect_attempts.log)).
- [Geschärfter ARM64-Abnahmecheck](traces/android_arm64_acceptance_no_device.log):
  `Tools/check_android_arm64_device.py` verlangt jetzt Gerät, lokale APK,
  installierte Version 1.1.48 (65)/ABI, installierten APK-SHA256, Kaltstart
  (`am force-stop` + `am start -W`), 15 s stabilen Vordergrund und kein
  Crash/ANR; sonst Exit 1 mit differenziertem Urteil. Realer Lauf ohne Gerät
  am 19. Dezember 2026, 13:45 MEZ: APK-Identität PASS, dann
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1; kein PASS).
  [22 Vertragstests OK](traces/android_arm64_acceptance_tests.log).
  Versionsabfrage nach der Installation, APK-Hash, App-Start und Testplan auf
  dem Gerät stehen aus. Details und exakte Befehle:
  [Android-Geräteprüfung 1.1.48](../../../evidence/android-device-20261219/INDEX.md).
- [Diff-Check](traces/git_diff_check.log): `git diff --check` → Exit 0,
  keine Whitespace-Fehler im aktuellen Release-Doku- und Evidence-Stand.

## Runner

- [GitHub-Runner](traces/github_runner.log): Runner `WS2-HP-UE59` ist mit
  Version 2.339.1 und den Labels `self-hosted`, `Windows`, `X64`,
  `unreal-5.9`, `gpu` registriert und online; Verzeichnis
  `C:/WS2-Actions-Runner`. Er läuft in der Benutzersitzung und muss nach einem
  Neustart über `run.cmd` gestartet werden.

## Nicht ausgeführt

Die vollständige Abnahme auf dem physischen ARM64-Telefon wurde nicht
ausgeführt. Die 1.1.48-APK wurde per `adb install -r` installiert (`Success`,
Exit 0, 14 s); danach war `f030379a` nicht mehr am USB-Bus (`adb devices -l`
leer; erneute `adb connect`-Versuche bis 13:45 MEZ abgelehnt, Telefon im WLAN
per Ping erreichbar). Der geschärfte `check_android_arm64_device.py`-Lauf
meldete ohne Gerät real `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1) und kann
ohne Version/Code/Hash/Start/Vordergrund/Crash-Nachweis nie PASS melden; 22
Vertragstests sind grün. Offen sind nur der physische Geräteanschluss sowie
Versionsabfrage, APK-Hash, App-Start, Testplan und Sichtprüfung auf dem
Telefon; Details und exakte Befehle stehen in
[Docs/evidence/android-device-20261219/INDEX.md](../../../evidence/android-device-20261219/INDEX.md)
und in [Docs/Release-1.1.48.md](../../Release-1.1.48.md).
