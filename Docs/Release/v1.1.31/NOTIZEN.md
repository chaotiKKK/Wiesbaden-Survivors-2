# Schadenszahlen und Horden-Balance – 1.1.31 (Windows und Android)

Stand 16. Dezember 2026. 1.1.31 liefert den bereinigten Quellstand seit 1.1.30
und zeigt Schadenszahlen über Gegnern. Die veröffentlichten 1.1.30-Pakete
bleiben unverändert.

## Was neu ist

- **Schadenszahlen über Gegnern.** Bei jedem echten Treffer erscheint die
  Schadenszahl über dem Gegner. Normaler Schaden ist weiß, Krit-Schaden ist
  gelb. Beide Zahlen haben eine schwarze Kontur, steigen kurz auf und blenden
  aus. Schnelle Treffer auf denselben Gegner werden zu einer Zahl gebündelt.
  Brand-Ticks erzeugen keine Zahlen. Im LAN meldet der Server jeden Treffer per
  Multicast an die Clients; jeder Client zeichnet die Zahl lokal.
- **Waffen schwächer, Gegner zäher.** Alle 45 Waffen machen in allen vier
  Stufen 22 % weniger Schaden (×0,78). Gegner haben gegenüber 1.1.28 im Schnitt
  etwa 2,16-mal so viele Trefferpunkte. Elite-Wache, Kolosswache und Panzer
  haben 145, 140 und 120 Basis-HP.
- **Mehr Nahkampf-Horden, weniger Fernkampf.** Die Wellen-Picks steigen auf
  50 + 8·Welle (Boss-Begleitung 28/42/56/75), `MaxAliveCap` auf 1024. Die
  Range-Gewichte sinken auf 0,1–0,3. Die Packs von Rammer, Phasenwandler,
  Blutegel, Kristallsplitter und Nachtjäger wachsen von 2 auf 3; die Kern-Horden
  Läufer, Brut und Schlurfer kommen häufiger. Im 20-Wellen-Check steigen die
  Spawns von 5.313 auf 6.624 (+24,7 %), der Fernkampf-Anteil sinkt von 0,40 %
  auf 0,12 %.
- **Titelmenü und Böden bereinigt.** Der optionale Tanzmodus ist entfernt. Das
  Titelmenü nutzt die Meshy-Grafiken (Logo, Button, Panel, Wolke, Sonne) mit
  Atkinson Hyperlegible Bold; die Arena-Böden sind heller.
- **Stabilität.** Die Guardian-Aura schützt auch den Boss. Der Android-Startfix
  (`FApp::HasFocus()` statt der auf Android fehlenden
  `IsThisApplicationForeground`) bleibt enthalten.

## Sichtbeleg Schadenszahlen

- `Build/damage_numbers_proof_20261216/shipping_damage_numbers.png` zeigt den
  gepackten Shipping-Build (`Dist/Release-1.1.31/Windows/WiesbadenSurvivors2.exe`)
  im laufenden Spiel: weiße „5“-Zahlen und eine gelbe „8“, alle mit schwarzer
  Kontur über Gegnern.
- `Build/damage_numbers_proof_20261216/damage_numbers.png` zeigt den gleichen
  Zustand im Editor-Spiel mit Protokoll
  `DAMAGE NUMBER CAPTURE ... normal=1 crit=1 normalAge=0.00 critAge=0.13`.
- Die Multicast-Übertragung an LAN-Clients ist kompiliert, aber nicht mit zwei
  Geräten geprüft.

## Gebaut und geprüft

- Release-Build `RELEASE_BUILD_OK steps=3 attempts=3` (`Build/release_all_1.1.31_local.log`),
  Windows-Paket `--verify` bestanden (`Build/package_verify_1.1.31.log`).
- Android-APK für arm64 gebaut und verifiziert (Version 1.1.31, Versionscode
  48); nicht auf einem Gerät geprüft.
- Update-Simulation 1.1.30 → 1.1.31 bestanden. Die Veröffentlichung ist mit Tag
  `v1.1.31` auf GitHub erfolgt und über die API geprüft.

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, aber kein Nachweis
  echten Spielspaßes. Die Werte brauchen eine Spielrunde mit echten Spielern.
- Android ist für 1.1.31 nicht auf einem Gerät geprüft.
- Kein Test über zwei echte Netze in diesem Lauf.
