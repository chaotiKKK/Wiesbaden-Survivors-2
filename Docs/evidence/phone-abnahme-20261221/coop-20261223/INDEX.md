# LAN-Koop Windows-Shipping mit Poco F7 Pro (Telefon-Build 1.1.54), 23. Dezember 2026

## Ergebnis

Der Windows-Shipping-Build wurde aus dem aktuellen Branch-Stand (HEAD `e6f9a1a`,
Code `3a2db3a`, Release 1.1.55) mit **Projektversion 1.1.54** gebaut, damit
seine UE-Netzwerkversion zur installierten Telefon-APK 1.1.54 (Code 71) passt.
Der LAN-Koop mit dem Poco F7 Pro (`f030379a`) lief damit durchgehend:

- Telefon hostet (`LAN HOST bind=0.0.0.0:7777 local=192.168.1.157:7777
  arena=neroberg`, `LAN WAITING LOBBY role=host`, Leonidas).
- Windows-Shipping-Gast (`-ws2join=192.168.1.157 -ws2hero=david`, PID 3168)
  bleibt verbunden: Host `PLAYER JOIN slot=2 ... hero=david ... players=2`
  01:53:17, kein `PRUNE`/`LOGOUT` in der Sitzung.
- Gemeinsamer Lauf: `RUN START players=2 full=1 arena=neroberg hero=Leonidas
  run=930A384876314324AB2DA24138F75171 serial=1` 01:55:27; Welle 1, Shop
  (`SHOP intermission wave=1 revision=1 materials=55`), Bereitschaft beider
  Spieler (`SHOP player ready wave=1 revision=1` 01:56:47 bzw. `revision=2`
  01:57:04), Welle 2 (`WAVE START RESUME run=1 wave=2` 01:57:06,
  `WELLE 2 · PANZER · ELITEALARM`), Wellenbericht mit beiden Spielern
  (`WAVE REPORT wave=2 players=2 text=KAMPFBERICHT  ·  Welle 2`), Shop 2
  (`SHOP intermission wave=2 revision=3 materials=58`) und Vorschau Welle 3
  (`WELLE 3 · FERNKAMPF`) 01:57:31.
- Beide Seiten zeigen den Mitspieler im HUD (Telefon in
  `phone_03_run_start.jpg`: David 80/110 LP; Gast in `guest_02_wave2.jpg`:
  Leonidas 110/119 LP) und geteilte Ziele. Gespeicherte Screenshots: Telefon
  Lobby, Welle 1, Shop, Welle 2 und Titel; Gast Shop nach Welle 1 und Welle 2.

Der normale Release-Build `Dist/Release-1.1.55` (Projektversion 1.1.55,
Android-Code 72) bleibt unangetastet und passt zur Android-APK 1.1.55. Fuer
das Telefon mit APK 1.1.54 gilt der Kompatibilitaetsbuild
`Dist/Release-1.1.55-phone154/Windows/` (gitignoriert; Hashes in
[`build_compat.txt`](build_compat.txt)).

## Ursache der 1.1.54/1.1.55-Unvertraeglichkeit

UE5 bildet die Netzwerkversion in `FNetworkVersion::GetLocalNetworkVersion`
als CRC32 aus Projektname, `ProjectVersion`, NetCL und den
Network-Custom-Versions (Epic-Doku: [FNetworkVersion::GetLocalNetworkVersion]).
Die Telefon-APK 1.1.54 traegt `ProjectVersion=1.1.54`; der frisch gebaute
Windows-Shipping-Build 1.1.55 (Projektversion 1.1.55) wird deshalb schon beim
Handshake vom Host abgelehnt, bevor ein `PostLogin`/`PLAYER JOIN` auf dem
Telefon passiert.

Belege vor dem Fix (Windows-Shipping 1.1.55 aus `Dist/Release-1.1.55/Windows`,
Projektversion 1.1.55):

- `shipping_1155_before_fix_attempt1_trace.log` (PID 8992, Trace
  01:35:02–01:37:43; Join-Versuch 01:35:02–01:35:05) und
  `shipping_1155_before_fix_attempt2_trace.log` (PID 31980, Trace
  01:38:06–01:47:19; Join-Versuch 01:38:06):
  `LAN JOIN target=192.168.1.157:7777 hero=david`, lokaler Zwischenstand
  `ARENA MOOD arena=kurpark`, `LAN WAITING LOBBY role=client`, danach sofort
  `PRUNE player pawns 1 -> 0`, `LOGOUT`, zurueck ins Menue; das Telefon
  protokolliert keinen `PLAYER JOIN`.
- Gegenprobe mit geaenderter Projektversion 1.1.54 (Editor-`-game`-Gast aus
  demselben Quellstand, PID 41444, `editor_diagnostic_trace_projectversion_1154.log`):
  01:48:04 `LAN JOIN`; 01:48:20 Host `PLAYER JOIN slot=1 ... hero=david ...
  players=2`, Gast `LAN WAITING LOBBY role=client`; 01:48:21 Gast `ARENA MOOD
  arena=neroberg`. Der Gast blieb bis zum Beenden in der Lobby (Host
  `PRUNE 2 -> 1`, `LOGOUT` 01:49:47). Die Replikationsklassen des Branch-Stands
  passen also zur APK 1.1.54; nur die Projektversion blockierte.

[FNetworkVersion::GetLocalNetworkVersion]: <https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/FNetworkVersion/GetLocalNetworkVersion>

## Build

- Befehl: `PYTHONUTF8=1 py -3 Tools/release_build.py --version 1.1.55 --step
  buildcookrun --dist C:/WS2-WinShip-phone154 --ue-root D:/Epic-Unreal/UE_5.9`
  (BuildCookRun Shipping; Laufzeit 147,53 s, `BUILD SUCCESSFUL`, Exit 0).
- Einzige Aenderung am Arbeitsbaum waehrend des Builds: `Config/DefaultGame.ini`
  `ProjectVersion=1.1.54` statt `1.1.55`; danach mit
  `git checkout -- Config/DefaultGame.ini` zurueckgesetzt, Arbeitsbaum sauber.
- Ergebnis: `Dist/Release-1.1.55-phone154/Windows/` (aus
  `C:/WS2-WinShip-phone154/Release-1.1.55/Windows` verschoben, 841 MiB).
  Details, Hashes und Log-Auszug: [`build_compat.txt`](build_compat.txt).

## Testaufbau

- Telefon: Poco F7 Pro (`f030379a`), APK `de.wiesbadensurvivors.ws2`
  Version 1.1.54 / versionCode 71 (`lastUpdateTime=2026-12-22 23:03:59`),
  `wlan0` `192.168.1.157/24`. Host per Touch: Titel -> `MEHRSPIELER · ONLINE /
  LAN` -> `FIGUR BESTAETIGEN` (Leonidas) -> `ONLINE-PARTIE ERÖFFNEN`
  (01:34:29). Temporäre `UECommandLine.txt` (82 Bytes, danach entfernt):
  `-ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2CoopTrace.log
  -ws2invuln=1`; App-Start 01:32:18, PID 20827.
- PC: `192.168.1.89/24`, Windows-Shipping-Gast aus
  `Dist/Release-1.1.55-phone154/Windows/WiesbadenSurvivors2.exe` (waehrend des
  Laufs noch unter `C:\WS2-WinShip-phone154\...`, danach verschoben) mit
  `-ws2join=192.168.1.157 -ws2hero=david -windowed -ResX=1280 -ResY=720
  -UserDir=... -ws2trace=...`; Start 01:53:14, PID 3168, eigenes UserDir.
- Bedienung: Telefon per ADB-Touch; Gastfenster per Maus (Ziehen der
  Bildlaufleiste, Klick auf `BEREIT` 01:53, spaeter `Fertig` im Shop).
  Keine Firewall- oder Netzwerkaenderungen.

## Ablauf (Trace-Auszug)

- 01:53:14 Gast: `LAN JOIN target=192.168.1.157:7777 hero=david`; 01:53:17
  lokaler Zwischenstand beendet, dann `TRACE PC ... auth=0 netmode=3`,
  `ARENA MOOD arena=neroberg`, `LAN WAITING LOBBY role=client`.
- 01:53:17 Host: `PLAYER JOIN slot=2 name=WS2PlayerController_2147481544
  hero=david pawn=WS2PlayerPawn_2147481538 players=2 mod=0`.
- 01:53–01:54 Lobby mit zwei Spielern (Host-Trace `PLAYER JOIN slot=2 ...
  players=2`): `phone_01_lobby_2p.jpg` zeigt Chat und Wartezeit-Minispiel mit
  `BEREIT`, `phone_02_ready.jpg` zeigt `BEREITSCHAFT AUFHEBEN` und `PARTIE
  STARTEN` aktiv. Die Spielerliste selbst ist nicht als Screenshot gesichert;
  das Gastfenster im Lobby-Zustand ebenfalls nicht.
- 01:55:27 Host: `RUN START players=2 full=1 arena=neroberg hero=Leonidas
  run=930A384876314324AB2DA24138F75171 serial=1`, `WAVE CLOCK mode=timed
  seconds=20.00 wave=1`. Screenshot: `phone_03_run_start.jpg` (Leonidas
  110/110 LP, David 80/110 LP, Besiegt 2, Material 48). Ein Gast-Blick auf
  Welle 1 wurde live gesehen (David 81/119 LP, Leonidas 110/119 LP, Besiegt 8,
  Material 54, 54/55 Gegner, 61 FPS), aber nicht als Datei gesichert.
- 01:55:47 Host: `SHOP intermission wave=1 revision=1 materials=55`,
  `WAVE PREVIEW wave=2 ... WELLE 2 · PANZER · ELITEALARM`. Screenshots:
  `phone_04_shop_wave1.jpg` (Material 55) und `guest_01_shop_wave1.jpg`
  (Material 59, persoenliches Angebot, `Fertig`, Vorschau `WELLE 2 · PANZER ·
  ELITEALARM`).
- 01:56:47 Host bereit (`SHOP player ready wave=1 revision=1`); 01:57:04
  Gast bereit (`SHOP player ready wave=1 revision=2`, `WAVE START PREP run=1
  wave=2 seconds=1.500 deadline=1356.682`); 01:57:06 `WAVE START RESUME run=1
  wave=2 now=1356.685`, `WAVE CLOCK mode=timed seconds=24.98 wave=2`.
- 01:57:23 Welle 2 auf beiden Seiten: `phone_05_wave2.jpg` (Welle 2 ·
  Elitealarm, Kopfgeld/Elite, `DAVID IST WIEDER DA`) und `guest_02_wave2.jpg`
  (Welle 2 · Elitealarm, David 37/110 LP, Leonidas 110/119 LP; Host zeigt
  David 110/110 LP).
- 01:57:31 Host: `WAVE REPORT wave=2 players=2 text=KAMPFBERICHT  ·  Welle 2`,
  `SHOP intermission wave=2 revision=3 materials=58`, `WAVE PREVIEW wave=3
  boss=0 event=none pattern=FERNKAMPF headline=WELLE 3 · FERNKAMPF`.
  01:59:02 Host `WS2 GUNPLAY ... shots=198 hits=879 kills=12`; Gast 01:59:05
  beendet.

Vollstaendige Traces: [`host_trace_full.log`](host_trace_full.log) (1964
Zeilen; enthaelt ab 01:48:20 auch die Editor-Gegenprobe mit Slot 1) und
[`guest_compat_trace_full.log`](guest_compat_trace_full.log) (1330 Zeilen).

## Aufraeumen und Endstand am Telefon

1. 01:59:05 Windows-Gast beendet; Telefon-App per `am force-stop` gestoppt;
   `UECommandLine.txt` und `WS2CoopTrace.log` aus dem App-Ordner entfernt.
   `Saved/WS2/` enthaelt nur `LastCrash.txt`, `Perf.json`, `SessionState.txt`.
2. `adb logcat -c`, kalter Start 01:59:26 (PID 25081): Logcat
   `[GameActivity] Using APK commandline` und `Parsing commandline:
   -project="../../../WiesbadenSurvivors2/WiesbadenSurvivors2.uproject"`
   (`final_logcat_commandline.txt`); `topResumedActivity=...GameActivity`.
   Titelmenue `Version 1.1.54` bei 100 % Schrift ohne Hochkontrast
   (`phone_06_final_title.jpg`); Update-Hinweis 1.1.55 sichtbar, nicht
   heruntergeladen.
3. Spielstaende unveraendert: `saves_before.sha256` und `saves_after.sha256`
   sind fuer alle 10 `.sav`-Dateien bytegleich. `GameUserSettings.ini`
   (`GameUserSettings.final.ini`, 8352 Bytes, SHA-256 `7595ae39…593b2`):
   `TextPercent=100`, `InterfaceScalePercent=100`, `HighContrast=False`,
   `ColorVision=0`, `LowVision=False`, `PixelFilter=False`,
   `ResolutionQuality=100`, `AutoQuality=True`; die Engine hat die
   Skalierstufen automatisch auf `sg.*=0` und `EffectDensity=minimal` gesetzt.
   Gegenueber der INI vom 22. Dezember (`GameUserSettings.final-standard.ini`)
   sind ausserdem `tag`/`Notes` unter `[WS2.ReleaseNotes]` auf 1.1.55
   aktualisiert (der Update-Check der App hat die Release-Notizen beim Start
   gecacht; kein Download/Install) und `RelayPublicServer=` leer ergaenzt; alle
   Anzeige- und Bedienhilfe-Werte sind unveraendert.

## Dateien

- `build_compat.txt` – Buildbefehl, Ergebnis, Pfade, SHA-256-Werte, Vergleich
  mit dem unveraenderten 1.1.55-Release und der APK 1.1.54.
- `release_buildcookrun_phone154.log` – BuildCookRun-Log (Kopie von
  `Build/release_buildcookrun_phone154.log`, Zeilenenden LF).
- `host_trace_full.log` – Telefon-Trace (Host, PID 20827) mit Editor-Gegenprobe
  und Shipping-Koop.
- `guest_compat_trace_full.log` – Windows-Shipping-Gast (PID 3168, Projekt-
  version 1.1.54).
- `shipping_1155_before_fix_attempt1_trace.log`,
  `shipping_1155_before_fix_attempt2_trace.log` – Fehlversuche des normalen
  Shipping-Builds 1.1.55 (Projektversion 1.1.55).
- `editor_diagnostic_trace_projectversion_1154.log` – Editor-`-game`-Gegenprobe
  mit Projektversion 1.1.54 (Lobby-Beitritt 01:48:20).
- `phone_01_lobby_2p.jpg` (Lobby, `BEREIT`), `phone_02_ready.jpg`
  (`BEREITSCHAFT AUFHEBEN`/`PARTIE STARTEN` aktiv), `phone_03_run_start.jpg`
  (Welle 1), `phone_04_shop_wave1.jpg` (Shop 1), `phone_05_wave2.jpg`
  (Welle 2), `phone_06_final_title.jpg` (Kaltstart) – Telefon-Screenshots
  (1600x720-JPG der 3200x1440-Screencaps).
- `guest_01_shop_wave1.jpg` (Shop nach Welle 1), `guest_02_wave2.jpg`
  (Welle 2) – Fenster-Screenshots des Windows-Shipping-Gasts (1280x755).
- `phone_state.txt`, `final_logcat_commandline.txt`,
  `saves_before.sha256`, `saves_after.sha256`,
  `GameUserSettings.final.ini` – Geraete- und Endstand.

## Offen

- Telefon ist weiter auf APK 1.1.54; das In-App-Update auf 1.1.55 (Code 72)
  ist weiterhin nicht am Geraet durchlaufen. Nach einem Update auf 1.1.55
  passt der normale Release-Build `Dist/Release-1.1.55` (Projektversion
  1.1.55) zur Telefon-APK; der Kompatibilitaetsbuild ist fuer APK 1.1.54.
- Die Telefon-Einstellungen wurden in diesem Lauf nicht veraendert; die
  Punkte BINKA 40, Empfaenger-Flash der Schelle und menschliche Testrunde
  bleiben wie in [`../INDEX.md`](../INDEX.md) offen.
