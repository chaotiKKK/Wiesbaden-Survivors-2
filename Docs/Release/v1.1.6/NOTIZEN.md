# Wiesbaden Survivors 2 · 1.1.6 (Arbeitsstand)

**Kein Paket veröffentlicht.** Dieser Stand liegt bisher nur im Quelltext. Die
veröffentlichte Fassung bleibt [1.1.5](../v1.1.5/NOTIZEN.md) für Windows x64 und
Android ARM64; ihre Pakete, Prüfsummen und der GitHub-Release sind unverändert.

Produktkennung `1.1.6`, Android `VersionDisplayName` 1.1.6 und `StoreVersion` 23.

## Wächter mit eigener Silhouette

Der Wächter teilte sich bisher den runden Körper mit der übrigen Menge und war
aus der Arenakamera nur als weitere Kugel zu erkennen. Er trägt jetzt eine eigene
flache Hülle aus vier getrennten Panzerplatten um ein achteckiges Linsengehäuse
mit bernsteinfarbener Linse (272 Dreiecke, drei Materialplätze). Die Platten
drehen sich langsam, damit die Hülle im Stand nicht wie ein Aufkleber wirkt.

Trefferradius, Rüstung, Tempo und Strahlangriff bleiben unverändert; fehlt das
Asset, greift der bisherige Körper. Die Farbwahl trennt den Wächter von den
HDR-roten Abschussmarkern und lässt den weißen Spielerring der hellste Punkt.

## Prüfstand

- Editor- und Shipping-Build übersetzen ohne Fehler.
- Automationstest `WS2.Enemies.SentinelHull` besteht: drei Materialplätze, eine
  LOD-Stufe, flache Form, 150 bis 600 Dreiecke. Er besteht auch nach einem
  gewöhnlichen Massenimport, weil `Tools/import_assets.py` die Plätze für
  `SM_SentinelShell` erhält.
- 148 Python-Werkzeugtests bestehen.
- Cook und BuildCookRun laufen durch; im gepackten Windows-Paket meldet eine
  Shipping-Ausführung mit 255 Wächtern
  `SENTINEL SHELL … slots=3`. Das Asset wird also mitgekocht, obwohl der Pfad im
  Code als Text steht.
- Aufnahmen aus dem 252-Wächter-Lauf, der gemischten Welle mit 229 von 251
  Gegnern und dem gepackten Lauf liegen unter `D:/WS2-Sentinel-20261208/`.

## Gebaute Pakete (lokal, nicht veröffentlicht)

| Plattform | Datei | Größe | SHA-256 |
| --- | --- | --- | --- |
| Windows x64 | `D:/WS2-1.1.6-Build/Dist/WiesbadenSurvivors2-1.1.6.zip` | 423.833.165 B | `b0b4eedc364fb5d87684ff753642caa06b8454fad4ed9b03986824febce585cd` |
| Android ARM64 | `D:/WS2-Android-1.1.6/WiesbadenSurvivors2-Android-arm64.apk` | 266.793.889 B | `4cd47cdda70a62305d53d765260a68e7f3bf0231d956daacc0b955fd07272141` |

Beide Pakete entstanden vor den letzten beiden Quelländerungen dieser Sitzung
(Rehearsal-Schalter im Update-Dienst, feste Repository-Wurzel in
`WS2UpdateCheck.cpp`). Sie sind spielbar und enthalten den Wächter und die
UI-Fixes, aber nicht diese zwei Änderungen; ein Neubau war auf diesem Rechner
nicht mehr möglich (siehe „Update-Probe“). Vor einer Veröffentlichung deshalb
neu bauen und die Tabelle oben ersetzen.

Das APK ist mit Schemav2 signiert (`de.wiesbadensurvivors.ws2`, Versionscode
23) und trägt die Spieldaten eingebettet; `assets/main.obb.png` enthält
`SM_SentinelShell`, der Wächter ist also mitgekocht. Die Windows-Fassung liegt
zusätzlich entpackt in `D:/WS2-1.1.6-Build/Release-1.1.6/Windows`.

## Updatebedienung

Der Knopf im Updatebanner zeigt jetzt seinen Zustand: `WIRD GELADEN …` während
des Downloads, `ERNEUT VERSUCHEN` nach einem Fehler, `UPDATE ÖFFNEN`, sobald das
geprüfte Paket bereitliegt. Auf Android speichert derselbe Knopf die APK über den
Systemdialog „Dokument erstellen“.

Geprüft am gepackten Windows-Paket mit einem lokalen Feed: `v1.1.7` zeigt das
Banner, `v1.1.5` zeigt keins. Der echte GitHub-Endpunkt meldet `status=current`
im Editor-Lauf.

## Update-Probe 1.1.5 → 1.1.6

`Tools/update_cycle_sim.py` fährt den vollständigen Update-Weg gegen das echte
Paket: Sandbox-Kopie, Feed mit **beiden** Plattformdateien (der Dienst verlangt
Paare), Download über Loopback, Prüfung von Größe und SHA-256, Entpacken über
die Installation und ein zweiter Start, der keinen weiteren Download mehr
auslösen darf. Der Dienst akzeptiert dafür drei Schalter, die ein normaler
Spielstart nie setzt:

- `-ws2updateapi=` (schon vorher für QA vorhanden),
- `-ws2updatedlbase=` (nur Loopback oder HTTPS, sonst verworfen),
- `-ws2localversion=1.1.5` (spielt die alte Seite des Updates).

Zusätzlich prüft `WS2UpdateCheck.cpp` die Paket-URL jetzt gegen die **feste**
Repository-Wurzel `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/`;
vorher leitete sie die Wurzel aus der Feed-Seite ab, sodass ein anderer Owner
hätte untergeschoben werden können. Genau das deckt `WS2.Update.PairedRelease`
ab und war zuletzt rot.

**Stand der Prüfung, ehrlich getrennt:**

- Fertig und im Baum: das Werkzeug, die drei Schalter, die feste Wurzel.
- Grün: Shipping-Build mit allen Änderungen (`Result: Succeeded`).
- Nicht erneut gelaufen: die Automationstests nach der Wurzel-Härtung. Ein
  hängender Cook-Prozess hält `UnrealEditor-WS2Core.dll`, deshalb lässt sich
  der Editor auf diesem Rechner nicht mehr linken oder starten. Die Tests davor
  liefen 5 von 6 grün; rot war `WS2.Update.PairedRelease` – genau der Fall, den
  die Härtung schließt. Nach der Härtung ist die Suite nicht erneut gelaufen.
- Nicht gelaufen: der Ende-zu-Ende-Lauf der Simulation. Neu gestartete
  Spielprozesse bleiben nach dem Emulator-Versuch bei 274 MB ohne Log und ohne
  `Saved/` stehen (GPU-Treiber), ältere Instanzen lassen sich nicht mehr
  beenden. Nach einem Neustart ist der Lauf mit einem Befehl wiederholbar:

```bash
py -3 Tools/update_cycle_sim.py \
  --install D:/WS2-1.1.6-Build2/Release-1.1.6/Windows \
  --apk D:/WS2-Android-1.1.6/WiesbadenSurvivors2-Android-arm64.apk \
  --work D:/WS2-Update-Sim
```

Das Ergebnis landet als `update-report.json` mit einer Zeile je Schritt
(`stage`, `check`, `download`, `verify`, `paired`, `install`, `restart`).

## Offen

- Veröffentlichung: Tag `1.1.6`, Release und Upload. Vorher bietet die
  Updateprüfung weiter `1.1.5` an, weil sie gegen den neuesten Release-Tag
  vergleicht.
- Lauf auf einem Android-Gerät: Das Poco war zu Beginn verbunden
  (`f030379a`), fiel vor der Installation ab und kam nicht zurück.
- LAN-Gegentest: Die Scan-Drehung der Hülle rechnet mit der lokalen Weltzeit,
  Peers können daher um wenige Grad versetzt zeichnen (nur Optik).
