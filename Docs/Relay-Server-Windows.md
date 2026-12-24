# Kleiner Windows-Relay-Server für Multiplayer (Stand 24. Dezember 2026)

Ein eigenständiger UDP-Relay-Server für Windows, der auf einem Rechner mit
Internetverbindung läuft, sich möglichst selbst konfiguriert und Hosts/Gäste
des bestehenden WS2-Relay-Protokolls verwaltet.

**Standard-Relay (24. Dezember 2026):** Leere Felder `RELAY-SERVER` und
`RELAY ÖFFENTLICH` wählen den voreingestellten Standard-Relay
`relay.wiesbaden-survivors2.de:26950` (zentral in
`Source/WS2Core/Public/WS2NetRelay.h`). Host und Gast tauschen dann nur den
6-stelligen Code (oder Link) aus. Eigener Relay und LAN bleiben auswählbare
Rückfälle. Der Standard-Endpunkt ist ein konfigurierbarer Name; ein dauerhaft
öffentlich erreichbarer Server unter diesem Namen wird vom Betreiber
bereitgestellt und ist nicht Teil dieses Repos. Ohne erreichbaren Server
meldet das Spiel den Fehler und LAN/eigener Relay bleiben verfügbar.

Ursprünglich am 18. Dezember 2026 auf einem echten Windows-PC live geprüft:
Firewall, UPnP-Suche, öffentliche IPv4 und ein Host/Gast-Protokolllauf mit
einem Android-Telefon im Mobilfunknetz. Kurzfassung und Grenzen stehen unter
[Netzvoraussetzungen und Grenzen](#netzvoraussetzungen-und-grenzen); alle
Rohbelege unter [Docs/evidence/relay-live-20261218/INDEX.md](evidence/relay-live-20261218/INDEX.md).

## Dateien

- `Tools/ws2_relay_server.py` – Server, Auto-Konfiguration, Status/Logs
  (nur Python-Standardbibliothek).
- `Tools/ws2_relay.py` – bestehender Relay-Kern; `RelayServer` verwaltet jetzt
  Räume, Gäste, Zeitüberschreitungen und Statistiken. Protokoll unverändert:
  `WS2REG <CODE>`, `WS2JOIN <CODE>`, `WS2REG-OK`, `WS2JOIN-OK`,
  `WS2ERR unknown|code|host|busy` (`busy` ist eine kompatible Erweiterung:
  alte Clients scheitern sauber mit einer Fehlermeldung).
- `Tools/WS2_Relay_Server.cmd` – Start per Doppelklick: nimmt
  `Dist\WS2-Relay-Server\WS2-Relay-Server.exe`, sonst Python 3.
- `Tools/build_relay_server_windows.py` – baut die Einzeldatei-EXE mit
  PyInstaller nach `Dist/WS2-Relay-Server/WS2-Relay-Server.exe` (gitignoriert,
  keine Binärdatei im Repo).
- `Tools/test_ws2_relay_server.py` – 33 Tests (Konfiguration, Firewall-Mock,
  UPnP-XML/SOAP-Mock, Adressen inkl. CGNAT-/Private-Ausschluss und externem
  Port, PowerShell-Decode, Raum-/Gastverwaltung, Standard-CLI/Defaults und
  Limitvalidierung).
- `Tools/test_ws2_relay.py` – 8 Loopback-Tests des Relay-Kerns (inkl.
  Raum-/Gastlimits, `WS2ERR busy` und Control-Ratelimit).
- `Tools/run_standard_relay_proof.py` – reproduzierbarer Zwei-Prozess-Nachweis
  über den Standardpfad (`--own-relay` prüft den eigenen Relay als Rückfall).

## Start

1. `Tools\WS2_Relay_Server.cmd` doppelklicken oder
   `Dist\WS2-Relay-Server\WS2-Relay-Server.exe` starten. Standard ist UDP-Port
   `26950` auf `0.0.0.0` (Standard-Relay-Port).
2. Der Server gibt `[NETZ]`, `[LIMITS]`, `[FIREWALL]`, `[UPnP]`, `[SPIEL]`
   und die nächsten Schritte aus. Beenden mit `Strg+C` (entfernt die
   UPnP-Portfreigabe wieder).
3. Sobald das Host-Spiel verbindet, erscheinen `[HOST] Raum <CODE> ...` und
   `[LINK] ws2-relay://<CODE>@<öffentliche-adresse>:<port>`. Ein
   Einladungslink wird unter Windows zusätzlich in die Zwischenablage kopiert.

## Standard-Relay im Spiel

- **Voreingestellt:** Ohne Eintrag in `RELAY-SERVER`/`RELAY ÖFFENTLICH`
  (bzw. ohne `RelayServer`/`RelayPublicServer` in `GameUserSettings.ini` und
  ohne `-ws2relay=`/`-ws2relaypublic=`) nutzen Host und Gast den Standard-Relay
  `relay.wiesbaden-survivors2.de:26950`.
- **Host:** `Lobby → Internet-Partie über Relay` startet die Registrierung ohne
  weitere Eingabe. Die Lobby zeigt Code und Link.
- **Gast:** 6-stelligen Code oder vollständigen Link `ws2-relay://<CODE>@…`
  bei `VERBINDEN` eingeben; der Gast nutzt denselben Standard-Endpunkt.
- **Eigener Relay (Rückfall):** `RELAY-SERVER` (Verbindung des Hosts, z.B.
  `127.0.0.1:7780` oder `relay.example.org:7780`) und optional
  `RELAY ÖFFENTLICH` (Adresse im Einladungslink, z.B.
  `203.0.113.5:26950`; leer = `RELAY-SERVER`) füllen oder Startparameter
  `-ws2relay=host:port` und `-ws2relaypublic=host:port` nutzen. Ein eigener
  Relay überschreibt den Standard. Der Lobby-Knopf
  `STANDARD-RELAY VERWENDEN` leert beide Felder wieder.
- **Fehlerverhalten:** Ein ungültiger eigener Relay fällt nicht still auf den
  Standard zurück, sondern meldet den Fehler; `WS2ERR busy` meldet volle
  Räume/Gäste oder Lastschutz mit Hinweis auf späteren Versuch sowie LAN/eigenen
  Relay. LAN, direkte IP und Offline bleiben immer verfügbar.
- **Betrieb:** Den Relay-Server auf UDP `26950` betreiben und per DNS unter
  `relay.wiesbaden-survivors2.de` erreichbar machen (oder Clients mit
  `-ws2standardrelay=host:port` auf einen anderen Endpunkt zeigen lassen).
  Ohne öffentlich erreichbaren Server ist der Standardpfad nicht nutzbar; das
  ist der offene Betriebspunkt, solange kein Host für diesen Namen läuft.

## Was der Server automatisch macht

- **Bindung:** UDP-Socket auf `--bind`/`--port`; `--port 0` wählt einen freien
  Port. Die LAN-Adresse wird über die Route zum Internet ermittelt (Fallback
  Hostname, zuletzt `127.0.0.1`).
- **Windows-Firewall:** prüft die Inbound-UDP-Regel
  `WS2 Relay Server UDP <port>` per PowerShell. Fehlt sie, versucht er sie
  direkt anzulegen; sonst einmalig per UAC (`Start-Process -Verb RunAs`), nur
  für diesen UDP-Port. Schlägt es fehl, nennt er den manuellen Befehl.
- **UPnP-Portfreigabe:** sucht per SSDP ein Internetgateway, liest die
  Gerätebeschreibung, bevorzugt `WANIPConnection` (sonst
  `WANPPPConnection`), liest die externe IPv4 und legt
  `AddPortMapping` UDP `<port>` → LAN-IPv4:`<port>` mit Lease 3600 s an.
  Erneuert alle 1800 s und löscht die Freigabe beim Beenden.
- **Öffentliche Adresse:** zuerst die UPnP-externe IPv4, sonst HTTPS-Echo
  (`api.ipify.org`, `ifconfig.me/ip`, `icanhazip.com`; nur öffentliche IPv4,
  CGNAT `100.64.0.0/10` und RFC1918 werden verworfen).
  `--public-host <IP/Hostname>[:Port]` überschreibt beides; ein abweichender
  Port (z. B. Tunnel `:34727`) wird für Link, Konfiguration und Status
  verwendet und nicht an den lokalen Port angehängt.
- **Spiel-Konfiguration:** aktualisiert lokale `GameUserSettings.ini` in
  `%LOCALAPPDATA%\WiesbadenSurvivors2\Saved\Config\{Windows,WindowsClient,WindowsNoEditor}\`,
  `Saved\Config\WindowsEditor\` (Projekt/Exe-Verzeichnis/aktuelles Verzeichnis)
  sowie optional per `--game-config <Pfad>` (mehrfach möglich). Gesetzt werden
  `[WS2.Network] RelayServer=127.0.0.1:<port>` und
  `RelayPublicServer=<öffentlich>:<port>` (leer, wenn keine öffentliche
  Adresse bekannt ist). Andere Zeilen und CRLF bleiben erhalten; vor der ersten
  Änderung wird einmalig `GameUserSettings.ini.ws2-relay-backup` angelegt.
- **Client-/Raumverwaltung:** pro Raum ein Host (Code → Host-Adresse), pro
  Gast ein eigener Upstream-Socket zum Host (das Spiel sieht je Gast eine
  eigene Quelle). Host- und Gast-Leases laufen nach `--lease` (Standard 120 s)
  ohne Lebenszeichen ab; das Host-Spiel und `RelayHostProxy`/
  `RelayClientProxy` senden regelmäßig `WS2REG`/`WS2JOIN`. Registriert sich ein
  Host mit demselben Code von einer neuen Adresse, werden alte Gäste mit
  `WS2ERR host` getrennt. Beim Beenden erhalten Gäste ebenfalls `WS2ERR host`.
  Abgelaufene Gäste/Räume werden entfernt; Gast-Sendefehler trennen nur den
  betroffenen Gast. Das Spiel liest eingehende Relay-Antworten vor der
  Timeout-Prüfung, damit Lade-Hitches keine bereits angekommene Antwort
  verwerfen.
- **Lastschutz:** Standardlimits sind `--max-rooms 128`,
  `--max-guests-per-room 8`, `--max-guests 512`, `--control-rate 20`
  Steuernachrichten pro Client und Sekunde sowie `--control-burst 40`. Neue
  Räume bei vollem Raumlimit und neue Gäste bei vollem Raum-/Gesamtlimit
  erhalten `WS2ERR busy`; bestehende Host-Heartbeats und Gast-Retries bleiben
  erlaubt. Control-Flooding über dem Burst wird verworfen und gezählt
  (`control_rate_limited`), die Buckets werden nach Leerlauf bereinigt.
- **Status/Logs:** Konsole mit `[HOST]`, `[CLIENT]`, `[RAUM]`, `[ENDE]` sowie
  Ablehnungen bei Limit (`[RAUM]`/`[CLIENT]`); optional `--status-file <json>`
  mit Port, Adressen, Firewall-/UPnP-Status, Game-Config-Ergebnissen, Räumen,
  Limits und Zählern. Die Statusdatei wird im Betrieb etwa einmal pro Sekunde
  aktualisiert, damit auch Paket-/Bytezähler ohne neues Raumereignis aktuell
  bleiben.

## Schalter

| Schalter | Wirkung |
| --- | --- |
| `--port N` | UDP-Port, Standard `26950` (Standard-Relay), `0` = freier Port |
| `--bind ADRESSE` | Bind-Adresse, Standard `0.0.0.0` |
| `--lease SEKUNDEN` | Raum-/Client-Timeout, Standard `120` |
| `--max-rooms N` | Maximale gleichzeitige Räume, Standard `128` |
| `--max-guests-per-room N` | Maximale Gäste pro Raum, Standard `8` |
| `--max-guests N` | Maximale Gäste insgesamt, Standard `512` |
| `--control-rate N` | Max. Steuernachrichten pro Client/Sekunde, Standard `20` |
| `--control-burst N` | Steuernachrichten-Burst pro Client, Standard `40` |
| `--public-host HOST[:PORT]` | Öffentliche IP/Name (optional Port) für Link und Konfiguration erzwingen |
| `--game-config PFAD` | Zusätzliche `GameUserSettings.ini` (mehrfach) |
| `--no-firewall` | Firewall-Regel nicht anlegen |
| `--no-upnp` | Keine UPnP-Portfreigabe versuchen |
| `--no-public-lookup` | Keine öffentliche IP per HTTPS abfragen |
| `--no-configure-game` | Keine `GameUserSettings.ini` ändern |
| `--no-copy-link` | Link nicht in die Zwischenablage kopieren |
| `--run-seconds N` | Nach N Sekunden beenden (0 = bis `Strg+C`) |
| `--status-file PFAD` | JSON-Statusdatei schreiben |

## Host und Gäste verbinden

- **Standard-Relay (ohne Einrichtung):** Server unter dem Standard-Endpunkt
  betreiben; im Spiel `Lobby → Internet-Partie über Relay` starten, Gast gibt
  nur den 6-stelligen Code oder Link ein. Beide Felder bleiben leer.
- **Host-Spiel auf dem Server-PC (eigener Relay):** Server starten; die lokale
  `GameUserSettings.ini` zeigt auf `127.0.0.1:<port>`. Das überschreibt den
  Standard-Endpunkt bewusst. Alternativ `STANDARD-RELAY VERWENDEN` drücken.
- **Host-Spiel auf einem anderen PC (eigener Relay):** In den Spieleinstellungen
  `RELAY-SERVER` und `RELAY ÖFFENTLICH` auf `<öffentliche-adresse>:<port>`
  setzen (oder Startparameter `-ws2relay=<adresse>:<port>
  -ws2relaypublic=<adresse>:<port>`). Der Relay-Server muss dafür aus dem
  Internet erreichbar sein.
- **Gäste:** Link `ws2-relay://<CODE>@<adresse>:<port>` im Feld `VERBINDEN`
  einfügen oder Code eintragen. Das Gastspiel nutzt `RelayClientProxy` mit
  den vorhandenen Proxy-Ports; bei Standard-Relay reicht der Code.
- **LAN:** `ONLINE-PARTIE ERÖFFNEN` bzw. `LAN SUCHEN`/Einladungscode bleiben
  unabhängig vom Relay nutzbar.
- **Andere Clients als das Spiel:** `Tools/ws2_relay.py host/join` bleibt
  kompatibel (gleiches Protokoll, gleiche Ports).

## Netzvoraussetzungen und Grenzen

- Der Router muss UDP `<port>` auf den Server-PC weiterleiten. UPnP erledigt
  das automatisch, wenn der Router es erlaubt; sonst Portfreigabe manuell
  einrichten. `--public-host` ändert nur die angezeigte/gespeicherte Adresse,
  nicht die Router-Freigabe; für Tunnel/Portweiterleitungen mit anderem
  externen Port `--public-host <host>:<port>` setzen.
- **Live-Befund Firewall (18.12.2026):** Auf dem echten Windows-PC fehlte die
  Regel zunächst; der Server legte `WS2 Relay Server UDP 7780` per UAC an
  (`status=added_elevated`). `Get-NetFirewallRule` bestätigte danach
  `Enabled=True Direction=Inbound Action=Allow Profile=Any Protocol=UDP
  LocalPort=7780 LocalAddress=Any`. Ein Test vom Telefon im WLAN
  (`192.168.1.157`) an `192.168.1.100:7780` erhielt `WS2REG-OK ABC234`, im
  Server-Log `[HOST] Raum ABC234 registriert von 192.168.1.157:38016`.
  Firewall und UAC funktionieren also live, nicht nur im Mock.
- **Live-Befund UPnP:** Der Starlink-Router (`192.168.1.1`, HTTP-Titel
  `Starlink`) beantwortet SSDP-M-SEARCH nicht (0 Antworten an Multicast,
  `192.168.1.1:1900` und `:49152`); der Server meldet folgerichtig `Kein
  UPnP-Internetgateway gefunden.` Eine echte UPnP-Portfreigabe war auf diesem
  Router daher nicht möglich; das UPnP-Mapping selbst bleibt nur per
  XML/SOAP-Mock getestet. Bei Routern mit UPnP-IGD legt der Server die
  Freigabe an, erneuert sie alle 1800 s und löscht sie beim Beenden.
- **Live-Befund öffentliche IPv4/CGNAT:** `api.ipify.org` und der Server
  erkannten `145.224.83.97`; ein direkter UDP-Test vom Telefon im Mobilfunk
  (`10.33.2.46`, WLAN aus) an `145.224.83.97:7780` blieb ohne Antwort und der
  Server zählte keinen Fehler – Starlink-CGNAT blockiert eingehendes UDP auf
  der öffentlichen IPv4. Die IPv4 ist nur Egress; ohne Portweiterleitung/Tunnel
  ist der Server von außen nicht erreichbar. Der Server warnt dann mit
  `[NETZ] Router-Portfreigabe pruefen`.
- **Live-Befund Zwei-Netz-Host/Gast:** Da weder UPnP noch direkte öffentliche
  IPv4 verfügbar waren und der Pinggy-UDP-Tunnel am Prüfabend nicht zustande
  kam, lief der Nachweis über einen temporären Pinggy-Free-TCP-Tunnel mit
  lokalem TCP→UDP-Eingangsadapter (nur Testaufbau). Relay-Server mit
  `--public-host <tunnel-host>:34727`, Host = echter `RelayHostProxy` plus
  UDP-Spiel-Echo auf dem PC, Gast = Android-Telefon `f030379a` im Mobilfunk
  per `adb shell nc`. Der Gast erhielt `WS2JOIN-OK TRN234`, zwei
  Nutzdatenpakete liefen in beide Richtungen durch den Relay-Server
  (`guest_packets=3 host_packets=3`, inkl. `QUIT`; live in der Statusdatei
  sichtbar). Das Telefon war gesperrt, daher wurde die Relay-Protokollstrecke
  statt der Spiel-UI getestet; der frühere Spiel-UI-Lauf 1.1.44 über zwei Netze
  bleibt separat belegt.
- Relay-Daten sind unverschlüsseltes UDP und werden unverändert
  weitergeleitet; Zugangsschutz ist der 6-stellige Raumcode. Nur für private
  kleine Runden gedacht.
- Die EXE ist ein lokales Build-Ergebnis (10.206.530 Bytes, Einzeldatei) und
  wird nicht eingecheckt. Neu bauen:
  `python Tools/build_relay_server_windows.py` (benötigt PyInstaller).
- Für die Standard-Relay-Erweiterung wurde der Windows-Editor-Build des
  Spiels gebaut und mit den Netzwerk-, Options- und Layout-Automationstests
  sowie Zwei-Prozess-Proofs geprüft; das Relay-Protokoll (`WS2REG`/`WS2JOIN`)
  blieb kompatibel, nur `WS2ERR busy` kam als Fehlerantwort hinzu.

## Tests und Belege

- **Stand 24. Dezember 2026:** Editor-Build `WiesbadenSurvivors2Editor Win64
  Development` erfolgreich (`Result: Succeeded`, Exit 0).
- `WS2.Network.RelayCode` und `WS2.Network.RelayLoopback` (inkl. Standardpfad-
  Roundtrip) – Success; `Automation RunTests WS2.Network+WS2.Options+WS2.UI.Layout`
  – 24/24 Tests `Result={Success}`, `Automation Test Queue Empty`.
- `python Tools/test_ws2_relay_server.py` – 33 Tests OK.
- `python Tools/test_ws2_relay.py` – 8 Tests OK.
- Python-Gesamtsuite `python -m unittest discover -s Tools -p "test_*.py"` –
  441 Tests OK (`skipped=2`), Exit 0.
- **Standard-Relay-Live-Nachweis (24.12.):**
  `python Tools/run_standard_relay_proof.py` mit leerer Relay-Konfiguration
  und lokalem Relay-Server als Standard-Endpunkt-Override
  (`-ws2standardrelay=127.0.0.1:<port>`). Host registriert über den
  Standardpfad (`standard=1`), Gast tritt nur mit dem 6-stelligen Code bei
  (`standard=1`), beide Prozesse bestehen den Koop-Outcome-Proof
  (`RUN COOP PROOF RESULT ... result=PASS`, `RUN COOP PROOF CLIENT ...
  result=PASS`), Relay weitergeleitet: `guest_packets=1572
  host_packets=1630`. Ergebnis: `result=PASS`, Exit 0; Logs unter
  `Build/standard-relay-proof/`.
- **Eigener Relay als Rückfall (24.12.):**
  `python Tools/run_standard_relay_proof.py --own-relay` mit
  `-ws2relay=127.0.0.1:<port> -ws2relaypublic=127.0.0.1:<port>`:
  `standard=0` auf Host/Gast, Koop-Proof beidseitig PASS,
  `guest_packets=1486 host_packets=1564`, Ergebnis `PASS`; Logs unter
  `Build/own-relay-proof/`.
- **LAN-Regression (24.12.):** Zwei-Prozess-Koop über Loopback
  (`-ws2testhost=1 -port=7793` / `-ws2testjoin=127.0.0.1:7793`):
  `LAN HOST bind` und `LAN JOIN target=127.0.0.1:7793` im Trace, Koop-Proof
  beidseitig PASS; Logs unter `Build/lan-coop-proof/`.
- **Offener Betriebspunkt:** Der obige Standardnachweis nutzt den lokalen
  Relay-Server über den echten Standardauflösungspfad, weil kein dauerhaft
  öffentlich erreichbarer Host für `relay.wiesbaden-survivors2.de` verfügbar
  ist. Für echten Internetbetrieb den Server auf UDP 26950 betreiben und den
  Namen darauf zeigen lassen; bis dahin ist der Standardpfad ohne diesen Host
  nicht erreichbar (eigener Relay und LAN funktionieren nachweislich).

### Frühere Belege (18. Dezember 2026)
- **Live gefundene und behobene Fehler:**
  1. `_run_powershell_script` brach bei nicht-UTF-8-PowerShell-Ausgabe mit
     `UnicodeDecodeError` (`0x81`) ab; jetzt `errors="replace"`.
  2. `--public-host host:port` mit externem Port wurde zu `host:port:port`
     verdoppelt; jetzt `parse_public_endpoint`/`format_endpoint` für Link,
     Status und `GameUserSettings.ini`.
  3. Die Statusdatei aktualisierte Paket-/Bytezähler nur bei Raumereignissen;
     jetzt zusätzlich etwa einmal pro Sekunde.
  4. `parse_public_ip` verwirft jetzt auch CGNAT- und RFC1918-Adressen.
- Gepackte EXE neu gebaut: `PASS relay server build ... (10206530 bytes)`,
  Smoke Exit 0, Loopback-Host/Gast-Proof mit `RelayHostProxy`/
  `RelayClientProxy` Exit 0 (Code `ABC234`, Live-Status `guest_packets=1
  host_packets=1` vor dem Beenden, externer Port `relay.example.org:26950`).
- Belege der Live-Prüfung:
  [Docs/evidence/relay-live-20261218/INDEX.md](evidence/relay-live-20261218/INDEX.md);
  frühere Mock-Belege:
  [Docs/evidence/relay-server-20261218/INDEX.md](evidence/relay-server-20261218/INDEX.md).
