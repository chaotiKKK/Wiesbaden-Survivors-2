# Plan: Folgeaufgaben für das nächste Release

Stand: 26. Dezember 2026, nach Release 1.1.70.

Dieser Plan ist nur eine Liste. Keine der Aufgaben ist begonnen.

## 1. Menschliche Testrunde auf dem Telefon

**Ziel:** Prüfen, was ein Mensch nur mit dem Telefon sehen oder hören kann.

**Vorbereitung:**
- Die Android-Datei (APK) von Release 1.1.70 auf das Telefon installieren.
- Prüfen, dass der Titel `Version 1.1.70` zeigt.
- Telefon laden, WLAN an, Ton an. Andere Apps schließen.

**Schritte und Prüfpunkte:**
1. **Musik BINKA 40:** Eine Runde starten und 2 Minuten zuhören. Hörbar? Klar? Kein Knistern? Nicht zu leise gegen die Spielgeräusche?
2. **Flash-Empfänger:** Den Flash-Empfänger im Lauf auslösen (Item aufnehmen und benutzen). Wirkung sichtbar? Anzeige im HUD stimmt?
3. **Spielgefühl:** Bewegen, zielen, schießen, ausweichen. Reagiert die Steuerung sofort? Ruckelt das Bild?
4. **Ergebnisbildschirm:** Eine Runde beenden. Die Liste „SCHADEN JE QUELLE“ mit dem Finger scrollen. Alle Zeilen lesbar? Nichts abgeschnitten? Schließen klappt?
5. **Zwei Läufe:** Einmal gewinnen, einmal verlieren. Beide Ergebnisbildschirme prüfen.

**Bestanden, wenn alle Punkte zutreffen:**
- Jeder der 5 Prüfpunkte ist mit `gut` bewertet.
- Kein Absturz, kein Einfrieren, kein Verlust der Steuerung in beiden Läufen.
- Musik ist hörbar und klar; kein Tonfehler.
- Der Ergebnisbildschirm lässt sich komplett scrollen; jede Zeile ist lesbar.
- Die Prüfliste ist ausgefüllt; jeder Fehler hat Datum, Uhrzeit und ein Foto.

**Nicht bestanden bei:** Absturz, Einfrieren, fehlender Musik, nicht bedienbarem Ergebnisbildschirm oder einem blockierenden Fehler. Kleine Schönheitsfehler werden notiert und sind kein Abbruch.

**Wer:** Eine Person mit dem Telefon.

## 2. LAN-Test mit zwei echten Geräten

**Ziel:** Prüfen, dass zwei Telefone oder PCs im selben Netzwerk (LAN) zusammen spielen können.

**Vorbereitung:**
- Zwei Geräte im selben WLAN oder Kabelnetz. Beide mit Version 1.1.70.
- Auf dem Host: Firewall-Regel wie im `Docs/LAN_VALIDATION_RUNBOOK.md` (Abschnitt 1).
- IP-Adresse des Hosts notieren (z. B. aus den Netzwerkeinstellungen).
- Beide Geräte laden; Bildschirm bleibt an.

**Schritte und Prüfpunkte:**
1. **Beitritt:** Host wählt **Spiel starten → LAN eröffnen**. Gast wählt **LAN suchen** oder gibt die IP ein und tippt **Verbinden**. Beide Figuren stehen in der Wartelobby? Der Gastgeber startet.
2. **Zwei Wellen:** Zusammen bis nach Welle 2 spielen. Auf beiden Geräten: gleiche Welle, gleiche Gegnerzahl, gleiche Stufenaufstiege? Bewegung und Schüsse des anderen sichtbar?
3. **Händlerpause:** Beide wählen in der Pause. Klappt der Kauf? Startet die nächste Welle erst, wenn beide **Fertig** gewählt haben?
4. **Trennen und wieder verbinden:** Der Gast geht über **Menü** zum Titel und tritt derselben Partie wieder bei. Läuft die Partie weiter? Ist der Gast wieder in derselben Welle?
5. **Rollen tauschen:** Wenn möglich, einmal mit vertauschten Rollen wiederholen (Host wird Gast).

**Bestanden, wenn alle Punkte zutreffen:**
- Beide Geräte finden sich und der Gast tritt in höchstens 2 Minuten bei.
- Beide spielen zwei volle Wellen ohne Abbruch; Welle und Stufenaufstiege stimmen auf beiden Geräten überein.
- Die Händlerpause funktioniert; beide kommen in dieselbe nächste Welle.
- Nach dem Trennen bleibt die Partie beim Host stehen; der Gast tritt derselben Partie wieder bei.
- Kein Absturz und kein Verbindungsfehler auf beiden Geräten.
- Eine Notiz mit Datum, Geräten, Version, Ergebnis je Punkt und Fehlern mit Foto liegt vor.

**Nicht bestanden bei:** Kein Beitritt in 2 Minuten, unterschiedliche Wellen, Abbruch der Partie beim Trennen, Absturz oder ein blockierender Fehler. Für den automatischen Nachweis gilt zusätzlich das Merge-Urteil aus Abschnitt 4 des Runbooks (`PASS` nur, wenn beide Seiten `PASS` melden und die Welle übereinstimmt).

**Wer:** Zwei Personen oder ein Gerät plus ein PC.

## 3. Ersatz für den Release-Rechner (Runner)

**Ziel:** Releases sind nicht mehr von einem einzigen PC abhängig.

Hinweis: Der "Runner" ist der Rechner, der das Release baut. Der bisherige Runner `WS2-HP-UE59` ist offline.

**Schritte:**
1. Einen zweiten Rechner mit Unreal Engine 5.9 einrichten (siehe `Docs/BUILD-UE59.md`). Oder den bisherigen Rechner wieder online bringen.
2. Dort einen Probelauf mit `python Tools/release_all.py --version <Version> --ue-root <Pfad> --stop-after-sim` machen. Dieser Befehl baut, verpackt, prüft Größe und Update-Simulation und endet mit `RELEASE_ALL_LOCAL_OK ... (not published)`. Er lädt nichts hoch und ändert kein GitHub-Release. Er prüft aber auch nicht, ob der Git-Baum sauber ist und ob das Tag stimmt. Die Windows-Dateien landen in `Dist/`. Die Android-Dateien landen standardmäßig in `D:/WS2-Android-<Version>`, die Simulation in `D:/WS2-Update-Sim-<Version>`.
3. Eine kurze Anleitung in `Docs/` schreiben: Wie man auf den Ersatz wechselt.
4. Hinweis: `release_all.py` hat den Schalter `--draft-only`. Er führt den vollen Veröffentlichungsweg bis zu einem geprüften Entwurf (Draft) aus. Der Entwurf bleibt privat und wird nicht veröffentlicht. Der Lauf endet mit `RELEASE_ALL_DRAFT_OK`. `--draft-only` und `--stop-after-sim` dürfen nicht zusammen stehen.

**Fertig, wenn:** Der Probelauf ist grün, und die Anleitung steht im Repository.

**Bekannt:** Der Release-Workflow (`.github/workflows/windows-release.yml`) startet bei jedem Tag `v*` und läuft nur auf einem Rechner mit den Labels `self-hosted, windows, x64, unreal-5.9`. Der Ersatz-Rechner braucht dieses Label, sonst startet der Workflow dort nicht. Der Workflow ruft `release_all.py` mit `--skip-build --skip-sim` auf und veröffentlicht das Release danach.

**Wer:** Eine Person mit Zugang zu beiden Rechnern.

## Reihenfolge

1. Telefon-Testrunde (zuerst, weil sie Entscheidungen für den Inhalt liefert).
2. LAN-Test mit zwei Geräten.
3. Release-Rechner-Ersatz (kann parallel zu 1 und 2 laufen).

## Offen für den Nutzer

- Termin für die Telefon-Testrunde festlegen.
- Zwei Geräte für den LAN-Test bereitstellen.
- Entscheiden, welcher Rechner der Ersatz-Runner wird.
