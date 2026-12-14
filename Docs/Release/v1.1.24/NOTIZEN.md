# Wiesbaden Survivors 2 – Version 1.1.24

**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.24/WiesbadenSurvivors2-1.1.24-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.24/WiesbadenSurvivors2-1.1.24-Android-arm64.apk)**

## Änderungen

- Das Titelmenü zeigt ein neu erzeugtes Wiesbaden-Panorama mit ruhiger Fläche
  für die Navigation. Eingebrannte UFOs, Laser und das frühere rechteckige
  Himmels-Inset entfallen. Drei bewegte 3D-UFOs liegen über dem Bild; nur das
  zentrale Schiff feuert einen schlanken, auf die Stadt ausgerichteten Strahl.
- Waffen behalten pro Ausrüstungsplatz ihre letzte Schussrichtung. Bewegung des
  Charakters und Ausrichtung der Waffen werden getrennt geführt.
- Der optionale Mutator „Waffenfusion“ kombiniert kompatible Waffen zu neuen
  Varianten. Fünf neue fusionierte Waffenmodelle werden mit Slotdarstellung,
  Speichern und Netzwerkzustand verbunden.
- Sylvias Dartpfeile behalten Ziel und Flugdistanz bis zum Einschlag.
- Die Darstellung der Löschwasser-Mündung wird an den tatsächlichen
  Bewegungsvektor gekoppelt.
- Die Updateprüfung läuft automatisch; das passende Windows- oder Android-
  Paket wird mit Fortschrittsanzeige heruntergeladen. Die manuelle Schaltfläche
  „Nach Updates suchen“ entfällt.

Die kompakte Charakterauswahl, bebilderte Spielhilfe, dezenten Markierungen,
Teilen und grundlegenden LAN-Lobby-Änderungen aus früheren Arbeitszweigen sind
bereits im Stand 1.1.23 enthalten.

## Noch nicht enthalten

- Internetweite Spielliste und Online-Host/Beitritt sind nicht enthalten. Die
  Version nutzt weiterhin LAN. EOS-Anmeldung, Produktkonfiguration,
  Online-Lobby-/Sitzungssuche und P2P-Verbindung fehlen.
- Zwei-PC-LAN-Abnahme, physischer Android-LAN-Test, menschlicher
  Mehrspieler-/Balance-Playtest und Android-Updateinstallation aus dem Spiel
  wurden nicht durchgeführt.
- Eine Sichtabnahme des Titelmenüs und ein UE-5.9-GitHub-Actions-Lauf fehlen.
  Der bestehende Workflow erwartet noch einen selbstgehosteten
  `unreal-5.8`-Runner.

## Prüfstatus

Der lokale UE-5.9-Kandidat wurde gebaut; er ist noch nicht committed oder
veröffentlicht.

- UE-5.9-Umgebungscheck, Editor- und Windows-Shipping-Build sowie
  Windows BuildCookRun: bestanden.
- Android ARM64 Shipping/APK-Build und Paketverifikation: bestanden.
- Gezielte Unreal-Automation: Titelvorschau, Waffenfusion, Sylvia-Dartflug,
  Waffenbewegung und Mündungsbewegung bestanden.
- Python-Werkzeugtests: 78 Fusion-/Release-Tests sowie 123 LAN-, Android-
  Update- und Asset-Pipeline-Tests bestanden.
- Windows-Update-Ablauf gegen lokalen Testfeed: isolierte Wiederholung
  bestanden, einschließlich Download, SHA-256-Prüfung, Windows/Android-
  Paketpaar, Entpackinstallation und Neustart ohne erneuten Download. Das
  Prüfwerkzeug verwendet nun `-UserDir`; das Testpaket blieb unter dem
  Prüfverzeichnis auf `F:`.
- Gepackter LAN-Proof mit zwei getrennten Windows-Prozessen auf der echten
  lokalen LAN-Adresse `192.168.1.100`: bestanden. Discovery, Join, beidseitige
  Bewegung, geteilter Zustand, Level- und Wellenfortschritt sowie sauberer
  Abbruch waren erfolgreich. Der erste Lauf beendete sich, bevor beide Seiten
  einen gemeinsamen Zustand in Welle 4 protokolliert hatten; der unveränderte
  Proof bestand mit 90 Sekunden Prüfzeit. Bericht `Saved/WS2/packaged_mp_proof.json`.
- Windows- und Android-Pakete: `F:\WS2-Release-1.1.24-20261214`.
  Windows ZIP: 449.542.820 Bytes, SHA-256
  `208c7c48e69f15d43f0016627f9bb69ae0fbb76f3f790062bc46d32d891ad830`.
  Android APK: 292.511.875 Bytes, SHA-256
  `90a70898496e9bd151421ade262ed1c1fff12bfb19c5ffa7c9f191a93b2da685`.
  Das Android-Paket ist ARM64/ETC2, Version-Code 41, Paketkennung
  `de.wiesbadensurvivors.ws2`.

Die Paketprüfung verglich die endgültigen Windows- und Android-Cooks anhand
aller 77 Spieldatendateien. Der Windows-Release-ZIP wurde zusätzlich gegen sein
Staging, alle inneren Manifeste und die äußere Prüfsumme geprüft.

Diese lokalen Prüfungen belegen keinen echten Internet-Mehrspieler-,
Zwei-PC-LAN-, Poco-, visuellen oder menschlichen Balance-Test und keinen
erfolgreichen GitHub-Actions-Lauf. Der Release steht noch aus, bis Commit, Tag,
Push und Upload/Prüfung auf GitHub abgeschlossen sind.
