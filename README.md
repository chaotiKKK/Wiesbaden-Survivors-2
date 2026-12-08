# Wiesbaden Survivors 2 · Geburtstagsedition

**1.1.1 ist als lokale Windows- und Android-Testversion gebaut.** Leonidas' Wasserstrahl hat abgestuften Druck, und die ersten Koop-Wellen bringen mehr Gegner. Brandmauer ist im Hauptmenü verfügbar. Die Übergabe enthält die Paketlinks und Testnachweise. [Mod-Beschreibung](Mods/Brandmauer/README.md) · [Übergabe](HANDOFF.md)

**Vorherige Testversion: [0.6.0-Beta1 für Windows x64 und Android ARM64](Docs/Release-0.6.0-Beta1.md)** — Windows-Datei `Dist/WiesbadenSurvivors2-0.6.0-Beta1.zip`, Android-APK `Dist/WiesbadenSurvivors2-0.6.0-Beta1-Android-arm64.apk`; Anleitung, Prüfsummen und bekannte Einschränkungen stehen in den Release-Notizen.

**Eigenständige Mod-Ausgabe [1.0.0-Brandmauer](Docs/Release-1.0.0-Brandmauer.md):** Windows `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (347.116.028 Bytes, SHA-256 `60f43d00…022d`) · Android-APK 260.810.348 Bytes, SHA-256 `e738700d…7694` · Titelscreen-Vorschau `Mods/Brandmauer/Preview/title.png` (1600×900) und `title_1920.png` (1920×1080). Die frühere Windows-Zwischenfassung `-r3` ist überholt. Nicht in den veröffentlichten Paketen `-r2`/`-r4` enthalten sind spielbare Mod-Figuren (AfD-Guy, CDU-Mann, BSW), ein eigener Brandmauer-Eintrag im Hauptmenü und ein LAN-/Koop-Einstieg im Mod-Titel. Die Release-Notizen beschreiben die Eigenschaften dieser veröffentlichten Pakete.

Letzte öffentliche Family-&-Friends-Beta: **[Windows 0.5.5](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.5/WiesbadenSurvivors2-0.5.5-Windows-x64.zip)** · **[Android 0.5.5](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.5/WiesbadenSurvivors2-0.5.5-Android-arm64.apk)** · [Release-Seite](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.5)

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia und Sebastian verteidigen mit dem Wiesbadener Team sieben Schauplätze. Spiele allein oder im LAN-Koop, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet. Der aktuelle Quellstand baut mit **Unreal Engine 5.9.0**.

Leonidas hält Gegner mit dem Löschwasserstrahl auf Abstand. Sylvia wirft zwölf Darts einzeln und lädt 1,5 Sekunden nach. Ihr Bullseye bündelt alle zwölf auf ein Ziel. Sebastian setzt seine IT-Ausrüstung, Tesla-Angriffe und den Phasen-Dash ein. Neue Gegnerwellen kündigen sich an mehreren Flanken an. Die Deckung sitzt am Arenarand.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk.

Diese Beschreibung gilt für das Basisspiel: Im Titelmenü öffnet **Spiel starten** die Figurenauswahl. Wer **LAN eröffnen** wählt, wartet in der Lobby auf Mitspieler. Sobald mindestens zwei Personen verbunden sind, kann der Gastgeber **Partie starten** wählen. **Laden** setzt ein Solospiel ab der zuletzt gespeicherten Wellenpause fort. Im Spiel öffnet **Menü** die Optionen und die Befehle zum Zurückkehren oder Beenden. In den Optionen lassen sich Schriftgröße, Lautstärke, Farbkorrektur, Kameraeffekte und Tastenbelegung einstellen.

Im Entwicklungsstand 1.1.0 öffnen Spieler über **Brandmauer** die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Beide Titel nutzen denselben Update-Download für das jeweilige Plattformpaket.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die Wiederherstellung der UE-5.9-Umgebung und die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md); `python Tools/check_ue59_build_env.py` prüft die Voraussetzungen read-only.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): Testmittel, Testplan für ein ARM64-Telefon, Cloud- und ARM-Host-Fallback sowie die Restgrenze. `python Tools/check_android_arm64_device.py` prüft read-only, ob ein echtes ARM64-Ziel angeschlossen ist.
- Der lokale Paketbau verwendet `python Tools/package_lan_pair.py --out <neuer Zielordner>`. Das Skript erstellt und überprüft das Windows-ZIP und die signierte Android-APK aus demselben Quellstand.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Ergebnisse zur LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Aktuelle Übergabe](HANDOFF.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

### Testversion 0.6.0-Beta1 (Windows und Android)

Testanleitung, Änderungen und bekannte Einschränkungen stehen in
[Docs/Release-0.6.0-Beta1.md](Docs/Release-0.6.0-Beta1.md). Die Dateien liegen in
`Dist`:

<!-- DIST_ARTIFACTS:BEGIN -->
```text
8C27111A450AB9157C2232255997A8F4450DFBE4BF8F26E2C442F63CB5C65B5E  321644842  WiesbadenSurvivors2-0.6.0-Beta1.zip
4D7A2E22CACB7EAD18D27619DEA09B8E2FC297BE14EEB12ECE5536F7628C7770   73645974  WiesbadenSurvivors2-0.6.0-Beta1-debug-symbols.zip
69D781EA9FE6BA89B3F73519EBE435F6A0BFA77913CE8CBE19F3B37BAF4CA4E6   21828451  WiesbadenSurvivors2-0.6.0-Beta1-engine-extras.zip
3EF1474CA49E2EC2E6FF67E366D2C9B06841B6EAE791F026F85D68AEDF1C3C10        334  WiesbadenSurvivors2-0.6.0-Beta1.sha256
```
<!-- DIST_ARTIFACTS:END -->

Die Android-APK für ARM64 liegt zusätzlich als
`Dist/WiesbadenSurvivors2-0.6.0-Beta1-Android-arm64.apk` bereit (240.951.077
Bytes, SHA-256 `2A8E57A4E4BD1009A4857E6364523AD04C49A4E640A68D56B1BA6E0EB412D88E`).
Die gleichnamige `.sha256`-Datei enthält dieselbe Prüfsumme. Die APK entstand aus
demselben Quellstand wie das Windows-Paket, aber mit einem eigenen Android-Cook; Installationshinweise und die
Geräteprüfung stehen in den Release-Notizen. Die APK ist eine Debug-APK mit
Shipping-Nativcode.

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
