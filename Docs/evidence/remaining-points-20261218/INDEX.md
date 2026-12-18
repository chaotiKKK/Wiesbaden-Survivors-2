# Belege: Restliche Verbesserungspunkte (18. Dezember 2026)

Stand: finaler Editor-Build und vollständige Automation nach Umsetzung der
Punkte 1, 2 (inkl. In-Game-Relay), 4, 5, 7, 8, 9, 10, 11; Punkte 3 und 6 waren
bereits erledigt (`89fccf5`). Keine Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43` oder veröffentlichten Paketen.

## Automatisierte Prüfungen

- `build_editor.log`: `PASS editor (exit 0, 1 attempt(s), waited 0s)`,
  `RELEASE_BUILD_OK steps=1 attempts=1`, Exit 0
  (`python Tools/release_build.py --version 1.1.43 --step editor
  --ue-root D:/Epic-Unreal/UE_5.9`).
- `automation_all.log`: `Automation RunTests WS2` →
  **154 `Result={Success}`**, 0 `Result={Fail}`, Exit 0. Enthalten u. a.
  `WS2.Profile.BackupAndTransfer`, `WS2.UI.Shop.BuildGuide`,
  `WS2.UI.Layout.Viewports`, `WS2.Options.Diagnostics`, `WS2.Input.Touch.*`,
  `WS2.Network.LanComfort`, `WS2.Progression.MasteryAndThreat`,
  `WS2.Wave.ArenaEvents`, `WS2.Network.RelayCode`,
  `WS2.Network.RelayLoopback`.
- `automation_relay_suite.log`: fokussierter Lauf
  `WS2.Network.RelayLoopback+WS2.Network.RelayCode+WS2.Network.LanComfort`
  (nach den Relay-Fixes vom 18.12.2026 erneut) → 3 `Success`, 0 `Fail`,
  Exit 0. `RelayLoopback` belegt mit In-Process-
  Test-Relay: Host-Registrierung, Gast-Join, Datenrundlauf Gast→Host→Gast,
  unbekannter Code (`WS2ERR unknown` → Fehlermeldung), nicht erreichbarer
  Relay (Timeout), ungültige Relay-Adresse und Relay-Verlust mit lokalem
  Rückfall (`IsRelayLost`/`IsLinkLost`).
- `automation_focused_suite.log`: fokussierter Lauf der neuen Tests
  `WS2.Profile.BackupAndTransfer+WS2.UI.Shop.BuildGuide+
  WS2.UI.Layout.Viewports+WS2.Options.Diagnostics+WS2.Input.Touch+
  WS2.Network.LanComfort` → 11 `Success`, 0 `Fail`, Exit 0.
- `public-relay-link-r8/editor_build.log`: Editor-Build nach dem Nachtrag
  öffentliche Relay-Adresse → `PASS editor`, `RELEASE_BUILD_OK`, Exit 0.
- `public-relay-link-r8/android_qa_build.log`: Android-QA-Build
  (`de.wiesbadensurvivors.ws2.qa`) → `BUILD SUCCESSFUL`, `PASS  Android
  BuildCookRun`, Exit 0; `AndroidEngine.ini` danach zurückgesetzt.
- `public-relay-link-r8/automation_focused.log`: fokussierter Lauf
  `WS2.Network.RelayLoopback+WS2.Network.RelayCode+WS2.Network.LanComfort+
  WS2.Movement.BufferedEvadeAndLanInput` → 4 `Result={Success}`, 0
  `Result={Fail}`, Exit 0 (`RelayLoopback`, `RelayCode`, `LanComfort`,
  `BufferedEvadeAndLanInput`). Enthält neue Tests für öffentliche Adresse
  getrennt von Loopback, `udp://`-Scheme, Standardport 7780,
  Port-Erhalt, ungültige Adresse/Scheme, Link-Validierung und
  Loopback-Erkennung.
- `public-relay-link-r8/python_tests.log`: `Ran 246 tests ... OK
  (skipped=1)`, Exit 0.
- `public-relay-link-r8/weapon_balance.log`: `PASS 48 weapons, 240 tiers`.
- `public-relay-link-r8/docs_check.log`: `DOC_ARTIFACTS_OK`, Exit 0.
- `public-relay-link-r8/diff_check.log`: `git diff --check` Exit 0
  (nur CRLF-Hinweise).
- `python_tests.log`: `python -m unittest discover -s Tools -p "test_*.py"`
  (nach den Relay-Fixes erneut) → `Ran 246 tests ... OK (skipped=1)`, Exit 0
  (vorher 242; +4 Relay-Loopback-Tests aus `Tools/test_ws2_relay.py`).
- `relay_loopback_test.log`: `python Tools/test_ws2_relay.py` → 4 Tests OK
  (Code-Helfer, Host-Registrierung, Rundlauf Gast→Host→Gast über lokales
  Relay, zwei Gäste mit getrennten Host-Quellports).
- `weapon_balance.log`: `weapon_balance.py --check` → `PASS 48 weapons, 240
  tiers`.
- `docs_check.log`: `package_windows_release.py --check-docs` →
  `DOC_ARTIFACTS_OK`, Exit 0.

## Headless-Proofs (getrennte `-UserDir`, `L_Arena -game -NullRHI`)

- `threat_events_proof.log`/`.trace.log`: `-ws2arena=kurpark -ws2hero=leonidas
  -ws2noboss=1 -ws2fast=12 -ws2runoutcomeproof=solo -ws2threat=1
  -ws2arenaevents=1`. Belegt:
  `RUN THREAT tier=1 name=SCHWER hp=1.35 dmg=1.20 speed=1.05 xp=+10%
  material=+15%`; `PROFILE loaded: bestWave=0 ...`;
  `PROFILE saved: mode=0 seed=0 bestWave=1 bestKills=1 runs=1 ... backup=
  WS2ProfileBackup-20261218-123252 threat=1 mastery=Leonidas masteryXp=1
  medals=0`; `RUN OUTCOME PROOF HELD ... storedBest=1`;
  `RUN OUTCOME PROOF RESULT mode=solo result=PASS
  reason=terminal_held_and_clean_run_restarted`. Prozess nach `PASS` per
  Timeout beendet (Exit 124).
- `events_wave_proof.log`/`.trace.log`: `-ws2arena=kurpark -ws2hero=leonidas
  -ws2noboss=1 -ws2invuln=1 -ws2fast=40 -ws2auto=60 -ws2quit=14
  -ws2arenaevents=1`. Trace: `ARENA EVENT wave=1 event=none
  pattern=FERNKAMPF elitePack=0`, `ARENA EVENT wave=2 event=sturm
  pattern=SCHWARM elitePack=0`, `ARENA EVENT wave=3 event=none
  pattern=ELITE elitePack=0`; Log: `Wave 2 start: 2.5s, 61 enemies queued`,
  `WS2 auto-quit at 14.0s`. Prozess nach Auto-Quit per Timeout beendet
  (Exit 124).

## Live-Zwei-Netz-Test (18. Dezember 2026, `two-network-relay/`)

- Aufbau: Host = Windows-PC im Starlink-WLAN (`192.168.1.100`), Gast =
  Android-Telefon `f030379a` im Mobilfunknetz (`10.33.2.46`, WLAN aus). Relay =
  lokaler Logging-Relay auf `127.0.0.1:7780` (Logik von `Tools/ws2_relay.py`),
  öffentlich über temporären Pinggy-Free-UDP-Tunnel
  (`172.104.241.168:26950`). Host verband sich bewusst lokal (`WS2_RELAY_PUBLIC=
  127.0.0.1:7780`), weil Pinggy die Relay-Antworten auf einen öffentlichen
  Endpunkt kollabiert; der Gast nutzte die numerische IP, weil der Free-Tunnel
  den Hostnamen rotiert.
- Erfolgslauf Code `FCXFQJ` (15:28–15:42): `host.log`/`host_keylines.log`,
  `host.trace`/`host_keylines.trace`, `relay.log`/`relay_final_keylines.log`.
  Belegt: `RELAY HOST start code=FCXFQJ relay=127.0.0.1:7780 proxyPort=7776`
  und `RELAY HOST registered`; Gast `WS2JOIN FCXFQJ`/`WS2JOIN-OK`,
  `Login request` 14:37:26 UTC, `Join request`/`POSTLOGIN
  WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ... players=2`,
  `Join succeeded: localhost-A6075E5A98` 14:37:27 UTC; Relay im Zeitraum
  15:37:25–15:43:20: 90× `WS2JOIN-OK`, 89× `WS2REG-OK`, 7448 Spielpakete des
  Gasts; `RUN START players=2 full=1 arena=kurpark hero=Leonidas ...
  serial=1` 15:42:00 und `RUN OUTCOME run=1 outcome=defeat wave=1 kills=3
  level=1 players=2 materials=49` 15:42:10.
- Screenshots (Vorschauen 1200×540): `host_relay_lobby_small.jpg` (Host-Lobby
  mit Code/Link/Status), `host_waiting_lobby_2of4_small.jpg` und
  `phone_waiting_lobby_2of4_small.jpg` (Wartelobby 2/4, Ping 333 ms),
  `phone_ready_small.jpg`, `host_ready_start_enabled_small.jpg`,
  `phone_run_started_small.jpg`/`host_run_started_small.jpg` (Spiel läuft auf
  beiden Geräten), `phone_run_outcome_small.jpg`/`host_run_outcome_small.jpg`
  (`Runde verloren`, Welle 1, 3 besiegt, Level 1, INNENSTADT; Telefon `Warte
  auf den Gastgeber`, Host `Erneut spielen`/`Zum Hauptmenü`).
- Status-/Fehleranzeigen: `phone_relay_input_small.jpg` (RELAY-SERVER-Feld mit
  IP:Port und Code), `phone_error_unknown_code_small.jpg` (früherer QA-Build:
  `WS2JOIN ZZZZZZ` → `WS2ERR unknown`, UI „Kein Host mit diesem Code im Relay
  gefunden“), `phone_error_dns_small.jpg` („Relay-Adresse nicht auflösbar“),
  `phone_error_unreachable_small.jpg` („Relay antwortet nicht …“).
- Vor dem Fix reproduzierte Fehler: `host_old_build_timeout.log`/`.trace` mit
  `host_old_build_timeout_keylines.log` (Login 14:18:00 UTC, Timeout 14:19:00
  UTC nach 60 s) und `relay_old_build_keylines.log` (`WS2JOIN`/`WS2JOIN-OK`
  wiederholt, keine Spielpakete). Der Fix (Core-Ticker in
  `UWS2RelaySubsystem`) und der Lobby-Fix (`BeginPlay` → `ShowMenu()`) sind im
  finalen Code; der Erfolgslauf nutzt diesen Stand.
- Builds des finalen Codes: `editor_build.log` → `PASS editor`, `Output
  binary ... UnrealEditor.exe`, `RELEASE_BUILD_OK`, Exit 0;
  `android_qa_build.log` → `Using package name:
  de.wiesbadensurvivors.ws2.qa`, `BUILD SUCCESSFUL`, `PASS Android
  BuildCookRun`, Exit 0. `Config/Android/AndroidEngine.ini` danach
  zurückgesetzt; QA-App nach dem Test vom Telefon deinstalliert, WLAN wieder
  aktiviert, stabile App `de.wiesbadensurvivors.ws2` unangetastet.

## Abschluss-End-to-End-Lauf am Stand `905307e` (18. Dezember 2026, `final-e2e-r9/`)

- Aufbau: Editor-Host auf Windows im Starlink-WLAN, Android-QA-APK
  `de.wiesbadensurvivors.ws2.qa` auf Telefon `f030379a` im Mobilfunk
  (`10.33.2.46`, WLAN aus), Logging-Relay auf `udp://127.0.0.1:7780`.
  Pinggy-Daemon hatte zu Beginn keinen aktiven Tunnel (`tunnels: []`);
  Pinggy wurde neu gestartet. Der neue Free-Tunnel
  `etvxq-2a0d-3344-520e-4610-4450-be95-ae62-ccbf.run.pinggy-free.link:26950`
  löst auf die geforderte numerische Adresse `172.104.241.168:26950` auf
  (`endpoint.txt`, `pinggy_keylines.log`, `pinggy.log`).
- Host mit `-ws2relay=127.0.0.1:7780 -ws2relaypublic=172.104.241.168:26950
  -ws2evadetrace=1`: `host_keylines.log`/`.trace` zeigen `RELAY HOST start
  code=DWQKF4 relay=127.0.0.1:7780 public=172.104.241.168:26950
  proxyPort=7776`, `RELAY HOST registered code=DWQKF4
  link=ws2-relay://DWQKF4@172.104.241.168:26950` (16:33:06 lokal).
  `host_waitlobby_public_link_small.jpg`: Wartelobby mit Link und Status.
- Gast: `phone_link_typed_small.jpg` (Link im VERBINDEN-Feld),
  `phone_waitlobby_joined_by_link_small.jpg` (Wartelobby `Spieler 2/4 ·
  0/2 bereit`, `Verbindung: schlecht (244 ms)`); Host-Log: `POSTLOGIN
  WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ... players=2`
  (16:34:53). `host_waitlobby_2of4_small.jpg`, `host_ready_small.jpg`,
  `phone_ready_small.jpg`, `host_ready_start_enabled_small.jpg`.
- Partie und Gaststeuerung: `RUN START players=2 full=1 arena=kurpark
  hero=Leonidas ... serial=1` (16:36:18), `REMOTE INPUT` (16:36:19),
  `REMOTE MOVE distance=61 pos=V(X=-77.78, Y=138.94, Z=42.00)`,
  `REMOTE ACTION fire weapon=loeschwasser`, `REMOTE ACTION ability
  accepted=1`, `EVADE START/END owner=remote distance=125.00
  reason=complete` (16:36:20–21); `RUN OUTCOME run=1 outcome=defeat wave=1
  kills=4 level=1 players=2 materials=50` (16:36:28). Screenshots:
  `host_run_started_small.jpg` (beide Spieler 93/110 und 45/110),
  `phone_run_controls_alive_small.jpg` (Telefon bei 110/110 LP im Lauf),
  `host_run_result_small.jpg`/`phone_run_result_small.jpg` (beide `Runde
  verloren`, Welle 1, 4 besiegt, Level 1).
- Optionskarte: `host_options_internet_coop_small.jpg` (Status `Relay:
  172.104.241.168:26950 · Host verbindet über 127.0.0.1:7780 · lokal/LAN
  aktiv`), `phone_options_internet_coop_small.jpg` (`Relay: nicht
  eingerichtet (lokal/LAN möglich) · lokal/LAN aktiv`).
- Relay-Log: 44× `WS2JOIN-OK`, 59× `WS2REG-OK`, 1× `WS2ERR` (eigener
  ungültiger Kontroll-Probe); Pinggy-Statistik 2 Verbindungen, >383 KB.
  Tests auf `905307e`: `automation_focused.log` (4/4 `Success`),
  `python_tests.log` (246 OK, `skipped=1`), `weapon_balance.log`,
  `docs_check.log`, `diff_check.log`.

## Live-Nachweis öffentlicher Relay-Link (18. Dezember 2026, `public-relay-link-r8/`)

- Aufbau: Host = Editor-Build auf Windows im Starlink-WLAN, Gast =
  Android-QA-APK `de.wiesbadensurvivors.ws2.qa` auf Telefon `f030379a` im
  Mobilfunknetz (`10.33.2.46`, WLAN aus); Logging-Relay lokal auf
  `127.0.0.1:7780`, öffentlich über temporären Pinggy-Free-UDP-Tunnel
  `172.104.241.168:26950`. Host startete mit
  `-ws2relay=127.0.0.1:7780 -ws2relaypublic=172.104.241.168:26950
  -ws2evadetrace=1`.
- Reproduktion mit altem Build: `repro_link_local_small.jpg`,
  `repro_link_local_trace.txt` (`RELAY HOST start code=ATKK6D
  relay=127.0.0.1:7780`, `registered ...
  link=ws2-relay://ATKK6D@127.0.0.1:7780`) und `relay.log` (erste
  `WS2REG ATKK6D`-Zeilen 15:54).
- Neuer Stand, Code `B3ZASU`: `host_keylines.log`/`host_keylines.trace`
  (16:13:00 lokal: `RELAY HOST start code=B3ZASU relay=127.0.0.1:7780
  public=172.104.241.168:26950 proxyPort=7776`, `RELAY HOST registered
  code=B3ZASU link=ws2-relay://B3ZASU@172.104.241.168:26950`);
  `relay_keylines.log` (146× `WS2REG-OK`, 97× `WS2JOIN-OK` im gesamten
  Laufzeitfenster inkl. Repro). Screenshot
  `host_waitlobby_public_link_small.jpg`: Wartelobby mit Code `B3ZASU`, Link
  `ws2-relay://B3ZASU@172.104.241.168:26950`, Status `Relay:
  172.104.241.168:26950 · Host bereit (lokal verbunden: 127.0.0.1:7780) ·
  Code B3ZASU · Link ws2-relay://B3ZASU@172.104.241.168:26950`.
- Gast per angezeigtem Link: `phone_link_typed_small.jpg` (Link im
  VERBINDEN-Feld), `phone_waitlobby_joined_by_link_small.jpg` (Wartelobby
  `Spieler 2/4 · 0/2 bereit`); Host-Log: `POSTLOGIN
  WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ... players=2`
  (16:17:39 lokal). `host_ready_small.jpg`/`phone_ready_small.jpg`,
  `host_run_started_small.jpg`/`phone_run_started_small.jpg`,
  `host_run_result_small.jpg`/`phone_run_result_small.jpg`:
  `RUN START players=2 ... arena=kurpark hero=Leonidas` (16:19:19 lokal),
  `RUN OUTCOME run=1 outcome=defeat wave=1 kills=4 level=1 players=2
  materials=50`, `RUN OUTCOME run=3 ... kills=6 ... materials=52`.
- Gaststeuerung (Lauf 3, `-ws2evadetrace=1`): `host_keylines.log`/`.trace`:
  `REMOTE INPUT pawn=WS2PlayerPawn_5 controller=WS2PlayerController_1
  forward=0.00 right=0.03` (16:21:20),
  `REMOTE MOVE ... distance=61 pos=V(X=-77.78, Y=139.18, Z=42.00)`,
  `REMOTE ACTION fire ... weapon=loeschwasser`,
  `REMOTE ACTION ability ... accepted=1`, `EVADE START role=AUTH
  pawn=WS2PlayerPawn_5 owner=remote planned=125.00 headingX=0.000
  headingY=1.000`, `EVADE END ... distance=125.00 reason=complete`
  (16:21:22). `phone_run_controls_alive_small.jpg` (Telefon im Lauf bei
  102/110 LP), `host_run_player_moved_small.jpg` (Host-Lauf).
- Optionskarte `INTERNET-COOP`: `host_options_internet_coop_small.jpg`
  (Status `Relay: 172.104.241.168:26950 · Host verbindet über
  127.0.0.1:7780 · lokal/LAN aktiv`), `phone_options_internet_coop_small.jpg`
  (Status `Relay: nicht eingerichtet (lokal/LAN möglich) · lokal/LAN
  aktiv`); Text zu `RELAY-SERVER`, `RELAY ÖFFENTLICH`, Startparametern,
  `udp://` und Link/Code vollständig lesbar.
- Builds/Tests: `editor_build.log`, `android_qa_build.log`,
  `automation_focused.log` (4/4 `Success`), `python_tests.log`,
  `weapon_balance.log`, `docs_check.log`, `diff_check.log`.
- Aufräumen: Editor-Host, Relay und Pinggy-Tunnel beendet; QA-App vom
  Telefon deinstalliert, APK-Dateien gelöscht, WLAN wieder aktiviert,
  stabile App `de.wiesbadensurvivors.ws2` unangetastet.

## Headless-Sieg-Proof mit Medaillenvergabe (P5, 18. Dezember 2026, `p5-victory-medal/`)

- **Anlass:** P5 war bisher nur über Formeltests und einen Headless-Lauf mit
  Niederlage belegt. Der bestehende Victory-Proof `victory_quick` prüft jetzt
  im Victory-Zweig zusätzlich die vergebene und gespeicherte Arena-Medaille
  (`ArenaMedals[ArenaId] == MedalForClear(ThreatTier)`) im laufenden Profil
  und im neu geladenen Slot `WS2Profile`; bei Abweichung endet er mit
  `victory_medal_not_awarded_or_persisted`.
- **Lauf:** frisches `-UserDir`, `L_Arena?autostart=1?arena=kurpark?hero=leonidas
  -game -NullRHI ... -ws2arena=kurpark -ws2hero=leonidas -ws2noboss=1
  -ws2wavecap=1 -ws2wavequeue=16 -ws2fast=40 -ws2noevents -ws2threat=1
  -ws2runoutcomeproof=victory_quick` (vollständige Zeile in `keylines.txt` und
  `save_slot_listing.txt`); Prozess nach `PASS` per Timeout beendet (Exit 124,
  wie bei früheren Proofs).
- **Beobachtete Belege:** `PROFILE loaded ... runs=0`; `RUN THREAT tier=1
  name=SCHWER hp=1.35 dmg=1.20 speed=1.05 xp=+10% material=+15%`;
  `Wave 20 start: 9.0s, 16 enemies queued, bossWave=0`;
  `RUN OUTCOME run=1 outcome=victory wave=20 kills=7 level=2 players=1
  materials=93`; `ARENA COMPLETE arena=kurpark after wave 20`;
  `PROFILE saved: ... bestWave=20 bestKills=7 runs=1 ... backup=
  WS2ProfileBackup-20261218-161449 threat=1 mastery=Leonidas masteryXp=157
  medals=2`; `RUN OUTCOME PROOF FINISHED ... cleared=1 medal=2`;
  `RUN OUTCOME PROOF HELD ... arena=kurpark threat=1 medal=2 expectedMedal=2
  savedMedal=2 medals=2 storedBest=20`; `VICTORY_REPORTS ... complete=1`;
  `RESULT mode=victory_quick result=PASS reason=
  terminal_held_and_clean_run_restarted ... medal=2`.
- **Dateien:** `keylines.txt` (extrahiert), `headless_victory_medal.log`
  (vollständiges Engine-Log), `headless_victory_medal.trace.log`,
  `arena_kurpark.json` (`"complete": true`, `"waves": 20`),
  `slice_result.json` (`"sliceComplete": true`, `"wavesCompleted": 20`),
  `save_slot_listing.txt` (Slot `WS2Profile.sav` und Backup
  `WS2ProfileBackup-20261218-161449.sav`), `save_strings.txt`
  (`ArenaMedals`/`kurpark`, `bArenaCleared`, `HeroMasteryXp`/`Leonidas`),
  `editor_build.log`.
- **Build:** `release_build.py --version 1.1.43 --step editor` → `PASS
  editor`, `RELEASE_BUILD_OK`, Exit 0. Ein latenter Unity-Namenskonflikt
  (`Labels` in `WS2StatusGlyphs.cpp` gegen `WS2VideoOptions.cpp`/
  `WS2VideoOptionsTest.cpp`) wurde dafür minimal behoben
  (`StatusGlyphLabels`).
- **Zusatzprüfungen:** Automation `WS2.Progression.MasteryAndThreat` → 1/1
  `Result={Success}`, Exit 0 (`automation_mastery_keylines.log`); Python
  `Ran 246 tests ... OK (skipped=1)` (`python_tests.log`);
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`
  (`weapon_balance.log`); `--check-docs` → `DOC_ARTIFACTS_OK`
  (`docs_check.log`); `git diff --check` Exit 0 (`diff_check.log`).
- **Grenze:** `-NullRHI` hat keinen Viewport, daher fällt die
  Kamera-Verzögerung beim Spawnen weg; die Proof-Welle nutzt deshalb die
  vorhandenen Mess-Schalter `-ws2noevents` und `-ws2wavequeue=16`. Der Sieg
  läuft weiterhin durch den echten Pfad `FinishRun(Victory)` →
  `CommitProfile` → Save/Backup; die Sichtprüfung der Optionskarte bleibt
  offen.

## Grenzen

- Kein zweiter PC für LAN/Kick, kein dauerhaft gehosteter Relay-Dienst,
  keine Hörabnahme, keine neuen Screenshots des Shops oder der
  Ereignis-Toasts. Physisches Android-Telefon und Windows-PC wurden nur für
  den Live-Zwei-Netz-Test genutzt; Touch-/Audio-Abnahme bleibt offen.
- Punkt 2 ist im Spiel verdrahtet (Lobby-Schaltfläche `INTERNET-PARTIE ÜBER
  RELAY`, `RELAY-SERVER`, `RELAY ÖFFENTLICH`, Status, Join per Code/Link,
  Wartelobby- und Optionsanzeige, Fehler-/Trennhinweise, LAN/Offline-Rückfall)
  und per In-Process-Loopback-Automation belegt. Die Live-Läufe über zwei
  getrennte Netze bestätigten Beitritt per Code (`FCXFQJ`), Join per
  angezeigtem öffentlichem Link (`B3ZASU`), Wartelobby, Bereit/Start,
  Spielstart, Ergebnis auf beiden Geräten, Gaststeuerung (Bewegung, Feuern,
  Fähigkeit, Ausweichen kommt am Host an) und die Optionskarte
  `INTERNET-COOP`. Externe Abnahme bleibt offen für: dauerhaft gehosteten
  öffentlichen Relay und längere Spielzeit (die Live-Läufe endeten nach ca.
  10–13 s mit Niederlage in Welle 1).
- Punkt 4 nutzt vorhandene Gegnermodelle; Bossphasen waren bereits
  datengetrieben vorhanden und wurden nicht erweitert.

## Abschluss 18.12.2026

Alle Punkte 1–11 sind geschlossen. Abschlussbelege (sichtbares Boss-HUD und
Schildfeedback, Optionskarte Desktop/Touch, Shop-Layout, LAN-Kick im
Zwei-Prozess-Loopback, Gerätewechsel Spielstand, Hardware-Benchmark RTX 5070,
Audio, Android-Emulatorstart, Layout-Screenshot-Test und CI-Anbindung):
[Docs/evidence/remaining-points-closure-20261218/INDEX.md](../remaining-points-closure-20261218/INDEX.md).
