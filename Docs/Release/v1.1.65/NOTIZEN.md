# Wiesbaden Survivors 2 · 1.1.65 (Windows und Android)

Stand 24. Dezember 2026. 1.1.65 ist das Meshy- und Mobil-Performance-Release:
**GROXS** hat ein neu modelliertes, geriggtes 3D-Modell von Meshy, seine vier
russischen Flüche erhalten eigene Meshy-Bildsymbole in der Sprechblase, und
die Android-Vibration sowie der kurze Treffer-Zeitstopp werden so umgebaut,
dass das Telefon beim Vibrieren nicht mehr ruckelt und die Figuren nicht mehr
stocken. Balance, Klänge, Fluchtexte und die übrigen Spielinhalte bleiben
gegenüber 1.1.64 unverändert. Version 1.1.65, Android-Versionscode 82.

## Das ist neu

### GROXS neu mit Meshy

- **Neues Modell:** `SK_GROXS` mit gelbem RAM-T-Shirt, dicker schwarzer Brille
  und russischem Fluch-Charme. Erstellt mit Meshy Text to Image
  (`nano-banana-3`), Image to 3D (`meshy-t2.5`, PBR `meshy-7`), Rigging mit
  Mixamo-Skelett und der Animation `RunFast`; in Blender auf 11.800 Dreiecke
  und drei LOD-Stufen (9.387 / 3.880 / 2.058 Vertices) gebracht und mit dem
  Skelett `SK_GROXS_Skeleton` exportiert. Die Zeitachse läuft 93 Frames
  (3,83 s bei 24 fps).
- **Texturen:** `T_Base`, `T_Normal` und `T_ORM` als 2048er-PBR-Set am
  Material `M_CharacterPBR`. Die Android-Texturgruppen im Geräteprofil begrenzen
  sie wie alle Spieltexturen beim Abspielen auf 1024 Pixel (`MaxLODSize`, seit
  1.1.63); der Android-Cook kodiert die Quellen mit 2048².
- **Unveränderte Schnittstelle:** Die Figuren-ID `bollwerk` bleibt für
  Speicherstände, Beweise und Tests unverändert. Größe, Kamera-Referenz
  (`Height 148`), Startwaffe, Lauf- und Kampfverhalten bleiben wie in 1.1.64.
- **Neues Aussehen:** Das Modell ersetzt die in Blender gebaute 1.1.64-Figur
  auch in der Heldvorschau. Blender-Turnaround:
  `Art/Renders/GROXS_sheet.png`.

### Flüche mit Meshy-Symbolen

- Die vier russischen Flüche von GROXS zeigen jetzt je ein eigenes
  Meshy-Symbol (`nano-banana-3`, 160×160 PNG in
  `Content/Data/Icons/Curses/curse_01.png` bis `curse_04.png`):
  - „Бляха-муха!“ → Fliege mit Explosionsstaub
  - „Твою мать!“ → explodierende Matrjoschka
  - „Чёрт побери!“ → Teufel mit Mistgabel
  - „Да ёлки-палки!“ → knacksender Tannenzweig
- Die Sprechblase ist bei Flüchen gelb-schwarz (Füllung `#FFD21F`,
  schwarzer Rand und schwarze Schrift); das Symbol sitzt links neben dem
  Fluchtext. Jasmins Sprüche behalten die helle Creme-Sprechblase.
- Es gibt weiterhin keine eingesprochene Sprachausgabe; Texte, Auswahl und
  Mechanik der Fähigkeit **Russische Fluchtirade** (`raveaura`) sind
  unverändert.

### Mobile-Leistung: Vibration und Trefferstopp

- **Vibration ohne Spielblockade:** Die Vibrationspulse laufen auf Android
  jetzt über einen eigenen Java-Arbeitsthread `WS2Haptics` mit eigenem Looper.
  Vibrator und `VibrationAttributes` (API 31+ über `VibratorManager`,
  Verwendung `USAGE_GAME`) werden einmal zwischengespeichert. Die C++-Seite
  merkt sich die JNI-Methode und übergibt nur noch einen kurzen Auftrag; die
  eigentliche Binder-IPC zum System-Vibrator findet nie mehr im Spiel- oder
  Render-Thread statt.
- **Pulse gebündelt:** Ein `AtomicInteger` hält den neuesten Wunsch; die
  Java-Seite entfernt den alten Callback und stellt den neuen ein
  (Latest-wins). Bei einem Schwung Pulse verschwinden überholte Zwischenwerte,
  statt den Vibrator mehrfach hintereinander zu belasten.
- **Ruhigere Taktung:** Bresche-Pulse warten jetzt 300 ms statt 120 ms nach
  dem letzten Puls. Touch-Feld-Tipps nutzen einen eigenen Pfad mit 12-ms-Puls
  und 80-ms-Mindestabstand (`WS2Haptics::TriggerTouch`). Der Vibrationsschalter
  im Layout und die Pause gelten weiterhin.
- **Trefferstopp auf Android entfernt:** Bisher drosselte
  `RequestHitStop` bei Treffern kurzzeitig die gesamte Spielzeit auf 15 %,
  oft im selben Moment wie ein Bresche-Vibrationspuls. Auf Android wird dieser
  globale Zeitstopp jetzt übersprungen; Kamera-Kick, Klang und Trefferwirkung
  bleiben. Damit laufen Figuren und Simulation auch bei dichten Trefferserien
  mit voller Geschwindigkeit weiter. Auf Windows bleibt der Trefferstopp
  unverändert.
- **Diagnose:** Die Haptik-Tracezeile enthält jetzt `callUs` (Dauer des
  JNI-Aufrufs auf der Spielseite in Mikrosekunden).

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.65`, `[WS2.ReleaseNotes]`
  `Tag=v1.1.65`. `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.65`,
  `StoreVersion=82`. `Tools/check_android_arm64_device.py` erwartet 1.1.65 (82).
- `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: neuer Eintrag 1.1.65.
- Windows-Bestandskunden erhalten das Update von 1.1.64 über das Delta
  1.1.64 → 1.1.65; Android-Kunden über die neue APK mit Versionscode 82.

## Prüfungen und Belege

- **Editor-Build:** `WiesbadenSurvivors2Editor Win64 Development` endete mit
  `Result: Succeeded`.
- **UE-Automation `WS2.`:** 224/224 Success, 0 Fehlschläge, Exit 0, inklusive
  der neuen Haptik-Gates (Bresche 300 ms, Touch 12 ms/80 ms) im Test
  `WS2.Options.EffectDensity`.
- **Python:** `python -B -m unittest discover -s Tools -p "test_*.py"` endete
  mit Exit 0; die Geräteprüfungs-Tests erwarten 1.1.65 (82).
- **Weitere Wächter:** `Tools/check_lobby_ui.py` meldet
  `LOBBY_UI_CHECK_OK checks=55`, `Tools/check_wave_balance.py` endet mit
  PASS, `git diff --check` ist sauber.
- **GROXS-Modell:** Der UE-Importbericht
  `Build/invasion-grox-import.json` und die UE-Prüfung bestätigen Skelett,
  Animation (3,8333 s), ein Material und saubere Gewichte ohne gestreckte
  Geometrie (0 verschobene Vertices nach dem Rig-Fix). Der Blender-Turnaround
  `Art/Renders/GROXS_sheet.png` zeigt die Figur ohne gestreckte Arme.
- **Android-Gerätetest (Entwicklungs-APK):** 20 Wellen Kurpark als GROXS auf
  dem Poco F7 Pro (`f030379a`) endeten mit Sieg in Welle 20 (885 Kills, 3640
  Schüsse, 6361 Treffer, 354 s, kein `FATAL EXCEPTION`). Der Trace enthält 379
  `HAPTIC`-Aufrufe mit `callUs` zwischen 59 und 615 µs (alle unter 1 ms), 94
  `ARENA SIGHTLINE`-Zeilen und keine `HIT STOP`-/`SLOWMO`-Zeilen. Der kurze
  Sichtprüfungslauf zeigt in `Build/meshy_grox/phone_grox_curse.png` GROXS mit
  gelbem RAM-Shirt und die gelbe Fluchblase „Бляха-муха!“ mit Fliegen-Symbol.
- **Android-Abnahme (Release-APK):** `check_android_arm64_device.py` mit der
  finalen 1.1.65-APK (Versionscode 82) auf dem Poco F7 Pro beendete den Lauf
  mit `ANDROID_ARM64_ACCEPTANCE_OK`.
- **Lokaler Release-Lauf:** Exit 0 und `RELEASE_ALL_LOCAL_OK`; die finalen
  Größen und SHA-256-Hashes stehen in `Docs/Release-1.1.65.md`.

## Offene Punkte

- **Menschliche Spielprüfung:** Der Lauf auf dem Telefon ist ein
  automatisierter Kampagnenbeweis; eine vollständige manuelle Runde mit 1.1.65
  steht aus.
- **Build-Trennung:** Kampagnenlauf, Fluchaufnahme und Benchmark liefen mit der
  Entwicklungs-APK (1.1.65/82); die finale Release-APK wurde beim Gerätecheck
  bis zum Titel beobachtet.
- **Vibration auf anderer Hardware:** Die asynchrone Haptik wurde auf dem Poco
  F7 Pro (Android 17) geprüft; andere Hersteller und Android-Versionen können
  Vibrationssysteme anders takten.
- **Gerätelauf über längere Zeit:** Kein längerer FPS-/Speicher-/Thermik-Lauf
  (Soak); der In-App-Update-Weg von 1.1.64 auf 1.1.65 wurde nicht auf dem
  Telefon durchgespielt (Delta und Update-Simulation laufen lokal).
- **Externe Punkte:** Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten
  Geräten und hörbare Abnahme bleiben offen. Der selbstgehostete Runner
  `WS2-HP-UE59` ist offline; Bau und Veröffentlichung laufen lokal.
