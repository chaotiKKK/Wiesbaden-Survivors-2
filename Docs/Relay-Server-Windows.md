# Kleiner Windows-Relay-Server für Multiplayer (18. Dezember 2026)

Ein eigenständiger UDP-Relay-Server für Windows, der auf einem Rechner mit
Internetverbindung läuft, sich möglichst selbst konfiguriert und Hosts/Gäste
des bestehenden WS2-Relay-Protokolls verwaltet. Keine Änderung an Tag
`v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen; das Spiel
selbst wurde nicht geändert.

Am 18. Dezember 2026 auf einem echten Windows-PC live geprüft: Firewall,
UPnP-Suche, öffentliche IPv4 und ein Host/Gast-Protokolllauf mit einem
Android-Telefon im Mobilfunknetz. Kurzfassung und Grenzen stehen unter
[Netzvoraussetzungen und Grenzen](#netzvoraussetzungen-und-grenzen); alle
Rohbelege unter [Docs/evidence/relay-live-20261218/INDEX.md](evidence/relay-live-20261218/INDEX.md).

## Dateien

- `Tools/ws2_relay_server.py` – Server, Auto-Konfiguration, Status/Logs
  (nur Python-Standardbibliothek).
- `Tools/ws2_relay.py` – bestehender Relay-Kern; `RelayServer` verwaltet jetzt
  Räume, Gäste, Zeitüberschreitungen und Statistiken. Protokoll unverändert:
  `WS2REG <CODE>`, `WS2JOIN <CODE>`, `WS2REG-OK`, `WS2JOIN-OK`,
  `WS2ERR unknown|code|host`.
- `Tools/WS2_Relay_Server.cmd` – Start per Doppelklick: nimmt
  `Dist\WS2-Relay-Server\WS2-Relay-Server.exe`, sonst Python 3.
- `Tools/build_relay_server_windows.py` – baut die Einzeldatei-EXE mit
  PyInstaller nach `Dist/WS2-Relay-Server/WS2-Relay-Server.exe` (gitignoriert,
  keine Binärdatei im Repo).
- `Tools/test_ws2_relay_server.py` – 31 Tests (Konfiguration, Firewall-Mock,
  UPnP-XML/SOAP-Mock, Adressen inkl. CGNAT-/Private-Ausschluss und externem
  Port, PowerShell-Decode, Raum-/Gastverwaltung).
- `Tools/test_ws2_relay.py` – 4 Loopback-Tests des Relay-Kerns.

## Start

1. `Tools\WS2_Relay_Server.cmd` doppelklicken oder
   `Dist\WS2-Relay-Server\WS2-Relay-Server.exe` starten. Standard ist UDP-Port
   `7780` auf `0.0.0.0`.
2. Der Server gibt `[NETZ]`, `[FIREWALL]`, `[UPnP]`, `[SPIEL]` und die
   nächsten Schritte aus. Beenden mit `Strg+C` (entfernt die
   UPnP-Portfreigabe wieder).
3. Sobald das Host-Spiel verbindet, erscheinen `[HOST] Raum <CODE> ...` und
   `[LINK] ws2-relay://<CODE>@<öffentliche-adresse>:<port>`. Ein
   Einladungslink wird unter Windows zusätzlich in die Zwischenablage kopiert.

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
- **Status/Logs:** Konsole mit `[HOST]`, `[CLIENT]`, `[RAUM]`, `[ENDE]`;
  optional `--status-file <json>` mit Port, Adressen, Firewall-/UPnP-Status,
  Game-Config-Ergebnissen, Räumen und Zählern. Die Statusdatei wird im Betrieb
  etwa einmal pro Sekunde aktualisiert, damit auch Paket-/Bytezähler ohne
  neues Raumereignis aktuell bleiben.

## Schalter

| Schalter | Wirkung |
| --- | --- |
| `--port N` | UDP-Port, Standard `7780`, `0` = freier Port |
| `--bind ADRESSE` | Bind-Adresse, Standard `0.0.0.0` |
| `--lease SEKUNDEN` | Raum-/Client-Timeout, Standard `120` |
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

- **Host-Spiel auf dem Server-PC:** Server starten; die lokale
  `GameUserSettings.ini` zeigt bereits auf `127.0.0.1:<port>`. Im Spiel
  `Lobby → Internet-Partie über Relay` starten. Der Server zeigt Code und Link.
- **Host-Spiel auf einem anderen PC:** In den Spieleinstellungen
  `RELAY-SERVER` und `RELAY ÖFFENTLICH` auf `<öffentliche-adresse>:<port>`
  setzen (oder Startparameter `-ws2relay=<adresse>:<port>
  -ws2relaypublic=<adresse>:<port>`). Der Relay-Server muss dafür aus dem
  Internet erreichbar sein.
- **Gäste:** Link `ws2-relay://<CODE>@<adresse>:<port>` im Feld `VERBINDEN`
  einfügen oder Code eintragen. Das Gastspiel nutzt `RelayClientProxy` mit
  den vorhandenen Proxy-Ports.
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
- Der Windows-Editor-Build des Spiels ist für diese Serveraufgabe nicht
  erforderlich; Protokoll und Spielcode blieben unverändert.

## Tests und Belege

- `python Tools/test_ws2_relay_server.py` – 31 Tests OK.
- `python Tools/test_ws2_relay.py` – 4 Tests OK.
- Python-Gesamtsuite `python -m unittest discover -s Tools -p "test_*.py"` –
  283 Tests OK (`skipped=1`), Exit 0.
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
