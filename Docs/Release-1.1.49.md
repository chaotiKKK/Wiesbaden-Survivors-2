# Release 1.1.49 (Windows und Android)

Stand 19. Dezember 2026. 1.1.49 ist **veröffentlicht**: Tag `v1.1.49` zeigt
auf Commit `5005486397d40d1050ffb9ed246165be03a6d13f`, der GitHub-Tag-Lauf
`50500364269` hat das Release veröffentlicht, und das
[GitHub-Release v1.1.49](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.49)
ist seit 19. Dezember 2026, 16:46:45 MEZ (`published_at=2026-12-19T15:46:45Z`),
öffentlich und `releases/latest`. Es enthält neun Assets. Die 1.1.48-Pakete
und -Belege wurden nicht verändert.

Gegenüber 1.1.48 bringt 1.1.49 die erste Ausbaustufe „Sofort spürbar“ für
Gameplay und Gunplay sowie die Härtungen seit dem 1.1.48-Release. Änderungen
und Prüfungen im Detail stehen in
[Release-Notizen 1.1.49](Release/v1.1.49/NOTIZEN.md).

## Veröffentlichte Assets

Der GitHub-Tag-Lauf `50500364269` hat 1.1.49 auf dem Runner `WS2-HP-UE59`
gebaut, in einem Draft geprüft und anschließend veröffentlicht. Alle neun
Assets sind `state=uploaded`; die API-Digests stimmen mit `SHA256SUMS.txt`,
den beiden Sidecars und den lokalen Dateien im Runner-Arbeitsordner überein.

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.49-Windows-x64.zip` | 479.403.927 | `AE1891D06DEB98A7640DE7A01E90D9B021C3316CF5B230E027F74D16139FDECF` |
| `WiesbadenSurvivors2-1.1.49-Windows-x64.sha256` | 109 | `7B2001E18835F9148E6A18F3692F6F2FF5B8C6BDA86FCC62BE5C3B98AFAE55BE` |
| `WiesbadenSurvivors2-1.1.49-Android-arm64.apk` | 323.231.311 | `E55B448055640C5D244743B0098EB85418C5E12983E23D70A07AA6D35F3EAAD8` |
| `WiesbadenSurvivors2-1.1.49-Android-arm64.sha256` | 111 | `13078D2010AC02899E524FD36E4BC970C9562E97A16168123B3434876C10CC35` |
| `WiesbadenSurvivors2-1.1.49-debug-symbols.zip` | 75.675.037 | `CA156AB2AAB1BA2F2B7DF3F8EC8243E21EB4DA31D152300343BA6BCE9A6E60D4` |
| `WiesbadenSurvivors2-1.1.49-engine-extras.zip` | 21.828.121 | `3A06685C2884E4A545C9D745023518E97549DC7F0CE0F8F7DAEBB5C57555F6C4` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.231.311 | `E55B448055640C5D244743B0098EB85418C5E12983E23D70A07AA6D35F3EAAD8` |
| `WiesbadenSurvivors2-1.1.48-to-1.1.49-Windows-x64-delta.zip` | 101.969.205 | `4E8343BB428AC883514D3D6DA1FC80FC6044D32317585E59E700AF077B4E81BA` |
| `SHA256SUMS.txt` | 220 | `52B31A2E2F494AAE439DA61B311B09302ED1E2268391DD46C03D804C487B55FB` |

`SHA256SUMS.txt` listet die Windows-ZIP und die versionierte Android-APK mit
denselben Digests; die beiden Sidecars nennen jeweils eine Datei mit `*`.
Der QR-Alias ist bytegleich mit der versionierten APK.

## Android-APK

- Paket `de.wiesbadensurvivors.ws2`, Version `1.1.49`, Versionscode `66`,
  minSdk `26`, targetSdk `36`, ABI `arm64-v8a`, Texturformat `ETC2`.
- 323.231.311 Bytes, SHA-256
  `E55B448055640C5D244743B0098EB85418C5E12983E23D70A07AA6D35F3EAAD8`.
- Signatur: APK Signature Scheme v2 gültig, ein Signer, Zertifikat
  `C=US, O=Android, CN=Android Debug`, SHA-256
  `34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`
  (gepinnt in `Tools/package_android.py`).
- Download-Größenbudget: 323.231.311 Bytes bei Budget 350.000.000 Bytes,
  26.768.689 Bytes Luft (`DOWNLOAD_SIZE_OK 1.1.49`).

## Windows und Delta

- Windows-ZIP 479.403.927 Bytes, SHA-256
  `AE1891D06DEB98A7640DE7A01E90D9B021C3316CF5B230E027F74D16139FDECF`.
- Debug-Symbole 75.675.037 Bytes und Engine-Extras 21.828.121 Bytes.
- Delta `1.1.48 → 1.1.49`: 101.969.205 Bytes (97,2 MiB), SHA-256
  `4E8343BB428AC883514D3D6DA1FC80FC6044D32317585E59E700AF077B4E81BA`;
  8 geänderte und 0 entfernte Dateien.

## Workflow-Lauf

Der Lauf
[`50500364269`](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50500364269)
lief auf dem selbstgehosteten Runner `WS2-HP-UE59` (`self-hosted`, `Windows`,
`X64`, `unreal-5.9`, `gpu`). Er startete am 19. Dezember 2026 um 15:42:26 MEZ
(`2026-12-19T14:42:26Z`); die Veröffentlichung erfolgte um 16:46:45 MEZ
(`2026-12-19T15:46:45Z`). Der Lauf wurde mit `conclusion=failure`
abgeschlossen: Der Veröffentlichungsschritt (`Package Android, publish draft,
verify and release`) endete um 15:46:51Z mit `success` und
`RELEASE_ALL_OK ... (9 assets)`; danach ging Runner `WS2-HP-UE59` während des
Schritts „Upload release artifacts and logs“ offline (letzter Runner-Log
15:56:54Z, Runner-Status `offline`). Dieser Schritt ist mit
`continue-on-error: true` markiert und nicht Teil der Release-Assets; er
erzeugte kein Artifact. Das veröffentlichte Release und seine neun Assets
sind davon unberührt und wurden unabhängig geprüft.

- Release-Tooltests vor dem Build: `Tools.test_release_flow` und
  `Tools.test_android_download_qr` bestanden.
- Shipping-, Editor-, Asset-Prüfung, Cook/Archivierung und Delta-Vorbereitung
  bestanden; Android-BuildCookRun bestanden, APK verifiziert.
- `release_all.py` meldete `DOWNLOAD_SIZE_OK 1.1.49 apk_bytes=323231311
  budget_bytes=350000000`, `PASS APK signature ... (v2,
  package=de.wiesbadensurvivors.ws2, version=1.1.49, arm64)`,
  `PASS SHA256SUMS.txt`, `PASS public QR download
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk
  (anonymous HEAD, bytes=323231311)`, `PASS releases/latest = v1.1.49` und
  `RELEASE_ALL_OK  v1.1.49 verified and public (9 assets)`.

## Unabhängige Prüfung am veröffentlichten Release

- `python Tools/release_all.py --version 1.1.49 --verify-only` (mit den
  lokalen Dateien aus dem Runner-Arbeitsordner) endete mit
  `RELEASE_ALL_OK  verified published release v1.1.49`: alle neun Assets
  stimmen in Größe und SHA-256 mit der GitHub-API und den Dateien des
  Runner-Laufs überein; Windows-ZIP und Android-APK stimmen zusätzlich mit
  `SHA256SUMS.txt` und den beiden Sidecars überein; die APK-v2-Signatur ist
  gültig; der anonyme HEAD auf den QR-Alias liefert HTTP 200 mit 323.231.311
  Bytes; `releases/latest` ist `v1.1.49`.
- Vor dieser Prüfung wurde `--verify-only` so korrigiert, dass es die
  versionierte APK auch im Android-Ausgabeverzeichnis findet und dort einer
  älteren Kopie in `Dist` vorzieht (`verify_only_assets` in
  `Tools/release_all.py`); Tests in `Tools/test_release_flow.py` decken Pfad,
  Vorrang und fehlende APK ab. `Tools.test_release_flow` lief danach mit
  92 Tests grün.
- Lokal vor dem Tag: Editor-Build `PASS`, 8/8 Automationstests
  (`WS2.Combat.Evade.PerfectRewards`, `WS2.Combat.Evade.PerfectWindow`,
  `WS2.Combat.Flow.StagesAndZugabe`, `WS2.Gameplay.Bounty.Conditions`,
  `WS2.Gameplay.Contracts.Bonus`, `WS2.Gameplay.DeathCoach.CauseAndTip`,
  `WS2.HUD.StageOne.PreviewAndBuildText`, `WS2.LAN.HostContinuation.WorstCase`),
  `Tools.test_release_147_ux`, `Tools.test_android_update_install`,
  `Tools.test_download_size`, `Tools.test_android_download_qr`,
  `check_progression.py` und `check_release_workflow.py` grün.

## Pakete in `Dist`

Der lokale `Dist`-Ordner auf dem Build-Rechner enthält weiterhin die
veröffentlichten 1.1.48-Pakete; die `DIST_ARTIFACTS`-Blöcke in `README.md`,
`AGENTS.md` und `Docs/LAN_VALIDATION_RUNBOOK.md` beschreiben daher 1.1.48. Die
1.1.49-Pakete liegen im GitHub-Release und im Runner-Arbeitsordner
`C:/WS2-Actions-Runner/_work/Wiesbaden-Survivors-2/Wiesbaden-Survivors-2/Dist`.
Die Werte in dieser Datei stammen aus dem veröffentlichten Release und den
Dateien des Runner-Laufs.

## Offene Punkte

Runner `WS2-HP-UE59` ist derzeit offline und muss vor dem nächsten Tag-Lauf
wieder gestartet werden; das Workflow-Artifact des Laufs `50500364269` fehlt
wegen des Abbruchs im Upload-Schritt. Geräteabhängige Punkte aus
1.1.47/1.1.48 bleiben offen: LAN mit zwei echten Geräten, Leistung/Wärme auf
dem Telefon, In-App-Update auf einem physischen Gerät, hörbare Audio- und
Barrierefreiheitsabnahme sowie die vollständige Geräte- und Sichtprüfung der
1.1.49-APK (Versionscode 66). Details stehen in den
[Release-Notizen 1.1.49](Release/v1.1.49/NOTIZEN.md).
