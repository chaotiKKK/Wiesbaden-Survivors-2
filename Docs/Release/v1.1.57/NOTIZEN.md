# Wiesbaden Survivors 2 · 1.1.57 (Windows und Android)

Stand 23. Dezember 2026. 1.1.57 ist ein Layout-, Performance- und
Stabilitäts-Update für Mobilgeräte. Die HUD-Anzeigen rücken auf dem Telefon
weiter nach rechts unter die Gegner-/Statistik-Karte, die Aktionsbuttons
rücken weiter nach unten, die automatische Qualitätsregelung reagiert auf
einzelne Ruckler und die Boss-Silhouette greift nicht mehr auf Renderdaten zu.
Balance und Spielinhalte bleiben gegenüber 1.1.56 unverändert. Version 1.1.57,
Android-Versionscode 74.

## Das ist neu

### Mobiles HUD rechts unter der Stat-Karte

- **Eine rechte Spalte:** Auf Touch-Geräten stehen Gegner-/Statistik-Karte und
  der HUD-Stapel (Wellenkarte, Vorschau, Kopfgeld, Elite-/Boss-Leiste,
  Warnungen und Callouts) in derselben Spalte ganz rechts. Der Stapel beginnt
  direkt unter der Stat-Karte und ist rechtsbündig
  (`StackRight = Width - Margin`).
- **Mehr Platz am Rand:** Die Spalte nutzt den freien Platz unter dem Menü
  besser aus; der Mittelbereich bleibt frei. Im Low-Vision-Modus ohne
  Stat-Karte nutzt der Stapel weiterhin die volle rechte Breite.
- **Desktop unverändert:** Desktop behält den zentrierten Stapel und die
  Stat-Karte rechts.

### Touch-Buttons weiter unten

- **Aktionsblock tiefer:** A, B, L, R, X und Y sitzen mit
  `BottomEdgeInset=8` näher an der unteren Kante. Die Beschriftungen bleiben
  sichtbar.
- **Layout-Prüfung:** `WS2.UI.Layout` prüft die rechte HUD-Spalte weiterhin mit
  `StackRight = Width - Margin`.

### Performance

- **Ruckler-Erkennung:** `WS2AutoQuality` zählt jetzt auch einzelne Hitches
  (`HitchFrameMs = TargetFrameMs * 2.6`, Ursache `"hitch"`). Die Slow-Prüfung
  läuft zuerst, danach greift die Hitch-Regel und senkt die Qualitätsstufe.
- **Android-Auflösungsstufen:** Die automatische Qualitätsregelung stellt auf
  Android `r.ScreenPercentage` über GameOverride ein (Stufen 55/70/85/100 %).
  Nutzerwerte werden nicht unterschritten; beim Ausschalten oder Zurücksetzen
  wird der Nutzerwert wiederhergestellt.
- **Android-Kantenglättung:** `Config/Android/AndroidEngine.ini` setzt
  `r.AntiAliasingMethod=1` (FXAA); die Standardeinstellung in den
  Videooptionen ist auf Android ebenfalls 1, auf Desktop weiter 2.
- **HUD und GameMode:** Der HUD-Zustand wird ohne vollständige Neuzuweisung
  aktualisiert (`BuildHudState` setzt Felder einzeln zurück, `MetaText` per
  `Reset`/`Appendf`). `UpdateState` baut Fusionsrezepte nur bei offenem Shop,
  kopiert Shop-Angebote nur bei Änderungen und kopiert den HUD-Zustand nicht
  mehr jeden Frame.
- **Gegnerstatus:** `Crowd::DrawEnemyStatus` cached die Glyph-Balken statisch,
  reduzierte Ringbalken (8/6/4 je EffectDensity), zeichnet Funken nur bei
  `Full` und sucht einmal pro Layer.

### Stabilität (Absturz Runde 3)

- **Boss-Silhouette ohne Renderdaten:** `GetBossVisualSilhouette` in
  `WS2Crowd.cpp` berechnet die Silhouette nur noch aus den Bounds-Ecken
  (`GetBossVisualBox`) und greift nicht mehr über `Asset->GetRenderData()` auf
  den Vertexbuffer zu.
- **Gerätetest Bosskampf:** Fortsetzen des Wave-5-Boss-Speichers, rund 20 s
  Bosskampf mit Silhouette und Pfeil bis „Runde verloren“; der Prozess blieb
  aktiv, kein `SIGSEGV`/`FATAL` im Logcat. Der gemeldete Absturz in Runde 3
  ließ sich auf dem Gerät nicht eins zu eins nachstellen; ein längerer Lauf
  über mehrere Wellen steht noch aus.

### Unverändertes Spiel

- Balance, Waffen, Gegner, Arenen, Bosse, Klang und Haptik entsprechen 1.1.56.
- Keine Änderung an Desktop-HUD, Gamepad, Tastatur/Maus oder LAN-Koop-Regeln.

## Prüfungen und Belege

- **Build:** Editor-Build `PASS` (`Build/build_perf_editor.log`); lokaler
  Release-Lauf `RELEASE_ALL_LOCAL_OK` für v1.1.57
  (`Build/release_all_1.1.57_local.log`): Shipping, Editor, BuildCookRun,
  Windows-Paket, Android-APK, Delta 1.1.56 → 1.1.57 und Update-Simulation
  bestanden; APK 262.250.919 Bytes.
- **Automation:** Voller Lauf `WS2`: **208/208 Success**
  (`Build/automation_full_perf.log`); fokussiert 9/9 inklusive neuer
  Hitch- und Auflösungsstufen-Tests (`Build/automation_perf_focus.log`).
- **Python:** 434 Tests OK, 2 übersprungen (`Build/python_release_1.1.57.log`);
  `git diff --check` ohne Befund.
- **Sichtprüfung:** WARP-Screenshots bei 1600×720 mit 100 % sowie 135 % Schrift
  und HUD 80 % und im Low-Vision-Modus: Stapel rechtsbündig in der rechten
  Spalte, Low-Vision ohne Stat-Karte passend skaliert, A-Button tiefer mit
  sichtbarem Label (`Build/layout-perf-100/run.png`,
  `Build/layout-perf-135-80/run.png`, `Build/layout-perf-lowvision/run.png`).
- **Gerätetest Poco F7 Pro (`f030379a`, Android 17):** 1.1.57 (74) per
  `adb install -r` über 1.1.56 installiert, Fortschritt erhalten; WhatsNew-Dialog
  1.1.57, Solo-Start, Gameplay-Screenshot mit HUD rechts unter der Stat-Karte
  und tieferen Buttons (`Build/device_1.1.57_run.png`,
  `Build/device_1.1.57_load.png`, `Build/device_1.1.57_boss20.png`).
- **Kurz-Performancefenster:** SurfaceFlinger TimeStats für den 20-s-Bosskampf:
  1126 Frames, 0 Drops, 0 Janky, 1057×16 ms, 25×25 ms, 3×33 ms, Ø 58,1 fps
  (`Build/device_sf_1.1.57_boss.txt`). Die 1.1.56-Baseline umfasste einen
  längeren Lauf (17773 Frames, 11 Drops, 383×33 ms, Ø 61,0 fps,
  `Build/device_sf_timestats.txt`); das ist kein gleich langer Vergleich, zeigt
  aber im kurzen Bossfenster keine Drops und deutlich weniger 33-ms-Abstände.

## Offene Punkte

- **Manuelle Spielprüfung:** Kein Mensch hat eine vollständige Runde oder
  mehrere Wellen mit 1.1.57 durchgespielt; der gemeldete Absturz in Runde 3
  wurde nicht über eine komplette Runde nachgestellt.
- **Leistung/Thermik:** Kein Langzeit-Lauf über mehrere Minuten oder mit
  Thermik-Messung; die Gerätewerte stammen aus einem kurzen Bossfenster.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; Bau und
  Veröffentlichung laufen lokal über den Draft-first-Pfad von
  `Tools/release_all.py`.
