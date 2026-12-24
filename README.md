Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.67 für Windows und Android (24. Dezember 2026).

# Wiesbaden Survivors 2 · Geburtstagsedition

**Aktuelle Downloads 1.1.67:** **[Windows x64 1.1.67 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.67/WiesbadenSurvivors2-1.1.67-Windows-x64.zip)** · **[Android ARM64 1.1.67 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.67/WiesbadenSurvivors2-1.1.67-Android-arm64.apk)** · [Deutsche Release-Notizen 1.1.67](Docs/Release/v1.1.67/NOTIZEN.md)

**Release 1.1.67 (24. Dezember 2026):** HUD und Kamera sind aufgeräumt, Fusionen zeigen ihre Gewinne, die Kamera folgt fest im Brotato-Stil, und Ö heißt jetzt Denise McKay. Version 1.1.67, Android-Versionscode 84. Der Release-Lauf bestand mit Shipping, Editor, BuildCookRun, Windows-ZIP (427.212.807 Bytes), Android-APK (232.564.659 Bytes), Delta 1.1.65 → 1.1.67 (102.624.684 Bytes) und Update-Simulation (30 Einträge, kein neuer Download nach Neustart). Die Release-Notizen stehen in [Docs/Release/v1.1.67/NOTIZEN.md](Docs/Release/v1.1.67/NOTIZEN.md).

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia, Sebastian und das Wiesbadener Team verteidigen sieben Schauplätze. Spiele allein, im LAN oder online per Direkt-IP, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet. Der Quellstand baut mit **Unreal Engine 5.9.0**.

## Screenshots

### Entwickler

![Entwickler: sebbos chaotiKKK game studios präsentiert](Docs/screenshots/entwickler.jpg)

### Titlescreen

![Titlescreen 1.1.67 mit Wintermotiv](Docs/screenshots/titlescreen.jpg)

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

Weitere Einzelbilder: [Orbit 09](Docs/screenshots/sebbo_orbit_09.jpg). Alle Aufnahmen stammen aus dem Quellstand 1.1.67 (1280×720 für Entwickler, Titel und Charakterauswahl; 1920×1080 für Shop und Bosskampf).

## Was ist neu in 1.1.67

- **Kopfgeld und Elite-Badges entfernt:** kein Kopfgeld-Panel, keine Elite-Aura, keine KOPFGELD/ELITE-Markierungen und keine Kopfgeldjagd. Der Wellenauftrag „Ohne Treffer" bleibt.
- **Wellenzeit doppelt so groß in Rot**, sobald die Welle läuft.
- **Lebensleiste über dem Spieler** wie in World of Warcraft mit Name, Balken und Prozentwert.
- **Fusiongewinne sichtbar:** Bei der Waffe oben links stehen die Gewinne einer Fusion (Schaden, Element-Effekt, Brand, Verlangsamung, Betäubung, Rüstungsdurchschlag) als eigene Zeile mit Umbruch; derselbe Text erscheint im Fusionstext.
- **Kamera fest im Brotato-Stil:** feste Höhe, fester Abstand, fester Winkel; kein Zoom, keine Boss-Rahmung, kein Schub und kein Wackeln.
- **Kein gelber Flowkreis** um den Spieler; Flow-Anzeige und Mechanik bleiben.
- **Nichtbosse markieren ihre Angriffe nicht mehr auf dem Boden.** Bossangriffe und Spawn-Warnungen bleiben.
- **Lauf- und Idle-Bewegung für statische Helden** (David) in Arena und Vorschau.
- **Ö heißt jetzt Denise McKay**, farbige Air-Force-Technikerin; ihre Waffen heißen „Denises Signature".
- **Version:** 1.1.67, Android-Versionscode 84; das Windows-Delta 1.1.65 → 1.1.67 ist 102.624.684 Bytes groß.

## Wertvollste nächste Verbesserungen (nach Nutzen sortiert)

Die Rangfolge mischt eigene Vorschläge und Auftragspunkte; alle Punkte wurden in 1.1.67 umgesetzt, die kurze Begründung nennt den Nutzen.

| Rang | Verbesserung | Begründung | Status |
| --- | --- | --- | --- |
| 1 | Fusiongewinne direkt bei der Waffe und im Fusionstext anzeigen | Fusion ist die zentrale Build-Entscheidung; vorher war unklar, was eine Fusion konkret bringt. | umgesetzt |
| 2 | Kamera fest im Brotato-Stil führen (kein Zoom, keine Boss-Rahmung, kein Schub/Wackeln) | Konstanter Abstand und Winkel machen Gegner, Angriffe und Reichweiten in jeder Arena gleich lesbar. | umgesetzt |
| 3 | HUD von Kopfgeld und Elite-Badges befreien | Weniger Anzeigen und Sonderfälle; der Blick bleibt auf Welle, Leben und Waffe. | umgesetzt |
| 4 | Wellenzeit doppelt so groß und rot | Die Restzeit ist die wichtigste Taktentscheidung und war bisher leicht zu übersehen. | umgesetzt |
| 5 | Lebensleiste über dem Spieler (WoW-Stil, mit Name und Prozent) | Eigene und Koop-Lebenswerte sind im Getümmel sofort zu sehen, ohne auf die Ecke zu schauen. | umgesetzt |
| 6 | Bodenmarkierungen nur noch für Bosse | Das Feld bleibt frei von Linien; Bossangriffe heben sich dadurch deutlich ab. | umgesetzt |
| 7 | Gelben Flowkreis entfernen | Der Kreis verdeckte Figuren und Boden; Flow bleibt als Anzeige und Mechanik erhalten. | umgesetzt |
| 8 | Prozedurale Lauf- und Idle-Bewegung für statische Helden | David rutschte vorher ohne Animation; jetzt bewegen sich Arena und Vorschau glaubhaft. | umgesetzt |
| 9 | Ö zu Denise McKay umbauen | Klare, settinggerechte Identität statt Platzhaltername; Daten, Waffen und Texte sind konsistent. | umgesetzt |
| 10 | README mit echten Aufnahmen und 360-Grad-Bossorbit | Neue Spieler sehen Titel, Auswahl, Shop und Boss sofort; der Orbit dokumentiert Sebbo vollständig. | umgesetzt |

**Weitere Ideen für spätere Versionen (noch offen):**

1. **Phasenmarken auf der Bossleiste** (bei 66 % und 33 %): Spieler erkennen Phasenwechsel vorher und planen Ausweichen früher.
2. **Fusionsvorschau im Shop vor dem Kauf** („Vorschau: +X % Schaden, +Y Reichweite"): Die Entscheidung für oder gegen eine Fusion wird noch vor dem Kauf vergleichbar.
3. **Kurzer optionaler Steuerungs-Hinweis nur beim ersten Start**: Weniger HUD-Text im Kampf, ohne dass Neueinsteiger die Tastenbelegung suchen.

## Spielinhalt

- **Sieben Arenen:** Kurpark, Innenstadt, Schlachthof, Forschungslabor, Rheinufer, Warmer Damm und Neroberg-Arena; jede mit eigener Gegnerauswahl und eigenem Boss.
- **21 Helden** mit eigenen Startwaffen und Fähigkeiten, darunter Leonidas, Sylvia, Sebastian, GROXS, David, Baustellen-Petra und Denise McKay.
- **48 Waffen** in fünf Stufen, Fusionen, 44 Items und 24 Werte; der Shop öffnet zwischen den Wellen.
- **Wellen 1–20** mit Bossen in Welle 5, 10, 15 und 20, Wellenauftrag „Ohne Treffer", intelligenten Wellenrollen (Schwarm, Kessel, Belagerung) und Spawn-Warnungen.
- **Modi:** Einzelspieler (Figur und Arena wählen), Endlosmodus, Täglich mit festem Seed, Mehrspieler online per Relay oder LAN, Brandmauer-Mod.
- **Flow und Zugabe:** Perfektes Ausweichen und Flow füllen die Zugabe-Fähigkeit; Anzeige und Mechanik bleiben, der gelbe Kreis ist entfernt.
- **Barrierefreiheit und Komfort:** HUD-Profile VOLL/KOMPAKT/MINIMAL, Hochkontrast, Textskalierung, Beschriftungen, Audio-/Musiklautstärke und Update-Suche im Titelmenü.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk. Für Online-Koop braucht der Host eine erreichbare öffentliche IP und eine Portfreigabe UDP 7777.

Im Titelmenü öffnet **EINZELSPIELER** die Figur- und Arenaauswahl. **MEHRSPIELER · ONLINE / LAN** führt in die Lobby; sobald mindestens zwei Personen verbunden sind, startet der Gastgeber die Partie. **Laden** setzt ein Solospiel ab der letzten Wellenpause fort.

Über **Brandmauer** öffnen Spieler die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Das Spiel prüft Updates automatisch und lädt das passende Windows- oder Android-Paket samt Fortschrittsanzeige herunter.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md).
- Ein vollständiger Release läuft mit `python Tools/release_all.py`: Build, Windows-ZIP, Android-APK mit QR-Alias, Update-Simulation und Upload mit Wiederholung bei Netzfehlern. Alle Assets landen zuerst in einem Draft-Release; erst nach bestandener Prüfung von Vorhandensein, Größe, SHA-256, Prüfsummendateien, APK-v2-Signatur und `releases/latest` wird veröffentlicht.
- **Prüfungen 1.1.67:** Editor- und Shipping-Build erfolgreich; UE-Automation `WS2.` (224 Tests, 0 Fehler) und Python-Tests `Tools/test_*.py` (443 Tests OK, 2 Umgebungs-Skips) sind grün, Ergebnisse in `Build/automation_1.1.67_final2.log` und `Build/unittest_1.1.67_final.log`. Der lokale Release-Lauf bestand Shipping, Editor, BuildCookRun, Windows-ZIP, Android-APK, Delta und Update-Simulation (`Build/release_all_1.1.67_final_local.log`); `git diff --check` sauber.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): `python Tools/check_android_arm64_device.py` prüft physisches ARM64-Gerät, installierte Version `1.1.67` (84), APK-Hash, Kaltstart, Vordergrund und Crash/ANR. Der Gerätecheck auf dem Poco F7 Pro steht aus, weil das Gerät nicht per ADB verbunden ist.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Windows-Relay-Server](Docs/Relay-Server-Windows.md) · [LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Übergabe](HANDOFF.md) · [Mod-Beschreibung](Mods/Brandmauer/README.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

## Lokale Paketprüfsummen

Stand der veröffentlichten `Dist`-Pakete (1.1.67). Delta 1.1.65 → 1.1.67: 102.624.684 Bytes (`WiesbadenSurvivors2-1.1.65-to-1.1.67-Windows-x64-delta.zip`).

<!-- DIST_ARTIFACTS:BEGIN -->
```text
32E838F52FFFE6F4A7C0AB44C2BF3FDB02E9F89A9E27AEA3E75C44005C2A9AE7  427212807  WiesbadenSurvivors2-1.1.67.zip
732A05C60B20B5595279DB18565D07EC5AF24DC649E896EEDAE0D5044AAB65DE   76445845  WiesbadenSurvivors2-1.1.67-debug-symbols.zip
B4C14A0DCED74255CCDD5EBDD686E539ED4A8B5A58126FCEEE374D4CE1A5006A   21828121  WiesbadenSurvivors2-1.1.67-engine-extras.zip
0289FCB9261070F5EF209E135B2ECAB1EEFFE0EF8CB96B929AEDBC54F6DB5C34        319  WiesbadenSurvivors2-1.1.67.sha256
```
<!-- DIST_ARTIFACTS:END -->

## Frühere Releases

- **1.1.66:** Leistungs-Feinschliff: vorgeladene Fluch-Symbole, Haptik-Hotline ohne Trace-Arbeit, opt-in Frame-/Haptik-Aufzeichnung. [Notizen](Docs/Release/v1.1.66/NOTIZEN.md)
- **1.1.65 (veröffentlicht):** GROXS mit Meshy-Modell und Fluch-Bildsymbolen, asynchrone Android-Vibration ohne Treffer-Zeitstopp. [Notizen](Docs/Release/v1.1.65/NOTIZEN.md) · [GitHub-Release 1.1.65](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65)
- **1.1.64:** GROXS-Umbau, Wintertitel, feste 2,5D-Isometrie, Okkluder-Absenkung, intelligente Wellenrollen. [Notizen](Docs/Release/v1.1.64/NOTIZEN.md)
- **1.1.63:** HUD-Profile, Rollenmarker, gepufferte Fähigkeitseingaben, 1024er-Texturgrenze für Android. [Notizen](Docs/Release/v1.1.63/NOTIZEN.md)
