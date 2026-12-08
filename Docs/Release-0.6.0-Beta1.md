# Wiesbaden Survivors 2 — Testversion 0.6.0-Beta1 (Windows x64 und Android ARM64)

Stand 7. Dezember 2026. Diese Fassung wurde am 7. Dezember 2026 aus dem
aktuellen Arbeitsstand neu gebaut und ersetzt das frühere Paket gleicher
Versionsnummer vom 6. Dezember; neu ist vor allem der Update-Hinweis. Diese Beta
wurde für **Windows x64 und Android ARM64** aus demselben Quellstand gebaut.

## Herunterladen

Die Dateien liegen in `Dist`. Diese Tabelle wird von
`python Tools/package_windows_release.py --check-docs` gegen die echten Dateien
geprüft:

<!-- DIST_ARTIFACTS:BEGIN -->
```text
8C27111A450AB9157C2232255997A8F4450DFBE4BF8F26E2C442F63CB5C65B5E  321644842  WiesbadenSurvivors2-0.6.0-Beta1.zip
4D7A2E22CACB7EAD18D27619DEA09B8E2FC297BE14EEB12ECE5536F7628C7770   73645974  WiesbadenSurvivors2-0.6.0-Beta1-debug-symbols.zip
69D781EA9FE6BA89B3F73519EBE435F6A0BFA77913CE8CBE19F3B37BAF4CA4E6   21828451  WiesbadenSurvivors2-0.6.0-Beta1-engine-extras.zip
3EF1474CA49E2EC2E6FF67E366D2C9B06841B6EAE791F026F85D68AEDF1C3C10        334  WiesbadenSurvivors2-0.6.0-Beta1.sha256
```
<!-- DIST_ARTIFACTS:END -->

Für das Spielen reicht das erste ZIP. Die beiden anderen Archive sind optional:
Debug-Symbole für Absturzberichte und zusätzliche Engine-DLLs. Sie entpacken in
denselben Ordner, ohne die Prüfsummenliste des Hauptpakets zu überschreiben.

### Android ARM64

| Datei | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-0.6.0-Beta1-Android-arm64.apk` | 240.951.077 | `2A8E57A4E4BD1009A4857E6364523AD04C49A4E640A68D56B1BA6E0EB412D88E` |
| `WiesbadenSurvivors2-0.6.0-Beta1-Android-arm64.apk.sha256` | 116 | — |

Die Werte stammen aus `Dist/Android-0.6.0-Beta1/android-package.json` und wurden
mit `aapt2`, `apksigner` und dem ZIP-Abgleich gegen den Android-Cook geprüft; die
Windows-Tabelle oben bleibt das separate Gate von
`python Tools/package_windows_release.py --check-docs`.

Die APK ist für **arm64-v8a** gebaut (minSdk 26, targetSdk 36), trägt die
Paket-ID `de.wiesbadensurvivors.ws2`, den Versionscode 15 und den Anzeigenamen
`0.6.0-Beta1`. Die Gradle-Paketierung erzeugt eine Debug-APK
(`android:debuggable=true`) mit Shipping-Nativcode; sie ist mit dem
Test-/Debug-Zertifikat signiert (APK Signature Scheme v2) und nicht für den Play
Store gedacht. Zum Installieren die APK auf das Gerät kopieren und öffnen oder
`adb install -r <datei>` verwenden. Eine ältere Installation derselben Paket-ID
wird ersetzt; die Signatur muss dafür passen.

## Starten

![Titelmenü aus dem entpackten Paket](Beta-0.6.0-Titelmenu.png)

![Welle 1 im Kurpark aus dem entpackten Paket](Beta-0.6.0-Welle1.png)

1. Das ZIP **vollständig** entpacken (nicht aus dem Archiv heraus starten).
2. `Release-0.6.0-Beta1/Windows/WiesbadenSurvivors2.exe` doppelklicken.
3. Im Titelmenü steht **unten links** `Version 0.6.0-Beta1`.

Windows kann beim ersten Start eine SmartScreen-Warnung zeigen, weil das Paket
nicht signiert ist. Über *Weitere Informationen* → *Trotzdem ausführen* startet
es trotzdem.

### Android

Die APK installieren und **Wiesbaden Survivors 2** öffnen. Im Titelmenü steht
unten links `Version 0.6.0-Beta1`. Das Spiel läuft auf ARM64-Geräten mit Vulkan
oder OpenGL ES 3.2; ein Gerät mit Android 8.0 oder neuer wird vorausgesetzt.

Für LAN-Koop liegen `LAN_Setup.ps1`, `LAN_Play.ps1` und `LAN_README.txt` im
entpackten Ordner. Beide Geräte brauchen dieselbe Version und dasselbe lokale
Netzwerk. Der Ablauf steht in `LAN_README.txt` und in
[LAN_VALIDATION_RUNBOOK.md](LAN_VALIDATION_RUNBOOK.md).

## Was in dieser Beta neu ist

- **Treffergewicht.** Gewöhnliche Kontakte stoppen die Zeit nicht mehr. Krits,
  Kills, Elite-Kills und Boss-Treffer tragen das Gewicht, mit einem Budget, das
  nur einen Stop gleichzeitig zulässt.
- **Kamera-Feedback.** Jeder lokale Treffer am Spieler stößt die Kamera kurz an.
  Gift rüttelt nicht, Kontakt nur gedämpft.
- **HUD-Rückmeldung.** Eingehender Schaden legt einen Wash in der Farbe der
  Schadensquelle über das Bild; unter 32 % Lebenspunkten pulsiert ein dunkelroter
  Rahmen.
- **Wellenrhythmus.** 20 Sekunden in Welle 1, danach je 5 Sekunden mehr, Deckel
  60 Sekunden ab Welle 9, 90 Sekunden in der Schlusswelle. Gegner halten deutlich
  länger, die Gegnerdichte folgt der tatsächlichen Wellenlänge.
- **Bosse aus den Daten.** `Data/bosses.csv` entscheidet: Rheinufer ein Boss,
  Innenstadt zwei, Kurpark bosslos. Der generische Erstboss-Fallback ist entfernt.
- **Koop-Zähigkeit.** Die Boss-Lebenspunkte wachsen mit der Spielerzahl
  (2 Spieler ×1,09, 4 Spieler ×1,27).
- **Händler, Marleen, Waffenmodelle.** Die 44 Händlerbilder, Marleens Figur samt
  Getränkekisten und die eigenen Modelle für Taschenmesser und Kettensäge stecken
  in diesem Windows-Paket. Die Händlerbilder waren bereits in 0.5.5 enthalten;
  neu gegenüber 0.5.5 sind der 5.9-Cook und die inhaltlich geprüfte Ablage.
- **Update-Hinweis.** Ist auf GitHub eine Fassung neuer als 0.6.0-Beta1
  veröffentlicht, zeigt das Titelmenü ein Banner mit **RELEASE ÖFFNEN** und
  **AUSBLENDEN**. Die Prüfung läuft einmal pro Sitzung; schlägt sie fehl, bleibt
  das Spiel unverändert. Zum lokalen Prüfen dient `-ws2updateapi=<URL>` mit
  einem Feed im GitHub-Format, dessen Tag neuer als 0.6.0-Beta1 ist.

## Was bitte getestet werden soll

1. **Titelmenü und Figurenauswahl.** Steht `VERSION 0.6.0-Beta1`? Lassen sich
   Figuren mit ZURÜCK/WEITER durchblättern und zeigt die Vorschau die passende
   Startwaffe? Sollbilder: [Leonidas](Beta-0.6.0-Figurenauswahl-Leonidas.png),
   [Marleen](Beta-0.6.0-Figurenauswahl-Marleen.png) und
   [Kobra](Beta-0.6.0-Figurenauswahl-Kobra.png) aus einer Sitzung mit echten
   Klicks auf ZURÜCK.
2. **Welle 1 im Kurpark.** Kommt der Start zustande, laufen Gegner an, treffen
   Schüsse, erscheinen Abschussmarkierung und Bodenspritzer?
3. **Gefühl der Treffer.** Fühlt sich der Kill-Stopp richtig an, ohne dass das
   Bild klebt? Wackelt die Kamera bei Treffern angemessen?
4. **Händler in der ersten Pause.** Sehen alle vier Karten Bilder und Preise?
   Funktioniert das Vormerken? Sollbilder: [Händler im Kurpark](Beta-0.6.0-Haendler-Kurpark.png)
   und [Händler in der Innenstadt](Beta-0.6.0-Haendler-Innenstadt.png); die
   vollständige Gegenstandsdeckung zeigt der [Itemkatalog](Beta-0.6.0-Itemkatalog-1.png).
5. **Marleen.** Figur wählen und die Getränkekiste werfen: Bogen, Aufprall,
   Klang.
6. **Boss in Welle 5.** Im Kurpark den Kurhaus-Koloss prüfen: Balken, Phasen,
   Angriffe.
7. **LAN-Koop zu zweit.** Über `LAN_README.txt` verbinden, gemeinsam starten,
   prüfen, ob beide eigene Händlerangebote und eigene Materialkassen haben.

Rückmeldungen am besten mit Arena, Welle, Figur und einer kurzen Beschreibung,
was zu sehen war.

## Bekannte Einschränkungen

- Android nur für **arm64-v8a**; x86-Emulatoren und 32-Bit-Geräte werden nicht
  unterstützt.
- Die Android-APK ist mit dem Test-/Debug-Zertifikat signiert und debuggable;
  sie ist kein Play-Store-Build.
- Auf dem Testgerät (POCO F7 Pro, Android 16) wurden Titelmenü, Partie
  einrichten und ein Solo-Start im Kurpark in Welle 1 geprüft. Ein kompletter
  Wellenlauf, LAN-Koop und weitere Geräte stehen noch aus.
- Das Windows-Paket ist nicht signiert; SmartScreen warnt beim ersten Start.
- Der Build verwendet Unreal Engine 5.9.0. Wer den Quellstand selbst baut,
  braucht diese Engine-Version.
- Die Beta ist ein Teststand: Balance, Bosse und Koop sind noch nicht
  abgenommen.

## Technischer Nachweis

- Cook ohne Fehler: `Success - 0 error(s), 0 warning(s)`, keine fehlenden Pakete.
- Alle Pflichtinhalte im Paket: 44 Händlertexturen `T_WS2Shop_*` und
  18 Starter-Waffen-Meshes im `.utoc`, dazu Marleen-, FX- und `L_Arena`-Inhalte.
- Die drei Archive sind byteweise reproduzierbar (`--check-reproducible`).
- Ein Lauf aus dem neu gepackten ZIP (7. Dezember, `Build/beta_060_rebuild_trace.log`)
  startete die Partie in Rheinufer, meldete `RUN START … hero=Leonidas`, die
  Wellenuhr mit 20 s in Welle 1 und 25 s in Welle 2 und drei Händlerangebote
  (67 → 54 Material); keine Fatal- oder Assert-Zeilen, Exit 0.
- Der Update-Hinweis ist im Shipping-Paket: Ein Lauf mit lokalem Feed fragte
  `releases.json` ab (Beleg `Build/beta_060_testbuild_server.log`).
- Android-Cook mit Unreal Engine 5.9: 1260 Pakete, davon 1229 gekocht und 31
  plattformbedingt übersprungen, `Success - 0 error(s), 0 warning(s)`.
- Android-`BuildCookRun` (arm64, Shipping-Nativcode, ETC2): Stage,
  Gradle-Debug-Paketierung, optionale AFS-Teil-APK und Archivierung mit
  `BUILD SUCCESSFUL` und Exit 0.
- Die APK enthält `lib/arm64-v8a/libUnreal.so` und die eingebetteten Cook-Daten
  `assets/main.obb.png`; `.pak`, `.ucas` und `.utoc` darin sind bytegleich mit
  `Saved/StagedBuilds/Android_ETC2`. `aapt2` bestätigt Paket, VersionCode 15,
  VersionName `0.6.0-Beta1`, arm64-v8a und die LAN-Berechtigungen; `apksigner`
  bestätigt die v2-Signatur.
- `python Tools/check_android_release.py` meldet `ANDROID_ARTIFACT_OK` und gleicht
  APK, Sidecar, `android-package.json`, README, HANDOFF und diese Notizen ab.
- Gerätetest: Installation auf dem POCO F7 Pro (Android 16, arm64) mit
  `adb install -r`; Titelmenü mit `Version 0.6.0-Beta1`, Partie-Einrichten und
  Solo-Start im Kurpark, Welle 1, HUD und Gegner ohne Fatal Exception.
- Alle Windows-Bilder unten stammen aus dem am 6. Dezember entpackten
  `WiesbadenSurvivors2-0.6.0-Beta1.zip`; der Lauf vom 7. Dezember oben belegt den
  neu gebauten Stand. Das Titelmenü zeigt `Version 0.6.0-Beta1` unten links, Marleens Getränkekiste
  und die vier Menüpunkte. Das Spielbild zeigt Kurpark, Welle 1, HUD mit
  Leonidas, 15 s Restzeit und 606 FPS.

### Figurenauswahl mit Waffen-Vorschau

![Figurenauswahl Leonidas](Beta-0.6.0-Figurenauswahl-Leonidas.png)

![Figurenauswahl Marleen](Beta-0.6.0-Figurenauswahl-Marleen.png)

![Figurenauswahl Kobra](Beta-0.6.0-Figurenauswahl-Kobra.png)

![Figurenauswahl Sylvia](Beta-0.6.0-Figurenauswahl-Sylvia.png)

Die ersten drei Bilder stammen aus **einer** Partie der am 6. Dezember entpackten Exe
(1600×900). Die Aufnahme beginnt bei Leonidas; danach wurde die Auswahl im
laufenden Prozess **mit zwei echten Mausklicks auf ZURÜCK** (850, 385)
weiterbewegt:

1. Leonidas – Allrounder · Feuerwehr, Startwaffe Löschwasserstrahl.
2. Marleen – Wurfwaffen · Flächenschaden, Startwaffe Getränkekisten.
3. Kobra – Streifenpolizistin · Partnerin, Startwaffe Dienstpistole.

Mit jeder Figur wechseln Porträt, Name, Rolle, Startwaffe und Fähigkeitstext
sichtbar mit. Der Bildschirm zeigt jeweils genau eine Figur; eine Figurenliste
ist dort nicht zu sehen. Der Startzustand kam über den vorhandenen Schalter
`-ws2heropreview=leonidas`, der nur den Ausgangsindex setzt.

In einer zweiten Partie wurde auch **WEITER** (1105, 365) gedrückt: Leonidas →
Sylvia (Alleskönnerin · Darts, viertes Bild). Damit ist ZURÜCK rückwärts (erste
Sitzung) und WEITER vorwärts (zweite Sitzung) belegt; ein Klick in die jeweils
andere Richtung wurde nicht geprüft.

### Händler mit Gegenstandskarten

![Händler im Kurpark](Beta-0.6.0-Haendler-Kurpark.png)

![Händler in der Innenstadt](Beta-0.6.0-Haendler-Innenstadt.png)

![Händler am Rheinufer](Beta-0.6.0-Haendler-Rheinufer.png)

Die Bilder stammen aus `-ws2shopproof=1 -ws2shopmerchantproof`, das den
Händlerbetrieb (nicht den Stufenaufstieg) abwartet und dann festhält. Jede Karte
trägt ihr gerendertes Artwork aus `/Game/Art/Shop/T_WS2Shop_<id>`.

Für die vollständige Abdeckung liefen Händleraufnahmen aus dem am 6. Dezember entpackten
Paket, verteilt über alle sieben Arenen. Jede Aufnahme zeigt vier Karten – eine
Waffe und drei Gegenstände. Die Kartennamen wurden per Windows-OCR gelesen und
gegen `Content/Data/items.json` abgeglichen; danach wurde jeder der 44
Gegenstände am Bild von Hand geprüft. Ergebnis: **alle 44 Gegenstände**
erscheinen mindestens einmal mit sichtbarem Artwork. Die vier Katalogblätter zeigen
je Gegenstand das Karten-Artwork, den Namen, die `id`, das Texturziel und die
Herkunft (Aufnahme und Kartennummer):

![Itemkatalog 1](Beta-0.6.0-Itemkatalog-1.png)

![Itemkatalog 2](Beta-0.6.0-Itemkatalog-2.png)

![Itemkatalog 3](Beta-0.6.0-Itemkatalog-3.png)

![Itemkatalog 4](Beta-0.6.0-Itemkatalog-4.png)

Deckungstabelle (eine Zeile je Gegenstand; `Katalog` nennt Blatt und Zeile im
jeweiligen Bild (S = Katalogblatt, Z = Zeile), `Aufnahme` die Händleraufnahme und Kartennummer):

| id | Name | Katalog | Aufnahme · Karte |
| --- | --- | --- | --- |
| `kaffee` | Kurhaus-Kaffee | S1/Z1 | `#14 · Kurpark` · Karte 2 |
| `turnschuh` | Laufschuhe | S1/Z2 | `#13 · Schlachthof` · Karte 2 |
| `helm` | Feuerwehrhelm | S1/Z3 | `#06 · Schlachthof` · Karte 3 |
| `verband` | Erste-Hilfe-Set | S1/Z4 | `#17 · Labor` · Karte 3 |
| `zielfernrohr` | Zielfernrohr | S1/Z5 | `#04 · Neroberg` · Karte 3 |
| `multitool` | Multitool | S1/Z6 | `#08 · Innenstadt` · Karte 2 |
| `kleeblatt4` | Vierblättriges Kleeblatt | S1/Z7 | `#12 · Warmerdamm` · Karte 3 |
| `handschuh` | Arbeitshandschuhe | S1/Z8 | `#06 · Schlachthof` · Karte 2 |
| `magazin` | Schnellmagazin | S1/Z9 | `#11 · Neroberg` · Karte 3 |
| `pfeffer` | Pfefferspray | S1/Z10 | `#17 · Labor` · Karte 4 |
| `plektrum` | Goldenes Plektrum | S1/Z11 | `#07 · Kurpark` · Karte 4 |
| `rheinstein` | Rheinkiesel | S2/Z1 | `#43 · Innenstadt` · Karte 4 |
| `sprungfeder` | Sprungfeder | S2/Z2 | `#09 · Rheinufer` · Karte 4 |
| `lupe` | Uhrmacherlupe | S2/Z3 | `#08 · Innenstadt` · Karte 3 |
| `drohne` | Wartungsdrohne | S2/Z4 | `#38 · Labor` · Karte 2 |
| `thermo` | Thermoschutz | S2/Z5 | `#01 · Innenstadt` · Karte 2 |
| `sanikoffer` | Sanitätskoffer | S2/Z6 | `#56 · Kurpark` · Karte 2 |
| `kompressor` | Kompressor | S2/Z7 | `#02 · Rheinufer` · Karte 4 |
| `stachel` | Stachelpanzer | S2/Z8 | `#06 · Schlachthof` · Karte 4 |
| `parfum` | Nerobergluft | S2/Z9 | `#13 · Schlachthof` · Karte 4 |
| `bounce` | Gummibeschichtung | S2/Z10 | `#19 · Warmerdamm` · Karte 3 |
| `pierce` | Wolframkern | S2/Z11 | `#03 · Labor` · Karte 2 |
| `reaktor` | Mini-Reaktor | S3/Z1 | `#00 · Kurpark` · Karte 4 |
| `adrenalin` | Adrenalinpumpe | S3/Z2 | `#29 · Innenstadt` · Karte 4 |
| `brille` | Analysebrille | S3/Z3 | `#00 · Kurpark` · Karte 2 |
| `exo` | Exo-Skelett | S3/Z4 | `#02 · Rheinufer` · Karte 2 |
| `vampir` | Blutkonserve | S3/Z5 | `#01 · Innenstadt` · Karte 4 |
| `quantum` | Quantenkondensator | S3/Z6 | `#27 · Schlachthof` · Karte 2 |
| `phasenweste` | Phasenweste | S3/Z7 | `#16 · Rheinufer` · Karte 4 |
| `goldkurhaus` | Kurhaus-Goldbarren | S3/Z8 | `#04 · Neroberg` · Karte 4 |
| `sturmgewicht` | Sturmgewicht | S3/Z9 | `#15 · Innenstadt` · Karte 3 |
| `serverfarm` | Serverfarm | S3/Z10 | `#03 · Labor` · Karte 4 |
| `halbgott` | Halbgott-Fragment | S3/Z11 | `#13 · Schlachthof` · Karte 3 |
| `herzensglut` | Herzensglut | S4/Z1 | `#15 · Innenstadt` · Karte 4 |
| `sirene` | Ewige Sirene | S4/Z2 | `#14 · Kurpark` · Karte 3 |
| `bollwerkplatte` | Bollwerkplatte | S4/Z3 | `#23 · Rheinufer` · Karte 4 |
| `supernova` | Supernova-Kern | S4/Z4 | `#16 · Rheinufer` · Karte 2 |
| `zeitschleife` | Zeitschleife | S4/Z5 | `#01 · Innenstadt` · Karte 3 |
| `c_gier` | Fluch der Gier | S4/Z6 | `#10 · Labor` · Karte 4 |
| `c_raserei` | Fluch der Raserei | S4/Z7 | `#32 · Neroberg` · Karte 4 |
| `c_zorn` | Fluch des Zorns | S4/Z8 | `#11 · Neroberg` · Karte 2 |
| `c_stille` | Fluch der Stille | S4/Z9 | `#47 · Warmerdamm` · Karte 4 |
| `c_eisen` | Fluch des Eisens | S4/Z10 | `#45 · Labor` · Karte 3 |
| `c_echo` | Fluch des Echos | S4/Z11 | `#12 · Warmerdamm` · Karte 2 |

Die Aufnahmen selbst bleiben außerhalb des Pakets; jede Zeile nennt ihre
Aufnahme und Kartennummer, und das angegebene Katalogblatt zeigt denselben
Kartenausschnitt.

### Widmungsstreifen im Titelmenü

![Titelmenü in 1920x1080](Beta-0.6.0-Titelmenu-1920.png)

Der Streifen am unteren Rand ist ein **animiertes Laufband mit Fade-Maske**, kein
Beschnitt. `SWS2BirthdayTicker` zeichnet den Text zentriert in einer 46 px hohen
Fläche (`Y = (Höhe - Texthöhe) / 2 + 2`) und blendet links und rechts je 48 px
per Verlauf aus. Pixelmessung an frischen Aufnahmen
(`Tools/measure_title_ticker.py`): bei 1600×900 reichen die
Buchstaben bis Zeile 895, darunter bleiben 4 px; bei 1920×1080 bis Zeile 1076,
darunter 3 px. Die Unterlängen von „gewidmet“, „Sylvia“ und „Majewski“ sind in
beiden Auflösungen vollständig. Bei 1600×900 liegt die Schrift nur deshalb so
tief, weil das Band am Fensterrand endet; abgeschnitten wird nichts.

Die Figurenauswahl hat **keinen** Widmungsstreifen. Der am unteren Rand
angeschnittene Text ist der LAN-Hinweis („Runde mit LAN SUCHEN oder geben“);
er endet sichtbar an der Fensterkante. Weitere Aussagen über diesen Bereich
macht diese Doku nicht.
