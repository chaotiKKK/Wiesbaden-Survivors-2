# Belege: Relay-Server Live-Prüfung (18. Dezember 2026)

Live-Prüfung von `Tools/ws2_relay_server.py` auf dem echten Windows-PC:
Firewall-Regel, UPnP-Portfreigabe, öffentliche IPv4 und ein Host/Gast-Lauf mit
einem Android-Telefon im Mobilfunknetz. Keine Änderung an Spielcode oder den
1.1.45-Paketen; nur Relay-Werkzeug, Tests und Doku.

## Umgebung

- **PC:** Windows, WLAN `192.168.1.100/24`, Gateway `192.168.1.1`
  (HTTP-Titel `Starlink`, `gateway_title_live.txt`), Ethernet `192.168.0.10/24`
  ohne IPv4-Gateway (`ipconfig_live.txt`); öffentliche IPv4 `145.224.83.97`
  (`public_ip_live.txt`).
- **Telefon:** `f030379a` (24117RK2CG), Mobilfunk 1&1, `rmnet_data2`
  `10.33.2.46/30`, WLAN aus, mobile Daten an (`phone_net_cellular_before.txt`,
  `phone_net_cellular_proof.txt`). Sperrbildschirm aktiv
  (`mDreamingLockscreen=true`), daher kein UI-Lauf der Spiel-App, sondern
  Relay-Protokolltest per `adb shell nc`.
- **Relay:** UDP `0.0.0.0:7780`, Host/Gast-Protokoll `WS2REG`/`WS2JOIN`.

## 1. Firewall-Regel (live)

- Beim ersten Lauf fehlte die Regel; der Server legte
  `WS2 Relay Server UDP 7780` per UAC an:
  `initial_status_with_encoding_bug.json` → `firewall.status=added_elevated`.
- `Get-NetFirewallRule` danach (`firewall_rule_live.txt`):
  `Rule=WS2 Relay Server UDP 7780 Enabled=True Direction=Inbound Action=Allow
  Profile=Any Protocol=UDP LocalPort=7780 LocalAddress=Any`.
- LAN-Test vom Telefon im WLAN (`192.168.1.157`) an `192.168.1.100:7780`:
  `WS2REG ABC234` → `WS2REG-OK ABC234`; Server-Log
  (`lan_firewall_test_server.log`):
  `[HOST] Raum ABC234 registriert von 192.168.1.157:38016`.
  Damit ist die Firewall live durchlässig für UDP 7780.

## 2. UPnP-Portfreigabe (live)

- Server-Log (`server_live.log`, auch `initial_probe_with_encoding_bug.log`):
  `[UPnP] Automatische Portweiterleitung nicht aktiv: Kein
  UPnP-Internetgateway gefunden.`
- Eigener SSDP-M-SEARCH-Test (`upnp_ssdp_live.txt`): 0 Antworten an
  `239.255.255.250:1900`, `192.168.1.1:1900` und `192.168.1.1:49152`.
- Gateway `http://192.168.1.1/` ist der Starlink-Router
  (`gateway_title_live.txt`: `<title>Starlink</title>`); Dienste
  `FDResPub=Stopped/Manual`, `SSDPSRV=Running/Manual`,
  `upnphost=Stopped/Manual` (`netcheck_live.txt`).
- Ergebnis: Der Router bietet kein UPnP-IGD; eine echte UPnP-Portfreigabe ist
  auf diesem Anschluss nicht möglich. Der Server erkennt das korrekt. Das
  UPnP-Mapping selbst bleibt durch XML/SOAP-Mock-Tests abgedeckt
  (`test_ws2_relay_server.log`).

## 3. Öffentliche IPv4 (live)

- HTTPS-Echo und Server: `145.224.83.97` (`public_ip_live.txt`,
  `server_live.log`: `[NETZ] Oeffentliche Adresse: …`).
- Direkter Test vom Telefon im Mobilfunk an `145.224.83.97:7780`
  (`direct_cellular_probe.txt`): `WS2JOIN NOPE23` per UDP, Timeout nach 6 s
  (`NC_RC=124`), keine Antwort. Im Server blieb `control_errors=0` und kein
  Eintrag für den Versuch → Starlink-CGNAT blockiert eingehendes UDP auf der
  öffentlichen IPv4; sie ist nur Egress. Kein PC-seitig behebbarer Fehler.

## 4. Host/Gast-Lauf über zwei getrennte Netze

- **Weg:** Da UPnP fehlt, die öffentliche IPv4 per CGNAT nicht erreichbar ist
  und der Pinggy-UDP-Tunnel an diesem Abend nicht aufbaute (`waiting for
  connection`), wurde für den Nachweis ein temporärer Pinggy-Free-TCP-Tunnel
  genutzt: `qultg-2a0d-3344-520e-4610-fcff-3761-82fb-affd.run.pinggy-free.link:34727`
  (`172.105.83.27`, `tunnel_endpoint.txt`, `pinggy_tcp_keylines.log`), lokal
  auf den temporären TCP→UDP-Adapter `127.0.0.1:17781` → Relay
  `127.0.0.1:7780` (`tcp_udp_adapter_harness.py`, `tcp_udp_adapter.log`).
- **Server:** `python Tools/ws2_relay_server.py --run-seconds 300
  --no-configure-game --no-copy-link --public-host
  qultg-2a0d-3344-520e-4610-fcff-3761-82fb-affd.run.pinggy-free.link:34727
  --status-file …` (`server_live.log`). Der externe Port wird korrekt
  übernommen: `public_host` + `public_port=34727` +
  `public_endpoint=…:34727` in `status_live_final.json`, Link
  `[LINK] ws2-relay://TRN234@…run.pinggy-free.link:34727`, kein doppeltes
  `:34727:7780`.
- **Host (PC):** echter `RelayHostProxy` aus `Tools/ws2_relay.py` plus
  UDP-Spiel-Echo-Socket (`host_registers=1`, Raum `TRN234`).
- **Gast (Telefon im Mobilfunk):** `adb shell nc -w 25 <tunnel-host> 34727`
  (`run_live_proof_harness.py`), WLAN aus / `rmnet_data2` `10.33.2.46`
  (`phone_net_cellular_proof.txt`). Ablauf (`live_proof.log`):
  - `WS2JOIN TRN234` → `WS2JOIN-OK TRN234`
  - zweimal `TRACE7 guest->host seq=N cellular=1` → beim Host-Proxy/Spiel-Echo
    empfangen → `ECHO:TRACE7 host->guest seq=N cellular=1` → auf dem Telefon
    empfangen (`proof_ok=True game_packets=2`, zusätzlich `QUIT`).
- **Live-Status während der Sitzung:** `room_count=1`, `guest_count=1`,
  Raum `TRN234` mit Host-/Gast-Endpunkten; Zähler `guest_packets=3`,
  `host_packets=3`, `guest_bytes=74`, `host_bytes=89` (2 Trace-Pakete + `QUIT`).
  Nach Lease-Ende: Raum abgelaufen; Endstatus `status_live_final.json` mit
  denselben Zählern, `rooms_expired=1`.
- **Grenze des Nachweises:** Protokollstrecke mit echtem Relay-Server und
  Host-Proxy; Gast lief per `nc` auf dem Telefon (Sperrbildschirm), nicht in
  der Spiel-App. Der TCP-Tunnel + Adapter ist ein temporärer Testaufbau, keine
  Produktfunktion; der frühere Spiel-UI-Lauf 1.1.44 über Mobilfunk/Pinggy ist
  in `Docs/evidence/remaining-points-20261218/final-e2e-r9/` belegt.

## Gefundene und behobene Fehler

1. **`UnicodeDecodeError` in `_run_powershell_script`:** PowerShell-Ausgabe
   mit cp1252-Byte `0x81` ließ Reader-Threads abstürzen
   (`initial_probe_with_encoding_bug.log`). Fix: `errors="replace"`; Test
   `test_powershell_runner_uses_lossy_decode`; Logs danach ohne Tracebacks.
2. **Doppelter Port bei `--public-host host:port`:** `clean_public_host`
   entfernte den Port nur, wenn er dem lokalen Port entsprach; externer Port
   wurde zu `host:port:port` in Link/Config/Status. Fix:
   `parse_public_endpoint`/`format_endpoint`; Tests für externen Port, IPv6
   und Config-Schreiben; live mit Tunnelport `34727` und EXE-Proof mit
   `relay.example.org:26950` bestätigt.
3. **Veraltete Paketzähler in der Statusdatei:** `--status-file` wurde nur bei
   Raumereignissen geschrieben; Paket-/Bytezähler blieben bis zum nächsten
   Ereignis alt. Fix: Aktualisierung ca. 1×/s in der Server-Schleife; live
   `guest_packets=3 host_packets=3` während der Sitzung und im EXE-Proof
   `guest_packets=1 host_packets=1` vor dem Beenden.
4. **`parse_public_ip` akzeptierte CGNAT/RFC1918:** Jetzt werden
   `100.64.0.0/10`, `10.0.0.0/8`, `172.16.0.0/12`, `192.168.0.0/16`
   verworfen; Test `test_parse_public_ip_rejects_cgnat_and_private`.

## Neu gebaute EXE (`Dist/WS2-Relay-Server/WS2-Relay-Server.exe`)

- Build (`build_relay_exe_tail.txt`): `PASS relay server build … (10206530
  bytes)`, Exit 0; gitignoriert, nicht im Repo.
- Smoke (`exe_smoke.log`, `exe_smoke_status.json`): Exit 0,
  `--port 0` → `port=54112`, `stopped_at` gesetzt.
- Loopback-Proof (`exe_client.log`, `exe_client_status.json`,
  `exe_proof_console.log`, `exe_loopback_proof_harness.py`): echte
  `RelayHostProxy`/`RelayClientProxy`, Code `ABC234`, externer Port
  `relay.example.org:26950` → Link `ws2-relay://ABC234@relay.example.org:26950`,
  Daten 18/19 Bytes in beide Richtungen, Status während des Laufs
  `guest_packets=1 host_packets=1`, nach Beenden `room_count=0`,
  `guest_count=0`, Exit 0.

## Tests und Gates

- `test_ws2_relay_server.log`: **31 Tests OK** (vorher 28; +3 für
  CGNAT/Private, externen Port/Config, PowerShell-Decode).
- `test_ws2_relay.log`: **4 Tests OK**.
- `python_tests.log`: Gesamtsuite `python -m unittest discover -s Tools -p
  "test_*.py"` → **283 Tests OK (`skipped=1`)**, Exit 0.
- `weapon_balance.log`: `python Tools/weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`, Exit 0.
- `docs_check.log`: `python Tools/package_windows_release.py --version 1.1.45
  --check-docs` → `DOC_ARTIFACTS_OK`, Exit 0.
- `android_check.log`: `python Tools/check_android_release.py --version 1.1.45`
  → `ANDROID_ARTIFACT_OK` (Paket unverändert).
- `package_hashes.log`: Windows-ZIP und Android-APK weiterhin mit den
  1.1.45-Größen/Hashes (kein Rebuild nötig, nur Tools/Doku geändert).
- `diff_check.log`: `git diff --check` Exit 0 (nur CRLF-Hinweise).

## Grenzen

- Starlink-CGNAT und fehlendes UPnP-IGD im Router sind Anschlussgrenzen; ohne
  Portweiterleitung/Tunnel ist der Server von außen nicht erreichbar.
- UPnP-Portfreigabe auf einem UPnP-fähigen Router wurde nicht live getestet
  (nur Mock/Unit-Test), weil der vorhandene Router kein UPnP anbietet.
- Zwei-Netz-Lauf: temporärer TCP-Tunnel + lokaler TCP→UDP-Adapter statt
  direktem UDP; Gast per `nc` auf gesperrtem Telefon statt Spiel-App.
- Spielcode und 1.1.45-Pakete blieben unverändert; kein neuer Unreal-Build.
