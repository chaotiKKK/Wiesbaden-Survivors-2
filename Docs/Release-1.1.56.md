# Release 1.1.56 (Windows und Android)

Stand 23. Dezember 2026. 1.1.56 ist ein Layout-Release für Touch-Geräte:
Wellenanzeige und Gegneranzeige stehen gemeinsam oben rechts, die
Aktionsbuttons und der Menü-Knopf liegen unten rechts. Der Mittelbereich bleibt
frei. Desktop-HUD, Balance und Spielinhalte bleiben gegenüber 1.1.55
unverändert. Version 1.1.56, Android-Versionscode 73.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.56](Release/v1.1.56/NOTIZEN.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.56_local.log`).

## Änderungen

- **Mobiles HUD rechts oben:** In `WS2Hud.cpp` ist der obere HUD-Stapel für
  Touch-Geräte rechtsbündig und endet links neben der Gegner-/Statistik-Karte.
  Wellenkarte, Vorschau, Kopfgeld, Elite-/Boss-Leiste, Warnungen und Callouts
  nutzen rechtsbündige Slots. Die reservierte Höhe unter dem Stapel hält den
  Menü-Knopf und die Aktionsbuttons frei; im Low-Vision-Modus bleibt die
  Gegnerkarte wie bisher ausgeblendet.
- **Touch-Steuerung unten rechts:** In `WS2TouchControls.cpp` liegt der
  Aktionsblock Y/L/X/B/R/A unten rechts, mit `BottomEdgeInset=30` für die
  Beschriftungen. Beim Einhand-Rechts-Profil liegt der ganze Block unten
  rechts. Steuerkreuz links, Linkshänder- und Einhand-Links-Profile bleiben im
  oberen Band über dem virtuellen Stick.
- **Menü-Knopf:** `WS2PlayerController.cpp` platziert den Menü-Knopf über dem
  Aktionsblock unten rechts statt oben rechts.
- **Layout-Prüfung:** `WS2HudLayout.cpp`/`.h` prüfen die rechte HUD-Gruppe und
  ihre Abstände zur Heldkarte mit den neuen Konstanten.
- **Balance und Daten:** `Content/Data` und alle Spielregeln sind unverändert.

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.56` /
  `Tag=v1.1.56`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.56` / `StoreVersion=73` (vorher 72); Eintrag `1.1.56`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet
  standardmäßig 1.1.56 (73); `Tools/test_release_147_ux.py`,
  `Tools/test_check_android_arm64_device.py` und `Docs/Android-ARM64-Abnahme.md`
  sind auf 1.1.56 (73) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.56`, Versionscode 73,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.56-Windows-x64.zip` | 419.729.605 | `DF699CD0CD8F4AF75C1EC708FB5C134EC639094EC90F2FC96A16C4B3B0F01A49` |
| `WiesbadenSurvivors2-1.1.56-Windows-x64.sha256` | 109 | `78D02C262AF3D56C8458A108143CFF42FDF167E5E0FB189C49DF8CB7FC39283F` |
| `WiesbadenSurvivors2-1.1.56-Android-arm64.apk` | 262.244.835 | `2C72F467F313DED0CE063DFDFADA0134F97DB9D3991346AE22416F85B672B27A` |
| `WiesbadenSurvivors2-1.1.56-Android-arm64.sha256` | 111 | `1BDCFBDDA612C4E684872B8701D097E3DE3F062ADD21747C3662C3326D245914` |
| `WiesbadenSurvivors2-1.1.56-debug-symbols.zip` | 76.860.295 | `370714865838C2E202766760D8681F1B40505C82A810870B4D4FE2D30CF6FC4B` |
| `WiesbadenSurvivors2-1.1.56-engine-extras.zip` | 21.828.121 | `B3659B18EB70DD9716FCAAD751538342F8426E8DB295CBB744A8541A7DD40003` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 262.244.835 | `2C72F467F313DED0CE063DFDFADA0134F97DB9D3991346AE22416F85B672B27A` |
| `WiesbadenSurvivors2-1.1.55-to-1.1.56-Windows-x64-delta.zip` | 100.709.056 | `3EAA5722D2E5994D378096B6A679437C385CE2C7EDE3FD65965C0C1C57DBF415` |
| `SHA256SUMS.txt` | 220 | `21863A59DB4A0D5849E7CB6349E9616F0427D69D209D531C955EBF82A0B46DB6` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK  steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.56 apk_bytes=262244835
  budget_bytes=285000000 headroom_bytes=22755165`; Delta 1.1.55 → 1.1.56
  `PASS` (6 geändert, 0 entfernt, 100.709.056 Bytes, 96,0 MiB);
  Update-Simulation 1.1.55 → 1.1.56 `PASS` (Download 523.519.731 Bytes,
  30 Einträge, Neustart ohne neue Anfrage);
  `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.56 (not published)`,
  Exit 0, Log `Build/release_all_1.1.56_local.log`.
- **Automation:** `Automation RunTests WS2`: **208/208 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_1.1.56.log`), inklusive
  `WS2.UI.Layout.Viewports`, `WS2.UI.Layout.MobileStates` und
  `WS2.Input.Touch` 8/8.
- **Python und Android:** 434 Python-Testläufe aus 23 Modulen OK
  (2 übersprungen), `Build/python_release_1.1.56.log`;
  `package_windows_release.py --version 1.1.56 --verify` `PASS staged manifest
  files=33`; `check_android_release.py --version 1.1.56`
  `ANDROID_ARTIFACT_OK 1.1.56 arm64-v8a 262244835
  2C72F467F313DED0CE063DFDFADA0134F97DB9D3991346AE22416F85B672B27A`
  (`Build/android_release_check_1.1.56.log`).
- **Sichtprüfung:** WARP-Screenshots bei 1600×720 mit 100 % sowie mit 135 %
  Schrift und HUD 80 % zeigen die rechte HUD-Gruppe, die vollständigen
  Aktionsbuttons mit Beschriftungen unten rechts und den Menü-Knopf darüber;
  Heldkarte und Wellen-/Gegneranzeige überlappen nicht.
- **Statische Prüfung:** `Tools/check_touch_controls.py` und
  `git diff --check` ohne Befund.

## Veröffentlichung

1.1.56 wurde über den lokalen Draft-first-Pfad von `Tools/release_all.py` auf
GitHub veröffentlicht: am 23. Dezember 2026 um 05:38:50 CET
(`published_at=2026-12-23T04:38:50Z`) als öffentliches Release `latest` mit
neun Assets. Tag `v1.1.56` zeigt auf den Release-Commit
`2c1de26a381016daf8ad4f86139b937edb23038e`. Der Publish-Lauf
(`Build/release_all_1.1.56_publish.log`) prüfte alle neun Assets, die
APK-v2-Signatur, den anonymen QR-Download, `SHA256SUMS.txt` und
`releases/latest = v1.1.56` und endete mit Exit 0 und
`RELEASE_ALL_OK  v1.1.56 verified and public (9 assets)`. URL:
<https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.56>.

## Offene Punkte

- **Manuelle Spielprüfung:** Kein Mensch hat eine vollständige Runde mit 1.1.56
  gespielt.
- **Gerätegebunden:** Die 1.1.56-APK (Versionscode 73) wurde noch nicht auf dem
  Poco F7 Pro installiert und bedient; die Sichtprüfung lief auf dem PC mit
  WARP.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; Bau und
  Veröffentlichung laufen lokal über denselben Draft-first-Pfad.
