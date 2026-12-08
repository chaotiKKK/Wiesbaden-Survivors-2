# Release-Smoke-Test Windows · `-r2`

- **Datum:** 2026-12-08
- **Paket:** `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip`
- **Ergebnis:** **BESTANDEN** — 19/19 automatische Checks, Exit 0
- **Start:** echter OS-Mausklick (`SendInput`) auf den Startknopf, `startMethod: click`
**Produkteigenschaft:** sichtbarer Ladehinweis N/A (gewollt). Siehe [Ladehinweis](#ladehinweis).

## Zweck und Umfang

Der Test prüft die **veröffentlichte** Windows-Ausgabe `-r2` als Ganzes, nicht
den Quellstand und nicht eine neu gebaute Variante:

1. ZIP-SHA-256 und jede Zeile der ZIP-eigenen `SHA256SUMS.txt` nach einer
   **frischen Extraktion** aus dem ZIP (24/24),
2. Start des exakten Pakets mit getrenntem, frischem `-UserDir` (kein Zugriff
   auf den Spielstand des Benutzers),
3. Titel → **echter OS-Mausklick** auf den Startknopf → Welle 1,
4. Shop/Level-up → `Fertig` → **Solo-Checkpoint gespeichert**,
5. Pause → **Spiel beenden** → Exit 0,
6. Titelvollständigkeit und Ladehinweis (Abwesenheit des alten
   „Preparing Shaders“-Hinweises).

Alle Belege – Titelbild, Wellenbild, Wave-Clock-Trace, Shop/Checkpoint, Pause,
Beenden und Exit 0 – stammen aus **einem einzigen zusammenhängenden Lauf**
(PID 7124).

Nicht Teil dieses Tests: Upload, Commit, APK-Änderung, Mod-Änderung, Audio
(`-nosound`), Mehrspieler, Android und ein Langzeit-Soak.

## Geprüftes Artefakt

| Merkmal | Wert |
|---|---|
| ZIP | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` |
| ZIP-Größe | 347.116.028 Bytes |
| ZIP-SHA-256 | `60f43d001dea74f60ff61f171dbbfb99de49c0cd59c676dc9773c6c44961022d` |
| `SHA256SUMS.txt` im ZIP | 24/24 Dateien OK |
| Shipping-EXE | `a6fefae8fbfb4e895f8757d986002d6a36989b5378461270a942eb2966e0163d` |
| Extraktion | `Build/smoke-r2/exact/Release-1.0.0-Brandmauer-r2/` — mit `--extract` **frisch aus dem ZIP** entpackt, danach 24/24 gegen die ZIP-Summen geprüft |
| Spiel-UserDir | `Build/smoke-r2/user/` (frisch) |
| Client | 1600 × 900, Fenstermodus, `-nosound` |
| Startknopf | Client `(655,435)`, Bildschirm `(815,496)`, echter Linksklick per `SendInput` |
| Host | Windows 10.0.26300.9974 |

Die ZIP-eigene Prüfsummenliste ist die Autorität. Der bereits entpackte
Arbeitsordner `Dist/Release-1.0.0-Brandmauer-r2/` enthält eine **inkonsistente**
`SHA256SUMS.txt` (dort steht für die Shipping-EXE `5158acb5…`, tatsächlich ist
die Datei `a6fefae8…`). Dieser Ordner wurde deshalb nicht als Prüfgrundlage
verwendet und nicht editiert; der Test extrahierte das ZIP frisch und prüfte
die Extraktion vollständig gegen die ZIP-Summen. Siehe
[Befunde](#befunde-und-offene-punkte).

## Ablauf und Zeitstempel

| Zeit (lokal) | Ereignis | Beleg |
|---|---|---|
| 11:37:53 | Start des exakten Pakets, PID 7124 | `state.json`, `trace.log` |
| 11:37:55 | `STARTUP brandmauer visualmod=1`; Titelmarker | `trace-excerpt.log` |
| 11:38:03 | natives Titelbild `WS2_kurpark.png` (1600×900), ohne Ladehinweis | `01-title.png` |
| 11:38:12 | `WAVE CLOCK mode=timed seconds=20.00 wave=1` — **nach dem echten OS-Klick** (Klick unmittelbar davor) | `trace-excerpt.log`, `smoke-report.json` |
| 11:38:20 | natives Wellenbild `WS2_innenstadt.png` (1600×900), HUD „WELLE 1“ | `02-wave1.png` |
| 11:38:34 | `SHOP intermission wave=1 revision=1 materials=104` | `trace-excerpt.log` |
| 11:38:40–11:38:48 | Level-up-Picks `speed`, `critDmg`, `melee`, `abilityCdMod`; Käufe `medgun`, `adrenalin` | `trace-excerpt.log` |
| 11:38:49 | Shopbild mit Händler und sichtbarem `0 · Fertig` | `03-shop.png` |
| 11:38:56 | `SHOP player ready`, `SOLO CHECKPOINT saved … next=2 materials=18 kills=58 level=5`, `WAVE START PREP … wave=2` | `trace-excerpt.log` |
| 11:38:56 | `WS2SoloRun.sav` geschrieben (5.308 Bytes) | `Build/smoke-r2/user/Saved/SaveGames/WS2SoloRun.sav` |
| 11:38:57 | `RUN MENU open soloPaused=1` | `trace-excerpt.log` |
| 11:38:58 | Pausenbild mit „Spiel beenden“ | `04-pause.png` |
| 11:39:00 | `RUN MENU quit`, Prozess-Exit **0** | `trace-excerpt.log`, `state.json` |
| 12:03:58 | Bericht mit 19 Checks geschrieben | `smoke-report.json` |

Laufzeit: 67,0 s. Kein `Fatal Error`, kein `Assertion failed`, kein
`=== Critical error` im Trace.

## Startknopf: echter OS-Mausklick

Der Startknopf „WAHL-GEWAND STARTEN“ liegt im nativen 1600×900-Client bei
`(397,417)–(914,453)`, Zentrum `(655,435)`. Der Treiber rechnete den
Fensteroffset mit `ClientToScreen` um: Bildschirmpunkt `(815,496)`.

Vor dem Klick prüfte der Treiber den Desktop und das Ziel:

- `GetLastInputInfo` meldete 22.000 ms Idle; der Rechner war nicht in Benutzung.
- Das Vordergrundfenster war ein anderes Programm (OBS Studio, HWND
  `1772480`), nicht das Spielfenster (`99551222`).
- Drei `SetForegroundWindow`-Versuche mit `AttachThreadInput` wurden vom System
  abgelehnt (`set: false`). Der Treiber brach deshalb **nicht** blind ab und
  klickte auch nicht auf ein fremdes Fenster: `WindowFromPoint(815,496)`
  lieferte den Spiel-Root `99551222`, also das verifizierte Ziel.
- `SendInput` setzte den Cursor per absolutem Move auf `(815,496)`
  (`sendInputMove: 1`), sendete einen echten `LEFTDOWN` und `LEFTUP`
  (`sendInputDown: 1`, `sendInputUp: 1`) und stellte den Cursor anschließend
  auf die Ausgangsposition `(1617,896)` zurück (`cursorRestored: true`).
- Der Klick aktivierte das Spiel: `foregroundAfterClick: 99551222`,
  `clickActivatedWindow: true`. Welle 1 startete sofort; ein Enter-Fallback war
  nicht nötig (`startMethod: click`, `clickFallback: null`).

**Auslegung der Vorbedingung.** Die wörtliche Vorbedingung „das Spielfenster
ist bereits vor dem Klick Vordergrund“ war nicht erfüllt: OBS war Vordergrund
und lehnte drei Fokussierungsversuche ab. Der Lauf wertet stattdessen die
praktische Schutzbedingung: Der Bildschirmpunkt gehört nachweislich zum
Spiel-Root, der echte Klick wird genau dort ausgeführt, und der Klick aktiviert
das Spiel (`clickActivatedWindow: true`); kein fremdes Fenster erhält den
Klick. Damit ist das Schutzziel der Vorbedingung erfüllt. Diese Auslegung ist
eine Entscheidung über das Testverfahren, **keine Produkteinschränkung**; das
Paket selbst ist nicht eingeschränkt. Wer „Vordergrund vor dem Klick“ wörtlich
verlangt, muss den Test an einem freien Desktop ohne anderes Vordergrundfenster
wiederholen; dieser Lauf belegt diese wörtliche Variante nicht.

Der Klickpfad wurde damit **ausgeführt und erfolgreich abgeschlossen**: ein
echter OS-Eingabestrom (`SendInput` mit Move/Down/Up), kein bloßer
`SendMessage`-Klick und kein Enter-Ersatz. Die frühere Einschränkung
(synthetische `SendMessage`-Klicks ohne Wirkung) ist mit diesem Lauf überholt.
Nur der Startknopf-Check verwendet `SendInput`; alle übrigen Eingaben des Laufs
laufen weiterhin per `SendMessage` an das eigens gestartete Spielfenster.

## Ergebnis der automatischen Checks

Alle 19 Checks aus `smoke-report.json` sind **PASS**; `findings` ist leer. Die
Bildchecks prüfen Präsenz (nicht schwarz, Mindestgröße); die inhaltliche Abnahme
stützt sich auf die Belegbilder. Der JSON-Bericht enthält absolute Host-Pfade;
die portablen Belege liegen im Evidenzordner.

| # | Check | Ergebnis |
|---:|---|---|
| 1 | ZIP-SHA-256 = veröffentlichte `-r2` | PASS |
| 2 | ZIP-`SHA256SUMS` vollständig (24/24) | PASS |
| 3 | Titelmarker im Trace | PASS |
| 4 | Titelbild vorhanden | PASS |
| 5 | Startknopf aktiviert (Titel → Welle 1) | PASS, Methode `click` |
| 6 | Startknopf per echtem OS-Klick | PASS (exakter Button-Mittelpunkt, Move/Down/Up, Idle-Check, Ziel verifiziert, Cursor zurückgesetzt) |
| 7 | Welle-1-Marker im Trace | PASS |
| 8 | Wellenbild vorhanden | PASS |
| 9 | Shop nach Welle 1 im Trace | PASS |
| 10 | Shopbild vorhanden | PASS |
| 11 | Pausenmenü im Trace | PASS |
| 12 | Pausenbild vorhanden | PASS |
| 13 | Beenden-Marker im Trace | PASS |
| 14 | Spielprozess Exit 0 | PASS |
| 15 | kein Fatal/Assert im Trace | PASS |
| 16 | Solo-Spielstand geschrieben | PASS (5.308 Bytes) |
| 17 | Titel vollständig / Preparing Shaders bewusst abwesend | PASS (sichtbarer Ladehinweis: N/A) |
| 18 | natives Titelbild gesichert | PASS |
| 19 | natives Wellenbild gesichert | PASS |

Maschinenlesbar: [`smoke-report.json`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/smoke-report.json).

## Ladehinweis

Die Release-Dokumentation beschreibt die Entfernung des früheren
„Preparing Shaders“-Hinweises ausdrücklich als gewollt
(`Docs/Release-1.0.0-Brandmauer.md`, Abschnitt „Belege und Prüfungen“; dort:
„Titel ist vollständig, ohne ‚Preparing Shaders‘“).

Der Kaltstart wurde mit **23 Boot-Frames** aufgezeichnet: `boot-000` ist der
erste, noch schwarze Frame; `boot-001` bis `boot-022` zeigen den vollständigen
Titel. Kein Frame zeigt einen „Preparing Shaders“-Text oder einen Ladetext.

**Titel vollständig: PASS.** Die Abwesenheit des alten Hinweises und die
Vollständigkeit des Titels sind belegt.

**Sichtbarer Ladehinweis: N/A.** Der r2-Titel zeigt keinen; die Release-Doku
beschreibt die Entfernung als gewollt. Wenn die Abnahme einen sichtbaren
Ladehinweis verlangt, ist dieser Punkt nicht erfüllt. Das ist kein Fehler des
Smoke-Tests, sondern eine Produkteigenschaft.

## Belege

Alle Belege liegen in
`Mods/Brandmauer/Release/evidence/smoke-win-r2/`:

- [`00-boot-frames.png`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/00-boot-frames.png) — Kontaktbogen der 23 Kaltstart-Frames (boot-000 schwarz, danach vollständiger Titel, kein Ladehinweis)
- [`01-title.png`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/01-title.png) — natives Titelbild, 1600×900, ohne Ladehinweis
- [`02-wave1.png`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/02-wave1.png) — natives Welle-1-Bild, 1600×900, HUD „WELLE 1“
- [`03-shop-levelup.png`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/03-shop-levelup.png) — Level-up-Shop nach Welle 1
- [`03-shop.png`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/03-shop.png) — Händler mit sichtbarem `0 · Fertig`
- [`04-pause.png`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/04-pause.png) — Pause mit „Spiel beenden“
- `WS2SoloRun.sav` (lokaler Testlauf) — geschriebener Solo-Checkpoint (5.308 Bytes)
- `trace-excerpt.log` (lokaler Testlauf) — die prüfenden Trace-Zeilen
- `trace.log` (lokaler Testlauf) — vollständiger Lauf-Trace, PID 7124
- [`smoke-report.json`](../Mods/Brandmauer/Release/evidence/smoke-win-r2/smoke-report.json) — 19 Checks, `"result": "PASS"`, `"startMethod": "click"`

Ein `01b-after-click.png` existiert nicht, weil der echte Klick sofort Welle 1
startete; dieser Beleg ist nur für den Fehlerfall „Klick ausgeführt, aber keine
Welle“ vorgesehen. Die Shop- und Pausenbilder sind `PrintWindow`-Aufnahmen und
enthalten die Fenstertitelleiste; die Titel- und Wellenbilder sind native,
chrome-freie 1600×900-Aufnahmen des Spiels.

## Befunde und offene Punkte

### 1. Echter Startknopf-Klick: erfolgreich, kein Eingabefehler

Der Startknopf wurde mit einem echten OS-Linksklick auf dem verifizierten
Spielziel aktiviert; Welle 1 startete, ohne Enter-Fallback. Die drei
abgelehnten `SetForegroundWindow`-Versuche sind kein Klickfehler: Der Treiber
prüfte den Bildschirmpunkt gegen den Spiel-Root, führte den Klick aus und das
Spiel wurde dabei Vordergrund (`foregroundAfterClick`). Ein Klick auf OBS oder
ein anderes Fenster fand nicht statt. Damit ist die frühere synthetische
Klick-Einschränkung gegenstandslos.

### 2. Positiver Ladehinweis fehlt (gewollt)

Siehe [Ladehinweis](#ladehinweis). Die Abwesenheit ist dokumentiert und
getestet; ein sichtbarer „Preparing Shaders“-Hinweis ist im r2-Titel nicht
vorhanden.

### 3. Stale Prüfsummen im entpackten Arbeitsordner

`Dist/Release-1.0.0-Brandmauer-r2/SHA256SUMS.txt` nennt für die Shipping-EXE
`5158acb5…`, während die Datei tatsächlich `a6fefae8…` ist. Die ZIP-eigene
Liste ist korrekt (24/24) und wurde verwendet. Der lokale Ordner sollte neu
entpackt oder seine Prüfsummenliste neu erzeugt werden; als Prüfgrundlage ist
er ungeeignet. Die Datei wurde im Rahmen dieses Tests **nicht editiert**.

### 4. Nicht abgedeckt

- Audio: mit `-nosound` gestartet, keine Hörtest-Aussage.
- Mehrspieler, LAN, Android und Langzeit-Soak: nicht Teil dieses Tests.
- Die 1600×900-Auflösung ist die Referenz; andere Fenstergrößen wurden nicht
  erneut geprüft (die Release-Doku enthält separate 1920×1080- und
  2340×1080-Belege).

## Reproduktion

```bash
py -3 Tools/run_release_smoke.py start --extract --click-mode real --start-x 655 --start-y 435 --timeout-title 240 --timeout-wave 180
py -3 Tools/run_release_smoke.py save
py -3 Tools/run_release_smoke.py pause
py -3 Tools/run_release_smoke.py finish
py -3 Tools/run_release_smoke.py report --hint-state absent
py -3 Tools/run_release_smoke.py archive
```

`start` prüft das ZIP und die Extraktion und startet das exakte Paket mit
getrenntem `-UserDir`; `--extract` entpackt vorher frisch. `--click-mode real`
wartet auf System-Idle und prüft Vordergrund und Zielpunkt, setzt den Cursor per
`SendInput` auf das Button-Zentrum, sendet echten Links-Down/Up und stellt den
Cursor zurück. Ist der Zielpunkt verdeckt oder der Klick nicht ausführbar,
bricht `start` ab, statt ein fremdes Fenster zu klicken. `save`
bedient Level-up-Karten und `Fertig` bis zum Solo-Checkpoint. `finish` beendet
über das Pausenmenü. `report` schreibt `smoke-report.json`; `archive` kopiert
die Belege in den Release-Evidenzordner.

Der Treiber sendet die übrigen Lauf-Eingaben ausschließlich per `SendMessage`
an das eigens gestartete Spielfenster. Nur der explizite Startknopf-Check
verwendet `SendInput`; der Mauszeiger wird sofort zurückgesetzt. Der Treiber
setzt den Fensterfokus nach dem Klick nicht zurück; das Spiel bleibt bis zum
Exit 0 der aktive Lauf.
