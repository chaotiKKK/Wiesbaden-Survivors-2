# Wiesbaden Survivors 2 · 1.1.56 (Windows und Android)

Stand 23. Dezember 2026. 1.1.56 ist ein Layout-Update für Mobilgeräte:
Wellenanzeige und Gegneranzeige stehen gemeinsam oben rechts, die
Aktionsbuttons und der Menü-Knopf liegen unten rechts. Der Mittelbereich
bleibt frei zum Sehen. Desktop-Steuerung, Balance und Spielinhalte bleiben
unverändert. Version 1.1.56, Android-Versionscode 73.

## Das ist neu

### Mobiles HUD rechts oben

- **Rechtsbündige Gruppe:** Wellenkarte, Vorschau, Kopfgeld, Elite-/Boss-Leiste,
  Warnungen und Callouts stehen auf Touch-Geräten jetzt rechtsbündig oben
  rechts, direkt links neben der Gegner-/Statistik-Karte
  (`GEGNER` / `BESIEGT` / `MATERIAL`).
- **Mitte frei:** Die Heldkarte bleibt oben links. Der obere HUD-Stapel hält
  unten Platz für den Menü-Knopf und die Aktionsbuttons frei und skaliert bei
  Bedarf herunter, damit nichts überlappt.
- **Schrift und HUD:** Die Anordnung ist bei 100 % sowie bei 135 % Schrift und
  HUD 80 % geprüft. Im Low-Vision-Modus bleibt die Gegnerkarte wie bisher
  ausgeblendet; der Stapel nutzt dann die volle rechte Breite mit größerem
  Abstand nach unten.
- **Desktop unverändert:** Die Desktop-Anordnung mit zentriertem Wellenstapel
  bleibt gleich.

### Touch-Steuerung unten rechts

- **Aktionsbuttons unten rechts:** Y/L/X/B/R/A sitzen in der unteren rechten
  Ecke. Ein fester unterer Abstand hält die Beschriftungen auch bei 135 %
  Schrift vollständig sichtbar.
- **Menü-Knopf:** Der Menü-Knopf liegt jetzt über dem Aktionsblock unten
  rechts und nicht mehr oben rechts neben der Gegneranzeige.
- **Einhand und Linkshänder:** Beim Einhand-Rechts-Profil liegt der ganze
  Bedienblock unten rechts. Das Steuerkreuz bleibt links über dem virtuellen
  Stick; Linkshänder- und Einhand-Links-Profile bleiben im oberen Band, damit
  sie nicht mit dem Stick kollidieren.
- **Layout-Prüfung:** `WS2.UI.Layout` prüft die rechte HUD-Gruppe und ihre
  Abstände zur Heldkarte mit den neuen Konstanten.

### Unverändertes Spiel

- Balance, Waffen, Gegner, Arenen, Bosse, Klang und Haptik entsprechen 1.1.55.
- Keine Änderung an Desktop-HUD, Gamepad, Tastatur/Maus oder LAN-Koop-Regeln.

## Prüfungen und Belege

- **Build:** Editor-Build `PASS`; Shipping-, Editor- und BuildCookRun-Releasebau
  sowie Android-Paket und Windows-Paket laufen über `Tools/release_all.py`.
- **Automation:** `WS2.UI.Layout` und `WS2.Input.Touch` mit 8/8 Erfolgen;
  zusätzlich der komplette `WS2`-Automationslauf.
- **Sichtprüfung:** WARP-Screenshots bei 1600×720 mit 100 % sowie mit 135 %
  Schrift und HUD 80 %: Wellen-/Gegneranzeige rechts oben, Aktionsbuttons und
  Menü unten rechts, Beschriftungen vollständig, keine Überlappung mit der
  Heldkarte oder untereinander.
- **Statische Prüfung:** `Tools/check_touch_controls.py` und
  `git diff --check` ohne Befund.

## Offene Punkte

- **Manuelle Spielprüfung:** Kein Mensch hat eine vollständige Runde mit 1.1.56
  gespielt.
- **Gerätegebunden:** Die 1.1.56-APK (Versionscode 73) ist noch nicht auf einem
  echten Android-Gerät installiert und bedient worden. Die Sichtprüfung lief
  auf dem PC mit WARP.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; Bau und
  Veröffentlichung laufen deshalb lokal über den Draft-first-Pfad von
  `Tools/release_all.py`.
