Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.71 für Windows und Android (26. Dezember 2026).

# Wiesbaden Survivors 2 · Geburtstagsedition

**Aktuelle Downloads 1.1.71:** **[Windows x64 1.1.71 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.71/WiesbadenSurvivors2-1.1.71-Windows-x64.zip)** · **[Android ARM64 1.1.71 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.71/WiesbadenSurvivors2-1.1.71-Android-arm64.apk)** · [Deutsche Release-Notizen 1.1.71](Docs/Release/v1.1.71/NOTIZEN.md)

**Release 1.1.71 (26. Dezember 2026):** Wartungsupdate. Spiel, Balance und Bedienung sind wie in 1.1.70; verbessert sind die Release-Werkzeuge (`--draft-only`, Ersatz-Runner). Enthalten ist alles aus 1.1.70 (Ergebnisstatistik „SCHADEN JE QUELLE“, Option „Bildschirm-Erschütterung aus“). Details: [Docs/Release/v1.1.71/NOTIZEN.md](Docs/Release/v1.1.71/NOTIZEN.md).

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

Weitere Einzelbilder: [Orbit 09](Docs/screenshots/sebbo_orbit_09.jpg). Die Aufnahmen stammen aus den Quellständen 1.1.67 und 1.1.68 (1280×720 für Entwickler, Titel und Charakterauswahl; 1920×1080 für Shop und Bosskampf); für 1.1.69 und 1.1.70 wurde die Galerie nicht neu aufgenommen. Das Shop-Bild zeigt die Shop-Ansicht vor den Fusionszeilen; Belege für die 1.1.68-Fusionszeilen stehen unter `Docs/evidence/shop-rows-20261225/`, Sichtbelege der 1.1.69-Grafikpolitur unter `Docs/evidence/visual-look-20261225/` und der 1.1.70-Ergebnisstatistik samt Optionszeile unter `Docs/evidence/release-1.1.70-20261225/INDEX.md`.

## Was ist neu in 1.1.71

- **Wartungsupdate:** Spiel, Balance und Bedienung bleiben wie in 1.1.70. Version 1.1.71, Android-Versionscode 88.
- **Release-Werkzeuge:** Neuer Schalter `--draft-only` für einen geprüften privaten Entwurf ohne Veröffentlichung; Ersatz-Runner über die Repository-Variable `RELEASE_RUNNER_LABELS` (Anleitung: [Docs/Runner-Ersatz.md](Docs/Runner-Ersatz.md)).

### Enthalten aus 1.1.70

- **Ergebnisstatistik nach dem Lauf:** Der Ergebnis-Bildschirm zeigt nach Sieg und Niederlage den Block **SCHADEN JE QUELLE** direkt unter „Beste Waffe“. Jede Zeile nennt Quelle, Schaden und Anteil am Gesamtschaden (z. B. `Löschwasserstrahl · 91 Schaden · 100 %`), sortiert nach Schaden. Die Quellen sind die im Lauf genutzten Waffen (Flächen- und Explosionsschaden zählt zu der Waffe bzw. Quelle, die ihn ausgelöst hat), Heldenschaden als eigene Zeile `Heldenfähigkeit` und Spielerschaden ohne Waffenzuordnung (z. B. Henry) als `Ohne Zuordnung`. Es erscheinen höchstens fünf Einzelquellen; weitere Quellen bündelt eine Sammelzeile `Weitere Quellen (N)` mit Anzahl, Schaden und Anteil. Die Werte werden pro Lauf gesammelt (`WS2RunDamage`), überleben den Ergebnis-Bildschirm, werden für die Koop-Anzeige mitgeführt und bei jedem neuen Lauf auf null gesetzt; ohne Schaden bleibt der Block ausgeblendet. Die Waffenliste im Rundenbericht kommt aus derselben Aufstellung.
- **Option „Bildschirm-Erschütterung aus“ (Standard: AUS):** In `OPTIONEN` → `LESBARKEIT UND FARBEN` direkt unter „Angriffswarnung für normale Gegner“ (auch im Pausenmenü). Eingeschaltet unterdrückt sie jeden Kamera-Impuls (Wackeln und Schub) aus Waffen, Treffern, Explosionen und Boss-Aktionen vollständig (`AWS2ArenaCamera::ApplyCombatImpact`, Trace `shakeoff`); mit AUS bleibt alles wie bisher. Blitze, Klänge, Schaden, Warnungen und die Bewegungsdämpfung (`KAMERAEFFEKTE`) bleiben unverändert. Gespeichert in `GameUserSettings.ini` unter `[WS2.Interface] ScreenShakeOff`; ein vollständiges Zurücksetzen der Optionen stellt AUS wieder her.
- **Touch-Ergebnisbildschirm:** Auf Touch-Geräten scrollt der Ergebnis-Bildschirm bei voller Designgröße (760 px) in einer Scroll-Box mit sichtbarer Scrollleiste, statt das Panel per Fit-to-Screen zu schrumpfen; dadurch bleiben Fortschritt, Ziel, Beste Waffe, Quellenblock, Todes-Coach, Bericht und Buttons bei Text 100 % und 135 % lesbar und überdecken sich nicht. Desktop behält das eingepasste Panel.
- **Tests und Belege:** Neue UE-Automationstests `WS2.UI.Result.DamageBreakdown`, `WS2.RunStats.ResultBreakdown`, `WS2.UI.Result.DamageBreakdownLayout`, `WS2.Options.ScreenShakeOff.UiRow`, `WS2.Options.ScreenShakeOff.Persistence` und `WS2.Options.ScreenShakeOff.CameraImpact` prüfen Sortierung, Anteile, deutsche Benennung, Sammelzeile, Anzeige auf Sieg und Niederlage, die Rücksetzung zwischen zwei Läufen, das echte Slate-Layout bei 100 % und 135 % Text ohne Textüberdeckung (inklusive Scrollen zum Quellenblock und Todes-Coach), den Klick auf die echte Optionszeile, die Persistenz und die Kamera-Unterdrückung für alle Impulsarten. Sichtbelege (Sieg Desktop 1920×1080 mit einer und mit mehreren Quellen, Sieg Touch 1600×720 bei Text 100 % oben und unten sowie 135 %, Niederlage Touch 135 % mit Quellenblock und Todes-Coach, Optionszeile) und Startparameter stehen unter [Docs/evidence/release-1.1.70-20261225/INDEX.md](Docs/evidence/release-1.1.70-20261225/INDEX.md).
- **Version:** 1.1.70, Android-Versionscode 87. Veröffentlicht als GitHub-Release `v1.1.70`.

### Enthalten aus 1.1.69

- Grafik-Politur: leicht nachgeschärfte Filmkurve, Bloom nur für helle Effekte, Höhennebel in der Stimmung jeder Arena, prozedurales Rauschen im Boden. Vollständige Beschreibung in [Docs/Release/v1.1.69/NOTIZEN.md](Docs/Release/v1.1.69/NOTIZEN.md).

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
| 7 | Ergebnisstatistik nach dem Lauf | Der Ergebnis-Bildschirm zeigt nach Sieg und Niederlage den Schaden je Waffe und Schadensweg mit Zahl und Anteil, sortiert und auf die stärksten Quellen begrenzt; die Daten gelten pro Lauf. | umgesetzt (1.1.70) |
| 8 | Option „Bildschirm-Erschütterung aus“ unter Barrierefreiheit | Empfindliche Spieler schalten Kamera- und Trefferwackeln komplett ab, ohne auf Klang, Treffer-, Schadens- oder Warnfeedback zu verzichten; Standard AUS. | umgesetzt (1.1.70) |

**Offen (extern blockiert):**

1. **ARM64-Gerätecheck auf dem Poco F7 Pro:** Das Gerät ist nicht per ADB verbunden; `python Tools/check_android_arm64_device.py` prüft Version `1.1.70` (87) und wartet auf einen Geräteanschluss.
2. **Menschliche Testrunde:** u. a. BINKA-40-Hörbarkeit und Flash-Empfänger; bleibt extern.

## Spielinhalt

- **Sieben Arenen:** Kurpark, Innenstadt, Schlachthof, Forschungslabor, Rheinufer, Warmer Damm und Neroberg-Arena; jede mit eigener Gegnerauswahl und eigenem Boss.
- **21 Helden** mit eigenen Startwaffen und Fähigkeiten, darunter Leonidas, Sylvia, Sebastian, GROXS, David, Baustellen-Petra und Denise McKay.
- **48 Waffen** in fünf Stufen, Fusionen, 44 Items und 24 Werte; der Shop öffnet zwischen den Wellen.
- **Wellen 1–20** mit Bossen in Welle 5, 10, 15 und 20, Wellenauftrag „Ohne Treffer", intelligenten Wellenrollen (Schwarm, Kessel, Belagerung) und Spawn-Warnungen.
- **Modi:** Einzelspieler (Figur und Arena wählen), Endlosmodus, Täglich mit festem Seed, Mehrspieler online per Relay oder LAN, Brandmauer-Mod.
- **Flow und Zugabe:** Perfektes Ausweichen und Flow füllen die Zugabe-Fähigkeit; Anzeige und Mechanik bleiben, der gelbe Kreis ist entfernt.
- **Barrierefreiheit und Komfort:** HUD-Profile VOLL/KOMPAKT/MINIMAL, Hochkontrast, Textskalierung, Beschriftungen, Audio-/Musiklautstärke, Option „Bildschirm-Erschütterung aus“, Update-Suche im Titelmenü, Phasenmarken auf der Bossleiste und geführte erste Minuten mit Steuerungs-Hinweis.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk. Für Online-Koop braucht der Host eine erreichbare öffentliche IP und eine Portfreigabe UDP 7777.

Im Titelmenü öffnet **EINZELSPIELER** die Figur- und Arenaauswahl. **MEHRSPIELER · ONLINE / LAN** führt in die Lobby; sobald mindestens zwei Personen verbunden sind, startet der Gastgeber die Partie. **Laden** setzt ein Solospiel ab der letzten Wellenpause fort.

Über **Brandmauer** öffnen Spieler die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Das Spiel prüft Updates automatisch und lädt das passende Windows- oder Android-Paket samt Fortschrittsanzeige herunter.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md).
- Ein vollständiger Release läuft mit `python Tools/release_all.py`: Build, Windows-ZIP, Android-APK mit QR-Alias, Update-Simulation und Upload mit Wiederholung bei Netzfehlern. Alle Assets landen zuerst in einem Draft-Release; erst nach bestandener Prüfung von Vorhandensein, Größe, SHA-256, Prüfsummendateien, APK-v2-Signatur und `releases/latest` wird veröffentlicht.
- **Prüfungen 1.1.70:** Editor-Build des Endstands erfolgreich (`Build/release_editor.log`, `Build/build_editor_1.1.70_r3.log`); UE-Automation `WS2.` (243 Tests, 0 Fehler, neu `WS2.UI.Result.DamageBreakdown`, `WS2.RunStats.ResultBreakdown`, `WS2.UI.Result.DamageBreakdownLayout`, `WS2.Options.ScreenShakeOff.UiRow`, `WS2.Options.ScreenShakeOff.Persistence` und `WS2.Options.ScreenShakeOff.CameraImpact`) und Python-Tests `Tools/test_*.py` (443 Tests OK, 2 Umgebungs-Skips) sind grün, Ergebnisse in `Build/automation_1.1.70.log` und `Build/unittest_1.1.70.log`. `python Tools/check_touch_controls.py` bestätigt 10 Bedienelemente und 6 Tests (`Build/check_touch_controls_1.1.70.log`). Sichtbelege der 1.1.70-Neuerungen (Ergebnisstatistik mit einer und mit mehreren Quellen: Sieg Desktop 1920×1080, Sieg Touch 1600×720 bei Text 100 % und 135 %, Niederlage Touch 135 % mit Todes-Coach, Optionszeile) liegen mit Startparametern unter `Docs/evidence/release-1.1.70-20261225/INDEX.md`. Der lokale Release-Lauf vom 25. Dezember 2026 (Stand vor dem Touch-Layout-Fix) bestand Shipping, BuildCookRun, Windows-ZIP, Android-APK, Delta 1.1.69 → 1.1.70 und Update-Simulation (`Build/release_all_1.1.70_local.log`); die dort erzeugten Pakete und die Paketprüfsummen müssen vor einer Veröffentlichung aus dem Endstand neu gebaut werden, Tag `v1.1.70` und GitHub-Release stehen noch aus. `python Tools/package_windows_release.py --check-docs` meldet `DOC_ARTIFACTS_OK`; `git diff --check` sauber.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): `python Tools/check_android_arm64_device.py` prüft physisches ARM64-Gerät, installierte Version `1.1.70` (87), APK-Hash, Kaltstart, Vordergrund und Crash/ANR. Der Gerätecheck auf dem Poco F7 Pro ist bestanden (`ANDROID_ARM64_ACCEPTANCE_OK`, [Beleg](Docs/evidence/android-device-20261226-1.1.70/INDEX.md)); die Android-APK ist 232.951.727 Bytes groß, SHA-256 `DFF8F689636E86ABA1E4BB9B717772E802BD2C4665AEDE2F46F703895EE7BC73`.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Windows-Relay-Server](Docs/Relay-Server-Windows.md) · [LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Übergabe](HANDOFF.md) · [Mod-Beschreibung](Mods/Brandmauer/README.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

## Lokale Paketprüfsummen

Stand der lokalen `Dist`-Pakete (1.1.71). Delta 1.1.70 → 1.1.71: 101.503.336 Bytes (`WiesbadenSurvivors2-1.1.70-to-1.1.71-Windows-x64-delta.zip`).

- **Android-APK 1.1.71 (`WiesbadenSurvivors2-1.1.71-Android-arm64.apk`):** 232.953.395 Bytes, SHA-256 `C29B7719A7EF8CC17DA91590C65FF28C1F286FB7ECCA72FCD58E470B8B7E1538`, Versionscode 88, minSdk 26, targetSdk 36.

<!-- DIST_ARTIFACTS:BEGIN -->
```text
b0821ca34060de95b11470ef6203815b68d35c5f5e465f03d6ddc834f29add5e  427577845  WiesbadenSurvivors2-1.1.71.zip
a80f35fba8e481d4f014ada10bf2ee098ad0f13cad9aff2e86d1a7b88bb86dab   76773838  WiesbadenSurvivors2-1.1.71-debug-symbols.zip
a89a7f1b720d8cfda65ed9a5d0579f36723d4d4c46f7a8180af324c38b141639   21828121  WiesbadenSurvivors2-1.1.71-engine-extras.zip
45564e5f5fdc7e1a5ee6181541ea292fcf61024774dc53805d7646530c8de6e3        319  WiesbadenSurvivors2-1.1.71.sha256
```
<!-- DIST_ARTIFACTS:END -->

## Frühere Releases

- **1.1.70 (26. Dezember 2026):** Ergebnisstatistik nach dem Lauf („SCHADEN JE QUELLE“), scrollbarer Touch-Ergebnisbildschirm und Option „Bildschirm-Erschütterung aus“. [Notizen](Docs/Release/v1.1.70/NOTIZEN.md)
- **1.1.69 (25. Dezember 2026):** Grafik-Politur: leicht nachgeschärfte Filmkurve, Bloom nur für helle Effekte, Höhennebel in der Stimmung jeder Arena, prozedurales Bodenrauschen; enthält die 1.1.68-Neuerungen (Angriffswarnung für normale Gegner, Shop-Fusionsvorschau). [Notizen](Docs/Release/v1.1.69/NOTIZEN.md)
- **1.1.68 (25. Dezember 2026):** Option „Angriffswarnung für normale Gegner“ mit lauteren, klareren Warntönen; Shop-Fusionsvorschau mit Gewinnen und fehlenden Partnern. Nicht separat veröffentlicht, enthalten in 1.1.69. [Notizen](Docs/Release/v1.1.68/NOTIZEN.md)
- **1.1.67 (25. Dezember 2026):** HUD und Kamera aufgeräumt, Fusiongewinne bei der Waffe, fester Brotato-Kamerastil, Denise McKay, prozedurale Laufanimation. [Notizen](Docs/Release/v1.1.67/NOTIZEN.md)
- **1.1.66:** Leistungs-Feinschliff: vorgeladene Fluch-Symbole, Haptik-Hotline ohne Trace-Arbeit, opt-in Frame-/Haptik-Aufzeichnung. [Notizen](Docs/Release/v1.1.66/NOTIZEN.md)
- **1.1.65 (veröffentlicht):** GROXS mit Meshy-Modell und Fluch-Bildsymbolen, asynchrone Android-Vibration ohne Treffer-Zeitstopp. [Notizen](Docs/Release/v1.1.65/NOTIZEN.md) · [GitHub-Release 1.1.65](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65)
- **1.1.64:** GROXS-Umbau, Wintertitel, feste 2,5D-Isometrie, Okkluder-Absenkung, intelligente Wellenrollen. [Notizen](Docs/Release/v1.1.64/NOTIZEN.md)
- **1.1.63:** HUD-Profile, Rollenmarker, gepufferte Fähigkeitseingaben, 1024er-Texturgrenze für Android. [Notizen](Docs/Release/v1.1.63/NOTIZEN.md)
