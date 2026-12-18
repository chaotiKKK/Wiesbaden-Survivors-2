# Kleiner Windows-Relay-Server für Multiplayer (18. Dezember 2026)

Ein eigenständiger UDP-Relay-Server für Windows, der auf einem Rechner mit
Internetverbindung läuft, sich möglichst selbst konfiguriert und Hosts/Gäste
des bestehenden WS2-Relay-Protokolls verwaltet. Keine Änderung an Tag
`v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen; das Spiel
selbst wurde nicht geändert.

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
- `Tools/test_ws2_relay_server.py` – 28 Tests (Konfiguration, Firewall-Mock,
  UPnP-XML/SOAP-Mock, Adressen, Raum-/Gastverwaltung).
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
  (`api.ipify.org`, `ifconfig.me/ip`, `icanhazip.com`; nur öffentliche IPv4).
  `--public-host <IP/Hostname>` überschreibt beides.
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
  Game-Config-Ergebnissen, Räumen und Zählern.

## Schalter

| Schalter | Wirkung |
| --- | --- |
| `--port N` | UDP-Port, Standard `7780`, `0` = freier Port |
| `--bind ADRESSE` | Bind-Adresse, Standard `0.0.0.0` |
| `--lease SEKUNDEN` | Raum-/Client-Timeout, Standard `120` |
| `--public-host HOST` | Öffentliche IP/Name für Link und Konfiguration erzwingen |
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
  nicht die Router-Freigabe.
- Auf IPv6-only-Anschlüssen ohne öffentliche IPv4 oder hinter CGNAT liefert
  die IPv4-Echo-Abfrage keine Adresse; dann bleibt `RelayPublicServer` leer
  bzw. `--public-host` muss gesetzt werden. Der Build-Rechner lieferte bei der
  Prüfung nur IPv6-Echos; der Proof nutzte deshalb `--public-host 203.0.113.50`.
- Firewall-, UAC-, UPnP- und Router-Aktionen wurden mit Mocks/Unit-Tests
  geprüft, nicht auf einem echten Router live freigeschaltet. Der Server nennt
  bei Fehlern den manuellen Firewall-Befehl und prüft die Portfreigabe.
- Relay-Daten sind unverschlüsseltes UDP und werden unverändert
  weitergeleitet; Zugangsschutz ist der 6-stellige Raumcode. Nur für private
  kleine Runden gedacht.
- Die EXE ist ein lokales Build-Ergebnis (ca. 9,8 MiB, Einzeldatei) und wird
  nicht eingecheckt. Neu bauen:
  `python Tools/build_relay_server_windows.py` (benötigt PyInstaller).
- Der Windows-Editor-Build des Spiels ist für diese Serveraufgabe nicht
  erforderlich; Protokoll und Spielcode blieben unverändert.

## Tests und Belege

- `python Tools/test_ws2_relay_server.py` – 28 Tests OK.
- `python Tools/test_ws2_relay.py` – 4 Tests OK.
- Gepackte EXE: Smoke-Lauf, Host/Gast-Datenrundlauf über
  `RelayHostProxy`/`RelayClientProxy` (Code `ABC234`, je 17 Bytes in beide
  Richtungen, Status `room_count=1 guest_count=1`, Exit 0) und
  Auto-Konfiguration einer Temp-`GameUserSettings.ini` inkl. Backup.
- Belege: [Docs/evidence/relay-server-20261218/INDEX.md](evidence/relay-server-20261218/INDEX.md).
