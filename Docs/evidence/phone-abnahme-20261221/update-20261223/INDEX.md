# In-App-Update 1.1.54 → 1.1.55 und Sichtprüfung 1.1.55 am Poco F7 Pro (23. Dezember 2026)

## Ergebnis

Das Poco F7 Pro (`f030379a`, 3200×1440, `192.168.1.157`, Paket
`de.wiesbadensurvivors.ws2`) hat sich am 23. Dezember 2026 per
**In-App-Update** von 1.1.54 (Code 71) auf die veröffentlichte
**1.1.55-APK (Code 72, 262.243.935 Bytes, SHA-256
`a13639134c545ac10a5f8fc05b3b45517ec2773a91f10c0dfcc13e14f4c8a62f`)**
aktualisiert. Der In-App-Weg lief vollständig durch; `adb install -r` war nicht
nötig. Danach waren Start, Titelmenü, alle vier Layout-Fixes (bei 135 %/HUD
80 %/Hochkontrast) und der Endstand auf Standardwerten belegt.

### In-App-Update 1.1.54 → 1.1.55

- **Vorher:** 1.1.54/Code 71, `lastUpdateTime=2026-12-22 23:03:59`,
  `firstInstallTime=2026-12-09 19:53:40`, Signatur `7c25a7d9`, `base.apk`
  262.242.935 Bytes, SHA-256 `59a5e33f…da2d`; 10 Spielstände
  (`pre_saves.sha256`), Standard-INI `7595ae39…593b2` mit
  `SeenVersion=1.1.54`.
- **Update-Hinweis:** `update_01_banner_1154.jpg`: „Version 1.1.55 ist
  verfügbar · 250 MB · Download über WLAN empfohlen.“ mit `HERUNTERLADEN`.
- **Download und Fortsetzen:** Start 02:24:38 (`update_00_start_2pct.jpg`,
  2 %). Bei 44 % (112,5 / 250,1 MiB)
  per `am force-stop` abgebrochen (02:25:15); die `.part`-Datei blieb mit
  121.794.807 Bytes liegen (`part_after_kill.txt`). Neustart 02:25:27
  (PID 28998) zeigte wieder das Banner, ohne Auto-Download
  (`update_03_after_restart.jpg`). Nach Tipp auf `HERUNTERLADEN` lief der
  Download ab dem alten Offset weiter: sofort 53 % / 134,2 MiB
  (`update_04_resume.jpg`), `.part` wuchs auf 157.561.712 Bytes
  (`part_after_resume_tap.txt`).
- **Prüfung:** `update_05_verified.jpg`: „Version 1.1.55 geprüft. APK
  installieren.“; Download-Datei
  `Updates/WiesbadenSurvivors2-1.1.55-Android-arm64.apk`, 262.243.935 Bytes,
  SHA-256 auf dem Telefon = veröffentlichte APK (`phone_downloaded_sha256.txt`,
  `Dist/WiesbadenSurvivors2-1.1.55-Android-arm64.apk`).
- **Systemkette:** Tipp auf `UPDATE INSTALLIEREN` 02:27:03 (`canRequestPackageInstalls`
  war bereits `true`). Logcat:
  `WS2UpdateInstall(28998): installer opened path=…/WiesbadenSurvivors2-1.1.55-Android-arm64.apk authority=de.wiesbadensurvivors.ws2.ws2update`.
  Android zeigte den Resolver „Öffnen mit“ (`install_01_chooser.jpg`:
  Paketinstallationsprogramm, Archiv-Betrachter, ASCII Camera) → `Einmalig`
  → Google-Paketinstaller „Diese App aktualisieren?“ (`install_02_confirm.jpg`)
  → `Aktualisieren` (02:27:58).
- **Installation 02:28:05:** PackageManager-Log „Update package
  de.wiesbadensurvivors.ws2 …“ und „installation completed for
  package:de.wiesbadensurvivors.ws2“ 02:28:05. Danach: `versionCode=72`,
  `versionName=1.1.55`, `lastUpdateTime=2026-12-23 02:28:05`,
  `firstInstallTime=2026-12-09 19:53:40` unverändert, Signatur `7c25a7d9`
  gleich; neue `base.apk` 262.243.935 Bytes, SHA-256 `a1363913…a62f` =
  veröffentlichte APK. App-Neustart PID 30293 mit `[GameActivity] Using APK
  commandline` 02:28:06.
- **MIUI-Zwischendialog (nicht App-Fehler):** Nach der Installation zeigte
  Mi Protect „Riskante App“ (Version 1.1.55, Quelle unbekannt;
  `install_03_miui_risk.jpg`) → `Überspringen` → „Scan überspringen?“
  (`install_04_miui_skip_confirm.jpg`) → `Überspringen` → zurück im Spiel
  (`install_05_return.jpg`).
- **Nach dem Update:** Titelmenü „Version 1.1.55“ ohne Update-Banner
  (`post_update_title_1155.jpg`). Die 10 Spielstände sind byte-identisch mit
  vorher (`post_saves.sha256`); die INI änderte sich nur in
  `SeenVersion=1.1.54` → `1.1.55` (8352 Bytes, sonst gleich;
  `GameUserSettings.standard-1.1.55.ini`, SHA-256 `9d3a8c74…`). Im
  `Updates/`-Ordner sind die alten `.part`-Reste bereinigt; alte APKs und die
  neue 1.1.55-APK blieben liegen (`updates_dir_after.txt`).
- **Kaltstart 02:29:59** (PID 30844): Intro → Titel „Version 1.1.55“
  (`coldstart_01_intro.jpg`, `coldstart_02_title.jpg`); Logcat 6883 Zeilen,
  nur die APK-Kommandozeile (`coldstart_logcat_commandline.txt`).

### Layout-Fixes der 1.1.55 bei 135 %/HUD 80 %/Hochkontrast

Voreingestellt mit `GameUserSettings.layout-135-hc-1.1.55.ini`
(`TextPercent=135`, `InterfaceScalePercent=80`, `HighContrast=True`,
SHA-256 `08ba0b6f…`). Aufnahmen per ADB-Touch; die JPGs sind auf 1600×720
verkleinerte Fassungen der 3200×1440-Screencaps (Hochformat: 720×1600 aus
1440×3200).

- **Fix 1 · Fusionsrezepte:** Rezeptleiste vollständig lesbar, kein
  Abschneiden/Überlappen; `1/5 REZEPT · Gewitterstrahl · GLEICH SO WEIT 0/1 ·
  Fehlt nur noch: Teslaspule — Löschwasserstrahl trifft mit einem kurzen
  elektrischen Impuls.` (`fix1_recipe_page1.jpg`) und `2/5 REZEPT ·
  Thermoschock-Darts · SAMMELN 0/2 · Fehlt: Feuerwehrflamme, Frostkanone —
  Dartpfeile entzünden und verlangsamen Gegner.` (`fix1_recipe_page2.jpg`),
  jeweils mit `Rezepte schließen`, `Fusion abbrechen` und `Fertig`.
- **Fix 2 · Koop-Shop `Fertig` links von `Chat`:** LAN-Koop L1 mit dem
  Telefon als Host (Leonidas) und dem Windows-Shipping 1.1.55
  (`Dist/Release-1.1.55/Windows`, Gast David, PID 11584,
  `-ws2join=192.168.1.157 -ws2hero=david -windowed -ResX=1280 -ResY=720
  -ws2trace=…`). Host 02:34:56 `LAN HOST bind=0.0.0.0:7777
  local=192.168.1.157:7777 arena=neroberg`; Gast 02:36:55 beigetreten
  (`guest_coop_trace_full.log`: `LAN JOIN target=192.168.1.157:7777
  hero=david`, `ARENA MOOD arena=neroberg`, `LAN WAITING LOBBY role=client`;
  Host live: `PLAYER JOIN slot=1 … hero=david … players=2 mod=0`). Beide
  bereit (`l1_host_ready.jpg` Telefon; Gastfenster `BEREIT` /
  `BEREITSCHAFT AUFHEBEN`), Start 02:38:30 `RUN START players=2 full=1
  arena=neroberg hero=Leonidas run=5DECF2538B994C5D8FA79CF154E82874 serial=1`,
  Shop 02:38:50 `SHOP intermission wave=1 revision=1 materials=54`. Im Shop
  `fix2_shop_coop_fertig_chat.jpg`: `Waffen fusionieren`, `Fertig`, danach
  `Chat` — `Fertig` steht klar links von `Chat`, ohne Überlappung; oben
  „DAVID IST WIEDER DA · WIEDER IM KAMPF“.
- **Fix 3 · Welle 2 Kopfgeld/Elite/Schadenzahlen:** Solo-Lauf L2 (Leonidas,
  `-ws2invuln=1 -ws2elite=1 -ws2hero=leonidas -ws2arena=neroberg
  -ws2shoptestsolo=1`, PID 2502). `fix3_wave1_bounty_elite.jpg` (Welle 1:
  KOPFGELD „Spiegelgänger · 7 s“, darunter getrennt `ELITE · Spiegelgänger ·
  93 %`), `fix3_wave2_bounty_elite_a.jpg` (Welle 2: KOPFGELD „22 s“, `ELITE ·
  Spiegelgänger · 84 %`, Schadenszahlen `6 ×2`) und
  `fix3_wave2_bounty_elite_b.jpg` (KOPFGELD „18 s“, `ELITE · Spiegelgänger ·
  74 %`, Schadenszahlen `41 ×16`, `8`): Kopfgeldpanel, Elite-Leiste und
  Schadenszahlen überlappen einander nicht. Trace: `BOUNTY SPAWN wave=2
  enemy=mirror affix=ROBUST reward=+1 Gratis-Reroll window=25.0 slot=0
  pos=556,1319` 02:41:01, `BOUNTY KILL wave=2 enemy=mirror material=0
  freererolls=1 secondsLeft=5.77` 02:41:21.
- **Fix 4 · LAN-Wartelobby (L1):** `fix4_lobby_footer.jpg`: Fußzeile
  „Optional, ohne Vorteil. Start und Chat laufen weiter. Paare: Rathaus,
  Brunnen und Rad.“ vollständig sichtbar, 6 Karten `?`, Buttons `BEREIT` /
  `PARTIE STARTEN` / `LOBBY VERLASSEN` und Chat. `fix4_lobby_memory_wordlabels.jpg`:
  aufgedeckte Karten zeigen die Wortlabels `RATHAUS` und `BRUNNEN` (keine
  Ersatzglyphen).
- **L2-Trace** (`host_solo_trace_full.log`, 1110 Zeilen, 02:39:21–02:41:50,
  PID 2502): `RUN START players=1 full=1 arena=neroberg hero=Leonidas
  run=028398CED11D49A093A903ED0E9E8D43 serial=1`; `SHOP intermission wave=1
  revision=1 materials=53` 02:39:42; `WAVE PREVIEW wave=2 … WELLE 2 · PANZER ·
  ELITEALARM`; `SHOP player ready wave=1 revision=1` 02:40:59; `WAVE START
  RESUME run=1 wave=2` 02:41:01; `SHOP intermission wave=2 revision=2
  materials=66` 02:41:27; `WAVE PREVIEW wave=3 … WELLE 3 · FERNKAMPF`.

### Endstand und Aufräumen

- Nach den Tests wurde die Standard-INI vom Stand nach dem Update
  zurückgespielt (`GameUserSettings.final-standard.ini`, SHA-256 `9d3a8c74…`,
  byte-identisch zu `GameUserSettings.standard-1.1.55.ini`):
  `TextPercent=100`, `InterfaceScalePercent=100`, `HighContrast=False`,
  `EffectDensity=minimal`, `SeenVersion=1.1.55`.
- `UECommandLine.txt`, `WS2LayoutTrace.log`, temporäre Dateien unter
  `/data/local/tmp` (`ws2_settings_135hc.ini`, `ws2layout_cmd.txt`,
  `ws2_std_ini.ini`) und `/sdcard/ui.xml` wurden entfernt
  (`cleanup_state.txt`); im App-Ordner `files/` blieben nur die normalen
  Engine-/Spielordner und Caches, `Saved/WS2/` enthält nur `LastCrash.txt`,
  `Perf.json`, `SessionState.txt`.
- **Finaler Kaltstart 02:41:53** (PID 4106): Intro (`final_01_intro.jpg`) →
  Titel „Version 1.1.55“ (`final_02_title.jpg`, kein Update-Banner);
  Logcat 6391 Zeilen, nur die zwei APK-Kommandozeilen-Zeilen
  (`final_logcat_commandline.txt`). Gerätezustand: `phone_state.txt`.
- Die 10 Spielstände sind im Endstand erneut byte-identisch mit dem Stand vor
  dem Update (`final_saves.sha256` = `pre_saves.sha256`). Im `Updates/`-Ordner
  liegt die heruntergeladene `WiesbadenSurvivors2-1.1.55-Android-arm64.apk`
  (262.243.935 Bytes), keine `.part`-Reste. Der Windows-Gastprozess ist beendet.

## Ablauf (Zeiten vom Telefon, 23. Dezember 2026)

| Zeit | Ereignis | Beleg |
|---|---|---|
| 02:24:38 | Download 1.1.55 gestartet (2 %) | `update_00_start_2pct.jpg`, `update_01_banner_1154.jpg`, `update_02_progress.jpg` |
| 02:25:15 | Force-stop bei 44 %; `.part` 121.794.807 B | `part_after_kill.txt` |
| 02:25:27 | Neustart PID 28998, Banner erneut, kein Auto-Download | `update_03_after_restart.jpg` |
| 02:26:0x | Tipp `HERUNTERLADEN` → Fortsetzung bei 53 %, `.part` 157.561.712 B | `update_04_resume.jpg`, `part_after_resume_tap.txt` |
| 02:26:38 | Download fertig, 262.243.935 B, SHA-256 geprüft | `update_05_verified.jpg`, `phone_downloaded_sha256.txt` |
| 02:27:03 | `UPDATE INSTALLIEREN` → System-Resolver/Installer | `install_01_chooser.jpg`, `install_02_confirm.jpg` |
| 02:28:05 | Paket-Update abgeschlossen (Code 72, 1.1.55) | `post_package.txt`, `post_apk.txt`, `update_logcat_full.log` |
| 02:28:06 | App-Neustart PID 30293 mit APK-Kommandozeile | `update_logcat_full.log` |
| 02:29:59 | Kaltstart PID 30844, Intro → Titel 1.1.55 | `coldstart_01_intro.jpg`, `coldstart_02_title.jpg`, `coldstart_state.txt` |
| 02:34:56 | L1: Telefon hostet LAN (neroberg) | `fix4_lobby_footer.jpg` |
| 02:36:55 | L1: Windows-Gast 1.1.55 (David) tritt bei | `guest_coop_trace_full.log`, `l1_host_ready.jpg` |
| 02:38:30–02:38:50 | L1: gemeinsamer Start, Welle 1, Shop | `fix2_shop_coop_fertig_chat.jpg` |
| 02:39:21–02:41:27 | L2 solo: Welle 1, Shop/Rezepte, Welle 2 mit Kopfgeld/Elite, Shop 2 | `fix1_recipe_page1.jpg`, `fix1_recipe_page2.jpg`, `fix3_*.jpg`, `host_solo_trace_full.log` |
| 02:41:53 | Finaler Kaltstart PID 4106, Standardwerte | `final_01_intro.jpg`, `final_02_title.jpg`, `phone_state.txt` |

## Belege (Dateien in diesem Ordner)

**Screenshots Update/Installation:** `update_00_start_2pct.jpg`,
`update_01_banner_1154.jpg`,
`update_02_progress.jpg`, `update_03_after_restart.jpg`,
`update_04_resume.jpg`, `update_05_verified.jpg`, `install_01_chooser.jpg`,
`install_02_confirm.jpg`, `install_03_miui_risk.jpg`,
`install_04_miui_skip_confirm.jpg`, `install_05_return.jpg`,
`post_update_title_1155.jpg`, `coldstart_01_intro.jpg`,
`coldstart_02_title.jpg`.

**Screenshots Layout-Fixes (135 %/HUD 80 %/Hochkontrast):**
`fix1_recipe_page1.jpg`, `fix1_recipe_page2.jpg`,
`fix2_shop_coop_fertig_chat.jpg`, `l1_host_ready.jpg`,
`fix3_wave1_bounty_elite.jpg`, `fix3_wave2_bounty_elite_a.jpg`,
`fix3_wave2_bounty_elite_b.jpg`, `fix4_lobby_footer.jpg`,
`fix4_lobby_memory_wordlabels.jpg`.

**Screenshots Endstand (Standardwerte):** `final_01_intro.jpg`,
`final_02_title.jpg`.

**Traces und Logs:** `host_solo_trace_full.log` (L2, PID 2502, 1110 Zeilen),
`guest_coop_trace_full.log` (L1-Gast, PID 11584, 612 Zeilen),
`update_logcat_full.log` (34668 Zeilen ab 02:25:27),
`coldstart_logcat_full.log` (6883 Zeilen),
`coldstart_logcat_commandline.txt`, `final_logcat_full.log` (6391 Zeilen),
`final_logcat_commandline.txt`.

**Zustand, Hashes, Einstellungen:** `pre_package.txt`,
`pre_pm_path.txt`, `post_package.txt`, `post_apk.txt`, `phone_state.txt`,
`coldstart_state.txt`, `cleanup_state.txt`, `pre_saves.sha256`,
`post_saves.sha256`, `final_saves.sha256`, `phone_downloaded_sha256.txt`,
`updates_dir_before.txt`, `updates_dir_after.txt`, `part_before_kill.txt`,
`part_after_kill.txt`, `part_after_resume_tap.txt`,
`GameUserSettings.pre-1.1.54-standard.ini`,
`GameUserSettings.standard-1.1.55.ini`,
`GameUserSettings.layout-135-hc-1.1.55.ini`,
`GameUserSettings.final-standard.ini`, `checks.txt`.

## Grenzen und Hinweise

- Der **Host-Trace von L1** (Telefon-PID 32138) wurde vor dem Solo-Lauf L2
  gelöscht und liegt nicht als Rohdatei bei. L1 ist belegt durch den
  Gast-Trace (`guest_coop_trace_full.log`), die Telefon-Screenshots
  (`fix4_lobby_footer.jpg`, `fix4_lobby_memory_wordlabels.jpg`,
  `l1_host_ready.jpg`, `fix2_shop_coop_fertig_chat.jpg`) und die während des
  Laufs abgerufenen Host-Trace-Zeilen (`LAN HOST …` 02:34:56, `PLAYER JOIN
  slot=1 … players=2` 02:36:55, `RUN START players=2 …` 02:38:30, `SHOP
  intermission wave=1 … materials=54` 02:38:50). Der Gast-Trace bestätigt den
  gemeinsamen Wellenstart direkt: 02:38:30 `AUDIO TRIGGER sfx=bounty_spawn`
  und `sfx=wave`, 02:38:31 `sfx=weapon_pistol` und `sfx=weapon_water` von zwei
  verschiedenen Pawns (`WS2PlayerPawn_2147481965`,
  `WS2PlayerPawn_2147481957`), also beide Spieler aktiv. Der beiliegende
  Telefon-Trace `host_solo_trace_full.log` ist der Lauf L2 (PID 2502).
- Der Windows-Shipping-Gast 1.1.55 (Projektversion 1.1.55) ist mit der
  Android-APK 1.1.55 kompatibel (UE-Netzwerkversion passt); der
  Kompatibilitätsbuild `Dist/Release-1.1.55-phone154` und der frühere
  Koop-Lauf mit APK 1.1.54 bleiben in
  [`coop-20261223/INDEX.md`](../coop-20261223/INDEX.md) dokumentiert.
- Der Android-Resolver „Öffnen mit“ und der MIUI-Dialog „Riskante App“ sind
  Systemdialoge des Telefons, keine App-Fehler; die App hat den Installer
  regulär über den `FileProvider` (`ws2update`) geöffnet und danach den
  Paket-Update-Erfolg im Logcat/Paketmanager belegt.
- Mehrere Screenshots statischer Bildschirme sind byte-identisch, weil der
  Bildschirm unverändert war (keine Kopien): `update_01_banner_1154.jpg` =
  `update_03_after_restart.jpg` (Titel mit Update-Banner, SHA-256
  `b96d689e…`), `post_update_title_1155.jpg` = `coldstart_02_title.jpg` =
  `final_02_title.jpg` (Titel ohne Banner, `c42db2a2…`) sowie
  `install_05_return.jpg` = `coldstart_01_intro.jpg` = `final_01_intro.jpg`
  (Studio-Intro, `16c8b5ee…`); die JPGs sind verlustbehaftet, aber bei
  identischen Pixeln byte-gleich.
- Die Release-Notizen (`Docs/Release/v1.1.55/NOTIZEN.md`) und die
  Release-Assets blieben unverändert; dieser Ordner und der Nachtrag in
  [`HANDOFF.md`](../../../../HANDOFF.md) halten die Geräteabnahme fest.
