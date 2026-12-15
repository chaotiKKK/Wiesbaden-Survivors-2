# Mündungsquellen, Löschwasser und Ring – 1.1.26 (Windows und Android)

Branch `ws2/gamefeel-1.1.25-20261214`, Basis ist das veröffentlichte Release
1.1.25. Version 1.1.26, Android-Versionscode 43 (vorher 42).

## Neu in 1.1.26

- **Alle Effekte starten am gezeichneten Rohr.** Mündungsfeuer, Projektile,
  Kettenblitze und Wasserstrahlen nutzen den gerenderten Waffenumfang. Der
  Mündungspunkt ist das vordere Ende der Modellbox, nicht mehr ein fester
  Versatz aus der Waffendefinition.
- **Löschwasser aus der Düse.** Der Strahl beginnt am vorderen Ende des
  gezeichneten Schlauchs. Zwei Löschwasserwaffen halten eigene Ströme pro
  Ringplatz und Waffenkennung.
- **Wasser trifft Gegner sichtbar.** Der Strahl spritzt am nächsten getroffenen
  Gegner in Brusthöhe. Der Schaden nutzt weiter die volle, deckungsgekürzte
  Reichweite (bis zu vier Frontziele).
- **Kompakter Ring.** Radius 56, Höhe 60, Modellgröße 0,72. Die gehaltene
  Waffe bleibt im Ring; der Knochen-Callback montiert nur noch Waffen ohne
  Ringplatz an die Hand.
- **Kettenwaffen.** Eigener Mündungsfunke am Rohr und getrennte Blitzfarben für
  Blitzableiter (blau), Tesla (türkis) und Leg-Neroberg (violett). Alle drei
  behalten das Tesla-Modell.
- **Prüfwerkzeug erweitert.** `-ws2muzzleproof=1` prüft zusätzlich fünf
  Fusionsrezepte, den Wasserstrahl der Heldenfähigkeit und eine laufende Welle
  mit Dauerfeuer und Waffenwechsel im Strahl. `-ws2muzzleclienttrace` prüft die
  Darstellung auf einem LAN-Client.

## Prüfungen

- Editor-Build: `PASS editor`, `Result: Succeeded`.
- Unreal-Automation: 107 Tests, alle `Success`, darunter der neue
  `WS2.Combat.WeaponRing.GripMount` (Ringwaffe bleibt nach Knochen-Update im
  Ring). Beleg: `Saved/WS2/MuzzleProof/automation_full.log`.
- Mündungs-Prüflauf 1280×720: 60 Aufnahmen, 60 geprüft, Exit 0.
  - Kettenwaffen: 4/3/5 Sprünge. Der sichtbare erste Blitz und der neue
    Mündungsfunke liegen exakt am Mündungs-Cue (`delta=0.0000`).
  - Fusionswaffen: Gewitterstrahl und Eisschrot starten am
    Modellvorderende (`fire_emitter_tip_delta=0.0000`). Dart-Fusionen sind
    geworfen und haben kein gezeichnetes Rohr.
  - Wasserfähigkeit: Strahl beginnt an der Düse
    (`emitter_tip_delta=0.0000`).
  - Laufende Welle: zwei getrennte Strahlen, `tip_delta=0.0000` in allen
    12 Proben, nach Waffenwechsel im Strahl noch ein Strahl.
- Mündungs-Prüflauf 1024×768: ebenfalls 60/60, `tip_delta=0.0000`.
- LAN-Client: Host und Client als getrennte Prozesse über 127.0.0.1. Der Client
  zeichnet beide Ströme aus den beiden eigenen Ringdüsen
  (`streams=2`, `tip_delta=0.000`), Belege `client.trace` und
  `host_client.trace`.
- Sichtprüfung der Aufnahmen: Ring, zwei Strahlen, Kettenblitze mit Funke,
  Fusion und laufende Welle sind sichtbar.

## Build und Pakete

- Windows-Shipping-Build: `PASS`, `Result: Succeeded`.
- Windows BuildCookRun: `PASS`, `BUILD SUCCESSFUL`, Staging
  `Dist/Release-1.1.26`.
- Windows-Paket: 24 Payload-Dateien, `--verify` und `--check-docs` bestanden.
- Android ARM64 Shipping (ETC2): `Android package verified`, Version 1.1.26,
  Versionscode 43.
- Paket-Smoke-Test: Solo-Lauf `kurpark` bis Welle 20 mit Sieg
  (`RUN OUTCOME outcome=victory wave=20 kills=571`), Manifest 24/24.

## Noch offen

Update-Simulation 1.1.25 auf 1.1.26, Tag und Veröffentlichung. Diese Punkte
werden nach dem Upload in `Docs/Release/v1.1.26/NOTIZEN.md` und `HANDOFF.md`
eingetragen.
