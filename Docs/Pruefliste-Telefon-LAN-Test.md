# Prüfliste Telefon- und LAN-Test (Vorlage)

Diese Vorlage gilt für die menschlichen Testrunden aus
`Docs/Plan-Naechstes-Release.md`. Der Ein-Schritt-Ablauf
`python Tools/run_phone_test_round.py` legt pro Runde einen eigenen Ordner mit
einer ausfüllbaren `PRUEFLISTE.md`, `photos/` und `diagnostics/` an und füllt
den automatischen Teil (Installation, Kaltstart, Log, Geräteinfos,
Sitzungsdaten, Screenshot). Die Prüfpunkte unten bleiben Handarbeit.

## Kopfdaten

- **Datum:** ____.____.________  **Beginn (Uhrzeit):** ________  **Ende:** ________
- **Prüfer/in:** ____________________  **Telefonmodell:** ____________________
- **Android-Version:** ________  **ADB-Seriennummer:** ____________________
- **Spielversion laut Titel:** 1.1.75 (Versionscode 92)  **Titel zeigt Version 1.1.75:** [ ] ja [ ] nein
- **WLAN/LAN:** Host-IP ____________________  Gast-IP ____________________  Firewall-Regel gesetzt: [ ] ja [ ] nein

## A. Telefon-Testrunde (ein Gerät)

| Nr. | Prüfpunkt | Datum | Uhrzeit | Ergebnis (gut/Fehler) | Beobachtung | Foto/Datei |
| --- | --- | --- | --- | --- | --- | --- |
| T1 | Musik BINKA 40: 2 Minuten zuhören – hörbar, klar, kein Knistern, nicht zu leise? | | | | | |
| T2 | Flash-Empfänger: im Lauf auslösen (Item aufnehmen und benutzen) – Wirkung sichtbar, HUD-Anzeige stimmt? | | | | | |
| T3 | Spielgefühl: bewegen, zielen, schießen, ausweichen – sofortige Reaktion, kein Ruckeln? | | | | | |
| T4 | Ergebnisbildschirm: Liste „SCHADEN JE QUELLE“ mit dem Finger scrollen – alle Zeilen lesbar, nichts abgeschnitten, Schließen klappt? | | | | | |
| T5 | Zwei Läufe: einmal gewinnen, einmal verlieren – beide Ergebnisbildschirme prüfen, kein Absturz/Einfrieren/Steuerungsverlust? | | | | | |

**Bestanden, wenn:** alle 5 Prüfpunkte mit `gut` bewertet sind, kein Absturz,
kein Einfrieren und kein Verlust der Steuerung in beiden Läufen auftritt, die
Musik hörbar und klar ist, der Ergebnisbildschirm komplett scrollbar ist und
die Prüfliste ausgefüllt ist.

**Ergebnis Telefonrunde:** [ ] bestanden  [ ] nicht bestanden  **Unterschrift/Kürzel:** ____________________

## B. LAN-Test mit zwei Geräten

| Nr. | Prüfpunkt | Datum | Uhrzeit | Host-Ergebnis | Gast-Ergebnis | Beobachtung | Foto/Datei |
| --- | --- | --- | --- | --- | --- | --- | --- |
| L1 | Beitritt: Host „Spiel starten → LAN eröffnen“, Gast „LAN suchen“ oder IP eingeben – in höchstens 2 Minuten in der Wartelobby? | | | | | | |
| L2 | Zwei Wellen: gleiche Welle, gleiche Gegnerzahl, gleiche Stufenaufstiege, Bewegung/Schüsse des anderen sichtbar? | | | | | | |
| L3 | Händlerpause: Kauf klappt, nächste Welle startet erst nach „Fertig“ beider Geräte? | | | | | | |
| L4 | Trennen und wieder verbinden: Gast geht über Menü zum Titel und tritt derselben Partie bei – Partie läuft weiter, gleiche Welle? | | | | | | |
| L5 | Rollen tauschen: einmal Host/Gast vertauscht wiederholen – kein Absturz, kein Verbindungsfehler? | | | | | | |

**Bestanden, wenn:** Beitritt in höchstens 2 Minuten, zwei volle Wellen mit
gleicher Welle/Gegnerzahl/Stufenaufstiegen, Händlerpause funktioniert,
Wiederbeitritt in dieselbe Partie klappt, kein Absturz oder Verbindungsfehler
auf beiden Geräten und die Notiz mit Datum, Geräten, Version, Ergebnis je Punkt
und Fehlern mit Foto vorliegt.

**Ergebnis LAN-Test:** [ ] bestanden  [ ] nicht bestanden  **Unterschrift/Kürzel:** ____________________

## C. Automatische Belege je Runde

- `photos/` – Screenshot aus dem Kaltstart, weitere Fotos ergänzen.
- `diagnostics/check-report.json` – Ergebnis des Gerätechecks (Version, Hash,
  Kaltstart, Vordergrund, Abstürze, ANR).
- `diagnostics/logcat.txt`, `diagnostics/logcat-crash.txt` – Log und Absturzpuffer.
- `diagnostics/device-info.txt` – Geräteinfos (Modell, Android, ABI, Batterie, Paket).
- `diagnostics/session/` – Sitzungsdaten aus dem Spiel inklusive
  `Saved/WS2/Perf.json` (falls das Spiel sie geschrieben hat).
- `diagnosebericht.md`, `report.json` – Zusammenfassung und Maschinenbericht.

**Hinweis:** Jeder Fehler braucht Datum, Uhrzeit und ein Foto. Fotos im Ordner
`photos/` der jeweiligen Runde ablegen und in der Spalte „Foto/Datei“ eintragen.
