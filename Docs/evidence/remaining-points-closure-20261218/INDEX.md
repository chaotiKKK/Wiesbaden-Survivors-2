# Belege: Abschluss Restliche Verbesserungspunkte (18. Dezember 2026)

Stand: alle Punkte 1–11 aus `Docs/Remaining-Points-20261218.md` sind auf
Basis 1.1.43 umgesetzt und geprüft. Keine Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43` oder veröffentlichten Paketen; keine neuen Binär-Assets.
Die Belege ergänzen `../remaining-points-20261218/` und
`../boss-phase-abilities-20261218/`.

## Umsetzung (Überblick)

- **Punkt 1 (Diagnose/Hardware):** Hardware-Benchmark, Audio-Lauf und
  QR-Dekodierung; Details unten.
- **Punkt 2 (Internet-Koop):** bestehende Relay-/Live-Belege; QR-Code der
  Wartelobby maschinell dekodiert.
- **Punkt 4 (Boss-Vielfalt, HUD/Schild):** replizierte Boss-Fähigkeitsfelder
  (`BossAbilityName`, `BossAbilityEffect`, `BossShieldPct`) und
  `FWS2NetEnemy`-Felder (`ShieldPct`, `ShieldPulseSerial`,
  `ShieldBreakSerial`); Bosskarte mit dauerhafter Zeile
  `FÄHIGKEIT · SCHILDWALL  SCHILD 56 %` und Wirkungszeile, Toast bei
  Phasenstart/Auslösung; neuer Schild-Visual-Zustandsautomat
  `Source/WS2Core/Public/WS2BossShieldVisual.h` mit vorhandenen
  Instanced-Cube/Sphere-Effektstilen als Ring, Puls und Bruch-Sparks (keine
  neuen 3D-Modelle).
- **Punkt 5 (Meisterschaft/Bedrohung):** Optionskarte gesichtet;
  `CommitProfile` speichert die gewählte Bedrohungsstufe im Profil, Import
  übernimmt sie in `[WS2.Game] ThreatTier`.
- **Punkt 7 (Laden/Fusion):** Shop-Layout gesichtet (Händlerladen, Build,
  Fusionsübersicht, Build-Tipp).
- **Punkt 8 (Touch/A11y):** Touch-Optionszeilen gesichtet und per Klick auf
  `Linkshänder` geprüft; Android-1.1.43-APK startet im Emulator bis
  `GameActivity`.
- **Punkt 9 (Backups/Export/Import):** Gerätewechsel mit zwei isolierten
  `-UserDir` (`deviceA` → `deviceB`) inklusive Mastery, Medaillen und
  Bedrohungsstufe.
- **Punkt 10 (LAN-Lobby):** Zwei-Prozess-Loopback-Lobby mit Kick und
  Einstellungsblock, Screenshots und QR.
- **Punkt 11 (Layoutprüfung):** `Tools/test_layout_screenshots.py` (6 Tests)
  und CI-Anbindung in `.github/workflows/python-tests.yml` (Pillow,
  `ws2/**`-Trigger).

## Automatisierte Prüfungen

- `checks/editor_build.log`: `python Tools/release_build.py --version 1.1.43
  --step editor --ue-root D:/Epic-Unreal/UE_5.9` →
  `PASS  editor  (exit 0, 1 attempt(s), waited 0s)`, `RELEASE_BUILD_OK`, Exit 0.
- `checks/automation_all.log` / `checks/automation_keylines.log`:
  `Automation RunTests WS2` → **156/156 `Result={Success}`**, 0
  `Result={Fail}`, `Automation Test Queue Empty 156 tests performed`, Exit 0.
  Enthalten u. a. `WS2.Combat.Boss.AbilityPresentation` (HUD, Toast,
  Replikation, Puls, Bruch), `WS2.Profile.BackupAndTransfer` (Mastery,
  Medaillen, Bedrohungsstufe, DeviceA/DeviceB-Roundtrip),
  `WS2.Network.LanComfort`, `WS2.UI.Layout.Viewports`.
- `checks/python_tests.log`: `python -B -m unittest discover -s Tools -p
  "test_*.py"` → `Ran 280 tests ... OK (skipped=1)`, Exit 0 (inkl. 6 neuer
  Tests in `Tools/test_layout_screenshots.py`).
- `checks/weapon_balance.log`: `PASS 48 weapons, 240 tiers`.
- `checks/docs_check.log`: `PASS  docs  4 Dist artifacts match README.md,
  AGENTS.md, Docs\LAN_VALIDATION_RUNBOOK.md; 0 inline claims match`,
  `DOC_ARTIFACTS_OK`.
- `checks/diff_check.log`: `git diff --check` Exit 0 (nur CRLF-Hinweise).

## Gerenderte Proofs (WARP/Editor, 1280×720)

### Boss-HUD und Schildfeedback (`boss/`)

- Kommando: `L_Arena?autostart=1?arena=kurpark?hero=leonidas -game
  -RenderOffscreen -dx12 -sm6 -WARP -AllowSoftwareRendering -NoVSync
  -ForceRes -ResX=1280 -ResY=720 -ws2proof=bossability -ws2shot=-1
  -ws2quit=45 -ws2full=1 -ws2invuln=1 -ws2hudlayout=...` (frisches `-UserDir`).
- Log `boss/game.log` / `boss/keylines.txt`:
  - `BOSS ABILITY PROOF ACTIVE result=PASS ... shieldPct=0.56
    toast="NEUE PHASE · SCHILDWALL — Schild absorbiert · Puls +6 %"
    effect="Schild absorbiert · Puls +6 %" ring=16 fill=14 pulse=0 sparks=6`
  - `BOSS ABILITY PROOF PULSE result=PASS ... shieldPct=0.77 beforePct=0.56
    toast="SCHILDWALL — Schild absorbiert · Puls +6 %" ... pulse=16`
  - `BOSS ABILITY PROOF END result=PASS ... breakSerial=1 ... shieldPct=0.00
    ... ring=0 fill=0 pulse=12 sparks=14`
  - `BOSS ABILITY PROOF RESULT result=PASS fails=0`
- Screenshots: `boss/bossability_active.png`, `boss/bossability_pulse.png`,
  `boss/bossability_end.png` (je 1280×720; im Proof gesichtet: Karte mit
  `FÄHIGKEIT · SCHILDWALL  SCHILD 56 %`, Toast einzeilig, Ring/Puls/Bruch
  sichtbar).
- `layout/hud_layout.txt`: 19 gerenderte Zeilen, `root=0.00,0.00,1280.00,720.00
  dpi=0.666`, Karte `15.98,13.32,239.76,247.21`, Level-/Waffenzeilen innerhalb
  des Viewports.

### Optionskarte Desktop und Touch (`options/`)

- Desktop (`options/desktop/engine.log`, Shots `options_{top,accessibility,
  motion,autoquality,threat,profile}.png`): `OPTIONS PROOF DONE mode=desktop
  fails=0`; `BEDROHUNGSSTUFE` und `SPIELSTAND` mit Buttons
  `Bedrohungsstufe wechseln`, `Sicherung jetzt erstellen`, `Spielstand
  exportieren`, `Spielstand importieren` alle `found=1 ... inside=1
  textInside=1 enabled=1`.
- Touch (`options/touch/engine.log`, Shots `options_touch*.png`, u. a.
  `options_touch_rows.png`): `OPTIONS PROOF DONE mode=touch fails=0`; Zeilen
  `Touch-Profil`, `Vibration`, `Steuerkreuz verschieben`, `Tastenfeld
  verschieben` alle `inside=1`; Klick `UI PROOF CLICK tag=options_touch_hand
  ... text="Linkshänder" ... inside=1 down=1 up=1` wechselt das Ein-Hand-Profil
  (`options_touch_left.png`); dieselben Aktionsbuttons bleiben `inside=1
  textInside=1`.

### Lade- und Fusionserklärung (`shop/`)

- `shop/shop_merchant.png` (1280×720) und `shop/engine.log`/`trace.log`:
  Händlerladen mit `ERSTER LADEN`-Hinweis, `DEIN BUILD`, `BUILD-TIPP` und
  Fusionsübersicht; `SHOP HUD SHOT REQUEST` im Log.

### LAN-Lobby mit Kick (`lan/`)

- Host: WARP 1280×720, `-ws2lanshotproof -ws2lankickproof -ws2testhost=1
  -MULTIHOME=127.0.0.1 -Port=7787 -ws2proof=lan`; Gast: zweiter Prozess
  (`UnrealEditor-Cmd.exe`, `-NullRHI`), `-ws2lanshotproof
  -ws2testjoin=127.0.0.1:7787`.
- `lan/host.log` / `lan/host_keylines.txt`:
  `LAN PROOF TWO PLAYERS players=2 result=PASS`;
  `UI PROOF CLICK tag=lan_kick_button found=1 text="ENTFERNEN · …"
  inside=1 down=1 up=1`; `LAN LOBBY kick slot=1 ok=1`;
  `LAN KICK PROOF before=2 after=1 result=PASS`; `LAN PROOF DONE
  code=2ZR0-000H-WRAP kick=1`; `lan_title`, `lan_settings_header`
  (`SPIEL-EINSTELLUNGEN`), `lan_settings_confirm`
  (`EINSTELLUNGEN BESTÄTIGEN`) `inside=1`, `textInside=1`; QR-Widget
  `found=1 pos=(772.5,260.1) size=(69.3,69.3)`.
- `lan/guest.log` / `lan/guest_keylines.txt`: `Connection failed; returning to
  Entry` nach dem Kick; Host-Screenshot zeigt danach `Spieler: 1 / 4`.
- Screenshots `lan/lan_waiting_lobby.png` und `lan/lan_after_kick.png`
  (1280×720); QR aus dem Screenshot mit `zxingcpp` dekodiert →
  `2ZR0-000H-WRAP` (gleich Log-Code).

## Gerätewechsel Spielstand (`profile_transfer/`)

- `seed.log`: frisches `deviceA`, echter Sieg-Proof
  `-ws2runoutcomeproof=victory_quick -ws2threat=1 -ws2noboss=1
  -ws2wavequeue=16 -ws2wavecap=1 -ws2fast=40 -ws2noevents` →
  `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS ... profileRuns=1
  medal=2`; `PROFILE saved: ... bestWave=20 bestKills=7 runs=1 ... threat=1
  mastery=Leonidas masteryXp=157 medals=2`.
- `export.log`: `PROFILE TRANSFER mode=export result=PASS ... bestWave=20
  bestKills=7 runs=1 totalKills=7 arena=kurpark masteryXp=157 medals=2 threat=1
  appliedThreat=1`; Exportdatei `ProfileExport_deviceA.ws2save`
  (`ws2-profile-1`, `threatTier=1`).
- `import.log`: Exportdatei nach `deviceB/Saved/WS2/` kopiert;
  `PROFILE TRANSFER mode=import result=PASS ... bestWave=20 bestKills=7 runs=1
  totalKills=7 arena=kurpark masteryXp=157 medals=2 threat=1 appliedThreat=1`.
- `device_switch_config.txt`: `deviceB/Saved/Config/WindowsEditor/
  GameUserSettings.ini` enthält `[WS2.Game] ThreatTier=1`; der Import hat die
  Bedrohungsstufe damit auch in der Laufzeitkonfiguration angewendet.

## Hardware, Audio, Android (`hw_bench/`, `audio/`, `android/`)

- **Hardware-Benchmark** (`hw_bench/benchmark.json`, `keylines.txt`,
  `game.log`): lokale GPU `NVIDIA GeForce RTX 5070 Laptop GPU`, CPU
  `AMD Ryzen AI 7 350`, 1920×1080, 220 Gegner, 4 Stufen × 8 s:
  - Stufe 0 NIEDRIG: 195,69 avg FPS, p95 6,33 ms, `meetsTarget=1`
  - Stufe 1 MITTEL: 184,18 avg FPS, p95 6,77 ms, `meetsTarget=1`
  - Stufe 2 HOCH: 137,33 avg FPS, p95 13,21 ms, `meetsTarget=1`
  - Stufe 3 EPISCH: 111,89 avg FPS, p95 15,42 ms, `meetsTarget=1`
  - Empfehlung `recommendedTier=3` / `EPISCH`; `benchmark.json` führt die
    RTX 5070 als GPU. `gpu_before.txt`/`gpu_after.txt`: 45,91 → 50,94 °C.
- **Audio** (`audio/game.log`, `keylines.txt`): Lauf mit realem Audiogerät
  (`Using Audio Hardware Device 3 - MG248 (AMD High Definition Audio Device)`,
  `outputDevices=4`): 106 `AUDIO TRIGGER`-Zeilen, alle `channelOpen=1`,
  `audioDevice=1`, `soundEnabled=1`, `audioTime` fortlaufend.
- **Android** (`android/emulator_start_hint.png`,
  `android/logcat_launch_keylines.txt`): `Dist/Android-1.1.43/
  WiesbadenSurvivors2-Android-arm64.apk` per `adb install -r` auf dem
  Emulator installiert und mit `am start -W -n
  de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity` gestartet;
  Logcat: `GameActivity.onCreate()`, `Using APK commandline`,
  `SupportsVulkan set to true`, `libUnreal.so ... ok`, `Displayed
  de.wiesbadensurvivors.ws2/com.epicgames.unreal.GameActivity`; Screenshot
  zeigt den Android-Systemhinweis „Viewing full screen“ über der gestarteten
  App. Der headless Emulator lieferte wegen eines GPU-/Screenshot-Hängers kein
  gerendertes Gameplay-PNG; die sichtbare Touch-Bedienung der neuen Zeilen ist
  über den gerenderten Touch-UI-Proof (`options/touch/`) belegt, die
  Android-Laufzeit über den Emulator-Logcat.
