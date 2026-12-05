**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Android-arm64.apk)** · [SHA-256-Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/SHA256SUMS.txt)


## Geburtstagsedition · Version 0.5.2

Alles Gute zum Geburtstag, Sylvia! Diese Edition ist dir gewidmet. Über Wiesbaden greifen fliegende Untertassen an. Leonidas, Sylvia, Sebastian und das Team stellen sich ihnen zwischen Kurpark, Warmem Damm und Rheinufer entgegen.

### Das ist neu seit 0.5.0

- **Gemeinsam aufsteigen:** Jeder Spieler wählt seine kostenlosen Charakterwerte selbst aus – auch wenn in einer Welle mehrere Stufen erreicht werden. Danach folgt ein eigener Händler für Waffen und Gegenstände. Jeder kauft und meldet sich selbst fertig; das Material bleibt eine gemeinsame Kasse.
- **LAN-Wartelobby:** Wer eine LAN-Partie eröffnet, wartet zunächst in der Lobby. Sobald mindestens ein Mitspieler beigetreten ist, startet der Gastgeber die Runde.
- **Flüssigere Figuren und mehr Wucht:** Lauf-, Angriffs- und Ausweichbewegungen werden ineinander überblendet. Größere Gegnergruppen, zusätzliche Treffer und facettierte Bruchstücke sollen die Kämpfe lebendiger machen.
- **Material zum Wellenende:** Nach einer erfolgreich abgeschlossenen regulären Welle oder Bosswelle werden noch nicht eingesammelte Materialstücke der gemeinsamen Kasse gutgeschrieben – auch wenn sie während der Welle bereits vom Boden verschwunden sind. Wiederholtes Aufräumen vergibt keine zusätzlichen Erfahrungspunkte oder Abschüsse.
- **Warmer Damm:** Der Arenaboden nutzt eine aufbereitete Grastextur aus einer hochauflösenden CC0-Quelle. Quellenangaben und Lizenz sind im Projekt dokumentiert.
- **Titelmenü:** Die vier Hauptaktionen tragen neue, mit Meshy gestaltete Rahmen in Petrol und Türkis. Die Beschriftung bleibt separat und gut lesbar.
- **Größere mobile Statistik:** Breitere Karten und größere Schrift machen die Statistikübersicht besser lesbar. Die eingestellte Schriftgröße wird berücksichtigt; die Gruppenliste erscheint ab zwei Spielern. Der Menüknopf wurde weiter nach unten versetzt.
- **Mehr Deutsch:** Beschriftungen für Statistik, Händler, LAN-Lobby und Waffen wurden weiter eingedeutscht.

### Das Wiesbadener Team

**Leonidas** ist acht Jahre alt, hat lange blonde Haare und hält die Gegner mit seinem Löschwasserstrahl auf Abstand. **Sylvia** weiß alles, kann alles und wirft zwölf Dartpfeile, bevor sie nachlädt. Mit ihrem Bullseye schickt sie alle zwölf gleichzeitig ins Ziel. **Sebastian**, der ITler, setzt auf Tesla-Angriffe und seinen Phasenstoß. **Ranger** ergänzt das Team mit seinem Scharfschützengewehr.

Titelmenü und Arenabilder stammen aus dem Windows-Download dieser Version. Die vier Arenabilder zeigen kontrollierte Kampfszenen. Die Blender-Aufnahme darunter zeigt die vier eingesetzten Figuren aus der Nähe.

![Titelmenü mit Wiesbadener Skyline und Geburtstagswidmung](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/titel.png)

![Leonidas, Sylvia, Sebastian und Ranger als 3D-Modelle in Blender](https://raw.githubusercontent.com/chaotiKKK/Wiesbaden-Survivors-2/v0.5.0/Docs/Release/v0.5.0/figuren.jpg)

| **Leonidas · Kurpark** | **Sylvia · Warmer Damm** |
| --- | --- |
| ![Leonidas mit Löschwasser im Kurpark, Version 0.5.2](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/leonidas-kurpark.png) | ![Sylvia mit Darts am Warmen Damm, Version 0.5.2](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/sylvia-warmerdamm.png) |

| **Sebastian · Innenstadt** | **Ranger · Rheinufer** |
| --- | --- |
| ![Sebastian mit Tesla-Ausrüstung in der Innenstadt, Version 0.5.2](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/sebastian-innenstadt.png) | ![Ranger mit Scharfschützengewehr am Rheinufer, Version 0.5.2](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/ranger-rheinufer.png) |

### Installation und LAN

- **Windows:** Das ZIP vollständig entpacken und `Windows\WiesbadenSurvivors2.exe` starten. Die LAN-Hilfe liegt im entpackten Ordner.
- **Android:** Die APK auf einem passenden ARM64-Gerät öffnen und installieren.
- **Zusammen spielen:** Beide Geräte benötigen dieselbe Spielversion und eine Verbindung zum selben lokalen Netzwerk. Eine Person eröffnet die Wartelobby; die andere sucht sie im LAN oder tritt über die lokale IPv4-Adresse bei. Sind mindestens zwei Spieler in der Lobby, startet der Gastgeber die Partie.

### Getestet

Gebaut mit Unreal Engine 5.8.3. Ein Poco F7 Pro eröffnete die Wartelobby und startete die Partie nach dem Beitritt eines Windows-PCs über WLAN. Auf dem Poco wurden kostenlose Stufenbelohnungen, ein Kauf im separaten Händler und „Fertig“ bis zur zweiten Welle geprüft. Ein zusätzlicher Test auf einem PC belegte außerdem die unabhängigen Belohnungen und Einkäufe beider Spieler. Tests mit Windows als Gastgeber und mit zwei physischen Windows-PCs stehen für 0.5.2 noch aus.

Auf Android kann bei 135 % Schriftgröße ein zusammengesetztes Wort in einer Belohnungskarte ungünstig umbrechen. Nach der eigenen Wahl bleiben die Karten deaktiviert, bis die anderen Spieler gewählt haben. Ein ausdrücklicher Wartehinweis fehlt in dieser Version.
