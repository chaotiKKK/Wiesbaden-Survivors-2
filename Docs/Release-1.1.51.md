# Release 1.1.51 (Windows und Android)

Stand 20. Dezember 2026. 1.1.51 ist ein Fehlerbehebungs-Release gegenüber dem
veröffentlichten 1.1.50: Der Windows-Delta-Helfer entpackt sein Paket ohne
`Expand-Archive -Force` und läuft dadurch auch unter Windows PowerShell 5.1 mit
.NET Framework 4.8; der Release-Upload wertet für die Fehlerklassifikation nur
die Ausgabe des aktuellen Uploads aus. Am Spiel ändert sich nichts. Version
1.1.51, Android-Versionscode 68.

Änderungen und Prüfungen im Detail stehen in
[Release-Notizen 1.1.51](Release/v1.1.51/NOTIZEN.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.51_local.log`).

## Änderungen

- **Update-Helfer:** `Source/WS2Gameplay/Private/WS2UpdateApplyScript.h`
  entpackt das Delta-ZIP über `System.IO.Compression.ZipFile` und
  `ExtractToFile` und validiert die Einträge dabei gegen Pfadausbrüche.
- **Release-Upload:** `Tools/release_all.py` liest in `run_upload` nur noch die
  Ausgabe des aktuellen Uploads; Regressionstest in `Tools/test_release_flow.py`.
- **Keine Spieländerungen:** Gameplay, Balance, HUD, Klang, Haptik und
  Android-Update entsprechen 1.1.50.

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.51` / `Tag=v1.1.51`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.51` / `StoreVersion=68` (vorher 67); Eintrag `1.1.51`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet standardmäßig
  1.1.51 (68); `Tools/test_release_147_ux.py`, `Tools/test_check_android_arm64_device.py`
  und `Docs/Android-ARM64-Abnahme.md` sind auf 1.1.51 (68) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.51`, Versionscode 68,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.51-Windows-x64.zip` | 479.460.287 | `A3FE1A04E1C2ABDC8D3771B866D5606C3C5D759C92FF723C53CED75BAA34A5B7` |
| `WiesbadenSurvivors2-1.1.51-Windows-x64.sha256` | 109 | `D3E6807348F693C48CE2B4AB20F68C6190A139325323A70FA1895D9EF04B50F7` |
| `WiesbadenSurvivors2-1.1.51-Android-arm64.apk` | 323.294.959 | `ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943` |
| `WiesbadenSurvivors2-1.1.51-Android-arm64.sha256` | 111 | `7680DEED9546DB83C94DE140DB2CA55F0D4E1B223B0FD3DA4C01171E72FA1826` |
| `WiesbadenSurvivors2-1.1.51-debug-symbols.zip` | 76.169.556 | `00906F5FCE38F6B5A143E41FE2B001B27838F96FB9478154095C989F4186C868` |
| `WiesbadenSurvivors2-1.1.51-engine-extras.zip` | 21.828.121 | `157CB050978C4DAF004FD7C50E9286331B0A68A1B7294BD95FFE03D82B795FE5` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.294.959 | `ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943` |
| `WiesbadenSurvivors2-1.1.50-to-1.1.51-Windows-x64-delta.zip` | 100.539.360 | `2EB8DF71504C1B3FCC32912EE985B98BCC3602DDBC73C94003292120586FF3B3` |
| `SHA256SUMS.txt` | 220 | `3A73EF7FCE6C0B7FFA87665DCADBAC635E4488B6F2BF85E57DC3249247966D6E` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Windows-Paket mit
  `--verify` und `--check-docs` bestanden (`DOC_ARTIFACTS_OK`); Android-APK
  `ANDROID_ARTIFACT_OK 1.1.51 arm64-v8a 323294959
  ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943`;
  Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.51 apk_bytes=323294959
  budget_bytes=350000000 headroom_bytes=26705041`; Delta 1.1.50 → 1.1.51
  `PASS` (6 geändert, 0 entfernt, 100.539.360 Bytes, 95,9 MiB).
- **Update-Simulation:** 1.1.50 → 1.1.51 `PASS` (Download 582.549.505 Bytes,
  30 Einträge, Neustart ohne neue Anfrage); `RELEASE_ALL_LOCAL_OK  local steps
  passed for v1.1.51 (not published)`, Exit 0, Log
  `Build/release_all_1.1.51_local.log`.
- **Automation:** `Automation RunTests WS2`: **177/177 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_1.1.51_full.log`).
- **Python:** Workflow-Module 301 Tests OK (1 übersprungen,
  `Build/python_workflow_1.1.51.log`); `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`.

## Veröffentlichung

1.1.51 ist seit dem 20. Dezember 2026, 02:27:40 MEZ
(`published_at=2026-12-20T01:27:40Z`), als öffentliches `latest` mit neun Assets
unter https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.51
veröffentlicht. Tag `v1.1.51` zeigt auf Commit
`883f8e15f95eeba648baf41a36585168b1c1392b`. Die Veröffentlichung lief lokal
über `python Tools/release_all.py --version 1.1.51 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.51 --skip-build --skip-package --skip-sim`
(Draft anlegen, alle Assets hochladen, Größe, SHA-256, Prüfsummen, QR-Alias,
APK-v2-Signatur und `releases/latest` prüfen, erst dann `--latest` setzen);
Log `Build/release_all_1.1.51_publish.log` endet mit
`RELEASE_ALL_OK  v1.1.51 verified and public (9 assets)`. Die unabhängige
Nachprüfung `python Tools/release_all.py --version 1.1.51 --verify-only
--android-out C:/WS2-Android-1.1.51` meldete `RELEASE_ALL_OK  verified
published release v1.1.51` (`Build/release_all_1.1.51_verify.log`). Der
Tag-Workflow-Lauf `50563483223` wartete auf den offline gegangenen Runner
`WS2-HP-UE59` und wurde abgebrochen; gebaut und veröffentlicht wurde deshalb
lokal. Der nachgelagerte Branch-Commit `f178b8d` startet Windows PowerShell im
Delta-Test mit sauberem `PSModulePath` (GitHub-Actions-pwsh-7-Problem) und ist
nicht Teil des Tags `v1.1.51`; `Python-Tests` auf `f178b8d` ist grün (Lauf
`50563995266`).

## Offene Punkte

- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die vollständige Sichtprüfung der
  1.1.51-APK (Versionscode 68) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Bresche im Spiel:** Die Druckanzeige ist regel-, Snapshot- und
  client-pulsgetestet; Playtest im Getümmel und Mischbewertung der neuen Cues
  stehen aus.
