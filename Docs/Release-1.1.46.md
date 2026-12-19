# Release 1.1.46 (Windows und Android)

Stand 18. Dezember 2026. 1.1.46 setzt die beiden höchstpriorisierten Punkte aus
[Docs/Naechste-Schritte-20261218.md](Naechste-Schritte-20261218.md) um:
aufgeräumter Solo-Einstieg mit korrektem Touch-Hinweis und Arena-Auswahl für
alle freigeschalteten Arenen. Dazu kommt die Geräteabnahme der 1.1.45-Baseline
und die Installation/der Start von 1.1.46 auf einem physischen ARM64-Telefon.
Tag `v1.1.45`, `Dist/Release-1.1.45` und die veröffentlichten 1.1.45-Pakete
blieben unverändert; es gibt keine neuen Binär-Assets.

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.46` /
  `Tag=v1.1.46`, `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.46`
  / `StoreVersion=63`, Eintrag `1.1.46` in `WS2WhatsNew.cpp`.
- **Arena-Fortschritt:** `WS2ArenaProgression.h` ergänzt
  `CollectUnlockedArenas(Db, BestWave, Out)` (alle Arenen mit
  `RequiredLevel <= ProfileLevel`, mit Fallback auf die empfohlene Arena) und
  `NextArenaIndex(Current, Count)` (zyklisch, bei 0/1 Arena stabil). Die
  Datenlogik bleibt in `Content/Data/arenas.json` (7 Arenen, Stufen 1/2/2/3/
  3/3/4).
- **Solo-Einstieg:** `ShowPartyMenu` zeigt im Solo-Modus `EINZELSPIELER` /
  `VERSION 1.1.46 · FIGUR UND ARENA WÄHLEN` und blendet `Team-Bonus` im
  Heldendetail aus. Die Solo-Nachricht besteht nur aus Rekord, Arena-Hinweis,
  ggf. Checkpoint-Hinweis und Brandmauer-Präfix; Host-/Relay-/LAN-Anleitung
  bleibt Mehrspieler. Touch-Abstände: Untertitel 12 statt 26, Panel-Innenrand
  42×30 statt 58×46, Überschrift 46 statt 52.
- **Arena-Auswahl:** Die Arena-Zeile ist ein `SWS2FocusButton`, zeigt den
  aktuellen Arena-Namen, ist nur bei mehr als einer Arena aktiv und schaltet
  `Lobby->ArenaIndex` mit `NextArenaIndex` weiter (inkl. Menüton). Die
  empfohlene Arena bleibt Startindex; `ArenaProgress` zeigt Profil-Level,
  Bestwelle und `· Arena wechseln`. Brandmauer bleibt auf die Innenstadt
  begrenzt.
- **Touch-Hinweis:** `SWS2Hud::OnboardingHintText` setzt bei `bMobileLayout`
  fest `Stick / Steuerkreuz` statt des Tastatur-Attributs; Desktop nutzt
  weiterhin `MovementShortcut` (`WASD`).
- **Tests:** Neuer Automationstest `WS2.UI.Lobby.ArenaSelection` prüft
  Freischaltung (Welle 0 und 20), empfohlene Arena und Zyklusgrenzen (0/1/3
  Arenen). `WS2.UI.Onboarding.Hints` erwartet mobil
  `BEWEGUNG · Stick / Steuerkreuz` und prüft, dass `WASD` nicht vorkommt.
- **Ranking:** `Docs/Naechste-Schritte-20261218.md` ordnet die nächsten Themen
  mit Begründung: Solo/Touch (P0, umgesetzt), Arena-Auswahl (P1, umgesetzt),
  echte LAN-Abnahme Windows↔Android, Geräteleistung/Thermik, Audio,
  Barrierefreiheit, In-App-Update und neue Inhalte.

## Dateien und Prüfsummen

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.46.zip` | 479.367.203 | `0384779CEE0B2B6DE2625336272EFA42C2384AD9CC0CF8AE720C042E6558B9BE` |
| `WiesbadenSurvivors2-1.1.46-debug-symbols.zip` | 75.572.330 | `99C673B48EFCFEB4FE11D5E565BEF7822C55466F682AF8ECF94FAECF9F121A8D` |
| `WiesbadenSurvivors2-1.1.46-engine-extras.zip` | 21.828.121 | `7FBA264548532EBFAEE29A86F872C85E5EBF524FB266A7522E45FC9ECA34B644` |
| `WiesbadenSurvivors2-1.1.46.sha256` | 319 | `045DB6981FED274945BA49B14C84E6512C01CDFC8355A9E8F3BFEB9AE20E65B2` |
| `WiesbadenSurvivors2-1.1.45-to-1.1.46-Windows-x64-delta.zip` | 474.895.019 | `340011C2DDD2519E63CCC65922B00D0ED46CAB523D1A3AA2BDB06101F49B62B1` |
| `WiesbadenSurvivors2-1.1.46-Android-arm64.apk` | 323.169.179 | `AE45EA0BEA916109E3E24A1F22045F4C7063E4BA8001EA6DE9B6449DF6EB0757` |

Die Android-APK hat Versionscode 63, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36. Das Windows-Archiv enthält 24 Dateien (581,8 MiB roh,
457,2 MiB ZIP); Debug-Symbole 3 Dateien (261,6 MiB roh, 72,1 MiB ZIP);
Engine-Extras 6 Dateien (49,0 MiB roh, 20,8 MiB ZIP). Das Delta enthält
8 geänderte und 0 entfernte Dateien (452,9 MiB).

## Prüfungen

- Automation: `Automation RunTests WS2` → **158/158 `Success`**, 0 `Fail`,
  Exit 0 (`Build/automation_1.1.46.log`); Python `Ran 283 tests ... OK
  (skipped=1)` (`Build/python_tests_1.1.46.log`);
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `check_wave_balance.py` Exit 0 (`Build/check_wave_balance_1.1.46.log`);
  `validate_brandmauer_mod.py` und `check_progression.py` OK;
  `check_android_arm64_device.py` → `ANDROID_ARM64_ACCEPTANCE_OK`;
  `git diff --check` Exit 0 (nur CRLF-Hinweise).
- Build und Pakete: Editor-Build `PASS`; `release_all.py --version 1.1.46
  --stop-after-sim` → Shipping/Editor/BuildCookRun `PASS`,
  `RELEASE_BUILD_OK`, `PASS Android BuildCookRun`, `Android package verified`,
  Delta `PASS`, Update-Simulation 1.1.45 → 1.1.46 `PASS`,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.46 (not published)`,
  Exit 0 (`Build/release_all_1.1.46.log`).
- Windows-Paket: `package_windows_release.py --version 1.1.46 --verify` →
  `PASS` (33 Manifestdateien, ZIP/Debug/Extras/Outer-Sidecar;
  `Build/windows_verify_1.1.46.log`).
- Android: `check_android_release.py --version 1.1.46` →
  `ANDROID_ARTIFACT_OK` (`Build/android_check_1.1.46.log`).
- Docs: `package_windows_release.py --version 1.1.46 --check-docs` →
  `DOC_ARTIFACTS_OK` (README, AGENTS, LAN_VALIDATION_RUNBOOK).
- Gerätebelege: [Docs/Android-Geraetepruefung-1.1.46.md](Android-Geraetepruefung-1.1.46.md),
  [Docs/evidence/android-device-20261218/INDEX.md](evidence/android-device-20261218/INDEX.md).
- GitHub-API und Paketprüfung: `check_release_workflow.py` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK`; `--verify-only` →
  `RELEASE_ALL_OK verified published release v1.1.46`.

## Geräteabnahme und Grenzen

- Auf dem Telefon `f030379a` (Modell `24117RK2CG`, Android 17, API 37,
  `arm64-v8a`, 3200×1440 Landschaft) wurde 1.1.45 installiert und gespielt.
  Dabei wurden der falsche Solo-Kopf-/Netzwerktext, `Team-Bonus`, die lange
  Host-Anleitung und `BEWEGUNG · W A S D` auf Touch gefunden.
- 1.1.46 wurde per `adb install -r` über 1.1.45 installiert:
  `firstInstallTime=2026-12-09 19:53:40`, `lastUpdateTime=2026-12-19
  00:48:49`, `versionName=1.1.46`, `versionCode=63`. Start `Status: ok`,
  `GameActivity` resumed, PID 32754, AdrenoGLES initialisiert, Prozess im
  Vordergrund, kein `FATAL`/`ANR` im Logcat
  (`Build/android_1.1.46_device/`).
- **Offen:** Die Sichtprüfung der neuen Solo-/Arena-/Touch-UI auf dem Telefon
  war nicht möglich, weil der Sperrbildschirm während des langen Builds aktiv
  wurde (`showing=true`, Fokus `NotificationShade`, `screencap` schwarz mit
  Ladekreis). Es wurde kein PIN/Passwort umgangen. Die neuen Texte und die
  Arena-Schaltfläche sind durch Automation und Compile abgesichert, aber nicht
  auf dem Gerät gesehen. Ebenfalls offen: LAN mit zwei echten Geräten, neue
  Audio- und Barrierefreiheitsprüfung, In-App-Update auf dem Gerät.

## Veröffentlichung

- Am 18. Dezember 2026 über `Tools/release_all.py --version 1.1.46
  --android-out Dist/Android-1.1.46 --skip-build --skip-package --skip-sim`
  als Draft angelegt, mit acht Assets hochgeladen, per GitHub-API gegen Größe
  und SHA-256 geprüft und öffentlich geschaltet (`publishedAt`
  2026-12-19T00:16:08Z = 01:16:08 MEZ, `isDraft=false`, `isPrerelease=false`,
  GitHub „Latest“). `--verify-only` bestätigte `RELEASE_ALL_OK verified
  published release v1.1.46`.
- Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.46
- Acht Assets: Windows-x64-ZIP (479.367.203 Bytes, SHA-256
  `0384779CEE0B2B6DE2625336272EFA42C2384AD9CC0CF8AE720C042E6558B9BE`),
  Windows-Sidecar (109 Bytes,
  `9AEB973A70192A2E6BF608C979E679A8BA6FDEE3662B753724CE49AB809A05A7`),
  Android-ARM64-APK (323.169.179 Bytes,
  `AE45EA0BEA916109E3E24A1F22045F4C7063E4BA8001EA6DE9B6449DF6EB0757`),
  Android-Sidecar (111 Bytes,
  `82A145DF5018FFEEE194896B4E613AF19A0FBC4AAC3151424F930452C93D7851`),
  Debug-Symbole (75.572.330 Bytes,
  `99C673B48EFCFEB4FE11D5E565BEF7822C55466F682AF8ECF94FAECF9F121A8D`),
  Engine-Extras (21.828.121 Bytes,
  `7FBA264548532EBFAEE29A86F872C85E5EBF524FB266A7522E45FC9ECA34B644`),
  `SHA256SUMS.txt` (220 Bytes,
  `5C42372151987DC03A5C4FB40FFAD1AA7CC6005CBAE3DA6FCC1691CDB9F9C08A`) und
  Delta 1.1.45 → 1.1.46 (474.895.019 Bytes,
  `340011C2DDD2519E63CCC65922B00D0ED46CAB523D1A3AA2BDB06101F49B62B1`).
- Logs: `Build/release_all_1.1.46_publish.log` und
  `Build/release_all_1.1.46_verify.log`; Belege:
  [Docs/Release/v1.1.46/evidence/INDEX.md](Release/v1.1.46/evidence/INDEX.md).
  Tag `v1.1.46` zeigt auf Commit
  `b62886d344a5d486508335ea7844882db6eac7fa` (Release-Notizen); dieser
  Doku-Nachtrag verschiebt den Tag nicht. Tag `v1.1.45` bleibt auf
  `5e7672c1a6a593af3cbe2e81d56da01b859a2070`.
