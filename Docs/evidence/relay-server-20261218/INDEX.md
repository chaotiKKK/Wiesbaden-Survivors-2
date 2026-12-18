# Belege: Windows-Relay-Server (18. Dezember 2026)

Aufgabe: kleiner Windows-Multiplayer-Server, der auf einem Rechner mit
Internetverbindung läuft, sich selbst konfiguriert, Clients verbindet und
Räume/Verbindungen verwaltet. Keine Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43`, veröffentlichten Paketen oder Spielcode; keine
Binärdatei im Repo.

## Nachtrag: Live-Prüfung (18. Dezember 2026)

Die später auf einem echten Windows-PC durchgeführte Live-Prüfung
(Firewall/UAC, UPnP-Suche, öffentliche IPv4, Host/Gast über zwei Netze) sowie
die dabei behobenen Fehler stehen in
[Docs/evidence/relay-live-20261218/INDEX.md](../relay-live-20261218/INDEX.md).
Die Angaben unten beschreiben den früheren Mock-/Loopback-Stand (28 Tests).

## Ergebnis

- `Tools/ws2_relay_server.py` (neu): UDP-Relay mit Auto-Konfiguration
  (Firewall, UPnP, öffentliche IPv4, `GameUserSettings.ini` mit Backup,
  Einladungslink/Zwischenablage, JSON-Status).
- `Tools/ws2_relay.py`: `RelayServer` verwaltet Räume, Host-/Gast-Leases,
  Gast-Aufräumen (`WS2ERR host`), Events und Statistiken; Protokoll
  `WS2REG`/`WS2JOIN`/`WS2REG-OK`/`WS2JOIN-OK`/`WS2ERR` unverändert.
- `Tools/WS2_Relay_Server.cmd` (Start), `Tools/build_relay_server_windows.py`
  (PyInstaller-Build), `Tools/test_ws2_relay_server.py` (28 Tests).
- `Docs/Relay-Server-Windows.md`: Bedienung, Schalter, Host-/Gast-Weg,
  Netzgrenzen.

## Gepackte EXE (`Dist/WS2-Relay-Server/WS2-Relay-Server.exe`)

- Build: `python Tools/build_relay_server_windows.py` → Exit 0,
  `PASS relay server build ... (10206674 bytes)`, PyInstaller 6.22.2,
  Python 3.14.7 (`build_tail.log`; volle Build-Ausgabe in
  `Build/relay_server_build.log`, nicht eingecheckt).
- Smoke (`smoke.log`, `smoke_status.json`): `--bind 127.0.0.1 --port 0
  --run-seconds 1 --no-firewall --no-upnp --no-public-lookup
  --no-configure-game --no-copy-link --status-file ...` → Exit 0,
  UDP-Socket `127.0.0.1:53954`, Status geschrieben, `stopped_at` gesetzt.
- Starthelfer: `exe_help.log` (`WS2-Relay-Server.exe --help` → Exit 0, Usage)
  und `launcher_cmd_run.log` (`Tools\WS2_Relay_Server.cmd` startet die EXE mit
  `--bind 127.0.0.1 --port 0 --run-seconds 1 ...` → Exit 0, `[BEREIT]` und
  `[ENDE]`; `cmd.exe`-Block mit `%ERRORLEVEL%`-Auswertung geprüft).

## Host/Gast-Proof gegen die EXE (`client_*.log`, `client_status.json`)

- EXE mit `--bind 127.0.0.1 --port 0 --lease 30 --public-host 203.0.113.50
  --run-seconds 6 --no-firewall --no-upnp --no-public-lookup
  --no-configure-game --no-copy-link --status-file ...`.
- Echte bestehende Proxies `RelayHostProxy`/`RelayClientProxy` aus
  `Tools/ws2_relay.py` als Host und Gast (Code `ABC234`, UDP-Loopback):
  - `HOST_REGISTERED`, `GUEST_REGISTERED`, Status `room_count=1`,
    `guest_count=1`, `rooms[0].code=ABC234`.
  - Datenrundlauf: Gast→Host 17 Bytes `PROOF guest->host`, Host→Gast 17 Bytes
    `PROOF host->guest` (`guest_packets=1`, `host_packets=1`,
    `guest_bytes=17`, `host_bytes=17`).
  - Konsole: `[HOST] Raum ABC234 registriert ...`,
    `[LINK] ws2-relay://ABC234@203.0.113.50:52135`,
    `[CLIENT] Gast beigetreten ...`, `[CLIENT] Gast getrennt ...
    (Grund: shutdown, verbleibend: 0)`, Exit 0.
  - Endstatus nach Beenden: `room_count=0`, `guest_count=0`,
    `host_registers=1`, `guests_joined=1`, `guests_rejected=0`,
    `control_errors=0`.

## Auto-Konfiguration der Spiel-INI (`config_*`)

- EXE mit isolierter `LOCALAPPDATA`, isoliertem Arbeitsverzeichnis,
  `--public-host 203.0.113.50` und `--game-config <Temp-GameUserSettings.ini>`
  (keine echte Spielkonfiguration geändert).
- Vorher: `RelayServer=old:1111`, `RelayPublicServer=old-public:2222`.
  Nachher (`config_GameUserSettings_after.ini`, CRLF erhalten):
  `RelayServer=127.0.0.1:53837`, `RelayPublicServer=203.0.113.50:53837`.
  Backup (`config_GameUserSettings_backup.ini`) enthält den alten Stand.
  Status: `updated=true`, `created=false`, `backup` gesetzt.

## Automatisierte Prüfungen

- `test_ws2_relay_server.log`: `python Tools/test_ws2_relay_server.py -v` →
  28 Tests OK (INI-Update/Backup/Erkennung, LAN-/Public-IP, HTTPS-Fallback,
  Firewall present/added/UAC/failed/disabled, UPnP-XML/SOAP/Setup/Refresh/
  Cleanup/Fehler, Raum-Events/Status/Roundtrip, Host-Ersetzen mit
  `WS2ERR host`, Lease-Ablauf).
- `test_ws2_relay.log`: `python Tools/test_ws2_relay.py -v` → 4 Tests OK.
- `python_tests.log`: `python -m unittest discover -s Tools -p "test_*.py"` →
  **274 Tests OK (skipped=1)**, Exit 0 (vorher 246; +28 neue Servertests).
- `weapon_balance.log`: `PASS 48 weapons, 240 tiers`.
- `docs_check.log`: `DOC_ARTIFACTS_OK` (Exit 0).
- `diff_check.log`: `git diff --check` Exit 0 (nur CRLF-Hinweis).

## Grenzen / nicht live geprüft

- Firewall-Anlage (inkl. UAC) und UPnP-Portfreigabe wurden nur mit Mocks und
  Unit-Tests geprüft, nicht auf einem echten Router freigeschaltet. Die
  echten Kommandos/Skripte werden erzeugt und im Status/Log ausgewiesen.
- Auf dem Build-Rechner lieferten die HTTPS-Echos nur IPv6-Adressen
  (`2a0d:3344:...`), `api.ipify.org` lief in einen Timeout; die IPv4-Prüfung
  verwarf das und meldete folgerichtig keine öffentliche IPv4. Im Proof wurde
  deshalb `--public-host 203.0.113.50` gesetzt. Ein Test mit echter
  öffentlicher IPv4, UPnP-fähigem Router und einem externen Gast steht aus.
- Kein Unreal-Build nötig/ausgeführt: Der Spielcode und das Relay-Protokoll
  blieben unverändert; die bestehenden Python- und Paket-Doku-Prüfungen
  liefen grün.
