# Release 1.1.44 (Windows und Android)

Stand 18. Dezember 2026. 1.1.44 baut auf dem veröffentlichten 1.1.43 auf.
Die Version ergänzt Endlosmodus und tägliche Herausforderung, Boss-Telegramme,
datengetriebene Boss-Fähigkeiten mit sichtbarem Schild, Internet-Koop über
Relay-Link und einen eigenständigen Windows-Relay-Server sowie die restlichen
Komfort-, Schutz- und Übersichtspunkte. Tag `v1.1.43`, `Dist/Release-1.1.43`
und die veröffentlichten 1.1.43-Pakete blieben unverändert; es gibt keine
neuen Binär-Assets.

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.44` / `Tag=v1.1.44`,
  `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.44` /
  `StoreVersion=61`, Eintrag `1.1.44` in `WS2WhatsNew.cpp`.
- **Endlosmodus und tägliche Herausforderung:** Titelbuttons `ENDLOSMODUS` und
  `TÄGLICH`; Endlos mit frischem 31-Bit-Seed, 999 Wellen, Boss alle 5 Wellen,
  Skalierung nach Welle 20 weiter, kein Victory und ohne Solo-Checkpoints;
  Täglich mit Arena `kurpark`, Held `Leonidas`, Seed aus dem UTC-Datum und
  getrennten Profil-Bestwerten. HUD zeigt Modus, Seed und Datum; lokale
  Bestwerte werden gespeichert und neu geladen (`WS2RunModes.h`,
  `WS2PlayerController.cpp`, `WS2GameMode.cpp`).
- **Boss-Telegramme und Zahlen:** Boss-Callout mit Musterlabel, Restzeit und
  Konterhinweis; gebündelte Schadenszahlen (`Summe ×N`); Offscreen-Pfeile für
  Bosse/Elites und bei höchstens sechs lebenden Gegnern auch reguläre Gegner.
- **Bossphasen-Fähigkeiten und sichtbares Schild:** `Content/Data/bosses.json`
  hat für alle 24 Phasen eine Fähigkeit (`bulwark`/`mend`/`blink`/`rally`,
  Anzeigenamen `SCHILDWALL`, `REGENERATION`, `PHASENSPRUNG`, `SCHLACHTRUF`).
  `WS2BossAbilities.h` bündelt Parsing, Anzeigename, Wirkungstext und Tuning;
  `FBossPhase::Ability`, `FBossRuntime::PhaseAbilities`/`AbilityCasts` und
  `FEnemy`-Felder `HasteTime`/`HasteMul` setzen die Mechaniken um. Die
  Bosskarte zeigt dauerhaft `FÄHIGKEIT · <Name>` mit Schild-Prozent und
  Wirkungszeile; Phasenstart/Auslösung erscheinen als einzeiliger Toast
  (`AutoWrapText(false)` + `WrapTextAt`). Replizierte Felder
  (`BossAbilityName`, `BossAbilityEffect`, `BossShieldPct`, `ShieldPct`,
  `ShieldPulseSerial`, `ShieldBreakSerial`) speisen den neuen Zustandsautomaten
  `WS2BossShieldVisual.h`: Ring mit Füllung, Puls und Bruch-Sparks aus den
  vorhandenen Instanced-Cube/Sphere-Effektstilen, ohne neue 3D-Modelle.
- **Internet-Koop per Relay:** `WS2NetRelay.h` (Code, Link
  `ws2-relay://CODE@host:port`, Endpoint-/Reply-/Status-Parsing),
  `WS2RelayTransport` mit Host-/Client-Proxy, `UWS2RelaySubsystem` mit
  Core-Ticker über Level-Travel; Lobbyfelder `INTERNET-PARTIE ÜBER RELAY`,
  `RELAY-SERVER`, `RELAY ÖFFENTLICH`, Code-/Link-Join, Status und
  Fehlerhinweise; Optionskarte `INTERNET-COOP`. LAN, Direkt-IP und Offline
  bleiben Rückfall. Eigenständiger Windows-Server `Tools/ws2_relay_server.py`
  mit Firewallregel/UPnP-Auto-Konfiguration, Status-JSON, Host-Code/Link und
  gesicherter lokaler INI-Anpassung; Start über `Tools/WS2_Relay_Server.cmd`,
  Build der EXE über `Tools/build_relay_server_windows.py`, Anleitung
  [Relay-Server-Windows.md](Relay-Server-Windows.md).
- **Komfort, Schutz und Übersicht:** `WS2Diagnostics` (FPS, Bildzeit,
  Qualitätsstufe, Auto-Qualität, Gerät, Sitzung, letzter Absturz) und
  Sitzungs-/Absturzmarker; Optionskarte `DIAGNOSE`. Spielstand-Backups,
  Export/Import `ws2-profile-1` und Gerätewechsel inklusive Meisterschaft,
  Medaillen und Bedrohungsstufe (`CommitProfile` speichert
  `SelectedThreatTier`, Import setzt `[WS2.Game] ThreatTier`). Meisterschaft
  je Held, Arena-Medaillen und Bedrohungsstufen `NORMAL`, `SCHWER`,
  `ALBTRAUM`, `MEISTER`. Shop-Build-Hilfe und Fusionsübersicht, Lobby-Kick,
  Verbindungsqualität, Bereit-Zusammenfassung und Einstellungsblock,
  Touch-Ein-Hand-Profil, Vibration, verschiebbares Steuerkreuz/Tastenfeld und
  Haptik, Arena-Ereignisse und Elite-Fähigkeiten. Neuer Screenshot-Test
  `Tools/test_layout_screenshots.py` (6 Tests, Pillow) und CI-Lauf auf
  `ws2/**`.
- **Erhalten aus 1.1.43:** Giftblick-Doppelstrahl, Statusanzeigen, dunklere
  Untergründe, 10 % nähere Kamera, David, Brandmauer und alle früheren Punkte.

## Build und Pakete

- Release-Lauf `python Tools/release_all.py --version 1.1.44 --ue-root
  D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.44 --sim-work
  C:/WS2-Update-Sim-1.1.44 --stop-after-sim`:
  `PASS shipping`, `PASS editor`, `PASS buildcookrun`, `PASS archive`,
  Windows-Paket `--verify` bestanden, `Android package verified`,
  `PASS delta WiesbadenSurvivors2-1.1.43-to-1.1.44-Windows-x64-delta.zip
  (8 changed, 0 removed, 97.2 MiB)`, Update-Simulation 1.1.43 → 1.1.44
  bestanden, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.44 (not
  published)` (`Build/release_all_1.1.44_local.log`).
- Windows-Paket `Dist/WiesbadenSurvivors2-1.1.44.zip`:
  479.329.333 Bytes, SHA-256 `913D2671F360B9BC44DAB3D43C4C642CA334F201165B9AA813C0815E7274EAAA`.
  Debug-Symbole: 75.445.491 Bytes, SHA-256 `ED5A0EBBF1A86882E937472854A1D61E66A783D8A75D89EBF9C005094633A9F6`.
  Engine-Extras: 21.828.121 Bytes, SHA-256 `EC82CD6BB4D97D949B8B752C9FE360F1BEC175884202E9E21DBBEC71B6511815`.
  Outer-Sidecar `WiesbadenSurvivors2-1.1.44.sha256`: 319
  Bytes, SHA-256 `502B73EC7E54A126F28FBEF7A985EE54AF6627FCB681EB173B506427C33412B4`.
- Android-ARM64-APK `C:/WS2-Android-1.1.44/WiesbadenSurvivors2-Android-arm64.apk`
  (Spiegel `Dist/WiesbadenSurvivors2-1.1.44-Android-arm64.apk`):
  323.127.535 Bytes, SHA-256 `2197ECE29D47E9CCF99C3AF5AE36BB718A3438217BE37C277C70894BA960D665`, Versionscode 61, Paket
  `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.44-Android-arm64.apk` | 323.127.535 | `2197ECE29D47E9CCF99C3AF5AE36BB718A3438217BE37C277C70894BA960D665` |

## Prüfungen

- Editor-Build und Automation: `PASS editor`, `RELEASE_BUILD_OK`; Automation
  `Automation RunTests WS2` → **156/156 `Success`**, 0 `Fail`, Exit 0
  (`Build/automation_1.1.44.log`).
- Python: `Ran 280 tests ... OK (skipped=1)`, `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`, `package_windows_release.py --version 1.1.44
  --check-docs` → `DOC_ARTIFACTS_OK`, `git diff --check` Exit 0 (nur
  CRLF-Hinweise).
- Gerenderte Proofs und Messungen: Boss-HUD/Schild `-ws2proof=bossability`
  ACTIVE/PULSE/END `PASS`, `fails=0`; Optionskarte Desktop/Touch
  `fails=0`; Shop-Layout gesichtet; LAN-Kick im Zwei-Prozess-Loopback
  `before=2 after=1 result=PASS`; Gerätewechsel `threat=1 appliedThreat=1`,
  `[WS2.Game] ThreatTier=1`; Hardware-Benchmark RTX 5070 Laptop GPU
  195,69/184,18/137,33/111,89 avg FPS, alle `meetsTarget=1`, Empfehlung
  `EPISCH`; Audio 106 Trigger mit realem Gerät; QR `2ZR0-000H-WRAP`
  dekodiert; Android-Start im Emulator bis `GameActivity`.
- Shipping-EXE 1.1.44 (1280×720): Titel-Proof `Version 1.1.44`,
  `TITLE PROOF DONE fails=0`; „Was ist neu“ `WHATSNEW PROOF DONE fails=0`
  (`elapsed=19.5 solo=1 result=PASS`); Boss-HUD/Schild ACTIVE/PULSE/END
  `PASS`, `fails=0`; Aufnahmen und Traces unter
  `Docs/Release/v1.1.44/evidence/shipping/` und `traces/shipping_*.txt`.
- Belege: [Docs/Release/v1.1.44/evidence/INDEX.md](Release/v1.1.44/evidence/INDEX.md),
  [Docs/evidence/remaining-points-closure-20261218/INDEX.md](evidence/remaining-points-closure-20261218/INDEX.md),
  [Docs/evidence/runmodes-telegraphs-20261218/INDEX.md](evidence/runmodes-telegraphs-20261218/INDEX.md),
  [Docs/evidence/runmodes-localbest-20261218/INDEX.md](evidence/runmodes-localbest-20261218/INDEX.md),
  [Docs/evidence/relay-server-20261218/INDEX.md](evidence/relay-server-20261218/INDEX.md),
  [Docs/evidence/remaining-points-20261218/final-e2e-r9/](evidence/remaining-points-20261218/final-e2e-r9/).

## Veröffentlichung

- Am 18. Dezember 2026 veröffentlicht (`publishedAt` 2026-12-18T20:14:56Z =
  21:14:56 MEZ), `isDraft=false`, `isPrerelease=false`, GitHub-Release „Latest“.
- Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.44
- Über `Tools/release_all.py` hochgeladen und mit der GitHub-API gegen Größe
  und SHA-256 geprüft; acht Assets: Windows-x64-ZIP (479.329.333 Bytes),
  Debug-Symbole (75.445.491), Engine-Extras (21.828.121), Android-ARM64-APK
  (323.127.535), Delta 1.1.43 → 1.1.44 (101.894.213 Bytes, SHA-256
  `288F22A5AE87643197DEEE395E06E2F9EB142678B2930751EA56C2002DD282DA`),
  Windows-Sidecar (109), Android-Sidecar (111), `SHA256SUMS.txt` (220).
- Der erste Upload-Versuch brach bei der Android-APK mit einem DNS-Fehler für
  `uploads.github.com` ab; die Wiederaufnahme mit `--skip-build --skip-package
  --skip-sim` lud die fehlenden Assets zum vorhandenen Draft nach und
  veröffentlichte danach. Logs: `Build/release_all_1.1.44_publish_retry.log`
  (`RELEASE_ALL_OK v1.1.44 published and verified (8 assets)`) und
  `Build/release_all_1.1.44_verify.log`
  (`RELEASE_ALL_OK verified published release v1.1.44`); erster Versuch
  `Build/release_all_1.1.44_publish.log`. Die Logs liegen auch unter
  `Docs/Release/v1.1.44/evidence/traces/publish.log`, `verify.log` und
  `publish_attempt1_dns_failure.log`.
- Tag `v1.1.44` zeigt auf Commit `81d6469` (Release-Doku und Evidence); dieser
  Doku-Nachtrag zum Veröffentlichungsstatus verschiebt den Tag nicht.

## Bekannte Grenzen

- Die Android-APK wurde gebaut, signiert und verifiziert und startet im
  x86_64-Emulator bis `GameActivity`. Der headless Emulator lieferte wegen
  eines GPU-/Screenshot-Hängers kein gerendertes Gameplay-PNG; die sichtbare
  Touch-Bedienung ist über den gerenderten Touch-UI-Proof belegt. Ein Test auf
  einem realen ARM64-Telefon war nicht möglich.
- Der Live-Nachweis für Internet-Koop über zwei Netze lief über einen
  temporären Tunnel auf einen öffentlichen UDP-Endpunkt; ein dauerhaft
  gehosteter Relay-Dienst ist nicht Teil der Veröffentlichung. Firewall- und
  UPnP-Autokonfiguration des Windows-Relay-Servers sind per Mocks und
  Unit-Tests geprüft, nicht auf einem echten Router freigeschaltet.
- Die LAN-, Options-, Shop- und Boss-Proofs liefen per WARP-Software-Rendering;
  ein physischer Touch-/Geräte-Fingertest auf einem Telefon wurde nicht
  durchgeführt.
