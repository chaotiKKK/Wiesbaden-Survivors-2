# Sichtbelege 1.1.70: Ergebnisstatistik und Option „Bildschirm-Erschütterung aus“ (25. Dezember 2026)

Echte Slate-Screenshots aus dem laufenden Spiel, aufgenommen mit
`UnrealEditor-Cmd.exe ... -game -RenderOffscreen -dx12 -sm6 -WARP
-AllowSoftwareRendering` und je Lauf frischem `-UserDir` im Temp-Ordner (die
echten `Saved/SaveGames` blieben unberührt). Die Bilder sind direkte
Proof-Ausgaben ohne Handbearbeitung. Stand: 1.1.70-Editor-Build vom
25. Dezember 2026 mit dem scrollbaren Touch-Ergebnisbildschirm
(`Build/release_editor.log`, zusätzlich `Build/build_editor_1.1.70_r3.log`).
Desktop 1920×1080 bzw. 1280×720, Touch 1600×720 mit
`-ws2touchcontrols -ws2mobilehudproof`; Text 100 % und 135 %
(`-ws2textpercentproof=135`, Engine-Log `WS2 TEXT PERCENT PROOF requested=135
applied=135 (not saved)`).

Touch-Panel: Bei `-ws2touchcontrols` (`bMobileLayout`) zeigt der
Ergebnis-Bildschirm das Panel in voller Designbreite (760 px) in einem
`SScrollBox` mit sichtbarer Scrollleiste statt in einem geschrumpften
`SScaleBox`; deshalb ist im 720-px-Ausschnitt jeweils nur der sichtbare Teil
des scrollbaren Inhalts zu sehen. Die Belege zeigen die Lage oben (100 %), den
per Proof-Aufruf `-ws2runoutcomescroll=1` (ohne Animation) an den Anfang des
Quellen-Blocks gescrollten Ausschnitt (135 %) und das Ende
(`-ws2runoutcomescroll=2`, Bericht und Buttons). Der Niederlage-Proof scrollt
selbst ohne Animation zum Quellen-Block und danach zum Todes-Coach. Die acht Bilder stammen
aus sieben Läufen; jedem Lauf liegen sein Log (`*.log`) und seine Proof-Trace
(`*_trace.txt`) bei (der Niederlage-Lauf liefert zwei Bilder,
`result_defeat_touch135.png` und `result_defeat_touch135_coach.png`).

| Datei | Auflösung / Größe | Inhalt | Proof / Log |
| --- | --- | --- | --- |
| `options_shake_off.png` | 1280×720, 1.455.776 B | Optionen, `LESBARKEIT UND FARBEN`: Zeile `Bildschirm-Erschütterung aus  ·  AN` direkt unter `Angriffswarnung für normale Gegner  ·  AUS`; Hilfetext nennt `BILDSCHIRM-ERSCHÜTTERUNG AUS unterdrückt Kamera-Impulse (Wackeln und Schub durch Waffen, Treffer, Explosionen und Boss-Aktionen) vollständig`. | `options_shake_off_trace.txt`: `UI PROOF BUTTON tag=options_shake_off found=1 text="Bildschirm-Erschütterung aus  ·  AN" pos=(377.6,447.3) size=(506.2,31.3) viewport=1280x720 inside=1 textInside=1 textFits=1 enabled=1`, `OPTIONS SHAKE PROOF row="Bildschirm-Erschütterung aus  ·  AN" enabled=1 help=1 result=PASS`, `OPTIONS SHAKE PROOF DONE fails=0`; `options_shake_off.log`. |
| `result_victory_desktop.png` | 1920×1080, 1.195.622 B | Siegpanel Desktop (natürlicher Lauf, eine Quelle): zwischen `Beste Waffe: Löschwasserstrahl · 91 Schaden` und dem Bericht steht der Block `SCHADEN JE QUELLE` mit `Löschwasserstrahl · 91 Schaden · 100 %`; Überschrift, Zeile, Bericht und Buttons (`Erneut spielen`, `Zum Hauptmenü`) überdecken sich nicht. | `result_victory_desktop_trace.txt`: `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS reason=terminal_held_and_clean_run_restarted`; `result_victory_desktop.log`. |
| `result_victory_desktop_multisource.png` | 1920×1080, 1.195.119 B | Siegpanel Desktop mit Mehrquellen-Daten (`-ws2proofmultidamage=1`): `SCHADEN JE QUELLE` zeigt fünf sortierte Waffenzeilen (`Dienstpistole · 12500 Schaden · 23 %`, `Schrotflinte · 9800 Schaden · 18 %`, `MP Rheingau · 7600 Schaden · 14 %`, `Kettenkanone · 6100 Schaden · 11 %`, `Scharfschützengewehr · 4900 Schaden · 9 %`) und die Sammelzeile `Weitere Quellen (6) · 13298 Schaden · 25 %`; kein Text überdeckt sich, Bericht und Buttons vollständig sichtbar. | `result_victory_desktop_multisource_trace.txt`: `RUN OUTCOME PROOF MULTIDAMAGE seeded=1 weapons=8 ability=4200 unattributed=900 total=54100`, `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS`; `result_victory_desktop_multisource.log`. |
| `result_victory_touch100.png` | 1600×720, 794.496 B | Siegpanel Touch (Text 100 %, Scroll-Layout, Ansicht oben): Kopf, Fortschritt, Ziel, Beste Waffe und der vollständige Block `SCHADEN JE QUELLE` mit fünf sortierten Waffenzeilen und `Weitere Quellen (6) · 13306 Schaden · 25 %`; Scrollleiste rechts sichtbar, keine Überdeckung. | `result_victory_touch100_trace.txt`: `RUN OUTCOME PROOF MULTIDAMAGE seeded=1 weapons=8 ability=4200 unattributed=900 total=54100`, `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS`; `result_victory_touch100.log`. |
| `result_victory_touch100_end.png` | 1600×720, 829.217 B | Siegpanel Touch (Text 100 %, Scroll-Layout, per `-ws2runoutcomescroll=2` ans Ende gescrollt): Block `SCHADEN JE QUELLE` mit fünf Zeilen und `Weitere Quellen (6) · 13310 Schaden · 25 %`, Bericht, `Bericht speichern/kopieren` sowie `Erneut spielen` und `Zum Hauptmenü` vollständig im 720-px-Ausschnitt; keine Überdeckung. | `result_victory_touch100_end_trace.txt`: `RUN OUTCOME PROOF MULTIDAMAGE seeded=1 …`, `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS`; `result_victory_touch100_end.log`. |
| `result_victory_touch135.png` | 1600×720, 823.459 B | Siegpanel Touch (Text 135 %, Scroll-Layout, per `-ws2runoutcomescroll=1` an den Anfang des Quellen-Blocks gescrollt): `SCHADEN JE QUELLE` mit fünf umgebrochenen Waffenzeilen und `Weitere Quellen (6) · 13306 Schaden · 25 %`, darunter Bericht und Buttons; Zeilen überdecken sich nicht und bleiben lesbar. | `result_victory_touch135_trace.txt`: `RUN OUTCOME PROOF MULTIDAMAGE seeded=1 …`, `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS`; `result_victory_touch135.log`: `WS2 TEXT PERCENT PROOF requested=135 applied=135 (not saved)`. |
| `result_defeat_touch135.png` | 1600×720, 751.933 B | Niederlagepanel Touch (Text 135 %, Scroll-Layout, Proof-Scroll zum Quellen-Block): `SCHADEN JE QUELLE` mit fünf umgebrochenen Waffenzeilen und `Weitere Quellen (6) · 13231 Schaden · 24 %`, direkt darunter `TODES-COACH` mit `Brut · Kontakt · 110 Schaden` und Tipp, darunter Beginn des Berichts; keine Überdeckung. | `result_defeat_touch135_trace.txt`: `DEATH HUD MULTIDAMAGE seeded=1 weapons=8 ability=4200 unattributed=900 total=54100`, `DEATH HUD CHECK name=death_title pass=1`, `death_cause pass=1`, `death_tip pass=1`, `DEATH HUD PROOF EXIT result=PASS fails=0`; `result_defeat_touch135.log`: `WS2 TEXT PERCENT PROOF requested=135 applied=135 (not saved)`. |
| `result_defeat_touch135_coach.png` | 1600×720, 786.702 B | Derselbe Niederlage-Lauf, Proof-Scroll zum `TODES-COACH`: Todes-Coach vollständig, Bericht, `Bericht speichern/kopieren`, `Erneut spielen` und `Zum Hauptmenü` vollständig sichtbar; oben angeschnitten die letzte Zeile des Quellen-Blocks (`24 %`); keine Überdeckung. | Gleiche Trace wie `result_defeat_touch135.png` (zweites Bild `death_coach.png` desselben Proof-Laufs). |

Die Mehrquellen-Daten setzt der nicht ausgelieferte Proof-Schalter
`-ws2proofmultidamage=1` über den echten Laufzähler-Pfad
(`AWS2Crowd::AddRunDamageForProof`) zusammen: acht Waffen (12500, 9800, 7600,
6100, 4900, 3700, 2600, 1800 = 40900), Heldenschaden 4200 und Schaden ohne
Zuordnung 900 ergeben 54100; dazu kommt der echte Waffenschaden des
Fixture-Laufs (Löschwasserstrahl, je Lauf 31 bis 110), der mit den seedierten
Waffen summiert wird. Top fünf bleiben einzeln, die übrigen fünf Quellen
(3 seedierte Waffen, Heldenfähigkeit, Ohne Zuordnung) plus der reale
Löschwasserstrahl bilden zusammen `Weitere Quellen (6)`.

## Startparameter (Auszug)

Gemeinsame Lauf-Flags: `-game -RenderOffscreen -dx12 -sm6 -WARP
-AllowSoftwareRendering -NoVSync -nosplash -nosound -nop4 -unattended -nopause
-ws2nofocuspause -ws2noupdate -ws2autoquality=0 -ws2shot=-1
-ExecCmds=DisableAllScreenMessages` sowie `-UserDir`, `-abslog` und
`-ws2trace` je Lauf. Proof-Läufe schreiben ihr Bild und ihre Proof-Zeile selbst;
das Aufnahme-Skript beendet sie nach Bild und Proof-Zeile, der Options-Lauf
beendet sich selbst (`QuitGame`).

- Sieg Desktop: `L_Arena?autostart=1?arena=kurpark?hero=leonidas -ForceRes
  -ResX=1920 -ResY=1080 -ws2noboss=1 -ws2wavecap=1 -ws2wavequeue=16
  -ws2fast=40 -ws2noevents -ws2threat=1 -ws2runoutcomeproof=victory_quick
  -ws2outcomehold=4.0 -ws2runoutcomeshotdelay=1.5 -ws2runoutcomeshot=<absoluter Pfad>`.
- Sieg Desktop Mehrquellen: wie Desktop, zusätzlich `-ws2proofmultidamage=1`.
- Sieg Touch 100 %: wie Desktop Mehrquellen, aber `-ResX=1600 -ResY=720
  -ws2touchcontrols -ws2mobilehudproof` (ohne `-ws2runoutcomescroll`).
- Sieg Touch 100 % Ende: wie Touch 100 %, zusätzlich `-ws2runoutcomescroll=2`.
- Sieg Touch 135 %: wie Touch 100 %, zusätzlich `-ws2textpercentproof=135
  -ws2runoutcomescroll=1`.
- Niederlage Touch 135 %: wie Touch 135 % (ohne `-ws2runoutcomescroll` und
  ohne `-ws2runoutcomeproof`), stattdessen `-ws2proof=death
  -ws2proofmultidamage=1 -ws2proofdir=<Verzeichnis>`; der Proof schreibt
  `death_breakdown.png` und `death_coach.png`, die unverändert als
  `result_defeat_touch135.png` bzw. `result_defeat_touch135_coach.png`
  abgelegt sind.
- Optionsmenü: `-ForceRes -ResX=1280 -ResY=720 -ws2optionsproof
  -ws2shakeoffproof -ws2shakeoptionsproof -ws2proofdir=<dieses Verzeichnis>`
  (`-ws2shakeoffproof` schaltet die Option nur für den Proof-Lauf an und
  speichert sie nicht).
