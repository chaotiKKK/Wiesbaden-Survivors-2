# Evidenz 1.1.44 (18. Dezember 2026)

Diese Sammlung bündelt die Belege für Release 1.1.44. Sie verweist auf die
vollständigen Beweisordner unter `Docs/evidence/` und enthält die
Kurzprotokolle (Traces) für die automatisierten und gerenderten Prüfungen.

## Automatisierte Prüfungen

- `traces/build_local.txt`: Release-Lauf 1.1.44 (Shipping, Editor,
  BuildCookRun, Windows-Paket, Android-Paket, Update-Simulation 1.1.43 →
  1.1.44), `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.44 (not published)`.
- `traces/automation_tests.txt`: `Automation RunTests WS2` → **156/156
  `Success`**, 0 `Fail`, Exit 0 (`Build/automation_1.1.44.log`).
- `traces/python_tests.txt`: `python -B -m unittest discover -s Tools -p
  "test_*.py"` → `Ran 280 tests ... OK (skipped=1)`, Exit 0.
- `traces/hud_layout.txt`: gerenderte HUD-Grenzen aus dem Boss-Proof
  (Root 1280×720, Karte und Balken innerhalb des Viewports).
- `traces/docs_check.txt`, `traces/android_check.txt`,
  `traces/weapon_balance.txt`, `traces/diff_check.txt`: weitere Gates für
  1.1.44 (`DOC_ARTIFACTS_OK`, `ANDROID_ARTIFACT_OK`, `PASS 48 weapons, 240
  tiers`, `git diff --check` Exit 0).

## Gerenderte Proofs und Messungen

- **Boss-HUD und Schildfeedback:** `traces/boss_ability_proof.txt`; Aufnahmen
  `bossability_active.png`, `bossability_pulse.png`, `bossability_end.png`
  unter [Docs/evidence/remaining-points-closure-20261218/INDEX.md](../../../evidence/remaining-points-closure-20261218/INDEX.md).
  Ergebnis: ACTIVE/PULSE/END `PASS`, `fails=0`, Toast einzeilig, Karte
  `FÄHIGKEIT · SCHILDWALL  SCHILD 56 %`, Ring/Puls/Bruch sichtbar.
- **Optionskarte:** `traces/options_desktop.txt`, `traces/options_touch.txt`;
  Aufnahmen `options_*.png` und `options_touch*.png` im Closure-Ordner.
  Ergebnis: `OPTIONS PROOF DONE mode=desktop|touch fails=0`, `inside=1` /
  `textInside=1`, Klick auf `Linkshänder` wechselt das Ein-Hand-Profil.
- **Shop:** `traces/shop_ui.txt`, Aufnahme `shop_merchant.png`; Händlerladen
  mit `DEIN BUILD`, `BUILD-TIPP` und Fusionsübersicht.
- **LAN-Lobby und Kick:** `traces/lan_host_kick.txt`,
  `traces/lan_guest_kick.txt`; `lan_waiting_lobby.png` und
  `lan_after_kick.png` im Closure-Ordner. Ergebnis: `players=2 result=PASS`,
  `before=2 after=1 result=PASS`, Gast `Connection failed; returning to
  Entry`, QR-Code `2ZR0-000H-WRAP`.
- **Gerätewechsel Spielstand:** `traces/profile_transfer.txt`; Export/Import
  zwischen `deviceA` und `deviceB` mit `bestWave=20 ... masteryXp=157
  medals=2 threat=1 appliedThreat=1` und `[WS2.Game] ThreatTier=1`.
- **Hardware-Benchmark:** `traces/hardware_benchmark.txt`,
  `benchmark.json`/`gpu_before.txt`/`gpu_after.txt` im Closure-Ordner.
  `NVIDIA GeForce RTX 5070 Laptop GPU`, 195,69 / 184,18 / 137,33 / 111,89 avg
  FPS, p95 6,33 / 6,77 / 13,21 / 15,42 ms, alle `meetsTarget=1`, Empfehlung
  `EPISCH`, GPU 45,91 → 50,94 °C.
- **Audio:** `traces/audio.txt`; 106 `AUDIO TRIGGER`-Zeilen mit realem Gerät
  `MG248 (AMD High Definition Audio Device)`, alle `channelOpen=1`.
- **Android:** `traces/android_launch.txt` und
  `android/emulator_start_hint.png` im Closure-Ordner; APK 1.1.44 startet im
  Emulator bis `GameActivity` (`libUnreal.so` geladen, `SupportsVulkan=true`).
  Der headless Emulator lieferte wegen eines GPU-/Screenshot-Hängers kein
  gerendertes Gameplay-PNG; kein Test auf einem realen ARM64-Telefon.

## Veröffentlichung

- `traces/publish.log`: Upload und Veröffentlichung des Drafts am 18. Dezember
  2026 (`RELEASE_ALL_OK v1.1.44 published and verified (8 assets)`);
  `traces/publish_attempt1_dns_failure.log`: erster Versuch mit DNS-Fehler bei
  `uploads.github.com`, danach Wiederaufnahme mit den bereits vorhandenen
  Windows-Assets.
- `traces/verify.log`: unabhängige Prüfung der veröffentlichten GitHub-Release
  mit `--verify-only` gegen Größe und SHA-256 aller acht Assets
  (`RELEASE_ALL_OK verified published release v1.1.44`).

## Shipping-EXE 1.1.44

- `traces/shipping_title.txt`: Titel-Proof gegen die finale Shipping-EXE
  1.1.44 (1280×720), Statuszeile `Version 1.1.44`, `TITLE PROOF DONE fails=0`;
  Aufnahmen `shipping/title_main.png`, `shipping/title_update_result.png`,
  `shipping/title_whatsnew.png`.
- `traces/shipping_whatsnew.txt`: „Was ist neu“ gegen die finale Shipping-EXE,
  `WHATSNEW PROOF LAYOUT closeInside=1 heading=1`, Auto-Schließen
  `elapsed=19.5 solo=1 result=PASS`, `WHATSNEW PROOF DONE fails=0`.
- `traces/shipping_bossability.txt` / `shipping_bossability_full.txt`:
  Boss-HUD/Schild gegen die finale Shipping-EXE, ACTIVE/PULSE/END `PASS`,
  `BOSS ABILITY PROOF RESULT result=PASS fails=0`; Aufnahmen
  `shipping/bossability_active.png`, `bossability_pulse.png`,
  `bossability_end.png`.

## Laufmodi, Relay und frühere Nachweise

- **Endlos/Täglich und Boss-Telegramme:**
  [Docs/evidence/runmodes-telegraphs-20261218/INDEX.md](../../../evidence/runmodes-telegraphs-20261218/INDEX.md),
  [Docs/evidence/runmodes-localbest-20261218/INDEX.md](../../../evidence/runmodes-localbest-20261218/INDEX.md),
  [Docs/RunModes-Telegraphs-20261218.md](../../RunModes-Telegraphs-20261218.md).
- **Windows-Relay-Server:** [Docs/evidence/relay-server-20261218/INDEX.md](../../../evidence/relay-server-20261218/INDEX.md),
  [Docs/Relay-Server-Windows.md](../../Relay-Server-Windows.md); 28 Server- +
  4 Relay-Tests, EXE-Smoke, Host/Gast-Proof, Auto-INI mit Backup.
- **Internet-Koop live über zwei Netze:** `traces/relay_live_host.txt`,
  `traces/relay_live_relay.txt` und
  [Docs/evidence/remaining-points-20261218/final-e2e-r9/](../../../evidence/remaining-points-20261218/final-e2e-r9/)
  (Code `DWQKF4`, öffentlicher UDP-Endpunkt `172.104.241.168:26950`, Gast im
  Mobilfunk per Link beigetreten, Gaststeuerung und Ergebnis belegt).
- **Restpunkte-Abschluss:** [Docs/evidence/remaining-points-closure-20261218/INDEX.md](../../../evidence/remaining-points-closure-20261218/INDEX.md),
  [Docs/Remaining-Points-20261218.md](../../Remaining-Points-20261218.md).
- **Bossphasen-Fähigkeiten:** [Docs/evidence/boss-phase-abilities-20261218/INDEX.md](../../../evidence/boss-phase-abilities-20261218/INDEX.md).
