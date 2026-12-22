# Layout-Fixes am Telefon (Poco F7 Pro, 22. Dezember 2026)

Gerät: Poco F7 Pro (`f030379a`), 3200×1440, Paket `de.wiesbadensurvivors.ws2`.
Installierter Build:
`C:/WS2-Android-1.1.54-layoutfix-20261222/WiesbadenSurvivors2-Android-arm64.apk`,
262.242.935 Bytes, 22. Dezember 2026 23:03, Version 1.1.54 / Code 71,
SHA-256 `59a5e33fcf859c13de1557a142bae7e08b9812510581b738040768c27bd6da2d`.
Build-Log `Build/layoutfix_android_package_20261222.log`:
`PACKAGE_EXIT=0`, `BuildCookRun time: 221.26 s`,
`Android package verified`. Installation per `adb -s f030379a install -r`
(Success; installiertes `base.apk` 262.242.935 Bytes,
`lastUpdateTime=2026-12-22 23:03:59`). Datenblieb erhalten:
`GameUserSettings.ini` und Spielstände bytegleich, direkt nach der
Installation keine `UECommandLine.txt`. Einzelheiten: `build_info.txt`.

Nach den Layout-Tests folgte am 22. Dezember 2026 23:58 der MuzzleProof-Lauf
`fused-held` mit demselben APK und danach ein zweiter Reset mit finalem
Kaltstart am 23. Dezember 2026 00:04: Proof, Rohdaten und Shots:
[`../muzzleproof-20261222/INDEX.md`](../muzzleproof-20261222/INDEX.md). Die
Abschnitte „Reset und finaler Kaltstart“, `final_coldstart_*.jpg`,
`final_logcat_*.txt`, `GameUserSettings.final-standard.ini`, `device_state.txt`
und `checks.txt` beziehen sich auf diesen zweiten, finalen Kaltstart.

Vor den Aufnahmen standen die Abnahmewerte `TextPercent=135`,
`InterfaceScalePercent=80` (HUD) und `HighContrast=True`
(`GameUserSettings.layout-135-hc.ini`). Alle Aufnahmen sind echte
Touch-Auslösung auf dem Gerät (PNG-Screencaps 3200×1440, hier als 1600×720
JPG verkleinert; die `*_crop.jpg` sind Ausschnitte).

## Baufixes für den Shipping-Build

Der erste Build des Arbeitsstands scheiterte im Shipping-Compile
(`WS2Hud.cpp`: 19× out-of-line definition ohne Deklaration in
`UE_BUILD_SHIPPING`; `WS2UpgradeFeel.cpp`: `-Wunreachable-code-return` in
einer `const`-Prüfung). Nur dafür wurden zwei minimale Guards gesetzt, keine
Layout-Änderung:

1. `Source/WS2UI/Private/WS2Hud.cpp`: `#if !UE_BUILD_SHIPPING` vor
   `SWS2Hud::IsPrimaryUpgradeBadgeVisible()` bis nach
   `GetResultSummaryDisplayTextForTest()` (die Header-Deklarationen in
   `WS2Hud.h` sind bereits so geguardet).
2. `Source/WS2Core/Private/WS2UpgradeFeel.cpp`: `static_assert` für
   `ReduceFlashPulseScale`; die `Fallback`-Prüfung nutzt eine lokale
   nicht-`const` Kopie (`FallbackCheck`).

## Fix 4 + Fix 2: LAN-Koop (Lauf L1)

Temporäre `UECommandLine.txt` (84 Bytes, danach entfernt):
`-ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2LayoutTrace.log -ws2invuln=1`.
App-PID 30100. Trace: `STARTUP studio` 23:05:31 → `STARTUP title canLoad=1`
23:05:35; `LAN HOST bind=0.0.0.0:7777 local=192.168.1.157:7777 arena=neroberg`
23:15:45; `LAN WAITING LOBBY role=host`; `PLAYER JOIN slot=3
name=... hero=david pawn=... players=2` 23:27:36; `RUN START players=2
full=1 arena=neroberg hero=Leonidas run=77028C0FD1BB4E2FB367A73DFE38AD19
serial=1` 23:31:32; `SHOP intermission wave=1 revision=1 materials=58`
23:31:52; `SHOP player ready wave=1 revision=1` 23:32:23. Vollständig:
`l1_lan_host_trace_full.txt`.

- **Fix 4 (Lobby-Fußzeile):** `fix4_lobby_memory_footer.jpg` zeigt die
  Wartelobby `WARTEZEIT · KURPARK-MEMORY` unten mit der Fußzeile
  „Optional, ohne Vorteil. Start und Chat laufen weiter. Paare: Rathaus,
  Brunnen und Rad.“ und Kartenstatus `?`. `fix4_lobby_memory_wordlabels.jpg`
  zeigt zwei aufgedeckte Karten mit den Wörtern `BRUNNEN` und `RATHAUS`
  (Wortlabels statt Ersatzglyphen).
- **Fix 2 (Koop-Shop `Fertig` neben `Chat`):**
  `fix2_shop_coop_fertig_chat.jpg` und `fix2_shop_coop_footer_crop.jpg`
  zeigen den Koop-Shop bei 135 %/HC: Fußzeile links `Neue Angebote ·
  7 Material`, rechts `Waffen fusionieren`, `Fertig` (Gerätekoordinaten
  ca. x 2574–2804) und `Chat` (ca. x 3000–3156, Chat-Widget des
  LAN-Koop) mit sichtbarem Abstand, ohne Überdeckung. Danach per Touch auf
  `Fertig` (2686,1364) → Trace `SHOP player ready wave=1 revision=1`.
  `l1_host_lobby_ready.jpg` zeigt die Host-Lobby mit `BEREITSCHAFT
  AUFHEBEN` und aktivem `PARTIE STARTEN`.
- **Gast:** Der Windows-Shipping-Build 1.1.54 (20. Dezember, `Dist`) ist mit
  dem 22.-Dezember-Build **nicht netzwerkkompatibel**: Zwei Beitritte
  (`-ws2join=192.168.1.157 -ws2hero=david`) endeten auf beiden Seiten direkt
  nach dem Login (`PLAYER JOIN slot=1/2 ... players=2` 23:21:18 bzw.
  23:24:49, danach `PRUNE player pawns 2 -> 1`, `LOGOUT`; im
  Host-Trace `l1_lan_host_trace_full.txt`). Die Replikationsklassen des
  Arbeitsstands weichen vom 20.-Dezember-Build ab (`WS2GameState.h`,
  `WS2GameMode.h`, `WS2PlayerPawn.h` und `WS2PlayerController.h` sind im
  Arbeitsstand geändert). Als passender Gast lief deshalb der **Editor-`-game`-Client aus
  demselben Quellstand** (`UnrealEditor.exe WiesbadenSurvivors2.uproject -game
  -ws2join=192.168.1.157 -ws2hero=david -windowed -ResX=1600 -ResY=720
  -UserDir=... -ws2trace=...`; PID 40328, Editor-Module 22. Dezember
  21:53–22:59 gebaut). Er blieb in der Lobby (`LAN WAITING LOBBY
  role=client`, `ARENA MOOD arena=neroberg`), wurde per echtem Mausklick auf
  `BEREIT` bereit (`David · BEREIT`), danach startete der Host. Gast-Trace:
  `l1_lan_editor_guest_trace_full.txt`.

## Fix 3 + Fix 1: Einzelspieler Elite + Shop (Lauf L2)

Temporäre `UECommandLine.txt` (152 Bytes, danach entfernt):
`-ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2LayoutTrace.log
-ws2invuln=1 -ws2elite=1 -ws2hero=leonidas -ws2arena=neroberg -ws2shoptestsolo=1`.
App-PID 3431, Start 23:33:10. Trace:
`BOUNTY SPAWN wave=1 enemy=mirror affix=BRUTAL reward=+18 Material
window=20.0 slot=0 pos=250,475`, `RUN START players=1 full=1 arena=neroberg
hero=Leonidas run=5027799B9DCD4C609AE981FC3B46B1AF serial=1`,
`WAVE CLOCK mode=timed seconds=20.00 wave=1`, `BOUNTY EXPIRE wave=1
enemy=Spiegelgänger`, `SHOP intermission wave=1 revision=1 materials=52`,
`WAVE PREVIEW wave=2 ... event=elitealarm pattern=PANZER headline=WELLE 2 ·
PANZER · ELITEALARM`, `SHOP player ready wave=1 revision=1` (23:34:40);
Welle 2: `BOUNTY SPAWN wave=2 enemy=mirror affix=ROBUST reward=+1
Gratis-Reroll window=25.0 slot=0 pos=556,1319`, `BOUNTY KILL wave=2
enemy=mirror material=0 freererolls=1 secondsLeft=5.77`, `WAVE REPORT
wave=2`, `SHOP intermission wave=2 revision=2 materials=61`. Vollständig:
`l2_solo_elite_trace_full.txt`.

- **Fix 3 (Kopfgeld/Elite/Schadenszahlen):**
  `fix3_wave2_bounty_elite_damage.jpg` und
  `fix3_wave2_bounty_elite_damage_b.jpg` zeigen Welle 2 bei 135 %/HC. Erstes
  Bild: Kopfgeld-Panel `KOPFGELD · Spiegelgänger · 21 s` / `Belohnung: +1
  Gratis-Reroll · markierte Elite besiegen`, darunter die getrennte
  Elite-Leiste `ELITE · Spiegelgänger · 85 %`, im Spielfeld darunter die
  Schadenszahlen `9 x3`, `4 x2` und `3`. Zweites Bild: `13 s` / `42 %` mit
  Schadenszahl `1224`. Keine Überlappung von Schadenszahlen mit
  Kopfgeld-Panel oder Elite-Leiste.
- **Fix 1 (Fusions-Rezeptzeile):** Im Shop (Welle 2,
  `l2_shop_wave2_solo.jpg`) per Touch auf `Waffen fusionieren` (2598,1364)
  in den Fusionsmodus. `fix1_fusion_recipe_page1.jpg` und
  `fix1_fusion_recipe_page1_crop.jpg`: Zeile `‹ 1/5 REZEPT · Gewitterstrahl ·
  GLEICH SO WEIT 0/1 · Fehlt nur noch: Teslaspule – Löschwasser trifft mit
  einem kurzen elektrischen Impuls.` vollständig, `›` und `ZIEL` sichtbar.
  Touch auf `›` (2913,1122) → `fix1_fusion_recipe_page2.jpg`/`_crop.jpg`:
  `2/5 REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Fehlt:
  Feuerwehrflammer, Frostkanone – Dartpfeile entzünden und verlangsamen
  Gegner.` vollständig, `‹`/`›`/`ZIEL` sichtbar. Touch auf `‹` (316,1122)
  führt zurück auf Seite 1/5.

## Reset und finaler Kaltstart

Erster Reset nach den Layout-Tests (22. Dezember 2026 ca. 23:37): `am
force-stop`, Standard-INI zurückgespielt, `UECommandLine.txt` und
`WS2LayoutTrace.log` entfernt. Danach folgte der MuzzleProof-Lauf `fused-held`
(22. Dezember 2026 23:58–23:58:42; Belege in
[`../muzzleproof-20261222/INDEX.md`](../muzzleproof-20261222/INDEX.md)).

Zweiter Reset und finaler Kaltstart (23. Dezember 2026):

1. `am force-stop`, dann die Standard-INI erneut zurückgespielt (bytegleich mit
   der vor den Layout-Tests gesicherten Geräte-INI, 8410 Bytes, SHA-256
   `7c9da67c4a68e7159170cf095b1308631ebe54699b5eafe60acffbac30927c96`; Datei
   `GameUserSettings.standard-before-layout.ini` in diesem Ordner). Entfernt
   wurden `UECommandLine.txt`, `WS2MuzzleTrace.log`, `WS2LayoutTrace.log`
   (nicht vorhanden), `WS2PackageTrace.log` (alter Proof-Trace vom
   21. Dezember, 640.587 Bytes) und `Saved/WS2/MuzzleProof/` (Proof-Log und
   70 Shots); im App-Ordner liegt keine `*commandline*`- und keine
   Proof-/Trace-Datei mehr, extern ebenfalls nicht. Die temporären
   `/data/local/tmp`-Dateien wurden entfernt. `Saved/WS2/` enthält nur
   `LastCrash.txt`, `Perf.json`, `SessionState.txt`.
2. `adb logcat -c`, dann Start per `am start` am 23. Dezember 2026 00:04:16
   (PID 10321). Logcat (`final_logcat_commandline.txt`, 2 Treffer aus 5557
   Zeilen; Rohdatei `final_logcat_full.txt`):
   `[GameActivity] Using APK commandline` und
   `[GameActivity] Parsing commandline:
   -project="../../../WiesbadenSurvivors2/WiesbadenSurvivors2.uproject"` – nur
   die APK-Kommandozeile, keine `UECommandLine.txt`. Screenshots:
   `final_coldstart_intro.jpg` (Screencap 00:04:19, ca. 3 s nach dem
   Startbefehl 00:04:16, „SEBBO'S chaotiKKK GAMESTUDIO PRÄSENTIERT“) und
   `final_coldstart_title.jpg` (Screencap 00:04:27, ca. 11 s nach dem
   Startbefehl; Titelmenü `Version 1.1.54` bei 100 % Schrift ohne
   Hochkontrast; beide 3200×1440 aufgenommen, hier als 1600×720-JPG).
3. Endstand am Gerät (`checks.txt`, `device_state.txt`):
   `topResumedActivity=...GameActivity` (PID 10321); keine Trace-Datei und
   kein `Saved/WS2/MuzzleProof` mehr; `GameUserSettings.ini` 8306 Bytes,
   SHA-256 `c77c874a1579dc8bda2a7732bd9db271f4bdd671ac16d85ac1d56139d3613533`
   (`GameUserSettings.final-standard.ini`; Inhalt identisch mit der
   Standard-INI, nur Zeilenenden LF statt CRLF): `TextPercent=100`,
   `InterfaceScalePercent=100`, `HighContrast=False`, `LowVision=False`,
   `ColorVision=0`, `sg.*=2` außer `ResolutionQuality=100`,
   `PixelFilter=False`, `AutoQuality=True`, `EffectDensity=full`. Die App
   bleibt im Titelmenü geöffnet; Spielstände unangetastet.

## Belege in diesem Ordner

- `fix4_lobby_memory_footer.jpg`, `fix4_lobby_memory_wordlabels.jpg` –
  Lobby-Fußzeile und Wortlabels.
- `fix2_shop_coop_fertig_chat.jpg`, `fix2_shop_coop_footer_crop.jpg` –
  Koop-Shop `Fertig` links von `Chat`.
- `fix3_wave2_bounty_elite_damage.jpg`,
  `fix3_wave2_bounty_elite_damage_b.jpg` – Kopfgeld, Elite-Leiste,
  Schadenszahlen.
- `fix1_fusion_recipe_page1.jpg`, `fix1_fusion_recipe_page1_crop.jpg`,
  `fix1_fusion_recipe_page2.jpg`, `fix1_fusion_recipe_page2_crop.jpg` –
  Rezeptseiten 1/5 und 2/5 vollständig.
- `l1_host_lobby_ready.jpg` – Host-Lobby bereit; `l2_shop_wave2_solo.jpg` –
  Solo-Shop mit `Waffen fusionieren`.
- `l1_lan_host_trace_full.txt` (1095 Zeilen),
  `l1_lan_editor_guest_trace_full.txt` (606 Zeilen),
  `l2_solo_elite_trace_full.txt` (1111 Zeilen).
- `final_coldstart_intro.jpg`, `final_coldstart_title.jpg` (zweiter, finaler
  Kaltstart 23. Dezember 2026 00:04), `final_logcat_commandline.txt`,
  `final_logcat_full.txt` (vollständiges Logcat, 5557 Zeilen).
- MuzzleProof `fused-held` (22. Dezember 2026 23:58):
  [`../muzzleproof-20261222/INDEX.md`](../muzzleproof-20261222/INDEX.md) –
  Proof-Log, Trace, Logcat, 5 gehaltene Shots, Schuss-Shots.
- `GameUserSettings.layout-135-hc.ini`,
  `GameUserSettings.standard-before-layout.ini` (vor den Layout-Tests gesicherte
  Geräte-INI, 8410 Bytes CRLF, SHA-256 `7c9da67c…7c96`),
  `GameUserSettings.final-standard.ini`, `device_state.txt` (Live-adb-Stand
  nach dem finalen Kaltstart: Version/Code, `lastUpdateTime`,
  `base.apk`-Größe, Vordergrundaktivität/PID, INI-Hash, keine Trace-,
  Commandline- oder MuzzleProof-Datei), `checks.txt`, `build_info.txt`.
- **Grenze der L1/L2-Belege:** Die Logcat-Zeile
  `Using commandline from: .../UECommandLine.txt` der beiden Zwischenläufe
  wurde nicht archiviert (der Logcat-Puffer wurde vor dem finalen Kaltstart
  geleert). L1/L2 sind über die Trace-Header mit PID 30100 bzw. 3431, die
  Wirkung der Flags im Trace (`RUN START`, `BOUNTY SPAWN`, `SHOP
  intermission`), die Screenshots und `GameUserSettings.layout-135-hc.ini`
  belegt. Der MuzzleProof-Lauf ist mit Start-Logcat, Trace und Proof-Log
  belegt (`../muzzleproof-20261222/`), der finale Kaltstart mit Logcat,
  Screenshots, `device_state.txt` und INI-Dateien.
