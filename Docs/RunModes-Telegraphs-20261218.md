# Endlosmodus, tägliche Herausforderung und klare Boss-Telegramme (18. Dezember 2026)

Umgesetzt und belegt für 1.1.43, ohne Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43` oder veröffentlichten Paketen und ohne neue Binär-Assets.
Belege: [Docs/evidence/runmodes-telegraphs-20261218/INDEX.md](evidence/runmodes-telegraphs-20261218/INDEX.md).

## Endlosmodus und tägliche Herausforderung

- **Laufmodus:** `EWS2RunMode { Standard, Endless, Daily }` in `WS2RunState.h`;
  Hilfen in `WS2RunModes.h` (Daily-Seed aus UTC-Datum, Modus-Optionen,
  Warnnamen, Endlos-Limit 999). Der Standardlauf behält Seeds, Formeln,
  Shop-Angebote, Checkpoints und Profile unverändert.
- **Titel und Start:** Zweite Titelzeile mit `ENDLOSMODUS` und `TÄGLICH`
  (`WS2TitleMenu.cpp`); `StartEndless`/`StartDaily` im `WS2PlayerController`;
  `StartSolo` hängt `?ws2mode=...&ws2seed=...` an. `WS2GameMode` liest
  `?ws2mode=`/`-ws2runmode=` und `?ws2seed=`/`-ws2runseed=`; Startup-Trace
  `RUN MODE mode=... seed=... date=... hero=... arena=...`.
- **Daily:** Feste Arena `kurpark`, Held `Leonidas`, Datums-Key `YYYY-MM-DD`
  (UTC) und daraus deterministischer 31-Bit-Seed (18.12.2026:
  `1323782819`). Der optionale Seed-Schalter überschreibt den Tages-Seed nur
  für Tests/Reproduktion.
- **Endless:** Frischer 31-Bit-Seed pro Lauf (per Seed-Option reproduzierbar),
  Ziel 999 Wellen (`ceiling=999`), kein Victory, Boss alle 5 Wellen,
  Gegner-/Boss-Skalierung läuft nach Welle 20 linear weiter.
- **Profile und Checkpoints:** `WS2Profile` speichert `BestEndlessWave`,
  `BestEndlessKills`, `DailyDateKey`, `DailyBestWave`, `DailyBestKills` getrennt
  von den Standard-Bestwerten. Endlos/Daily speichern keine Solo-Checkpoints.
- **Lokaler Bestwert:** `WS2RunModes::UpdateBestResult` und
  `UpdateDailyBestResult` wählen die höhere Welle bzw. bei gleicher Welle mehr
  Kills; der Daily-Bestwert gilt nur für sein UTC-Datum und startet am Folgetag
  neu. `CommitProfile` nutzt die Helfer; `PROFILE loaded/saved` protokolliert
  `endlessBestWave`, `dailyDate`, `dailyBestWave`. HUD und Ergebnisbild zeigen
  `Bestwelle` bzw. `Heute Welle`.
- **HUD:** `WELLE n · ENDLOS` bzw. `WELLE n · TÄGLICH`, Meta-Zeile mit Modus,
  Seed und Datum, Ergebnisbild-Schalter für Endlos/Täglich.

## Klare Boss-Telegramme, gebündelte Schadenszahlen, Offscreen-Pfeile

- **Boss-Callout:** Unter der Bossleiste erscheint die Warnung mit lesbarem
  Musterlabel, Restzeit und Konterhinweis (`BossWarningText`,
  `BossWarningHint`, `BossWarningSecondsLeft` in `WS2GameState.cpp`/`WS2Hud.cpp`).
  Labels: u. a. `VORSTOSS`, `STEINREGEN`, `GEYSIRE`, `KREUZSTRAHLEN`,
  `LASERRASTER`, `ORBITMINEN`, `SCHOCKWELLE`, `SCHROTSALVE`, `SPIRALE`,
  `SCHALLRINGE`; bestehende Weltpfade und Ingress-Chevrons bleiben erhalten.
  Der zweizeilige Konterhinweis lief in der ersten Sichtprobe unten aus der Box;
  `WrapTextAt_Lambda` (400 px Desktop, 440 px mobil) behebt das, die neue
  Aufnahme zeigt `Nicht stehen bleiben` vollständig in der Karte.
- **Gebündelte Schadenszahlen:** `AWS2Crowd::ShouldMergeDamageNumber` bündelt
  gleiche Kritart im Radius 72 Einheiten und Zeitfenster 0,35 s, zählt `Hits`
  und setzt den Alterungstimer zurück; die HUD zeigt `Summe ×N`.
- **Offscreen-Pfeile:** `AWS2Crowd::GetThreatMarkers` liefert Bosse/Elites
  immer und reguläre Gegner bei höchstens 6 lebenden Gegnern;
  `OffscreenIndicators::PlaceEdgeArrow` klemmt bis zu 8 Pfeile mit 24-px-Dedup
  an den Bildrand, Bosse/Elites mit Label `BOSS`/`ELITE`. Trace-Schalter
  `-ws2offscreentrace=1` schreibt `OFFSCREEN ARROWS count=... threats=...`.

## Prüfungen

- **Build:** `python Tools/release_build.py --version 1.1.43 --step editor
  --ue-root D:/Epic-Unreal/UE_5.9` → `RELEASE_BUILD_OK`, Exit 0.
- **Automation:** `WS2.` komplett **144/144 `Success`**, 0 `Fail`; neue Tests
  `WS2.Gameplay.RunModes.DailySeed` (gleicher UTC-Tag gleicher Seed, Folgetag
  anderer Seed, 999-Limit, Modus-/Warnlabels), `WS2.Combat.DamageNumbers.Bundle`
  (Bündeln, Krit-Trennung, Radius, Zeitfenster) und `WS2.Hud.OffscreenIndicators`.
- **Python:** `242 Tests OK (skipped=1)`; `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`; `--check-docs` → `DOC_ARTIFACTS_OK`.
- **Headless-Spieltest Endlos:** `-ws2runmode=endless -ws2runseed=20261218
  -ws2wavecadenceproof=19 -ws2fast=100 -ws2auto=60 -ws2quit=30`; Trace
  `RUN MODE endless seed=20261218 ceiling=999`, Wellen 19–21, `WAVE CLOCK
  mode=timed ... wave=21`, danach Auto-Quit nach 30 s; kein `RUN OUTCOME`,
  kein Victory, kein `ARENA COMPLETE`.
- **Headless-Spieltest Daily:** Zwei Läufe mit getrennten `-UserDir`-Ordnern
  liefern `RUN MODE mode=daily seed=1323782819 date=2026-12-18 hero=Leonidas
  arena=kurpark`, dieselbe Run-ID `5753324D6F6465524EE752A3B118AD5C` und
  dieselben Wellen-1-Shop-Angebote `[Schaumfächer] [Zeitschleife]
  [Arbeitshandschuhe] [Analysebrille]`.
- **WARP-Sichtprüfung (1280×720, Software-D3D12):**
  `title_main.png` zeigt `ENDLOSMODUS` und `TÄGLICH` (`TITLE PROOF DONE
  fails=0`); `daily_hud2.png` zeigt `WELLE 1 · TÄGLICH` und die Meta-Zeile
  `TÄGLICH 2026-12-18 · Seed 1323782819 · Heute 1`; `boss_warning_hud.png`
  zeigt `GEYSIRE · 0,3 s` mit `Nicht stehen bleiben` sowie Offscreen-Chevrons
  am unteren Rand; Trace `OFFSCREEN ARROWS count=3..5 threats=3..6` im
  Boss-Lauf und `count=1..6` im Daily-Lauf.
- **Lokaler Bestwert (Nachprüfung 18.12.2026):** Editor-Build erneut
  `RELEASE_BUILD_OK` (Exit 0, `build_editor_localbest.log`); Automation
  `WS2.Gameplay.RunModes` **2/2 `Success`** (`DailySeed`, `LocalBest`, Exit 0,
  `automation_localbest.log`). Headless-Proof `-ws2runoutcomeproof=solo`: Daily
  speichert `PROFILE saved: mode=2 seed=1323782819 ... dailyDate=2026-12-18
  dailyBestWave=1`, `RUN OUTCOME PROOF HELD ... storedBest=1 ... dailyBest=1`
  und `RESULT ... PASS`; ein Neustart mit demselben `-UserDir` lädt
  `PROFILE loaded: ... dailyDate=2026-12-18 dailyBestWave=1` mit demselben Seed
  `1323782819`. Endlos (`-ws2runmode=endless -ws2runseed=20261218`) speichert
  `endlessBestWave=1` und liefert `HELD ... storedBest=1 endlessBest=1` sowie
  `RESULT ... PASS`. Die Proof-Prozesse enden ohne Screenshot-Schalter nicht
  selbst und wurden nach `PASS` gestoppt. Belege:
  [Docs/evidence/runmodes-localbest-20261218/INDEX.md](evidence/runmodes-localbest-20261218/INDEX.md).
- **Grenzen:** WARP statt Hardware-GPU; kein physisches Touch-/Android-Gerät,
  keine Hörabnahme. Visuell geprüft sind Titelmenü, Daily-HUD, Boss-Callout
  und Offscreen-Pfeile; die übrigen Warnlabel sind über den Automationstest
  abgedeckt. Der lokale Bestwert wurde headless über Proof-Läufe und
  Profile-Neustart geprüft, nicht erneut per Screenshot.
