# Wiesbaden Survivors 2 · 1.1.64 (Windows und Android)

Stand 24. Dezember 2026. 1.1.64 ist das Weihnachts- und Charakter-Release:
Aus T.Boehmer wird **GROXS**, ein 2,20-m-Riese mit gelbem RAM-T-Shirt, dicker
schwarzer Brille und russischen Flüchen. Dazu kommen der Winter-Titlescreen,
die feste 2,5D-Isometrie in allen Modi, weich absinkende Okkluder in den
Arenen, intelligente Wellen mit Schwarm-, Kessel- und Belagerungsrollen sowie
klarere Waffen- und Fusionseffekte. Die Balance der Figuren und Waffen bleibt
unverändert. Version 1.1.64, Android-Versionscode 81.

## Das ist neu

### GROXS: gelbes RAM-T-Shirt, Brille und russische Flüche

- T.Boehmer heißt jetzt **GROXS** (`2,20m Riese · Russischer Flucher`). Die
  interne Figuren-ID `bollwerk` bleibt für Speicherstände, Beweise und Tests
  unverändert.
- Das Modell wurde in Blender neu gebaut (`Art/scripts/build_invasion.py`,
  `SK_bollwerk.fbx`): gelbes T-Shirt mit kurzen Ärmeln, großer schwarzer
  **RAM**-Schriftzug auf der Brust (als 3D-Mesh auf die Torso-Wölbung gebogen),
  dunkle Hose und eine dicke schwarze Brille mit Glanzstreifen und Bügeln.
- Die Fähigkeit heißt jetzt **Russische Fluchtirade** (ID `raveaura` bleibt).
  Die Mechanik ist unverändert: Das Team erhält 5 s +60 % Angriffstempo und
  +25 % Tempo, nahe Gegner werden gebremst. Zusätzlich erscheint beim Wirken
  eine Text-Sprechblase über GROXS mit wechselnden russischen Flüchen:
  „Бляха-муха!“, „Твою мать!“, „Чёрт побери!“ und „Да ёлки-палки!“.
- Die Startwaffe bleibt Noten-Sturm; ihr Signaturtext lautet jetzt
  `GROXS-Signatur: eine große Musiknote startet mittig und fliegt weit im
  Zickzack — durchschlägt Gegner.`
- Es gibt keine eingesprochene Sprachausgabe; die Flüche sind Text-Sprechblasen
  wie bei Jasmins Fähigkeit.

### Weihnachtstitel und feste 2,5D-Isometrie

- Der Titlescreen nutzt das neue Winterbild `TitleWiesbadenWinter.jpg`
  (Meshy Image to Image, `nano-banana-3`): bestehendes Key-Art mit
  Schnee, Weihnachtsbaum, Marktständen und warmen Lichtern; als Fallback bleibt
  `TitleWiesbaden.jpg`. Die animierte Deko (Schneefall, Lichterketten,
  Tannenzweig, Goldstern) liegt hinter den Menüschaltflächen.
- `WS2CombatCameraFraming` und `AWS2ArenaCamera` verwenden in allen Arenen und
  Modi dieselbe feste Kamera: Referenz 1900×1500, FocusZ 42 cm, Neigung 55°,
  Gier 30°, FOV 35°, Höhe 1147,42 cm, Sichtlinien-Distanz 1349,47 cm.
  Die Weitwinkel-Option (Faktor 1,18) bleibt als gespeicherte Umschaltung;
  die alte Third-Person-Einstellung wird ignoriert. Am Arenarand klemmt die
  Ansicht den Fokus mit höchstens 15 % Überhang; WASD, Touch-Stick und Gamepad
  steuern bildrelativ.

### Arena-Sichtbarkeit

- Hohe Objekte, die Held oder die vier nächsten Gegner verdecken, sinken weich
  auf einen 20-cm-Cutaway ab statt hart auszublenden. Die gemeinsame Mathematik
  liegt in `WS2CitySightlinesMath.h`; Öffnen dauert 80 ms, Wiederherstellen
  220 ms. `-ws2arenaocclusiontrace` schreibt `ARENA SIGHTLINE`-Zeilen,
  `-ws2legacyarenaocclusion` stellt das alte Verhalten her.
- Belegt durch die Automationstests `WS2.Arena.Sightlines.OccluderLowering`
  und `WS2.Arena.Sightlines.OccluderRuntime` sowie durch einen Lauf auf dem
  Android-Gerät: 77 `ARENA SIGHTLINE`-Zeilen mit Absenk- und
  Wiederherstellungspaaren (z. B. Block 4 von 175,0 auf 20,0 cm und zurück).

### Intelligente Wellen

- Ab Welle 4 hat jede Welle eine feste Rolle im Wechsel **Schwarm → Kessel →
  Belagerung**. Die Rolle kauft Gegner innerhalb des Bedrohungsbudgets um,
  ohne Eintragszahl, Packfolge, Musterklasse oder Typvielfalt der Basis-Queue
  zu zerstören (Budgetband ±5 %, Rollenanteile 60/50/45 %, gedeckelte
  Fernkampfanteile). Die Regeln stehen in `WS2WaveRoles.h/.cpp`, jede
  Rollenwelle schreibt eine `ROLE`-Trace-Zeile.
- Leichte Boden-Gegner der Rolle Schwarm (`runner`, `swarm`, `walker`,
  `exploder`, `leech`) nutzen einfaches Schwarmverhalten: Separation 1,0
  (Radius 130), Kohäsion 0,15, Ausrichtung 0,2, höchstens 8 Nachbarn pro
  Abfrage und Round-Robin ein Viertel der Agenten pro Frame. Flieger, schwere
  Typen und Bosse bleiben außen vor.

### Waffen, Fusionen und Effekte

- Feuer, Wasser, Gewitterstrahl, Frost, Sturm/Plasma/Gravitation, Rail und
  Toxin haben eigene Mündungs-, Flug- und Einschlagseffekte (Flammenzungen,
  heller Wasserstrahlkern, Eissplitter, Kettenblitze, Plasma-Helix, doppelte
  Rails, Giftbläschen). Sonic, Notes, Directive, Steel, Scatter, Slug und Brass
  behalten ihre eigenen Silhouetten und Paletten.
- `Content/Data/fusion_recipes.json` ist die einzige Quelle für Stil, Tönung,
  Look und Mesh der fünf Fusionen (Thermoschock, Glutpfeile, Frostpfeile,
  Gewitterstrahl, Eisschrot); die duplizierten Rezepttabellen in Renderer,
  Effekten, Proof und Upgrade-Feedback sind entfernt.
- Die Waffen-Zielrichtung folgt kosmetisch mit 540°/s; im Standbild ist die
  Armglättung nicht beurteilbar.

## Prüfungen und Belege

- **Editor-Build:** `WiesbadenSurvivors2Editor Win64 Development` endete mit
  `Result: Succeeded` (`Build/editor_build_groxs.log`).
- **Python:** `python -B -m unittest discover -s Tools -p "test_*.py"` endete
  mit Exit 0: **443 Tests OK, 2 übersprungen** (`Build/unittest_groxs.log`).
  Die beiden Skips sind umgebungsabhängig (Live-QR-Alias ohne
  `WS2_QR_LIVE_CHECK=1`, fehlender älterer paketierter LAN-Testbuild).
- **Weitere Wächter:** `Tools/check_lobby_ui.py` meldet
  `LOBBY_UI_CHECK_OK checks=55` (`Build/lobby_groxs.log`);
  `Tools/check_wave_balance.py` endet mit **PASS** (Exit 0,
  `Build/wave_balance_groxs.log`); `git diff --check` ist sauber.
- **UE-Automation `WS2.`:** **224/224 Success**, 0 Fehlschläge, Exit 0, `Automation Test Queue Empty 224 tests performed` (`Build/automation_groxs.log`).
- **GROXS-Sichtprüfung:** Der Editor-Preview (`-ws2heropreview=bollwerk`)
  zeigt GROXS ausgewählt mit gelbem T-Shirt, RAM-Aufdruck und Brille
  (`Build/preview_grox/hero_preview_window.png`); das Blender-Turnaround
  `Art/Renders/grox_check_sheet.png` zeigt die Front mit dem RAM-Schriftzug.
- **20-Wellen-Lauf auf Android:** Auf Gerät `f030379a` (Poco F7 Pro) lief die
  Kampagne im Kurpark als GROXS (`hero=bollwerk`, Strategie `ranged`,
  Seed 81201) über alle 20 Wellen: `RUN OUTCOME run=1 outcome=victory wave=20
  kills=894 level=14 players=1 materials=679`, `CAMPAIGN PROOF COMPLETE
  wave=20`, `ARENA COMPLETE arena=kurpark after wave 20 (894 kills, 4210 shots,
  7760 hits)`, RunReport gespeichert (`Build/android_campaign20_v2_final.trace`
  und `.log`). Im selben Lauf: 77 `ARENA SIGHTLINE`-Zeilen.
- **Titel- und Spielbild auf Android:** Wintertitel mit Deko
  (`Build/android_title_final.jpg`) und Kurpark-Spielstart mit isometrischer
  Kamera, HUD und Löschwasserstrahl (`Build/android_gameplay_final2.jpg`);
  Benchmark über 4 Qualitätsstufen: avg fps 55,89 / 58,13 / 60,14 / 59,92, kein
  Absturz, kein FATAL (`Build/android_bench_final.log`).
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.64 --ue-root D:/Epic-Unreal/UE_5.9
  --android-out C:/WS2-Android-1.1.64 --sim-work D:/WS2-Update-Sim-1.1.64
  --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
  `RELEASE_ALL_LOCAL_OK` (`Build/release_all_1.1.64_local.log`). Shipping, Editor
  und BuildCookRun sind bestanden (`RELEASE_BUILD_OK steps=3`); das Windows-Paket
  hat 24 Dateien, der Android-BuildCookRun ist bestanden. Download-Budget:
  `DOWNLOAD_SIZE_OK 1.1.64 apk_bytes=230021319 budget_bytes=285000000
  headroom_bytes=54978681` (eingebettete Spieldaten 148.738.566 Bytes). Delta
  1.1.63 → 1.1.64: `PASS` (8 geändert, 0 entfernt, 415.478.766 Bytes, 396,2 MiB).
  Update-Simulation 1.1.63 → 1.1.64: `PASS` (Download 524.061.586 Bytes, 30
  Einträge entpackt, Neustart ohne neue Anfrage).
- **Gerätetest 1.1.64:** Poco F7 Pro (`f030379a`, Android 17/API 37, arm64-v8a): 1.1.64/81 per
  `adb install -r` installiert (`Success`). `python
  Tools/check_android_arm64_device.py --serial f030379a --apk
  C:/WS2-Android-1.1.64/WiesbadenSurvivors2-Android-arm64.apk --observe-seconds
  20 ...` endete mit Exit 0 und `ANDROID_ARM64_ACCEPTANCE_OK`: Paket, Version
  1.1.64 (81), APK-Hash `9e85cad4…d8cd19`, Kaltstart `Status=ok` (578 ms),
  21,71 s stabiler Vordergrund, kein `FATAL EXCEPTION`/ANR im Beobachtungsfenster.
  Der Screenshot `Build/android_1.1.64_device/shots/ws2-01.png` zeigt den
  Wintertitel und „Version 1.1.64“. Belege: `Build/android_1.1.64_device/`.
- Balance, Klang und übrige Spielinhalte entsprechen 1.1.63; die
  Charakterwerte von GROXS (Rüstung 4, +25 LP, −8 Tempo) und die
  Fähigkeitswerte sind unverändert.

## Artefakte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.64-Windows-x64.zip` | 419.951.300 | `2E4EF04247962E5CC1FCC51A6EDD6FEFE442228BD6C19AFAD86169EC001FC92E` |
| `WiesbadenSurvivors2-1.1.64-Android-arm64.apk` | 230.021.319 | `9E85CAD412360F65006D2470C9F73363F682B268B6B6A0945081049E68D8CD19` |
| `WiesbadenSurvivors2-1.1.64-debug-symbols.zip` | 77.194.813 | `7099D0908996C52B4B5909727E6B3EB94D04F2F30F435AE827A4358A40DC164F` |
| `WiesbadenSurvivors2-1.1.64-engine-extras.zip` | 21.828.121 | `AB231A63EAF5A55EA7CA9809634B61ACB293266F9957E7F1B96ED40168F7162D` |
| `WiesbadenSurvivors2-1.1.63-to-1.1.64-Windows-x64-delta.zip` | 415.478.766 | `45B63C01F7EB1AF3C3762657E6B49E0AFEAF0C0AF1D00921802A934661260F5E` |

Die 1.1.64-APK hat Versionscode 81, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat
(`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`).
Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist bytegleich mit der
versionierten APK. Die Prüfsummendateien erzeugt der Veröffentlichungs-Schritt
aus denselben Digests.

## Offene Punkte

- **Menschliche Spielprüfung:** Keine vollständige Runde mit 1.1.64 von Hand
  gespielt; der 20-Wellen-Lauf auf dem Telefon war ein automatisierter
  Kampagnen-Beweis, keine manuelle Sichtprüfung aller Wellen und Fusionen.
- **GROXS:** Die Flüche sind Text-Sprechblasen; eine eingesprochene
  Sprachausgabe gibt es nicht. Die Sichtprüfung der Sprechblase im laufenden
  Gefecht auf dem Telefon steht aus (Mechanik und Text sind gebaut und
  getestet).
- **Gerät:** Kein längerer FPS-/Speicher-/Thermik-Lauf (Soak); der
  In-App-Update-Weg von 1.1.63 auf 1.1.64 wurde nicht durchgespielt.
- **Externe Punkte:** Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten
  Geräten und hörbare Abnahme bleiben offen. Der selbstgehostete Runner
  `WS2-HP-UE59` ist offline; Bau und Veröffentlichung laufen lokal über den
  Draft-first-Pfad von `Tools/release_all.py`.
