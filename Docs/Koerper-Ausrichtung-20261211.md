# Bewegungsrichtung und Waffenziel

Der bisherige Körper nutzte dieselbe `ResolveWeaponFacing`-Richtung wie die
automatisch zielende Waffe. Zielwechsel konnten deshalb auch die ganze Figur
drehen, selbst während sie stillstand oder in eine andere Richtung lief.

Der Körper folgt nun einer eigenen Richtung aus der tatsächlich zurückgelegten
Weltbewegung nach Kollisionsauflösung, einschließlich Ausweichen. Ein Versuch,
gegen eine Wand zu laufen, überschreibt die letzte Bewegungsrichtung nicht.
Der Körper dreht sich visuell mit begrenzter Geschwindigkeit und hält bei
Stillstand die letzte Richtung. Eingaben, Laufgeschwindigkeit und Trefferlogik
bleiben unverändert. Der lokal steuernde Spieler nutzt seine bereits vorhandene
Bewegungsvorhersage; der Server repliziert seine tatsächliche Bewegungsrichtung
an andere Beobachter. Der eigene angenommene Ausweichimpuls kommt aus dem
serverbestätigten Ausweich-Cue.

Die sichtbare Waffe nutzt weiter ihre unabhängige Ziel- und Angriffsausrichtung;
der sichtbare Handpunkt folgt dem Körper. Für Gameplay-Emitter wird der bisher
zielgerichtete stabile Rig-Transform getrennt weitergeführt, damit die visuelle
Körperdrehung die Projektilbahn nicht absichtlich mitdreht. Bei stark seitlicher
oder rückwärtiger Zielrichtung kann die vorhandene Arm-Animation ohne separates
Aim-Offset/IK den Griff nicht vollständig natürlich verbinden; dies braucht
eine Sichtprüfung und gegebenenfalls spätere Animationsarbeit.

`WS2.Movement.BodyFacing` prüft Stillstand, Zielunabhängigkeit, geglätteten
Richtungswechsel, blockierte Bewegung und die Replikationsbedingung. Die
bestehende Rig-Prüfung wurde um die Stabilität des Emitterursprungs ergänzt.
Kein Unreal-Build oder Testlauf wurde für diesen Arbeitsstand gestartet. Echte
Host-/Client-, Controller-, Touch-, Nahkampf- und Fernkampf-Sichtprüfungen stehen
noch aus; Netzwerktest und Ziel-/Emittervergleich im kompilierten Spiel sind vor
einem Release erforderlich.
