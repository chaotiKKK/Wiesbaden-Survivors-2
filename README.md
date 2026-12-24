Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.65 für Windows und Android (24. Dezember 2026).

# Wiesbaden Survivors 2 · Geburtstagsedition

**Aktuelle Downloads 1.1.65:** **[Windows x64 1.1.65 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.65/WiesbadenSurvivors2-1.1.65-Windows-x64.zip)** · **[Android ARM64 1.1.65 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.65/WiesbadenSurvivors2-1.1.65-Android-arm64.apk)** · [Deutsche Release-Notizen 1.1.65](Docs/Release/v1.1.65/NOTIZEN.md)

**Release 1.1.66 (24. Dezember 2026, lokal gebaut, Veröffentlichung ausstehend):** Leistungs-Feinschliff ohne neue Spielinhalte: Die vier Fluch-Symbole werden einmalig beim HUD-Aufbau vorgeladen (kein PNG-Dekodieren oder Texturerzeugen im Paint-Pfad, kein dauerhaftes `AddToRoot`), und die Android-Haptik formatiert Trace-Text nur noch bei aktiver Diagnose. Eine standardmäßig abgeschaltete Frame-/Haptik-Aufzeichnung ist im Shipping-Build enthalten. Ein Praxislauf der Shipping-APK auf dem Poco F7 Pro (mit sechs Screenshots während des Gefechts und Touch-Tippserien, also kein screenshotfreier Messlauf) zeigt in 3508 Kern-Frames nach 10 s Aufwärmzeit: 112 Pulse-Frames (116 Pulse) avg 16,573 ms / p95 18,787 ms / Max 22,977 ms (1 über 20 ms, 0 über 33 ms) gegenüber 3396 Frames ohne Haptikaufruf avg 16,639 ms / p95 18,239 ms / Max 52,397 ms; dichte 1-s-Fenster mit ≥3 Pulsen Max 22,977 ms gegenüber ruhigen Fenstern Max 22,831 ms. Der Aufwärmframe mit 244,8 ms bei 8,2 s enthält einen Touch-Puls an seinem Ende; ein sauberer, screenshotfreier Nachweis ohne Zusatzlast steht ebenso aus wie Messung und ARM64-Akzeptanzcheck mit der finalen 1.1.66-Release-APK (232.591.059 Bytes, Versionscode 83) und die Veröffentlichung, weil das Poco F7 Pro die Verbindung verlor. Belege: [Docs/evidence/android-perf-20261224/INDEX.md](Docs/evidence/android-perf-20261224/INDEX.md).

**Release 1.1.65 (24. Dezember 2026):** **GROXS** hat ein neues, mit Meshy erstelltes 3D-Modell mit PBR-Texturen, und seine vier russischen Flüche zeigen eigene Meshy-Bildsymbole in einer gelb-schwarzen HUD-Sprechblase (keine Sprachausgabe). Auf Android laufen Vibrationspulse jetzt asynchron auf einem eigenen Java-Arbeitsthread und werden gebündelt; der kurze globale Treffer-Zeitstopp entfällt dort (Kamera-Kick und Klang bleiben). Die Android-APK misst 232.587.499 Bytes (Versionscode 82); Automation 224/224 Success, Python 443 Tests OK (2 Umgebungs-Skips), der ARM64-Gerätecheck auf dem Poco F7 Pro endete mit `ANDROID_ARM64_ACCEPTANCE_OK`. [Release-Notizen 1.1.65](Docs/Release/v1.1.65/NOTIZEN.md) · [Docs/Release-1.1.65.md](Docs/Release-1.1.65.md) · [GitHub-Release 1.1.65](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65).

**Release 1.1.64 (24. Dezember 2026):** Aus T.Boehmer wird **GROXS**: ein 2,20-m-Riese mit gelbem RAM-T-Shirt, dicker schwarzer Brille und russischen Flüchen als Text-Sprechblase bei seiner Fähigkeit (Mechanik unverändert). Dazu kommen der Winter-Titlescreen, die feste 2,5D-Isometrie in allen Modi, weich auf 20 cm absinkende Okkluder in den Arenen, intelligente Wellenrollen (Schwarm/Kessel/Belagerung ab Welle 4 mit Schwarmverhalten) und klarere Waffen- und Fusionseffekte. Die Android-APK misst 230.021.319 Bytes (Versionscode 81); Automation 224/224 Success, Python 443 Tests OK (2 Umgebungs-Skips), der ARM64-Gerätecheck auf dem Poco F7 Pro endete mit `ANDROID_ARM64_ACCEPTANCE_OK`. [Release-Notizen 1.1.64](Docs/Release/v1.1.64/NOTIZEN.md) · [Docs/Release-1.1.64.md](Docs/Release-1.1.64.md) · [GitHub-Release 1.1.64](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.64).

**Release 1.1.63 (24. Dezember 2026):** Übersicht, Leistung und Größe: Drei HUD-Profile (VOLL/KOMPAKT/MINIMAL) räumen die Anzeige auf, eigene Rollenmarker kennzeichnen Schütze, Spucker, Mörser, Heiler und Beschwörer, und Fähigkeitseingaben kurz vor Ende der Abklingzeit werden 0,15 s gepuffert. HUD und Gegnerdarstellung schreiben Instanzdaten inkrementell, Proof-Code wird nur noch für Entwicklungs-Builds kompiliert, und die Android-Texturgrenze von 1024 Pixeln senkt die APK auf 229.561.327 Bytes (Boden am Telefon etwas weicher). Balance, Klang und Spielinhalte bleiben gegenüber 1.1.62 unverändert. 1.1.63 wurde lokal gebaut, geprüft und über den Draft-first-Pfad von `Tools/release_all.py` veröffentlicht; der ARM64-Gerätecheck auf dem Poco F7 Pro endete mit `ANDROID_ARM64_ACCEPTANCE_OK`. [Release-Notizen 1.1.63](Docs/Release/v1.1.63/NOTIZEN.md) · [Docs/Release-1.1.63.md](Docs/Release-1.1.63.md) · [GitHub-Release 1.1.63](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.63).

**Release 1.1.62 (24. Dezember 2026):** Der Kontakt-Schatten unter regulären Gegnern ist jetzt standardmäßig an und macht Figuren in dichten Wellen besser unterscheidbar (`-ws2enemyshadow=0` schaltet ihn ab). Die Schatten-Ebene entsteht schon in `BeginPlay` und kostet beim ersten Gegner keinen Ruckler. Das HUD kopiert Waffen- und Synergiehinweiszeilen nicht mehr in jedem Frame. Zwei Test-Erwartungen aus dem 1.1.60-Waffenschaden sind an der Ursache nachgezogen; Balance, Klang und Spielinhalte bleiben gegenüber 1.1.61 unverändert. 1.1.62 wurde lokal gebaut, geprüft und über den Draft-first-Pfad von `Tools/release_all.py` veröffentlicht. [Release-Notizen 1.1.62](Docs/Release/v1.1.62/NOTIZEN.md) · [GitHub-Release 1.1.62](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.62).

**Release 1.1.58 (23. Dezember 2026):** Der HUD-Fix bringt die Gegner-/Statistik-Karte auf dem Telefon nach dem Schließen des Shops zurück (sie war in 1.1.57 nach dem ersten Shop unsichtbar geblieben). Dazu dokumentiert 1.1.58 den langen Gerätelauf auf dem Poco F7 Pro über drei gespielte Runden mit 38 Wellen inklusive Boss-Wellen: kein Absturz, kein `FATAL`, rund 60 fps, keine thermische Drosselung. Balance und Spielinhalte bleiben unverändert. 1.1.58 wurde lokal gebaut, geprüft und über den Draft-first-Pfad von `Tools/release_all.py` veröffentlicht. [Release-Notizen 1.1.58](Docs/Release/v1.1.58/NOTIZEN.md) · [Docs/Release-1.1.58.md](Docs/Release-1.1.58.md) · [GitHub-Release 1.1.58](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.58).

**Release 1.1.57 (23. Dezember 2026):** Mobil-Layout, Performance und Stabilität: Die HUD-Anzeigen stehen auf dem Telefon rechtsbündig unter der Gegner-/Statistik-Karte, die Aktionsbuttons (Y/L/X/B/R/A) sitzen weiter unten, die automatische Qualitätsregelung erkennt einzelne Ruckler und stellt auf Android die Auflösung stufenweise ein, und die Boss-Silhouette nutzt nur noch Bounds-Ecken statt Renderdaten. Balance und Spielinhalte bleiben unverändert. 1.1.57 wurde lokal gebaut und geprüft und über den Draft-first-Pfad von `Tools/release_all.py` veröffentlicht. [Release-Notizen 1.1.57](Docs/Release/v1.1.57/NOTIZEN.md) · [Docs/Release-1.1.57.md](Docs/Release-1.1.57.md) · [GitHub-Release 1.1.57](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.57).

Die gemeinsame Family-&-Friends-Fassung enthält weiterhin die vollständige
Audio-/Musikabdeckung mit Lautstärkeregelung, Barrierefreiheit mit eigenem
Hochkontrast, Textskalierung und Beschriftungen, die prüfbare LAN-Beitritts-UX
sowie Flow, Zugabe, perfektes Ausweichen, Wellen-Aufträge, Kopfgeld-Elite,
Arena-Kills und Todes-Coach aus 1.1.47 bis 1.1.51, die Boss-Balance für
Welle 5 aus 1.1.52, die Boss-Tests und die Koop-Salven-Nachbesserung aus
1.1.53, aus 1.1.54 die Update-Speicherprüfung, die breitere mobile
Vorschaukarte und der Boss-Balance-Runner sowie aus 1.1.55 die sechs
Ausbaupunkte (Gefahrensprache, Boss-Signaturen, Fusion und Waffenstufen,
Koop-Signale, Arena-Atmosphäre, Rundenfortschritt), das Flow-Spielgefühl, die
vier Layout-Fixes am Telefon und die kleinere Android-APK, aus 1.1.56 die
rechtsbündige HUD-Anordnung und die Touch-Buttons unten rechts sowie aus
1.1.57 die HUD-Spalte unter der Stat-Karte, tiefere Touch-Buttons, die
Hitch-/Auflösungsregelung und den Boss-Silhouetten-Fix, aus 1.1.58 der
HUD-Karten-Fix nach dem Shop und der dokumentierte Langzeitlauf über drei
Runden, aus 1.1.62 die standardmäßigen Kontakt-Schatten unter Gegnern und
die aufgeräumte HUD-Textverarbeitung sowie aus 1.1.63 die HUD-Profile
VOLL/KOMPAKT/MINIMAL, die Rollenmarker für Fernkampf- und Hilfsgegner,
gepufferte Fähigkeitseingaben, die 1024er-Texturgrenze für Android und die
weitere Performance-Arbeit sowie aus 1.1.64 der Umbau von T.Boehmer zu GROXS
(gelbes RAM-T-Shirt, Brille, russische Fluch-Sprechblasen), der Wintertitel, die
feste 2,5D-Isometrie, die Okkluder-Absenkung, die intelligenten Wellenrollen mit
Schwarmverhalten und die klareren Waffen- und Fusionseffekte sowie aus 1.1.65
das Meshy-Modell für GROXS, die Fluch-Bildsymbole und die asynchrone
Android-Vibration ohne Treffer-Zeitstopp sowie aus 1.1.66 die vorgeladenen
Fluch-Symbole, die Haptik-Hotline ohne Trace-Arbeit und die opt-in
Frame-/Haptik-Aufzeichnung für die Geräteabnahme.
Geräteabhängige Punkte (LAN mit zwei echten Geräten, Leistung/Thermik,
In-App-Update am Telefon, hörbare Abnahme und Sichtprüfung am Gerät) bleiben
ausdrücklich offen. Details und Prüfsummen stehen in den
[Release-Notizen 1.1.65](Docs/Release/v1.1.65/NOTIZEN.md).
[Mod-Beschreibung](Mods/Brandmauer/README.md) · [Übergabe](HANDOFF.md)

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia und Sebastian verteidigen mit dem Wiesbadener Team sieben Schauplätze. Spiele allein, im LAN oder online per Direkt-IP, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet. Der aktuelle Quellstand baut mit **Unreal Engine 5.9.0**.

Leonidas hält Gegner mit dem Löschwasserstrahl auf Abstand. Sylvia wirft zwölf Darts einzeln und lädt 1,5 Sekunden nach. Ihr Bullseye bündelt alle zwölf auf ein Ziel. Sebastian setzt seine IT-Ausrüstung, Tesla-Angriffe und den Phasen-Dash ein. Neue Gegnerwellen kündigen sich an mehreren Flanken an. Die Deckung sitzt am Arenarand.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk. Für Online-Koop braucht der Host eine erreichbare öffentliche IP und eine Portfreigabe UDP 7777.

Diese Beschreibung gilt für das Basisspiel: Im Titelmenü öffnet **EINZELSPIELER** den Solo-Einstieg mit Figuren- und Arenaauswahl. Wer **MEHRSPIELER · ONLINE / LAN** wählt, wartet in der Lobby auf Mitspieler. Sobald mindestens zwei Personen verbunden sind, kann der Gastgeber **Partie starten** wählen. **Laden** setzt ein Solospiel ab der zuletzt gespeicherten Wellenpause fort. Im Spiel öffnet **Menü** die Optionen und die Befehle zum Zurückkehren oder Beenden. In den Optionen lassen sich Schriftgröße, Hochkontrast, Lautstärke, Farbkorrektur, Kameraeffekte, 3rd-Person-Kamera und Tastenbelegung einstellen.

Über **Brandmauer** öffnen Spieler die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Das Spiel prüft Updates automatisch und lädt das passende Windows- oder Android-Paket samt Fortschrittsanzeige herunter.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die Wiederherstellung der UE-5.9-Umgebung und die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md); `python Tools/check_ue59_build_env.py` prüft die Voraussetzungen read-only.
- Ein vollständiger Release läuft mit `python Tools/release_all.py`: Build, Windows-ZIP, Android-APK mit QR-Alias, Update-Simulation, Upload mit Wiederholung bei Netzfehlern. Alle Assets landen zuerst in einem Draft-Release; erst nach bestandener Prüfung von Vorhandensein, Größe, SHA-256, Prüfsummendateien, APK-v2-Signatur und `releases/latest` wird veröffentlicht. Bei einer Abweichung bleibt das Release Draft. Der Tag-Workflow `.github/workflows/windows-release.yml` nutzt denselben Pfad mit `--skip-build --skip-sim`; `--verify-only` prüft ein veröffentlichtes Release ohne Änderung.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): Testmittel, Testplan für ein ARM64-Telefon, Cloud- und ARM-Host-Fallback sowie die Restgrenze. `python Tools/check_android_arm64_device.py` ist der vollständige Abnahmecheck: physisches ARM64-Gerät, installierte Version `1.1.66` (83), APK-Hash, realer Kaltstart, stabiler Vordergrund und kein Crash/ANR im Beobachtungsfenster. Fehlt ein Nachweis oder das Gerät, endet es mit Exit 1 und einem differenzierten `ANDROID_ARM64_ACCEPTANCE_*`-Urteil statt PASS.
- Der lokale Paketbau verwendet `python Tools/package_lan_pair.py --out <neuer Zielordner>`. Das Skript erstellt und überprüft das Windows-ZIP und die signierte Android-APK aus demselben Quellstand.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Windows-Relay-Server](Docs/Relay-Server-Windows.md) · [Ergebnisse zur LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Aktuelle Übergabe](HANDOFF.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

### Release 1.1.66 (Windows und Android, lokal gebaut, Veröffentlichung ausstehend)

1.1.66 ist ein Leistungs- und Nachweis-Release ohne neue Spielinhalte. Die
vier Fluch-Symbole lädt `SWS2PlayerMarker::Construct` jetzt einmalig in
`PreloadCurseIcons()` (`TStrongObjectPtr<UTexture2D>`, `TUniquePtr<FSlateBrush>`);
im `OnPaint` werden nur noch Kopien der vorgeladenen Brushes gezeichnet.
`WS2Curses::Line`/`EmblemIndex` in `Source/WS2Core/Public/WS2CurseLines.h`
teilen sich Fähigkeit und HUD. `SendToAndroidWorker` in `WS2Haptics.cpp` misst
und formatiert `HAPTIC ... callUs` nur noch bei aktivem Trace oder aktiver
Aufzeichnung; `WS2PackageTrace` cacht seinen Pfad. Der neue opt-in
`WS2PerfRecorder` schreibt `perf_frames.csv` und `perf_haptics.csv` nur mit
`[WS2.Performance] FrameTrace=True` in der internen
`GameUserSettings.ini` (Shipping) oder `-ws2perftrace` (Development).
Der lokale Lauf
`python Tools/release_all.py --version 1.1.66 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.66 --sim-work D:/WS2-Update-Sim-1.1.66
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor und BuildCookRun sind bestanden
(`RELEASE_BUILD_OK steps=3`), die Android-APK misst 232.591.059 Bytes
(Budget 285.000.000 Bytes, eingebettete Spieldaten 151.302.100 Bytes), das
Delta 1.1.65 → 1.1.66 ist 101.157.259 Bytes groß (6 geändert, 0 entfernt,
96,5 MiB), und die Update-Simulation 1.1.65 → 1.1.66 bestand mit 30 entpackten
Einträgen (Download 530.691.489 Bytes) ohne neue Anfrage nach dem Neustart.
Automation `WS2.` 224/224 Success, Python 443 Tests OK (2 Umgebungs-Skips),
`git diff --check` sauber. Der Praxislauf mit der Shipping-APK (Kandidat mit
identischem Code, 232.591.535 Bytes) auf dem Poco F7 Pro ist in
[Docs/evidence/android-perf-20261224/INDEX.md](Docs/evidence/android-perf-20261224/INDEX.md)
belegt; er enthält sechs Fluch-Screenshots während des Gefechts und ist kein
screenshotfreier Messlauf. Alle vier Fluch-Symbole wurden in diesem Build im
Gefecht fotografiert. Die finale Release-APK konnte nach dem lokalen Build
nicht mehr installiert werden, weil das Gerät während des Builds die
USB-Verbindung und WLAN verlor; sauberer Messlauf, ARM64-Akzeptanzcheck und
Veröffentlichung von 1.1.66 bleiben bis zum erneuten Anschließen offen.

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.66-Windows-x64.zip` | 427.231.754 | `4E48A255CD021BE27D51EC7E7B7425A5DCF764CC0194B201758BDF646D30353C` |
| `WiesbadenSurvivors2-1.1.66-Android-arm64.apk` | 232.591.059 | `D4E84B5CEB83AD866B36DE80B7E95A707CE6BF37390646E9AF528D052FFA2500` |
| `WiesbadenSurvivors2-1.1.66-debug-symbols.zip` | 76.544.323 | `FB46AC0A0A08C083B1B3E3FFB1E74EC312D557D1593B546D52D3CA9F2EC91F50` |
| `WiesbadenSurvivors2-1.1.66-engine-extras.zip` | 21.828.121 | `91A4B00ED29F56BCBC2752C3F9E0F174E846DA2F46341577DDC68B1A22FDB798` |
| `WiesbadenSurvivors2-1.1.65-to-1.1.66-Windows-x64-delta.zip` | 101.157.259 | `E765B906F29FE5F00D81556BA8D98379833EB8C9B9750A64888CED8B7349BD9A` |

Die 1.1.66-APK hat Versionscode 83, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit dem
gepinnten Zertifikat. Details stehen in
[Docs/Release-1.1.66.md](Docs/Release-1.1.66.md) und
[Docs/Release/v1.1.66/NOTIZEN.md](Docs/Release/v1.1.66/NOTIZEN.md).

### Release 1.1.65 (Windows und Android, veröffentlicht)

1.1.65 ist das Meshy- und Mobil-Performance-Release. **GROXS** wurde mit
Meshy neu modelliert (Text to Image `nano-banana-3`, Image to 3D `meshy-t2.5`
mit PBR `meshy-7`, Mixamo-Rigging, Animation `RunFast`; 11.800 Dreiecke,
3 LODs, 2048er-PBR-Texturen) und ersetzt die 1.1.64-Figur; die Figur-ID
`bollwerk` bleibt unverändert. Seine vier russischen Flüche zeigen je ein
eigenes Meshy-Symbol (Fliege, Matrjoschka, Teufel, Tannenzweig) in einer
gelb-schwarzen HUD-Sprechblase; Jasmins Sprüche bleiben creme. Auf Android
laufen Vibrationspulse über einen eigenen Java-Arbeitsthread (latest-wins,
300 ms Abstand bei Bresche, 12 ms/80 ms beim Touch-Feld) und der kurze
globale Treffer-Zeitstopp entfällt (Kamera-Kick und Klang bleiben). Balance,
Klänge und Fluchtexte sind gegenüber 1.1.64 unverändert.
Der lokale Lauf
`python Tools/release_all.py --version 1.1.65 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.65 --sim-work D:/WS2-Update-Sim-1.1.65
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor und BuildCookRun sind bestanden
(`RELEASE_BUILD_OK steps=3`), das Windows-Paket hat 24 Dateien, die
Android-APK misst 232.587.499 Bytes (Budget 285.000.000 Bytes, eingebettete
Spieldaten 151.302.083 Bytes), das Delta 1.1.64 → 1.1.65 ist 422.753.225
Bytes groß (8 geändert, 0 entfernt, 403,2 MiB), und die Update-Simulation
1.1.64 → 1.1.65 bestand mit 30 entpackten Einträgen und ohne neue Anfrage
nach dem Neustart. Automation `WS2.` 224/224 Success, Python 443 Tests OK
(2 Umgebungs-Skips); der ARM64-Gerätecheck auf dem Poco F7 Pro endete mit
`ANDROID_ARM64_ACCEPTANCE_OK` (Version 1.1.65/82,
`Build/android_1.1.65_device/`). Der 20-Wellen-Kampagnenlauf auf dem Telefon
(Entwicklungs-APK) als GROXS im Kurpark endete mit Sieg in Welle 20 (885
Kills, 3640 Schüsse, 6361 Treffer, 354 s); der Trace zeigt 379
Haptik-Aufrufe mit 59–615 µs `callUs` (alle unter 1 ms) und 94
`ARENA SIGHTLINE`-Zeilen. Die Sichtprüfung `Build/meshy_grox/phone_grox_curse.png`
zeigt GROXS und die gelbe Fluchblase „Бляха-муха!“ mit Fliegen-Symbol.
1.1.65 wurde am 24. Dezember 2026 um 16:03:56 CET
(`publishedAt=2026-12-24T15:03:56Z`) als öffentliches Release `latest` mit neun
Assets veröffentlicht; Tag `v1.1.65` zeigt auf Commit
`28f3412590fdf719586d1a602274d2d3752225f9`. Der Publish-Lauf
(`Build/release_all_1.1.65_publish.log`) endete mit `RELEASE_ALL_OK  v1.1.65
verified and public (9 assets)`, `--verify-only`
(`Build/release_all_1.1.65_verify.log`) mit `RELEASE_ALL_OK  verified published
release v1.1.65`. [GitHub-Release 1.1.65](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65).

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.65-Windows-x64.zip` | 427.225.764 | `1E1BA333C120CE779B60C4453081302C32979D44EF4953CFB8A92148735ED6B8` |
| `WiesbadenSurvivors2-1.1.65-Android-arm64.apk` | 232.587.499 | `C1FB9AE7EEB7436BF6009CA5B9A0B2709D28CE395BB54DE69CF1D8F2BA204E31` |
| `WiesbadenSurvivors2-1.1.65-debug-symbols.zip` | 76.597.403 | `16F494A585AAC7C0E1A9CB086FA4C5B74C6370526375AE989959FF6F5F69ADC2` |
| `WiesbadenSurvivors2-1.1.65-engine-extras.zip` | 21.828.121 | `C5BCA39F845B133E758EFDF8253E6631E785619944041AA0452BA1C7BD395C45` |
| `WiesbadenSurvivors2-1.1.64-to-1.1.65-Windows-x64-delta.zip` | 422.753.225 | `2F8192972A04050BC135BAF9A1FDA19099A57A390A77F34FD565CB2B3F442E3C` |

Die 1.1.65-APK hat Versionscode 82, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit dem
gepinnten Zertifikat. Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist
bytegleich mit der versionierten APK. Details stehen in
[Docs/Release-1.1.65.md](Docs/Release-1.1.65.md) und
[Docs/Release/v1.1.65/NOTIZEN.md](Docs/Release/v1.1.65/NOTIZEN.md).

### Release 1.1.64 (Windows und Android, veröffentlicht)

1.1.64 bündelt den Weihnachtsdurchgang und den GROXS-Umbau. T.Boehmer heißt
jetzt **GROXS**, trägt ein gelbes T-Shirt mit großem RAM-Aufdruck und eine
dicke schwarze Brille und flucht bei seiner Fähigkeit **Russische Fluchtirade**
auf Russisch („Бляха-муха!“, „Твою мать!“, „Чёрт побери!“, „Да ёлки-палки!“)
als Text-Sprechblase; die Mechanik (5 s +60 % Angriffstempo und +25 % Tempo
für das Team) bleibt unverändert. Dazu kommen der Winter-Titlescreen, die feste
2,5D-Isometrie in allen Arenen und Modi, weich auf 20 cm absinkende Okkluder,
intelligente Wellen mit Rollen ab Welle 4 und Schwarmverhalten sowie eigene
Waffen- und Fusionseffekte. Balance und übrige Spielinhalte entsprechen 1.1.63.
Der lokale Lauf
`python Tools/release_all.py --version 1.1.64 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.64 --sim-work D:/WS2-Update-Sim-1.1.64
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket mit 24
Dateien, Android-APK (230.021.319 Bytes, Budget 285.000.000 Bytes), Delta
1.1.63 → 1.1.64 (8 geändert, 0 entfernt, 415.478.766 Bytes) und
Update-Simulation sind bestanden. Automation `WS2.` 224/224 Success, Python 443
Tests OK (2 Umgebungs-Skips); der ARM64-Gerätecheck auf dem Poco F7 Pro endete
mit `ANDROID_ARM64_ACCEPTANCE_OK` (Version 1.1.64/81, Belege
`Build/android_1.1.64_device/`). Der 20-Wellen-Kampagnenlauf auf dem Telefon
als GROXS im Kurpark endete mit Sieg in Welle 20 (894 Kills, 4210 Schüsse,
7760 Treffer) und 77 `ARENA SIGHTLINE`-Zeilen. Der Publish-Lauf
(`Build/release_all_1.1.64_publish.log`) veröffentlichte 1.1.64 über den
Draft-first-Pfad am 24. Dezember 2026 um 14:37:41 CET
(`publishedAt=2026-12-24T13:37:41Z`) als öffentliches Release `latest` mit neun Assets
veröffentlicht; Tag `v1.1.64` zeigt auf Commit `8e8e091bab994a15d48cc42056b3eda638517efa`. Der Publish-Lauf
(`Build/release_all_1.1.64_publish.log`) endete mit `RELEASE_ALL_OK  v1.1.64
verified and public (9 assets)`, `--verify-only`
(`Build/release_all_1.1.64_verify.log`) mit `RELEASE_ALL_OK  verified published
release v1.1.64`. [GitHub-Release 1.1.64](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.64).

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.64-Windows-x64.zip` | 419.951.300 | `2E4EF04247962E5CC1FCC51A6EDD6FEFE442228BD6C19AFAD86169EC001FC92E` |
| `WiesbadenSurvivors2-1.1.64-Android-arm64.apk` | 230.021.319 | `9E85CAD412360F65006D2470C9F73363F682B268B6B6A0945081049E68D8CD19` |
| `WiesbadenSurvivors2-1.1.64-debug-symbols.zip` | 77.194.813 | `7099D0908996C52B4B5909727E6B3EB94D04F2F30F435AE827A4358A40DC164F` |
| `WiesbadenSurvivors2-1.1.64-engine-extras.zip` | 21.828.121 | `AB231A63EAF5A55EA7CA9809634B61ACB293266F9957E7F1B96ED40168F7162D` |
| `WiesbadenSurvivors2-1.1.63-to-1.1.64-Windows-x64-delta.zip` | 415.478.766 | `45B63C01F7EB1AF3C3762657E6B49E0AFEAF0C0AF1D00921802A934661260F5E` |

Die 1.1.64-APK hat Versionscode 81, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit dem gepinnten
Zertifikat. Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist bytegleich
mit der versionierten APK. Details stehen in
[Docs/Release-1.1.64.md](Docs/Release-1.1.64.md) und
[Docs/Release/v1.1.64/NOTIZEN.md](Docs/Release/v1.1.64/NOTIZEN.md).

### Release 1.1.63 (Windows und Android, veröffentlicht)

1.1.63 ist ein Übersichts-, Leistungs- und Größen-Release. Neu sind drei
HUD-Profile (VOLL, KOMPAKT, MINIMAL; Option „HUD-Profil“ in den Optionen),
Rollenmarker auf dem Boden für Schütze, Spucker, Mörser, Heiler und
Beschwörer sowie eine kurze Eingabepufferung (0,15 s) für Fähigkeiten. HUD
und Gegnerdarstellung schreiben Instanzdaten inkrementell statt pro Frame neu;
Proof-Code wird nur noch in Entwicklungs-Builds kompiliert. Die
Android-Texturgruppen sind auf 1024 Pixel begrenzt, wodurch die APK auf
229.561.327 Bytes sinkt (Boden am Telefon etwas weicher). Balance, Klang und
Spielinhalte bleiben gegenüber 1.1.62 unverändert. Der lokale Lauf
`python Tools/release_all.py --version 1.1.63 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.63 --sim-work D:/WS2-Update-Sim-1.1.63
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket,
Android-APK, Delta 1.1.62 → 1.1.63 und Update-Simulation sind bestanden.
Automation `WS2.` 213/213 Success, Python 435 Tests OK (2 Umgebungs-Skips);
der ARM64-Gerätecheck auf dem Poco F7 Pro endete mit
`ANDROID_ARM64_ACCEPTANCE_OK`. 1.1.63 wurde am 24. Dezember 2026 um 06:15:20
CET (`publishedAt=2026-12-24T05:15:20Z`) als öffentliches Release `latest`
mit neun Assets veröffentlicht; Tag `v1.1.63` zeigt auf Commit
`cd36a3352a39243bb0ffb2f07ec8bc0969b8ddd3`. Der Publish-Lauf
(`Build/release_all_1.1.63_publish.log`) endete mit `RELEASE_ALL_OK  v1.1.63
verified and public (9 assets)`, `--verify-only` mit `RELEASE_ALL_OK  verified
published release v1.1.63` (`Build/release_all_1.1.63_verify.log`).
[GitHub-Release 1.1.63](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.63).

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.63-Windows-x64.zip` | 419.507.208 | `0A4213B273838E039CE2685E5DF75BCD755C3EA784778ADE657715812A24EF86` |
| `WiesbadenSurvivors2-1.1.63-Android-arm64.apk` | 229.561.327 | `BFFB7DD3BE881C1DDC18671DB8523CDB0A6B348B5ACB97BB878EC8C36312EED7` |
| `WiesbadenSurvivors2-1.1.63-debug-symbols.zip` | 76.959.323 | `331AF37C10385AAEF50CA47AA451DC18579DB845C0E98F16DF76603C1AA7F7D5` |
| `WiesbadenSurvivors2-1.1.63-engine-extras.zip` | 21.828.121 | `63B339A29F34CDE76F16060809FD69D9392507CAE1076502765EDD8E85DB02D4` |
| `WiesbadenSurvivors2-1.1.62-to-1.1.63-Windows-x64-delta.zip` | 100.486.662 | `E32AE8EFCBE9B49CB551716547F742E215873AF7AB797F35F6F2760C26800115` |

Die 1.1.63-APK hat Versionscode 80, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit dem
gepinnten Zertifikat. Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist
bytegleich mit der versionierten APK. Details stehen in
[Docs/Release-1.1.63.md](Docs/Release-1.1.63.md) und
[Docs/Release/v1.1.63/NOTIZEN.md](Docs/Release/v1.1.63/NOTIZEN.md).

### Release 1.1.62 (Windows und Android, veröffentlicht)

1.1.62 ist ein Übersichts-, HUD- und Test-Feinschliff. Der Kontakt-Schatten
unter regulären Gegnern ist standardmäßig an (`EnemyShadowMode()` startet bei
1, `-ws2enemyshadow=0` schaltet ihn ab, `2` zeichnet ihn breiter) und wird in
`BeginPlay` vor dem ersten Frame registriert, damit der erste Gegner keinen
Ruckler erzeugt. Die HUD-Zeilen für Waffe und Synergiehinweis vergleichen
Referenzen statt in jedem Frame zu kopieren. Zwei Test-Erwartungen aus 1.1.60
(Nahkampf-Werte und Giftblick-Shopkarte) und der Versionscheck in
`Tools/test_release_147_ux.py` sind an der Ursache nachgezogen. Balance, Klang
und Spielinhalte sind gegenüber 1.1.61 unverändert. Der lokale Lauf
`python Tools/release_all.py --version 1.1.62 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.62 --sim-work D:/WS2-Update-Sim-1.1.62
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket,
Android-APK, Delta 1.1.61 → 1.1.62 und Update-Simulation sind bestanden.
Automation `WS2.` 208/208 Success, Python 434 Tests OK (2 skipped).

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.62-Windows-x64.zip` | 419.733.917 | `86D95ED0497ABFDD3E6C2955271E4DF43C80C6824FA44E834524C9D216CC9EC1` |
| `WiesbadenSurvivors2-1.1.62-Android-arm64.apk` | 262.246.415 | `7E73EC4C405DDABE54EADA92DE092BF93A12314A1FA112676A26963FC259D256` |
| `WiesbadenSurvivors2-1.1.62-debug-symbols.zip` | 76.882.493 | `7DCD7161CF1E26AA6E551D7DDA21090AB8F2EC9CBE88CD4EAD44C42B0F646D50` |
| `WiesbadenSurvivors2-1.1.62-engine-extras.zip` | 21.828.121 | `B298632E69BF5F1E78F97D0780994438CCAB8C8AC4550C7B5CCAC6BD0E29CBD5` |
| `WiesbadenSurvivors2-1.1.61-to-1.1.62-Windows-x64-delta.zip` | 100.713.370 | `CEAA8DDB336A4C5490420D5130C347A79BB3996CDE6E00E27C1199C998DB5C4F` |

Die 1.1.62-APK hat Versionscode 79, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit dem
gepinnten Zertifikat. Der QR-Alias `WiesbadenSurvivors2-Android-arm64.apk` ist
bytegleich mit der versionierten APK. Details stehen in
[Docs/Release/v1.1.62/NOTIZEN.md](Docs/Release/v1.1.62/NOTIZEN.md).

### Release 1.1.58 (Windows und Android, veröffentlicht)

1.1.58 behebt die HUD-Regression aus 1.1.57: Die Gegner-/Statistik-Karte
verschwand auf dem Telefon nach dem ersten Shop dauerhaft. Die
Sichtbarkeitsregel sitzt jetzt auf einer äußeren `SBox` um die `SScaleBox`
von `StatCardWidget`; die Karte bleibt nach dem Shop sichtbar. Dazu kommt der
dokumentierte Langzeitlauf auf dem Poco F7 Pro über drei gespielte Runden
(20 Wellen Sieg, 7 Wellen, 11 Wellen; Boss-Wellen 5/10/15/20; 38 Wellen
gesamt) mit 0 Abstürzen, 0 App-/Engine-Treffern im Logcat, 59,36/59,50/59,59 fps
im Mittel, Thermal-Status 0 und maximal 36,0 °C Akkutemperatur. Balance und
Spielinhalte sind gegenüber 1.1.57 unverändert. Der lokale Lauf
`python Tools/release_all.py --version 1.1.58 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.58 --sim-work C:/WS2-Update-Sim-1.1.58
--zen-cache C:/WS2-Android-Zen --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket,
Android-APK, Delta 1.1.57 → 1.1.58 und Update-Simulation sind bestanden. Alle
Größen und SHA-256-Werte stehen in [Docs/Release-1.1.58.md](Docs/Release-1.1.58.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.58-Windows-x64.zip` | 419.733.578 | `9F6E9073FB21CAB9383CBAFBA18D01B0160BF47B7A29D3A907DA54359326DACE` |
| `WiesbadenSurvivors2-1.1.58-Android-arm64.apk` | 262.250.447 | `DBC1C59FF210C6E4F6C4933EA8401C3772327363B61BB0A77028BDD320736B80` |
| `WiesbadenSurvivors2-1.1.58-debug-symbols.zip` | 76.984.332 | `C920E5AF0500A2926B82EA21D6B4919712BE98CA80A19FB61A62F7EBA7A8265D` |
| `WiesbadenSurvivors2-1.1.58-engine-extras.zip` | 21.828.121 | `8E9DFFDF7EA81E1B0B67E62E2A4C7D902F4C0DA606B992F5EB27B6FA4F3B923D` |
| `WiesbadenSurvivors2-1.1.57-to-1.1.58-Windows-x64-delta.zip` | 100.713.028 | `96CE773487E7E0F6876191D0677A689E1007EDF8172CDD65ADF0E0E8C0CF7C1A` |

Die 1.1.58-APK wurde auf dem Poco F7 Pro über 1.1.57 installiert (Fortschritt
erhalten) und die HUD-Karte nach Shop, Pause/Resume sowie die Touch-Bedienung
dort geprüft. Die Veröffentlichung über `Tools/release_all.py` folgt nach
Commit und Tag `v1.1.58`.

### Release 1.1.57 (Windows und Android, veröffentlicht)

1.1.57 ist ein Layout-, Performance- und Stabilitäts-Release für Touch-Geräte:
Die HUD-Anzeigen stehen auf dem Telefon rechtsbündig unter der
Gegner-/Statistik-Karte, die Aktionsbuttons (Y/L/X/B/R/A) sitzen tiefer
(`BottomEdgeInset=8`). Die automatische Qualitätsregelung erkennt einzelne
Hitches und stellt auf Android `r.ScreenPercentage` in den Stufen 55/70/85/100 %
ein, mit FXAA als Android-Standard; HUD-Zustand und Gegnerstatus werden
günstiger aufgebaut. Die Boss-Silhouette nutzt nur noch Bounds-Ecken statt
`GetRenderData()`. Balance und Spielinhalte sind gegenüber 1.1.56 unverändert.
Der lokale Lauf `python Tools/release_all.py --version 1.1.57 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.57 --sim-work
C:/WS2-Update-Sim-1.1.57 --zen-cache C:/WS2-Android-Zen --stop-after-sim`
endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun,
Windows-Paket, Android-APK, Delta 1.1.56 → 1.1.57 und Update-Simulation sind
bestanden. Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.57.md](Docs/Release-1.1.57.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.57-Windows-x64.zip` | 419.728.417 | `4CB9E2BD390773A3F32B24F50F33E500DDA98AF82C82DC53B4F21D5680D0A96A` |
| `WiesbadenSurvivors2-1.1.57-Android-arm64.apk` | 262.250.919 | `5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051` |
| `WiesbadenSurvivors2-1.1.57-debug-symbols.zip` | 77.079.576 | `93F245DF762AF88AA41D6FA0DDEC15CD89D83C60567570F8151B4FF46C710338` |
| `WiesbadenSurvivors2-1.1.57-engine-extras.zip` | 21.828.121 | `58A4D147CAFF0592CA358249C1EDA4BBD1174330AB7F316A7377F510F6952BF0` |
| `WiesbadenSurvivors2-1.1.56-to-1.1.57-Windows-x64-delta.zip` | 100.707.867 | `7A4C40D12A7D409FF383AE76750F2437FAA066646BF8FDD39B9B333A27719595` |

Das Geräte-Update auf dem Poco F7 Pro lief über `adb install -r` über 1.1.56
(Fortschritt erhalten); Bosskampf und HUD-Layout sind dort geprüft. 1.1.57
wurde am 23. Dezember 2026 um 12:38:39 CET als öffentliches `latest` mit neun
Assets veröffentlicht; Tag `v1.1.57` zeigt auf Release-Commit `572c9fc`.

### Release 1.1.56 (Windows und Android, veröffentlicht)

1.1.56 ist ein Layout-Release für Touch-Geräte: Wellenkarte, Vorschau, Kopfgeld,
Elite-/Boss-Leiste, Warnungen und Callouts stehen rechtsbündig oben rechts
direkt links neben der Gegner-/Statistik-Karte. Die Aktionsbuttons
(Y/L/X/B/R/A) und der Menü-Knopf sitzen unten rechts, mit Platz für die
Beschriftungen; das Steuerkreuz bleibt links über dem virtuellen Stick. Der
Mittelbereich bleibt frei. Desktop-HUD, Balance und Spielinhalte sind
gegenüber 1.1.55 unverändert. Der lokale Lauf `python Tools/release_all.py
--version 1.1.56 --ue-root D:/Epic-Unreal/UE_5.9 --android-out
C:/WS2-Android-1.1.56 --sim-work C:/WS2-Update-Sim-1.1.56 --zen-cache
C:/WS2-Android-Zen --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket,
Android-APK, Delta 1.1.55 → 1.1.56 und Update-Simulation sind bestanden.
Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.56.md](Docs/Release-1.1.56.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.56-Windows-x64.zip` | 419.729.605 | `DF699CD0CD8F4AF75C1EC708FB5C134EC639094EC90F2FC96A16C4B3B0F01A49` |
| `WiesbadenSurvivors2-1.1.56-Windows-x64.sha256` | 109 | `78D02C262AF3D56C8458A108143CFF42FDF167E5E0FB189C49DF8CB7FC39283F` |
| `WiesbadenSurvivors2-1.1.56-Android-arm64.apk` | 262.244.835 | `2C72F467F313DED0CE063DFDFADA0134F97DB9D3991346AE22416F85B672B27A` |
| `WiesbadenSurvivors2-1.1.56-Android-arm64.sha256` | 111 | `1BDCFBDDA612C4E684872B8701D097E3DE3F062ADD21747C3662C3326D245914` |
| `WiesbadenSurvivors2-1.1.56-debug-symbols.zip` | 76.860.295 | `370714865838C2E202766760D8681F1B40505C82A810870B4D4FE2D30CF6FC4B` |
| `WiesbadenSurvivors2-1.1.56-engine-extras.zip` | 21.828.121 | `B3659B18EB70DD9716FCAAD751538342F8426E8DB295CBB744A8541A7DD40003` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 262.244.835 | `2C72F467F313DED0CE063DFDFADA0134F97DB9D3991346AE22416F85B672B27A` |
| `WiesbadenSurvivors2-1.1.55-to-1.1.56-Windows-x64-delta.zip` | 100.709.056 | `3EAA5722D2E5994D378096B6A679437C385CE2C7EDE3FD65965C0C1C57DBF415` |
| `SHA256SUMS.txt` | 220 | `21863A59DB4A0D5849E7CB6349E9616F0427D69D209D531C955EBF82A0B46DB6` |

Die Android-APK für 1.1.56 hat Versionscode 73, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.55 (Windows und Android, veröffentlicht)

1.1.55 ist das Ausbau-Release für Spielgefühl und Mobiltauglichkeit: Die sechs
Punkte der Ausbaurangfolge sind umgesetzt – Gefahrensprache, Boss-Signaturen,
Fusion und Waffenstufen, Koop-Signale, Arena-Atmosphäre und Rundenfortschritt –,
dazu kommt das Flow-Spielgefühl für Gameplay, Grafik und Spielspaß. Die vier
Layout-Fehler am Telefon sind behoben, und 31 Texturen auf 1024 Pixel sowie
Musik in BINKA 40 senken die Android-APK von 323.310.655 auf
262.243.935 Bytes. Die Balance bleibt gegenüber 1.1.54 unverändert. Der
lokale Lauf `python Tools/release_all.py --version 1.1.55 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.55 --sim-work
D:/WS2-Update-Sim-1.1.55 --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim`
endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun,
Windows-Paket, Android-APK, Delta 1.1.54 → 1.1.55 und Update-Simulation sind
bestanden. Das Release
[v1.1.55](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.55)
ist seit dem 23. Dezember 2026, 01:17:07 MEZ
(`published_at=2026-12-23T00:17:07Z`), als öffentliches `latest` mit neun
Assets veröffentlicht; Tag `v1.1.55` zeigt auf Commit `3a2db3a`. Da der Runner
`WS2-HP-UE59` offline ist, lief die Veröffentlichung lokal über denselben
Draft-first-Pfad von `release_all.py` mit vollständiger Prüfung vor `--latest`.
Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.55.md](Docs/Release-1.1.55.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.55-Windows-x64.zip` | 419.722.978 | `F2AF5437E7646ED0B36A9393EB0B0E09A8F1C4A3EFEFB195A6E24DCACF0629B5` |
| `WiesbadenSurvivors2-1.1.55-Windows-x64.sha256` | 109 | `51913BBE30339E04D1ADECE9A135D5B79839DD48E35E7344F6AFC2C93282F82F` |
| `WiesbadenSurvivors2-1.1.55-Android-arm64.apk` | 262.243.935 | `A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F` |
| `WiesbadenSurvivors2-1.1.55-Android-arm64.sha256` | 111 | `23F61474D2C6BBD2AF78361A1F06AB0459FF32FE82162FE8ABE797CB8D87EA05` |
| `WiesbadenSurvivors2-1.1.55-debug-symbols.zip` | 78.185.373 | `BD1E2A0FE5F1E24CA7A7DF2A892806EB71A25047EEDED470836DCDF619674258` |
| `WiesbadenSurvivors2-1.1.55-engine-extras.zip` | 21.828.121 | `DA961632F1208A5B2EC58A985229517652F118CB8A41540FD9B2D0D81FAFE6BB` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 262.243.935 | `A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F` |
| `WiesbadenSurvivors2-1.1.54-to-1.1.55-Windows-x64-delta.zip` | 416.736.813 | `EFCF08AFC84EE0F72D810C5C5D99D0466D723F8F9723C804C420F966D479614D` |
| `SHA256SUMS.txt` | 220 | `37ED0111797F7726E9DCC5F7CF0BD9B132B8CFD86F4E9F05CF89F1BAF53EC83B` |

Die Android-APK für 1.1.55 hat Versionscode 72, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.54 (Windows und Android, veröffentlicht)

1.1.54 behebt den Update-Download und die mobile Vorschaukarte: Vor dem Start
prüft das Spiel den freien Speicherplatz (Paketbytes plus 16 MiB Reserve,
vorhandene `.part`-Dateien werden angerechnet) und nennt bei zu wenig Platz
benötigte und verfügbare Größe; alte `.part`-Dateien anderer Pakete werden
entfernt. Die Vorschaukarte ist auf Touch-Geräten 540 statt 520 Design-Pixel
breit, sodass die längste Ereignis-Detailzeile und beide Auftrags-Knöpfe
vollständig hineinpassen. Der Boss-Balance-Nachweis läuft reproduzierbar über
`Tools/run_boss_balance_proofs.py`; die Balance bleibt unverändert. Der lokale
Lauf `python Tools/release_all.py --version 1.1.54 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.54 --sim-work
D:/WS2-Update-Sim-1.1.54 --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim`
endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun,
Windows-Paket, Android-APK, Delta 1.1.53 → 1.1.54 und Update-Simulation sind
bestanden. Das Release
[v1.1.54](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.54)
ist seit 20. Dezember 2026, 14:58:45 MEZ (`published_at=2026-12-20T13:58:45Z`),
öffentliches `latest` mit neun Assets; Tag `v1.1.54` zeigt auf Commit `9bd26ad`.
Da der Runner `WS2-HP-UE59` offline ist, wurde es lokal über denselben
Draft-first-Pfad von `release_all.py` mit vollständiger Prüfung vor `--latest`
veröffentlicht. Alle
Größen und SHA-256-Werte stehen in [Docs/Release-1.1.54.md](Docs/Release-1.1.54.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.54-Windows-x64.zip` | 479.472.217 | `1110AC6A146DEE0928E9842E011AC06486D1346954B0BF5A5218129B38E4B209` |
| `WiesbadenSurvivors2-1.1.54-Android-arm64.apk` | 323.310.655 | `C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247` |
| `WiesbadenSurvivors2-1.1.54-debug-symbols.zip` | 76.193.529 | `8CEF28B136ACC27ECF212B5EAD611ABF62F33DDEB8B9963316A99E50978BCA4E` |
| `WiesbadenSurvivors2-1.1.54-engine-extras.zip` | 21.828.121 | `BFF5C0129C4D27B3642C0BE5807721FCF0910C04A7E4F96A353CA67ABCA72CA4` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.310.655 | `C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247` |
| `WiesbadenSurvivors2-1.1.53-to-1.1.54-Windows-x64-delta.zip` | 100.551.287 | `07A360F1AC198FF41B6C1BC353FECACF4C83E1926475469ACA94B6E37A1FB40C` |
| `SHA256SUMS.txt` | 220 | `0694B6A413B2A233A235997B4C849F1849751AD00442D4DBEDC7082368BE900A` |

Die Android-APK für 1.1.54 hat Versionscode 71, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.53 (Windows und Android, veröffentlicht)

1.1.53 schließt die Punkte aus dem Audit von 1.1.52: Der Blink-Skip-Pfad (kein
sicherer Landepunkt: Position unverändert, 1,5 s Retry, `skipped=no_safe_landing`
im Trace) ist durch eine Automation-Assertion abgedeckt, das 0,22-s-Trefferfenster
des Boss-Salvenschutzes läuft auf einer eigenen Projektuhr (`BossVolleyClock`, nur
in `UpdateEnemyProjectiles` fortgeschrieben) und wird durch einen Test mit
fortschreitender Zeit belegt; Kontrollschuss (zwei gewöhnliche Schüsse im selben
Frame treffen beide) und Koop-Reihenfolge (geschützter Spieler verbraucht den
Schuss nicht vor Prüfung eines ungeschützten Partners) sind geprüft. Die Balance
bleibt gegenüber 1.1.52 unverändert; die deterministischen 20-Wellen-Proofs
gewinnen erneut 2/2 (Bollwerk/ranged Seed 81201: 3979 Kills, Level 24, 399,12 HP,
1082,683 s; Petra/melee Seed 2026: 3438 Kills, Level 21, 277,38 HP, 1079,000 s).
Der lokale Lauf `python Tools/release_all.py --version 1.1.53 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.53 --sim-work
D:/WS2-Update-Sim-1.1.53 --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim`
endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK` (Delta und Update-Simulation im
Nachlauf mit `--skip-build --skip-package --stop-after-sim`); Shipping, Editor,
BuildCookRun, Windows-Paket und Android-APK sind bestanden.
Das Release
[v1.1.53](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.53)
ist seit 20. Dezember 2026, 08:54:02 MEZ, öffentliches `latest` mit neun Assets;
da der Runner `WS2-HP-UE59` offline ist, wurde es lokal über denselben
Draft-first-Pfad von `release_all.py` mit vollständiger Prüfung vor `--latest`
veröffentlicht. Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.53.md](Docs/Release-1.1.53.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.53-Windows-x64.zip` | 479.461.760 | `5DA4DCBBB1B127810D10CB5D77BA6899380496AE39F3AC385D39E3EE05113EFB` |
| `WiesbadenSurvivors2-1.1.53-Android-arm64.apk` | 323.302.007 | `B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B` |
| `WiesbadenSurvivors2-1.1.53-debug-symbols.zip` | 76.152.106 | `D4F9CC85D1D9C30C14F6156276C309821FC777574E1BC1A31D62B9438E745EC4` |
| `WiesbadenSurvivors2-1.1.53-engine-extras.zip` | 21.828.121 | `D4E1A378C24D2C8B04C2E5305696DA8F981BC3221DC7B2B3AD72244425543553` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.302.007 | `B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B` |
| `WiesbadenSurvivors2-1.1.52-to-1.1.53-Windows-x64-delta.zip` | 100.540.835 | `5EA9F1E6F123183A80733E30D62CCBF72E92C938991369318FB085B24DB21AB4` |
| `SHA256SUMS.txt` | 220 | `0F4A3DC9316DABFE8B2403F391A7D337CF2114AD299AE371BFE59A591CCAC50A` |

Die Android-APK für 1.1.53 hat Versionscode 70, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.52 (Windows und Android, veröffentlicht)

1.1.52 behebt die Boss-Balance-Lücke in Welle 5: Der Bergbahn-Koloss startet
Phase 1 mit `rally` statt `bulwark`, `blink` landet nicht mehr geclampt auf dem
Spieler (bis zu zwölf Landekandidaten mit Mindestabstand
`max(120, 0,75 × BlinkDistance)` und 1,5 s Aussetzen ohne sicheren Punkt), und
Boss-Salven treffen denselben Spieler nur einmal pro 0,22 s. Die
deterministischen 20-Wellen-Proofs gewinnen wieder 2/2 (Bollwerk/ranged Seed
81201: 3979 Kills, Level 24, 399,12 HP, 1082,683 s; Petra/melee Seed 2026:
3438 Kills, Level 21, 277,38 HP, 1079,000 s). Der lokale Lauf
`python Tools/release_all.py --version 1.1.52 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.52 --sim-work D:/WS2-Update-Sim-1.1.52
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket und
Android-APK sind bestanden. Das Release
[v1.1.52](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.52)
ist seit 20. Dezember 2026, 07:49:54 MEZ, öffentliches `latest` mit neun Assets;
da der Runner `WS2-HP-UE59` offline ist, wurde es lokal über denselben
Draft-first-Pfad von `release_all.py` mit vollständiger Prüfung vor `--latest`
veröffentlicht. Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.52.md](Docs/Release-1.1.52.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.52-Windows-x64.zip` | 479.461.742 | `92F5E9310787BF653221D5CB2AC2E04D8639E9836E57F58F6B756A394F3D736A` |
| `WiesbadenSurvivors2-1.1.52-Android-arm64.apk` | 323.299.851 | `D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA` |
| `WiesbadenSurvivors2-1.1.52-debug-symbols.zip` | 76.164.868 | `E7C0D7C30EFBE23E78E30509853BE662BAC1CD3863AEB8CE9D83B84C2815E925` |
| `WiesbadenSurvivors2-1.1.52-engine-extras.zip` | 21.828.121 | `A317501882F02A948A62DFC351678C0329A535738D8383EA6D20BFAEBFEF27B0` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.299.851 | `D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA` |
| `WiesbadenSurvivors2-1.1.51-to-1.1.52-Windows-x64-delta.zip` | 100.540.813 | `BB9E1376EBFCB967567655DC2CF5CC3AD738D68221AA95ACF6A0AD550FE1FBF0` |
| `SHA256SUMS.txt` | 220 | `01F45D24DEF6B98E20F64D274E446B04ECC76E778A7EE929C7DD07E6FDF16AEE` |

Die Android-APK für 1.1.52 hat Versionscode 69, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.51 (Windows und Android, veröffentlicht)

1.1.51 ist ein Fehlerbehebungs-Release gegenüber 1.1.50 und ändert nichts am
Spiel: Der Windows-Delta-Helfer entpackt sein ZIP ohne `Expand-Archive -Force`
und läuft dadurch auch unter Windows PowerShell 5.1 mit .NET Framework 4.8;
der Release-Upload wiederholt Zeitüberschreitungen sauber und liest für die
Fehlerprüfung nur die Ausgabe des aktuellen Uploads. Der lokale Lauf
`python Tools/release_all.py --version 1.1.51 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.51 --sim-work D:/WS2-Update-Sim-1.1.51
--zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket und
Android-APK sind bestanden. Das Release
[v1.1.51](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.51)
ist seit 20. Dezember 2026, 02:27:40 MEZ, öffentliches `latest` mit neun Assets;
da der Runner `WS2-HP-UE59` offline ist, wurde es lokal über denselben
Draft-first-Pfad von `release_all.py` mit vollständiger Prüfung vor `--latest`
veröffentlicht. Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.51.md](Docs/Release-1.1.51.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.51-Windows-x64.zip` | 479.460.287 | `A3FE1A04E1C2ABDC8D3771B866D5606C3C5D759C92FF723C53CED75BAA34A5B7` |
| `WiesbadenSurvivors2-1.1.51-Android-arm64.apk` | 323.294.959 | `ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943` |
| `WiesbadenSurvivors2-1.1.51-debug-symbols.zip` | 76.169.556 | `00906F5FCE38F6B5A143E41FE2B001B27838F96FB9478154095C989F4186C868` |
| `WiesbadenSurvivors2-1.1.51-engine-extras.zip` | 21.828.121 | `157CB050978C4DAF004FD7C50E9286331B0A68A1B7294BD95FFE03D82B795FE5` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.294.959 | `ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943` |
| `WiesbadenSurvivors2-1.1.50-to-1.1.51-Windows-x64-delta.zip` | 100.539.360 | `2EB8DF71504C1B3FCC32912EE985B98BCC3602DDBC73C94003292120586FF3B3` |
| `SHA256SUMS.txt` | 220 | `3A73EF7FCE6C0B7FFA87665DCADBAC635E4488B6F2BF85E57DC3249247966D6E` |

Die Android-APK für 1.1.51 hat Versionscode 68, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.50 (Windows und Android, veröffentlicht)

1.1.50 bringt Bresche, Splitter, Druckanzeige, Klang und Haptik, die
überarbeitete Charakter- und Waffenbewegung, die belastbare Build-Leiste und
den manuellen Android-Update-Download. Der lokale Lauf
`python Tools/release_all.py --version 1.1.50 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.50 --sim-work C:/WS2-Update-Sim-1.1.50
--zen-cache C:/WS2-Android-Zen-1.1.50 --stop-after-sim` endete mit Exit 0 und
`RELEASE_ALL_LOCAL_OK`; Shipping, Editor, BuildCookRun, Windows-Paket und
Android-APK sind bestanden, 177/177 Automationstests sind grün. Das Release
[v1.1.50](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.50)
ist seit 20. Dezember 2026, 01:42:10 MEZ, öffentliches `latest` mit neun Assets;
da der Runner `WS2-HP-UE59` offline ist, wurde es lokal über denselben
Draft-first-Pfad von `release_all.py` mit vollständiger Prüfung vor `--latest`
veröffentlicht. Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.50.md](Docs/Release-1.1.50.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.50-Windows-x64.zip` | 479.456.314 | `D7D886C6B426E83D1FB25A00C2BEF53C0B8D05EA917BBDCE4DEB6AEF2DC721E4` |
| `WiesbadenSurvivors2-1.1.50-Android-arm64.apk` | 323.295.823 | `FC98574AD99D9C32282D71D33E17359069A8FF7E2BDE739A117D40AEE01D1064` |
| `WiesbadenSurvivors2-1.1.50-debug-symbols.zip` | 76.307.125 | `26C31261A9FA206BAD64CAC1F4BB9645B712EACA450C349258E87F3D04274094` |
| `WiesbadenSurvivors2-1.1.50-engine-extras.zip` | 21.828.121 | `CE8B085E93BDB45CC50705C7AC6D47BDDB40EEE472F50F495889FFB3744941E6` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.295.823 | `FC98574AD99D9C32282D71D33E17359069A8FF7E2BDE739A117D40AEE01D1064` |
| `WiesbadenSurvivors2-1.1.49-to-1.1.50-Windows-x64-delta.zip` | 102.021.595 | `56EFA61F5C5C9447041F7C00AEB7E7F7B6E5C45E027D8E567C77AC6FFAFB5807` |
| `SHA256SUMS.txt` | 220 | `526C6BE572DAB79E4B6E0F3B6837586C2105E95B238382944B6E16D303666891` |

Die Android-APK für 1.1.50 hat Versionscode 67, Paket
`de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36, ABI arm64-v8a und eine
gültige APK-v2-Signatur mit dem gepinnten Zertifikat `34ee8756…a1c9`.

### Release 1.1.49 (Windows und Android, veröffentlicht)

Das GitHub-Release
[v1.1.49](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.49)
ist seit 19. Dezember 2026, 16:46:45 MEZ (`published_at=2026-12-19T15:46:45Z`),
öffentlich und `latest`. Tag `v1.1.49` zeigt auf Commit
`5005486397d40d1050ffb9ed246165be03a6d13f`; der
[GitHub-Tag-Lauf 50500364269](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50500364269)
hat 1.1.49 auf dem Runner `WS2-HP-UE59` gebaut, in einem Draft geprüft und mit
neun Assets veröffentlicht. Alle Assets sind `state=uploaded`. Der
Veröffentlichungsschritt endete `success`; der Lauf selbst wurde als `failure`
abgeschlossen, weil Runner `WS2-HP-UE59` während des nachgelagerten, nicht
blockierenden Artifact-Uploads offline ging. Das Release blieb davon unberührt.
Größen, SHA-256 und die unabhängige Prüfung stehen in
[Docs/Release-1.1.49.md](Docs/Release-1.1.49.md):

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.49-Windows-x64.zip` | 479.403.927 | `AE1891D06DEB98A7640DE7A01E90D9B021C3316CF5B230E027F74D16139FDECF` |
| `WiesbadenSurvivors2-1.1.49-Windows-x64.sha256` | 109 | `7B2001E18835F9148E6A18F3692F6F2FF5B8C6BDA86FCC62BE5C3B98AFAE55BE` |
| `WiesbadenSurvivors2-1.1.49-Android-arm64.apk` | 323.231.311 | `E55B448055640C5D244743B0098EB85418C5E12983E23D70A07AA6D35F3EAAD8` |
| `WiesbadenSurvivors2-1.1.49-Android-arm64.sha256` | 111 | `13078D2010AC02899E524FD36E4BC970C9562E97A16168123B3434876C10CC35` |
| `WiesbadenSurvivors2-1.1.49-debug-symbols.zip` | 75.675.037 | `CA156AB2AAB1BA2F2B7DF3F8EC8243E21EB4DA31D152300343BA6BCE9A6E60D4` |
| `WiesbadenSurvivors2-1.1.49-engine-extras.zip` | 21.828.121 | `3A06685C2884E4A545C9D745023518E97549DC7F0CE0F8F7DAEBB5C57555F6C4` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.231.311 | `E55B448055640C5D244743B0098EB85418C5E12983E23D70A07AA6D35F3EAAD8` |
| `WiesbadenSurvivors2-1.1.48-to-1.1.49-Windows-x64-delta.zip` | 101.969.205 | `4E8343BB428AC883514D3D6DA1FC80FC6044D32317585E59E700AF077B4E81BA` |
| `SHA256SUMS.txt` | 220 | `52B31A2E2F494AAE439DA61B311B09302ED1E2268391DD46C03D804C487B55FB` |

Die Android-APK hat Versionscode 66, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36, ABI arm64-v8a und eine gültige APK-v2-Signatur mit dem
gepinnten Zertifikat `34ee8756…a1c9`. Der QR-Download-Alias
`releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk` lieferte für
1.1.49 dieselbe APK (HTTP 200, 323.231.311 Bytes). Die `DIST_ARTIFACTS`-Blöcke
in `README.md`, `AGENTS.md` und `Docs/LAN_VALIDATION_RUNBOOK.md` beschreiben
jetzt die lokal gebauten 1.1.50-Pakete.

### Release 1.1.48 (Windows und Android, veröffentlicht)

Die damaligen Windows-Archive entsprachen den veröffentlichten 1.1.48-Paketen.
Gegenüber 1.1.47 ändern sich am Spiel keine Inhalte; hinzugekommen sind der
UE-5.9-Tag-Workflow, die Draft-first-Veröffentlichung mit vollständiger Paket-,
Prüfsummen- und APK-Signaturprüfung sowie der stabile QR-APK-Alias. Änderungen,
Prüfungen und die verbleibenden Punkte stehen in den
[Release-Notizen 1.1.48](Docs/Release/v1.1.48/NOTIZEN.md) und
[Docs/Release-1.1.48.md](Docs/Release-1.1.48.md). Der lokale Lauf am
19. Dezember 2026 endete mit `RELEASE_ALL_LOCAL_OK`; Tag `v1.1.48` zeigt auf
Commit `574cae2`, und der
[GitHub-Tag-Lauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50479498219)
veröffentlichte 1.1.48 mit neun Assets. Die folgenden `Dist`-Werte entsprechen den
veröffentlichten Release-Assets; die vollständige Liste steht in
[Docs/Release-1.1.48.md](Docs/Release-1.1.48.md):

<!-- DIST_ARTIFACTS:BEGIN -->
```text
4E48A255CD021BE27D51EC7E7B7425A5DCF764CC0194B201758BDF646D30353C  427231754  WiesbadenSurvivors2-1.1.66.zip
FB46AC0A0A08C083B1B3E3FFB1E74EC312D557D1593B546D52D3CA9F2EC91F50   76544323  WiesbadenSurvivors2-1.1.66-debug-symbols.zip
91A4B00ED29F56BCBC2752C3F9E0F174E846DA2F46341577DDC68B1A22FDB798   21828121  WiesbadenSurvivors2-1.1.66-engine-extras.zip
F7139BC866FC11368E38F1A64E002592503C6DF286A8AF9BBA2A5082019D2F72        319  WiesbadenSurvivors2-1.1.66.sha256
```
<!-- DIST_ARTIFACTS:END -->

Die Android-ARM64-APK für 1.1.48 liegt als
`WiesbadenSurvivors2-1.1.48-Android-arm64.apk` und
`Dist/Android-1.1.48/WiesbadenSurvivors2-Android-arm64.apk` bereit. Ihre
Prüfsumme ist
`861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`
(323.181.171 Bytes, Versionscode 65, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36). Das Delta
`WiesbadenSurvivors2-1.1.47-to-1.1.48-Windows-x64-delta.zip` hat 474.901.106
Bytes und SHA-256
`181C92AF240D1785C13C5B6FC3892177605CD7B2013DBD35D518047333A86532`.
Ein neuer Geräte- oder Sichtprüfungslauf am Telefon war zu 1.1.47 nicht möglich.
Für 1.1.48 wurde die APK auf dem Poco `f030379a` (Modell `24117RK2CG`, API 37)
per `adb install -r` installiert (`Success`, Exit 0, 14 s); direkt danach war
das Telefon nicht mehr per USB/ADB verbunden. Der geschärfte
`check_android_arm64_device.py` meldet ohne Version/Hash/Start-Nachweis nie
mehr PASS und endete ohne Gerät real mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED`
(Exit 1; 22 Vertragstests grün). Versionsbestätigung, App-Start und die
vollständige Geräte- und Sichtprüfung stehen deshalb noch aus; Belege und
exakte Befehle stehen in
[Docs/evidence/android-device-20261219/INDEX.md](Docs/evidence/android-device-20261219/INDEX.md).
Die Menüs, Kontraste und LAN-Texte sind durch Automation und Python-Gates
abgesichert. Die Geräteprüfung 1.1.46 bleibt unter
[Docs/Android-Geraetepruefung-1.1.46.md](Docs/Android-Geraetepruefung-1.1.46.md)
dokumentiert.

### Eigenständige Mod-Ausgabe 1.0.0-Brandmauer (Windows und Android)

Die eigenständig startbare Fassung ersetzt keine bestehende Veröffentlichung und
nutzt eigene Produkt- und Paketkennungen; Anleitung und Prüfsummen stehen in
[Docs/Release-1.0.0-Brandmauer.md](Docs/Release-1.0.0-Brandmauer.md).
**Windows-Auslieferung ist `-r2`:**
`Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (347.116.028 Bytes, SHA-256
`60f43d001dea74f60ff61f171dbbfb99de49c0cd59c676dc9773c6c44961022d`). Die
Zwischenfassung `-r3` (346.712.103 Bytes, SHA-256 `6F8C…5787`) ist **überholt**:
Sie verkleinerte den 16:9-Titel fälschlich auf 0,83×. Der korrigierte Quellstand
rendert bei 1920×1080 wieder exakt in `-r2`-Größe (Badge 333×60, Beleg
`Mods/Brandmauer/Release/evidence/win16_fix_1to0.png`). `-r2` und die APK wurden
am 8. Dezember textkorrigiert: Die falsche Behauptung einer Logo-Freigabe ist aus
Titel und Über-Dialog entfernt; es liegt keine Freigabe der Rechteinhaber vor,
die Rechte bleiben bei den Parteien. Die alten Hashes `14AD3F40…E717` und
`87DF1EE9…6EC9` sind ersetzt.

Android ARM64: `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk`
(260.810.348 Bytes, SHA-256
`e738700d0518b806bada57b95525f1d71c574a8fc1b526728bdff82193ee7694`), Paket
`de.wiesbadensurvivors.ws2.brandmauer`, Version-Code 16. Die eigene Paketkennung
erlaubt die parallele Installation neben der 0.6.0-Beta1. Die vorige APK
(266.733.334 Bytes, SHA-256 `EDD55A9A…B91B`) ist ersetzt. Der Start ohne
Kommandozeilenargumente öffnet den Titelbildschirm; der Solo-Lauf auf Android lädt
die Arena (Welle 1 mit 67 Gegnern, sechs `BRANDMAUER SKIN`-Zeilen, Beleg
`Mods/Brandmauer/Release/android_solo_proof_r4.log`). Der Titel liegt in einer 1600×900-Leinwand,
die auf den Viewport skaliert; auf 20:9 bleiben Fußstreifen und Chip vollständig
(`Mods/Brandmauer/Release/evidence/android_title_r4.png`). Die Vorschauen
`Mods/Brandmauer/Preview/title.png` (1600×900) und `title_1920.png` (1920×1080)
stammen aus dem Shipping-Paket, ohne Ladehinweis. Touch-Steuerung nutzt die
vorhandenen virtuellen Joysticks und Aktionsknöpfe.
