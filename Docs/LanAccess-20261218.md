# Koop-Zugang: Einladungscode, QR und LAN-Serverliste (18. Dezember 2026)

## Ziel und Änderung

Punkt 3 der Verbesserungsliste: LAN-Koop einfacher zugänglich machen, ohne
Online-Portfreigabe oder manuelles IP-Suchen. Der bestehende automatische
Wiederverbindungsversuch (inklusive Host-Wechsel) bleibt erhalten.

- **Einladungscode.** `WS2LanInviteCode.h/.cpp` erzeugt einen 14-stelligen Code
  `XXXX-XXXX-XXXX` aus IPv4-Adresse, Port und einer 8-Bit-Prüfsumme
  (Crockford-Base32 ohne `I`, `L`, `O`, `U`, 60 Bit: 4 Bit Version, 32 Bit
  IPv4, 16 Bit Port, 8 Bit CRC-8). `Decode` akzeptiert Kleinbuchstaben,
  Leerzeichen, fehlende Bindestriche, das optionale Präfix `WS2-` sowie
  `O` als `0` und `I`/`L` als `1`. Falsche Prüfsumme, falsche Version oder
  ungültiger Port werden abgelehnt.
- **Host-Anzeige.** Wer eine LAN-Partie eröffnet, sieht in der Wartelobby
  großen Einladungscode, Adresse `IP:7777` und einen QR-Code; der Lobby-Text
  vor dem Start nennt Code und Adresse. Die Wartelobby war schon vorher
  vorhanden und wird jetzt zusätzlich mit diesen Angaben gebaut.
- **QR-Code.** `WS2LanQr.h/.cpp` erzeugt eine echte QR-Matrix (Version 1-L,
  Byte-Modus, 21×21, Maske 0, bis 17 Byte) für den Einladungscode. Der
  Slate-Widget `SWS2LanInviteQr` zeichnet die Matrix mit vier Modulen
  Ruhezone weiß/schwarz in die Wartelobby (Skalierung 104 px Desktop,
  128 px Touch). Kein externer QR-Dienst, keine neue Bibliothek.
  Geprüft wird die Matrix gegen eine Referenz der Python-Bibliothek `qrcode`
  (Byte-Modus, Version 1-L, Maske 0); ein Kamera-Scan ist nicht geprüft.
- **Serverliste.** `LAN SUCHEN` sammelt UDP-7779-Antworten 5 s lang
  (`-ws2listwindow=` 1–30 s) statt nur den ersten Treffer zu nehmen.
  Antworten werden über `WS2LanLobbyRules::ParseDiscoveryReply` geprüft
  (nur vollständige, routbare IPv4+Port; Loopback ungültig), über
  `AddDiscoveredHost` dedupliziert, nach Adresse sortiert und auf sechs
  Einträge begrenzt. Die Lobby zeigt Knöpfe `BEITRETEN IP · Arena`.
  Das bisherige Auto-Beitritts-Verhalten mit `-ws2discover=` bleibt
  unverändert (erster Treffer, 20-s-Fenster, gleiche Trace-Zeilen).
- **Beitritt per Code.** `VERBINDEN` und `-ws2testjoin=` akzeptieren jetzt
  entweder `IP[:Port]`/Hostname wie bisher oder einen Einladungscode.
  `JoinLan` löst den Code zur Adresse auf (`LAN INVITE decoded ...`),
  lehnt einen ungültig aussehenden Code mit Lobby-Hinweis ab und trägt bei
  Erfolg dieselbe Reconnect-Adresse wie bei direkter IP ein. `-ws2join=`
  akzeptiert ebenfalls einen Code.
- **Reconnect.** Der automatische Wiederverbindungsversuch mit Suche nach
  dem Host (auch nach neuem Host/neuer Adresse) bleibt unverändert. Die
  Lobby-Hinweise bei Verbindungsverlust nennen jetzt zusätzlich den
  Einladungscode, damit ein Gast auch ohne gemerkte IP wieder beitreten kann.

## Belege

- Editor-Build: `python Tools/release_build.py --version 1.1.43 --step editor
  --ue-root D:/Epic-Unreal/UE_5.9` → `RELEASE_BUILD_OK` (Exit 0, nur
  bestehende Warnungen, keine neue Warnung aus den geänderten Dateien).
- Automation: 127 `WS2.`-Tests, 127 `Success`, 0 `Fail`/`Error`, Log
  `Build/automation_lan.log`; Auszug
  `Docs/evidence/lanaccess-20261218/automation_tests.txt`.
  Neu: `WS2.Network.LanAccess.InviteCode` (Vektoren, Roundtrip, Groß/Klein,
  optionale Vorsilbe, O/I/L, Prüfsummenfehler, ungültige Eingaben) und
  `WS2.Network.LanAccess.ServerListAndQr` (Antwortparser, Loopback-Ablehnung,
  Dedupe/Sortierung/Kapazität, QR-Matrix gegen Referenz, Längenprüfung).
- Python: `python -m unittest Tools.test_lan_tools -v` → 84 Tests OK;
  `python Tools/test_lan_invite.py` → `LAN_INVITE_ACCESS_OK` mit
  unabhängiger qrcode-Referenz für die 21 QR-Zeilen,
  `Docs/evidence/lanaccess-20261218/qr_reference.txt`.
- Headless-Loopback-Beweis (zwei Prozesse, Editor `-game -nullrhi`,
  Port 27833, nur Loopback):
  `python Tools/run_lan_lobby_proof.py ... --port 27833 --timeout 180
  --invite-code` → `pass: true`, `invite_code_decoded: true`, Code
  `2ZR0-000P-SEER`; Host-Trace `LAN INVITE code=... address=127.0.0.1:27833`,
  Client-Trace `LAN INVITE decoded code=... target=127.0.0.1:27833`, beide
  bestehen Wartelobby/Start-Ablauf (`HOST_WAIT_PASS`, `GUEST_REJECTED`,
  `HOST_START_ACCEPTED`, `HOST_RUN_PASS`, `CLIENT_RUN_PASS`). Der Host baut
  dabei die Wartelobby inklusive QR-Widget und Code-Block. Belege:
  `Docs/evidence/lanaccess-20261218/lobby_invite_code/`,
  `lobby_invite_code_summary.txt`.
- `git diff --check` grün; `python Tools/package_windows_release.py --version
  1.1.43 --check-docs` → `DOC_ARTIFACTS_OK`.
- Gerenderte Sichtprüfung Wartelobby (Editor-Build, WARP, 1280×720, Testhost
  nur Loopback): `Docs/evidence/visual-checks-20261218/lan/lan_waiting_lobby.png`
  zeigt `LAN-WARTELOBBY`, `EINLADUNGSCODE 2ZR0-000H-WRAP`, `ADRESSE
  127.0.0.1:7777`, QR-Code, Spielerliste, Chat und Wartehinweis; Logs
  `UI PROOF QR tag=lan_invite_qr found=1 pos=(772.5,228.3) size=(69.3,69.3)
  viewport=1280x720`, `UI PROOF TEXT tag=lan_invite_code ...
  text="2ZR0-000H-WRAP"`, `LAN PROOF DONE code=2ZR0-000H-WRAP`. Der Lauf
  nutzte `-ws2lanshotproof -ws2testhost=1 -MULTIHOME=127.0.0.1
  -UDPMESSAGING_TRANSPORT_ENABLE=false` ohne echten Broadcast.

## Offene Grenzen

- Kein realer Zwei-Geräte-LAN-Lauf und kein echtes WLAN in dieser Umgebung;
  der Beweis nutzt zwei Prozesse auf einem Rechner über Loopback.
- Serverliste: Parsing, Dedupe, Sortierung und UI-Aufbau sind automatisiert
  belegt, aber es lief kein realer Mehrfach-Host-Broadcast im WLAN. Die
  neue Listen-UI wurde nicht per Screenshot gesichtet oder angeklickt.
- QR-Code: Matrix gegen qrcode-Referenz geprüft; im WARP-Screenshot ist der
  QR-Code sichtbar, aber nicht mit einer Kamera gescannt.
- Reconnect inklusive Host-Wechsel war bereits vorhanden und wurde hier
  nicht neu auf zwei echten Geräten durchgespielt; die Code-Auflösung und der
  Join sind über Automation und Loopback belegt, die Auto-Suchpfade und
  Trace-Formate bleiben unverändert.
- Tag `v1.1.43`, `Dist/Release-1.1.43` und die veröffentlichten Pakete
  bleiben unberührt.
