# Wiesbaden Survivors 2 · 1.1.47 (Windows und Android)

Stand 18. Dezember 2026. 1.1.47 schließt die voll implementierbaren
P1-Punkte ab: vollständige Audio-/Musikabdeckung mit Lautstärkeregelung,
Barrierefreiheit mit eigenem Hochkontrast, Textskalierung und Beschriftungen
sowie die ohne zweites Gerät prüfbare LAN-Beitritts-UX. Version 1.1.47,
Android-Versionscode 64.

## Das ist neu

- **Audio komplett.** Der Perfect-Evade-Ton hatte im modernen Mixer keine
  Klangerzeugung und blieb stumm; er nutzt jetzt einen eigenen Klang mit drei
  Varianten. Nach Sieg oder Niederlage läuft im Ergebnisbildschirm eigene
  Musik (`Hauptmenue_Abend_ueber_Wiesbaden`) statt Stille. Ein neuer
  Abdeckungstest prüft alle 74 SFX-Klänge, alle sechs Menütöne und alle sieben
  Musikdateien auf vorhandene, hörbare und unterscheidbare Aufnahmen.
- **Lautstärke.** Gesamt-, Musik- und Effektregler zeigen ihren Prozentwert
  jetzt auch als zugängliche Beschriftung und speichern jede Änderung sofort.
  Der Musik-Regler spielt eine Vorschau mit der Musiklautstärke, die anderen
  Regler nutzen den Auswahlton. `MUSIK AN/AUS` bleibt getrennt von den
  Effekten; die Audio-Erklärung im Optionsbildschirm nennt Schritte und
  Vorschau.
- **Barrierefreiheit.** Neuer eigener Schalter `KONTRAST · HOCH` verstärkt
  Schaltflächen, Karten, Rahmen und Textkonturen unabhängig vom
  Sehhilfe-Modus; der Sehhilfe-Modus aktiviert ihn automatisch. Schriftgröße
  (90–135 %, mit Sehhilfe 160 %), HUD-Größe (80–140 %) und alle
  Lesbarkeitsoptionen werden beim Zurücksetzen vollständig erneuert.
  Musik-, Bewegungs- und die wichtigsten Lobby-Schaltflächen haben
  zugängliche Beschriftungen; die kleinsten Touch-Felder bleiben über 48
  logischen Pixeln, der Shop-Knopf über 64.
- **LAN-Beitritt.** Gefundene LAN-Runden zeigen den aufgelösten Arena-Namen
  statt der rohen Kennung, einen Live-Host-Zähler und während der Suche
  `SUCHE LÄUFT …` mit gesperrtem Knopf. Leere oder nur aus Leerzeichen
  bestehende Eingaben werden mit klarer Meldung und Hinweiston abgefangen.
  Eigenes LAN-Zugangspaar aus Code und Adresse steht direkt unter dem
  Beitrittsfeld; Einladungscode, IP und Relay-Code haben einen Hinweistext
  und auf Touch größere Innenabstände. Fehlermeldungen der LAN-Suche nutzen
  korrekte Umlaute.
- **Erhalten aus 1.1.46:** aufgeräumter Solo-Einstieg ohne Netzwerktexte,
  Arena-Auswahl für alle freigeschalteten Arenen und Touch-Hinweis
  `Stick / Steuerkreuz` statt `WASD`. Keine neuen Binär-Assets; Waffen,
  Gegner und Wellenkurven bleiben unverändert.

## Prüfungen

- Automation `Automation RunTests WS2`: **161/161 `Success`**, 0 `Fail`, Exit 0
  (`Build/automation_1.1.47.log`), inklusive `WS2.Audio.FullCoverage`,
  `WS2.Audio.VolumeMix`, `WS2.Audio.RecordedMusicAssets`, erweitertem
  `WS2.Options.LowVision` und den erweiterten LAN-Regeltests in
  `WS2.Network.Lobby.StartEligibility`.
- Python-Gesamtsuite: **287 Tests OK** (`skipped=1`), darunter der neue
  Regressionscheck `Tools/test_release_147_ux.py`; `check_lobby_ui.py`
  `LOBBY_UI_CHECK_OK`; `check_touch_controls.py`
  `TOUCH_CONTROLS_CHECK_OK`; `weapon_balance.py --check` PASS 48 Waffen/240
  Stufen; `check_wave_balance.py` Exit 0; Brandmauer- und
  Progression-Prüfung OK; `git diff --check` Exit 0.
- Build/Pakete: Editor-Build `PASS`; lokaler Release-Lauf mit Build,
  Windows-Paket, Android-Paket, Delta 1.1.46 → 1.1.47 und Update-Simulation
  1.1.46 → 1.1.47 `PASS`; genaue Größen, SHA-256-Werte und Prüflogs stehen in
  [Docs/Release-1.1.47.md](../../Release-1.1.47.md) und unter
  [Docs/Release/v1.1.47/evidence/INDEX.md](evidence/INDEX.md).

## Offen und geräteabhängig

Diese Punkte sind mit 1.1.47 **nicht** am realen Zweitgerät bzw. Telefon
abgenommen und bleiben ausdrücklich offen:

- **LAN mit zwei echten Geräten:** Windows-Host und Android-Gast im selben
  WLAN, zwei Wellen, Lobby/Kick/Reconnect und Spawn-Synchronität mit Logs auf
  beiden Geräten. Die neue Beitritts-UX ist durch Logik-, Quelltext- und
  UI-Bindungstests belegt, aber nicht auf zwei Geräten gesichtet.
- **Leistung, Bildrate und Wärme auf dem Telefon:** Messreihe über drei
  Wellen mit `gfxinfo`/Frametimes und Temperatur; Auto-Qualität und
  Startstufe bleiben ohne Geräteprüfung unbestätigt.
- **In-App-Update auf physischem Gerät:** Update-Suche, Download,
  Fortschritt, Wiederaufnahme und Neustart über den Update-Banner sind auf
  Desktop/Simulation belegt, nicht auf dem Telefon durchgespielt.
- **Hörbare Audio- und Barrierefreiheitsabnahme mit echtem Finger /
  Farbsehschwäche:** Lautstärke- und Balanceprüfung auf Telefonlautsprecher,
  Laptop und Kopfhörer sowie Linkshänder-/140-%-HUD-Lauf und
  Kontrast-/Blitzprüfung im Gefecht stehen noch aus.
- **Sichtprüfung am Telefon:** Ein neuer 1.1.47-Gerätelauf war zum
  Veröffentlichungszeitpunkt nicht möglich (kein entsperrtes ARM64-Telefon
  angeschlossen); die neuen Menüs, Kontraste und LAN-Texte sind durch
  Automation, Quelltext- und Python-Gates abgesichert, aber nicht auf dem
  Telefon gesehen.
