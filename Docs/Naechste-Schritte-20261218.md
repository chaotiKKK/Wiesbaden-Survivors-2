# Nächste Verbesserungen und Release-Themen (18. Dezember 2026)

Grundlage: veröffentlichter Stand 1.1.45, Quelltext, automatisierte Tests,
Dokumente und eine echte Geräteprüfung der 1.1.45-APK auf dem angeschlossenen
ARM64-Telefon (Modell `24117RK2CG`, Android 17, 3200×1440, Adreno/Vulkan).
Bewertet wurde nach Spielerwirkung, Häufigkeit, belegter Lücke sowie Aufwand
und Risiko. Die Punkte 1 und 2 sind in 1.1.46 umgesetzt; die übrigen Punkte
sind als nächste Runde geordnet.

## Rangfolge

### 1. Solo-Einstieg und Touch-Ersteindruck (P0, in 1.1.46 umgesetzt)

- **Befund:** Ein Tipp auf `EINZELSPIELER` öffnete auf dem Telefon den
  Koop-Bildschirm `PARTIE EINRICHTEN` mit `ONLINE / LAN KOOP · 2 BIS 4
  SPIELER`, `Team-Bonus` und der kompletten Host-/Relay-/LAN-Anleitung. Der
  Startknopf lag hinter diesem Text und war erst nach Scrollen erreichbar.
  In der ersten Spielwelle nannte die Karte `ERSTE SCHRITTE` auf dem Telefon
  `BEWEGUNG · W A S D` statt der Touch-Bedienung.
- **Warum zuerst:** Jeder neue Solo-Spieler trifft das sofort, auf dem Telefon
  ist der Einstieg dadurch unnötig lang und missverständlich. Die Änderung ist
  klein, rein in UI-Texten und Sichtbarkeit, ohne Eingriff in Kampf oder
  Balance.
- **In 1.1.46:** Der Solo-Bildschirm heißt `EINZELSPIELER` mit Untertitel
  `FIGUR UND ARENA WÄHLEN`, zeigt keinen Team-Bonus und keine Netzwerk-Hilfe
  mehr; übrig bleiben Rekord, Arena-Hinweis und Startknopf. Touch-Padding ist
  kompakter. Die Erste-Schritte-Karte nennt auf Touch-Geräten
  `Stick / Steuerkreuz`.

### 2. Arena-Auswahl für freigeschaltete Arenen (P1, in 1.1.46 umgesetzt)

- **Befund:** `Content/Data/arenas.json` enthält sieben Arenen mit
  Freischaltstufen 1 bis 4. Die Lobby zeigte aber nur die automatisch gewählte
  Arena als nicht anklickbaren Text; selbst bei `Alle Arenen freigeschaltet`
  ließ sich nicht wechseln. Der bisherige Menü-UI-Test erwartete sogar noch
  einen Arena-Wechselknopf.
- **Warum jetzt:** Die Arena prägt Layout, Gegneraufstellung und Atmosphäre
  einer Runde. Freigeschaltete Arenen anzubieten macht den Fortschritt
  sichtbar und nutzbar, ohne neue Assets oder neue Regeln.
- **In 1.1.46:** `WS2ArenaProgression::CollectUnlockedArenas` liefert nur
  Arenen bis zum Profil-Level, `NextArenaIndex` schaltet zyklisch weiter.
  Die Arena-Zeile ist ein Knopf; die empfohlene Arena bleibt vorausgewählt,
  die nächste Arena und der Profil-Fortschritt bleiben sichtbar. Bei nur einer
  freigeschalteten Arena bleibt der Knopf deaktiviert. Koop-Hosts wählen die
  Arena vor dem Öffnen der Runde; Gäste übernehmen sie wie bisher.

### 3. LAN-Abnahme mit zwei echten Geräten (P1, offen)

- **Befund:** Alle LAN-Beweise laufen mit zwei Prozessen auf einem Rechner
  über Loopback; der LAN-Kick ist so belegt, ein echter Windows-Host mit
  Android-Gast fehlt weiterhin.
- **Warum als Nächstes:** Koop ist ein Kernversprechen der Beta. Firewall,
  WLAN-Suche, Einladungscode und Reconnect auf zwei Geräten sind die größte
  verbleibende Unsicherheit.
- **Nächster Schritt:** Windows-Host und Telefon-Gast im selben WLAN, zwei
  Wellen spielen, Lobby/Kick/Reconnect und Spawn-Synchronität mit Logs auf
  beiden Geräten sichern.

### 4. Leistung, Bildrate und Wärme auf echter Hardware (P1, teilweise offen)

- **Befund:** Der belastbare Benchmark (220 Gegner, vier Stufen) lief nur auf
  der RTX-5070-Laptop-GPU. Das Telefon startete 1.1.45 und spielte eine
  Solo-Runde ohne Absturz, aber ohne Messreihe über mehrere Wellen.
- **Warum wichtig:** Auto-Qualität soll 60 FPS halten; auf Telefonen hängen
  Bildrate, Wärme und Akku direkt von der Startstufe und Effektdichte ab.
- **Nächster Schritt:** `gfxinfo`/Frame-Zeiten und Temperatur über drei Wellen
  auf dem Telefon messen, Auto-Qualität und Startstufe prüfen und bei Bedarf
  die mobile Startstufe senken.

### 5. Hörbare Audio-Abnahme und Mix (P2, offen)

- **Befund:** 106 Audio-Trigger mit realem Ausgabegerät sind belegt, aber
  keine Lautstärke- und Balanceprüfung auf Telefonlautsprecher, Laptop oder
  Kopfhörern.
- **Warum danach:** Audio ist kein Startblocker, aber Musik-/Effekt-Verhältnis
  und Sprachverständlichkeit entscheiden über den Eindruck auf dem Telefon.
- **Nächster Schritt:** Kurzer Testlauf auf beiden Geräten mit Musik, Effekten
  und Menütönen; gemessene Pegel dokumentieren und nur bei Bedarf anpassen.

### 6. Barrierefreiheit mit echtem Finger und Farbsehschwäche (P2, offen)

- **Befund:** HUD-Größe 80–140 %, Linkshänder-Touch, „Weniger Blitzen“ und
  feste Statusformen sind logisch und offscreen belegt, aber nicht mit echtem
  Finger und nicht mit Farbsehschwäche-Simulation geprüft.
- **Nächster Schritt:** Linkshänder- und 140-%-HUD-Lauf auf dem Telefon,
  Kontrast- und Blitzprüfung im Gefecht.

### 7. In-App-Update auf physischem Gerät (P2, offen)

- **Befund:** Das APK-Upgrade per `adb install -r` von 1.1.44 auf 1.1.45
  funktionierte und der Spielstand blieb erhalten. Der In-App-Download und
  die Installation über den Update-Banner sind auf dem Telefon nicht
  durchgespielt; die Update-Simulation deckt Logik und Desktop ab.
- **Nächster Schritt:** Update-Suche und Download auf dem Gerät auslösen,
  Fortschritt, Wiederaufnahme und Neustart prüfen.

### 8. Neue Inhalte (P3, zurückgestellt)

- Weitere Arenen, Waffen oder Bosse sind erst sinnvoll, wenn die Punkte 3–6
  auf echten Geräten belegt sind. Die bestehenden sieben Arenen, 48 Waffen und
  Bossphasen bieten genug Umfang; die Lücke liegt derzeit in Abnahme und
  Bedienung, nicht in der Inhaltsmenge.

## Umsetzung in 1.1.46

- Version 1.1.46, Android-Versionscode 63.
- Solo-Einstieg bereinigt, Arena-Auswahl wiederhergestellt, Touch-Hinweis
  korrigiert.
- Keine Änderung an Waffen, Gegnern, Wellenkurven oder Binär-Assets.
- Belege: [Docs/Android-Geraetepruefung-1.1.46.md](Android-Geraetepruefung-1.1.46.md)
  und [Docs/Release-1.1.46.md](Release-1.1.46.md).
- **Gerätestand:** Auf dem physischen ARM64-Telefon wurde die 1.1.45-APK mit
  den drei Befunden gesichtet. Die 1.1.46-APK wurde darüber installiert
  (Versionscode 63), gestartet und lief als Vordergrundprozess mit
  Adreno-Initialisierung und ohne Absturz. Die Sichtprüfung der neuen Menüs
  auf dem Telefon war beim Veröffentlichungszeitpunkt wegen aktivem
  Sperrbildschirm nicht möglich und bleibt für den Nutzer offen.
