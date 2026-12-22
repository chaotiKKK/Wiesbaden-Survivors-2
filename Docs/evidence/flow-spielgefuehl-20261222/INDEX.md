# Sichtbelege Flow-Spielgefühl (22. Dezember 2026)

Sechs Screenshots und die zugehörigen Trace- und Markerlogs aus dem
`stageone`-HUD-Proof des Endstands (`Build/p14_build.log`). Beide Läufe
nutzten je ein eigenes `-UserDir` und starteten mit leerem Trace; die echten
`Saved/SaveGames` blieben unberührt. Desktop: 1920×1080, `-ws2proof=stageone
-ws2arenaevents=1` (Prozess-PID 15444). Touch: 1280×720 mit
`-ws2touchcontrols -ws2mobilehudproof` (Prozess-PID 30688). Beide Läufe
enthalten `STAGE ONE HUD PROOF DONE result=PASS fails=0`; die letzte Zeile
des Traces ist danach das reguläre `LOGOUT WS2PlayerController_0 pawn=1
players=0`.

| Datei | Größe | Inhalt | Proof / Log |
| --- | --- | --- | --- |
| `desktop/stageone_flow1.png` | 2.120.168 B | Desktop 1920×1080, Flow-Stufe 1: blauer 3-Bogen-Kreis mit dunkler Kontur am Boden um Leonidas, Callout `IM FLUSS · STUFE 1/3` / `Kette 4 · noch 11 bis ZUGABE` mit blauem Akzentstreifen oben mittig | `desktop/flow_markers.log`: `STAGEONE CHECK name=flow_callout1 pass=1`, `flow_callout1_sub pass=1`; `STAGEONE TEXT tag=stageone_flow_callout1 ... pos=(861.5,20.0) size=(200.0,27.0) ... inside=1 fits=1` |
| `desktop/stageone_flow2.png` | 2.128.576 B | Desktop, Flow-Stufe 2: oranger 6-Bogen-Kreis, Callout `IM FLUSS · STUFE 2/3` / `Kette 9 · noch 6 bis ZUGABE` | `desktop/flow_markers.log`: `STAGEONE CHECK name=flow_callout2 pass=1`, `flow_callout2_sub pass=1`; `pos=(860.0,20.0) size=(203.0,27.0) ... inside=1 fits=1` |
| `desktop/stageone_zugabe_build.png` | 2.199.347 B | Desktop, Flow-Stufe 3: goldener Vollring mit 4 Kronen-Balken, darüber Banner `DEINE ZUGABE IST BEREIT`; kein eigener Callout | `desktop/flow_markers.log`: `STAGEONE CHECK name=flow_callout3_hidden pass=1` |
| `mobile/stageone_flow1.png` | 1.128.578 B | Touch 1280×720, Stufe 1: blauer 3-Bogen-Kreis (teilweise unter den Proof-Karten), Callout `IM FLUSS · STUFE 1/3` / `Kette 4 · noch 11 bis ZUGABE` oben mittig bei (541 / 8), `inside=1 fits=1` | `mobile/flow_markers.log`: `flow_callout1 pass=1`, `flow_callout1_sub pass=1`; `stageone_flow_callout1 ... pos=(541.0,8.0) size=(200.7,27.0)` |
| `mobile/stageone_flow2.png` | 1.125.209 B | Touch, Stufe 2: oranger 6-Bogen-Kreis, Callout `IM FLUSS · STUFE 2/3` / `Kette 9 · noch 6 bis ZUGABE` bei (539,5 / 8) | `mobile/flow_markers.log`: `flow_callout2 pass=1`, `flow_callout2_sub pass=1` |
| `mobile/stageone_zugabe_build.png` | 1.145.464 B | Touch, Stufe 3: goldener Vollring mit Kronen-Balken, Banner `DEINE ZUGABE IST BEREIT` | `mobile/flow_markers.log`: `flow_callout3_hidden pass=1`; `STAGE ONE HUD PROOF DONE result=PASS fails=0` |
| `desktop/trace.log` | 990.360 B (3.602 Zeilen) | Vollständiger Trace des Desktop-Endlaufs (PID 15444; `FLOW stage=`, `STAGEONE STATE step=flow1/2/3`, alle Checks) | enthält `STAGE ONE HUD PROOF DONE result=PASS fails=0`, danach nur das Logout |
| `mobile/trace.log` | 1.036.598 B (3.757 Zeilen) | Vollständiger Trace des Touch-Endlaufs (PID 30688) | enthält `STAGE ONE HUD PROOF DONE result=PASS fails=0`, danach nur das Logout |
| `desktop/flow_markers.log` | 8.580 B (58 Zeilen) | Gefilterte Flow-Marker des Desktop-Endlaufs (Checks, Texte, Zustände, Proof-Ende) | `flow_callout1/2/3_hidden pass=1`, `fails=0` |
| `mobile/flow_markers.log` | 8.052 B (54 Zeilen) | Gefilterte Flow-Marker des Touch-Endlaufs | `flow_callout1/2/3_hidden pass=1`, `fails=0` |

## Sichtprüfung

Alle sechs Screenshots wurden per Auge angesehen (Endstand nach dem
Review-Umbau). Das Bild ist gegenüber dem vorherigen Build unverändert:
Stufe 1 zeigt drei klare Bögen in Blau, Stufe 2 sechs Bögen in Orange mit
Lücke, Stufe 3 einen geschlossenen goldenen Ring mit vier nach außen
stehenden Kronen-Balken. Die dunkle Kontur trennt die Aura vom Pflaster; der
Callout steht auf Desktop und Touch über der obersten Karte und überdeckt
weder Wellenkarte noch Menü-Button oder Koop-Signalbanner. Auf Touch liegen
die großen Kopfgeld-/Elite-Karten des Proof-Zustands wie bisher über der
Spielfigur; die Aura ist seitlich und unten sichtbar.
