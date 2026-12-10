# UI, Lobby, Chat und Grafik – 10.12.2026

Arbeitsbaum `D:/WS2-Lobby-20261210`, Branch `ws2/lobby-20261210`, Basis `a804a50`.
Isolierter Baum; `D:/WS2-R114`, der Gameplay-Baum und fremde Prozesse bleiben unberührt.
Änderungen sind **nicht committet** (AGENTS.md: Commit nur mit Freigabe).

## 1. Einzelspieler und Multiplayer direkt wählen

- Titelseite: statt „Spiel starten“ zwei gleichrangige Einträge
  **EINZELSPIELER** und **MEHRSPIELER · LAN**. `Brandmauer` bleibt darunter.
  Beide rufen `ShowSoloMenu()` bzw. `ShowMultiplayerMenu()` auf.
- `PARTIE EINRICHTEN` hat oben einen Modusschalter mit beiden Feldern. Der
  gewählte Modus ist farblich markiert und steuert die sichtbaren Aktionen:
  - Einzelspieler: Held, Arena, ein großer Knopf **EINZELSPIELER STARTEN**.
  - Multiplayer: Held, Arena, **LAN-PARTIE ERÖFFNEN**, IP-Feld, **VERBINDEN**,
    **LAN SUCHEN**.
- Der Modus ist eine reine Anzeige-Entscheidung (`WS2PlayMode.h`); Startpfad,
  Host/Client-Autorität und `WLAN`-Suche sind unverändert.
- Tastatur, Gamepad und Touch nutzen dieselben `SButton`-Elemente. Die
  Touch-Maße bleiben bei den vorhandenen großen Werten (124 px Zeilenhöhe).

## 2. Lobby-Chat mit Verlauf

- `WS2LanChatRules.h` speichert jetzt strukturierte Zeilen
  (`Sender`, `Text`, lokale Uhrzeit) statt eines zusammengeklebten Strings.
  Der Verlauf ist auf **64 Zeilen** begrenzt (vorher 32), Text je Zeile 160
  Zeichen; das begrenzt den Speicher pro Spieler.
- Der Chat erscheint in der **LAN-Wartelobby** als eigener Kasten mit
  Überschrift, Scrollbereich, **ANFANG** / **AKTUELL**, Eingabefeld und
  **SENDEN**. Jede Zeile lautet `[12:31] Name: Text`; die Reihenfolge ist die
  Empfangsreihenfolge.
- Neuer Empfang scrollt ans Ende. Menüwechsel (Optionen, Pause) zerstören den
  Verlauf nicht, weil er am PlayerController hängt. Ein neuer Verbindungsaufbau
  oder Weltwechsel beginnt mit leerem Verlauf; ein serverübergreifender Verlauf
  wird nicht behauptet.
- Der Ingame-Chat bleibt bestehen: gleiche Nachrichten, gleiche Regeln
  (`CleanText`, 160 Zeichen, 0,45 s Sendeabstand, Server prüft erneut), gleiche
  Vorschau und derselbe Schließen-Pfad.

## 3. Optionales Warteminispiel

- **KURPARK-MEMORY**: drei Paare (▲ Rathaus, ● Brunnen, ◆ Rad), lokal, ohne
  Netzwerknachricht, ohne Belohnung, ohne aktiven Timer.
- Jede Karte ist ein normaler, fokussierbarer Knopf; damit funktionieren Touch,
  Tastatur und Gamepad. „NEU MISCHEN“ startet eine neue Runde.
- Das Spiel liegt unter dem Chat und über dem Startknopf. Es blockiert weder
  Start noch Chat; die Regeln sind in `WS2LobbyMiniGameRules.h` getestet.

## 4. Grafik-Einstellungen

Neu in **Optionen · Bild und Bewegung**, auf Windows und Android sichtbar:

- **Qualität**: NIEDRIG → MITTEL → HOCH → EPISCH
  (`SetOverallScalabilityLevel`, sofort angewendet und gespeichert).
- **Render-Skalierung**: 100 % → 85 % → 70 % → 55 %
  (`SetResolutionScaleNormalized`, gespeichert).
- **Pixelfilter AN/AUS**: setzt `r.Upscale.Quality 0` und
  `r.AntiAliasingMethod 0` (Punkt-Sampling, kein AA). Aus stellt die
  Projektwerte 3 / 2 wieder her. Der Schalter wird in
  `[WS2.Graphics] PixelFilter` gespeichert und beim lokalen Start erneut
  angewendet (`ApplySavedPixelFilter`).
- **Alle Einstellungen zurücksetzen** setzt zusätzlich Qualität auf HOCH,
  Render-Skalierung auf 100 % und den Filter auf AUS.

Grenze: Der Filter ändert die Engine-Variablen und die Render-Skalierung; ein
Vergleich „an/aus“ auf echter Hardware und auf Android ist **nicht** gemessen.
Die Plattform kann Stufen klemmen; die Anzeige liest den tatsächlichen Wert.

## 5. Start und Bereit

- Start bleibt ausschließlich beim Gastgeber und erst ab zwei Spielern
  (`WS2LanLobbyRules::CanStart`). Ein Client kann nicht starten.
- Die Lobby zeigt die Rolle ausdrücklich: **GASTGEBER · BEREIT** bzw.
  **MITSPIELER · WARTET AUF START**, dazu Spielerzahl und Arena.
- Ein separates Bereit-Flag je Spieler ist **nicht** implementiert. Es bräuchte
  ein repliziertes Feld und eine neue Startbedingung; das wäre eine
  Netzwerkänderung und ist hier bewusst nicht vorgetäuscht.

## 6. Geprüft

- `python Tools/check_lobby_ui.py` → `LOBBY_UI_CHECK_OK checks=40`
  (statische Seams, keine Laufzeitaussage).
- `git diff --check` → keine Whitespace-Fehler.
- **Syntaxprüfung mit dem echten Modul-Compileraufruf, ohne Build:**
  Für jede geänderte `.cpp` wurde der vorhandene MSVC-Response-File-Aufruf
  des letzten erfolgreichen Editor-Builds kopiert, auf die Datei im
  Lobby-Baum umgebogen, um `/Zs` (nur Syntax) ergänzt und mit denselben
  Includes/Defines aus `Engine/Source` aufgerufen. Zusätzlich zeigen die
  Include-Pfade auf die **eigenen** UHT-Header und Public-/Private-Ordner,
  nicht auf `D:/WS2-R114`. Ergebnis: **9/9 Dateien Exit 0**, keine Warnungen
  (Log `Build/syntaxcheck/all2.log`, Skript `/tmp/make_rsp.py`).
- Dabei gefundene und behobene echte Fehler:
  `WS2LobbyMiniGameRules.h` fehlte `Math/RandomStream.h` für
  `FRandomStream`; in `WS2LanChat.cpp` verdeckte der Lambda-Parameter
  `OnClicked` einen Klassenmember (C4458, in UE als Fehler behandelt).
- Die Syntaxprüfung ersetzt **keinen** UBT-Build: Sie linkt nicht, prüft keine
  generierten Dateien des vollen Moduls und nutzt die Shared-PCH-Header des
  R114-Baums als Text, nicht als PCH. Ein vollständiger Editor-Build bleibt
  offen.
- Neue Automationstests sind vorbereitet, aber **nicht ausgeführt**:
  `WS2.UI.PlayMode.DirectChoice`, `WS2.UI.LobbyMiniGame.MemoryRules`,
  `WS2.Network.Chat.MessageRules` (erweitert),
  `WS2.Options.QualityCycle`, `WS2.Options.ResolutionScaleCycle`,
  `WS2.Options.PixelFilter`, `WS2.Options.ResetAllDefaults` (erweitert).
- **Build blockiert:** UBT bricht mit
  `Unable to build while Live Coding is active. Exit the editor and game, or
  press Ctrl+Alt+F11 ...`, `Result: Failed (OtherCompilationError)`,
  Exit 6 ab – auch mit `-NoLiveCoding`. Ursache sind fremde Prozesse
  `UnrealEditor.exe` (PID 47872) und `LiveCodingConsole.exe` (PID 21136); sie
  wurden **nicht** beendet. UHT lief davor durch
  (`50 generated files written`).
- Kein Cook, kein Paket, kein Android-Build. D: lag zuletzt bei 12 GiB frei;
  laut Koordination 12:46 gilt ein Build-Gate von 20 GiB.

## 7. Offen

- Vollständiger Editor-Build in einem freigegebenen Fenster (Live Coding aus,
  D: über dem Gate), danach die genannten Automationstests.
- Sichtprüfung der Lobby auf Windows und einem Android-Gerät (Lesbarkeit,
  Scrollen, Touch-Größen, Tastatur/Gamepad-Fokus).
- Echter Host/Client-Test mit Chat, Verlauf über Menüwechsel und Warteminispiel;
  Netzwerkabbruch/Beitritt erneut prüfen.
- Pixel Filter an/aus mit Bildrate und Sichtbarkeit auf Windows und Android.
- Ein echtes Bereit-Flag wäre eine eigene, replizierte Änderung.

## 8. Fremdbericht `OpenCode-Lobby-20261210` geprüft

Der Bericht beschreibt denselben Auftrag, ist aber als Vorlage unbrauchbar:

- **Richtig beobachtet:** Chat hatte nur 32 Zeilen und keinen Verlauf mit
  Absender/Zeit; die Lobby war nicht eindeutig in Einzel-/Mehrspieler getrennt;
  Warteminispiel und Pixelfilter fehlten; `T` öffnet den Ingame-Chat
  (BindKey `EKeys::T`, `WS2PlayerController.cpp`).
- **Falsch:** `UGameUserSettings::SetScalabilityGroup(...)` existiert nicht;
  die passende API ist `SetOverallScalabilityLevel(int32)`. Ein
  Post-Process-Material zur Laufzeit aus C++ zu erzeugen („wie
  `WS2InterfaceStyle`“) ist nicht möglich; dort werden nur Slate-Brushes aus
  Texturen gebaut. Die Behauptung, Automationstests liefen „ohne Build“, ist
  falsch.
- **Bewusst verworfen:** Chat-Verlauf dauerhaft in eine INI schreiben
  (Datenschutz, nicht gefordert); Minispiel nur für den Host mit RPC
  (widerspricht „nicht blockierend“ und „ohne Vorteile“); ungeprüfte
  `DefaultScalability.ini`-Werte übernehmen; geschätzte 34 h Aufwand sind keine
  Grundlage.
- Der Bericht enthält keine kompilierten oder gemessenen Nachweise; alle
  Aussagen dazu sind Annahmen.
