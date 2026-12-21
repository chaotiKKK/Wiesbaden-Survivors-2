# Release 1.1.54 (Windows und Android)

Stand 20. Dezember 2026. 1.1.54 ist ein Fehlerbehebungs- und Nachweis-Release:
Der Update-Download prüft vor dem Start den freien Speicherplatz und räumt alte
Teil-Dateien auf, die mobile Wellen-Vorschau ist auf 540 Design-Pixel
verbreitert, und der Boss-Balance-Nachweis läuft reproduzierbar mit einem
getrackten Runner. Die Balance bleibt gegenüber 1.1.53 unverändert.
Version 1.1.54, Android-Versionscode 71.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.54](Release/v1.1.54/NOTIZEN.md) und in
[Boss-Balance 20. Dezember 2026](Boss-Balance-20261220.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.54_local.log`).

## Änderungen

- **Speicherplatzprüfung vor dem Update-Download:**
  `Source/WS2Gameplay/Private/WS2UpdateStorage.h` ergänzt die Regeln
  `RequiredFreeBytes`, `EvaluateDownload`, `InsufficientSpaceLabel`,
  `IsStalePartial` und `CleanupStalePartials`.
  `WS2UpdateService.cpp`/`.h` prüfen in `StartDownload` vor dem Transfer
  `FPlatformMisc::GetDiskTotalAndFreeSpace` gegen die noch fehlenden
  Paketbytes plus `PartReserveBytes` (Vorgabe 16 MiB, konfiguriert als
  `PartReserveBytes=16777216` in `Config/DefaultGame.ini` `[WS2.Update]`).
  Ein vorhandenes `.part`-Paket wird angerechnet. Reicht der Platz nicht,
  startet kein Download; der Dienst setzt `bStorageBlocked`, loggt
  `WS2 UPDATE download blocked reason=storage target=... required=... free=...`
  und zeigt „Nicht genug Speicherplatz für Version X: benötigt werden Y MB,
  verfügbar sind Z MB. Bitte Speicher freigeben und erneut versuchen.“ Ist die
  Platzabfrage nicht verfügbar, bleibt der Transfer wie bisher möglich.
  Alte `.part`-Dateien anderer Pakete werden vor dem Download entfernt; das
  eigene `.part` bleibt für die Fortsetzung erhalten.
  `WS2UpdateResume.h` stellt dafür `PartialFileName` bereit.
- **Mobile Vorschaukarte:** `Source/WS2UI/Private/WS2Hud.cpp` verbreitert
  `LayoutPreviewCard` auf Touch-Geräten von 520 auf 540 Design-Pixel; Desktop
  bleibt bei 600. Die längste Ereignis-Detailzeile
  (`GOLDRAUSCH: Doppelte Materialien in dieser Welle.`) überschritt ihre
  Textbox zuvor um 3,7 px und passt jetzt vollständig. `WS2Hud.h` ergänzt im
  Nicht-Shipping-Build den Handle `GetPreviewCard`.
- **Proof- und Testhaken:**
  `WS2GameMode.cpp` kennt `-ws2proofpreview=wave:pattern:event:boss` für einen
  deterministischen Vorschauzustand (nur Nicht-Shipping); `WS2ReleaseUiProof.cpp`
  prüft Textgröße gegen den gerenderten Rahmen (`textFits`, `fits`), Kartenlage
  (`inCard`), den vollständigen dreizeiligen Auftrags-Button und den Modus
  `previewcard` für die längste Überschrift. Der Modus `previewcard` nutzt den
  Handle `GetPreviewCard`, der nur im Nicht-Shipping-Build existiert. Die
  erweiterten Release-UI-Prüfungen sind Shipping-safe und laufen nur über den
  Proof-Modus. `WS2StageOneFeelTest.cpp` verankert die längste Detailzeile, den
  festen Boss-Text und die längste Überschrift.
- **Boss-Balance-Nachweis:** `Tools/run_boss_balance_proofs.py` ist der
  getrackte Runner für Editor-Build, beide 20-Wellen-Kampagnen, Fernkampf-,
  Update- und Boss-Automation, Balance-Skripte und die isolierte
  `bulwark`-Messung; er schreibt `EVIDENCE.txt`, `summary.json` und
  `commands.log`. `Tools/test_run_boss_balance_proofs.py` prüft Parser,
  Blink- und Schildauswertung, Wiederherstellung von `bosses.json` und die
  Ablehnung eines schmutzigen `bosses.json`. `WS2BossAttacks.cpp` loggt beim
  Blink zusätzlich `landingDistance` und `minLanding`.
- **Tests:** `Source/WS2Gameplay/Private/WS2UpdateStorageTest.cpp`
  (`WS2.Update.StorageSpace`) prüft Anforderung, Reserve, vorhandenes
  `.part`, Grenzfälle, Meldung und Aufräumen alter Teile. Die Automation steigt
  von 177 auf **178** Tests. `WS2BossPhaseAbilitiesTest.cpp` schärft das
  0,22-s-Fenster (0,21 s blockiert, 0,02 s später treffen), pinnt
  `BossVolleyHitGuard = 0,22 s`, `BlinkRetryDelay = 1,5 s`, die
  Mindestdistanz und die Bergbahn-Phasenfolge `rally` / `mend` / `blink`.
  `Tools/test_android_update_install.py` sichert die Speicherprüfung und die
  Konfiguration; `test_release_147_ux.py`, `test_check_android_arm64_device.py`
  und `check_android_arm64_device.py` erwarten 1.1.54 (71).
- **Keine Balance- oder Inhaltsänderung:** Gegner, Bosse, Waffen, Arenen,
  Klang, Haptik, Brandmauer, LAN-Koop und der Update-Ablauf (Windows automatisch,
  Android nur nach Tipp) entsprechen 1.1.53. Die 20-Wellen-Proofs aus 1.1.53
  gelten mit denselben Werten weiter (2/2 Victory).

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.54` / `Tag=v1.1.54`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.54` / `StoreVersion=71` (vorher 70); Eintrag `1.1.54`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet standardmäßig
  1.1.54 (71); `Tools/test_release_147_ux.py`,
  `Tools/test_check_android_arm64_device.py` und `Docs/Android-ARM64-Abnahme.md`
  sind auf 1.1.54 (71) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.54`, Versionscode 71,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.54-Windows-x64.zip` | 479.472.217 | `1110AC6A146DEE0928E9842E011AC06486D1346954B0BF5A5218129B38E4B209` |
| `WiesbadenSurvivors2-1.1.54-Windows-x64.sha256` | 109 | `41EB9F637D00764073128F6D7C89FC38A229C74499A3B85483F4B266417BB560` |
| `WiesbadenSurvivors2-1.1.54-Android-arm64.apk` | 323.310.655 | `C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247` |
| `WiesbadenSurvivors2-1.1.54-Android-arm64.sha256` | 111 | `4EFC353BB9D038190808D6F182B89CB9097088007D57B9DED5E8466E58AC97CC` |
| `WiesbadenSurvivors2-1.1.54-debug-symbols.zip` | 76.193.529 | `8CEF28B136ACC27ECF212B5EAD611ABF62F33DDEB8B9963316A99E50978BCA4E` |
| `WiesbadenSurvivors2-1.1.54-engine-extras.zip` | 21.828.121 | `BFF5C0129C4D27B3642C0BE5807721FCF0910C04A7E4F96A353CA67ABCA72CA4` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.310.655 | `C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247` |
| `WiesbadenSurvivors2-1.1.53-to-1.1.54-Windows-x64-delta.zip` | 100.551.287 | `07A360F1AC198FF41B6C1BC353FECACF4C83E1926475469ACA94B6E37A1FB40C` |
| `SHA256SUMS.txt` | 220 | `0694B6A413B2A233A235997B4C849F1849751AD00442D4DBEDC7082368BE900A` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.54
  apk_bytes=323310655 budget_bytes=350000000 headroom_bytes=26689345`; Delta
  1.1.53 → 1.1.54 `PASS` (6 geändert, 0 entfernt, 100.551.287 Bytes,
  95,9 MiB); Update-Simulation 1.1.53 → 1.1.54 `PASS` (Download 582.592.703
  Bytes, 30 Einträge, Neustart ohne neue Anfrage);
  `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.54 (not published)`,
  Exit 0, Log `Build/release_all_1.1.54_local.log`.
- **Automation:** `Automation RunTests WS2`: **178/178 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_1.1.54.log`), inklusive
  `WS2.Update.StorageSpace` und `WS2.Update` 11/11.
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** 374 Python-Testläufe aus 18 Modulen OK (1 übersprungen;
  `test_release_flow` läuft doppelt geladen,
  `Build/python_workflow_1.1.54.log`); `Tools.test_release_147_ux` und
  `Tools.test_check_android_arm64_device` 26 Tests OK;
  `Tools.test_android_update_install` 18 Tests OK;
  `Tools.test_run_boss_balance_proofs` 5 Tests OK;
  `package_windows_release.py --version 1.1.54 --verify` `PASS staged manifest
  files=33`; `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `check_android_release.py --version 1.1.54` `ANDROID_ARTIFACT_OK 1.1.54
  arm64-v8a 323310655
  C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247`
  (`Build/android_release_check_1.1.54.log`).

## Veröffentlichung

1.1.54 ist seit dem 20. Dezember 2026, 14:58:45 MEZ
(`published_at=2026-12-20T13:58:45Z`), als öffentliches `latest` mit neun Assets
unter https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.54
veröffentlicht. Tag `v1.1.54` zeigt auf Commit
`9bd26ad01331b38fc2cd54a9d34aed79ddc204b5`. Die Veröffentlichung lief lokal
über `python Tools/release_all.py --version 1.1.54 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.54 --skip-build
--skip-package --skip-sim` (Draft anlegen, alle Assets hochladen, Größe,
SHA-256, Prüfsummen, QR-Alias, APK-v2-Signatur und `releases/latest` prüfen,
erst dann `--latest` setzen); Log `Build/release_all_1.1.54_publish.log` endet
mit `RELEASE_ALL_OK  v1.1.54 verified and public (9 assets)`. Die unabhängige
Nachprüfung `python Tools/release_all.py --version 1.1.54 --verify-only
--android-out C:/WS2-Android-1.1.54` meldete `RELEASE_ALL_OK  verified
published release v1.1.54` (`Build/release_all_1.1.54_verify.log`). Der
Tag-Workflow wartete auf den offline gegangenen Runner `WS2-HP-UE59`; der
wartende Lauf `50632739265` wurde abgebrochen. `Python-Tests` auf `9bd26ad` ist
grün (Lauf `50632737401`).

## Keystore-Sicherung (Nachtrag 20. Dezember 2026)

Die Android-Signatur bleibt unverändert. Die für 1.1.54 verwendete
Schlüsseldatei `%USERPROFILE%\.android\debug.keystore` (PKCS12, Alias
`androiddebugkey`) trägt das gepinnte Zertifikat `34ee…a1c9`; `apksigner`
bestätigt denselben Signer für die 1.1.54-APK.

Eine verschlüsselte Sicherung liegt außerhalb des Repos unter
`C:\Users\HP\WS2-Android-Keystore-Backup\WiesbadenSurvivors2-Android-debug-keystore-34eea1c9.enc`
(2.640 Bytes, SHA-256
`2F85CA32ACB27B5AF07D072858089B5FB04542BEEE48C26489AAD73A94F3EC3`; daneben
`.enc.sha256` und `README.txt`). Verschlüsselung: AES-256-CBC mit
PBKDF2-HMAC-SHA256, 600.000 Runden und zufälligem Salz (OpenSSL 3.5.9). Die
Passphrase steht nicht in der Sicherung, in dieser Doku oder im Repo. Sie
liegt nur beim Nutzer.

Die Wiederherstellung wurde real geprüft: Sicherung in ein temporäres
Verzeichnis entschlüsselt, Datei bytegleich zur Quelle (`cmp` und SHA-256),
`keytool` meldet `androiddebugkey` als `PrivateKeyEntry` mit Zertifikat
`34:EE:87:56:…:A1:C9` und RSA 2048 Bit; ein PKCS12-Probeimport lud den
Schlüssel erfolgreich. Befehle und Prüfprotokoll stehen in
[Android-Keystore-Backup](Release/Android-Keystore-Backup.md).

Offen bleibt nur die Kopie auf ein getrenntes Medium außerhalb dieses PCs
und die getrennte Aufbewahrung der Passphrase durch den Nutzer. Die
veröffentlichten 1.1.54-Pakete und der GitHub-Releasetext bleiben
unverändert.
