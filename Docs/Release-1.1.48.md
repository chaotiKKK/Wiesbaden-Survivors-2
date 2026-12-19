# Release 1.1.48 (Windows und Android) – Release-Kandidat

Stand 19. Dezember 2026. 1.1.48 ist lokal gebaut und geprüft, aber
**nicht veröffentlicht**: Tag `v1.1.48` ist nicht angelegt oder gepusht, es
gibt keinen GitHub-Lauf und keinen Upload. `Dist` und die
`DIST_ARTIFACTS`-Blöcke in `README.md`, `AGENTS.md` und
`Docs/LAN_VALIDATION_RUNBOOK.md` beschreiben jetzt den lokal gebauten
1.1.48-Kandidaten; 1.1.47 bleibt die zuletzt auf GitHub veröffentlichte
Version. Die 1.1.47-Pakete und -Belege wurden nicht verändert.

Gegenüber 1.1.47 ändern sich keine Spielinhalte: Waffen, Figuren, Gegner,
Arenen, Audio und Content bleiben unverändert. Der Kandidat nimmt die Release-
und QR-Nachträge seit dem 1.1.47-Tag auf.

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.48` /
  `Tag=v1.1.48` samt kurzem Release-Notiz-Text;
  `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.48` /
  `StoreVersion=65` (vorher 64); Eintrag `1.1.48` in `WS2WhatsNew.cpp`, der
  Eintrag `1.1.47` bleibt erhalten.
- **Draft-first-Veröffentlichung:** `.github/workflows/windows-release.yml`
  veröffentlicht über `Tools/release_all.py` statt direkt per GitHub-Action.
  Alle Assets landen zuerst in einem Draft. Vor jedem `--latest` prüft
  `publish_release()` Pflicht-Assets, Größe, SHA-256, Prüfsummendateien,
  QR-Alias und APK-v2-Signatur und kontrolliert danach die öffentliche Sicht
  sowie `releases/latest`. Fehler lassen das Release Draft; öffentliche
  Releases werden nur geprüft und nie verändert. Der Checkout nutzt
  `persist-credentials: false`, der Workflow-Token ist nur im Publish-Schritt
  gesetzt.
- **Preflight:** `Tools/check_release_workflow.py` scannt alle verfolgten
  Skripte auf direkte Release-Schreibbefehle (nur `release_all.py` darf
  veröffentlichen), dry-runt zwölf Fehler-/Erfolgsszenarien des
  Draft→Prüfung→Publish-Pfads und prüft Workflow, Kommandos, Doku-Blöcke und
  das Android-Paket. `Tools/test_release_flow.py` deckt Draft-Prüfung,
  Asset-Download, APK-Signatur, Latest-Prüfung und öffentliche
  Unveränderlichkeit mit 27 `ReleaseAllTests` ab.
- **UE-5.9-Tag-Workflow:** Der Workflow läuft auf dem selbstgehosteten Runner
  `unreal-5.9`, sucht UE 5.9 in `UE_ROOT`, `ProgramFiles` und
  `D:\Epic-Unreal\UE_5.9` und prüft `Engine/Build/Build.version` auf 5.9.
  `Tools/release_build.py` nutzt ohne `UE_ROOT` den Standardpfad `UE_5.9`.
  Der Preflight erzwingt Label, Locator und Versionsprüfung und lehnt
  `unreal-5.8`/`UE_5.8` im Workflow ab.
- **QR-Download:** Der QR-Code zeigt auf den stabilen APK-Alias
  `WiesbadenSurvivors2-Android-arm64.apk`; `Tools/test_android_download_qr.py`
  dekodiert die QR-Matrix aus dem Quellstand und prüft Share-Link und
  Alias-URL. Der Live-Download-Nachweis der 1.1.47-APK ist in
  `Docs/Release/v1.1.47/evidence/INDEX.md` dokumentiert.
- **Dokumentation:** Diese Datei, `Docs/Release/v1.1.48/NOTIZEN.md`,
  `Docs/Release/v1.1.48/evidence/INDEX.md`, `README.md`, `AGENTS.md`,
  `Docs/LAN_VALIDATION_RUNBOOK.md` und `HANDOFF.md` enthalten die echten
  1.1.48-Paketwerte und den Stand „lokal gebaut, nicht veröffentlicht“.
  `Tools/test_release_147_ux.py` prüft den aktuellen Versions-Bump und den
  erhaltenen 1.1.47-Eintrag.
- **Android-Gate im Preflight:** `Tools/check_release_workflow.py` führt jetzt
  `check_android_release.py --version 1.1.48` vollständig aus, weil
  `Dist/Android-1.1.48` und die versionierte 1.1.48-APK existieren.

## Dateien und Prüfsummen

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.48.zip` | 479.371.638 | `EE798F5F500CC96346FF03C00FA926189B4E4B82CE86FB9DDCAA6DB757BF65C7` |
| `WiesbadenSurvivors2-1.1.48-debug-symbols.zip` | 75.565.049 | `C3CAEF404A1144B6AEB9F5319B2077F5B86D0A3BD99DBB3C0465DF40C8CE7EA3` |
| `WiesbadenSurvivors2-1.1.48-engine-extras.zip` | 21.828.121 | `913265806B9EFDBC6AA902D7E946F50972FDA22AA95F6D173F245126DFBC5F85` |
| `WiesbadenSurvivors2-1.1.48.sha256` | 319 | `1B384DA1C617FA6AD5DF894EBD388EB946A76051CC6A755C3B9602D58D50C744` |
| `WiesbadenSurvivors2-1.1.48-Windows-x64.zip` (Alias) | 479.371.638 | `EE798F5F500CC96346FF03C00FA926189B4E4B82CE86FB9DDCAA6DB757BF65C7` |
| `WiesbadenSurvivors2-1.1.48-Windows-x64.sha256` | 109 | `5D7F3628EC8A88A09FC7C64F5D6B49FF956BAFEB347857118071542A85E521E3` |
| `WiesbadenSurvivors2-1.1.47-to-1.1.48-Windows-x64-delta.zip` | 100.450.487 | `F512734947AAEA53283EAA912D89540BA0E0FCE2C45ABB21E2C43A3B5FBD4786` |
| `WiesbadenSurvivors2-1.1.48-Android-arm64.apk` | 323.179.191 | `081EFF767CFD8BC72B5DAF3546153DEBC3F0D3EAAC82293C8CC99E90F73C960E` |
| `WiesbadenSurvivors2-1.1.48-Android-arm64.sha256` | 111 | `BDCD9B2D1C98E58173C1310DFD02364F997BEFAFA1FA6930F53CA2AEF407159F0` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.179.191 | `081EFF767CFD8BC72B5DAF3546153DEBC3F0D3EAAC82293C8CC99E90F73C960E` |
| `SHA256SUMS.txt` | 220 | `875E3720BC821D23FEE05885FB32CCA2C8D402320A189D685A5DB20BC74B3CF4` |

Die Android-APK hat Versionscode 65, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur.
Quelle ist `C:/WS2-Android-1.1.48/WiesbadenSurvivors2-Android-arm64.apk`,
gespiegelt nach `Dist/Android-1.1.48/` und
`Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk`; die Sidecars nennen
jeweils den passenden Dateinamen. Das Windows-Archiv enthält 24 Dateien
(581,8 MiB roh, 457,2 MiB ZIP); Debug-Symbole 3 Dateien (261,7 MiB roh,
72,1 MiB ZIP); Engine-Extras 6 Dateien (49,0 MiB roh, 20,8 MiB ZIP). Das
Delta enthält 6 geänderte und 0 entfernte Dateien (95,8 MiB). Das
Staged-Manifest listet 33 Dateien.

## Speicher und Voraussetzungen

Vor dem Build waren auf `D:` nur 8,46 GiB frei. 130 alte, vor 1.1.47 liegende
`Dist`-Dateien wurden erst nach Abgleich von Name, Größe und SHA-256 mit
öffentlichen GitHub-Releases gelöscht (16,915 GiB eindeutiger Inhalt,
einschließlich geprüfter Hardlink-Geschwister). 1.1.47, 1.1.48,
`SHA256SUMS.txt` und nicht öffentliche Altdateien blieben erhalten. Danach
meldete `D:` 25,378 GiB frei und
`check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9 --android`
`UE59_BUILD_ENV_OK`. Android-Ausgabe, ZIA/Zen-Zwischenspeicher und
Update-Simulation liefen auf `C:`.

## Prüfungen

- Lokaler Lauf: `python Tools/release_all.py --version 1.1.48 --ue-root
  D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.48 --sim-work
  C:/WS2-Update-Sim-1.1.48 --zen-cache C:/WS2-Android-Zen-1.1.48
  --stop-after-sim` → Exit 0, `PASS shipping`, `PASS editor`,
  `PASS buildcookrun`, `PASS archive`, `RELEASE_BUILD_OK steps=3
  attempts=3 waited=0s`; `PASS Android BuildCookRun` (30m 01s),
  `Android package verified`; `PASS delta
  WiesbadenSurvivors2-1.1.47-to-1.1.48-Windows-x64-delta.zip (6 changed,
  0 removed, 95.8 MiB)`; Update-Simulation 1.1.47 → 1.1.48 `PASS` (Download
  `WiesbadenSurvivors2-1.1.48-Windows-x64.zip`, 581.840.195 Bytes, SHA-256
  `9c54e31b82def73dccbbe986c593a12d1077334ed5b0b318cce1a5d422077923`,
  Installation von 30 Einträgen, Neustart ohne neue Download-Anfrage);
  `STOP after simulation; nothing uploaded`;
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.48 (not published)`.
- Windows-Paket: `python Tools/package_windows_release.py --version 1.1.48
  --verify` → Exit 0, `PASS staged manifest files=33`, ZIP/Debug/Extras/
  Sidecar `PASS`.
- Python: Gesamtsuite `Ran 310 tests in 25.999s`, `OK (skipped=2)`;
  `ReleaseAllTests` 27 Tests OK; 1.1.47-UX-/Versionsgate 4 Tests OK.
- Gerät: `check_android_arm64_device.py` →
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein physisches ARM64-Gerät und kein
  nutzbarer Emulator angeschlossen).
- Abschlussgates: Ergebnisse von `package_windows_release.py --version 1.1.48
  --check-docs`, `check_android_release.py --version 1.1.48`,
  `check_release_workflow.py` und `git diff --check` stehen im
  [Evidence-Index](Release/v1.1.48/evidence/INDEX.md).

## Runner und offene Schritte bis zur Veröffentlichung

Der selbstgehostete Runner `WS2-HP-UE59` ist seit 19. Dezember 2026
registriert und online (Version 2.339.1, Labels `self-hosted`, `Windows`,
`X64`, `unreal-5.9`, `gpu`, Verzeichnis `C:/WS2-Actions-Runner`). Er läuft
in der Benutzersitzung; nach einem Neustart muss
`C:/WS2-Actions-Runner/run.cmd` erneut gestartet werden. Ein GitHub-Tag-Lauf
auf dem Runner ist noch nicht erfolgt. Beleg:
[Runner-Log](Release/v1.1.48/evidence/traces/github_runner.log).

1. Die Änderungen auf dem geprüften Commit zusammenführen und Tag `v1.1.48`
   pushen; der Tag-Workflow baut und veröffentlicht über
   `Tools/release_all.py` (Draft-first). Bis dahin bleiben Tag und Upload
   ausdrücklich unangetastet.
2. Das veröffentlichte 1.1.48-Release mit `release_all.py --verify-only`
   prüfen, inklusive neun Assets und QR-Alias.
3. Die geräteabhängigen Punkte aus 1.1.47 bleiben offen: LAN mit zwei echten
   Geräten, Leistung/Thermik am Telefon, In-App-Update auf einem physischen
   Gerät, hörbare Audio- und Barrierefreiheitsabnahme sowie Sichtprüfung am
   Telefon.
