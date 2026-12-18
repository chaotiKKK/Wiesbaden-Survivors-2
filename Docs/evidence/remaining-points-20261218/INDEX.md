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

## Grenzen

- Kein zweiter PC für LAN/Kick, kein gehosteter Relay-Dienst, keine
  Hörabnahme, keine neuen Screenshots der Optionskarten, des Shops oder der
  Ereignis-Toasts. Physisches Android-Telefon und Windows-PC wurden nur für
  den Live-Zwei-Netz-Test genutzt; Touch-/Audio-Abnahme bleibt offen.
- Punkt 2 ist im Spiel verdrahtet (Lobby-Schaltfläche `INTERNET-PARTIE ÜBER
  RELAY`, `RELAY-SERVER`, Status, Join per Code/Link, Wartelobby- und
  Optionsanzeige, Fehler-/Trennhinweise, LAN/Offline-Rückfall) und per
  In-Process-Loopback-Automation belegt. Der Live-Lauf über zwei getrennte
  Netze bestätigte Beitritt per Code, Wartelobby, Bereit/Start, Spielstart
  und Ergebnis auf beiden Geräten. Externe Abnahme bleibt offen für: dauerhaft
  gehosteten öffentlichen Relay, Live-Join per `ws2-relay://`-Link,
  Sichtprüfung der Optionskarte `INTERNET-COOP` und längere Spielzeit.
- Punkt 4 nutzt vorhandene Gegnermodelle; Bossphasen waren bereits
  datengetrieben vorhanden und wurden nicht erweitert.
