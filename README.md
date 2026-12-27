Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.73 für Windows und Android (26. Dezember 2026).

# Wiesbaden Survivors 2 · Geburtstagsedition

**Aktuelle Downloads 1.1.73:** **[Windows x64 1.1.73 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.73/WiesbadenSurvivors2-1.1.73-Windows-x64.zip)** · **[Android ARM64 1.1.73 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.73/WiesbadenSurvivors2-1.1.73-Android-arm64.apk)** · [Deutsche Release-Notizen 1.1.73](Docs/Release/v1.1.73/NOTIZEN.md)

**Release 1.1.73 (26. Dezember 2026):** Entfernt die letzten gelben und amber-farbenen Boden- und Zielmarkierungen, bündelt alle Markierungsfarben in der zentralen Palette `WS2GroundMarkers` und sichert das mit Python- und UE-Tests ab. Enthalten ist alles aus 1.1.72. Details: [Docs/Release/v1.1.73/NOTIZEN.md](Docs/Release/v1.1.73/NOTIZEN.md).

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia, Sebastian und das Wiesbadener Team verteidigen acht Schauplätze. Spiele allein, im LAN oder online per Direkt-IP, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet. Der Quellstand baut mit **Unreal Engine 5.9.0**.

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

Weitere Einzelbilder: [Orbit 09](Docs/screenshots/sebbo_orbit_09.jpg). Die Aufnahmen stammen aus den Quellständen 1.1.67 und 1.1.68 (1280×720 für Entwickler, Titel und Charakterauswahl; 1920×1080 für Shop und Bosskampf); für 1.1.69 bis 1.1.72 wurde die Galerie nicht neu aufgenommen. Das Shop-Bild zeigt die Shop-Ansicht vor den Fusionszeilen; Belege für die 1.1.68-Fusionszeilen stehen unter `Docs/evidence/shop-rows-20261225/`, Sichtbelege der 1.1.69-Grafikpolitur unter `Docs/evidence/visual-look-20261225/` und der 1.1.70-Ergebnisstatistik samt Optionszeile unter `Docs/evidence/release-1.1.70-20261225/INDEX.md`.

## Was ist neu in 1.1.73

- **Zentrale Markierungspalette `WS2GroundMarkers`:** Alle 74 Farben für Statusringe, Rollenzeichen, Bresche-Druck, Boss-Schild, Kampf-Lesbarkeit, Kerne, Flow-Auren, Upgrade-Stufen, Koop-Signale und Boss-Akzente liegen in einer Datei. Stun-Ring ist eis-cyan, Bresche-Füllung kühlweiß, Shooter-Marker himmelblau; Rollen-, Koop-, Upgrade-, Flow-, Boss- und HUD-Cues sind ohne Gelb, Gold oder Amber neu abgestimmt. Spielwerte und Balance bleiben gleich. Details: [Docs/Release/v1.1.73/NOTIZEN.md](Docs/Release/v1.1.73/NOTIZEN.md).
- **Arena-Akzente und Doku:** Die Akzente in `Content/Data/arenas.json` für Innenstadt und Warmer Damm sind auf Rosé-Töne abgeglichen; die Stimmung heißt `Abendrose`. Veraltete Farbbenennungen in Kommentaren, Proof-Helfern und Gestaltungsdokumenten sind bereinigt.
- **Tests:** `Tools.test_marker_palette` und `WS2.Visual.GroundMarkers.NoYellowAmber` prüfen Palette und Marker-Quellen; beide schlagen bei Gelb oder Amber fehl. `Tools.test_marker_palette` läuft in `Python-Tests` und im Test-Gate des Tag-Workflows.
- **Version:** 1.1.73, Android-Versionscode 90. Veröffentlicht als GitHub-Release `v1.1.73`.

### Enthalten aus 1.1.72

- **Keine gelben Kreise mehr:** Das perfekte Ausweichen zeigt keinen Goldring mehr; Zeitlupe, Adrenalin, Abklingzeit-Erstattung, Klang, Haptik, Banner und Koop-Signal bleiben. Bei den Helden entfallen die goldenen Bodenkreise von Notfall-Geschütz, Powerchord, Power-Paket und Sprengsatz; die Abschleppkralle zeichnet blau statt gold, der Sprengsatz detoniert magenta statt orange. Die übrigen Fähigkeitsfarben und alle Werte bleiben gleich. Details: [Docs/Release/v1.1.72/NOTIZEN.md](Docs/Release/v1.1.72/NOTIZEN.md).
- **Release-Werkzeuge:** `Tools/bump_release.py --version <Version>` setzt Spielversion, Android-Versionscode und die Konstanten der Python-Werkzeuge in einem Schritt; `--check` prüft den Gleichstand. `Tools.test_release_runner_fallback`, `Tools.test_release_147_ux`, `Tools.test_camera_impact_debug_gate` und `Tools.test_bump_release` laufen jetzt in beiden CI-Gates.
- **Version:** 1.1.72, Android-Versionscode 89. Veröffentlicht als GitHub-Release `v1.1.72`.

### Enthalten aus 1.1.71

- Wartungsupdate: Schalter `--draft-only` für geprüfte private Entwürfe und Ersatz-Runner über `RELEASE_RUNNER_LABELS`; Spiel, Balance und Bedienung wie 1.1.70. Details: [Docs/Release/v1.1.71/NOTIZEN.md](Docs/Release/v1.1.71/NOTIZEN.md).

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
| 9 | Goldene Bodenkreise vollständig entfernen | Perfektes Ausweichen und vier Held-Fähigkeiten zeichneten noch gelbe Kreise; sie sind entfernt, die Wirkung bleibt. | umgesetzt (1.1.72) |
| 10 | Release-Buchhaltung automatisieren und Test-Gates schließen | Der Versionssprung setzt alle Versionsdateien in einem Schritt; die neuen Testmodule laufen in beiden CI-Gates. | umgesetzt (1.1.72) |
| 11 | Alle Boden- und Zielmarkierungen in einer Palette ohne Gelb/Amber | Stun-Ring, Bresche, Rollenmarker und alle übrigen Marker lesen aus `WS2GroundMarkers`; automatisierte Tests verhindern gelbe oder amber-farbene Rückfälle. | umgesetzt (1.1.73) |

**Offen (extern blockiert):**

1. **ARM64-Gerätecheck auf dem Poco F7 Pro:** Das Gerät ist nicht per ADB verbunden; `python Tools/check_android_arm64_device.py` prüft Version `1.1.73` (90) und wartet auf einen Geräteanschluss. Der letzte bestandene Gerätecheck war 1.1.70 (87).
2. **Menschliche Testrunde:** u. a. BINKA-40-Hörbarkeit und Flash-Empfänger; bleibt extern.

## Spielinhalt

- **Acht Arenen:** Kurpark, Innenstadt, Schlachthof, Forschungslabor, Rheinufer, Warmer Damm, Neroberg-Arena und Proberaum (schlichte Arena mit klarem Boden, ohne Gebäude und bewegte Gegenstände); die sieben Schauplätze haben eigene Gegnerauswahl und eigene Bosse.
- **21 Helden** mit eigenen Startwaffen und Fähigkeiten, darunter Leonidas, Sylvia, Sebastian, GROXS, David, Baustellen-Petra und Denise McKay.
- **48 Waffen** in fünf Stufen, Fusionen, 44 Items und 24 Werte; der Shop öffnet zwischen den Wellen.
- **Wellen 1–20** mit Bossen in Welle 5, 10, 15 und 20, Wellenauftrag „Ohne Treffer", intelligenten Wellenrollen (Schwarm, Kessel, Belagerung) und Spawn-Warnungen.
- **Modi:** Einzelspieler (Figur und Arena wählen), Endlosmodus, Täglich mit festem Seed, Mehrspieler online per Relay oder LAN, Brandmauer-Mod.
- **Flow und Zugabe:** Perfektes Ausweichen und Flow füllen die Zugabe-Fähigkeit; Anzeige und Mechanik bleiben, gelbe Kreise und der Goldring sind entfernt.
- **Barrierefreiheit und Komfort:** HUD-Profile VOLL/KOMPAKT/MINIMAL, Hochkontrast, Textskalierung, Beschriftungen, Audio-/Musiklautstärke, Option „Bildschirm-Erschütterung aus“, Update-Suche im Titelmenü, Phasenmarken auf der Bossleiste und geführte erste Minuten mit Steuerungs-Hinweis.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk. Für Online-Koop braucht der Host eine erreichbare öffentliche IP und eine Portfreigabe UDP 7777.

Im Titelmenü öffnet **EINZELSPIELER** die Figur- und Arenaauswahl. **MEHRSPIELER · ONLINE / LAN** führt in die Lobby; sobald mindestens zwei Personen verbunden sind, startet der Gastgeber die Partie. **Laden** setzt ein Solospiel ab der letzten Wellenpause fort.

Über **Brandmauer** öffnen Spieler die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Das Spiel prüft Updates automatisch und lädt das passende Windows- oder Android-Paket samt Fortschrittsanzeige herunter.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md).
- Ein vollständiger Release läuft mit `python Tools/release_all.py`: Build, Windows-ZIP, Android-APK mit QR-Alias, Update-Simulation und Upload mit Wiederholung bei Netzfehlern. Alle Assets landen zuerst in einem Draft-Release; erst nach bestandener Prüfung von Vorhandensein, Größe, SHA-256, Prüfsummendateien, APK-v2-Signatur und `releases/latest` wird veröffentlicht.
- Einen neuen Versionsstand setzt `python Tools/bump_release.py --version <Version>` in Konfiguration, Android-Prüfung und Release-Plan; die Android-Test-Fixtures folgen den Konstanten automatisch. `python Tools/bump_release.py --check` prüft danach alle Versionsstellen.
- Einen Release abschließen: `python Tools/release_finalize.py --version <Version>` prüft Notizen und Doku, setzt und schiebt den Tag `v<Version>`, veröffentlicht über `Tools/release_all.py --skip-build --skip-package --skip-sim`, wartet auf die Tag-Workflows `Windows release` und `Python-Tests`, prüft den Preflight-Schritt „Check documented artifacts“ nach dem Veröffentlichen (bei übersprungenem Schritt wird nur der Preflight-Job per Actions-API wiederholt) und verifiziert Release, 9 Assets und Notizen. `--dry-run` zeigt nur den Plan, `--verify-only` prüft ohne Tag/Veröffentlichung/`Dist` (inklusive Inhalt von `SHA256SUMS.txt` und der `.sha256`-Dateien über die Releases-API) und läuft auch im Workflow `Release nachprüfen` (`workflow_dispatch`).
- Paket-Prüfsumme getrennt: `Tools/package_android.py` schreibt die Prüfsumme mit Schema 2 als `code_sha256` (nur Laufzeit-/Paketdateien: `Config` ohne Werkzeug-Policies, `Source`, `Plugins`, `.uproject`, `Content`, Binärdatei) und `support_sha256` (Werkzeuge, Tests, Doku, Workflows, `Config/WS2MarkerPalettePolicy.json`, `Config/WS2DocFactsPolicy.json`). `Tools/check_android_release.py` meldet Support-Abweichungen nur als `TOOLING_FINGERPRINT_DRIFT` ohne Paket-Neubau; Laufzeit-Abweichungen bleiben ein Fehler.
- Release-Doku aus einer Quelle: `Docs/Release/v1.1.73/manifest.json` speichert Größen, Hashes und Prüfwerte zentral; `python Tools/release_docs.py --sync --version <Version>` setzt die Blöcke `RELEASE_VALUES` und `DIST_ARTIFACTS` in README, AGENTS, HANDOFF, Release-Dokument und LAN-Runbook, `--check-docs` prüft Manifest, Blöcke und Release-Notizen. `python Tools/check_doc_facts.py` prüft alle aktuellen Dokumente (README, AGENTS und `Docs/**`) anhand von `Config/WS2DocFactsPolicy.json` auf falsche Farbaussagen und Zahlen gegen `Content/Data`; Farb-Ausnahmen müssen die Farbaussage regieren (Verneinung direkt vor der Farbnennung, regierendes Historien-/Entfernungswort davor, bejahendes Entfernungsverb direkt danach oder direkte Verneinung mit Prädikatsnomen „Gelb ist nicht die Markierungsfarbe.“; die Verneinung eines Entfernungszustands wird gemeldet; ein späteres „und nicht …“, „und nicht entfernt“, „und war früher rot“ oder „sowie kein …“ lässt eine positive Farbaussage nicht durch; Historienwörter zählen nur vor der Farbnennung im selben Satzteil (auch mit Komma oder Doppelpunkt: „Formerly, the HUD was yellow.“, „Historisch gesehen: Der Rahmen war gelb.“, „Der Rahmen war ursprünglich gelb.“, „In der Vergangenheit war das HUD gelb.“, „The HUD used to be yellow.“, „The HUD was yellow in the past.“) oder direkt danach am Satzende („Der Rahmen war gelb früher.“, „Der Rahmen war gelb früher einmal.“, „Der Rahmen war gelb wie früher.“, „Der Rahmen war gelb, historisch betrachtet.“, „The HUD was yellow (formerly).“, „Der Rahmen war gelb, laut Doku früher.“, „Der Rahmen war gelb, wie schon früher.“, „Gelb war der Rahmen früher.“, „Der Rahmen war vormals gelb.“, „Der Rahmen war einst gelb.“), nicht in anderen Teilsätzen; zusätzlich deckt die Prüfung englische Doppelkontraktionen, ausstehendes Entfernen mit get/become, deutsche Konjunktiv-II-Formen (wäre/hätte), präpositionale Verneinungen mit Wörtern dazwischen, Grad- und Zeitadverbien, „in“ vor der Farbe sowie flektierte Artikel/Adjektive, weitere Historienphrasen (anno dazumal, vor Zeiten, vor Jahren, long ago, years ago), lange Nachstellungs-Historien, bejahte Entfernungssynonyme (verschwunden/gelöscht/beseitigt/gone/deleted/fehlt; verneintes „fehlt nicht“ wird gemeldet), Em-Dash-Listen und Komma-Nachsätze mit beliebigen Modifikatoren vor dem Entfernungsverb (Verneinung davor/danach und ausstehendes Entfernen werden gemeldet) ab; ergänzend bleiben Modifikatoren mit „ohne“/„without“ bejaht, Verneinungen nach „aber“ oder Gedankenstrich werden gemeldet, aufgeführte Präpositionen (darunter durch und seit), Artikel, flektierte Adjektive und Perfekt-Hilfsverben (have/has/had) zählen als Füllwörter, Listenketten über Gedankenstrich, Komma und Konjunktionen werden mitgeführt, enden aber an eigenständigen Teilsätzen (auch bei Komma oder Gedankenstrich, wenn nach der nächsten Farbe ein eigenes Prädikat folgt und keine längere Liste oder Konjunktion vorliegt); Klammerzusätze nach dem Entfernen ändern die Bejahung nicht, „nicht ohne“ gilt nur bei direkt davorstehender Verneinung (Füllwörter dazwischen erlaubt; Hebungen wie „unbedingt“ sind keine positive Aussage) als positive Aussage; eine wiederholte Absenz in einer Liste über Schrägstrich, & oder + bleibt verneinend, bis zu sechs Filler werden erkannt, und flektierte Formen wie „dunklen“/„dunklem“ sind abgedeckt; Nachstellungs-Historien sind nicht auf eine feste Wortzahl begrenzt; Farbnamen umfassen auch englisch „yellow“ samt Hilfsverben und Kontraktionen („The HUD won't be yellow.“, „The HUD cannot be yellow.“, „The HUD is no longer yellow.“, „The HUD is no more yellow.“, „The HUD has not been yellow.“, „The HUD doesn't appear to be yellow.“ und „The HUD used to be yellow.“ bleiben sauber, die Verneinung eines Entfernungszustands mit Kontraktion oder Modalverb wird gemeldet) sowie Zusammensetzungen und Mischformen wie „goldgelb“, „gelblich“, „Goldton“, „Gelb-Gold“, „Gelb & Amber“ und „Gelb und/oder Amber“; positive Aussagen mit aktiven Verben (markiert/erscheint/leuchtet, marks/appears/glows/indicates) werden gemeldet, verneinte aktive Formen wie „Gelb markiert den Rahmen nicht.“ und „The HUD never shows yellow.“ bleiben sauber; Verneinungen mit „nicht ganz/vollständig/teilweise“, „durchaus nicht“, „keinesfalls“, „keineswegs“, „auf keinen Fall“, „in keinster Weise“ und „nicht im Geringsten“ vor der Farbnennung und in Nachstellung („Der Rahmen ist nicht ganz gelb.“, „Der Rahmen ist keinesfalls gelb.“, „Der Rahmen ist auf keinen Fall gelb.“, „Der Rahmen ist in keinster Weise gelb.“, „Der Rahmen ist nicht im Geringsten gelb.“, „Gelb ist der Rahmen nicht ganz.“, „Gelb ist der Rahmen nicht im Geringsten.“, „Gelb ist der Rahmen, keinesfalls.“, „Gelb ist der Rahmen, auf keinen Fall.“, „Gelb ist der Rahmen nicht, ganz und gar nicht.“, „Gelb ist auf dem HUD nicht zu sehen.“, „Gelb wird auf dem HUD nicht angezeigt.“) zählen, ebenso „The HUD is by no means yellow.“, „The HUD is under no circumstances yellow.“, „The HUD is in no way yellow.“, „The HUD is nowhere near yellow.“, „The HUD won't ever be yellow.“, „Der Rahmen ist nie und nimmer gelb.“, „Der Rahmen ist nicht immer gelb.“, „Der Rahmen war nicht früher gelb.“ und „The HUD does not show yellow.“; ein bejahtes Entfernen im Folgesatz nach Komma („Die Markierung ist gelb, wurde später entfernt.“, „Der Rahmen war gelb, wurde aber entfernt.“) zählt; Verneinungen wie „weder … noch“, „isn't“, „No HUD element is yellow.“, „No HUD element can be yellow.“, „Kein Rahmen kann gelb sein.“, „Kein Rahmen zeigt Gelb.“, „Nirgends zeigt der Rahmen Gelb.“, „Nirgends auf dem Boden ist der Kreis gelb.“, „Weder Rahmen noch Ring sind jemals gelb.“, „Weder Rahmen noch Ring sind sichtbar gelb.“, „Neither frame nor ring can be yellow.“, „Neither frame nor ring is visibly yellow.“, „Nirgends im HUD ist gelb zu sehen.“, „Keineswegs ist der Rahmen gelb.“, „No HUD element can be yellow.“, „No HUD element shows yellow.“, „No HUD element is visibly yellow.“ und „Gelb ist der Rahmen nicht.“, „Niemals ist der Rahmen gelb.“, „Der Rahmen ist nirgends gelb.“, „Never has the HUD been yellow.“ und „Weder ist der Rahmen gelb noch der Ring amber.“ zählen ebenfalls, die Verneinung eines Entfernungszustands dagegen nicht; „nur/lediglich/bloß/only/just“ nach einer Verneinung hebt sie auf, Adverbien vor einem verneinten Entfernungsverb werden gemeldet, „und/and/sowie“ trennen Satzteile für Historienausnahmen; „Kein Rahmen ist gelb.“, „Weder Rahmen noch Ring sind gelb.“, „Neither the frame nor the ring is yellow.“, „Never is the HUD yellow.“, „The HUD is nowhere yellow.“ und „No HUD element is yellow and no marker is amber.“ zählen als Verneinung), weitere Formen wie „Der Rahmen ist nicht einmal gelb.“, „Gelb ist der Rahmen nicht im Entferntesten.“, „Unter keinen Umständen ist der Rahmen gelb.“, „Der Rahmen ist mitnichten gelb.“, „Kein Rahmen wurde gelb.“, „Weder Rahmen noch Ring wurden gelb.“, „Der Rahmen war seinerzeit gelb.“, „The HUD was yellow in earlier times.“, „The HUD didn't turn yellow.“, „No HUD row ought to be yellow.“ und „Die Markierung ist nicht grünlich-gelb.“ bleiben sauber; noch ausstehende Entfernung (yet/still/likely/unlikely/going/about/due/bound to be removed, to be removed, zu entfernen, entfernt werden) sowie positive Partizipial- und Modalaussagen mit Farbe werden gemeldet; auch Adverbien wie necessarily/normally/unbedingt/dauerhaft/grundsätzlich/zwingend/immer/wieder, präpositionale Verneinungen (in keiner Zeile, in/on no HUD row, auf keinem Rahmen), mehrteilige Bindestrich-Mischformen wie „Die Markierung ist nicht rot-grün-gelb.“ und Historienphrasen (back then, at that time, zu dieser Zeit) sind abgedeckt, historische Release-Notizen, datierte alte Arbeitsstände, `Docs/Release/**`, `Docs/evidence/**` und `HANDOFF.md` sind ausgenommen. Rot/red gehört nicht zur erfassten Farbpalette und wird ausschließlich in der Doppelverneinung erfasst (Verneinungswort vor „ohne“/„without“ mit Rot/red dahinter, auch mit Füllwörtern, Formen wie rotes/rote/roten/roter/rotem, rötlich/rotfarben und Komposita wie dunkelrot/hellrot/tiefrot); einfache Rot-Beschreibungen wie „roter Down-Ring“ und Hebungen wie „nicht unbedingt ohne“ bleiben sauber.
- Ein-Schritt-Telefon-Test: `python Tools/run_phone_test_round.py` legt pro Runde einen Ordner mit ausfüllbarer `PRUEFLISTE.md` (Datum, Uhrzeit, Foto), `photos/` und `diagnostics/` an. Mit verbundenem Telefon installiert es die APK, führt den Gerätecheck mit Kaltstart, Vordergrund- und Absturzprüfung aus und sammelt Geräteinfos, Logcat, Absturzpuffer und die Sitzungsdaten aus dem Spiel (`Saved/WS2/Perf.json`) ein; Ergebnis sind `diagnosebericht.md` und `report.json`. Ohne Gerät meldet es `PHONE_TEST_ROUND_BLOCKED`, mit `--prepare-only` nur `PHONE_TEST_ROUND_PREPARED`. Die eigentliche Testrunde bleibt beim Nutzer; Vorlage: [Docs/Pruefliste-Telefon-LAN-Test.md](Docs/Pruefliste-Telefon-LAN-Test.md).
- **Prüfungen 1.1.73:** Gemeinsame Wächter-Policy `Config/WS2MarkerPalettePolicy.json` für Python- und UE-Wächter; vollständiger Scan aller `Source`-Dateien (nur Palettentest-Negativ-Fixtures ausgenommen), benannte Farben und Negativ-Proben (rot mit eingeschleustem Gelb-Helper in `Build/negative_probe_python.log` und `Build/negative_probe_ue.log` sowie mit benannten Farben `FLinearColor::Yellow`/`Gold` in `Build/negative_probe_named_python.log` und `Build/negative_probe_named_ue.log`). Editor-Build `RELEASE_BUILD_OK steps=3 attempts=3` im Release-Lauf (`Build/release_all_1.1.73_local.log`); UE-Automation 20 Tests in 9 Gruppen (Flow, Evade, Clarity, GroundMarkers, CombatReadability, DangerLanguage, BossSignatures, CoopSignals, UpgradeFeel), 0 Fehler, darunter `WS2.Combat.Flow.FeelRulesAndCallout` und `WS2.Visual.GroundMarkers.NoYellowAmber` (`Build/automation_marker_suites_1.1.73.log`; grüner Wächterlauf `Build/ue_automation_1.1.73.log`), sowie 15 Tests in Arena-, Sichtlinien-, Fortschritts- und Progressionsgruppen, 0 Fehler (`Build/automation_arena_suites_1.1.73.log`); Python-Tests `Tools/test_*.py` (372 Tests OK, 1 Umgebungs-Skip; `Build/unittest_1.1.73.log`); `python Tools/bump_release.py --check` meldet `VERSION_SYNC_OK 1.1.73 (90)`. Der lokale Release-Lauf vom 26. Dezember 2026 bestand Shipping, Editor, BuildCookRun, Windows-ZIP, Android-APK, Größenprüfung (`DOWNLOAD_SIZE_OK 1.1.73 apk_bytes=232955839 budget_bytes=285000000 headroom_bytes=52044161`), Delta 1.1.72 → 1.1.73 (6 geändert, 0 entfernt, 101.504.442 Bytes) und Update-Simulation (531.210.754 Bytes, 30 Einträge, kein neuer Download nach Neustart); die Veröffentlichung aus den fertigen `Dist`-Paketen ist in `Build/release_all_1.1.73_publish.log` belegt (`RELEASE_ALL_OK v1.1.73 verified and public (9 assets)`), `releases/latest` ist `v1.1.73`. GitHub-CI auf Tag `v1.1.73`: Der gehostete `preflight`-Job im Workflow `Windows release` führt den vollständigen Python-Testlauf, den Versions-Sync, die Doku-Artefaktprüfung gegen die veröffentlichten Release-Assets und den Workflow-Preflight aus; der Windows-Build-Job wird bei offline Runner `WS2-HP-UE59` sauber übersprungen und in der Job-Zusammenfassung dokumentiert, statt den Lauf rot oder abgebrochen zu machen. `python Tools/package_windows_release.py --check-docs` meldet `DOC_ARTIFACTS_OK`; `python Tools/check_release_workflow.py` meldet `RELEASE_WORKFLOW_PREFLIGHT_OK`; `python Tools/check_android_release.py --version 1.1.73` meldet `ANDROID_ARTIFACT_OK`; `git diff --check` sauber.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): `python Tools/check_android_arm64_device.py` prüft physisches ARM64-Gerät, installierte Version `1.1.73` (90), APK-Hash, Kaltstart, Vordergrund und Crash/ANR. Der letzte bestandene Gerätecheck war 1.1.70 (87) auf dem Poco F7 Pro (`ANDROID_ARM64_ACCEPTANCE_OK`, [Beleg](Docs/evidence/android-device-20261226-1.1.70/INDEX.md)); Größe und SHA-256 der aktuellen Android-APK stehen im generierten Werteblock unter „Lokale Paketprüfsummen“.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Windows-Relay-Server](Docs/Relay-Server-Windows.md) · [LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Übergabe](HANDOFF.md) · [Mod-Beschreibung](Mods/Brandmauer/README.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

## Lokale Paketprüfsummen

Stand der lokalen `Dist`-Pakete (1.1.73). Alle Größen, Hashes und Prüfwerte stehen im Build-Manifest `Docs/Release/v1.1.73/manifest.json`; `python Tools/release_docs.py --sync --version 1.1.73` setzt die generierten Blöcke in die Dokumente ein, `python Tools/release_docs.py --check-docs --version 1.1.73` prüft Manifest, Blöcke und Release-Notizen.

<!-- RELEASE_VALUES:BEGIN -->
- Windows-ZIP: 427.578.951 Bytes, SHA-256 `e50cd5ccd285e21e15cd9c626ddb7c0098d4d12795b1d4535e98288c1df80282`
- Android-APK: 232.955.839 Bytes, SHA-256 `720157c468a677b70fe3c4035f3b490d5481e1446fbe57c5c5b703d1d4200c1a`
- Delta 1.1.72 → 1.1.73: 101.504.442 Bytes, SHA-256 `4da495e3542d366b99fc70214b36b62a629272bae090f2c8fdbdceb530f03bde`
- Debug-Symbole: 76.700.754 Bytes, SHA-256 `056930bfba9f7939307792447e43fb633fdb9fd4eb72aa8d8f8a4454ccfe55d6`
- Engine-Extras: 21.828.121 Bytes, SHA-256 `629b6a4203e81717d42d6dd728e3200f0fb3be89c3bc3338143c1eb64a006e2a`
- Äußere `.sha256`: 319 Bytes, SHA-256 `b185ab0a664441b7e6eaafebb9dcd6fa65a121d9b1911eb18a10820e217876e9`
- `SHA256SUMS.txt`: 220 Bytes, SHA-256 `7bab356ec6fa6c56da5f2d6452e1738db4baaf538e7378ddf95b54514612b640`
- Update-Simulation: 531.210.754 Bytes, 30 Einträge
- Prüfwerte: Download-Budget 285.000.000 Bytes, APK 232.955.839 Bytes, Luft 52.044.161 Bytes, Python-Tests 372 OK (1 Skip), Delta 6 geändert / 0 entfernt
- Version 1.1.73 · Android-Versionscode 90 · Paket `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`

| Artefakt | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.73-Windows-x64.zip` | 427.578.951 | `e50cd5ccd285e21e15cd9c626ddb7c0098d4d12795b1d4535e98288c1df80282` |
| `WiesbadenSurvivors2-1.1.73-Android-arm64.apk` | 232.955.839 | `720157c468a677b70fe3c4035f3b490d5481e1446fbe57c5c5b703d1d4200c1a` |
<!-- RELEASE_VALUES:END -->

<!-- DIST_ARTIFACTS:BEGIN -->
```text
e50cd5ccd285e21e15cd9c626ddb7c0098d4d12795b1d4535e98288c1df80282   427578951  WiesbadenSurvivors2-1.1.73.zip
056930bfba9f7939307792447e43fb633fdb9fd4eb72aa8d8f8a4454ccfe55d6    76700754  WiesbadenSurvivors2-1.1.73-debug-symbols.zip
629b6a4203e81717d42d6dd728e3200f0fb3be89c3bc3338143c1eb64a006e2a    21828121  WiesbadenSurvivors2-1.1.73-engine-extras.zip
b185ab0a664441b7e6eaafebb9dcd6fa65a121d9b1911eb18a10820e217876e9         319  WiesbadenSurvivors2-1.1.73.sha256
```
<!-- DIST_ARTIFACTS:END -->

## Frühere Releases

- **1.1.72 (26. Dezember 2026):** Perfektes Ausweichen ohne Goldring, goldene Heldkreise entfernt, Release-Werkzeuge `Tools/bump_release.py` und vollständige CI-Gates. [Notizen](Docs/Release/v1.1.72/NOTIZEN.md)
- **1.1.71 (26. Dezember 2026):** Wartungsupdate: Schalter `--draft-only`, Ersatz-Runner, Spiel wie 1.1.70. [Notizen](Docs/Release/v1.1.71/NOTIZEN.md)
- **1.1.70 (26. Dezember 2026):** Ergebnisstatistik nach dem Lauf („SCHADEN JE QUELLE“), scrollbarer Touch-Ergebnisbildschirm und Option „Bildschirm-Erschütterung aus“. [Notizen](Docs/Release/v1.1.70/NOTIZEN.md)
- **1.1.69 (25. Dezember 2026):** Grafik-Politur: leicht nachgeschärfte Filmkurve, Bloom nur für helle Effekte, Höhennebel in der Stimmung jeder Arena, prozedurales Bodenrauschen; enthält die 1.1.68-Neuerungen (Angriffswarnung für normale Gegner, Shop-Fusionsvorschau). [Notizen](Docs/Release/v1.1.69/NOTIZEN.md)
- **1.1.68 (25. Dezember 2026):** Option „Angriffswarnung für normale Gegner“ mit lauteren, klareren Warntönen; Shop-Fusionsvorschau mit Gewinnen und fehlenden Partnern. Nicht separat veröffentlicht, enthalten in 1.1.69. [Notizen](Docs/Release/v1.1.68/NOTIZEN.md)
- **1.1.67 (25. Dezember 2026):** HUD und Kamera aufgeräumt, Fusiongewinne bei der Waffe, fester Brotato-Kamerastil, Denise McKay, prozedurale Laufanimation. [Notizen](Docs/Release/v1.1.67/NOTIZEN.md)
- **1.1.66:** Leistungs-Feinschliff: vorgeladene Fluch-Symbole, Haptik-Hotline ohne Trace-Arbeit, opt-in Frame-/Haptik-Aufzeichnung. [Notizen](Docs/Release/v1.1.66/NOTIZEN.md)
- **1.1.65 (veröffentlicht):** GROXS mit Meshy-Modell und Fluch-Bildsymbolen, asynchrone Android-Vibration ohne Treffer-Zeitstopp. [Notizen](Docs/Release/v1.1.65/NOTIZEN.md) · [GitHub-Release 1.1.65](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65)
- **1.1.64:** GROXS-Umbau, Wintertitel, feste 2,5D-Isometrie, Okkluder-Absenkung, intelligente Wellenrollen. [Notizen](Docs/Release/v1.1.64/NOTIZEN.md)
- **1.1.63:** HUD-Profile, Rollenmarker, gepufferte Fähigkeitseingaben, 1024er-Texturgrenze für Android. [Notizen](Docs/Release/v1.1.63/NOTIZEN.md)
