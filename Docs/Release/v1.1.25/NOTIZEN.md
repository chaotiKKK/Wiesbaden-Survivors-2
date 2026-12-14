# Wiesbaden Survivors 2 – Version 1.1.25

**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.25/WiesbadenSurvivors2-1.1.25-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.25/WiesbadenSurvivors2-1.1.25-Android-arm64.apk)**

## Änderungen

- **Ausweichen fühlt sich direkter an.** Ein Tastendruck bis 120 ms vor Ende
  der Abklingzeit geht nicht mehr verloren. Er wird ausgelöst, sobald das
  Ausweichen bereit ist, und nutzt die zuletzt gehaltene Richtung. Menü,
  Pause, Chat, Shop und Niederlage verwerfen den gespeicherten Druck.
- **Flüssigeres LAN-Spiel.** Ein Richtungswechsel geht sofort an den Host und
  wird einmal wiederholt, falls das Paket verloren geht. Bei ruhiger Bewegung
  sind es höchstens 20 Auffrischungen pro Sekunde, ein stehender Spieler sendet
  nichts.
- **Stabilere Bilder bei großen Wellen.** Gegnerkörper, Bodenschatten,
  Projektile und Waffeneffekte werden in Gruppen an Unreal übergeben. Ändert
  sich die Anzahl, passt Unreal nur das Ende der Gruppe an.
- **Keine Nachholschüsse.** Ein verspätetes Bild löst keine Salve mehr aus.
  Der Waffentakt läuft über eine eigene Zeitrechnung.
- **Kein Rutschen durch Wände bei einem Ruck.** Der Bewegungsschritt läuft in
  Scheiben von höchstens 50 ms und prüft nach jeder Scheibe die Arenagrenze.
- **Pause bei Fensterwechsel.** Ein Solo-Lauf öffnet das Pausenmenü, wenn das
  Fenster in den Hintergrund geht, und spielt zurück im Vordergrund weiter.
  Im LAN pausiert nichts, weil der Host die Welt führt.

Die ausführliche Einordnung steht in
[Docs/AAA-Review-20261214.md](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/blob/v1.1.25/Docs/AAA-Review-20261214.md).

## Noch nicht enthalten

- Kein Internet-Matchmaking. Die Version nutzt weiterhin LAN.
- Keine Haptik auf Android, kein Schalter für weniger Kamerabewegung.
- Kein Test mit zwei echten Rechnern oder einem Android-Gerät.
- Keine Messung der Bilder pro Sekunde. Alle Änderungen sind rechnerisch
  belegt, nicht am Bild gemessen.

## Prüfstatus

Windows und Android wurden lokal mit Unreal Engine 5.9 aus demselben Stand
gebaut.

- Editor- und Windows-Shipping-Build: `Result: Succeeded`. Windows BuildCookRun:
  `BUILD SUCCESSFUL`.
- Unreal-Automation: 15 Tests, alle `Success`. Darunter die neuen Tests
  `WS2.Movement.HitchSafety` und `WS2.Menu.FocusLossPause`, die Tests zum
  gepufferten Ausweichen, zum Waffentakt, zur Gegnerdarstellung und die
  bestehenden Kampf-, Waffen- und Bewegungsprüfungen.
- Android ARM64 Shipping: gebaut, `Android package verified`.
- Paket-Smoke-Test aus dem veröffentlichten Windows-ZIP: Solo-Lauf von
  `kurpark`, Start bis Welle 2, Welle 1 und Welle 2 als Kampfbericht im Trace.
  Paket-Hash und alle 24 Zeilen der inneren `SHA256SUMS.txt` stimmen. Beleg:
  `Build/smoke-1.1.25/report.json` und `Build/smoke-1.1.25/trace.log`.
- Update-Simulation von 1.1.24 auf 1.1.25 gegen einen lokalen Feed: `stage`,
  `check`, `download`, `verify`, `paired`, `install` und `restart` bestanden,
  danach kein zweiter Download. Beleg:
  `Build/update-sim-1.1.24-to-1.1.25.json`.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.25.zip` | 449553492 | `10CF19BD0E119F898ECCFFF3A0D01BD0B45F984F867A1AE0D154545876D078FA` |
| `WiesbadenSurvivors2-1.1.25-debug-symbols.zip` | 74164744 | `0D70E216459D99AFA1EF2A9BF735CC23C2370002DD6862AC3353B2716337DE19` |
| `WiesbadenSurvivors2-1.1.25-engine-extras.zip` | 21828121 | `629E0E409EAD67C2DD8350C387E09E0087F9313DACCB32D292AA955E655FFC3F` |
| `WiesbadenSurvivors2-1.1.25-Android-arm64.apk` | 292514639 | `4E577157AE9CCEF221758C09CCA4BFFFC5D15BD106F83B23D85FAA027B620422` |
