Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.69 für Windows und Android (25. Dezember 2026).

# Wiesbaden Survivors 2 · Geburtstagsedition

**Aktuelle Downloads 1.1.69:** **[Windows x64 1.1.69 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.69/WiesbadenSurvivors2-1.1.69-Windows-x64.zip)** · **[Android ARM64 1.1.69 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.69/WiesbadenSurvivors2-1.1.69-Android-arm64.apk)** · [Deutsche Release-Notizen 1.1.69](Docs/Release/v1.1.69/NOTIZEN.md)

**Release 1.1.69 (25. Dezember 2026):** Dezente Grafik-Politur für die Arena: leicht nachgeschärfte Filmkurve, Bloom nur für helle Effekte, Höhennebel in der Stimmung jeder Arena und prozedurales Rauschen im Boden. Enthalten sind die 1.1.68-Neuerungen: die Option „Angriffswarnung für normale Gegner“ (Standard: AUS) mit lauteren, klareren Warntönen für Nichtboss-Angriffe und die Shop-Fusionsvorschau mit Gewinnen und fehlenden Partnern. Version 1.1.69, Android-Versionscode 86. Der lokale Release-Lauf bestand mit Shipping, Editor, BuildCookRun, Windows-ZIP (427.568.250 Bytes), Android-APK (232.948.267 Bytes), Delta 1.1.67 → 1.1.69 (102.980.130 Bytes) und Update-Simulation (30 Einträge, kein neuer Download nach Neustart). Die Release-Notizen stehen in [Docs/Release/v1.1.69/NOTIZEN.md](Docs/Release/v1.1.69/NOTIZEN.md).

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia, Sebastian und das Wiesbadener Team verteidigen sieben Schauplätze. Spiele allein, im LAN oder online per Direkt-IP, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet. Der Quellstand baut mit **Unreal Engine 5.9.0**.

## Screenshots

### Entwickler

![Entwickler: sebbos chaotiKKK game studios präsentiert](Docs/screenshots/entwickler.jpg)

### Titlescreen

![Titlescreen 1.1.68 mit Wintermotiv](Docs/screenshots/titlescreen.jpg)

### Charakterauswahl

![Charakterauswahl mit Figur und Arena; Denise McKay ist wählbar](Docs/screenshots/charakterauswahl.jpg)

### Shop

![Shop mit einem einzigen Wellenauftrag „Ohne Treffer“ (kein leerer zweiter Knopf), Waffenangebot und Händler](Docs/screenshots/shop.jpg)

### Bosskampf mit Sebbos Rogue-KI

Die folgende Aufnahme entstand mit dem Proof-Orbit `-ws2sebboorbit`: Die Kamera umkreist den Boss **Sebbos Rogue-KI** in der Neroberg-Arena einmal um 360 Grad. Die zehn Einzelbilder zeigen alle Seiten, damit Umriss, Magenta-Gitter und die rosa Spitzen klar zu erkennen sind. Auf jedem Bild trägt der Held Name und Lebensleiste über dem Kopf. Der Orbit ist nur für Aufnahmen aktiv und im normalen Spiel nie eingeschaltet.

| | | |
| --- | --- | --- |
| ![Sebbo Orbit Aufnahme 01](Docs/screenshots/sebbo_orbit_00.jpg) | ![Sebbo Orbit Aufnahme 02](Docs/screenshots/sebbo_orbit_01.jpg) | ![Sebbo Orbit Aufnahme 03](Docs/screenshots/sebbo_orbit_02.jpg) |
| ![Sebbo Orbit Aufnahme 04](Docs/screenshots/sebbo_orbit_03.jpg) | ![Sebbo Orbit Aufnahme 05](Docs/screenshots/sebbo_orbit_04.jpg) | ![Sebbo Orbit Aufnahme 06](Docs/screenshots/sebbo_orbit_05.jpg) |
| ![Sebbo Orbit Aufnahme 07](Docs/screenshots/sebbo_orbit_06.jpg) | ![Sebbo Orbit Aufnahme 08](Docs/screenshots/sebbo_orbit_07.jpg) | ![Sebbo Orbit Aufnahme 09](Docs/screenshots/sebbo_orbit_08.jpg) |

Weitere Einzelbilder: [Orbit 09](Docs/screenshots/sebbo_orbit_09.jpg). Die Aufnahmen stammen aus den Quellständen 1.1.67 und 1.1.68 (1280×720 für Entwickler, Titel und Charakterauswahl; 1920×1080 für Shop und Bosskampf); für 1.1.69 wurde die Galerie nicht neu aufgenommen. Das Shop-Bild zeigt die Shop-Ansicht vor den Fusionszeilen; Belege für die 1.1.68-Fusionszeilen stehen unter `Docs/evidence/shop-rows-20261225/`, Sichtbelege der 1.1.69-Grafikpolitur unter `Docs/evidence/visual-look-20261225/`.

## Was ist neu in 1.1.69

- **Filmkurve leicht nachgeschärft, Bloom nur für helle Effekte:** Die Engine-Filmkurve (ACES, `ToneCurveAmount 1.0`; ebenso `SceneFringeIntensity 0`) war bereits Standard und bleibt aktiv. Die Arena-Kamera schärft sie leicht nach (`FilmSlope 0.92` statt 0.88, `FilmToe 0.50` statt 0.55, `FilmShoulder 0.30` statt 0.26) und begrenzt den Bloom auf helle Pixel (`BloomIntensity 0.60` statt 0.675, `BloomThreshold 0.10` statt −1, also vorher alle Pixel). HUD, Touch und Text bleiben unverändert. Trace: `CAMERA LOOK tonemap=aces bloom=0.60 threshold=0.10 film=0.92/0.50/0.30`. Gemessene Netto-Wirkung im Kurpark: der Arena-Ausschnitt wird etwas dunkler und minimal weicher (Mittel 125,41 → 123,09; Standardabweichung 37,11 → 35,97 bei `-ws2shot=6`).
- **Höhennebel je Arena-Stimmung:** Jede Arena mit Stimmung bekommt einen `AExponentialHeightFog` in der Nebelfarbe ihrer Stimmung (Dichte `0.10 + 0.20 × HazeDensity`, Höhenabfall `0.12`, Startabstand `1000`, Deckkraft bis `0.35`); der Nebel gehört zur Arena und wird mit ihr entfernt. Proberaum (`schlicht`), altes Layout und dedizierte Server bleiben ohne Nebel. Trace: `ARENA AMBIENCE … fog=1`.
- **Prozedurales Bodenrauschen:** `WS2SurfaceNoise` (zwei Oktaven Value-Rauschen, deterministisch) bricht die Bodenwäsche in weiche organische Flecken auf: Alpha × `[0,80; 1,00]`, Farbton ±4/3/3 Stufen; Mitte und Randverlauf bleiben.
- **Bewusste Grenzen:** Normal-Mapping, Roughness-Karte, AO, Subsurface Scattering, Parallax-Occlusion und weiche Schatten wurden geprüft und nicht eingebaut, weil die Arena unlit ist und die helle, lesbare Farbpalette erhalten bleiben soll. Sichtbelege: [Docs/evidence/visual-look-20261225/INDEX.md](Docs/evidence/visual-look-20261225/INDEX.md).
- **Version:** 1.1.69, Android-Versionscode 86.

### Enthalten aus 1.1.68

- **Angriffswarnung für normale Gegner (Standard: AUS):** In `OPTIONEN` → `LESBARKEIT UND FARBEN` direkt unter „Weniger Blitzen“ (auch im Pausenmenü). Eingeschaltet zeigen telegrafierte Angriffe von Nichtboss-Gegnern wieder klare Bodenmarkierungen samt Warnpfeilen; aus bleibt die aufgeräumte 1.1.67-Ansicht unverändert. Die Option wirkt sofort und nach Neustart, in allen vier Touch-Profilen (right/left/oneR/oneL), allen HUD-Profilen (VOLL/KOMPAKT/MINIMAL) sowie bei 100 % und 135 % Text. Live-Belege mit `-ws2dangerproof` (Option AN) liegen für alle vier Touch-Profile bei Text 135 %/HUD 100 % sowie für right bei Text 100 %/HUD 100 % und Text 100 %/135 % mit HUD 80 % als Log und Screenshot unter `Docs/evidence/mobile-rule-20261225/` (Danger- und Options-Belege in `INDEX.md`). Gespeichert wird sie in `GameUserSettings.ini` unter `[WS2.Interface] EnemyDangerMarkers`.
- **Klarere Angriffsgeräusche:** Die sieben Warntöne normaler Gegner (Melee-Stürmer, -Läufer, Schütze, Spucker, Salve, Mörser, Exploder) sind kräftigere Alarmpuls-Muster mit höherem Pegel und heben sich deutlicher von Waffen- und Trefferklängen ab. Mit eingeschalteter Angriffswarnung spielen sie zusätzlich lauter (Crowd-Pegel 0,62 statt 0,42).
- **Shop-Fusionen auf einen Blick:** Angebote, die mit deiner gehaltenen Waffe fusionieren, tragen „FUSION MIT DEINER WAFFE“ (Basis ohne Partner: „FUSIONSBASIS“; Zutat ohne Basis: „FUSIONSZUTAT“). Darunter steht die Vorschau „Wird <Fusion> · Danach: <Gewinne>“ aus derselben Rezeptlogik wie die echte Fusion; fehlende Partner nennen „Fehlt nur noch: …“ oder „Fehlt: …“. Alles wird aus `Content/Data/fusion_recipes.json` und den gehaltenen Slots abgeleitet; Kauf und Fusion selbst bleiben unverändert. Die Desktop-Fusionsansicht startet ohne Rezeptliste (Button „Rezepte“ öffnet sie), damit die Karten bei 1280×720 über der Lesbarkeitsgrenze bleiben; Preis-, Mangel- und Fusionszeilen skalieren bei großen Texten herunter, statt zu klemmen. Bei 135 % Text mit unveränderter HUD-Skalierung 100 % wächst die Shop-Breite mit und alle Karten bleiben über der Breitenschwelle (≥ 0,65); Karten mit Fusionszeilen erhalten bei 100 % Text einen etwas breiteren Canvas (Faktor 1,12), damit die Schwelle 0,80 hält. Die 135-%-Läufe mit HUD 80 % bleiben unverändert Teil der Matrix.
- **Version:** 1.1.68, Android-Versionscode 85.

## Wertvollste nächste Verbesserungen (nach Nutzen sortiert)

Die Rangfolge mischt eigene Vorschläge, Auftragspunkte und die UE-Grafiktipps; die kurze Begründung nennt den Nutzen.

| Rang | Verbesserung | Begründung | Status |
| --- | --- | --- | --- |
| 1 | Option für Angriffsmarker und lautere Warntöne bei Nichtboss-Gegnern (Standard: AUS) | Wer die aufgeräumte Ansicht behalten will, bekommt sie unverändert; wer mehr Warnung braucht, schaltet sie im laufenden Spiel ein. | umgesetzt (1.1.68) |
| 2 | Shop-Fusionsvorschau mit Markierung und fehlenden Partnern | Die Wahl für oder gegen eine Fusion wird vor dem Kauf vergleichbar; die Karte nennt Ergebnis, Gewinne und fehlende Zutat. | umgesetzt (1.1.68) |
| 3 | Filmkurve leicht nachgeschärft und Bloom nur für helle Effekte (ACES-Filmkurve bleibt) | Helle Strahlen und Lichter laufen weich aus, statt dass alle Pixel blühen; die Fläche bleibt ruhig und lesbar (Messung: minimal weicher, leicht dunkler). | umgesetzt (1.1.69) |
| 4 | Höhennebel in der Stimmung jeder Arena | Gibt fernen Flächen eine sanfte Tönung in der Arena-Farbe (gemessen wenige Graustufen); der Proberaum bleibt klar, Server sparen den Nebel und die Arena räumt ihn beim Ende weg. | umgesetzt (1.1.69) |
| 5 | Prozedurales Rauschen im Boden | Bricht die einfarbige Bodenwäsche in weiche organische Flecken auf; rein deterministisch, ohne neue Texturdateien. | umgesetzt (1.1.69) |
| 6 | Normal-Mapping, Roughness, AO, Subsurface Scattering, Parallax-Occlusion, weiche gerichtete Schatten | In der unlit-Optik ohne dynamisches Licht und Schatten wirkungslos oder verwässernd; die helle, klare Farbpalette bleibt geschützt. | bewusst nicht eingebaut |

**Weitere Ideen für spätere Versionen (noch offen):**

1. **Ergebnisstatistik nach dem Lauf** (Schaden je Waffe, überlebte Wellen, Quelle des Schadens): Spieler erkennen, welcher Build getragen hat, und können gezielter ausrüsten.
2. **Option „Bildschirm-Erschütterung aus“** unter Barrierefreiheit: Empfindliche Spieler können Kamera- und Trefferwackeln abschalten, ohne auf anderes Feedback zu verzichten.

## Spielinhalt

- **Sieben Arenen:** Kurpark, Innenstadt, Schlachthof, Forschungslabor, Rheinufer, Warmer Damm und Neroberg-Arena; jede mit eigener Gegnerauswahl und eigenem Boss.
- **21 Helden** mit eigenen Startwaffen und Fähigkeiten, darunter Leonidas, Sylvia, Sebastian, GROXS, David, Baustellen-Petra und Denise McKay.
- **48 Waffen** in fünf Stufen, Fusionen, 44 Items und 24 Werte; der Shop öffnet zwischen den Wellen.
- **Wellen 1–20** mit Bossen in Welle 5, 10, 15 und 20, Wellenauftrag „Ohne Treffer", intelligenten Wellenrollen (Schwarm, Kessel, Belagerung) und Spawn-Warnungen.
- **Modi:** Einzelspieler (Figur und Arena wählen), Endlosmodus, Täglich mit festem Seed, Mehrspieler online per Relay oder LAN, Brandmauer-Mod.
- **Flow und Zugabe:** Perfektes Ausweichen und Flow füllen die Zugabe-Fähigkeit; Anzeige und Mechanik bleiben, der gelbe Kreis ist entfernt.
- **Barrierefreiheit und Komfort:** HUD-Profile VOLL/KOMPAKT/MINIMAL, Hochkontrast, Textskalierung, Beschriftungen, Audio-/Musiklautstärke, Update-Suche im Titelmenü, Phasenmarken auf der Bossleiste und geführte erste Minuten mit Steuerungs-Hinweis.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk. Für Online-Koop braucht der Host eine erreichbare öffentliche IP und eine Portfreigabe UDP 7777.

Im Titelmenü öffnet **EINZELSPIELER** die Figur- und Arenaauswahl. **MEHRSPIELER · ONLINE / LAN** führt in die Lobby; sobald mindestens zwei Personen verbunden sind, startet der Gastgeber die Partie. **Laden** setzt ein Solospiel ab der letzten Wellenpause fort.

Über **Brandmauer** öffnen Spieler die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Das Spiel prüft Updates automatisch und lädt das passende Windows- oder Android-Paket samt Fortschrittsanzeige herunter.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md).
- Ein vollständiger Release läuft mit `python Tools/release_all.py`: Build, Windows-ZIP, Android-APK mit QR-Alias, Update-Simulation und Upload mit Wiederholung bei Netzfehlern. Alle Assets landen zuerst in einem Draft-Release; erst nach bestandener Prüfung von Vorhandensein, Größe, SHA-256, Prüfsummendateien, APK-v2-Signatur und `releases/latest` wird veröffentlicht.
- **Prüfungen 1.1.69:** Editor- und Shipping-Build erfolgreich; UE-Automation `WS2.` (237 Tests, 0 Fehler, neu `WS2.Visual.Look.FilmicBloom`, `WS2.Visual.Look.SurfaceNoise` und `WS2.Visual.Look.ArenaFog`) und Python-Tests `Tools/test_*.py` (443 Tests OK, 2 Umgebungs-Skips) sind grün, Ergebnisse in `Build/automation_1.1.69.log` und `Build/unittest_1.1.69.log`. `python Tools/check_touch_controls.py` bestätigt 10 Bedienelemente und 6 Tests; die Profil-, Shop-, Danger- und Options-Proofs aus 1.1.68 (28 Profil-Läufe, 12 Shop-Läufe inklusive 135 % Text/HUD 100 %, Fusionspartner-Karte, sieben Danger-Marker-Belege für Text 100 %/135 % mit HUD 100 %/80 % und Optionsmenü-Beleg) liegen unter `Docs/evidence/mobile-rule-20261225/` und bestehen `check_evidence.py` mit `EVIDENCE_CHECK_OK`; Sichtbelege der Grafikpolitur unter `Docs/evidence/visual-look-20261225/`. Der lokale Release-Lauf bestand Shipping, Editor, BuildCookRun, Windows-ZIP, Android-APK, Delta und Update-Simulation (`Build/release_all_1.1.69_local.log`); `git diff --check` sauber.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): `python Tools/check_android_arm64_device.py` prüft physisches ARM64-Gerät, installierte Version `1.1.69` (86), APK-Hash, Kaltstart, Vordergrund und Crash/ANR. Der Gerätecheck auf dem Poco F7 Pro steht aus, weil das Gerät nicht per ADB verbunden ist.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Windows-Relay-Server](Docs/Relay-Server-Windows.md) · [LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Übergabe](HANDOFF.md) · [Mod-Beschreibung](Mods/Brandmauer/README.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

## Lokale Paketprüfsummen

Stand der lokalen `Dist`-Pakete (1.1.69). Delta 1.1.67 → 1.1.69: 102.980.130 Bytes (`WiesbadenSurvivors2-1.1.67-to-1.1.69-Windows-x64-delta.zip`).

<!-- DIST_ARTIFACTS:BEGIN -->
```text
DC67CB8A41EB48D5593FA41D019210961C23689F6B5A41B8338D0189AC061329  427568250  WiesbadenSurvivors2-1.1.69.zip
28D0BB74BBB90AB6F11CEBF44C23E1E8E1D263D8CB9E56B13554D1339942BFB1   77168343  WiesbadenSurvivors2-1.1.69-debug-symbols.zip
6D4DDF0ADE1919BB8817D9B39CD1A0B4B81D7434A5C12033FF015E3344B2BA85   21828121  WiesbadenSurvivors2-1.1.69-engine-extras.zip
966B41D81ED12304875BCEAD09AA457DACC3AA06D988E43E9A4553ADCB00A3CE        319  WiesbadenSurvivors2-1.1.69.sha256
```
<!-- DIST_ARTIFACTS:END -->

## Frühere Releases

- **1.1.68 (25. Dezember 2026):** Option „Angriffswarnung für normale Gegner“ mit lauteren, klareren Warntönen; Shop-Fusionsvorschau mit Gewinnen und fehlenden Partnern. Nicht separat veröffentlicht, enthalten in 1.1.69. [Notizen](Docs/Release/v1.1.68/NOTIZEN.md)
- **1.1.67 (25. Dezember 2026):** HUD und Kamera aufgeräumt, Fusiongewinne bei der Waffe, fester Brotato-Kamerastil, Denise McKay, prozedurale Laufanimation. [Notizen](Docs/Release/v1.1.67/NOTIZEN.md)
- **1.1.66:** Leistungs-Feinschliff: vorgeladene Fluch-Symbole, Haptik-Hotline ohne Trace-Arbeit, opt-in Frame-/Haptik-Aufzeichnung. [Notizen](Docs/Release/v1.1.66/NOTIZEN.md)
- **1.1.65 (veröffentlicht):** GROXS mit Meshy-Modell und Fluch-Bildsymbolen, asynchrone Android-Vibration ohne Treffer-Zeitstopp. [Notizen](Docs/Release/v1.1.65/NOTIZEN.md) · [GitHub-Release 1.1.65](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65)
- **1.1.64:** GROXS-Umbau, Wintertitel, feste 2,5D-Isometrie, Okkluder-Absenkung, intelligente Wellenrollen. [Notizen](Docs/Release/v1.1.64/NOTIZEN.md)
- **1.1.63:** HUD-Profile, Rollenmarker, gepufferte Fähigkeitseingaben, 1024er-Texturgrenze für Android. [Notizen](Docs/Release/v1.1.63/NOTIZEN.md)
