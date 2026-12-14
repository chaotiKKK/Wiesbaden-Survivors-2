# Titelszene: Wiesbaden-Panorama mit 3D-Invasion

## Stand 14. Dezember 2026

Das Hintergrundbild `Content/Data/BirthdaySkyline_Marleen.png` wurde mit
Meshy neu erzeugt und hat 1536 × 864 Pixel. Es zeigt Wiesbaden im stürmischen
Abendlicht mit Neroberg, Marktkirche, Kurhaus und dem Team. Die Figuren und
Stadt sind Teil der stilisierten, 3D-gerendert wirkenden Illustration; die
Datei ist keine echte Echtzeit-3D-Stadt. Der Himmel links bleibt für die
Menüführung ruhig und frei. Auf der Bildplatte sind keine UFOs und keine
Angriffsstrahlen mehr eingebrannt.

Die lokale Slate-Vorschau ergänzt das Motiv um drei echte 3D-Meshes
`SM_InvaderSaucer`. Das zuvor separate rechteckige Himmels-Inset ist entfernt.
Ein einzelner schmaler Strahl geht vom zentralen UFO zur Stadt; die zwei
kleineren Schiffe schießen nicht. Das zentrale Schiff wurde nach der ersten
Sichtprüfung tiefer gesetzt, damit es vollständig im Bild bleibt und der Strahl
an seiner Unterseite ansetzt. Schiffbewegung, Wolkenebenen, Funken und
Strahlstärke laufen analytisch und schließen nach 24 Sekunden.

## Sicht- und Build-Nachweis

UE 5.9 BuildCookRun für Windows bestand. Der Vorschau-Build liegt unter
`F:\WS2-TitleScreen-Preview-20261214\Release-1.1.24\Windows`. Weil die PNG als
externe Laufzeitdatei gelesen wird, wurde sie für die Sichtprüfung zusätzlich
nach `WiesbadenSurvivors2/Content/Data` im Stage kopiert. Zwei sichtbare
Aufnahmen bestätigten das neue Wiesbaden-Motiv, vollständig sichtbare
animierte UFOs und den ausgerichteten Angriff. Die Vorschau läuft unter
`F:\WS2-TitleScreen-Preview-20261214\UserData2`.

Das ist nur der Windows-Vorschaubuild, kein Release-Paket. Android wurde nach
dieser Änderung nicht neu gebaut und auf keinem Gerät visuell geprüft. Vor
einem plattformübergreifenden Release müssen die Laufzeit-PNG in beiden Paketen
enthalten und der Android-Titelbildschirm geprüft werden. Der frühere Hinweis
über ein noch unkompiliertes, rechteckiges Inset gilt nicht mehr.
