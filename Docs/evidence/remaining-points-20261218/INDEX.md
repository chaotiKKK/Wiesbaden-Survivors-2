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
  → 3 `Success`, 0 `Fail`, Exit 0. `RelayLoopback` belegt mit In-Process-
  Test-Relay: Host-Registrierung, Gast-Join, Datenrundlauf Gast→Host→Gast,
  unbekannter Code (`WS2ERR unknown` → Fehlermeldung), nicht erreichbarer
  Relay (Timeout), ungültige Relay-Adresse und Relay-Verlust mit lokalem
  Rückfall (`IsRelayLost`/`IsLinkLost`).
- `automation_focused_suite.log`: fokussierter Lauf der neuen Tests
  `WS2.Profile.BackupAndTransfer+WS2.UI.Shop.BuildGuide+
  WS2.UI.Layout.Viewports+WS2.Options.Diagnostics+WS2.Input.Touch+
  WS2.Network.LanComfort` → 11 `Success`, 0 `Fail`, Exit 0.
- `python_tests.log`: `python -m unittest discover -s Tools -p "test_*.py"` →
  `Ran 246 tests ... OK (skipped=1)` (vorher 242; +4 Relay-Loopback-Tests aus
  `Tools/test_ws2_relay.py`).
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

## Grenzen

- Kein physisches Touch-/Android-Gerät, keine Hardware-GPU (nur WARP/Headless),
  kein zweiter PC für LAN/Kick, kein echtes Zwei-Netz-Internet, kein
  gehosteter Relay-Dienst, keine Hörabnahme, keine neuen Screenshots der
  Optionskarten, des Shops, der Lobby oder der Ereignis-Toasts.
- Punkt 2 ist im Spiel verdrahtet (Lobby-Schaltfläche `INTERNET-PARTIE ÜBER
  RELAY`, `RELAY-SERVER`, Status, Join per Code/Link, Wartelobby- und
  Optionsanzeige, Fehler-/Trennhinweise, LAN/Offline-Rückfall) und per
  In-Process-Loopback-Automation belegt. Externe Abnahme: kein gehosteter
  Relay, kein echtes Zwei-Netz-Internet, keine Sichtprüfung der neuen UI-Zeilen.
- Punkt 4 nutzt vorhandene Gegnermodelle; Bossphasen waren bereits
  datengetrieben vorhanden und wurden nicht erweitert.
