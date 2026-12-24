# Wiesbaden Survivors 2 · 1.1.63 (Windows und Android)

Stand 24. Dezember 2026. 1.1.63 ist ein Übersichts-, Leistungs- und
Größen-Release: Drei HUD-Profile sorgen für eine ruhigere Anzeige, eigene
Rollenmarker kennzeichnen Fernkampf- und Hilfsgegner, und Fähigkeitseingaben
kurz vor Ende der Abklingzeit gehen nicht mehr verloren. HUD und
Gegnerdarstellung erzeugen weniger Zwischenpuffer und Textkopien pro Frame;
Proof-Code wird nur noch in Entwicklungs-Builds kompiliert. Die
Android-Texturgruppen sind auf 1024 Pixel begrenzt, wodurch die APK auf
229.561.327 Bytes sinkt (der Boden ist am Telefon etwas weicher). Balance,
Klang und Spielinhalte bleiben gegenüber 1.1.62 unverändert. Version 1.1.63,
Android-Versionscode 80.

## Das ist neu

### HUD-Profile VOLL / KOMPAKT / MINIMAL

- **Drei Profile:** `WS2InterfaceStyle` kennt jetzt `EWS2HudProfile` mit
  `Full`, `Compact` und `Minimal` sowie `HudProfile()`, `SetHudProfile`,
  `CycleHudProfile` und `HudProfileLabel` (`VOLL`, `KOMPAKT`, `MINIMAL`).
  Die Wahl wird in `GGameUserSettingsIni` unter `[WS2.Interface] HudProfile`
  gespeichert.
- **Schaltbare Anzeigen:** `HudProfileShowsFpsLine`, `HudProfileShowsTips`,
  `HudProfileShowsWavePreviewDuringWave` und `HudProfileShowsBuildBar` steuern
  FPS-Zeile, Tipps, Wellenvorschau und Build-Leiste. In `KOMPAKT` entfallen
  FPS-Zeile, Tipps und die Vorschau während einer laufenden Welle; `MINIMAL`
  blendet zusätzlich die Build-Leiste aus. Außerhalb einer Welle bleibt die
  Vorschau in allen Profilen sichtbar, und auf Mobilgeräten bleibt die
  FPS-Zeile wie bisher ausgeblendet.
- **Bedienung:** Die Option `HUD-Profil · <Label>` in `WS2PlayerController.cpp`
  schaltet zyklisch weiter; der Hilfetext beschreibt die Profile und die
  Rollenmarker. Der Test `WS2.HUD.Profile.VisibilityRules` prüft die Regeln.

### Rollenmarker für Fernkampf- und Hilfsgegner

- **Eigene Formen und Farben:** `WS2EnemyRoleMarker` ordnet Schütze, Spucker,
  Mörser, Heiler und Beschwörer je ein eigenes Bodensymbol außerhalb des
  Statusrings zu (Schütze vier Striche, Spucker drei Balken, Mörser vier
  Eckklammern, Heiler vier Rauten, Beschwörer sechs Punkte). Die Formen
  unterscheiden sich auch ohne Farberkennung; die Beschriftungen lauten
  `SCHÜTZE`, `SPUCKER`, `MÖRSER`, `HEILER` und `BESCHWÖRER`.
- **Einbindung:** `WS2Crowd.cpp` zeichnet die Markierung über
  `DrawEnemyRoleMarker`; für die Off-Screen-Pfeile haben die Rollen Priorität
  1. Gewöhnliche Gegner behalten ihre bisherige Anzeige. Der Test
  `WS2.Combat.Clarity.EnemyRoleMarkers` prüft Zuordnung, Farben, Formen,
  Baranzahl und Drehung.

### Gepufferte Fähigkeitseingaben

- **0,15 s Puffer:** `FWS2AbilityInput` in `WS2MovementInput.h` merkt sich
  einen Tastendruck innerhalb von `BufferSeconds = 0,15` vor Ablauf der
  Abklingzeit (mit 0,10 s Nachlauf für einen langsamen mobilen Frame) und löst
  die Fähigkeit beim Freiwerden einmalig aus. Ein Druck ohne anstehende
  Abklingzeit oder mit blockiertem Wirken wird wie bisher verworfen. Die
  Verdrahtung liegt in `WS2PlayerController.cpp`; `WS2MovementInputTest.cpp`
  deckt die Pufferfälle ab.

### Leistung: weniger Speicherarbeit pro Frame

- **Inkrementelle Instanzpuffer:** `FWS2InstanceFrameBuffer`,
  `SubmitDirectInstance`, `TrimFrameInstances`, `FlushHitFeedbackMeshes`,
  `FlushEnemyDefeatLayers` und `WS2GroundBars::FlushMesh` schreiben
  Instanzdaten direkt in wiederverwendete Puffer, statt sie pro Frame komplett
  neu aufzubauen. Das betrifft Crowd-, Boss-, Gefahren- und Effektdarstellung.
- **HUD und Zustand:** HUD-Texte werden zwischengespeichert und über
  Rebuild-Zähler aktualisiert; `WS2GameMode`/`WS2GameState` kopieren den
  HUD-Zustand nicht mehr und verwenden die Puffer in `BuildHudState` weiter.
  Die Tests `WS2.HUD.Profile.VisibilityRules` und die erweiterten
  Textprüfungen in `WS2StageOneFeelTest.cpp` sichern die Anzeige ab. Ein neuer
  FPS-/Thermik-Messlauf auf dem Gerät steht noch aus.

### Proof-Code nur noch für Entwicklungs-Builds

- **Verschoben:** Die 26 Proof-Quelldateien liegen jetzt unter
  `Source/WS2Gameplay/Private/Proof/`; `WS2Gameplay.Build.cs` nimmt
  `SkipSourceDirectories.Add("Private/Proof")` für Shipping-Builds auf.
  `WS2ProofCompat.h` entfernt Proof-Schalter und -Texte aus den verbliebenen
  Laufzeitdateien. Das Spielverhalten im Shipping-Build bleibt unverändert;
  die Proof-Werkzeuge stehen weiter für Entwicklungs-Builds bereit.
- **Android-Clang:** `WS2StageThreeAudio.cpp` kompiliert wieder mit Android-
  Clang (eine Schleife mit sofortigem `break` wurde durch einen einfachen
  Iterator-Aufruf ohne Verhaltensänderung ersetzt).

### Android: 1024er-Texturgrenze und kleinere APK

- **Nur Android:** `Config/DefaultDeviceProfiles.ini` setzt im
  `[Android DeviceProfile]` 20 Texturgruppen auf `MaxLODSize=1024`; UI,
  Pixels2D, 8BitData, 16BitData und Bokeh bleiben unverändert. Der
  Windows-Cook und die Editor-Anzeige behalten die volle Quellauflösung.
- **Gemessene Wirkung:** Der Vergleich zweier lokaler Pakete desselben
  Quellstands ergab 262.035.439 → 229.560.755 Bytes (−32.474.684 Bytes,
  −12,4 %). Die finale 1.1.63-APK nach der Versionsumstellung misst
  229.561.327 Bytes und liegt damit 55.438.673 Bytes unter dem Budget von
  285.000.000 Bytes. Die Boden-Texturen sind auf dem Telefon etwas weicher;
  die Texturgruppen für Figuren und Waffen bleiben spielbar und wurden im
  früheren Sichtvergleich nicht beanstandet. Details stehen in
  `Docs/Android-Download-Groesse.md`.

### Unverändertes Spiel

- Balance (`weapons.json`, `bosses.json`, `fusion_recipes.json`,
  `arenas.json`), Klang, Haptik und Spielinhalte entsprechen 1.1.62.
- Der Kontakt-Schatten unter regulären Gegnern bleibt wie in 1.1.62
  standardmäßig an.

## Prüfungen und Belege

- **Python:** `python -B -m unittest discover -s Tools -p "test_*.py" -v`
  endete mit Exit 0: **435 Tests OK, 2 übersprungen**
  (`Build/python_tests_1163.log`). Die beiden Skips sind umgebungsabhängig:
  `WS2_QR_LIVE_CHECK=1` für den Live-QR-Alias und ein fehlender älterer
  paketierter LAN-Testbuild.
- **Test-Race behoben:** Die wiederholte Suite deckte auf, dass `Tools/ws2_relay.py` das Ereignis `host_registered` erst nach der UDP-Antwort emittierte und der Client dadurch vor dem Eintrag antworten konnte. `host_registered` und `guest_left` werden jetzt vor der Antwort emittiert; 20 Wiederholungen der Relay-Tests und die komplette Suite liefen danach grün.
- **UE-Automation `WS2.`:** **213/213 Success**, 0 Fehlschläge, Exit 0,
  `Automation Test Queue Empty 213 tests performed`
  (`Build/automation_full_1163.log`).
- **Balance und Quelltext:** `Tools/weapon_balance.py --check` meldet
  `PASS 48 weapons, 240 tiers`; `check_cpp_balance.py` meldet `balanced`;
  `check_wave_balance.py` und `check_progression.py` enden mit Exit 0;
  `git diff --check` ist sauber.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.63
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.63
  --sim-work D:/WS2-Update-Sim-1.1.63 --zen-cache C:/WS2-Android-Zen-1.1.51
  --stop-after-sim` endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.63_local.log`). Shipping, Editor und BuildCookRun
  sind bestanden (`PASS shipping`, `PASS buildcookrun`, `PASS archive`,
  `RELEASE_BUILD_OK steps=3`); Windows-Paket und Android-BuildCookRun sind
  bestanden. Die Download-Prüfung meldet `DOWNLOAD_SIZE_OK 1.1.63
  apk_bytes=229561327 budget_bytes=285000000 headroom_bytes=55438673`. Das
  Delta 1.1.62 → 1.1.63 hat 6 geänderte und 0 entfernte Dateien
  (100.486.662 Bytes, 95,8 MiB). Die Update-Simulation 1.1.62 → 1.1.63 lud
  523.372.635 Bytes, entpackte 30 Einträge und startete ohne neue Anfrage neu.
- **Gerätetest:** Poco F7 Pro (`f030379a`, Android 17/API 37, arm64-v8a);
  1.1.63/80 per `adb install -r` über 1.1.62 installiert (Success,
  `firstInstallTime` unverändert 2026-12-09 19:53:40, `lastUpdateTime`
  2026-12-24 05:47:12). `python Tools/check_android_arm64_device.py --serial
  f030379a --apk C:/WS2-Android-1.1.63/WiesbadenSurvivors2-Android-arm64.apk
  --observe-seconds 20 ...` endete mit Exit 0 und
  `ANDROID_ARM64_ACCEPTANCE_OK`: Paket, Version 1.1.63 (80), installierter
  APK-Hash `bffb7dd3…2eed7`, Kaltstart `Status=ok` (574 ms), 21,52 s stabiler
  Vordergrund und kein `FATAL EXCEPTION`/ANR im Beobachtungsfenster. Der
  Screenshot zeigt den Dialog „Was ist neu in 1.1.63“ und den Titel
  „Version 1.1.63“. Belege: `Build/android_1.1.63_device/`.

## Artefakte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.63-Windows-x64.zip` | 419.507.208 | `0A4213B273838E039CE2685E5DF75BCD755C3EA784778ADE657715812A24EF86` |
| `WiesbadenSurvivors2-1.1.63-Android-arm64.apk` | 229.561.327 | `BFFB7DD3BE881C1DDC18671DB8523CDB0A6B348B5ACB97BB878EC8C36312EED7` |
| `WiesbadenSurvivors2-1.1.63-debug-symbols.zip` | 76.959.323 | `331AF37C10385AAEF50CA47AA451DC18579DB845C0E98F16DF76603C1AA7F7D5` |
| `WiesbadenSurvivors2-1.1.63-engine-extras.zip` | 21.828.121 | `63B339A29F34CDE76F16060809FD69D9392507CAE1076502765EDD8E85DB02D4` |
| `WiesbadenSurvivors2-1.1.62-to-1.1.63-Windows-x64-delta.zip` | 100.486.662 | `E32AE8EFCBE9B49CB551716547F742E215873AF7AB797F35F6F2760C26800115` |

Die 1.1.63-APK hat Versionscode 80, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit
gepinntem Zertifikat (`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`).
Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist bytegleich mit der
versionierten APK. Die Prüfsummendateien erzeugt der Veröffentlichungs-Schritt
aus denselben Digests. Der lokale Lauf endete mit `RELEASE_ALL_LOCAL_OK`; die
Veröffentlichung läuft über den Draft-first-Pfad von `Tools/release_all.py`.

## Offene Punkte

- **Menschliche Testrunde:** Kein Mensch hat 1.1.63 über mehrere Wellen
  gespielt; HUD-Profile, Rollenmarker und Fähigkeitspuffer sind über Tests,
  Gerätekaltstart und Screenshot belegt, nicht über eine vollständige Runde.
- **Gerät:** Der Gerätecheck lief 20 s im Vordergrund mit Kaltstart,
  Installation und Screenshot; ein längerer Spiel-, FPS-, Speicher- und
  Thermik-Lauf (Soak) sowie eine Sichtprüfung der Profile und Rollenmarker im
  laufenden Spiel stehen aus. Der In-App-Update-Weg von 1.1.62 auf 1.1.63
  wurde nicht durchgespielt (nur lokale APK-Installation über `adb`).
- **Öffentliche Reichweite:** Ein öffentlicher Relay-Server und die
  menschliche LAN-Prüfung mit zwei echten Geräten bleiben wie bisher offen.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; Bau und
  Veröffentlichung laufen lokal über denselben Draft-first-Pfad.
