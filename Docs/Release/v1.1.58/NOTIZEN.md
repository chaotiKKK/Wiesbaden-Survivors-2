# Wiesbaden Survivors 2 · 1.1.58 (Windows und Android)

Stand 23. Dezember 2026. 1.1.58 behebt eine HUD-Regression aus 1.1.57: Auf dem
Telefon verschwand die Gegner-/Statistik-Karte nach dem ersten geöffneten Shop
dauerhaft, obwohl ihr Platz reserviert blieb. Außerdem enthält das Update die
Ergebnisse des langen Gerätelaufs über drei Runden auf dem Poco F7 Pro. Balance
und Spielinhalte bleiben gegenüber 1.1.57 unverändert. Version 1.1.58,
Android-Versionscode 75.

## Das ist neu

### Statistik-Karte bleibt nach dem Shop sichtbar

- **Ursache:** In `WS2Hud.cpp` lag die Sichtbarkeitsregel („im Shop ausblenden“)
  auf dem direkten Kind der immer sichtbaren `SScaleBox` von `StatCardWidget`.
  Nach dem Schließen des Shops blieb die Karte deshalb ausgeblendet, während
  der Layoutplatz erhalten blieb (Geräte-Screenshots vor und nach dem Shop in
  `evidence/`).
- **Fix:** Die Sichtbarkeitsregel sitzt jetzt auf einer äußeren `SBox` um die
  `SScaleBox`; die innere Karte bleibt dauerhaft `SelfHitTestInvisible`. Im
  Shop und im Low-Vision-Modus wird die Karte weiterhin ausgeblendet, danach
  erscheint sie wieder.
- **Sichtbeleg:** WARP-Screenshot bei 1600×720 nach Shop-Schließung in Welle 2
  zeigt die Karte mit „GEGNER 14 / max 32 · BESIEGT 4 · MATERIAL 56“ direkt über
  der Wellenkarte (`evidence/warp_1158_after_shop_statcard.jpg`).

### Langzeitlauf auf dem Poco F7 Pro (1.1.57, 23. Dezember 2026)

- **Drei gespielte Runden:** Lauf 1 Sieg über alle 20 Wellen inklusive
  Boss-Wellen 5, 10, 15 und 20; Lauf 2 Niederlage in Welle 7 (Boss-Welle 5
  besiegt); Lauf 3 Niederlage in Welle 11 (Boss-Wellen 5 und 10 besiegt).
  Zusammen 38 gespielte Wellen mit CampaignProof-Bot (keine
  Unverwundbarkeit, `-ws2invuln` nicht gesetzt).
- **Keine Abstürze oder Fehler:** In allen drei Läufen 0 Treffer für
  `FATAL EXCEPTION`, `Fatal signal`, `SIGSEGV`, `SIGABRT`, `ANR in`,
  `Process: de.wiesbadensurvivors`, `Assertion failed`, `E UE`, `W UE` oder
  `LogWS2 Error` im gefilterten Logcat (nur `BluetoothServiceJni`-Meldungen
  eines fremden Bluetooth-Dienstes ausgeschlossen). Die App beendete jeden
  Lauf nach regulärem `LOGOUT` sauber.
- **Bildrate ohne Einbruch:** SurfaceFlinger-Latency über 114.176 Intervalle
  (Lauf 1 ab Welle 10: 54.810, Mittel 59,36 fps; Lauf 2: 18.164, Mittel
  59,50 fps; Lauf 3: 42.202, Mittel 59,59 fps). p99 der Frame-Abstände 33,05 /
  19,07 / 19,64 ms; Anteil über 33 ms 1,04 % / 0,65 % / 0,56 %, über 50 ms
  nur 19 / 9 / 19 Frames. 5-s-Buckets: Lauf 1 Mittel 59,58 fps, Minimum
  49,33 fps (einzelner Bucket, 2 unter 55 fps); Lauf 2 Minimum 58,21 fps;
  Lauf 3 Minimum 58,22 fps, keine Buckets unter 55 fps.
- **Speicher und Thermik:** PSS 508 → 754 MB (Maximum, Lauf 1), 482 → 574 MB
  (Lauf 2), 482 → 616 MB (Lauf 3); Akkutemperatur maximal 36,0 °C / 34,1 °C /
  35,2 °C, Thermal-Status durchgehend 0 (keine Drosselung). Höchste
  Gegnerzahl 432 (Lauf 1, Welle 20), 77 (Lauf 2), 280 (Lauf 3).
- **HUD und Touch im interaktiven Lauf:** Shop „Neue Angebote“ (Reroll),
  „Fertig“, Pause/„Weiterspielen“ und die Aktionsbuttons A/B/L/R/X/Y waren auf
  dem Gerät sichtbar und bedienbar; der interaktive Lauf deckte zugleich den
  Statistik-Karten-Bug auf, der mit 1.1.58 behoben ist.

### Unverändertes Spiel

- Balance, Waffen, Gegner, Arenen, Bosse, Klang und Haptik entsprechen 1.1.57.
- Keine Änderung an Desktop-HUD, Gamepad, Tastatur/Maus oder LAN-Koop-Regeln.

## Prüfungen und Belege

- **Lokaler Release:** `RELEASE_ALL_LOCAL_OK` für v1.1.58
  (`Build/release_all_1.1.58_local.log`): Shipping, Editor, BuildCookRun,
  Windows-Paket, Android-APK (262.250.447 Bytes), Delta 1.1.57 → 1.1.58 und
  Update-Simulation bestanden; APK-Version 1.1.58 (75), SHA-256 `DBC1C59F…0736B80`.
- **Editor-Build:** `PASS` (`Build/build_1158_editor.log`).
- **Automation:** Volle Suite `WS2` mit **208/208 Success**, 0 Fehlschläge
  (`Build/automation_full_1158.log`).
- **Python:** 434 Tests bestanden, 2 übersprungen
  (`Build/python_release_1.1.58.log`); `git diff --check` ohne Befund.
- **Sichtprüfung WARP:** Auto-Shop-Lauf bei 1600×720: Welle 1 → Shop → Welle 2,
  Statistik-Karte nach Shop wieder sichtbar (`Build/warp-1158/after_shop.png`).
- **Gerätetest 1.1.58 (Poco F7 Pro, `f030379a`, Android 17):** 1.1.58 (75)
  über 1.1.57 installiert; Reroll, „Fertig“, Pause/„Weiterspielen“ und
  Fähigkeit X ausgeführt; Statistik-Karte in Welle 2 nach dem Shop und nach
  Resume sichtbar; 0 App-/Engine-Treffer im Logcat.
- **Belege:** Kompakte Zusammenfassungen, Logcat-Zähler und Screenshots liegen
  in `Docs/Release/v1.1.58/evidence/`.

## Offene Punkte

- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; Bau und
  Veröffentlichung laufen lokal über den Draft-first-Pfad von
  `Tools/release_all.py`.
