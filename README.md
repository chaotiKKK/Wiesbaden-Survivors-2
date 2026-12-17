Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.35 für Windows und Android.

# Wiesbaden Survivors 2 · Geburtstagsedition

**[Windows x64 1.1.35 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.35/WiesbadenSurvivors2-1.1.35-Windows-x64.zip)** · **[Android ARM64 1.1.35 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.35/WiesbadenSurvivors2-1.1.35-Android-arm64.apk)** · [Deutsche Release-Notizen](Docs/Release/v1.1.35/NOTIZEN.md)

Die gemeinsame Family-&-Friends-Fassung hat Bodenwarnungen für den Fernkampf,
schlankere Waffeneffekte und automatische Updateprüfung mit passendem Download.
Version 1.1.35 ist ein Hotfix auf 1.1.34: Gegner werden nicht mehr durch
Spielerbewegung verschoben oder seitlich um den Spieler verteilt; die
Spielfigur wird weiter an ihnen gebremst und gleitet an ihnen entlang. Die
automatische Zielsuche prüft die Sichtlinie, hält Ziele mit Hysterese stabil
und bindet Dart-Salven an das Ziel; ohne gültiges Ziel fällt kein Schuss. Im
Shop steigt der Reroll-Preis pro Spieler und Shop um 50 %, höchstens bis 500
Material; der Preis steht vor dem Klick fest. Titelbildschirm, UI-Design und
Jasmin/Henry aus 1.1.34 bleiben enthalten. Details und Prüfsummen stehen in den
[Release-Notizen](Docs/Release/v1.1.35/NOTIZEN.md).
[Mod-Beschreibung](Mods/Brandmauer/README.md) · [Übergabe](HANDOFF.md)

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia und Sebastian verteidigen mit dem Wiesbadener Team sieben Schauplätze. Spiele allein, im LAN oder online per Direkt-IP, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet. Der aktuelle Quellstand baut mit **Unreal Engine 5.9.0**.

Leonidas hält Gegner mit dem Löschwasserstrahl auf Abstand. Sylvia wirft zwölf Darts einzeln und lädt 1,5 Sekunden nach. Ihr Bullseye bündelt alle zwölf auf ein Ziel. Sebastian setzt seine IT-Ausrüstung, Tesla-Angriffe und den Phasen-Dash ein. Neue Gegnerwellen kündigen sich an mehreren Flanken an. Die Deckung sitzt am Arenarand.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte dieselbe Version und dasselbe lokale Netzwerk. Für Online-Koop braucht der Host eine erreichbare öffentliche IP und eine Portfreigabe UDP 7777.

Diese Beschreibung gilt für das Basisspiel: Im Titelmenü öffnet **Spiel starten** die Figurenauswahl. Wer **Mehrspieler** wählt, wartet in der Lobby auf Mitspieler. Sobald mindestens zwei Personen verbunden sind, kann der Gastgeber **Partie starten** wählen. **Laden** setzt ein Solospiel ab der zuletzt gespeicherten Wellenpause fort. Im Spiel öffnet **Menü** die Optionen und die Befehle zum Zurückkehren oder Beenden. In den Optionen lassen sich Schriftgröße, Lautstärke, Farbkorrektur, Kameraeffekte und Tastenbelegung einstellen.

Über **Brandmauer** öffnen Spieler die Wahlchronik und den Einsatz mit Solo- und LAN-Auswahl. Die Einzelspielstände des Modus liegen in eigenen Slots. Das Spiel prüft Updates automatisch und lädt das passende Windows- oder Android-Paket samt Fortschrittsanzeige herunter.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.9.0** (`WiesbadenSurvivors2.uproject` → `EngineAssociation 5.9`). Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der Windows-Build entsteht mit `python Tools/release_build.py --version <version>`; liegt die Engine nicht unter `Program Files`, zeigt `UE_ROOT` oder `--ue-root` darauf. Gepackt wird mit `python Tools/package_windows_release.py --release-dir <staging> --version <version>`. Die Wiederherstellung der UE-5.9-Umgebung und die reproduzierbaren Shipping-Schritte stehen in [Docs/BUILD-UE59.md](Docs/BUILD-UE59.md); `python Tools/check_ue59_build_env.py` prüft die Voraussetzungen read-only.
- Ein vollständiger Release läuft mit `python Tools/release_all.py`: Build, Windows-ZIP, Android-APK, Update-Simulation, Upload mit Wiederholung bei Netzfehlern und danach die Prüfung von Größe und SHA-256 über die GitHub-API. `python Tools/release_all.py --version <version> --verify-only` prüft ein veröffentlichtes Release ohne Änderung.
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): Testmittel, Testplan für ein ARM64-Telefon, Cloud- und ARM-Host-Fallback sowie die Restgrenze. `python Tools/check_android_arm64_device.py` prüft read-only, ob ein echtes ARM64-Ziel angeschlossen ist.
- Der lokale Paketbau verwendet `python Tools/package_lan_pair.py --out <neuer Zielordner>`. Das Skript erstellt und überprüft das Windows-ZIP und die signierte Android-APK aus demselben Quellstand.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Ergebnisse zur LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Aktuelle Übergabe](HANDOFF.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

### Release 1.1.35 (Windows und Android)

Die Windows-Archive in `Dist` sind der 1.1.35-Hotfix-Stand mit dem
Gegner-Schiebe-Fix, der neuen Auto-Zielsuche und den gestaffelten
Shop-Reroll-Preisen. Änderungen, Downloadlinks und bekannte Einschränkungen
stehen in den [Release-Notizen](Docs/Release/v1.1.35/NOTIZEN.md):

<!-- DIST_ARTIFACTS:BEGIN -->
```text
D3A6449FBEE89AAFBA56D5E9E3FBB969CB75EF04BE9741C69982A6F6C4922AC0  454761237  WiesbadenSurvivors2-1.1.35.zip
66AD426B93DFED7821A7D64CE5812368EA107249A5F13D958FE87A0589EDBE1E   75483947  WiesbadenSurvivors2-1.1.35-debug-symbols.zip
FDB9B98779749C649E4072CA673DFBDA84DC1FA32D12BD5D2EB58519BA991C1E   21828121  WiesbadenSurvivors2-1.1.35-engine-extras.zip
A9E6900BC6105CD4057699F9FF1925E4A6B3B6953434AA3B0636D8EE602869A1        319  WiesbadenSurvivors2-1.1.35.sha256
```
<!-- DIST_ARTIFACTS:END -->

Die Android-ARM64-APK für 1.1.35 wird separat als
`WiesbadenSurvivors2-1.1.35-Android-arm64.apk` veröffentlicht. Ihre Prüfsumme
ist `44B500EC609FBEAD817EB748FBDE634EB1936BD3AD3390DB92BAE804E438F89`
(297.852.871 Bytes, Versionscode 52, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36). Sie ist gebaut und verifiziert, aber für 1.1.35 nicht
auf einem Gerät geprüft; weitere Angaben stehen in den Release-Notizen.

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
