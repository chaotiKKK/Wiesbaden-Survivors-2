# Wiesbaden Survivors 2 – Version 1.1.26

**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.26/WiesbadenSurvivors2-1.1.26-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.26/WiesbadenSurvivors2-1.1.26-Android-arm64.apk)**

## Änderungen

- **Mündungsfeuer und Projektile starten am gezeichneten Rohr.** Jede Waffe
  feuert aus der Spitze ihres gerenderten Modells, auch in der Ringpose. Das
  gilt für Kugeln, Schrot, Darts, Strahlen und Blitze.
- **Löschwasser kommt aus der Düse.** Der Strahl beginnt am vorderen Ende des
  gezeichneten Schlauchs. Zwei Löschwasserwaffen erzeugen zwei getrennte
  Strahlen mit je einer eigenen Düse.
- **Wasser trifft Gegner sichtbar.** Trifft der Strahl einen Gegner, sitzt ein
  Spritzer am Körper statt nur am Boden am Ende der Reichweite. Der Schaden
  behält seine volle Reichweite.
- **Sechs Ringwaffen sitzen kompakter.** Radius 56 statt 70, Höhe 60 statt 64,
  Modellgröße 0,72 statt 0,82. Die gehaltene Waffe bleibt dabei im Ring; die
  Handanimation zieht sie nicht mehr an die Hand.
- **Kettenwaffen aufgewertet.** Blitzableiter, Tesla und Leg-Neroberg haben
  einen eigenen Mündungsfunken am Rohr und je eine eigene Blitzfarbe
  (blau, türkis, violett).
- **Geprüfte Effektquellen.** Auch fusionierte Waffen, der Wasserstrahl der
  Heldenfähigkeit, laufende Wellen mit Dauerfeuer und ein LAN-Client wurden
  vermessen.

Die ausführliche Einordnung steht in
[Docs/Release-1.1.26.md](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/blob/v1.1.26/Docs/Release-1.1.26.md).

## Noch nicht enthalten

- Kein Internet-Matchmaking. Die Version nutzt weiterhin LAN.
- Keine Haptik auf Android, kein Schalter für weniger Kamerabewegung.
- Kein Test mit zwei echten Rechnern oder einem Android-Gerät.
- Keine Messung der Bilder pro Sekunde.

## Prüfstatus

Windows und Android werden lokal mit Unreal Engine 5.9 aus demselben Stand
gebaut.

- Editor-Build, Windows-Shipping-Build und BuildCookRun: siehe Paketprüfung.
- Unreal-Automation: 107 Tests, alle `Success` (Beleg
  `Saved/WS2/MuzzleProof/automation_full.log`).
- Mündungsprüfung: 60 Aufnahmen, 60 geprüft. Editorlauf 1280×720 und 1024×768.
  Kettenwaffen: Blitzableiter 4, Tesla 3, Leg-Neroberg 5 Sprünge, Start jeweils
  exakt an der Mündung. Fusionierter Gewitterstrahl und Eisschrot: Start am
  Modellvorderende (Abweichung 0,0000 beim Schuss). Wasserfähigkeit: Strahl ab
  Düse. Laufende Welle: 2 Strahlen, maximale Abweichung Mündung/Modell
  0,0000 cm; nach Waffenwechsel im Strahl 1 Strahl.
- LAN-Client: zwei getrennte Prozesse über 127.0.0.1. Der Client zeichnet beide
  Ströme aus den beiden eigenen Ringdüsen (`tip_delta=0.000`).
- Sichtprüfung: Aufnahmen aus dem echten Spiel Lauf (Ring, zwei Strahlen,
  Kettenblitze, Fusion, Welle).

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.26-Windows-x64.zip` | wird eingetragen | wird eingetragen |
| `WiesbadenSurvivors2-1.1.26.zip` | wird eingetragen | wird eingetragen |
| `WiesbadenSurvivors2-1.1.26-debug-symbols.zip` | wird eingetragen | wird eingetragen |
| `WiesbadenSurvivors2-1.1.26-engine-extras.zip` | wird eingetragen | wird eingetragen |
| `WiesbadenSurvivors2-1.1.26-Android-arm64.apk` | wird eingetragen | wird eingetragen |
