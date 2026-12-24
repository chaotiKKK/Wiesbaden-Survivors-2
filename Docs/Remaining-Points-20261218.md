# Restliche Verbesserungspunkte (18. Dezember 2026)

Stand: **abgeschlossen** am 18.12.2026 auf Basis 1.1.43. Alle Punkte 1–11
sind umgesetzt und geprüft; es gibt keine offenen Punkte mehr. Keine Änderung
an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen; keine
neuen Binär-Assets. Punkte 3 (Endlos/Täglich) und 6 (Boss-Telegramme,
gebündelte Schadenszahlen, Offscreen-Pfeile) waren bereits erledigt
(`89fccf5`). Belege: [Docs/evidence/remaining-points-closure-20261218/INDEX.md](evidence/remaining-points-closure-20261218/INDEX.md),
[Docs/evidence/remaining-points-20261218/INDEX.md](evidence/remaining-points-20261218/INDEX.md)
und [Docs/evidence/boss-phase-abilities-20261218/INDEX.md](evidence/boss-phase-abilities-20261218/INDEX.md).

> **Nachtrag 22.12.2026:** Zusätzlich ist Punkt 1 der neuen Ausbaurangfolge
> (einheitliche Gefahrensprache für alle Gegnerangriffe) umgesetzt und belegt:
> [Docs/Gefahrensprache-20261222.md](Gefahrensprache-20261222.md).
>
> **Nachtrag 22.12.2026 (Punkt 2):** Auch Punkt 2 der Ausbaurangfolge
> (Boss-Signaturen: eigener Auftritt, eigenes Emblem, eigene Akzentfarbe,
> eigener Klang und eigenes Bewegungs-/Körpermuster je Boss, ohne
> Balanceänderung) ist umgesetzt und belegt:
> [Docs/Boss-Signaturen-20261222.md](Boss-Signaturen-20261222.md).
>
> **Nachtrag 22.12.2026 (Punkt 3):** Auch Punkt 3 der Ausbaurangfolge
> (Fusion/Waffenstufen fühlbar: Banner, dauerhafte Abzeichen, Welt-Cues mit
> Stufen-/Rezept-Emblem, eigene Klänge und Haptik, Koop-Replikation,
> „Weniger Blitze“-Dämpfung; ohne Balance- oder Datenänderung) ist umgesetzt
> und belegt: [Docs/Fusion-Waffenstufen-20261222.md](Fusion-Waffenstufen-20261222.md).
> Offen bleiben die Punkte 5 (Arena-Atmosphäre) und
> 6 (Fortschritt sichtbar abschließen).
>
> **Nachtrag 22.12.2026 (Punkt 4):** Auch Punkt 4 der Ausbaurangfolge
> (Koop-Signale: acht Aktionen/Zustände mit HUD-Banner, Partyleiste,
> Welt-Cues, Randpfeil, eigenen Klängen, Replikation und
> „Weniger Blitze“-Dämpfung; ausgelöst über die echten Spielpfade, ohne
> Balance- oder Datenänderung) ist umgesetzt und belegt:
> [Docs/Koop-Signale-20261222.md](Koop-Signale-20261222.md).
> Offen bleiben die Punkte 5 (Arena-Atmosphäre) und 6 (Fortschritt sichtbar
> abschließen).

> **Nachtrag 22.12.2026 (Punkt 5):** Auch Punkt 5 der Ausbaurangfolge
> (Arena-Atmosphäre: sieben eigenständige Moods aus Label, Tagline, Akzent,
> Wolken-Tönung, eigenem Welt-Motiv, Intro-Karte, Lobby-Zeile und Klang,
> repliziert und über „Weniger Blitze“ gedämpft; ohne Balance- oder
> Datenänderung) ist umgesetzt und belegt:
> [Docs/Arena-Atmosphaere-20261222.md](Arena-Atmosphaere-20261222.md).
> Offen bleibt nur Punkt 6 (Fortschritt sichtbar abschließen).

> **Nachtrag 22.12.2026 (Punkt 6):** Auch Punkt 6 der Ausbaurangfolge
> (Fortschritt sichtbar abschließen: gemeinsamer Wellenfortschritt mit
> Boss-Meilensteinen, Fortschrittsbalken und Track-Zeile in der Wellenkarte,
> erweitertes Ergebnisbild mit Profil-Level vorher → nachher,
> Meisterschafts-XP, neuer Bestwelle/Tagesrekord, neu freigeschalteten Arenen
> und Arena-Medaille, repliziert über `AWS2GameState` und ausgelöst über
> `StartRun`, `OnWaveCleared`, `FinishRun` und `BuildHudState`; ohne Balance-
> oder Datenänderung) ist umgesetzt und belegt:
> [Docs/Rundenfortschritt-20261222.md](Rundenfortschritt-20261222.md).
> Die zuvor offenen Verifikationslücken sind geschlossen:
> `WS2.Progress.RestartFinishedRun` beendet einen echten Lauf und startet ihn
> über `RestartFinishedRun` neu (alle Fortschritts-/Bilanzfelder, Ziel 20,
> Welle 1, NetState/HUD und Replikationsregistrierung geprüft);
> `WS2.Progress.SoloResume` lädt einen Checkpoint über den echten
> `StartRun`-→-`RestoreSoloCheckpoint`-Pfad (`WavesCleared = NextWave - 1`,
> inklusive Randfall `NextWave = 1 → WavesCleared = 0`, Director/HUD
> konsistent). Beide Tests laufen ohne Disk-Schreibzugriff. Alle Punkte der
> Ausbaurangfolge (1–6) sind umgesetzt; es gibt keine offenen Punkte mehr.

> **Nachtrag 24.12.2026 (Standard-Relay, Platz 1):** Internet-Koop nutzt jetzt
> ohne Eingabe den voreingestellten Standard-Relay
> (`relay.wiesbaden-survivors2.de:26950`, überschreibbar per
> `-ws2standardrelay=host:port`): Host startet `Internet-Partie über Relay`,
> Gast tritt nur mit dem 6-stelligen Code bei. Eigener Relay und LAN bleiben
> auswählbare Rückfälle; der Relay-Server begrenzt Räume/Gäste/Control-Last
> und antwortet bei Überlast mit dem kompatiblen `WS2ERR busy`. Details,
> Nachweise und der offene Betriebspunkt eines öffentlich erreichbaren
> Standard-Hosts stehen in [Docs/Relay-Server-Windows.md](Relay-Server-Windows.md).
>
> **Messung und Nachweise 24.12.2026:** `relay.wiesbaden-survivors2.de` ist
> bei lokalem DNS, `8.8.8.8` und `1.1.1.1` `NXDOMAIN` (`getaddrinfo` →
> `gaierror(11001)`); der frühere Relay `172.104.241.168:26950` verweigert TCP
> (`10061`, 2,141 s) und antwortet nicht per UDP (2,005 s);
> `145.224.83.97:7780` läuft per TCP/UDP in Timeouts (5,006 s / 2,006 s). Ohne
> DNS-/Serverzugang, Deploy-Skripte oder Tunnel-Credentials im Umfeld ist kein
> dauerhaft öffentlicher Standard-Endpunkt herstellbar; die exakte
> Betreiberanforderung (DNS-A-Record auf Server-IPv4, UDP 26950, Relay-EXE mit
> Standardlimits) steht in der Relay-Doku. Die neu gebaute
> `Dist/WS2-Relay-Server/WS2-Relay-Server.exe` (10.207.085 Bytes) besteht den
> Überlast-/Abbruch-Nachweis (`RESULT=PASS`: `WS2ERR busy`, Control-Ratelimit,
> `WS2ERR host` nach Lease-Ablauf, Neustart) über
> `Tools/prove_relay_server_exe.py`; der Lobby-Standardzustand ist mit frischem
> `-UserDir` per `-ws2relaylobbyproof` als `result=PASS` belegt (Knopf
> `STANDARD-RELAY VERWENDEN`, Status mit Standard-Endpunkt, Screenshot
> `Build/relay-lobby-proof/relay_lobby.png`).

## 1. Diagnose und Hardware-Abnahme

- **Umgesetzt:** `WS2Diagnostics` (FPS, Bildzeit, Qualitätsstufe,
  Auto-Qualität, Gerät, Sitzungsstart, letzter Absturz) und Sitzungsmarker
  `Saved/WS2/SessionState.txt`/`LastCrash.txt` (`BeginSession` in `StartPlay`,
  `MarkCleanExit` in `EndPlay`). Optionskarte `DIAGNOSE` mit Livewerten und
  Textkopie der Zusammenfassung.
- **Geprüft:** Automation `WS2.Options.Diagnostics`; Editor-Build.
- **Abschluss 18.12.2026 (Hardware, Audio, QR):** Hardware-Benchmark auf der
  lokalen `NVIDIA GeForce RTX 5070 Laptop GPU` (1920×1080, 220 Gegner, 4
  Qualitätsstufen, je 8 s): Stufen 0–3 alle `meetsTarget=1` mit 195,69 /
  184,18 / 137,33 / 111,89 avg FPS, p95 6,33 / 6,77 / 13,21 / 15,42 ms,
  Empfehlung `EPISCH`; GPU-Temperatur 45,91 → 50,94 °C; `benchmark.json`
  nennt die echte GPU. Audio-Lauf mit realem Audiogerät (`MG248 · AMD High
  Definition Audio Device`, 4 Ausgabegeräte): 106 `AUDIO TRIGGER`-Zeilen, alle
  `channelOpen=1`, `audioDevice=1`, `soundEnabled=1`; Gerätezeit läuft.
  QR-Code der Wartelobby (`lan_waiting_lobby.png`) wurde mit `zxingcpp`
  dekodiert und liefert den geloggten Code `2ZR0-000H-WRAP`. Die Diagnose-
  und Hardware-Belege liegen unter
  `Docs/evidence/remaining-points-closure-20261218/{hw_bench,audio,lan}/`.

## 2. Internet-Koop per Einladungslink oder Code

- **Umgesetzt:** `WS2NetRelay` (reine Helfer für 6-stelligen Code ohne
  verwechselbare Zeichen, `ws2-relay://CODE@host:port`-Link, Endpoint-,
  Reply- und Status-Parsing) mit Automation `WS2.Network.RelayCode`.
  Im Spiel: `WS2RelayTransport` mit `FWS2RelayHostProxy` (bindet lokalen
  Proxy-Port, registriert `WS2REG <CODE>`, leitet pro Gast über einen eigenen
  lokalen Socket an den Spielport weiter) und `FWS2RelayClientProxy` (bindet
  Loopback-Port 7791–7799, sendet `WS2JOIN <CODE>`, leitet den Spielverkehr
  über das Relay); `UWS2RelaySubsystem` hält beide Proxys über Level-Travel
  und liefert Status, Fehler und Hinweise. Verdrahtet in der Lobby:
  Schaltfläche `INTERNET-PARTIE ÜBER RELAY`, Eingabefeld `RELAY-SERVER`
  (Konfig `[WS2.Network] RelayServer` oder `-ws2relay=host:port`), Statuszeile;
  das Feld VERBINDEN akzeptiert 6-stelligen Relay-Code oder
  `ws2-relay://CODE@host:port` und startet den Relay-Join, danach normalen
  Loopback-Join. Wartelobby zeigt Relay-Code, Link und Status; Optionskarte
  `INTERNET-COOP` zeigt Server und Status. Fehlerfälle (ungültiger Server/Code,
  Bind-/Portfehler, Timeout, `WS2ERR unknown/code/host`, Relay-Verlust) werden
  als Hinweis angezeigt; LAN, direkte IP und Offline bleiben als Rückfall
  nutzbar, laufende lokale Verbindungen bleiben bei Relay-Verlust aktiv.
  `Tools/ws2_relay.py` bleibt der eigenständige UDP-Relay-Server
  (Standardbibliothek, keine Spielpaket-Änderung) mit Test
  `Tools/test_ws2_relay.py`.
- **Geprüft:** Automation   `WS2.Network.RelayLoopback`: Loopback-Test mit
  In-Process-Test-Relay (Host-Registrierung, Gast-Join, Datenrundlauf
  Gast→Host→Gast, unbekannter Code `WS2ERR unknown`, nicht erreichbarer
  Relay mit Timeout, ungültige Relay-Adresse, Relay-Verlust mit lokalem
  Rückfall); `WS2.Network.RelayCode` prüft Code, Link, Endpoint, Reply- und
  Status-Helfer; Python-Gesamtsuite und Automation-Gesamtlauf
  187/187 `Success` (Endstand 22.12.2026).
- **Öffentliche Relay-Adresse (Nachtrag 18.12.2026):** Lokale
  Verbindungsadresse und öffentlich angezeigte Adresse sind getrennt:
  `RELAY-SERVER` (`[WS2.Network] RelayServer`, `-ws2relay=host:port`) für
  die Verbindung des Hosts, `RELAY ÖFFENTLICH` (`[WS2.Network]
  RelayPublicServer`, `-ws2relaypublic=host:port`) für Link und Status;
  leer = Fallback auf die lokale Adresse. `udp://` wird akzeptiert und
  gestrippt, Standardport 7780; eine ungültige öffentliche Adresse bricht
  den Host-Start mit klarer Meldung ab. `BuildInviteLink`/`ParseInviteLink`
  validieren Host und Port; `GetHostLink()` nutzt die öffentliche Adresse;
  `GetStatusText` zeigt die öffentliche Adresse und bei Abweichung die
  lokale Verbindung (`Host verbindet über ...`) sowie eine Warnung bei
  Loopback-Link. Der Code-Join nutzt `ConfiguredRelayConnectionServer()`
  (`RELAY-SERVER`, sonst `RELAY ÖFFENTLICH`); die Optionskarte
  `INTERNET-COOP` erklärt beide Felder, Startparameter, `udp://` und
  Link/Code. Diagnose-Marker am Host (`REMOTE INPUT`, `REMOTE MOVE`,
  `REMOTE ACTION fire`, `REMOTE ACTION ability`, `EVADE START/END`, mit
  `-ws2evadetrace=1`) belegen Gast-Eingaben; Tests in
  `WS2NetRelayTest.cpp` erweitert.
- **Live-Nachweis über zwei Netze (18.12.2026):** Host war ein Windows-PC im
  Starlink-WLAN (`192.168.1.100`), Gast ein Android-Telefon im Mobilfunknetz
  (`10.33.2.46`, WLAN aus). Relay war ein lokaler Logging-Relay auf
  `127.0.0.1:7780` (Logik von `Tools/ws2_relay.py`), öffentlich über einen
  temporären Pinggy-Free-UDP-Tunnel (`172.104.241.168:26950`). Host startete
  über die Lobby (`RELAY HOST start code=FCXFQJ relay=127.0.0.1:7780
  proxyPort=7776`, 15:28:14), der Gast trat mit dem Code `FCXFQJ` bei
  (`WS2JOIN`/`WS2JOIN-OK`, Login 15:37:26, `Join succeeded` 15:37:27,
  `PLAYER JOIN slot=1 ... players=2`). Wartelobby: Host `Spieler: 2/4 ·
  0/2 bereit` mit Zeile `localhost-A6075E5A98 · Leonidas · NICHT BEREIT`,
  Telefon `Spieler 2/4`, `Verbindung: schlecht (333 ms)` (später 292 ms),
  Rolle `MITSPIELER`. Nach beidseitig `BEREIT` startete der Host die Partie
  (`RUN START players=2 full=1 arena=kurpark hero=Leonidas ... serial=1`,
  15:42:00); Wellenstart und HUD waren auf beiden Geräten sichtbar. Um
  15:42:10 endete der Lauf ohne Eingaben mit `RUN OUTCOME ... outcome=defeat
  wave=1 kills=3 level=1 players=2 materials=49`; beide Geräte zeigten
  `Runde verloren` (Welle 1, 3 besiegt, Level 1, nächste Arena INNENSTADT),
  der Host mit `Erneut spielen`/`Zum Hauptmenü`, das Telefon mit `Warte auf
  den Gastgeber`/`Zum Hauptmenü`. Relay-Log im Zeitraum 15:37:25–15:43:20:
  90× `WS2JOIN-OK`, 89× `WS2REG-OK`, 7448 Spielpakete des Gasts weitergeleitet.
- **Dabei gefundene und korrigierte Fehler:**
  - `AWS2PlayerController::BeginPlay` rief bei `bNetworkLobbyArrival` für
    `NM_ListenServer`/`NM_Client` `ShowMenu()` auf; zuvor stoppte
    `ShowTitleMenu()` nach dem Level-Travel sofort `Relay->StopHost()` bzw.
    `StopJoin()`. Folge: Relay-Code war registriert, aber die Wartelobby zeigte
    „RELAY nicht aktiv“, und es kamen keine `WS2REG`-Heartbeats. Vor dem Fix
    reproduziert, nach dem Fix im Editor live bestätigt (`RELAY HOST registered
    code=FCXFQJ ...`, `WS2REG`/`WS2REG-OK` alle 4 s).
  - `FWS2RelayClientProxy` wurde nur aus `AWS2PlayerController::Tick` bzw.
    `TickRelaySession` getickt. Nach `NMT_Welcome` lädt der Client die Karte;
    währenddessen existiert kein PlayerController, sodass das wartende
    `NMT_Join` im lokalen Proxy-Socket liegen blieb und der Host nach 60 s
    `Connection TIMED OUT` meldete (zweimal reproduziert: Login 14:18:00,
    Timeout 14:19:00, Relay ohne Spielpakete). Fix: `UWS2RelaySubsystem`
    registriert in `Initialize` einen `FTSTicker` (`TickCore` → `Tick`) und
    entfernt ihn in `Deinitialize`; `Relay->Tick` entfällt in
    `TickRelaySession`. Danach war der Join live erfolgreich.
  - Android-Clang-Build: `TActorIterator<AWS2Crowd>`-Lambda-Schleife in
    `WS2PlayerController.cpp` ersetzt (`-Werror,-Wunreachable-code-loop-
    increment` im Nicht-Unity-Build).
- **Status- und Fehleranzeigen live gesehen:** unbekannter Code `ZZZZZZ` →
  Relay-Log `WS2JOIN ZZZZZZ`/`WS2ERR unknown`, UI „Relay: Kein Host mit diesem
  Code im Relay gefunden. LAN/Offline bleibt verfügbar.“ (früherer QA-Build;
  der finale Code deckt denselben Pfad per Automation ab); mit finalem QA-Build
  nicht auflösbarer Relay-Hostname → „Relay-Adresse nicht auflösbar …“ und
  nicht erreichbarer Relay → „Relay antwortet nicht. Prüfe Relay-Adresse und
  Internetverbindung …“. Host- und Gast-Status in der Wartelobby siehe oben.
- **Live-Nachweis öffentlicher Link (18.12.2026, Code `B3ZASU`):**
  Reproduktion mit altem Build: Host gebunden an `127.0.0.1:7780`, Tunnel
  `172.104.241.168:26950`; Host-Trace `RELAY HOST start code=ATKK6D
  relay=127.0.0.1:7780` und `registered ...
  link=ws2-relay://ATKK6D@127.0.0.1:7780`, Screenshot
  `repro_link_local_small.jpg`. Mit dem neuen Stand startete der Editor-Host
  mit `-ws2relay=127.0.0.1:7780 -ws2relaypublic=172.104.241.168:26950
  -ws2evadetrace=1`: `RELAY HOST start code=B3ZASU relay=127.0.0.1:7780
  public=172.104.241.168:26950 proxyPort=7776`, `RELAY HOST registered
  code=B3ZASU link=ws2-relay://B3ZASU@172.104.241.168:26950` (16:13:00
  lokal). Die Wartelobby zeigte `RELAY-CODE B3ZASU`, Link
  `ws2-relay://B3ZASU@172.104.241.168:26950` und Status `Relay:
  172.104.241.168:26950 · Host bereit (lokal verbunden: 127.0.0.1:7780) ·
  Code B3ZASU · Link ws2-relay://B3ZASU@172.104.241.168:26950`. Der Gast
  (Android-QA-APK `de.wiesbadensurvivors.ws2.qa`, Mobilfunk `10.33.2.46`,
  WLAN aus) gab genau diesen Link im VERBINDEN-Feld ein und trat bei:
  `POSTLOGIN WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ...
  players=2` (16:17:39 lokal); Wartelobby `Spieler 2/4 · 0/2 bereit` auf
  beiden Geräten. Nach beidseitig `BEREIT` startete der Host:
  `RUN START players=2 full=1 arena=kurpark hero=Leonidas ... serial=1`
  (16:19:19 lokal). Drei Läufe endeten mit `RUN OUTCOME run=1/2/3
  outcome=defeat wave=1 kills=4/4/6 level=1 players=2 materials=50/50/52`;
  beide Geräte zeigten `Runde verloren` (Lauf 1: Host `Erneut spielen`/
  `Zum Hauptmenü`, Telefon `Warte auf den Gastgeber`).
- **Gaststeuerung live bestätigt (Lauf 3):** Touch-Joystick nach rechts und
  oben, `A Feuern`, `X Fähigkeit`, `L Ausweichen`; Host-Log/Trace:
  `REMOTE INPUT pawn=WS2PlayerPawn_5 controller=WS2PlayerController_1
  forward=0.00 right=0.03`, `REMOTE MOVE ... distance=61
  pos=V(X=-77.78, Y=139.18, Z=42.00)`, `REMOTE ACTION fire ...
  weapon=loeschwasser`, `REMOTE ACTION ability ... accepted=1`, `EVADE
  START role=AUTH pawn=WS2PlayerPawn_5 owner=remote planned=125.00
  headingX=0.000 headingY=1.000`, `EVADE END role=AUTH ... distance=125.00
  reason=complete`. Telefon-Screenshot `phone_run_controls_alive_small.jpg`
  zeigt den Lauf bei 102/110 LP, Host `host_run_player_moved_small.jpg` die
  Bewegung. Eine Korrektur der Steuerung war nicht nötig; die Marker ergänzen
  nur die Diagnose.
- **Optionskarte `INTERNET-COOP` gesichtet:** Editor-Host-Status `Relay:
  172.104.241.168:26950 · Host verbindet über 127.0.0.1:7780 · lokal/LAN
  aktiv`, Telefon-QA-Status `Relay: nicht eingerichtet (lokal/LAN möglich) ·
  lokal/LAN aktiv`; Text nennt beide Felder, Startparameter `-ws2relay` und
  `-ws2relaypublic`, `udp://` und Link/Code. Screenshots:
  `host_options_internet_coop_small.jpg`,
  `phone_options_internet_coop_small.jpg`. Ungültige öffentliche Adresse wird
  per Automation geprüft (Abbruch mit klarer Meldung).
- **Geprüft nach den Fixes (Nachtrag öffentliche Relay-Adresse):**
  Editor-Build `PASS editor`, `RELEASE_BUILD_OK`, Exit 0
  (`editor_build.log`); Android-QA-APK (`de.wiesbadensurvivors.ws2.qa`,
  Paketname/Anzeigename nur temporär in `AndroidEngine.ini`, danach
  zurückgesetzt) `PASS Android BuildCookRun`, `BUILD SUCCESSFUL`, Exit 0
  (`android_qa_build.log`); Automation `WS2.Network.RelayLoopback+
  WS2.Network.RelayCode+WS2.Network.LanComfort+
  WS2.Movement.BufferedEvadeAndLanInput` → 4/4 `Success`
  (`automation_focused.log`); Python 246 Tests OK (`skipped=1`),
  `weapon_balance.py --check` `PASS 48 weapons, 240 tiers`,
  `package_windows_release.py --check-docs` `DOC_ARTIFACTS_OK`,
  `git diff --check` Exit 0 (nur CRLF-Hinweise).
- **Abschluss-End-to-End-Lauf auf `905307e` (18.12.2026, Code `DWQKF4`):**
  Der Pinggy-Daemon hatte nach dem vorherigen Aufräumen keinen aktiven Tunnel
  (`tunnels: []`); Pinggy wurde neu gestartet. Der Free-Tunnel
  `etvxq-2a0d-3344-520e-4610-4450-be95-ae62-ccbf.run.pinggy-free.link:26950`
  löst per DNS auf dieselbe numerische Adresse `172.104.241.168:26950` auf
  (`endpoint.txt`). Editor-Host mit `-ws2relay=127.0.0.1:7780
  -ws2relaypublic=172.104.241.168:26950 -ws2evadetrace=1`: `RELAY HOST
  start code=DWQKF4 ... public=172.104.241.168:26950`, `RELAY HOST registered
  code=DWQKF4 link=ws2-relay://DWQKF4@172.104.241.168:26950` (16:33:06
  lokal), Wartelobby mit öffentlichem Link. Android-QA-Gast im Mobilfunk
  (`10.33.2.46`, WLAN aus) trat per Link bei: `POSTLOGIN
  WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ... players=2`
  (16:34:53), Wartelobby 2/4 (`Verbindung: schlecht (244 ms)`); beide
  `BEREIT`, Host startete `RUN START players=2 full=1 arena=kurpark
  hero=Leonidas ... serial=1` (16:36:18). Gaststeuerung 16:36:19–21:
  `REMOTE INPUT ... forward=0.00 right=0.02`, `REMOTE MOVE ... distance=61
  pos=V(X=-77.78, Y=138.94, Z=42.00)`, `REMOTE ACTION fire ...
  weapon=loeschwasser`, `REMOTE ACTION ability ... accepted=1`, `EVADE
  START/END role=AUTH ... owner=remote ... distance=125.00
  reason=complete`; `RUN OUTCOME run=1 outcome=defeat wave=1 kills=4 level=1
  players=2 materials=50` (16:36:28), `Runde verloren` auf beiden Geräten,
  Optionskarte auf beiden gesichtet. Relay-Log: 44× `WS2JOIN-OK`, 59×
  `WS2REG-OK`; Pinggy-Statistik 2 Verbindungen, >383 KB. Automation 4/4
  `Success`, Python 246 Tests OK (`skipped=1`), `weapon_balance` PASS,
  `--check-docs` `DOC_ARTIFACTS_OK`, `git diff --check` Exit 0. Belege:
  `Docs/evidence/remaining-points-20261218/final-e2e-r9/`.
- **Grenzen des Live-Nachweises:** Der Lauf nutzte einen
  temporären Pinggy-Free-Tunnel und ein lokales Logging-Relay, keinen dauerhaft
  gehosteten Relay-Dienst. Pinggy kollabiert die Relay-Antworten auf einen
  öffentlichen Endpunkt und rotiert im Free-Tarif den Hostnamen; deshalb
  verband sich der Host bewusst mit `127.0.0.1:7780`, und der Gast nutzte die
  numerische IP `172.104.241.168:26950`. Der angezeigte Link war in diesem
  Aufbau öffentlich nutzbar und der Join per Link live bestätigt; der Join per
  Code war im früheren Lauf (`FCXFQJ`) live bestätigt. Kein dauerhafter
  öffentlicher Relay, keine längere Spielzeit (die Läufe endeten nach ca.
  10–13 s mit Niederlage in Welle 1), kein zweiter PC; Optionskarte und
  Gaststeuerung wurden gesichtet und live bestätigt. Die Gravity-Suche lieferte
  keinen passenden UDP-Relay-Dienst im Katalog.
- **Abschluss 18.12.2026:** Die Relay- und QR-Belege wurden in den
  Abschlusslauf übernommen; der QR-Code der Wartelobby wurde zusätzlich
  maschinell dekodiert (`2ZR0-000H-WRAP` gleich Log-Code). Die LAN- und
  Relay-Funktionen sind durch Automation, Live-Läufe und den neuen
  Lobby-Loopback-Beleg abgedeckt; ein dauerhaft gehosteter Relay bleibt eine
  Betriebs-, keine Code-Offenheit.

## 3. (erledigt, siehe RunModes-Telegraphs-20261218.md)

## 4. Mehr Gegner-, Boss- und Arena-Vielfalt

- **Umgesetzt:** `WS2ArenaEvents` mit drei Bausteinen, die die vorhandenen
  Gegnermodelle und Daten wiederverwenden:
  - **Arena-Ereignisse** auf geraden Wellen (nicht auf Bosswellen):
    `ELITEALARM` (Elite-Pack +10 % XP), `GOLDRAUSCH` (doppelte Materialien),
    `STURM` (+15 % Gegnertempo), `BLUTMOND` (+20 % Schaden, +20 % XP).
    Deterministisch aus Arena, Seed und Welle; Ankündigung als Toast und
    Wellenstatus `WELLE n · EVENT` (HUD zeigt den Zusatz).
  - **Wellenmuster** (`SCHWARM`, `FERNKAMPF`, `PANZER`, `ELITE`, sonst
    `GEMISCHT`) steuern die Gegnerzusammensetzung über Klassenanteile in der
    echten Spawn-Queue: Zielquoten 840 ‰ (SCHWARM), 520 ‰ (FERNKAMPF),
    400 ‰ (PANZER) und 200 ‰ (ELITE) der Welleneinträge; die Restbelegung
    bleibt aus dem normalen Pool, damit die Gegnervielfalt erhalten bleibt.
    Muster laufen auf den Öffnungswellen 2–3 nur für PANZER/FERNKAMPF
    (mindestens 1 freigeschalteter Typ; PANZER W2 auf 410 ‰ und FERNKAMPF
    W3 auf 518 ‰ kalibriert, weil 500 ‰ die Meister-Probe in W3 verfehlt),
    Welle 4 bleibt gemischt, ab Welle 7 laufen ungerade Wellen mit allen
    Klassen (mindestens 2 freigeschaltete Typen, sonst `GEMISCHT`). Die
    Vorschau-Detailzeile nennt den tatsächlichen Mustereffekt
    (`WS2ArenaEvents::PatternSummary`). Temporäre Debug-Schalter für
    Musterwellen und Anteils-Overrides sind restlos entfernt.
  - **Elite-Fähigkeiten** für Elite-Klasse (`elite`, `juggernaut`, `mirror`,
    `vampire`): `ROBUST` (+45 % LP), `FLINK` (+25 % Tempo, +10 % Schaden),
    `BRUTAL` (+35 % Schaden), deterministisch je Welle.
  - Proof-Slices (`-ws2shortrun`/Roster-Proof) bleiben unverändert; Schalter
    `-ws2arenaevents=1` erzwingt Ereignisse, `-ws2noevents` schaltet sie ab.
  - **Bossphasen-Fähigkeiten (Nachtrag 18.12.2026):** Jede der 24 Bossphasen
    in `bosses.json` hat das neue datengetriebene Feld `ability`; alle 8
    Bosse nutzen je 3 unterschiedliche Fähigkeiten, alle 4 Mechaniken kommen
    vor:
    - `bulwark` (Schildwall): Startschild 16/18/20 % der Boss-LP, Puls
      +6 % bis Cap 28/32/36 %; Schild absorbiert Schaden vor den LP.
    - `mend` (Regeneration): heilt Boss und Gegner im Radius 340 um
      1,8/2,2/2,6 % der Boss-LP (min. 16, max. 160) mit sichtbarem Heil-Cue.
    - `blink` (Phasensprung): springt auf die Flanke des nächsten Spielers
      in 280/310/340 Einheiten (Arena-`ResolveCircle`) und verzögert den
      nächsten Angriff um mindestens 0,55 s.
    - `rally` (Schlachtruf): Nicht-Boss-Gegner im Radius 580 erhalten
      3,5/4,0/4,5 s Tempo ×1,22/1,26/1,30; die Bewegung multipliziert den
      Schritt entsprechend.
    Fähigkeiten laufen nur im Boss-Leerlauf zwischen den Telegrammen,
    pausieren bei Betäubung (`AbilityStunTime`), setzen bei Phasenstart
    Schild und Timer zurück. Zuordnung: kurhaus bulwark/rally/blink,
    nerobahn blink/mend/rally, kochbrunnen bulwark/mend/rally,
    rogueki blink/bulwark/mend, bergbahn rally/mend/blink (Phase 1 seit
    20.12.2026; die globale `bulwark`-Mechanik bleibt unverändert),
    sirenkollektiv mend/rally/blink, thermalquelle mend/rally/bulwark,
    marktturm bulwark/blink/mend. Hilfsfunktionen in
    `WS2BossAbilities.h` (Parsing, Schlüssel, Anzeigename, Cooldown,
    Tuning); Laufzeit in `WS2Crowd.cpp` und `WS2BossAttacks.cpp`; HUD-Aufgabe
    hängt den Fähigkeitsnamen an (`· SCHILDWALL`); Trace-Zeilen
    `BOSS SPAWN ... ability=...`, `BOSS PHASE ... ability=...` und
    `BOSS ABILITY ...`; Boss-Ergebnis-JSON additiv um `abilities` und
    `abilityCasts` erweitert.
- **Bossphasen-Basis:** datengetrieben vorhanden (alle 8 Bosse in
  `bosses.json` mit 3 Phasen inkl. Aufgaben, Arena-Zuständen und Add-KI);
  jetzt um die Phase-Fähigkeiten erweitert.
- **Geprüft:** Automation `WS2.Wave.ArenaEvents` und
  `WS2.Hud.StageOne.PreviewAndBuildText`; die Muster-Endregel ist in
  `Tools/check_wave_balance.py` gespiegelt.
  Neue Automation `WS2.Combat.Boss.PhaseAbilities`: Datenvertrag (24 Phasen,
  gültige Fähigkeiten, 4 Mechaniken, 3 verschiedene je Boss), Runtime-Log und
  HUD-Aufgabe für alle 8 Bosse, Schildabsorption und Puls-Cap, Mend für Boss
  und Add mit Cue, Blink-Flanke/Arena/Fire-Verzögerung, Rally-Haste für nahe
  und nicht für ferne Adds samt Bewegungstempo, Stun-Pause; fokussierter Lauf
  `WS2.Combat.Boss+WS2.Wave.ArenaEvents` 7/7 `Success`, Gesamtlauf
  `Automation RunTests WS2` 187/187 `Success`, 0 `Fail` (Endstand
  22.12.2026); Editor-Build `PASS`.
- **Abschluss 18.12.2026 (sichtbares Boss-HUD und Schildfeedback):**
  `BossAbilityName`, `BossAbilityEffect` und `BossShieldPct` werden im
  Bosszustand repliziert; die Bosskarte zeigt dauerhaft `FÄHIGKEIT · <Name>`
  mit Schild-Prozent und Wirkungszeile, bei Phasenstart/Auslösung erscheint
  ein Toast (`NEUE PHASE · SCHILDWALL — Schild absorbiert · Puls +6 %` bzw.
  `SCHILDWALL — Schild absorbiert · Puls +6 %`). Das Schild nutzt die
  vorhandenen Instanced-Cube/Sphere-Effektstile als Ring (Füllung nach
  Prozent, Puls bei Auslösung, Bruch-Sparks beim Ende), keine neuen
  3D-Modelle; `ShieldPct`, `ShieldPulseSerial`, `ShieldBreakSerial` werden
  über `FWS2NetEnemy` repliziert und auf Host und Client gerendert.
  Proof `-ws2proof=bossability` (WARP, 1280×720): ACTIVE/PULSE/END alle
  `PASS`, `fails=0`, Toast einzeilig, Ring/Puls/Bruch in den Screenshots
  sichtbar; Automation `WS2.Combat.Boss.AbilityPresentation` prüft HUD,
  Toast, Replikation, Puls und Bruch. Belege: `boss/` im Abschlussordner.

- **Abschluss 22.12.2026 (Wellenmuster-Endregel):** Muster steuern die
  Gegnerzusammensetzung jetzt über Klassenanteile der echten Spawn-Queue
  (Ziele: SCHWARM 840 ‰, FERNKAMPF 520 ‰, PANZER 400 ‰, ELITE 200 ‰;
  Öffnungswellen kalibriert: PANZER W2 410 ‰, FERNKAMPF W3 518 ‰). W2/W3
  zeigen nur PANZER/FERNKAMPF (mind. 1 freigeschalteter Typ), W4 bleibt
  gemischt, ab W7 laufen ungerade Wellen mit allen Klassen (mind. 2 Typen,
  sonst `GEMISCHT`). Die Vorschau-Detailzeile nutzt `PatternSummary` und
  nennt den echten Mustereffekt; Debug-Schalter für Muster und
  Anteils-Overrides sind restlos entfernt. **Geprüft:** Editor-Build PASS;
  `check_wave_balance.py` PASS (echte Queue: SCHWARM 83,7–84,2 %,
  FERNKAMPF 51,7–52,3 %, PANZER 40,1–42,4 %, ELITE 20,0–20,2 %);
  Automation `WS2` 187/187 `Success`, 0 `Fail`; 20/20 Kampagnen der Matrix
  bestanden (8/8 Wächter `victory` Welle 20, 12/12 Proben auf ihrem
  Mindestwellenstand); Runtime-Traces gegen die Simulation: 160/160
  `COMBAT ROSTER`, 128/128 `ARENA EVENT`, 64/64 `ARENA PATTERN`
  deckungsgleich, FERNKAMPF 51,7–52,3 % in der echten Queue,
  Gegnervielfalt mindestens 5 Typen (Basis 5) in den Runtime-Musterwellen.
  Der Abgleich läuft als `Tools/check_runtime_trace_parity.py` fest im
  kanonischen Gesamtlauf mit, schreibt `runtime_trace_parity.md` und geht
  als Zeile `runtime trace parity: ok=1 rosters=160/160 events=128/128
  patterns=64/64` in `EVIDENCE.txt` und den Exit-Code ein. Kanonischer
  Gesamtlauf `Tools/run_boss_balance_proofs.py
  Build/pattern_proof/final_matrix`: Exit 0, `EVIDENCE: PASS`; Build,
  20/20 Kampagnen, Blink, Ranged, Automation, alle Checks, Runtime-Trace-
  Abgleich und Bulwark-Ablation grün; `EVIDENCE.txt` und `summary.json`
  sind aus diesem Lauf. Bulwark-Ablation: `petra_only_bulwark` endet unter der Endregel
  deterministisch mit `victory` Welle 20 (Kontrolle ebenfalls `victory`
  W20); W5-Startwerte und W5-Roster sind identisch zum Altstand, nur die
  Öffnungs-RNG verschiebt die Spawnpositionen, daher war der alte
  Ausgangswechsel eine fragile Annahme. Die Assertion prüft den messbaren
  Effekt: 3 Casts, 3 Schildbrüche in W5, 867 absorbierter Schaden,
  W5-Schaden 106,063 gegen 20,237 (+85,826; 5,24×), Phase-2-Zeit 150,750 s
  gegen 139,700 s (+11,050 s), Kontrolle 0 Casts; `bosses.json` ist
  bytegleich wiederhergestellt. Die `COMBAT ROSTER`-Klassifikation für
  Ranged/Support nutzt jetzt die gemeinsamen Prädikate `IsRangedEnemy` und
  `IsSupportEnemy` aus `WS2ArenaEvents.h`; `WS2.Wave.ArenaEvents` und
  `Tools/test_wave_director_classification.py` sichern die Listen und die
  gemeinsame Nutzung ab (Automation `WS2` 187/187 `Success`, 0 `Fail`).

## 5. Meisterschaftsziele und Bedrohungsstufen

- **Umgesetzt:** `WS2Mastery` (reine Formeln) und Profilfelder
  `HeroMasteryXp`, `ArenaMedals`, `SelectedThreatTier` (inkl. Export/Import
  in `ws2-profile-1`). Pro Held: Meisterschaftsstufe 1–20 (500 XP/Stufe),
  Titel `Neuling`/`Kämpfer`/`Veteran`/`Meister`/`Legende`; XP aus Kills plus
  Siegbonus. Pro Arena: Bronze/Silber/Gold je nach Bedrohungsstufe des
  Sieges, Bestwert bleibt. Bedrohungsstufen `NORMAL`, `SCHWER`, `ALBTRAUM`,
  `MEISTER` mit Gegner-LP/Schaden/Tempo sowie XP-/Materialbonus; frei ab
  1/3/5 Medaillen. Optionskarte `BEDROHUNGSSTUFE` mit Wechsel und
  Meisterschaftsanzeige; Lobby-Zeile zeigt Medaillen und Meisterschaft;
  `StartSolo` übergibt `ws2threat`; `CommitProfile` schreibt XP/Medaillen und
  verknüpft mit den automatischen Sicherungen.
- **Geprüft:** Automation `WS2.Progression.MasteryAndThreat`; Headless-Proof
  `-ws2threat=1`: `RUN THREAT tier=1 name=SCHWER hp=1.35 ...` und
  `PROFILE saved ... threat=1 mastery=Leonidas masteryXp=1 medals=0`.
  Headless-Sieg-Proof `-ws2runoutcomeproof=victory_quick -ws2threat=1
  -ws2noboss=1 -ws2noevents -ws2wavequeue=16` (frisches Profil, kurpark):
  `RUN OUTCOME run=1 outcome=victory ...`, `ARENA COMPLETE`, `PROFILE saved:
  ... threat=1 mastery=Leonidas masteryXp=157 medals=2`,
  `FINISHED ... cleared=1 medal=2`,
  `HELD ... medal=2 expectedMedal=2 savedMedal=2 medals=2 storedBest=20`,
  `RESULT mode=victory_quick result=PASS ... medal=2`; die Silber-Medaille
  (`MedalForClear(1)=2`) für `kurpark` wurde im laufenden Profil und im neu
  geladenen Slot `WS2Profile` geprüft. Die Prüfung ist im Victory-Zweig von
  `WS2RunOutcomeProof` fest verdrahtet und bricht bei fehlender oder falscher
  Medaille mit `victory_medal_not_awarded_or_persisted` ab.
- **Grenze des Proofs:** `-NullRHI` hat keinen Viewport; deshalb fällt die
  Kamera-Verzögerung beim Spawnen weg. Der Sieg-Proof nutzt die vorhandenen
  Mess-Schalter `-ws2noevents` und `-ws2wavequeue=16`, damit Welle 20 bis zum
  Zeitablauf überlebt wird. Der Sieg läuft trotzdem durch den echten
  Spielpfad (`FinishRun(Victory)`, `CommitProfile`, Save und Backup).
- **Abschluss 18.12.2026:** Optionskarte auf Desktop und Touch-Layout
  gesichtet (`options_desktop`, `options_touch`): `BEDROHUNGSSTUFE` und
  `SPIELSTAND` mit allen Buttons innerhalb des 1280×720-Viewports
  (`inside=1`, `textInside=1`), `OPTIONS PROOF DONE mode=desktop|touch
  fails=0`. Zusätzlich belegt der Gerätewechsel-Proof aus Punkt 9, dass
  `SelectedThreatTier` im Profil gespeichert, exportiert, importiert und auf
  dem Zielgerät in `GameUserSettings.ini` (`[WS2.Game] ThreatTier=1`)
  angewendet wird.

## 7. Laden- und Fusionserklärung

- **Umgesetzt:** HUD-Helfer `BuildSummary`, `FusionOverview`,
  `FusionOfferHint`, `ShopBuildHelp`; Shop zeigt Build-Zusammenfassung,
  Fusionsübersicht und Tipp; `FusionOfferTag` nutzt den Hinweis als Fallback
  ohne angepinntes Ziel.
- **Geprüft:** Automation `WS2.UI.Shop.BuildGuide`.
- **Abschluss 18.12.2026:** Shop-Layout im laufenden WARP-Lauf gesichtet
  (`shop/shop_merchant.png`, 1280×720): Händlerladen mit Hinweis `ERSTER
  LADEN`, `DEIN BUILD`, `BUILD-TIPP` und Fusionsübersicht sichtbar; Log
  `SHOP HUD SHOT REQUEST` und Trace im Abschlussordner.

## 8. Touch-Komfort und Barrierefreiheit

- **Umgesetzt:** `WS2Touch::FLayout` um Ein-Hand-Profil (`BothHands`,
  `OneHandRight`, `OneHandLeft`), Vibrationsschalter, Cluster-Verschiebung
  (±100 in 25-%-Schritten, Presets), Haptik `ImpactLight`; Optionszeilen
  `Touch-Profil`, `Vibration` und Verschiebe-Pfeile; Overlay nutzt
  `MeasureOverlay`-Metriken.
- **Geprüft:** Automation `WS2.Input.Touch.*` (6 Tests) und erweiterte
  Layout-/Sanitize-Tests; Editor-Build.
- **Abschluss 18.12.2026:** Touch-UI-Proof im 1280×720-Touchlayout
  (`-ws2touchcontrols`) gesichtet: `Touch-Profil`, `Vibration`,
  `Steuerkreuz verschieben` und `Tastenfeld verschieben` stehen mit
  `inside=1` im Viewport; Klick auf `Linkshänder` (`options_touch_hand`)
  wird verarbeitet und die Zeilen wechseln auf das Ein-Hand-Profil
  (`options_touch_left.png`). Die Android-Installation der 1.1.43-APK aus
  `Dist` (`de.wiesbadensurvivors.ws2`) auf dem Emulator startet bis
  `GameActivity` (Logcat: `libUnreal.so` geladen,
  `SupportsVulkan=true`, Fenster angezeigt; Screenshot des Android-
  Vollbildhinweises). Ein physischer Fingertest/Telefonwärmewert wurde nicht
  separat gemessen; Wärme ist über den Hardware-GPU-Benchmark belegt, die
  Touch-Bedienung über den Touch-UI-Proof und die Android-Laufzeit über den
  Emulator-Logcat. Belege: `options/touch/`, `android/`, `hw_bench/`.

## 9. Spielstand-Backups, Export und Import

- **Umgesetzt:** `WS2ProfileBackup` mit Slots
  `WS2ProfileBackup-YYYYMMDD-HHMMSS` (max. 5), Text-Export
  `Saved/WS2/ProfileExport.ws2save` (`ws2-profile-1`, `key=value`), Import mit
  vorheriger Sicherung; automatische Sicherung nach jedem `CommitProfile`;
  beschädigter Hauptslot fällt auf den neuesten Backup zurück. Optionskarte
  `SPIELSTAND` mit Sichern/Exportieren/Importieren; Mastery-/Medaillenfelder
  werden mit exportiert/importiert.
- **Geprüft:** Automation `WS2.Profile.BackupAndTransfer`; im Proof
  `backup=WS2ProfileBackup-20261218-123252`.
- **Abschluss 18.12.2026 (Gerätewechsel):** Zwei getrennte `-UserDir`
  (`deviceA`/`deviceB`) mit echtem Spielpfad: auf `deviceA` Sieg-Proof
  (`-ws2runoutcomeproof=victory_quick -ws2threat=1`), danach Export
  (`-ws2profiletransfer=export`) → `ProfileExport.ws2save` mit `bestWave=20`,
  `bestKills=7`, `runs=1`, `totalKills=7`, `bestArena=kurpark`,
  `heroMastery=Leonidas:157`, `arenaMedals=kurpark:2`, `threatTier=1`;
  Datei nach `deviceB` kopiert, Import
  (`-ws2profiletransfer=import`) → `PROFILE TRANSFER mode=import result=PASS`
  mit identischen Werten, `appliedThreat=1` und
  `[WS2.Game] ThreatTier=1` in `GameUserSettings.ini`. `CommitProfile`
  schreibt die gewählte Bedrohungsstufe ins Profil, der Import übernimmt sie
  in die Laufzeitkonfiguration. Kein Cloud-Sync: Der Export ist eine lokale
  Textdatei (`ws2-profile-1`), die bewusst per Datei/Speichermedium übertragen
  wird. Belege: `profile_transfer/`.

## 10. Koop-Komfort in der Lobby

- **Umgesetzt:** `WS2LanLobbyRules` um Verbindungsqualität
  (`gut` ≤60 ms, `mittel` ≤140 ms, `sonst schlecht`, `unbekannt`),
  Bereit-Zusammenfassung, Einstellungszeile und Roster-Zeilen mit
  Host-Kennzeichnung/Qualität; Host-RPC `ServerKickLobbyPlayer` (entfernt
  Mitspieler, Gast wird mit Begründung zurück ins Hauptmenü geschickt, Log
  `LAN LOBBY kick slot=%d ok=%d`); Einstellungsblock
  `SPIEL-EINSTELLUNGEN` mit `EINSTELLUNGEN BESTÄTIGEN`.
- **Geprüft:** Automation `WS2.Network.LanComfort`; Editor-Build.
- **Abschluss 18.12.2026 (Zwei-Prozess-Loopback-Lobby):** Host im
  WARP-Fenster (1280×720, `-ws2lanshotproof -ws2lankickproof -ws2testhost=1
  -MULTIHOME=127.0.0.1 -Port=7787 -ws2proof=lan`) und Gast als zweiter
  Prozess (`-ws2lanshotproof -ws2testjoin=127.0.0.1:7787`, NullRHI):
  `LAN PROOF TWO PLAYERS players=2 result=PASS`; Kick-Button `ENTFERNEN ·
  Omenbert-…` geklickt (`inside=1`, `down=1 up=1`), `LAN LOBBY kick slot=1
  ok=1`, `LAN KICK PROOF before=2 after=1 result=PASS`, `LAN PROOF DONE
  code=2ZR0-000H-WRAP kick=1`; Gast wird getrennt (`Connection failed;
  returning to Entry`) und Host zeigt wieder 1/4. Screenshots zeigen
  Wartelobby mit 2 Spielern, QR, Roster-Einladungscode und Einstellungsblock
  `SPIEL-EINSTELLUNGEN` mit `EINSTELLUNGEN BESTÄTIGEN` (`inside=1`,
  `textInside=1`). Der Test nutzt Loopback statt zweier physischer PCs.
  Belege: `lan/`.

## 11. Automatisierte Layoutprüfung

- **Umgesetzt:** `WS2HudLayout` (Standard-Viewports Desktop 1280×720,
  1920×1080, 2560×1080; Touch 1280×720, 1920×1080, 2560×1600; Shop-Skalierung,
  Karten-/Ergebnisbreiten, Touch-Maße) und Automation
  `WS2.UI.Layout.Viewports`.
- **Geprüft:** Automation grün; Editor-Build.
- **Abschluss 18.12.2026:** Neuer Test `Tools/test_layout_screenshots.py`
  (6 Tests) vergleicht die eingecheckten 1280×720-Screenshots auf Format,
  Nicht-Leere und Farbvielfalt, prüft die Schildring-Änderung zwischen
  ACTIVE/PULSE/END pixelweise (mittlere Differenz > 5, > 5 % geänderte
  Pixel), liest die UI-Proof-Logs auf `inside=1`/`textInside=1` für
  Desktop-, Touch- und LAN-Buttons und prüft das gerenderte
  `layout/hud_layout.txt` (Root 1280×720, Karte/Balken innerhalb des
  Viewports, Kartenbreite ≤ 320). Der GitHub-Actions-Workflow
  `Python-Tests` installiert Pillow, läuft zusätzlich auf `ws2/**` und führt
  das neue Modul mit den bestehenden Werkzeugtests aus. Belege: `layout/`,
  `Tools/test_layout_screenshots.py`, `.github/workflows/python-tests.yml`.

## Gesamtprüfung

- Editor-Build `release_build.py --version 1.1.43 --step editor`: `PASS`,
  `RELEASE_BUILD_OK`, Exit 0; nach den Bossphasen-Fähigkeiten erneut `PASS`,
  `RELEASE_BUILD_OK`, Exit 0 (`boss-phase-abilities-20261218/editor_build.log`).
- Android-QA-Build `package_android.py --android-qa` (nach den Relay-Fixes):
  `PASS  Android BuildCookRun  (exit 0 ...)`, `BUILD SUCCESSFUL`, Exit 0;
  `AndroidEngine.ini` danach zurückgesetzt.
- Automation `Automation RunTests WS2`: **187/187 `Success`**, 0 `Fail`,
  Exit 0 (Endstand 22.12.2026; die früheren kleineren Läufe vor den
  später ergänzten Tests sind damit überholt). Fokussiert nach den Relay-Fixes:
  `WS2.Network.RelayLoopback+WS2.Network.RelayCode+WS2.Network.LanComfort`
  → 3/3 `Success`, Exit 0. Fokussiert nach dem Nachtrag öffentliche
  Relay-Adresse (18.12.2026): `WS2.Network.RelayLoopback+
  WS2.Network.RelayCode+WS2.Network.LanComfort+
  WS2.Movement.BufferedEvadeAndLanInput` → 4/4 `Success`, Exit 0.
  Nach den Bossphasen-Fähigkeiten (18.12.2026): `Automation RunTests WS2`
  → **187/187 `Success`**, 0 `Fail`, Exit 0 (Endstand 22.12.2026); fokussiert
  `WS2.Combat.Boss+WS2.Wave.ArenaEvents` → 7/7 `Success`, 0 `Fail`, Exit 0;
  Belege in `Docs/evidence/boss-phase-abilities-20261218/`.
- Live-Zwei-Netz-Test (18.12.2026, Code `FCXFQJ`): Beitritt, Wartelobby,
  Bereit/Start, Spielstart und Ergebnis auf beiden Geräten bestätigt; Details
  und Grenzen in Abschnitt 2 und
  `Docs/evidence/remaining-points-20261218/two-network-relay/`.
- Live-Zwei-Netz-Test öffentlicher Link (18.12.2026, Code `B3ZASU`):
  Host zeigte `ws2-relay://B3ZASU@172.104.241.168:26950`; Gast im Mobilfunk
  trat per Link bei, beide starteten die Partie, Host-Log belegt
  Gaststeuerung (`REMOTE INPUT/MOVE/ACTION`, `EVADE START/END`);
  Optionskarte `INTERNET-COOP` auf Host und Telefon gesichtet; Belege unter
  `Docs/evidence/remaining-points-20261218/public-relay-link-r8/`.
- Python: `Ran 274 tests ... OK (skipped=1)` (inkl. Relay- und
  Relay-Server-Tests; nach den Bossphasen-Fähigkeiten erneut);
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`;
  `git diff --check` Exit 0 (nur CRLF-Hinweise).
- Headless-Proofs: `-ws2threat=1 -ws2runoutcomeproof=solo` (Bedrohung,
  Mastery, Backup) und `-ws2arenaevents=1` (Ereignis/Muster). Beide Prozesse
  wurden nach dem Nachweis per Timeout beendet (Exit 124), wie bei früheren
  Proofs.
- Headless-Sieg-Proof (P5, 18.12.2026):
  `-ws2runoutcomeproof=victory_quick -ws2threat=1 -ws2noboss=1 -ws2noevents
  -ws2wavequeue=16` → `RUN OUTCOME PROOF RESULT mode=victory_quick
  result=PASS ... medal=2`, `HELD ... medal=2 expectedMedal=2 savedMedal=2
  medals=2`, `PROFILE saved ... threat=1 mastery=Leonidas masteryXp=157
  medals=2`; Belege in
  `Docs/evidence/remaining-points-20261218/p5-victory-medal/`.
- `git diff --check` sauber (nur CRLF-Hinweise).
- **Abschlusslauf 18.12.2026 (alle Punkte 1–11 geschlossen), Endstand
  22.12.2026:** Editor-Build `PASS editor`, `RELEASE_BUILD_OK`, Exit 0;
  Automation `Automation RunTests WS2` → **187/187 `Success`**, 0 `Fail`,
  Exit 0 (Endstand inkl. der später ergänzten Tests); Python `Ran 280 tests ...
  OK (skipped=1)`; `weapon_balance.py --check` → `PASS 48 weapons, 240
  tiers`; `package_windows_release.py --version 1.1.43 --check-docs` →
  `DOC_ARTIFACTS_OK`; `git diff --check` Exit 0 (nur CRLF-Hinweise). Proofs:
  Boss-HUD/Schild `-ws2proof=bossability` → ACTIVE/PULSE/END `PASS`,
  `fails=0`; Options Desktop/Touch → `fails=0`; Shop gesichtet; LAN-Kick im
  Zwei-Prozess-Loopback → `before=2 after=1 result=PASS`; Gerätewechsel
  Export/Import → `bestWave=20 ... masteryXp=157 medals=2 threat=1
  appliedThreat=1`; Hardware-Benchmark RTX 5070 → alle 4 Stufen
  `meetsTarget=1`, `EPISCH`; Audio → 106 `AUDIO TRIGGER`-Zeilen mit realem
  Gerät; Android-Emulatorstart bis `GameActivity`; QR-Dekodierung
  `2ZR0-000H-WRAP`. Belege:
  [Docs/evidence/remaining-points-closure-20261218/INDEX.md](evidence/remaining-points-closure-20261218/INDEX.md).
