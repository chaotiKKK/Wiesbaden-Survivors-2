# Wiesbaden Survivors 2 · 1.1.50 (Windows und Android)

Stand 20. Dezember 2026. 1.1.50 baut auf 1.1.49 auf und bringt das
Bresche-/Splitter-System mit sichtbarer Druckanzeige, Klang und Haptik, die
überarbeitete Charakter- und Waffenbewegung, eine belastbare Build-Leiste für
große Schrift und Touch sowie den ausdrücklichen Android-Update-Download.
Version 1.1.50, Android-Versionscode 67.

**Veröffentlichung:** folgt in Kürze (lokaler Build und Prüfung laufen).

## Das ist neu

### Bresche, Splitter und Feedback

- **Bresche.** Schaden baut Druck aus tatsächlich entzogenen HP auf. Nach dem
  Bruch sind Gegner 4 Sekunden brüchig: Sie nehmen ×1,30 HP-Schaden, Nicht-Bosse
  werden kurz betäubt, und Ketten-Splitter im Radius 170 treffen Nachbarn.
  Das neue Status-Bit 32 zeigt „Brüchig“ als sechste Glyphe.
- **Druckanzeige am Gegner.** Ein 12-Segment-Ring mit dunkler Spur,
  Bernsteineinfüllung im Uhrzeigersinn, Führungspunkt und kurzem
  0,22-Sekunden-Aufbau-Puls zeigt den Bresche-Druck; beim Bruch geht er in den
  brüchigen Statusring über. `BreschePct` wird im bestehenden Gegner-Snapshot
  übertragen, der Client-Puls lokal erkannt.
- **Schwache Gegner.** Der Schwellen-Floor sinkt von 14 auf 6, damit `swarm`,
  `runner`, `flyer` und `exploder` auf der 32-%-Kurve liegen und die Deckung mit
  typischen Treffern bei rund 40 % Rest-HP bricht statt erst beim Tod.
- **Klang und Haptik.** Zwölf neue Paletten-Cues begleiten Flow, Zugabe,
  Aufträge, Kopfgeld, Arena-Kill und Bresche; drei neue Haptik-Ereignisse
  (`FlowReady`, `ZugabeSpent`, `BrescheBreak`) melden die wichtigsten Momente.

### Charakter, Waffen und Klang

- **Charakteranimation.** Lauf-, Geh- und Leerlaufbewegung blenden weich
  ineinander, Ausweichen nutzt die Laufanimation, und ein kurzer Treffer-Flinch
  zeigt echten HP-Verlust an. Der Körper richtet sich nach der Bewegung und im
  Stand nach dem Ziel aus.
- **Waffenführung.** Aktive und getragene Waffen folgen dem aktuellen Ziel statt
  dem letzten Schussvektor; auch nach dem Rückstoß kehrt jede Waffe zum live
  gezielten Winkel zurück.
- **Szenenklang.** Die prozedurale Klangebene ergänzt ruhige Park-, Kampf- und
  Boss-Stimmung, dämpft im Laden und in der Pause und bleibt nahtlos periodisch.

### Build-Leiste und HUD

- **Struktur statt Zeichenzählung.** `BuildSynergyText` mit seinen
  Zeichenzahl-Schwellen ist entfernt. Titel, Zustand, „NÄCHSTE STUFE“ (mit
  geschütztem Leerzeichen) und der Hinweis werden als eigene, per ScaleBox
  schrumpfende Blöcke dargestellt.
- **Dynamische Zeilen.** Hinweise werden an Doppelpunkt und `, ` in kurze
  semantische Zeilen geteilt; Dezimalkommas bleiben zusammen. Hinweis- und
  Waffenzeilen entstehen zur Laufzeit aus den Daten und sind nicht mehr auf
  feste Höchstzahlen begrenzt.
- **Lesbarkeit.** Die mobile Kopfgeld-Karte bricht `30 s` nicht mehr auseinander,
  Fähigkeitskarten sind zweizeilig, Waffenlisten stehen außerhalb von
  Fusionsklammern je Waffe in einer Zeile, die Zweitwaffen-Zeile schrumpft in
  einer ScaleBox, und die Vorschau-Überschrift sowie der Detailtext bleiben bei
  135 % und LowVision 160 % ohne einzelnes Waisenwort in einer Zeile.

### Android-Update und Release-Pfad

- **Ausdrücklicher Download auf Android.** Neue Versionen werden erst nach Tipp
  auf `HERUNTERLADEN` geladen. Der Banner nennt Version, Größe und die
  WLAN-Empfehlung; die Zustimmung gilt nur für genau eine Release-Marke. Ein
  Wechsel der Marke verwirft alten Fehler- und Dateizustand. Windows lädt weiter
  automatisch. Die Regeln stehen in `WS2UpdateConsent.h`, geprüft von
  `WS2.Update.AndroidConsent` und `Tools/test_android_update_install.py`.
- **Dynamische Knopfaufschrift.** Der Knopf im Brandmauer-Banner folgt dem
  Zustand aus `GetActionLabel()` (`HERUNTERLADEN`, `WIRD GELADEN …`,
  `ERNEUT VERSUCHEN`, `INSTALLIEREN`, `UPDATE ÖFFNEN`).
- **Prüfsumme des Alias-Links.** `release_all.py` prüft nach dem anonymen
  HTTP-HEAD auf den QR-Alias zusätzlich anonym per GET die stabile
  `releases/latest/download/SHA256SUMS.txt` gegen den Alias-Digest.
- **Testgate vor dem Shipping-Build.** Der Tag-Workflow und der Python-Workflow
  führen jetzt auch `Tools.test_android_update_install`,
  `Tools.test_download_size` und `Tools.test_update_delta` aus.
- **Fernkampf-Messung.** [Fernkampf-Messung-20261219.md](../../Fernkampf-Messung-20261219.md)
  hält die gemessenen Warn-, Flug- und Deckungsfenster fest; die Messung ändert
  keine Balance-Werte.

## Prüfungen und Belege

- **Editor-Build:** Ergebnis und Log werden nach dem lokalen Lauf ergänzt.
- **Automation:** voller Lauf `WS2` wird nach dem Build ergänzt.
- **Python:** Release-, Update-, QR-, Größen- und Delta-Tests werden ergänzt.
- **Playouts:** `stageone` (Leonidas, Sebastian/Unterstützung, 135 %,
  Touch/Mobil, LowVision 160 %) und `death` werden ergänzt.
- **Pakete und Veröffentlichung:** Windows-ZIP, Debug-Symbole, Engine-Extras,
  Android-APK, QR-Alias, Delta 1.1.49 → 1.1.50 und `SHA256SUMS.txt` werden nach
  der Veröffentlichung mit Größen und SHA-256 in
  [Docs/Release-1.1.50.md](../../Release-1.1.50.md) geführt.

## Offene Punkte

- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die Sichtprüfung der 1.1.50-APK
  (Versionscode 67) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.50 wird
  deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht.
- **Bresche im Spiel:** Die Druckanzeige ist regel-, Snapshot- und
  client-pulsgetestet; ein Playtest im Getümmel und eine Mischbewertung der
  neuen Cues stehen aus.
