# Sichtbelege Rundenfortschritt (22. Dezember 2026)

Sechzehn Screenshots aus dem laufenden Spiel, aufgenommen mit
`UnrealEditor.exe ... -game -RenderOffscreen -dx12 -sm6 -WARP
-AllowSoftwareRendering` und je Lauf eigenem `-UserDir` (die echten
`Saved/SaveGames` blieben unberührt). Desktop: 1280×720. Touch: 1600×720 mit
`-ws2touchcontrols -ws2mobilehudproof -ws2interfacescale=100`. Elf
Einzel-Screenshots stammen vom Stand `Build/p9_build3.log`; der Touch-Sieg bei
135 % (`touch/victory_result_135.png`) und die vier Koop-Screenshots stammen
vom Endstand `Build/p11_build.log`.

| Datei | Auflösung / Größe | Inhalt | Proof / Log |
| --- | --- | --- | --- |
| `desktop/wave_card.png` | 1280×720, 824.308 B | Wellenkarte Kurpark, Welle 1: `WELLE 1`, `WELLEN 0/20 · Nächster Boss: Welle 5`, leere Balkenspur | `desktop_wave/engine.log`: `HUD PROOF STATE ... wave=1`; Shot-Modus Exit 0 |
| `touch/wave_card.png` | 1600×720, 1.005.762 B | Wellenkarte Kurpark, Welle 1: `WELLE 1`, `0/20 · Boss 5`, leere Balkenspur | `touch_wave/engine.log`: `HUD PROOF STATE ... wave=1`; Exit 0 |
| `desktop/wave_card_progress.png` | 1280×720, 1.211.857 B | Welle 6: `WELLE 6`, `WELLEN 5/20 · Nächster Boss: Welle 10`, Balken 25 % belohnungsgrün gefüllt | `progress_desktop/engine.log`: `HUD PROOF STATE ... wave=6`; Exit 0 |
| `touch/wave_card_progress.png` | 1600×720, 1.425.181 B | Welle 6: `WELLE 6`, `5/20 · Boss 10`, Balken 25 % belohnungsgrün gefüllt | `progress_touch/engine.log`: `HUD PROOF STATE ... wave=6`; Exit 0 |
| `desktop/wave_card_high.png` | 1280×720, 1.111.863 B | Welle 20: `WELLE 20`, `9 s \| 1 Gegner aktiv`, Balken 95 % belohnungsgrün gefüllt, längste Zeile `WELLEN 19/20 · Letzte Welle: Arena-Abschluss` vollständig in der Karte | `progress_high_desktop/engine.log`: `PROOF SLOWMO factor=0.05 wave=20`, `HUD PROOF STATE ... wave=20`; Exit 0 |
| `touch/wave_card_high.png` | 1600×720, 1.468.729 B | Welle 20: `WELLE 20`, `9 s`, Balken 95 % belohnungsgrün gefüllt, `19/20 · Boss 20` vollständig in der Karte | `progress_high_touch/engine.log`: `PROOF SLOWMO factor=0.05 wave=20`, `HUD PROOF STATE ... wave=20`; Exit 0 |
| `desktop/victory_result.png` | 1280×720, 710.561 B | Siegpanel: `WELLEN 20/20 · Arena abgeschlossen`, `Profil-Level 1 auf 11`, volle Bilanz, gefüllter Balken | `desktop_victory/engine.log`: `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS` |
| `touch/victory_result.png` | 1600×720, 828.830 B | Siegpanel Touch: Track, Bilanz, zweizeilige Beste-Waffe-Zeile, Buttons vollständig | `touch_victory/engine.log`: `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS` |
| `touch/victory_result_135.png` | 1600×720, 775.387 B | Siegpanel Touch bei 135 % Textskalierung (Endstand): Track, achtzeilige Abschlussbilanz samt sichtbarer Medaillenzeile, Ziel, Beste Waffe und Buttons vollständig sichtbar, keine Überlappung | `touch135_victory/engine_final.log`: `WS2 TEXT PERCENT PROOF requested=135 applied=135 (not saved)`, `RUN OUTCOME SHOT role=SOLO run=1 outcome=victory`, `RUN OUTCOME PROOF RESULT mode=victory_quick result=PASS` |
| `desktop/defeat_result.png` | 1280×720, 395.497 B | Niederlagepanel: `WELLEN 0/20 · Nächster Boss: Welle 5`, Ziel, Beste Waffe, Todes-Coach, Buttons | `desktop_defeat/engine.log`: `RUN OUTCOME PROOF RESULT mode=solo result=PASS` |
| `touch/defeat_result.png` | 1600×720, 498.055 B | Niederlagepanel Touch: Todes-Coach-Tipp zweizeilig, Buttons sichtbar | `touch_defeat/engine.log`: `RUN OUTCOME PROOF RESULT mode=solo result=PASS` |
| `touch/defeat_result_135.png` | 1600×720, 508.782 B | Niederlagepanel Touch bei 135 % Textskalierung: Todes-Coach-Tipp dreizeilig vollständig (`… 20 % Abklingzeit zurück`), Buttons sichtbar, keine Überlappung | `touch135_defeat/engine.log`: `WS2 TEXT PERCENT PROOF requested=135 applied=135 (not saved)`, `RUN OUTCOME PROOF RESULT mode=solo result=PASS` |
| `coop/host_wave5.png` | 1280×720, 1.184.011 B | Koop Host Desktop, Welle 5: Wellenkarte `WELLE 5`, `WELLEN 5/20 · Nächster Boss: Welle 10`, Balken 25 %, 2 Spieler | `coop/host-markers.log`: `RUN COOP PROOF PROGRESS step=5 ... players=2`, `RUN PROGRESS SHOT role=HOST ... wave=5 cleared=5 target=20` |
| `coop/client_wave5.png` | 1600×720, 1.030.078 B | Koop Client Touch, Welle 5: Wellenkarte `WELLE 5`, kompakt `5/20 · Boss 10`, Balken 25 % | `coop/client-markers.log`: `RUN PROGRESS VIEW role=CLIENT ... wave=5 cleared=5 target=20 fraction=0.250 ... track=[5/20 · Boss 10]`, `RUN PROGRESS SHOT role=CLIENT ... wave=5` |
| `coop/host_result.png` | 1280×720, 660.356 B | Koop Host Desktop, Siegpanel: `WELLEN 20/20 · Arena abgeschlossen`, volle Bilanz mit `Arena-Medaille: Bronze`, Buttons `Erneut spielen`/`Zum Hauptmenü` | `coop/host-markers.log`: `RUN COOP PROOF CLIENT_VERDICT received=1 result=PASS ... progressDisplay=[...] summaryDisplay=[...]`, `RUN COOP PROOF CLIENT_ACCEPTED run=1 clientResult=PASS displayMatch=1 ...`, `RUN COOP PROOF RESULT mode=coop result=PASS reason=coop_progress_and_summary_client_confirmed ... clientVerdictReceived=1 clientVerdictPass=1` |
| `coop/client_result.png` | 1600×720, 831.668 B | Koop Client Touch, Siegpanel bei 135 % Textskalierung: vollständige achtzeilige Bilanz samt `Arena-Medaille: Bronze`, Ziel, Beste Waffe, Gast-Hinweis `Warte auf den Gastgeber.` und `Zum Hauptmenü` | `coop/client-markers.log`: `RUN PROGRESS VIEW role=CLIENT ... outcome=victory ... medal=1`, `RUN COOP PROOF CLIENT result=PASS clientOk=1 sent=1 override=[] run=1 ... wave=20 cleared=20 target=20 ... track=[20/20 · Arena geschafft] resultTrack=[WELLEN 20/20 · Arena abgeschlossen] summary=[...] progressDisplay=[WELLEN 20/20 · Arena\nabgeschlossen] summaryDisplay=[...]` |

## Koop-Negativläufe (Endstand `Build/p11_build.log`, nur Client-Flag)

| Datei | Größe | Inhalt |
| --- | --- | --- |
| `coop/negative_fail_host_markers.log` | 4.815 B | `RUN COOP PROOF CLIENT_VERDICT received=1 result=FAIL ...`, `RUN COOP PROOF RESULT mode=coop result=FAIL reason=client_verdict_failed ... clientVerdictReceived=1 clientVerdictPass=0 clientVerdictRun=1` |
| `coop/negative_fail_client_markers.log` | 3.168 B | `RUN COOP PROOF CLIENT result=FAIL clientOk=1 sent=1 override=[fail] run=1 outcome=victory wave=20 cleared=20 target=20 ...` |
| `coop/negative_suppress_host_markers.log` | 3.962 B | `RUN COOP PROOF HOST_HUD ...` ohne `CLIENT_VERDICT`, danach `RUN COOP PROOF RESULT mode=coop result=FAIL reason=client_verdict_missing ... clientVerdictReceived=0 clientVerdictPass=0 clientVerdictRun=0` |
| `coop/negative_suppress_client_markers.log` | 3.186 B | `RUN COOP PROOF CLIENT result=SUPPRESSED clientOk=1 sent=0 override=[suppress] run=1 outcome=victory wave=20 ...` (kein RPC gesendet) |
| `coop/negative_mismatch_host_markers.log` | 4.847 B | `RUN COOP PROOF CLIENT_VERDICT received=1 result=PASS ... summaryDisplay=[... [forced mismatch]]`, danach `RUN COOP PROOF RESULT mode=coop result=FAIL reason=client_verdict_hud_mismatch ... clientVerdictReceived=1 clientVerdictPass=1 clientVerdictRun=1` |
| `coop/negative_mismatch_client_markers.log` | 3.180 B | `RUN COOP PROOF CLIENT result=PASS clientOk=1 sent=1 override=[mismatch] ...` (sendet verfälschten `summaryDisplay`) |

Rohlogs: `Build/coop-proof-negative-{fail,suppress,mismatch}/{host,client}.log`;
Stdout `Build/coop_{fail,suppress,mismatch}_stdout.log`.

## Startparameter (Auszug)

- Wellenkarte Welle 1: `-ws2invuln=1 -ws2noboss=1 -ws2shot=-1 -ws2proof=shot
  -ws2proofshot=wave_card.png -ws2proofdelay=2.5 -ws2proofdir=<desktop|touch>`
- Wellenkarte mit Fortschritt (Welle 6): `-ws2noboss=1 -ws2invuln=1
  -ws2campaignproof -ws2campaignproofmove -ws2campaignproofevade
  -ws2campaignproofstrategy=ranged -ws2campaignproofrunseed=1146
  -ws2campaignproofwaves=6 -ws2wavecap=6 -ws2wavequeue=16 -ws2fast=10
  -ws2noevents -ws2threat=1 -ws2shot=-1 -ws2proof=shot
  -ws2proofshot=wave_card_progress.png -ws2proofdelay=33
  -ws2proofdir=<desktop|touch>`
- Wellenkarte hoher Fortschritt (Welle 20, längste Zeile): gleiche
  Kampf-Proof-Flags mit `-ws2campaignproofwaves=20 -ws2proofslowmo=0.05
  -ws2proofslowmowave=20`, `-ws2proofshot=wave_card_high.png` und
  `-ws2proofdelay=160` (Desktop, Timeout 230 s) bzw. `165` (Touch, Timeout
  290 s); Proof wird bei Welle 20 (`19/20`, 95 %) eingefroren.
- Sieg: `-ws2noboss=1 -ws2wavecap=1 -ws2wavequeue=16 -ws2fast=40 -ws2noevents
  -ws2threat=1 -ws2runoutcomeproof=victory_quick -ws2outcomehold=2.0
  -ws2runoutcomeshot=<absoluter Pfad> -ws2shot=-1`
- Niederlage: `-ws2noboss=1 -ws2fast=6 -ws2runoutcomeproof=solo
  -ws2outcomehold=2.0 -ws2runoutcomeshot=<absoluter Pfad> -ws2shot=-1`
- Textskalierung 135 % (Touch, Sieg und Niederlage): zusätzlich
  `-ws2textpercentproof=135` (gilt nur für diesen Lauf, wird nicht gespeichert;
  Log: `WS2 TEXT PERCENT PROOF requested=135 applied=135 (not saved)`).
- Koop (zwei getrennte Prozesse auf einem PC über Loopback): Host Desktop
  1280×720 `L_Arena?autostart=1?arena=kurpark?hero=leonidas ...
  -ws2testhost=1 -ws2runoutcomeproof=coop -ws2requirepeer=1 -ws2outcomehold=3.0
  -ws2runoutcomeshot=<host_result.png> -ws2runprogressshot=<host_wave5.png>
  -ws2runprogresswave=5`; Client Touch 1600×720 `L_Arena?arena=kurpark ...
  -ws2touchcontrols -ws2mobilehudproof -ws2textpercentproof=135
  -ws2testjoin=127.0.0.1:7793 -ws2runoutcomeproof=coop
  -ws2outcomehold=3.0 -ws2runoutcomeshot=<client_result.png>
  -ws2runprogressshot=<client_wave5.png> -ws2runprogresswave=5`; beide mit
  eigenem `-UserDir`, Port 7793, WARP/Offscreen. Der Host wartet auf den Gast
  (`-ws2requirepeer=1`), startet die Runde mit beiden Spielern und spielt den
  Fortschritt 0 → 5 → 10 → 20 mit 123 Kills und natürlichem Sieg durch. Der
  Client sendet sein Urteil mit echten HUD-Werten/-Texten per Server-RPC an den
  Host (`RUN COOP PROOF CLIENT`); der Host wartet höchstens 8 s darauf und
  meldet nur mit empfangenem PASS `RUN COOP PROOF RESULT ... result=PASS`.
  Negative Läufe: Client zusätzlich mit `-ws2coopverdict=fail` (Client meldet
  FAIL, Host `result=FAIL reason=client_verdict_failed`),
  `-ws2coopverdict=suppress` (kein RPC, Host nach 8 s `result=FAIL
  reason=client_verdict_missing`) oder `-ws2coopverdict=mismatch` (PASS mit
  verfälschtem `summaryDisplay`, Host `result=FAIL
  reason=client_verdict_hud_mismatch`).
- Die Outcome-Proofs laufen ohne `-ws2quit`, weil das den Proof-Modus
  ungültig macht; nach `result=PASS` beendet `timeout -k 5 35` den Prozess
  (Koop: 85 s Host, 82 s Client). Die Wellenkarten-Proofs beenden sich selbst
  mit Exit 0.

Logs und Stdout liegen unter `Build/progress-visual-20261222/<lauf>/engine.log`
bzw. `stdout.log` für die Läufe `desktop_wave`, `touch_wave`,
`progress_desktop`, `progress_touch`, `progress_high_desktop`,
`progress_high_touch`, `desktop_victory`, `touch_victory`, `desktop_defeat`,
`touch_defeat`, `touch135_victory` und `touch135_defeat`; der Touch-Sieg bei
135 % auf dem Endstand nutzt `touch135_victory/engine_final.log`. Der Koop-Lauf
liegt unter `Build/coop-progress-20261222/` (`host.log`, `client.log`, `shots/`),
Stdout `Build/coop_run_stdout.log`; die Negativläufe unter
`Build/coop-proof-negative-{fail,suppress,mismatch}/`.
Die gefilterten Marker stehen in `coop/host-markers.log`, `coop/client-markers.log`
und `coop/negative_{fail,suppress,mismatch}_{host,client}_markers.log`.

## Ergebnis der Sichtprüfung

Auf dem Endstand (`Build/p11_build.log`) sind in den Koop-Screenshots und im
Touch-Sieg bei 135 % keine Überlappungen oder abgeschnittenen Texte sichtbar;
das gilt ebenso für die elf verbliebenen Einzel-Screenshots vom Stand
`Build/p9_build3.log`; fünf Aufnahmen stammen vom Endstand `Build/p11_build.log`
(der Touch-Sieg bei 135 % wurde ersetzt, weil die alte Aufnahme die verdeckte
Zeile `Arena-Medaille: Bronze` zeigte). Die Wellenkarte zeigt bei
Welle 1 (0/20) erwartungsgemäß nur die dunkle Balkenspur; bei Welle 6 (5/20,
25 %) und Welle 20 (19/20, 95 %) sind Balkenfüllung (Belohnungsgrün) und
Track-Zeile auf Desktop und Touch klar sichtbar, ebenso der volle Balken
(100 %) in den Siegpanels. Bei Welle 20 ist die längste Zeile vollständig:
Desktop `WELLEN 19/20 · Letzte Welle: Arena-Abschluss`, Touch `19/20 · Boss 20`.
Die Touch-Ergebnispanels sind bei 100 % und 135 % Textskalierung vollständig,
samt sichtbarer Buttons; bei 135 % skaliert das Panel über `SScaleBox`
(`ScaleToFit`, `DownOnly`) passend herunter. Der zuvor bei 135 % abgeschnittene
Todes-Coach-Tipp (`… 20 % Abklingzeit zurück`) ist im Screenshot
`touch/defeat_result_135.png` vollständig sichtbar. Im Koop-Lauf stimmten alle
numerischen Fortschritts- und Bilanzfelder zwischen Host und Client überein
(`run=1 outcome=victory wave=20 cleared=20 target=20 fraction=1.000 bestBefore=0
best=20 levelBefore=1 level=11 xp=223 newBest=1 applied=1 medal=1 unlocked=...`);
Host-Track `WELLEN 20/20 · Arena abgeschlossen` und Client-Track
`20/20 · Arena geschafft` unterscheiden sich nur als beabsichtigte
Desktop-/Touch-Kurzform, Ergebnis-Track und Abschlussbilanz sind identisch. Die
bei 135 % zuvor verdeckte Zeile `Arena-Medaille: Bronze` ist im Client-Panel
sichtbar und überlappt nicht mehr mit `Ziel`. Der Client sendete seine echten
HUD-Werte und Anzeige-Texte (`progressDisplay`, `summaryDisplay`) per Server-RPC;
der Host meldete PASS erst nach `RUN COOP PROOF CLIENT_VERDICT received=1
result=PASS` und `CLIENT_ACCEPTED ... displayMatch=1`. Im Negativlauf mit
`-ws2coopverdict=fail` endete er mit `result=FAIL
reason=client_verdict_failed` (`clientVerdictReceived=1 clientVerdictPass=0`),
mit `-ws2coopverdict=suppress` mit `result=FAIL
reason=client_verdict_missing` (`clientVerdictReceived=0 clientVerdictPass=0`),
mit `-ws2coopverdict=mismatch` mit `result=FAIL
reason=client_verdict_hud_mismatch` (`clientVerdictReceived=1
clientVerdictPass=1`). Gefundene Defekte und Fixes stehen in
`Docs/Rundenfortschritt-20261222.md`. Nicht geprüft: echtes Telefon, andere
Touch-Skalierung/Textgröße als 100 % und 135 %, physisches zweites Gerät (der
Koop-Test nutzte zwei getrennte Prozesse auf einem PC über Loopback).
