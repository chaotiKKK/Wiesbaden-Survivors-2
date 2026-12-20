# Wiesbaden Survivors 2 · 1.1.51 (Windows und Android)

Stand 20. Dezember 2026. 1.1.51 ist ein Fehlerbehebungs-Release gegenüber dem
veröffentlichten 1.1.50 und ändert nichts am Spiel. Version 1.1.51,
Android-Versionscode 68.

**Veröffentlichung:** 20. Dezember 2026, 02:27:40 MEZ, öffentliches `latest` mit
neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.51
(Tag `v1.1.51`, Commit `883f8e15f95eeba648baf41a36585168b1c1392b`).

## Das ist neu

### Update-Helfer

- **Delta-Update ohne `Expand-Archive -Force`.** `Apply-WS2Update.ps1` entpackt
  das Delta-ZIP jetzt über `System.IO.Compression.ZipFile` und
  `ExtractToFile` und prüft dabei jeden Eintrag gegen Pfadausbrüche. Unter
  Windows PowerShell 5.1 mit .NET Framework 4.8 scheiterte
  `Expand-Archive -Force` bisher an einem fehlenden
  `ExtractToDirectory`-Overload mit drei Argumenten.

### Release-Upload

- **Upload-Log nur je Lauf.** `run_upload` in `Tools/release_all.py` liest für
  die Fehlerklassifikation nur noch die Ausgabe des aktuellen Uploads statt der
  letzten 8192 Bytes des fortgeschriebenen Logs. Alte `HTTP 404`-Zeilen im Log
  konnten einen transienten `HTTP 408`-Abbruch sonst als permanent einstufen
  und einen Wiederholungsversuch verhindern.

### Unverändertes Spiel

- Gameplay, Balance, HUD, Klang, Haptik, Brandmauer, LAN-Koop und der
  ausdrückliche Android-Update-Download entsprechen 1.1.50. Die
  Update-Simulation und das Delta von 1.1.50 bleiben Bestandteil des Releases.

## Prüfungen und Belege

- **Build und Pakete:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Windows-Paket `--verify`
  und `--check-docs` bestanden (`DOC_ARTIFACTS_OK`); Android-APK
  `ANDROID_ARTIFACT_OK 1.1.51 arm64-v8a 323294959
  ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943`;
  `DOWNLOAD_SIZE_OK 1.1.51 apk_bytes=323294959 budget_bytes=350000000`; Delta
  1.1.50 → 1.1.51 `PASS` (6 geändert, 0 entfernt, 100.539.360 Bytes);
  Update-Simulation 1.1.50 → 1.1.51 `PASS` (Download 582.549.505 Bytes);
  `RELEASE_ALL_LOCAL_OK`, Log `Build/release_all_1.1.51_local.log`.
- **Automation:** `Automation RunTests WS2`: **177/177 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_1.1.51_full.log`).
- **Python:** Workflow-Module 301 Tests OK (1 übersprungen,
  `Build/python_workflow_1.1.51.log`); `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`.
- **Veröffentlichung:** `RELEASE_ALL_OK  v1.1.51 verified and public (9 assets)`
  (`Build/release_all_1.1.51_publish.log`) und `RELEASE_ALL_OK  verified
  published release v1.1.51` (`Build/release_all_1.1.51_verify.log`); der
  wartende Tag-Lauf `50563483223` wurde abgebrochen, `Python-Tests` auf dem
  nachgelagerten Commit `f178b8d` ist grün (Lauf `50563995266`).

Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.51.md](../../Release-1.1.51.md).

## Offene Punkte

- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die vollständige Sichtprüfung der
  1.1.51-APK (Versionscode 68) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.51 wird
  deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht.
