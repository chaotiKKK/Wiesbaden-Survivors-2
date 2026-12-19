Wiesbaden Survivors 2 · Family-&-Friends-Beta 1.1.47 für Windows und Android (veröffentlicht am 18. Dezember 2026).

# Wiesbaden Survivors 2 · Geburtstagsedition

**Zuletzt veröffentlichte Downloads:** **[Windows x64 1.1.47 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.47/WiesbadenSurvivors2-1.1.47-Windows-x64.zip)** · **[Android ARM64 1.1.47 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.47/WiesbadenSurvivors2-1.1.47-Android-arm64.apk)** · [Deutsche Release-Notizen 1.1.47](Docs/Release/v1.1.47/NOTIZEN.md)

**Release-Kandidat 1.1.48 (in Vorbereitung, nicht veröffentlicht):** Der Kandidat enthält den UE-5.9-Tag-Workflow, die Draft-first-Veröffentlichung mit vollständiger Paket-, Prüfsummen- und APK-Signaturprüfung sowie den stabilen QR-APK-Alias. Am Spiel selbst ändert sich gegenüber 1.1.47 nichts. [Release-Notizen 1.1.48](Docs/Release/v1.1.48/NOTIZEN.md) · [Docs/Release-1.1.48.md](Docs/Release-1.1.48.md). Pakete, Tag und Veröffentlichung stehen noch aus.

Die gemeinsame Family-&-Friends-Fassung bringt in 1.1.47 die vollständige
Audio-/Musikabdeckung mit Lautstärkeregelung, Barrierefreiheit mit eigenem
Hochkontrast, Textskalierung und Beschriftungen sowie die ohne zweites Gerät
prüfbare LAN-Beitritts-UX. Alle Punkte aus 1.1.46 bleiben enthalten, darunter
aufgeräumter Solo-Einstieg, Arena-Auswahl und Touch-Hinweis
`Stick / Steuerkreuz`. Geräteabhängige Punkte (LAN mit zwei echten Geräten,
Leistung/Thermik, In-App-Update am Telefon, hörbare Abnahme und
Sichtprüfung am Gerät) bleiben ausdrücklich offen. Details und Prüfsummen
stehen in den [Release-Notizen 1.1.47](Docs/Release/v1.1.47/NOTIZEN.md) und im
[GitHub-Release 1.1.47](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.47).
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
- [Android-ARM64-Abnahme](Docs/Android-ARM64-Abnahme.md): Testmittel, Testplan für ein ARM64-Telefon, Cloud- und ARM-Host-Fallback sowie die Restgrenze. `python Tools/check_android_arm64_device.py` prüft read-only, ob ein echtes ARM64-Ziel angeschlossen ist.
- Der lokale Paketbau verwendet `python Tools/package_lan_pair.py --out <neuer Zielordner>`. Das Skript erstellt und überprüft das Windows-ZIP und die signierte Android-APK aus demselben Quellstand.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Windows-Relay-Server](Docs/Relay-Server-Windows.md) · [Ergebnisse zur LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Aktuelle Übergabe](HANDOFF.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

### Release 1.1.47 (Windows und Android, veröffentlicht)

Die Windows-Archive in `Dist` sind der 1.1.47-Stand mit vollständiger
Audio-/Musikabdeckung und Lautstärkeregelung, Barrierefreiheit (Hochkontrast,
Textskalierung, Beschriftungen, Touch-Ziele) und LAN-Beitritts-UX. Änderungen,
Prüfungen und die verbleibenden geräteabhängigen Punkte stehen in den
[Release-Notizen 1.1.47](Docs/Release/v1.1.47/NOTIZEN.md) und
[Docs/Release-1.1.47.md](Docs/Release-1.1.47.md). Der Stand ist am
18. Dezember 2026 auf GitHub veröffentlicht:

<!-- DIST_ARTIFACTS:BEGIN -->
```text
65E25A23F0738BD2CAFA79F3F88D62C30695CA00D3AB049C18834502DBAD55C3  479370428  WiesbadenSurvivors2-1.1.47.zip
EC5F0415B990E6555228A0DD39ADA5994ADA94EB2EAE59ACED6D6CEFA31B97E1   75706674  WiesbadenSurvivors2-1.1.47-debug-symbols.zip
27D47717F1613471E5313E524BB517AE834F77F30E141547EC3A35021F8D1831   21828121  WiesbadenSurvivors2-1.1.47-engine-extras.zip
C672475735C5789B0ECEA219E0519AD2CFD3A2B9F850F02D5C68D28C0DF33E02        319  WiesbadenSurvivors2-1.1.47.sha256
```
<!-- DIST_ARTIFACTS:END -->

Die Android-ARM64-APK für 1.1.47 liegt als
`WiesbadenSurvivors2-1.1.47-Android-arm64.apk` bereit. Ihre Prüfsumme ist
`29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F` (323.178.899
Bytes, Versionscode 64, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36). Ein neuer Geräte- oder Sichtprüfungslauf am Telefon war zu
1.1.47 nicht möglich (kein entsperrtes ARM64-Gerät angeschlossen); die neuen
Menüs, Kontraste und LAN-Texte sind durch Automation und Python-Gates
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
