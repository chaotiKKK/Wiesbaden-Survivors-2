# Release 1.1.52 (Windows und Android)

Stand 20. Dezember 2026. 1.1.52 behebt die Boss-Balance-Lücke in Welle 5: Der
Bergbahn-Koloss startet Phase 1 mit `rally` statt `bulwark`, `blink` landet nur
noch auf sicheren Punkten mit Mindestabstand zum Spieler, und Boss-Salven
treffen denselben Spieler nur einmal pro 0,22 s. Die 20-Wellen-Kampagnenproofs
gewinnen wieder 2/2 (Bollwerk und Petra). Version 1.1.52, Android-Versionscode
69.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.52](Release/v1.1.52/NOTIZEN.md) und in
[Boss-Balance 20. Dezember 2026](Boss-Balance-20261220.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.52_local.log`).

## Änderungen

- **Bergbahn Phase 1:** `Content/Data/bosses.json` setzt für `bergbahn` Phase 1
  `rally` statt `bulwark` (Phasen `rally` / `mend` / `blink`). Die globalen
  `bulwark`-Werte bleiben unverändert.
- **Sichere Blink-Landungen:** `Source/WS2Core/Public/WS2BossAbilities.h` und
  `Source/WS2Gameplay/Private/WS2BossAttacks.cpp` prüfen bis zu zwölf
  Landekandidaten mit Mindestabstand `max(120, 0,75 × BlinkDistance)` und
  mindestens 4 Einheiten Bewegung; ohne sicheren Punkt wird der Sprung
  ausgelassen und nach `BlinkRetryDelay = 1,5 s` erneut versucht
  (`skipped=no_safe_landing` im Trace).
- **Trefferschutz für Boss-Salven:** `Source/WS2Gameplay/Public/WS2Crowd.h`,
  `Source/WS2Gameplay/Private/WS2Crowd.cpp` und
  `Source/WS2Gameplay/Private/WS2BossAttacks.cpp` markieren Boss-Mustersschüsse
  mit `FEnemyShot::bBossVolley`; `UpdateEnemyProjectiles` lässt davon pro
  Spieler nur einen Treffer je `BossVolleyHitGuard = 0,22 s` zu und setzt die
  Sperre in `ClearAll` zurück.
- **Tests:** `Source/WS2Gameplay/Private/WS2BossPhaseAbilitiesTest.cpp` prüft
  Kandidatenwinkel, Mindestdistanz, Eck-Blink und Salven-Schutz; die
  Automatisierung bleibt bei 177 Tests.
- **Keine weiteren Spieländerungen:** Fernkampf, Waffen, Roster, HUD, Klang,
  Haptik, Brandmauer, LAN-Koop und Android-Update entsprechen 1.1.51.

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.52` / `Tag=v1.1.52`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.52` / `StoreVersion=69` (vorher 68); Eintrag `1.1.52`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet standardmäßig
  1.1.52 (69); `Tools/test_release_147_ux.py`,
  `Tools/test_check_android_arm64_device.py` und
  `Docs/Android-ARM64-Abnahme.md` sind auf 1.1.52 (69) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.52`, Versionscode 69,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.52-Windows-x64.zip` | 479.461.742 | `92F5E9310787BF653221D5CB2AC2E04D8639E9836E57F58F6B756A394F3D736A` |
| `WiesbadenSurvivors2-1.1.52-Windows-x64.sha256` | 109 | `7E9BC820CE778BAB21ADFF8254F321AD7A981E248BA16E86D2DCF43CBFFF0758` |
| `WiesbadenSurvivors2-1.1.52-Android-arm64.apk` | 323.299.851 | `D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA` |
| `WiesbadenSurvivors2-1.1.52-Android-arm64.sha256` | 111 | `54D379D0E11D7482B3AB9785F4847253B82494E1E4F5715626C3E1EDB84C81F4` |
| `WiesbadenSurvivors2-1.1.52-debug-symbols.zip` | 76.164.868 | `E7C0D7C30EFBE23E78E30509853BE662BAC1CD3863AEB8CE9D83B84C2815E925` |
| `WiesbadenSurvivors2-1.1.52-engine-extras.zip` | 21.828.121 | `A317501882F02A948A62DFC351678C0329A535738D8383EA6D20BFAEBFEF27B0` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.299.851 | `D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA` |
| `WiesbadenSurvivors2-1.1.51-to-1.1.52-Windows-x64-delta.zip` | 100.540.813 | `BB9E1376EBFCB967567655DC2CF5CC3AD738D68221AA95ACF6A0AD550FE1FBF0` |
| `SHA256SUMS.txt` | 220 | `01F45D24DEF6B98E20F64D274E446B04ECC76E778A7EE929C7DD07E6FDF16AEE` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.52
  apk_bytes=323299851 budget_bytes=350000000 headroom_bytes=26700149`; Delta
  1.1.51 → 1.1.52 `PASS` (6 geändert, 0 entfernt, 100.540.813 Bytes,
  95,9 MiB).
- **Update-Simulation:** 1.1.51 → 1.1.52 `PASS` (Download 582.542.536 Bytes,
  30 Einträge, Neustart ohne neue Anfrage); `RELEASE_ALL_LOCAL_OK  local steps
  passed for v1.1.52 (not published)`, Exit 0, Log
  `Build/release_all_1.1.52_local.log`.
- **Automation:** `Automation RunTests WS2`: **177/177 Success**, 0
  Fehlschläge, Exit 0 (`Build/boss-balance-20261220/automation_full.log`).
- **Kampagnenproofs:** 20 Wellen **2/2 Victory** (Bollwerk/ranged Seed 81201:
  3979 Kills, Level 24, 399,12 HP, 1082,683 s; Petra/melee Seed 2026: 3438
  Kills, Level 21, 277,38 HP, 1079,000 s; `Build/boss-balance-20261220/`).
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** Workflow-Module 275 Tests OK (1 übersprungen,
  `Build/python_workflow_1.1.52.log`); `Tools.test_release_147_ux` und
  `Tools.test_check_android_arm64_device` 26 Tests OK;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `check_android_release.py --version 1.1.52` `ANDROID_ARTIFACT_OK 1.1.52
  arm64-v8a 323299851
  D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA`
  (`Build/android_release_check_1.1.52.log`).

## Veröffentlichung

1.1.52 ist seit dem 20. Dezember 2026, 07:49:54 MEZ
(`published_at=2026-12-20T06:49:54Z`), als öffentliches `latest` mit neun Assets
unter https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.52
veröffentlicht. Tag `v1.1.52` zeigt auf Commit
`2359504b79bcc78c2eba8d778423951976a55ded`. Die Veröffentlichung lief lokal
über `python Tools/release_all.py --version 1.1.52 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.52 --skip-build --skip-package --skip-sim`
(Draft anlegen, alle Assets hochladen, Größe, SHA-256, Prüfsummen, QR-Alias,
APK-v2-Signatur und `releases/latest` prüfen, erst dann `--latest` setzen);
Log `Build/release_all_1.1.52_publish.log` endet mit
`RELEASE_ALL_OK  v1.1.52 verified and public (9 assets)`. Die unabhängige
Nachprüfung `python Tools/release_all.py --version 1.1.52 --verify-only
--android-out C:/WS2-Android-1.1.52` meldete `RELEASE_ALL_OK  verified
published release v1.1.52` (`Build/release_all_1.1.52_verify.log`). Der
Tag-Workflow-Lauf `50591536741` wartete auf den offline gegangenen Runner
`WS2-HP-UE59` und wurde abgebrochen; gebaut und veröffentlicht wurde deshalb
lokal. `Python-Tests` auf `2359504` ist grün (Lauf `50591533887`).
