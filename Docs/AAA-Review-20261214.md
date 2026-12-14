# Studio-Review 1.1.25: Spielgefühl und Politur (14. Dezember 2026)

Blick eines erfahrenen Entwicklerteams auf den Stand 1.1.24. Grundlage sind
der Quelltext, die vorhandenen Tests und die Dokumente im Repo. Es gibt keine
Sichtprüfung auf echter Hardware in diesem Schritt, deshalb steht bei jedem
Punkt, ob er belegt ist.

## Was schon gut ist

- Kameraführung nutzt zeitunabhängige Glättung (`1 - exp(-rate * dt)`).
  Das Gefühl bleibt bei 30 und bei 144 Bildern gleich.
- Körperdrehung läuft über `FMath::FixedTurn` mit begrenzter Zeit. Kein
  Überschwingen, keine Bildratenabhängigkeit.
- Diagonale Eingabe wird auf Länge 1 normalisiert. Kein schnellerer
  Diagonalmarsch.
- Trefferfeedback ist getrennt: Hit-Stop, Kamerastoß, Trefferblitz,
  lokaler Filter im Koop.
- LAN hat eine eigene Prüfkette: Hostverlust, Reconnect, Adresswechsel.

## Gefunden und in 1.1.25 behoben

### 1. Ausweichen verschluckte Eingaben (aus der Codex-Sitzung)

Ein Druck kurz vor Ende der Abklingzeit ging verloren. Jetzt wird ein Druck
bis 120 ms vor dem Freiwerden angenommen, beim Freiwerden ausgelöst und nutzt
die aktuellste Stick-Richtung. Pause, Chat, Shop und Niederlage verwerfen den
Druck. Beleg: `WS2.Movement.BufferedEvadeAndLanInput`.

### 2. LAN-Bewegung war bildratenabhängig (aus der Codex-Sitzung)

Richtungswechsel gingen nur im Takt der Auffrischung raus. Jetzt geht jede
Änderung sofort raus und wiederholt sich einmal. Bei ruhiger Bewegung sind es
höchstens 20 Auffrischungen pro Sekunde, ein stehender Spieler sendet nichts.

### 3. Viele Instanzen pro Bild neu aufgebaut (aus der Codex-Sitzung)

Gegnerkörper, Bodenschatten, Projektile und Waffeneffekte wurden einzeln an
Unreal übergeben. Jetzt laufen sie in Gruppen, und bei wechselnder Anzahl
ändert sich nur das Ende der Gruppe. Das senkt die Arbeit pro Bild bei
großen Wellen.

### 4. Waffentakt konnte Nachholschüsse auslösen (aus der Codex-Sitzung)

Ein verspätetes Bild gab mehrere Schüsse auf einmal ab. Jetzt läuft der Takt
über `WS2WeaponCadence` und ein verspätetes Bild löst keinen Nachholschuss
aus. Beleg: `WS2.Combat.WeaponCadence`.

### 5. Ein langes Bild konnte den Spieler durch die Wand schieben (neu)

`ApplyMovementStep` rechnete den ganzen Bildschritt in einem Zug und prüfte die
Arenagrenze nur einmal. Bei einem Ruck von 200 ms sprang der Spieler weit und
konnte in einer Ecke aus der Arena rutschen. Der Schritt läuft jetzt in
Scheiben von höchstens 50 ms, jede Scheibe wird an der Grenze aufgelöst. Die
Strecke bleibt gleich, ein Ruck verliert also kein Tempo. Beleg:
`WS2.Movement.HitchSafety`.

### 6. Solo-Lauf lief im Hintergrund weiter (neu)

Wer das Fenster verlor, spielte weiter und starb. Ein laufender Solo-Lauf
öffnet jetzt das Pausenmenü, sobald das Fenster in den Hintergrund geht, und
spielt weiter, sobald es zurückkommt. Eine selbst geöffnete Pause bleibt
unangetastet, im LAN pausiert nichts, weil der Host die Welt führt. Beleg:
`WS2.Menu.FocusLossPause`.

## Empfohlen, aber nicht in 1.1.25

- **Sichtprüfung und Bildzeitmessung.** Alle Änderungen sind rechnerisch
  belegt, aber nicht auf einem echten Bild gemessen. Ohne Messung keine
  Aussage zur Bildrate.
- **Trefferfeedback für Android.** Haptik beim Schuss und beim Treffer fehlt.
  Das braucht eine Prüfung auf einem echten Gerät.
- **Steuerung für schwache Rechner.** Eine Option, die Effektdichte senkt,
  fehlt. Sie würde Bildzeit sparen, ohne das Spiel zu ändern.
- **Barrierefreiheit.** Ein Schalter für weniger Kamerabewegung fehlt. Der
  Sehhilfe-Modus deckt Größe und Kontrast ab, nicht Bewegung.
- **Online-Spiel.** Nicht enthalten. Die LAN-Kette ist belastbar, aber
  Internet-Matchmaking braucht EOS mit Anmeldung und Sitzungssuche.
- **Zwei echte Geräte im LAN.** Der Proof läuft mit zwei Prozessen auf einem
  Rechner. Ein Test mit zwei Rechnern und einem Android-Gerät steht aus.

## Was dieses Review nicht ist

Keine Messung, kein Playtest mit Menschen, keine Prüfung der Kunst auf einem
Bildschirm. Die Punkte oben sind aus Quelltext, Tests und Dokumenten
abgeleitet.
