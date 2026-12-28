# Plan: Folgeaufgaben für das nächste Release

Stand: 28. Dezember 2026, nach Release 1.1.75. Release 1.1.75 ist veröffentlicht; die zwei menschlichen Testrunden sind offen. Die Werkzeug-Aufgaben sind umgesetzt und geprüft; die offline prüfbaren Teile der Telefonrunde sind in `Docs/evidence/phone-offline-1.1.75/INDEX.md` belegt.

**Werkzeugstand für die Testrunden:**
- Telefon-Test in einem Schritt: `python Tools/run_phone_test_round.py` legt
einen Rundenordner mit ausfüllbarer `PRUEFLISTE.md` (Datum, Uhrzeit, Foto),
`photos/` und `diagnostics/` an, installiert die APK, prüft Installation und
Kaltstart, sammelt Geräteinfos, Log, Absturzpuffer und Sitzungsdaten aus dem
Spiel (`Saved/WS2/Perf.json`) und schreibt `diagnosebericht.md` und
`report.json`. `--prepare-only` erzeugt nur den Ordner; ohne Gerät meldet das
Skript `PHONE_TEST_ROUND_BLOCKED`. Vorlage: `Docs/Pruefliste-Telefon-LAN-Test.md`.
- Release-Abschluss in einem Schritt: `python Tools/release_finalize.py
--version <Version>` (Notizen/Doku prüfen → Tag → `release_all.py` → CI
abwarten → Doku-Schritt nach der Veröffentlichung prüfen → Endkontrolle);
`--dry-run` und `--verify-only` sind möglich, letzteres auch über den Workflow
`Release nachprüfen` (`workflow_dispatch`).
- Release-Doku und Paket-Prüfsumme: `Docs/Release/v1.1.75/manifest.json` ist die
zentrale Wertquelle für `Tools/release_docs.py --sync/--check-docs`;
`Tools/check_doc_facts.py` prüft Farbaussagen und Zahlen der aktuellen
Designdokumente; `Tools/package_android.py` trennt Laufzeit- und
Werkzeug-Prüfsumme (Schema 2), `Tools/check_android_release.py` meldet
Werkzeug-Drift ohne Paket-Neubau.

## 1. Menschliche Testrunde auf dem Telefon

**Ziel:** Prüfen, was ein Mensch nur mit dem Telefon sehen oder hören kann.

**Vorbereitung:**
- Die Android-Datei (APK) von Release 1.1.75 auf das Telefon installieren.
- Prüfen, dass der Titel `Version 1.1.75` zeigt.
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

**Umgesetzt im Repository:** `Tools/run_phone_test_round.py` (Ein-Schritt-Ablauf
mit Installationscheck, Kaltstart, Datensammlung, `diagnosebericht.md`,
`report.json`) und die Vorlage `Docs/Pruefliste-Telefon-LAN-Test.md`. Die
offline prüfbaren Teile sind für 1.1.75 vorbereitet: Musik- und SFX-Pegel
(`WS2.Audio.Binka40Probe`, `Tools/measure_binka_levels.py`),
Ergebnisbildschirm-Screenshots und der Zwei-Prozess-Beleg für den
Empfänger-Flash der Schelle, dokumentiert in
`Docs/evidence/phone-offline-1.1.75/INDEX.md`. Die Durchführung der Runde am
Telefon bleibt beim Nutzer.

## 2. LAN-Test mit zwei echten Geräten

**Ziel:** Prüfen, dass zwei Telefone oder PCs im selben Netzwerk (LAN) zusammen spielen können.

**Vorbereitung:**
- Zwei Geräte im selben WLAN oder Kabelnetz. Beide mit Version 1.1.75.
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

**Umgesetzt im Repository:** `Docs/Pruefliste-Telefon-LAN-Test.md` enthält die
LAN-Prüfpunkte mit Datum, Uhrzeit und Foto; der Rundenordner aus
`Tools/run_phone_test_round.py` nimmt sie mit auf. Die Durchführung mit zwei
Geräten bleibt beim Nutzer.

## 3. Ersatz für den Release-Rechner (Runner)

**Ziel:** Releases sind nicht mehr von einem einzigen PC abhängig.

**Umgesetzt im Repository:**
- Der Workflow liest die Runner-Labels aus der Repository-Variable
  `RELEASE_RUNNER_LABELS`. Ohne Variable gelten die bisherigen Labels
  `self-hosted, windows, x64, unreal-5.9`. Die Vorprüfung
  `Tools/check_release_workflow.py` prüft den Standard, und
  `Tools/test_release_runner_fallback.py` testet das Lesen der Labels.
- `Docs/Runner-Ersatz.md` beschreibt das Einrichten, die Auswahl über gleiche
  oder eigene Labels, die Wiederholung eines übersprungenen Workflow-Laufs und
  den lokalen Weg ohne Runner.

**Noch offen (nur der Nutzer):**
- Einen zweiten Windows-Rechner mit UE 5.9 als Runner registrieren und dort
  den Probelauf `python Tools/release_all.py --version <Version> --ue-root
  <Pfad> --stop-after-sim` machen.
- Dann die Labels dieses Runners prüfen und `RELEASE_RUNNER_LABELS` setzen
  oder löschen; danach den Tag pushen oder den Workflow-Lauf wiederholen.

## Reihenfolge

1. Telefon-Testrunde (zuerst, weil sie Entscheidungen für den Inhalt liefert).
2. LAN-Test mit zwei Geräten.
3. Release-Rechner-Ersatz (kann parallel zu 1 und 2 laufen).

## Offen für den Nutzer

- Termin für die Telefon-Testrunde festlegen.
- Zwei Geräte für den LAN-Test bereitstellen.
- Ersatz-Runner registrieren und die Labels prüfen sowie `RELEASE_RUNNER_LABELS` setzen oder löschen.
