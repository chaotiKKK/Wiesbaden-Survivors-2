# Release 1.1.55 (Windows und Android)

Stand 23. Dezember 2026. 1.1.55 ist das Ausbau-Release für Spielgefühl und
Mobiltauglichkeit: Die sechs Punkte der Ausbaurangfolge sind umgesetzt –
Gefahrensprache, Boss-Signaturen, Fusion und Waffenstufen, Koop-Signale,
Arena-Atmosphäre und Rundenfortschritt –, dazu kommt das Flow-Spielgefühl für
Gameplay, Grafik und Spielspaß. Die vier Layout-Fehler am Telefon sind
behoben, und die Android-APK ist durch 1024er-Texturen und BINKA 40 deutlich
kleiner. Die Balance bleibt gegenüber 1.1.54 unverändert. Version 1.1.55,
Android-Versionscode 72.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.55](Release/v1.1.55/NOTIZEN.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.55_local.log`).

## Änderungen

- **Gefahrensprache:** `Source/WS2Core/Public/WS2DangerLanguage.h`/`.cpp`
  enthalten die einzige Tabelle für 16 Angriffsarten (Form/Muster, Farbe,
  Beschriftung, Klangname). `WS2Crowd.cpp`/`WS2DangerRender.cpp` zeichnen
  Aufleuchten am Angreifer, projizierte Boden-/Trefferformen und beschriftete
  Randpfeile bei Angriffen außerhalb des Sichtbereichs; der helle Geschosskern
  sitzt in `EnsureEnemyShotMeshes`/`RenderEnemyShot`. 16 neue prozedurale
  Cues (`danger_*`) am Ende von `WS2Audio::ESfx` unterscheiden die Arten auch
  ohne Farbe; „Weniger Blitze“ dämpft zusätzlich (`WS2Danger::GlowScale(true)`
  = 0,55). Tests: `WS2.Visual.DangerLanguage.Catalog`,
  `WS2.Audio.DangerLanguage.Cues`, `WS2.Visual.DangerLanguage.Runtime`.
- **Boss-Signaturen:** `Source/WS2Core/Public/WS2BossSignatures.h`/`.cpp`
  ordnen den acht Bossen (`kurhaus`, `nerobahn`, `kochbrunnen`, `rogueki`,
  `bergbahn`, `sirenkollektiv`, `thermalquelle`, `marktturm`) je eine eigene
  Bewegungsart, ein Boden-Emblem, eine Akzentfarbe, einen Körper-/Laufstil und
  einen prozeduralen Klang (`boss_sig_*`) zu. Die Bewegung ersetzt in
  `AWS2Crowd::UpdateEnemies` den geraden Boss-Chase, die Schrittweite bleibt
  `Speed * ArenaSpeedMul * Dt`; `BossIndex` und `BossSignatureName` werden im
  Koop repliziert. `bosses.json` bleibt unverändert. Tests:
  `WS2.Visual.BossSignatures.CatalogAndAudio`,
  `WS2.Visual.BossSignatures.Runtime`.
- **Fusion und Waffenstufen:** `Source/WS2Core/Public/WS2UpgradeFeel.h`/`.cpp`
  enthalten die Präsentationstabelle für Waffenstufen 1–5 und die fünf Rezepte
  (`dart_thermoschock`, `dart_glut`, `dart_frost`, `wasser_tesla`,
  `schrot_frost`) mit Emblemen, Farben, Puls, Dauer und Texten. Banner,
  HUD-Abzeichen, Welt-Cues (`WS2UpgradeFeelRender.cpp`), zwei neue prozedurale
  Cues und Haptik (`WeaponUpgrade`, `Fusion`) machen Stufen und Fusionen
  sichtbar und hörbar; die Waffenstufe wird im Koop repliziert. `weapons.json`
  und `fusion_recipes.json` bleiben unverändert. Tests:
  `WS2.Feel.UpgradeFeel.CatalogAndAudio`,
  `WS2.Feel.UpgradeFeel.WorldCueAndReduceFlash`,
  `WS2.Feel.UpgradeFeel.GameplayPath`.
- **Koop-Signale:** `Source/WS2Core/Public/WS2CoopSignals.h`/`.cpp` definieren
  acht Signale (`Down`, `Revive`, `Ready`, `Slap`, `Ability`, `ZugabeReady`,
  `Zugabe`, `Evade`) mit Label, Emblem, Farbe, Puls, Dauer und Cue (`coop_*`)
  sowie vier Slotfarben. Partyleiste, Signal-Banner, Bodenring, Randpfeil und
  der Shop-Warteschirm zeigen sie; `DownReviveSeconds = 3,2` ist die einzige
  Quelle für Signal, HUD und Respawn-Timer. Sprachregeln: eigene Aktionen
  „DU …“, Mitspieler mit Heldname. Tests:
  `WS2.Feel.CoopSignals.CatalogAndAudio`,
  `WS2.Feel.CoopSignals.WorldCueAndReduceFlash`, `WS2.Feel.CoopSignals.ShopPaths`,
  `WS2.Feel.CoopSignals.CombatPaths`.
- **Arena-Atmosphäre:** `Source/WS2Core/Public/WS2ArenaAtmosphere.h`/`.cpp`
  geben den sieben Arenen (`kurpark`, `innenstadt`, `schlachthof`, `labor`,
  `rheinufer`, `warmerdamm`, `neroberg`) Label, Tagline, Lichtstimmung,
  Dunst-/Schattenfarben, ein Welt-Motiv (Pollen, WindowGlow, SteamEmbers,
  LabSparks, RiverMist, EveningGold, SummitPetals) und einen Klang
  (`arena_mood_*`); `WS2ArenaMoodRender.cpp` zeichnet die Motive, HUD und
  Lobby zeigen die Stimmung, die Intro-Dauer beträgt 4,6 s. Tests:
  `WS2.Visual.ArenaAtmosphere.CatalogAndAudio`,
  `WS2.Visual.ArenaAtmosphere.Runtime`.
- **Rundenfortschritt:** `Source/WS2Core/Public/WS2RunProgress.h`/`.cpp` sind
  die einzige Quelle für Wellenziel, Boss-Meilensteine, Fortschrittsbalken und
  Abschlusstexte. Das HUD zeigt unter dem Timer einen Fortschrittsbalken mit
  Zeile wie `WELLEN 7/20 · Nächster Boss: Welle 10` (auf Touch kompakt), das
  Ergebnispanel verbindet Wellenstand und Profil-Bilanz; `CommitProfile` bleibt
  die einzige Quelle für Bestwelle, Meisterschaft und Medaille. Tests:
  `WS2.Progress.ModelAndReplication`, `WS2.Progress.RuntimeFlow`,
  `WS2.Progress.RestartFinishedRun`, `WS2.Progress.SoloResume`.
- **Flow-Spielgefühl:** `WS2FlowFeel.*` ist die einzige Quelle für Magnet,
  Bodenaura und Callout: Magnetradius 330 + 65 je Stufe, Magnettempo 900 + 90
  je Stufe, Aura mit drei blauen Bögen (Stufe 1), sechs orangen Bögen (Stufe 2)
  und goldenem Vollring mit vier Kronen-Balken (Stufe 3), Callout
  `IM FLUSS · STUFE 1/3`/`2/3` mit `Kette %d · noch %d bis ZUGABE`. Der
  gemeinsame Bodenbalken-Baukasten `WS2GroundBars.*` wird auch von den
  Koop-Signalen genutzt. Tests: `WS2.Combat.Flow.FeelRulesAndCallout`,
  `WS2.Combat.Flow.FeelWorldAura`.
- **Mobil-Feinschliff:** `WS2Hud.cpp`/`WS2HudLayout.cpp` beheben die vier
  Layout-Fehler (Fusions-Rezeptzeile bei 135 % Schrift, `Fertig` links neben
  `Chat` im Koop-Shop samt Chat-Reserve im Levelup, Kopfgeld/Elite-Leiste und
  Schadenszahlen, Lobby-Wortlabels). Am Poco F7 Pro (`f030379a`) mit dem
  Branch-Layout-Fix-APK (1.1.54/71, 262.242.935 Bytes) bei 135 % Schrift/HUD
  80 %/Hochkontrast per Screenshot und Trace belegt, danach Standardwerte,
  Proof-Dateien entfernt und Kaltstart (Intro → Titelmenü); MuzzleProof
  `fused-held` mit `shots_requested=70 shots_verified=70`, 5
  `fused-held-*`-Shots, 0 fehlend. Belege:
  `Docs/evidence/phone-abnahme-20261221/{layoutfix-20261222,muzzleproof-20261222}/INDEX.md`.
- **Kleinere Android-APK (Rang 5):** 31 Texturen auf 1024 Pixel und Musik in
  BINKA 40 senken die APK von 323.310.655 Bytes (1.1.54) auf 262.243.935
  Bytes; das 285-MB-Budget ist eingehalten.
- **Balance und Daten:** `Content/Data/bosses.json`, `weapons.json`,
  `arenas.json` und `fusion_recipes.json` sind unverändert; Kampagnen- und
  Boss-Nachweise decken alle 20 Wellen ab.

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.55` / `Tag=v1.1.55`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.55` / `StoreVersion=72` (vorher 71); Eintrag `1.1.55`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet standardmäßig
  1.1.55 (72); `Tools/test_release_147_ux.py`,
  `Tools/test_check_android_arm64_device.py` und `Docs/Android-ARM64-Abnahme.md`
  sind auf 1.1.55 (72) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.55`, Versionscode 72,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.55-Windows-x64.zip` | 419.722.978 | `F2AF5437E7646ED0B36A9393EB0B0E09A8F1C4A3EFEFB195A6E24DCACF0629B5` |
| `WiesbadenSurvivors2-1.1.55-Windows-x64.sha256` | 109 | `51913BBE30339E04D1ADECE9A135D5B79839DD48E35E7344F6AFC2C93282F82F` |
| `WiesbadenSurvivors2-1.1.55-Android-arm64.apk` | 262.243.935 | `A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F` |
| `WiesbadenSurvivors2-1.1.55-Android-arm64.sha256` | 111 | `23F61474D2C6BBD2AF78361A1F06AB0459FF32FE82162FE8ABE797CB8D87EA05` |
| `WiesbadenSurvivors2-1.1.55-debug-symbols.zip` | 78.185.373 | `BD1E2A0FE5F1E24CA7A7DF2A892806EB71A25047EEDED470836DCDF619674258` |
| `WiesbadenSurvivors2-1.1.55-engine-extras.zip` | 21.828.121 | `DA961632F1208A5B2EC58A985229517652F118CB8A41540FD9B2D0D81FAFE6BB` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 262.243.935 | `A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F` |
| `WiesbadenSurvivors2-1.1.54-to-1.1.55-Windows-x64-delta.zip` | 416.736.813 | `EFCF08AFC84EE0F72D810C5C5D99D0466D723F8F9723C804C420F966D479614D` |
| `SHA256SUMS.txt` | 220 | `37ED0111797F7726E9DCC5F7CF0BD9B132B8CFD86F4E9F05CF89F1BAF53EC83B` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK  steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.55 apk_bytes=262243935
  budget_bytes=285000000 headroom_bytes=22756065`; Delta 1.1.54 → 1.1.55
  `PASS` (10 geändert, 0 entfernt, 416.736.813 Bytes, 397,4 MiB);
  Update-Simulation 1.1.54 → 1.1.55 `PASS` (Download 524.839.176 Bytes,
  30 Einträge, Neustart ohne neue Anfrage);
  `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.55 (not published)`,
  Exit 0, Log `Build/release_all_1.1.55_local.log`.
- **Automation:** `Automation RunTests WS2`: **208/208 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_1.1.55.log`).
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** 434 Python-Testläufe aus 23 Modulen OK
  (2 übersprungen), `Build/python_release_1.1.55.log`;
  `package_windows_release.py --version 1.1.55 --verify` `PASS staged manifest
  files=33`; `check_release_workflow.py`
  `RELEASE_WORKFLOW_PREFLIGHT_OK`; `check_android_release.py --version 1.1.55`
  `ANDROID_ARTIFACT_OK 1.1.55 arm64-v8a 262243935 A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F`
  (`Build/android_release_check_1.1.55.log`).
- **Gerät:** Siehe Mobil-Feinschliff oben; die 1.1.55-APK selbst wurde noch
  nicht auf dem Telefon installiert (Geräteabnahme der Layout-Fixes lief mit
  dem Branch-APK-Stand 1.1.54/71).

## Veröffentlichung

1.1.55 ist seit dem 23. Dezember 2026, 01:17:07 MEZ
(`published_at=2026-12-23T00:17:07Z`), als öffentliches `latest` mit neun
Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.55
veröffentlicht. Tag `v1.1.55` zeigt auf Commit
`3a2db3a192ab810b437e6ccb25616d96bb233f9f`. Die Veröffentlichung lief lokal
über `python Tools/release_all.py --version 1.1.55 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.55 --skip-build
--skip-package --skip-sim` (Draft anlegen, alle Assets hochladen, Größe,
SHA-256, Prüfsummen, QR-Alias, APK-v2-Signatur und `releases/latest` prüfen,
erst dann `--latest` setzen); Log `Build/release_all_1.1.55_publish.log` endet
mit `RELEASE_ALL_OK  v1.1.55 verified and public (9 assets)`. Die unabhängige
Nachprüfung `python Tools/release_all.py --version 1.1.55 --verify-only
--android-out C:/WS2-Android-1.1.55` meldete `RELEASE_ALL_OK  verified
published release v1.1.55` (`Build/release_all_1.1.55_verify.log`). Der
Tag-Workflow wartete auf den offline gegangenen Runner `WS2-HP-UE59`; der
wartende Lauf `51203150193` wurde abgebrochen. `Python-Tests` auf `3a2db3a` ist
grün (Lauf `51203145889`).

## Offene Punkte

- **Manuelle Spielprüfung:** Kein Mensch hat eine vollständige Runde mit 1.1.55
  gespielt (Rang 1 bleibt extern). Die 20-Wellen-Proofs und die Automationsläufe
  sind maschinelle Nachweise.
- **Gerätegebunden offen:** In-App-Update auf dem Telefon (Update-Hinweis,
  WLAN-Download, Speicherprüfung, Fortsetzen und Systemdialog) sowie die
  vollständige Sichtprüfung der 1.1.55-APK (Versionscode 72) auf echter
  Hardware stehen aus; belegt ist die `adb`-Installation auf dem Branch-Stand.
- **Nicht gerätegebunden offen:** Hörbarkeit der Musikqualität BINKA 40 (Q40),
  Empfänger-Flash der Schelle als Screenshot (0,23 s) und die menschliche
  Testrunde.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.55
  wurde deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht (offline laufender Tag-Workflow wird
  wie bei 1.1.54 abgebrochen).
