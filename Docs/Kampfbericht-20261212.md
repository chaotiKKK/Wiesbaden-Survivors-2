# Kampfbericht 12.12.2026 – Datenquellen und Grenzen

## Datenquellen (nur zuverlässig erfasste Werte)

- Waffenschaden je Spieler: `Origin` = `FWeaponDef.Id` aus
  `UWS2WeaponComponent::FireAt`; Buchung in `AWS2Crowd::DamageEnemy`
  (absorbiertes Schild + entnommene HP). Projektil, Kette, Blast und
  Kistenburst erben die Herkunft; DoT bucht über `BurnOrigin`.
- Heldenfähigkeit getrennt (`ability`), erscheint nie als Waffe.
- Erhaltener Schaden je `EWS2IncomingDamage` in `WS2PlayerPawn` (server-seitig).
  Kumulativ `DamageTaken` (Proof) und Wellenwert `WaveDamageTaken` (Bericht)
  sind getrennt; nur der Wellenwert wird bei Wellenstart zurückgesetzt.
- Kills nur bei Final Blow mit bekanntem `Shooter` in `KillEnemy`.
- Henry-Biss übergibt den Besitzer als Schützen, aber leere Herkunft:
  per Spieler "ohne Zuordnung", nie Waffenschaden. Ohne Besitzer global unzugeordnet.
- Geparkte LAN-Spieler: `GetReportPawns()` liefert aktive plus geparkte Sitze
  (nach `Seat.Slot` sortiert) für Bericht und Wellen-Reset.
- Replikation über `AWS2GameState::WaveCombatReport` und Snapshot in
  `CaptureWaveCombatReport`; daher reconnect-sicher.

## Grenzen – was bewusst nicht gezeigt wird

- Unzugeordneter Schaden (z. B. Exploder-Selbstauflösung ohne Schützen,
  Henry ohne Besitzer, Roster-Clear-Testwege ohne Herkunft)
  wird nie einer Waffe oder einem Spieler zugeordnet. Er erscheint nur global
  als "Ohne Zuordnung", bzw. pro Spieler getrennt, wenn der Spieler bekannt war.
- Alte Wellen vor dieser Herkunftsführung kennen keine Waffen-ID; der Bericht
  zeigt dann "Waffenschaden —" statt zu schätzen.
- Keine Waffe wird aus dem aktuellen Ladezustand rückwirkend geschätzt.
- Fähigkeitsschaden ohne Schütze bleibt unbekannt.
- Kills sind Final-Blow-Kills, nicht "Schaden verursacht" oder Assist.

## Anzeige und Bedienung

- Deutsche, kompakte Zeilen im Shopbereich (`WS2Hud.cpp`), HitTestInvisible:
  berührt weder Touch-, Tastatur- noch Controller-Eingaben des Shops.
- Mobil Schriftgröße 21, Desktop 17; Shopbreite mobil 1560 / Desktop 1180.
- Keine Android-Sichtprüfung in dieser Session; Lesbarkeit auf Gerät muss
  noch geprüft werden (längere Waffenlisten bei zwei Spielern).

## Nachtrag 12.12.2026 – unabhängige Review-Korrekturen (uncommittet)

- **Unabhängiger Wellen-Zähler (erhaltener Schaden):** `AWS2PlayerPawn` führt
  jetzt getrennt `DamageTaken` (kumulativ, für `WS2CampaignProof`-Differenzen,
  wird **nicht** mehr bei Wellenstart zurückgesetzt) und `WaveDamageTaken`
  (nur Bericht, wird bei `OnWaveStarted`/`StartRun` über
  `ResetWaveDamageTaken()` zurückgesetzt). `CaptureWaveCombatReport` liest nur
  noch `GetWaveDamageTakenByKind`. Beide Zähler wachsen in
  `ReportIncomingDamage`; kein Proof-Wert wird mehr wellenübergreifend verfälscht.
- **Parken / Wellenwechsel / Rejoin:** `TryParkLanReconnectPawn` entfernt den
  Pawn aus `PlayerPawns` und `Crowd->Players`, behält aber denselben Pawn im
  Sitz (`FParkedLanPlayer`) und setzt ihn bei Rejoin wieder ein.
  `AWS2GameMode::GetReportPawns()` liefert aktive Spieler plus geparkte Sitze
  (nach `Seat.Slot` sortiert). Wellenstart-Reset und Bericht-Capture nutzen
  diese Liste; geparkte Spieler fehlen weder im Bericht noch verpassen sie den
  Wellen-Reset. Ihre Schadenszähler im Sitz-Pawn bleiben erhalten (Parken
  selbst setzt nichts zurück, Schaden im Parken ist blockiert).
- **Henry-Biss:** `AWS2Henry::Bite` übergibt jetzt den vorhandenen Besitzer
  (`OwnerPawn` bzw. `GetOwner()`) als Schützen, bewusst **ohne** Waffen-Herkunft
  (leere `Origin`). Dadurch wird Henry-Schaden pro Spieler als "ohne Zuordnung"
  gezählt und nie als Waffenschaden. Ohne Besitzer bleibt er global unzugeordnet.
- **Regressionstests** in `WS2WaveCombatReportTest.cpp` (`Capture`):
  kumulativer Wert bleibt nach `OnWaveStarted(2)` unverändert, Wellenwert ist 0;
  geparkter Spieler B erscheint im Bericht und wird beim Wellenstart
  zurückgesetzt; Henry-Schaden mit Besitzer erscheint als per-Spieler
  "ohne Zuordnung", nicht als Waffenschaden.
- **Keine UE-Ausführung in diesem Schritt:** Solange Titel-UE-Prüfungen laufen,
  keine konkurrierenden Unreal-/UBT-Prozesse starten. Editor-Build und
  Automation-Lauf (`WS2.Combat.WaveReport`) stehen zur Koordinierung aus.

## Vorbereitung Editor-Build und Einzeltests (12.12.2026, noch nicht ausgeführt)

- **Gate-Status:** Kein Build gestartet. Titel-Chat bearbeitet die Alpha7-Korrektur.
  Freigabe abwarten: Titel-Prüfungen beendet **und** UE-/Lock-/Speicher-Gates
  ausdrücklich frei. Aktuelle Momentaufnahme (keine Freigabe): keine laufenden
  UnrealEditor-/UnrealBuildTool-/AutomationTool-Prozesse; ca. 8,7 GB freier RAM
  von 32 GB; leere alte Lock-Datei unter `Build/kb-tmp/` (09:17, 0 Byte) ist
  nicht als Freigabe zu werten. Vor jedem Start Prozessliste erneut prüfen.
- **Worktree:** `D:/WS2-Kampfbericht-20261212`, 13 geänderte Dateien plus
  neu `WS2WaveCombatReportFireTest.cpp` und dieses Dokument; nichts committet,
  keine Releases. `git diff --check` ohne Fehler (nur LF→CRLF-Warnungen).
- **Schritt 1 – Editor-Build (einzeln, nach Freigabe):**
  `D:/Epic-Unreal/UE_5.9/Engine/Build/BatchFiles/Build.bat WiesbadenSurvivors2Editor Win64 Development -Project=D:/WS2-Kampfbericht-20261212/WiesbadenSurvivors2.uproject -WaitMutex -NoHotReload`
- **Schritt 2 – Test Capture (einzeln):**
  `UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -ExecCmds="Automation RunTests WS2.Combat.WaveReport.Capture" -unattended -nopause -nosplash -log`
  Danach Ergebnis im Log `Saved/Logs/WiesbadenSurvivors2.log` prüfen
  (`Test Completed. Result={Success}`). Hinweis: Editor-Cmd hing früher nach
  Test-Ende; dann nur den eigenen, per Kommandozeile verifizierten Prozess beenden.
- **Schritt 3 – Test FirePaths (einzeln, erst nach Schritt 2):**
  wie Schritt 2 mit `WS2.Combat.WaveReport.FirePaths`.
- **Offen – echter Reconnect über Wellenwechsel:** Der `Capture`-Test legt den
  Park-Sitz manuell an und entfernt B aus `PlayerPawns`; er ruft **nicht**
  `TryParkLanReconnectPawn`/`ClaimLanReconnect`. Echter Pfad
  Parken → Wellenwechsel (`OnWaveStarted`) → Rejoin ist damit **nicht belegt**,
  nur die Bericht-/Reset-Logik mit simuliertem Sitz. Eigener LAN-Test ausstehend.
- **Offen – Henry getrennt belegen:** Der `Capture`-Test simuliert den Biss über
  `DamageArea` mit Besitzer und leerer Herkunft und prüft per-Spieler
  "ohne Zuordnung" / kein Waffenschaden. Er ruft **nicht** `AWS2Henry::Bite`
  selbst. Echter Bite-Aufruf mit gesetztem `OwnerPawn` ist **nicht belegt**.
- **Android-Lesbarkeit:** Formatnachweis liegt vor (11 Zeilen bei 2 Spielern ×
  6 Waffen); Sichtprüfung auf einem Android-Gerät weiterhin offen.

## Testlauf 12.12.2026 – Editor-Build, Capture, FirePaths (uncommittet)

- **Gates vor Start erneut geprüft:** keine UnrealEditor-/UnrealBuildTool-/
  AutomationTool-Prozesse; ca. 8,1 GB freier RAM von 32 GB; 63 GB frei auf D:;
  nur alte leere Lock-Datei unter `Build/kb-tmp/` (09:17), keine aktive Sperre.
  Titelchat meldete Alpha8-Prüfungen als beendet.
- **Editor-Build:** `WiesbadenSurvivors2Editor Win64 Development` –
  `Result: Succeeded` (59 Schritte, 76,24 s). Nach der Testkorrektur erneut
  gebaut: nur `WS2WaveCombatReportTest.cpp` neu kompiliert, `Result: Succeeded`.
- **Capture-Test, 1. Lauf:** `Result={Fail}` – einzige gemeldete Bedingung:
  `henry damage per player unattributed` (Testzeile 198). Ursache im
  Testaufbau, nicht in der Buchung: Das Ziel an Henrys Position war schon durch
  die Shotgun-Zeile gestorben, und unaufgelöste Spawns dürfen verschoben werden.
  Fix nur im Test: frisches Ziel mit fester Position, Trefferzahl geprüft.
  Produktionscode unverändert.
- **Capture-Test, 2. Lauf:** `Test Completed. Result={Success} Name={Capture}`.
  Damit belegt: kumulativer Schaden bleibt nach `OnWaveStarted(2)` unverändert,
  Wellenwert wird zurückgesetzt, simulierter Park-Sitz erscheint im Bericht und
  wird beim Wellenstart zurückgesetzt, simulierter Henry-Schaden (Besitzer,
  leere Herkunft) ist per Spieler "ohne Zuordnung" und kein Waffenschaden.
- **FirePaths-Test:** einzeln danach ausgeführt –
  `Test Completed. Result={Success} Name={FirePaths}`; Log-Zeile
  `WAVEREPORT LONG LINES=11`. Damit belegt: echte `FireAt`-Wege (Projektil,
  Shotgun, Flammer-Kegel + DoT über `BurnOrigin`, Laser-Aura, Giftblick-Linie,
  Spieler-Trennung) buchen die Waffenherkunft korrekt.
- **Weiter offen (Stand dieses Abschnitts):** Echter LAN-Reconnect über
  Wellenwechsel und echter `AWS2Henry::Bite`-Aufruf waren noch nicht
  ausgeführt. Android-Sichtprüfung mit zwei Spielern stand noch aus
  (Formatnachweis: 11 Zeilen). Kein Release, nichts committet.

## Nachweis der zwei offenen Pfade (2026-12-12, danach ausgeführt)

### 1. Echter Henry-Biss bucht Schaden ohne Zuordnung je Spieler

- **Testdatei:** `Source/WS2Gameplay/Private/WS2WaveCombatReportHenryTest.cpp`,
  Testname `WS2.Combat.WaveReport.HenryBite`. Testfreundschaften nur für
  Testzugriff: `FWS2WaveCombatReportHenryTest` auf `AWS2Henry` und
  `AWS2GameMode` (`WS2Henry.h`, `WS2GameMode.h`).
- **Weg:** Jasmin-Pawn wird im Test erzeugt, `bRunStarted=true` gesetzt,
  `AWS2GameMode::SpawnHenryForPlayer` erzeugt den echten Henry. Die
  Referenzprüfung `FWeaponDef` über `GetAuthGameMode` liefert keine
  GameMode-Instanz (feste Spielwelt), daher ruft der Test nach
  `SpawnHenryForPlayer` die echten privaten `AWS2Henry::Bite`-Routen je
  Spieler (Jasmin, zweite Pawn) über einen frisch aufgelösten `walker` an
  Jasmins Arena-Position + (20,0).
- **Ergebnis:** Log-Zeile
  `Test Completed. Result={Success} Name={HenryBite} Path={WS2.Combat.WaveReport.HenryBite}`
  (Saved/Logs, 19:01:09 Log-Zeit). Damit belegt: Treffer senken die HP,
  der Besitzer-Schaden steigt je Spieler bei "ohne Zuordnung"
  (`GetWaveUnattributedDamageForPlayer`), der andere Spieler bleibt
  unverändert, `GetCreditedWeaponDamage`/`HasCreditedWeaponDamage` bleiben
  unverändert/false, es entsteht keine Waffenzeile; Bericht und globale
  Zuordnung `UnattributedDamageDealt` sind > 0.

### 2. Echter LAN-Reconnect über Wellenwechsel, gleicher Pawn und Zähler

- **Laufart:** Zwei echte Editor-Prozesse auf Loopback über ein
  Relay (Ports 27777 Host / 27778 Relay, `-ws2lobbyproof=1`,
  `-ws2intermissionlan=1`, `-ws2fast=2`, `-ws2reconnectstateproof`, isolierte
  `-UserDir=`-Verzeichnisse).
  Gast nimmt vor dem Drop echten Schaden: 50 s nach Run-Start wird Traffic
  geschnitten, Host parkt den Gast-Pawn
  (`TryParkLanReconnectPawn`), danach startet Welle 3, dann wird die
  Rejoin-Markierung geschrieben und der Gast verbindet sich erneut
  (`ClaimLanReconnect`).
- **Zwei Lauf-Findings (nur Testpfad, kein Produktionsfehler):** (a) Die
  `-UserDir=`-Angabe im Runner muss mit den `\` aus
  `FPaths::ProjectUserDir()` übereinstimmen, sonst scheitert
  `FPaths::IsSamePath` in der vorbestehenden Reconnect-Proof-Abfrage
  (Trigger feuert nie). Vorübergehende `RECONNECTPROOF`-Debug-Zeilen wurden
  wieder entfernt; `WS2PlayerController.cpp` selbst bleibt unverändert
  gegenüber dem Ausgangsstand. (b) Die frühere
  `-ws2fast=10`-Taktung endete die Wellen so schnell, dass der Gast ohne
  Schaden blieb; `-ws2fast=2` mit 50-s-Fenster gibt echten Schaden (8,7).
- **Belege aus `Build/kb-reconnect-proof/host.trace`:**
  - `LAN RECONNECT PARKED ... slot=1 pawn=WS2PlayerPawn_1 wallet=80 hp=113.300 cumtaken=8.7 wavetaken=8.7 weapons=1 wave=2`
  - `WAVE CADENCE START ... wave=3`
  - `LAN RECONNECT RESTORED ... slot=1 pawn=WS2PlayerPawn_1 wallet=80 hp=113.300 cumtaken=8.7 wavetaken=0.0 weapons=1 wave=3`
  - Gastseite: `RECONNECTPROOF CLIENT_TRIGGER endpoint=127.0.0.1:27778`,
    `LAN SESSION RESUME result=restored`
- **Ergebnis:** Runner `Build/kb-tmp/kb_reconnect_runner2.py` endet mit
  Exit 0, alle Schritte true (host_wait, run_started, parked,
  next_wave_while_parked, restored). Damit belegt: derselbe Pawn
  (`WS2PlayerPawn_1`), selber Sitz (slot=1), gleiches Wallet/HP,
  kumulativer Schaden erhalten (8,7 → 8,7), Wellenwert beim Parken
  erhalten und beim Wellenstart (Welle 3) zurückgesetzt (8,7 → 0,0).
  Trace-Felder `pawn/cumtaken/wavetaken` in `TraceLanReconnect`
  (`WS2LanReconnectServer.cpp`) werden nur mit
  `-ws2reconnectstateproof` ausgegeben (test-only, vorhandener Guard).

### Weiter offen

- Android-Sichtprüfung mit zwei Spielern steht weiter aus (Formatnachweis:
  11 Zeilen für 2×6 Waffen; Android SDK `INVALID r27c`, kein `adb`).
- Kein Release, nichts committet, kein Push. Alle Änderungen liegen weiter
  uncommitted im Baum `D:/WS2-Kampfbericht-20261212` (Branch
  `ws2/kampfbericht-20261212`, Basis `e3c86e7`, Fortschritts-Commit
  `16c9c346638040a917a5e8267cc5ea7c8212a13c`). Scratch-Dateien unter
  `Build/kb-tmp/` und `Build/kb-reconnect-proof/` sind Belege, keine
  Produktdateien.
### Korrektur nach unabhängigem Review (globaler Zähler + Parkname)

- **Globaler Vertrag:** `FWS2WaveCombatReport.UnattributedDamageDealt`
  (`WS2RunState.h:380-383`) zählt nur Schaden ohne bekannte Spielerherkunft.
  `WS2Crowd.cpp:4290-4296` (`CreditWaveWeaponDamage`, leere Herkunft mit
  bekanntem Besitzer, z. B. Henry) buchte denselben Schaden zusätzlich in
  `WaveUnattributedDamageTotal` und erzeugte damit eine Doppelanzeige
  (pro Spieler *und* global). Korrektur: in diesem Zweig nur noch in
  `WaveUnattributedDamageByPlayer` buchen. `CreditWaveUnattributedDamage`
  bleibt unverändert: mit Besitzer nur pro Spieler, ohne Besitzer nur global.
- **Henry-Test (`WS2WaveCombatReportHenryTest.cpp`):** Erwartung für den
  Biss mit Besitzer auf „global unverändert“ geändert; neuer zweiter Teil:
  derselbe `Bite`-Pfad ohne Besitzer (`OwnerPawn` und `GetOwner()` leer)
  muss nur den globalen Zähler erhöhen und keinen Spielerwert.
- **Capture-Test (`WS2WaveCombatReportTest.cpp`):** getrennte Fälle
  ergänzt – Henry mit Besitzer bleibt aus dem globalen Zähler, Schaden
  ohne Schützen bleibt im globalen Zähler; Parkname wird aus dem
  ermittelten Slot erwartet.
- **Parkname:** `CaptureWaveCombatReport` bildete den Fallbacknamen aus
  dem Listenindex (`Spieler %d`, `Index + 1`). Geparkte Spieler stehen
  aber appended am Listenende; ihr Name kam dadurch vom Index statt vom
  Sitz. Korrektur: Name aus `Row.Slot + 1` (der Slot wird bereits aus
  dem PlayerState bzw. aus `ParkedLanReconnectPlayers` ermittelt).
- **Läufe:** Editor-Build `Result: Succeeded`; danach einzeln
  `WS2.Combat.WaveReport.HenryBite` → `Result={Success}` und
  `WS2.Combat.WaveReport.Capture` → `Result={Success}` (Logzeiten
  20:04:51 bzw. 20:09:55). Der vorbestehende Reconnect-Test (v9, Exit 0)
  war vor diesen Änderungen bereits sicher beendet; keine UE-Prozesse
  liefen, Ports 27777/27778 waren frei. Kein Release, nichts committet.

