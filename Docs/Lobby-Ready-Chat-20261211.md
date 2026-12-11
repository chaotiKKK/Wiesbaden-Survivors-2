# LAN-Lobby: Ready und Chat – Integrationsstand

Ausgangspunkt ist 1.1.18 (`e13691b`); die Chat-Änderungen stammen aus
`D:/WS2-Lobby-20261210` und wurden für diesen Stand übernommen und ergänzt.

- Jeder Spieler kann seine Bereitschaft über einen fokussierbaren Button
  setzen oder zurücknehmen. Der eigene PlayerController sendet den Wunsch an
  den Server; der Server prüft laufende Lobby und Pawn und repliziert den
  Status über den jeweiligen PlayerState. Die Startprüfung läuft auf dem Host
  und verlangt mindestens zwei verbundene Spieler und die Bereitschaft jedes
  Controllers einschließlich des Hosts. Spieler ohne Pawn blockieren den Start.
- Die Liste zeigt Status pro Figur; Formular und Chat-Popup passen ihre Breite
  an den Viewport an. Der Ready-Button ist der anfängliche Tastatur-/Controller-
  Fokus. Die Liste und das Menü sind weiterhin scrollbar.
- Der Listenserver speichert bis zu 64 Chatzeilen im Host-Controller und
  spielt diese bei einem späteren Beitritt erneut an den neuen Controller aus.
  Der Zeitpunkt ist dabei die lokale Empfangszeit, kein originaler Zeitstempel.
  Es gibt keine sitzungsübergreifende Speicherung. Ratebegrenzte Eingaben bleiben
  im Chatfenster und in der Lobby erhalten; eine oben lesende Person wird bei
  neuen Nachrichten nicht absichtlich ans Ende gescrollt.
- Der bestehende Lobby-Proof setzt die Ready-Schalter nun vor dem Hoststart.

`git diff --check` und 84 Python-Werkzeugtests (`Tools.test_lan_tools`)
bestanden. Es wurde kein Unreal-Prozess gestartet: Kompilierung, die UE-
Automationstests, visueller Touch-/Controller-Test und der echte LAN-Test
für Ready, Wiederbeitritt und Chat-Historie stehen noch aus. Der Replay-Weg
setzt einen Listenserver mit lokalem Host-Controller voraus. Für die spätere
Veröffentlichung die Integration gemeinsam mit Brandmauer erneut prüfen.
