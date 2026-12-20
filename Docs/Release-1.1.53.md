# Release 1.1.53 (Windows und Android)

Stand 20. Dezember 2026. 1.1.53 schließt die Punkte aus dem Audit von 1.1.52:
Der Blink-Skip-Pfad (kein sicherer Landepunkt) ist durch eine
Automation-Assertion abgedeckt, das 0,22-s-Trefferfenster des
Boss-Salvenschutzes läuft auf einer eigenen Projektuhr (`BossVolleyClock`) und
ist durch einen Test belegt, der die Zeit fortschreiten lässt; dazu kommen ein
Kontrolltest für zwei gewöhnliche Schüsse im selben Frame und die
Koop-Reihenfolge (ein geschützter Spieler verbraucht den Schuss nicht vor der
Prüfung eines ungeschützten Partners). Die Balance bleibt gegenüber 1.1.52
unverändert; die 20-Wellen-Proofs gewinnen erneut 2/2 (Bollwerk und Petra).
Version 1.1.53, Android-Versionscode 70.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.53](Release/v1.1.53/NOTIZEN.md) und in
[Boss-Balance 20. Dezember 2026](Boss-Balance-20261220.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Logs
`Build/release_all_1.1.53_local.log` für Build, Paket und ersten
Simulationslauf sowie `Build/release_all_1.1.53_local_finish.log` für Delta und
Update-Simulation im Nachlauf).

## Änderungen

- **Salvenfenster auf der Projektuhr:** `Source/WS2Gameplay/Public/WS2Crowd.h`
  und `Source/WS2Gameplay/Private/WS2Crowd.cpp` führen `BossVolleyClock` ein,
  die `UpdateEnemyProjectiles(Dt)` um `max(0, Dt)` voranschreitet und `ClearAll`
  auf 0 zurücksetzt. Der Salven-Schutz vergleicht gegen diese Uhr statt gegen
  `GetWorld()->GetTimeSeconds()`; das Fenster pausiert mit dem Spiel.
- **Koop-Reihenfolge (Commit `95f6927`, jetzt Teil des Releases):** Bei einem
  Boss-Salvenschuss wird ein noch geschützter Spieler übersprungen, damit ein
  ungeschützter Partner im selben Frame getroffen werden kann; wurde niemand
  getroffen, wird der Schuss wie bisher verbraucht (Einzelspieler unverändert).
  `RemovePlayer`/`PrunePlayers` entfernen `BossVolleyNextHitAt`-Einträge
  ausgeschiedener Spieler.
- **Blink-Kandidaten:** `Source/WS2Core/Public/WS2BossAbilities.h`:
  `BlinkCandidateDegrees` nutzt die Tabelle `BlinkCandidateTable[12]` statt
  eines Switch mit stillem Default; Indizes außerhalb des Bereichs liefern
  weiter 0, 180° und 0° sind seitenunabhängig.
- **Trace-Test-Hook:** `Source/WS2Gameplay/Public/WS2PackageTrace.h`:
  `GCaptureLines` kopiert jede Trace-Zeile zusätzlich in eine Liste, bevor die
  Datei geschrieben wird; ohne gesetzten Hook ändert sich nichts.
- **Tests:** `Source/WS2Gameplay/Private/WS2BossPhaseAbilitiesTest.cpp`
  (`WS2.Combat.Boss.PhaseAbilities`) prüft zusätzlich:
  - Blink ohne sicheren Landepunkt in einer temporären 320 × 320 großen Arena:
    Position unverändert, `BossAbilityTimer == BlinkRetryDelay` (1,5 s), kein
    neuer Cast, `ability=blink` und `skipped=no_safe_landing` im aufgezeichneten
    Trace; danach wird die Arena wiederhergestellt.
  - 0,22-s-Fenster mit fortschreitender Projektuhr: drei Salvenschüsse im selben
    Frame ergeben einen Treffer (15 Schaden); ein weiterer Schuss bei +0,10 s
    nach dem Treffer wird blockiert und verbraucht; nach
    `UpdateEnemyProjectiles(0,15)` (Uhr +0,25 s nach dem Treffer) trifft der
    nächste Salvenschuss wieder (15 Schaden). Kein Schreiben in privaten
    Zustand.
  - Kontrolltest: zwei gewöhnliche Schüsse im selben Frame treffen beide
    (30 Schaden).
  - Koop-Reihenfolge: zwei überlappende Spieler, zwei Salvenschüsse im selben
    Frame; Spieler A wird einmal getroffen, der zweite Schuss überspringt A und
    trifft Partner B (beide −15, Projektile leer).
  - Konstanten: `BossVolleyHitGuard == 0,22`, Kandidatenindex 11 = 0°,
    Index außerhalb des Bereichs = 0.
  Die Zahl der Automatisierungstests bleibt 177 (Assertions in bestehendem
  Test).
- **Dokumentation:** `Docs/Boss-Balance-20261220.md` zitiert keine
  `check_cpp_balance.log`-Datei mehr, nennt stattdessen das Kommandoergebnis
  `balanced`, Exit 0, beschreibt die neuen Nachweise und formuliert
  „durchlaufen ihre Phasen wie zuvor“ statt „gewinnen und verlieren ihre Phasen
  wie zuvor“.
- **Keine weiteren Spieländerungen:** Balance, Waffen, Roster, HUD, Klang,
  Haptik, Brandmauer, LAN-Koop und Android-Update entsprechen 1.1.52. Die
  20-Wellen-Proofs liefern identische Werte wie 1.1.52.

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.53` / `Tag=v1.1.53`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.53` / `StoreVersion=70` (vorher 69); Eintrag `1.1.53`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet standardmäßig
  1.1.53 (70); `Tools/test_release_147_ux.py`,
  `Tools/test_check_android_arm64_device.py` und
  `Docs/Android-ARM64-Abnahme.md` sind auf 1.1.53 (70) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.53`, Versionscode 70,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.53-Windows-x64.zip` | 479.461.760 | `5DA4DCBBB1B127810D10CB5D77BA6899380496AE39F3AC385D39E3EE05113EFB` |
| `WiesbadenSurvivors2-1.1.53-Windows-x64.sha256` | 109 | `296194D91C1D9C7453DD63C776FA61720F59EB31F7AC84F88B0E0C2F15A50F8B` |
| `WiesbadenSurvivors2-1.1.53-Android-arm64.apk` | 323.302.007 | `B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B` |
| `WiesbadenSurvivors2-1.1.53-Android-arm64.sha256` | 111 | `FDAF528D45E7F7A571689E31F1BC0922391BC5840A7FA38C6BCD3C798EB25B88` |
| `WiesbadenSurvivors2-1.1.53-debug-symbols.zip` | 76.152.106 | `D4F9CC85D1D9C30C14F6156276C309821FC777574E1BC1A31D62B9438E745EC4` |
| `WiesbadenSurvivors2-1.1.53-engine-extras.zip` | 21.828.121 | `D4E1A378C24D2C8B04C2E5305696DA8F981BC3221DC7B2B3AD72244425543553` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.302.007 | `B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B` |
| `WiesbadenSurvivors2-1.1.52-to-1.1.53-Windows-x64-delta.zip` | 100.540.835 | `5EA9F1E6F123183A80733E30D62CCBF72E92C938991369318FB085B24DB21AB4` |
| `SHA256SUMS.txt` | 220 | `0F4A3DC9316DABFE8B2403F391A7D337CF2114AD299AE371BFE59A591CCAC50A` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.53
  apk_bytes=323302007 budget_bytes=350000000 headroom_bytes=26697993`; Delta
  1.1.52 → 1.1.53 `PASS` (6 geändert, 0 entfernt, 100.540.835 Bytes,
  95,9 MiB); Update-Simulation 1.1.52 → 1.1.53 `PASS` (Download 582.528.989
  Bytes, 30 Einträge, Neustart ohne neue Anfrage);
  `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.53 (not published)`,
  Exit 0, Logs `Build/release_all_1.1.53_local.log` und
  `Build/release_all_1.1.53_local_finish.log`.
- **Automation:** `Automation RunTests WS2`: **177/177 Success**, 0
  Fehlschläge, Exit 0 (`Build/boss-balance-20261220/automation_full_1.1.53.log`);
  `WS2.Combat.Boss` 7/7 Success (`automation_boss_1.1.53.log`); Editor-Build
  Succeeded (`editor_build_1.1.53.log`).
- **Kampagnenproofs:** 20 Wellen **2/2 Victory** (Bollwerk/ranged Seed 81201:
  3979 Kills, Level 24, 399,12 HP, 1082,683 s; Petra/melee Seed 2026: 3438
  Kills, Level 21, 277,38 HP, 1079,000 s; `Build/boss-balance-20261220/`;
  0 ausgelassene Blinks, kürzeste Landung 284,1).
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** Workflow-Module 275 Tests OK (1 übersprungen,
  `Build/python_workflow_1.1.53.log`); `Tools.test_release_147_ux` und
  `Tools.test_check_android_arm64_device` 26 Tests OK;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `check_android_release.py --version 1.1.53` `ANDROID_ARTIFACT_OK 1.1.53
  arm64-v8a 323302007
  B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B`
  (`Build/android_release_check_1.1.53.log`).

## Veröffentlichung

1.1.53 ist seit dem 20. Dezember 2026, 08:54:02 MEZ
(`published_at=2026-12-20T07:54:02Z`), als öffentliches `latest` mit neun Assets
unter https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.53
veröffentlicht. Tag `v1.1.53` zeigt auf Commit
`79a5a6c45b869309fde52a183662f2ce885ed30d`. Die Veröffentlichung lief lokal
über `python Tools/release_all.py --version 1.1.53 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.53 --skip-build --skip-package --skip-sim`
(Draft anlegen, alle Assets hochladen, Größe, SHA-256, Prüfsummen, QR-Alias,
APK-v2-Signatur und `releases/latest` prüfen, erst dann `--latest` setzen);
Log `Build/release_all_1.1.53_publish.log` endet mit
`RELEASE_ALL_OK  v1.1.53 verified and public (9 assets)`. Die unabhängige
Nachprüfung `python Tools/release_all.py --version 1.1.53 --verify-only
--android-out C:/WS2-Android-1.1.53` meldete `RELEASE_ALL_OK  verified
published release v1.1.53` (`Build/release_all_1.1.53_verify.log`). Der
Tag-Workflow-Lauf wartete auf den offline gegangenen Runner `WS2-HP-UE59` und
wurde abgebrochen (Läufe `50597233219` und `50597291671`); gebaut und
veröffentlicht wurde deshalb lokal. `Python-Tests` auf `79a5a6c` ist grün
(Lauf `50597230237`).
