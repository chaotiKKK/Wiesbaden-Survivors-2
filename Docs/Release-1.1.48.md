# Release 1.1.48 (Windows und Android)

Stand 19. Dezember 2026. 1.1.48 ist **veröffentlicht**: Tag `v1.1.48` zeigt
auf Commit `574cae2ac7c41151a5fb6ea1ec59f12a5d09c159`, der GitHub-Tag-Lauf
`50479498219` war erfolgreich, und das
[GitHub-Release v1.1.48](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.48)
ist seit 19. Dezember 2026, 12:35:34 MEZ (`published_at=2026-12-19T11:35:34Z`),
öffentlich und `releases/latest`. Es enthält neun Assets. `Dist` und die
`DIST_ARTIFACTS`-Blöcke in `README.md`, `AGENTS.md` und
`Docs/LAN_VALIDATION_RUNBOOK.md` beschreiben die auf dem Runner gebauten und
veröffentlichten 1.1.48-Pakete; die früheren Werte des lokalen Kandidatenlaufs
weichen leicht ab (siehe [Veröffentlichte Assets](#veröffentlichte-assets) und
[Pakete in `Dist`](#pakete-in-dist)). Die 1.1.47-Pakete und -Belege wurden nicht
verändert.

Gegenüber 1.1.47 ändern sich keine Spielinhalte: Waffen, Figuren, Gegner,
Arenen, Audio und Content bleiben unverändert. 1.1.48 nimmt die Release- und
QR-Nachträge seit dem 1.1.47-Tag auf.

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
  1.1.48-Paketwerte sowie den Veröffentlichungsstand mit Tag, Lauf und
  Release-Assets.
  `Tools/test_release_147_ux.py` prüft den aktuellen Versions-Bump und den
  erhaltenen 1.1.47-Eintrag.
- **Android-Gate im Preflight:** `Tools/check_release_workflow.py` führt jetzt
  `check_android_release.py --version 1.1.48` vollständig aus, weil
  `Dist/Android-1.1.48` und die versionierte 1.1.48-APK existieren.

## Veröffentlichte Assets

Der GitHub-Tag-Lauf `50479498219` hat 1.1.48 auf dem Runner `WS2-HP-UE59`
gebaut, in einem Draft geprüft und anschließend veröffentlicht. Alle neun
Assets sind `state=uploaded`; die API-Antworten, der gefilterte Lauf-Log und
die Prüfung der öffentlichen Prüfsummendateien stehen im
[Evidence-Index](Release/v1.1.48/evidence/INDEX.md).

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.48-Windows-x64.zip` | 479.373.294 | `0705357DB5919A97198B0DE5F7210558AF60CA86C50468CFBE2DF8C5B22E613F` |
| `WiesbadenSurvivors2-1.1.48-Windows-x64.sha256` | 109 | `F669F6F9180E69C83FDFBE2B0A37D845E007E4250F99BBA4BD35AB5C113D6D6A` |
| `WiesbadenSurvivors2-1.1.48-Android-arm64.apk` | 323.181.171 | `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6` |
| `WiesbadenSurvivors2-1.1.48-Android-arm64.sha256` | 111 | `40C9E828581435E6D6556A97175D794BFD9033FA8CB51BC872A5B079A1D61F1F` |
| `WiesbadenSurvivors2-1.1.48-debug-symbols.zip` | 75.613.122 | `332C51DA011265E09A18133DD2E65667E62F6CB40DB0DD977EC7625F3F029DE9` |
| `WiesbadenSurvivors2-1.1.48-engine-extras.zip` | 21.828.121 | `913265806B9EFDBC6AA902D7E946F50972FDA22AA95F6D173F245126DFBC5F85` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.181.171 | `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6` |
| `WiesbadenSurvivors2-1.1.47-to-1.1.48-Windows-x64-delta.zip` | 474.901.106 | `181C92AF240D1785C13C5B6FC3892177605CD7B2013DBD35D518047333A86532` |
| `SHA256SUMS.txt` | 220 | `2398059F9544B036A1654EA157791C901342863C020E0B84F3C5FF8D174AEE4E` |

Der Workflow-Lauf meldete `PASS  config ProjectVersion=1.1.48 StoreVersion=65`,
`PASS  APK signature ... (v2, package=de.wiesbadensurvivors.ws2, version=1.1.48, arm64)`,
`PASS  release is public: v1.1.48`, `PASS  releases/latest = v1.1.48` und
`RELEASE_ALL_OK  v1.1.48 verified and public (9 assets)`. Der neu gebaute
Windows-Delta enthält im Runner-Lauf 8 geänderte und 0 entfernte Dateien
(452,9 MiB); die öffentliche Prüfsummendatei und die Sidecars stimmen mit den
GitHub-API-Digests überein. Die Android-APK hat Versionscode 65, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur.

## Pakete in `Dist`

Nach der Veröffentlichung wurde `Dist` auf die veröffentlichten Workflow-Pakete
aktualisiert: Windows-ZIP, Debug-Symbole, Engine-Extras, Outer-Sidecar,
Android-APK samt QR-Alias und Sidecars, Delta sowie `SHA256SUMS.txt`. Die
`DIST_ARTIFACTS`-Blöcke in `README.md`, `AGENTS.md` und
`Docs/LAN_VALIDATION_RUNBOOK.md` passen zu diesen Dateien; die früheren Werte
des lokalen Kandidatenlaufs stehen unverändert in den Build-Logs unter
`Docs/Release/v1.1.48/evidence/traces/`.

`package_windows_release.py --version 1.1.48 --verify` meldet
`PASS staged manifest files=33`, ZIP 24 Dateien (581,8 MiB roh, 457,2 MiB ZIP),
Debug-Symbole 3 Dateien (261,8 MiB roh, 72,1 MiB ZIP), Engine-Extras 6 Dateien
(49,0 MiB roh, 20,8 MiB ZIP) und `PASS WiesbadenSurvivors2-1.1.48.sha256`.
Die Android-APK hat Versionscode 65, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur; der
QR-Alias ist bytegleich. Der Runner-Delta enthält 8 geänderte und 0 entfernte
Dateien (452,9 MiB).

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
  Sidecar `PASS` (Werte siehe `Dist` oben).
- Veröffentlichte Release-Prüfung: `python Tools/release_all.py --version 1.1.48
  --android-out C:/WS2-Android-1.1.48 --verify-only` → Exit 0,
  `RELEASE_ALL_OK  verified published release v1.1.48` (neun Assets).
- Python: Gesamtsuite `Ran 318 tests in 48.595s`, `OK (skipped=2)`;
  Release-Flow-Suite `Ran 86 tests in 9.384s`, OK, davon `ReleaseAllTests`
  29 Tests OK; 1.1.47-UX-/Versionsgate 4 Tests OK.
- Gerät: `adb -s f030379a install -r
  Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` → `Success` (Exit 0,
  14 s). Direkt danach war das Telefon nicht mehr per USB/ADB verbunden
  (`adb devices -l` leer, PnP `Present=False`, `adb connect` abgelehnt);
  Versionsabfrage nach der Installation, App-Start und Testplan auf dem Gerät
  stehen deshalb aus. Der vor der Installation dokumentierte
  `ANDROID_ARM64_ACCEPTANCE_OK`-Lauf stammte vom früheren read-only
  Skriptstand und belegte nur Gerät und APK-Datei. Das Skript wurde geschärft:
  Es prüft jetzt zusätzlich lokale APK-Identität, installierte
  Version/Code/ABI, installierten APK-SHA256, realen Kaltstart,
  15-Sekunden-Vordergrundfenster und Crash-/ANR-Freiheit; ohne diese Nachweise
  oder ohne Gerät endet es mit Exit 1 und differenziertem Urteil. 22
  Vertragstests in `Tools/test_check_android_arm64_device.py` sind grün. Der
  reale Lauf ohne Gerät am 19. Dezember 2026, 13:45 MEZ endete mit
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1, APK-Identität PASS). Belege und
  exakte Befehle:
  [Android-Geräteprüfung 1.1.48](evidence/android-device-20261219/INDEX.md).
- Abschlussgates: `package_windows_release.py --version 1.1.48 --check-docs` →
  `DOC_ARTIFACTS_OK`, `check_android_release.py --version 1.1.48` →
  `ANDROID_ARTIFACT_OK`, `check_release_workflow.py` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK`, `git diff --check` → Exit 0; Ergebnisse und
  Logs stehen im [Evidence-Index](Release/v1.1.48/evidence/INDEX.md).

## Android-ARM64-Geräteprüfung 1.1.48

Die 1.1.48-APK wurde auf dem Poco `f030379a` (Modell `24117RK2CG`, Android
17/API 37, `arm64-v8a`) per `adb -s f030379a install -r
Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` installiert; die Ausgabe
war `Performing Streamed Install` / `Success` (Exit 0, 14 s). Der frühere
read-only `check_android_arm64_device.py`-Lauf vor der Installation meldete
zwar `ANDROID_ARM64_ACCEPTANCE_OK` (`PASS f030379a: hardware-arm64`, `PASS apk:
... 1.1.48 (65) ... sha256=861A…8CE6`), belegte aber nur Gerät und APK-Datei
und nicht Installation oder Start. Dieses Nachweis-Defizit ist behoben.

Der aktuelle `Tools/check_android_arm64_device.py` ist der vollständige
Abnahmecheck und meldet `ANDROID_ARM64_ACCEPTANCE_OK` (Exit 0) nur noch bei:
physischem, nicht übersetztem ARM64-Gerät; passender lokaler APK und
installierter `versionName=1.1.48`/`versionCode=65`/`primaryCpuAbi=arm64-v8a`;
passendem installiertem APK-SHA256; erfolgreichem `am force-stop` + `am start
-W` (`Status: ok`) und stabilem Vordergrundfenster (15 s) ohne
`FATAL EXCEPTION`/ANR. Ohne Gerät, mit falscher Version, falschem Hash,
Startfehler, Vordergrundverlust oder Crash endet er mit Exit 1 und einem
differenzierten `ANDROID_ARM64_ACCEPTANCE_*`-Urteil. `Tools/check_poco_qa.py`
bleibt ausdrücklich ein QA-Paar-/Paket-Erhalt-Teilziel ohne Start- und
Vordergrundprüfung. 22 Vertragstests in
`Tools/test_check_android_arm64_device.py` decken PASS- und Fehlerpfade ab.

Unmittelbar nach der Installation war `f030379a` nicht mehr am USB-Bus:
`adb devices -l` war leer, Windows-PnP führte das Gerät nur noch als
`Present=False`, `adb connect 192.168.1.157:5555` wurde abgelehnt und ein
erneuter Check meldete `ANDROID_ARM64_ACCEPTANCE_BLOCKED`. Erneute
Anschlussversuche um 13:33, 13:43 und 13:45 MEZ blieben ohne Gerät (Telefon
per Ping erreichbar; PnP ohne VID_2717/VID_18D1). Der reale Lauf des
geschärften Skripts ohne Gerät am 19. Dezember 2026, 13:45 MEZ endete mit
`ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1; nur die lokale APK-Identität war
PASS). Somit ist `versionName=1.1.48` auf dem Gerät derzeit nicht per adb
belegt; App-Start, Hash-Nachweis am Gerät, Touch-/Solo-Prüfung,
10-Minuten-Lauf, LAN und Sichtprüfung stehen aus. Belege:
[Android-Geräteprüfung 1.1.48](evidence/android-device-20261219/INDEX.md).

Nach erneutem USB-Verbinden und Entsperren die Befehle aus
[HANDOFF.md](../HANDOFF.md#android-arm64-geräteprüfung-1148-19-dezember-2026)
ausführen (Versionsabfrage, geschärfter Abnahmecheck mit APK/Hash/Start/
Vordergrund/Crash-Fenster, Screenshot, manuelle Sichtprüfung). Es bleiben keine
Host-Skriptfehler offen; nur der physische Geräteanschluss und die manuelle
Sichtprüfung stehen aus.

## Runner und Veröffentlichung

Der selbstgehostete Runner `WS2-HP-UE59` ist seit 19. Dezember 2026
registriert und online (Version 2.339.1, Labels `self-hosted`, `Windows`,
`X64`, `unreal-5.9`, `gpu`, Verzeichnis `C:/WS2-Actions-Runner`). Er läuft
in der Benutzersitzung; nach einem Neustart muss
`C:/WS2-Actions-Runner/run.cmd` erneut gestartet werden. Beleg:
[Runner-Log](Release/v1.1.48/evidence/traces/github_runner.log).

Der erste Tag-Lauf brach an einer Python-Syntaxwarnung in
`Tools/unreal_step.py` ab, der zweite an der Token-Prüfung in
`Tools/release_all.py` (GitHub-Actions-Installationstokens werden jetzt
erkannt). Beide Ursachen sind in den Commits `a7a6f0e` und `574cae2` behoben;
Tag `v1.1.48` zeigt auf `574cae2`. Der dritte Lauf
[`50479498219`](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50479498219)
war nach 50m26s erfolgreich: Build, Android-Paket, Draft, Verifikation,
Veröffentlichung und Upload der Artefakte sind grün. Der Workflow hat den
Draft vor der Freigabe vollständig geprüft und nach der Veröffentlichung
`release is public` sowie `releases/latest` bestätigt.

Offen und geräteabhängig bleiben die Punkte aus 1.1.47:

- LAN mit zwei echten Geräten (Windows-Host und Android-Gast im selben WLAN,
  zwei Wellen, Lobby/Kick/Reconnect und Spawn-Synchronität mit Logs auf beiden
  Geräten).
- Leistung, Bildrate und Wärme auf dem Telefon (Messreihe über drei Wellen mit
  `gfxinfo`/Frametimes und Temperatur; Auto-Qualität und Startstufe bleiben
  ohne Geräteprüfung unbestätigt).
- In-App-Update auf einem physischen Android-Gerät (Update-Suche, Download,
  Fortschritt, Wiederaufnahme und Neustart über den Update-Banner sind auf
  Desktop und in der Simulation belegt, nicht auf dem Telefon durchgespielt).
- Hörbare Audio- und Barrierefreiheitsabnahme mit echtem Finger /
  Farbsehschwäche (Lautstärke- und Balanceprüfung auf Telefonlautsprecher,
  Laptop und Kopfhörer sowie Linkshänder-/140-%-HUD-Lauf und
  Kontrast-/Blitzprüfung im Gefecht).
- Geräte- und Sichtprüfung am Telefon: Die 1.1.48-APK wurde auf dem Poco
  `f030379a` per `adb install -r` installiert (`Success`, Exit 0, 14 s);
  danach wurde das Telefon vom USB getrennt. Der geschärfte
  `check_android_arm64_device.py` verlangt für PASS jetzt Version 1.1.48/65,
  APK-Hash, realen Start, stabilen Vordergrund und kein Crash/ANR und meldet
  ohne Gerät korrekt `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1; 22
  Vertragstests grün). Versionsabfrage nach der Installation, App-Start,
  Hash-Nachweis und der Testplan auf dem Gerät stehen noch aus; die exakten
  Befehle und die manuellen Sichtprüfungsschritte stehen in
  [Docs/evidence/android-device-20261219/INDEX.md](evidence/android-device-20261219/INDEX.md)
  und in [HANDOFF.md](../HANDOFF.md).
