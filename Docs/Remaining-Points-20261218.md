# Restliche Verbesserungspunkte (18. Dezember 2026)

Stand nach Bearbeitung der Liste vom 18.12.2026, 09:19, auf Basis 1.1.43.
Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten
Paketen; keine neuen Binär-Assets. Punkte 3 (Endlos/Täglich) und 6
(Boss-Telegramme, gebündelte Schadenszahlen, Offscreen-Pfeile) waren bereits
erledigt (`89fccf5`). Belege: [Docs/evidence/remaining-points-20261218/INDEX.md](evidence/remaining-points-20261218/INDEX.md).

## 1. Diagnose und Hardware-Abnahme

- **Umgesetzt:** `WS2Diagnostics` (FPS, Bildzeit, Qualitätsstufe,
  Auto-Qualität, Gerät, Sitzungsstart, letzter Absturz) und Sitzungsmarker
  `Saved/WS2/SessionState.txt`/`LastCrash.txt` (`BeginSession` in `StartPlay`,
  `MarkCleanExit` in `EndPlay`). Optionskarte `DIAGNOSE` mit Livewerten und
  Textkopie der Zusammenfassung.
- **Geprüft:** Automation `WS2.Options.Diagnostics`; Editor-Build.
- **Offene Grenze:** echte Geräte- und Hardware-Abnahme (60-FPS-Ziel, Wärme,
  Touch mit echten Fingern, QR-Scan, Audio) ist ohne physisches Gerät und ohne
  Hardware-GPU nicht möglich. Nur WARP/Headless belegt.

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
- **Geprüft:** Automation `WS2.Network.RelayLoopback`: Loopback-Test mit
  In-Process-Test-Relay (Host-Registrierung, Gast-Join, Datenrundlauf
  Gast→Host→Gast, unbekannter Code `WS2ERR unknown`, nicht erreichbarer
  Relay mit Timeout, ungültige Relay-Adresse, Relay-Verlust mit lokalem
  Rückfall); `WS2.Network.RelayCode` prüft Code, Link, Endpoint, Reply- und
  Status-Helfer; 4 Python-Tests OK; Python-Gesamtsuite 246 Tests OK;
  Automation-Gesamtlauf 154/154.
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
- **Geprüft nach den Fixes:** Editor-Build `RELEASE_BUILD_OK`, Exit 0;
  Android-QA-APK (`de.wiesbadensurvivors.ws2.qa`, Paketname/Anzeigename nur
  temporär in `AndroidEngine.ini`, danach zurückgesetzt) `PASS`, Exit 0;
  Automation `WS2.Network.RelayLoopback+WS2.Network.RelayCode+
  WS2.Network.LanComfort` → 3/3 `Success`; Python 246 Tests OK (`skipped=1`).
- **Grenzen des Live-Nachweises (externe Abnahme):** Der Lauf nutzte einen
  temporären Pinggy-Free-Tunnel und ein lokales Logging-Relay, keinen dauerhaft
  gehosteten Relay-Dienst. Pinggy kollabiert die Relay-Antworten auf einen
  öffentlichen Endpunkt und rotiert im Free-Tarif den Hostnamen; deshalb
  verband sich der Host bewusst mit `127.0.0.1:7780`, und der Gast nutzte die
  numerische IP `172.104.241.168:26950`. Der in der Host-Lobby angezeigte Link
  `ws2-relay://FCXFQJ@127.0.0.1:7780` war im Testaufbau nicht öffentlich
  nutzbar; der Join per Link wurde live nicht getestet (nur per Code und per
  Automation). Keine dauerhafte öffentliche Relay-Instanz, keine Messung über
  längere Spielzeit, keine Steuerung durch den Gast; die Optionskarte
  `INTERNET-COOP` wurde nicht separat gesichtet. Die Gravity-Suche lieferte
  keinen passenden UDP-Relay-Dienst im Katalog.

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
    `GEMISCHT`) mit Gewichtsmultiplikatoren 2,6–3,2 für die passende Klasse;
    jede Klasse bleibt verfügbar.
  - **Elite-Fähigkeiten** für Elite-Klasse (`elite`, `juggernaut`, `mirror`,
    `vampire`): `ROBUST` (+45 % LP), `FLINK` (+25 % Tempo, +10 % Schaden),
    `BRUTAL` (+35 % Schaden), deterministisch je Welle.
  - Proof-Slices (`-ws2shortrun`/Roster-Proof) bleiben unverändert; Schalter
    `-ws2arenaevents=1` erzwingt Ereignisse, `-ws2noevents` schaltet sie ab.
- **Bossphasen:** bereits vorher datengetrieben vorhanden (alle 8 Bosse in
  `bosses.json` mit 3 Phasen inkl. Aufgaben, Arena-Zuständen und Add-KI);
  nicht neu erweitert.
- **Geprüft:** Automation `WS2.Wave.ArenaEvents`; Headless-Lauf mit
  `-ws2arenaevents=1`: `ARENA EVENT wave=2 event=sturm pattern=SCHWARM`,
  Welle 2 mit 61 Gegnern; Wellen 1/3 `pattern=FERNKAMPF`/`ELITE`.
- **Offene Grenze:** keine neuen 3D-Modelle; nur Mechanik- und
  Zusammensetzungsvielfalt. Keine Sichtprüfung der Toast-Anzeige.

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
- **Offene Grenze (externe Abnahme):** Medaillenvergabe bei Sieg ist über
  die Formeltests und den `CommitProfile`-Pfad belegt (der Headless-Proof
  endete mit Niederlage in Welle 1); Sichtprüfung der Optionskarte steht aus.

## 7. Laden- und Fusionserklärung

- **Umgesetzt:** HUD-Helfer `BuildSummary`, `FusionOverview`,
  `FusionOfferHint`, `ShopBuildHelp`; Shop zeigt Build-Zusammenfassung,
  Fusionsübersicht und Tipp; `FusionOfferTag` nutzt den Hinweis als Fallback
  ohne angepinntes Ziel.
- **Geprüft:** Automation `WS2.UI.Shop.BuildGuide`.
- **Offene Grenze:** keine neue Sichtprüfung des Shop-Layouts.

## 8. Touch-Komfort und Barrierefreiheit

- **Umgesetzt:** `WS2Touch::FLayout` um Ein-Hand-Profil (`BothHands`,
  `OneHandRight`, `OneHandLeft`), Vibrationsschalter, Cluster-Verschiebung
  (±100 in 25-%-Schritten, Presets), Haptik `ImpactLight`; Optionszeilen
  `Touch-Profil`, `Vibration` und Verschiebe-Pfeile; Overlay nutzt
  `MeasureOverlay`-Metriken.
- **Geprüft:** Automation `WS2.Input.Touch.*` (6 Tests) und erweiterte
  Layout-/Sanitize-Tests; Editor-Build.
- **Offene Grenze:** kein physisches Touch-/Android-Gerät; keine Sicht- oder
  Fingerprüfung der neuen Optionszeilen.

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
- **Offene Grenze:** kein Gerätewechsel-Test; kein Cloud-Sync.

## 10. Koop-Komfort in der Lobby

- **Umgesetzt:** `WS2LanLobbyRules` um Verbindungsqualität
  (`gut` ≤60 ms, `mittel` ≤140 ms, `sonst schlecht`, `unbekannt`),
  Bereit-Zusammenfassung, Einstellungszeile und Roster-Zeilen mit
  Host-Kennzeichnung/Qualität; Host-RPC `ServerKickLobbyPlayer` (entfernt
  Mitspieler, Gast wird mit Begründung zurück ins Hauptmenü geschickt, Log
  `LAN LOBBY kick slot=%d ok=%d`); Einstellungsblock
  `SPIEL-EINSTELLUNGEN` mit `EINSTELLUNGEN BESTÄTIGEN`.
- **Geprüft:** Automation `WS2.Network.LanComfort`; Editor-Build.
- **Offene Grenze:** kein Zwei-PC-Test; Kick-Buttons und Bestätigungsblock
  sind nicht visuell geprüft.

## 11. Automatisierte Layoutprüfung

- **Umgesetzt:** `WS2HudLayout` (Standard-Viewports Desktop 1280×720,
  1920×1080, 2560×1080; Touch 1280×720, 1920×1080, 2560×1600; Shop-Skalierung,
  Karten-/Ergebnisbreiten, Touch-Maße) und Automation
  `WS2.UI.Layout.Viewports`.
- **Geprüft:** Automation grün; Editor-Build.
- **Offene Grenze:** reine Logikprüfung, kein Screenshot-Vergleich; die
  CI-/Pipeline-Anbindung über die vorhandenen Testläufe hinaus ist nicht
  eingerichtet.

## Gesamtprüfung

- Editor-Build `release_build.py --version 1.1.43 --step editor`: `PASS`,
  `RELEASE_BUILD_OK`, Exit 0.
- Android-QA-Build `package_android.py --android-qa` (nach den Relay-Fixes):
  `PASS  Android BuildCookRun  (exit 0 ...)`, `BUILD SUCCESSFUL`, Exit 0;
  `AndroidEngine.ini` danach zurückgesetzt.
- Automation `Automation RunTests WS2`: **154/154 `Success`**, 0 `Fail`,
  Exit 0 (vorher 144; +10 neue Tests: Diagnostics, BackupAndTransfer,
  BuildGuide, Viewports, LanComfort, MasteryAndThreat, ArenaEvents,
  RelayCode, RelayLoopback und ein zusätzlicher Touch-Test; Lauf vor den
  Relay-Fixes). Fokussiert nach den Relay-Fixes:
  `WS2.Network.RelayLoopback+WS2.Network.RelayCode+WS2.Network.LanComfort`
  → 3/3 `Success`, Exit 0.
- Live-Zwei-Netz-Test (18.12.2026, Code `FCXFQJ`): Beitritt, Wartelobby,
  Bereit/Start, Spielstart und Ergebnis auf beiden Geräten bestätigt; Details
  und Grenzen in Abschnitt 2 und
  `Docs/evidence/remaining-points-20261218/two-network-relay/`.
- Python: `Ran 246 tests ... OK (skipped=1)` (inkl. 4 Relay-Loopback-Tests);
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`.
- Headless-Proofs: `-ws2threat=1 -ws2runoutcomeproof=solo` (Bedrohung,
  Mastery, Backup) und `-ws2arenaevents=1` (Ereignis/Muster). Beide Prozesse
  wurden nach dem Nachweis per Timeout beendet (Exit 124), wie bei früheren
  Proofs.
- `git diff --check` sauber (nur CRLF-Hinweise).
