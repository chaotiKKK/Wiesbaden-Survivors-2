# Wiesbaden Survivors 2 · 1.1.44 (Windows und Android)

Stand 18. Dezember 2026. 1.1.44 baut auf dem veröffentlichten 1.1.43 auf und
ergänzt neue Spielmodi, sichtbare Boss-Fähigkeiten, Internet-Koop per Relay
sowie mehr Komfort, Schutz und Übersicht.
Version 1.1.44, Android-Versionscode 61.

## Das ist neu

- **Endlosmodus und tägliche Herausforderung.** Im Titel stehen die neuen
  Schaltflächen `ENDLOSMODUS` und `TÄGLICH`. Endlos spielt mit frischem Seed
  bis Welle 999, mit einem Boss alle 5 Wellen und weiterer Skalierung nach
  Welle 20; es gibt keinen Sieg und keine Solo-Checkpoints. Die tägliche
  Herausforderung nutzt die Arena Kurpark, Leonidas und einen festen Seed aus
  dem UTC-Datum; Endlos und Täglich speichern getrennte Bestwerte im Profil.
- **Boss-Telegramme und klare Zahlen.** Ein Callout unter der Bossleiste
  kündigt Muster wie `VORSTOSS`, `STEINREGEN`, `GEYSIRE`, `KREUZSTRAHLEN`,
  `SCHOCKWELLE` oder `SCHALLRINGE` mit Restzeit und Konterhinweis an.
  Schadenszahlen bündeln gleiche Treffer als `Summe ×N`; Offscreen-Pfeile
  zeigen Bosse und Elites, bei höchstens sechs lebenden Gegnern auch reguläre
  Gegner.
- **Boss-Fähigkeiten mit sichtbarem Schild.** Alle 24 Bossphasen der acht
  Bosse haben eine datengetriebene Fähigkeit: `SCHILDWALL` (Schild absorbiert
  und pulsiert, +6 % je Puls bis zum Cap), `REGENERATION` (heilt Boss und
  Gegner im Umkreis), `PHASENSPRUNG` (springt auf die Spielerflanke, Angriff
  verzögert) und `SCHLACHTRUF` (beschleunigt Gegner in der Nähe). Die Bosskarte
  zeigt dauerhaft Name, Wirkung und Schild-Prozent; Phasenstart und Auslösung
  erscheinen als einzeiliger Toast. Der Schild nutzt die vorhandenen
  Effektstile als Ring mit Füllung, Puls und Bruch-Sparks (keine neuen
  3D-Modelle) und wird an Mitspieler übertragen.
- **Internet-Koop per Einladungslink oder Code.** Die Lobby bietet
  `INTERNET-PARTIE ÜBER RELAY`, ein Feld `RELAY-SERVER` und `RELAY ÖFFENTLICH`
  sowie die Verbindung per 6-stelligem Code oder Link
  `ws2-relay://CODE@host:port`. Die Wartelobby zeigt Relay-Code, Link und
  Status; die Optionskarte `INTERNET-COOP` zeigt Server und Status. Fehler
  und Relay-Verlust werden als Hinweis angezeigt; LAN, Direkt-IP und Offline
  bleiben als Rückfall nutzbar. Im Projekt steht zusätzlich ein eigenständiger
  Windows-Relay-Server bereit (`Tools/ws2_relay_server.py`,
  `Tools/WS2_Relay_Server.cmd`, Anleitung `Docs/Relay-Server-Windows.md`), der
  sich per Firewallregel und UPnP selbst konfiguriert, Host-Code/Link anzeigt
  und lokale Einstellungen sichert.
- **Mehr Komfort, Schutz und Übersicht.** Meisterschaftsziele je Held und
  Arena-Medaillen, Bedrohungsstufen `NORMAL`, `SCHWER`, `ALBTRAUM` und
  `MEISTER`, Diagnosekarte mit Sitzungs-/Absturzmarker, Spielstand-Backups
  sowie Export/Import auf ein Zweitgerät (inklusive Meisterschaft, Medaillen
  und Bedrohungsstufe), Shop-Build-Hilfe mit Fusionsübersicht, Lobby-Kick,
  Verbindungsqualität und Einstellungsblock, Touch-Ein-Hand-Profil,
  Vibration, verschiebbares Steuerkreuz/Tastenfeld und Haptik sowie
  Arena-Ereignisse (`ELITEALARM`, `GOLDRAUSCH`, `STURM`, `BLUTMOND`) und
  Elite-Fähigkeiten. Eine automatisierte Screenshot- und Layoutprüfung läuft
  mit Pillow in der CI.
- **Erhalten aus 1.1.43:** Giftblick-Doppelstrahl, Statusanzeigen am Gegner,
  dunklere Untergründe, 10 % nähere Kamera, David und alle früheren Punkte.

## Prüfstatus

- Release-Build: Shipping, Editor und BuildCookRun `PASS`; Android
  `Android package verified`; Update-Simulation 1.1.43 → 1.1.44 bestanden;
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.44 (not published)`
  (`Build/release_all_1.1.44_local.log`). Windows-Paket mit
  `package_windows_release.py --verify` geprüft.
- Automationstests: **156 von 156 bestanden, 0 Fehlschläge**
  (`Build/automation_1.1.44.log`), Exit 0.
- Python: **280 Tests OK** (`skipped=1`), `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`, `git diff --check` Exit 0 (nur
  CRLF-Hinweise).
- Shipping-EXE 1.1.44 (1280×720): Titel-Proof mit Statuszeile `Version
  1.1.44` und `TITLE PROOF DONE fails=0`; „Was ist neu“ `WHATSNEW PROOF DONE
  fails=0` (Auto-Schließen `elapsed=19.5 solo=1 result=PASS`); Boss-HUD/Schild
  ACTIVE/PULSE/END `PASS`, `BOSS ABILITY PROOF RESULT result=PASS fails=0`.
- Gerenderte Proofs (WARP 1280×720 bzw. 1920×1080):
  - Boss-HUD/Schild: `-ws2proof=bossability` → ACTIVE/PULSE/END `PASS`,
    `fails=0`, Karte `FÄHIGKEIT · SCHILDWALL  SCHILD 56 %`, Toast einzeilig,
    Ring/Puls/Bruch in den Aufnahmen sichtbar (`boss/`).
  - Optionskarte: Desktop und Touch `OPTIONS PROOF DONE mode=desktop|touch
    fails=0`, `inside=1`/`textInside=1`, Klick auf `Linkshänder` wechselt das
    Ein-Hand-Profil (`options/`).
  - Shop: Händlerladen mit `DEIN BUILD`, `BUILD-TIPP` und Fusionsübersicht
    (`shop/shop_merchant.png`).
  - LAN-Kick im Zwei-Prozess-Loopback: `LAN PROOF TWO PLAYERS players=2
    result=PASS`, `LAN KICK PROOF before=2 after=1 result=PASS`, Gast kehrt
    zur Entry zurück; QR-Code `2ZR0-000H-WRAP` aus dem Screenshot dekodiert
    (`lan/`).
  - Gerätewechsel: Export/Import zwischen zwei `-UserDir` überträgt
    `bestWave=20 ... masteryXp=157 medals=2 threat=1 appliedThreat=1`,
    `ThreatTier=1` auf Gerät B (`profile_transfer/`).
  - Hardware-Benchmark: `NVIDIA GeForce RTX 5070 Laptop GPU`, 1920×1080,
    220 Gegner, 4 Stufen × 8 s: 195,69 / 184,18 / 137,33 / 111,89 avg FPS,
    p95 6,33 / 6,77 / 13,21 / 15,42 ms, alle `meetsTarget=1`, Empfehlung
    `EPISCH`, GPU 45,91 → 50,94 °C (`hw_bench/`).
  - Audio: 106 `AUDIO TRIGGER`-Zeilen mit realem Gerät `MG248 (AMD High
    Definition Audio Device)`, alle `channelOpen=1` (`audio/`).
  - Android: `WiesbadenSurvivors2-Android-arm64.apk` (1.1.44, Versionscode
    61) startet im Emulator bis `GameActivity`; Logcat belegt geladene
    `libUnreal.so` und `SupportsVulkan=true`, Screenshot zeigt den
    Android-Vollbildhinweis (`android/`).
- Alle Belege und Screenshots:
  [Docs/evidence/remaining-points-closure-20261218/INDEX.md](../../evidence/remaining-points-closure-20261218/INDEX.md)
  und [evidence/INDEX.md](evidence/INDEX.md).

## Downloads und Prüfsummen

- Windows-Paket `WiesbadenSurvivors2-1.1.44.zip`: 479329333
  Bytes, SHA-256
  `913D2671F360B9BC44DAB3D43C4C642CA334F201165B9AA813C0815E7274EAAA`; Debug-Symbole `75445491` Bytes,
  SHA-256 `ED5A0EBBF1A86882E937472854A1D61E66A783D8A75D89EBF9C005094633A9F6`; Engine-Extras `21828121` Bytes,
  SHA-256 `EC82CD6BB4D97D949B8B752C9FE360F1BEC175884202E9E21DBBEC71B6511815`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.44-Android-arm64.apk`:
  323127535 Bytes, SHA-256 `2197ECE29D47E9CCF99C3AF5AE36BB718A3438217BE37C277C70894BA960D665`, Versionscode 61, Paket
  `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.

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
- Die LAN- und Options-Proofs liefen per WARP-Software-Rendering; der
  physische Touch-/Geräte-Fingertest auf einem Telefon wurde nicht
  durchgeführt.
