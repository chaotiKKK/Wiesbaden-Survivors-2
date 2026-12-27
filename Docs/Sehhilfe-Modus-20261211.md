# Sehhilfe-Modus – Integrationsstand

In den Spieleinstellungen steht die Sehhilfe als eigene Karte an erster Stelle.
Aktiviert sie, wird die effektive Textgröße in Menüs und HUD auf mindestens
160 Prozent gesetzt, Schrift erhält eine dunkle Kontur, Schaltflächen erhalten
stärkeren Kontrast und die Touch-Schaltflächen werden auf mindestens 130 Prozent
vergrößert. Die lavendelfarbene Fokusmarkierung für Controller-/Tastaturfokus bleibt erhalten.

Der Modus wird unter `[WS2.Interface] LowVision` gespeichert. Er überlagert die
persönlichen Schrift- und Touchgrößen, ändert sie aber nicht: Beim Ausschalten
gelten die persönlichen Werte wieder. Die einzelnen Schriftwerte lassen sich
weiterhin verändern; die Anzeige nennt im aktiven Modus den persönlichen Wert.
„Alle Einstellungen zurücksetzen“ schaltet die Sehhilfe ebenfalls aus.
Farbkorrektur und Spielgrafik werden nicht automatisch verändert.

Der isolierte Automationstest `WS2.Options.LowVision` prüft wirksame Größen,
das Rückschalten und das Lesen der gespeicherten Einstellung aus einer
temporären INI; die vorhandene Rücksetzprüfung erfasst den neuen Schalter.
Kein UE-/Geräteprozess wurde für diesen Arbeitsstand gestartet. Kompilierung,
Automationslauf und praktische Lesbarkeits-/Layoutprüfung auf unterschiedlichen
Windows- und Android-Bildschirmgrößen stehen aus. Vergrößerte Texte können in
festen Anzeigen oder bei kleinen Displays weiterhin abgeschnitten sein; der
Modus garantiert keine bestimmte Sehfähigkeit oder vollständige Barrierefreiheit.
