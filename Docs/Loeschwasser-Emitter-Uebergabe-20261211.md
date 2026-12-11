# Löschwasser: Gameplay- und Darstellungsursprung

## Belegt

- Ein normaler Waffendruckimpuls berechnet `Nozzle` mit
  `GetWeaponEmitterWorld`. Derselbe in Arena-Koordinaten umgerechnete Start
  wird für die Deckungsprüfung in `SustainWaterHose` und danach für
  `DamageLine` verwendet. Die Löschwasser-Fähigkeit verwendet denselben Weg.
- Die Darstellung ersetzt den Start, sofern verfügbar, durch die Düse des
  gerade sichtbaren Waffenmodells. Anschließend wird die sichtbare Linie
  separat an örtlicher Deckung gekürzt. Dadurch können unterschiedliche
  Ursprünge prinzipiell unterschiedliche Linien nahe einer Deckungskante
  ergeben. Eine tatsächlich falsche Trefferentscheidung ist bisher nicht
  belegt.
- Solo-Windows-Lauf `D:/WS2-Hose-Proof-20261211/events-3.log`: In 619 nach
  Frame-ID gepaarten Abtastungen lag der sichtbare Strahlstart zur nach
  Bonenfinalisierung sichtbaren Düse im Median und 95%-Quantil bei 0 uu,
  maximal bei 2,415 uu. Alle 619 verwendeten die sichtbare Düse. Der Lauf
  belegte keine Android- oder Mehrspieler-Darstellung.
- Der Abstand zwischen dem *zuletzt gespeicherten* Gameplay-Start und der
  jeweils aktuellen Darstellung lag im Median bei 27,768 uu und maximal bei
  88,644 uu (3D). Diese Werte mischen Zeit-/Animationsversatz und mögliche
  räumliche Abweichung und sind keine Messung beim selben Druckimpuls.

## Nächster deterministischer Prüflauf

Der zusätzliche Diagnosepatch schreibt unter `-ws2hoseanchortrace` und
`-ws2trace=<Datei>` für jeden serverseitigen Druckimpuls `HOSE ALIGN PULSE`
mit Frame, Spielzeit, Start, Ende und Deckung. `HOSE ALIGN DRAW` enthält
zusätzlich XY-Abstand sowie gespeicherte Impulszeit und Alter des Samples;
auch sehr frische Samples werden ungeachtet des Vier-Frame-Rasters erfasst.
Der Patch ist ausschließlich ein Nicht-Shipping-Trace und ändert weder
Treffer noch Effekte. Er wurde noch nicht gebaut oder ausgeführt.

1. Nach den UE-/Prozess-/Speicherchecks denselben kurzen Windowslauf mit
   dem Trace wiederholen und pro Spieler den ersten Draw eines Pulses anhand
   Zeit und Frame verbinden. XY-Abstand gesondert auswerten, weil Treffer und
   Deckung in 2D simuliert werden; 3D-Abstand allein ist dafür ungeeignet.
2. Einen tatsächlichen Messfall in einem isolierten Test mit unbewegtem
   Charakter und richtungswechselndem Charakter nachstellen. Eine Deckung
   dicht an einer Strahlkante platzieren. Serverseitigen Deckungsendpunkt und
   Schaden sowie gerenderten Endpunkt beim *selben* Impuls vergleichen. Erst
   ein unterschiedlicher Treffer/Endpunkt belegt eine praktische Abweichung.
3. Danach denselben Vorgang als Windows-Host und Android-Client prüfen,
   einschließlich verzögerter Replikation und gleichzeitig aktiver Zweitwaffe.

Eine Änderung am Gameplay-Ursprung, dem lokalen visuellen Clipping oder der
Tickreihenfolge wäre vor diesen Belegen spekulativ. Die Messdaten und das
Ergebnis gehören in die spätere Release-Übergabe.
