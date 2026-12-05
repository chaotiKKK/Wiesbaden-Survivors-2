# Wiesbaden Survivors 2 · Geburtstagsedition

**[Für Windows herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Windows-x64.zip)** · **[Für Android herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Android-arm64.apk)** · [Release mit Screenshots](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.2)

Fliegende Untertassen greifen Wiesbaden an. Leonidas, Sylvia und Sebastian verteidigen mit dem Wiesbadener Team sieben Schauplätze. Spiele allein oder im LAN-Koop, überlebe 20 Wellen und rüste dich in den Pausen aus. Die Geburtstagsedition ist **Sylvia Majewski alias SAM84** gewidmet und wurde mit **Unreal Engine 5.8.3** gebaut.

Leonidas hält Gegner mit dem Löschwasserstrahl auf Abstand. Sylvia wirft zwölf Darts einzeln und lädt 1,5 Sekunden nach. Ihr Bullseye bündelt alle zwölf auf ein Ziel. Sebastian setzt seine IT-Ausrüstung, Tesla-Angriffe und den Phasen-Dash ein. Neue Gegnerwellen kündigen sich an mehreren Flanken an. Die Deckung sitzt am Arenarand.

## Starten und gemeinsam spielen

Unter Windows das ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Unter Android die APK auf einem ARM64-Gerät mit Vulkan oder OpenGL ES 3.2 installieren. Für LAN-Koop brauchen beide Geräte Version 0.5.2 und dasselbe lokale Netzwerk.

Im Titelmenü öffnet **Spiel starten** die Figurenauswahl. Wer **LAN eröffnen** wählt, wartet in der Lobby auf Mitspieler. Sobald mindestens zwei Personen verbunden sind, kann der Gastgeber **Partie starten** wählen. **Laden** setzt ein Solospiel ab der zuletzt gespeicherten Wellenpause fort. Im Spiel öffnet **Menü** die Optionen und die Befehle zum Zurückkehren oder Beenden. In den Optionen lassen sich Schriftgröße, Lautstärke, Farbkorrektur, Kameraeffekte und Tastenbelegung einstellen.

## Entwicklung und Tests

- Das Projekt läuft mit **Unreal Engine 5.8.3**. Windows benötigt die C++-Werkzeuge von Visual Studio 2022. Für Android braucht der Paketbau ein von Unreal unterstütztes SDK, NDK und JDK.
- Der lokale Paketbau verwendet `python Tools/package_lan_pair.py --out <neuer Zielordner>`. Das Skript erstellt und überprüft das Windows-ZIP und die signierte Android-APK aus demselben Quellstand.
- [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md) · [Ergebnisse zur LAN-Stabilität](Docs/LAN_RESILIENCE_RESULTS.md) · [Aktuelle Übergabe](HANDOFF.md)
- [Historische Build- und Testprotokolle der Version 0.2.0](Docs/Release/v0.2.0/TECHNISCHES-ARCHIV.md)

### Windows-Firewall für LAN

`LAN_Setup.ps1` liegt im entpackten ZIP. Der Helfer richtet die Regel für den tatsächlichen Spielpfad und das lokale Subnetz mit Administratorrechten ein. Mit `LAN_Setup.ps1 -CheckOnly` lässt sich die Konfiguration überprüfen. Wer in denselben Ordner aktualisiert und denselben Pfad zur Spiel-EXE beibehält, kann die vorhandene Regel weiterverwenden.

### Historische Windows-Artefakte 0.2.0

<!-- DIST_ARTIFACTS:BEGIN -->
```text
B005F9ED38FCA1AF627720F073D017B98C2820B7E1CCAC023117148B26D20B73  210144923  WiesbadenSurvivors2-0.2.0-LevelUpProof.zip
A878C94E97494DF30D2DA51B2AD8A4A2BC1818682B36E0EF9B4CD24940B6EB4C   62987813  WiesbadenSurvivors2-0.2.0-LevelUpProof-debug-symbols.zip
417D36D7FAE2567E000C6D9432E94858DA02E7529322C7FFE4ACB8195BBC1063   21818369  WiesbadenSurvivors2-0.2.0-LevelUpProof-engine-extras.zip
168DB4FD6D279D797732CC22DD6E2065503EF35D56640F0C26B5B26B88DBBCC3        355  WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256
```
<!-- DIST_ARTIFACTS:END -->
