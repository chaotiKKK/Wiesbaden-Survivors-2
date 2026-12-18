# Tester-Feedback 18. Dezember 2026 (1.1.45)

Stand 18. Dezember 2026. Diese Runde setzt das priorisierte Feedback um:
lesbarer Android-Shop, synchrone Spawn-Vorankündigungen, schließbare
Einsteiger-Tipps, skalierbare HUD-Elemente und etwas leichtere erste Läufe.

## Änderungen

- **Android-Shop:** `WS2Hud.cpp` blendet im mobilen Shop Fusionsübersicht und
  Bauhilfe aus, setzt kompakte Innenabstände (`ShopMobilePanelInset = 22`,
  `ShopMobileVerticalInset = 16`), kompaktere Schrift-/Kartenmaße und
  `ShopMobileWidth = 1400` mit `SScaleBox`-Stretchrichtung `Both`. Die Karte
  nutzt damit die verfügbare Höhe (bei 1920×1080 rund 1400×1000 px) und bleibt
  mit 19–33-px-Text lesbar. Desktop behält `DownOnly` und seine Abstände.
- **Spawn-Vorankündigungen:** `WS2SpawnTelegraphVisual` erhöht den Vorlauf für
  reguläre Wellen-Beats auf **1,10 s**, für Catch-up-Beats auf **0,42 s** und
  für Summoner-/Boss-Adds auf **0,85 s**. Flächen sind 24 % größer
  (`PatchRadiusScale = 1.24`), normale Streifen breiter (7 statt 5 im
  Normal-Loop); das HUD-Warnband ist kräftiger und zeigt Anzahl und Restzeit
  aus denselben replizierten Zeilen (`FWS2SpawnTelegraph`). `ForceNetUpdate()`
  hält die Zeilen während der Warnung auf Clients aktuell. Beim Fälligwerden
  entfallen Kamera- und Spielerabstand-Drops für angekündigte Beats, sodass
  kein angekündigter Gegner unsichtbar verworfen wird. Die Catch-up-Gruppe
  steigt auf bis zu zehn Gegner, damit die langen Schlussblöcke der Wellen
  16–19 trotz längerem Vorlauf vor der Hupe fertig werden
  (`WS2WaveCadence.cpp`, `WS2WaveDirector.cpp`, `WS2WeaponEffects.cpp`).
- **Einsteiger-Tipps schließbar:** Die Karte `ERSTE SCHRITTE` hat den Knopf
  **„Tipp ausblenden“**, der sie sofort ausblendet und die Entscheidung
  dauerhaft unter `WS2.Interface/OnboardingHidden` speichert. Optionskarte
  **EINSTEIGER-TIPPS · AN/AUS** schaltet die Hinweise wieder ein oder aus.
  „Auf Standard zurücksetzen“ setzt Tipps und HUD-Größe zurück. Die Karte ist
  jetzt `SelfHitTestInvisible`, damit der Knopf klickbar ist.
- **HUD-Größe:** Neue Option **HUD-GRÖSSE · 80–140 %** mit Stufen
  80/90/100/110/125/140 (`WS2.Interface/InterfaceScalePercent`), wirksam für
  HUD-Schriften und feste HUD-Maße (`WS2InterfaceStyle::HudFont`/`HudMetric`).
  Proof-Override `-ws2interfacescale=N` für gerenderte Belege. Die HUD-Skalierung
  skaliert bewusst keine Menüs oder Spielwelt.
- **Leichtere erste Läufe:** `StandardRosterPicks` senkt die Basis für Welle
  1–4 von 16 auf 8 Picks: Welle 1 = 16, Welle 2 = 24, Welle 3 = 32, Welle 4 =
  40 Picks; Welle 5+ bleibt unverändert (Basis 32 Picks plus 8 pro Welle).
  Waffenwerte bleiben unverändert (`weapon_balance.py --check`: PASS 48
  weapons, 240 tiers).
- **Tester-Paket:** Tages-Herausforderung mit Code
  `WS2-DAILY-1|date=…|seed=…|score=…|wave=…|kills=…|level=…|materials=…`,
  „Heute: X / Bestwert: Y“, Kopieren/Vergleichen mit gültiger und ungültiger
  Eingabe; Diagnose-Export liest die echte Logdatei auch im laufenden Betrieb
  (auch bei `-abslog=` und gesperrtem Schreibzugriff) und enthält echte
  `[LOG]`-Zeilen.

## Prüfungen (Evidenz)

Alle gerenderten Belege liegen unter
[Docs/evidence/tester-feedback-20261218/](evidence/tester-feedback-20261218/INDEX.md).

- **Editor-Build:** `PASS editor`, `RELEASE_BUILD_OK`.
- **Automation:** `Automation RunTests WS2` → **157/157 `Success`**, 0 `Fail`,
  Exit 0 (`automation/full.log`), inklusive `WS2WaveEntryTest` (16/24/32/40),
  `WS2WaveClockTest` (1,10/0,42/0,85 s), `WS2LowVisionTest`
  (HUD-Größe/Onboarding-Persistenz), `Diagnostics` und `Daily Share`.
- **Python:** `280 Tests ... OK (skipped=1)` (`automation/python_tests.log`),
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`,
  `check_wave_balance.py` → **PASS**, Exit 0 (`automation/check_wave_balance.txt`).
- **Options-Proof Desktop/Touch:** `OPTIONS PROOF DONE ... fails=0`; HUD-Größe
  100 → 110 %, Einsteiger-Tipps AN → AUS → AN; Diagnose-Export mit
  `log=…/engine.log` und echten `[LOG]`-Zeilen
  (`options/diagnosebericht_mit_log.txt`).
- **Onboarding-Proof:** Desktop und Mobil (1280×720, Touch, HUD 125 %):
  `ONBOARDING PROOF RESULT result=PASS fails=0` — Tipp sichtbar, Klick auf
  „Tipp ausblenden“ setzt `hidden=1`, `hintGone=1`, `closeGone=1`.
- **Spawn-Sync-Proof:** `SPAWN SYNC PROOF RESULT result=PASS fails=0`,
  `lead=1.001`, `hudIncoming=4`, `hudNext=1.001`, `late=0.517`,
  `cleared=1`, `aliveBefore=0`, `aliveAfter=4`. Trace: Plan
  `starts=0.401 arrival=1.501` (1,10 s Vorlauf), Release `time=1.704`, d. h.
  0,203 s nach Ankunft (WARP ~2 fps; ein Tick), alle vier Gegner erscheinen.
- **Shop mobil:** `shop/shop_mobile.png` (1920×1080, Touch, mobile HUD) zeigt
  die Händlerkarte über die volle Höhe (1400×~1000 px), vier lesbare Karten,
  Inventar und „Fertig“ ohne Überlappung.
- **Daily-Share-Proof:** `DAILY SHARE PROOF RESULT result=PASS fails=0` für
  Datum 2026-12-18, Seed 1323782819, Score 1.000.010,
  „Heute: 1.000.010 / Bestwert: 1.000.010“, gültiger und ungültiger Vergleich
  (`daily/dailyshare_valid.png`, `daily/dailyshare_invalid.png`).
- **Grenzen:** WARP-Software-Rendering (~2 fps), kein physisches Android-Gerät
  und kein realer LAN-Zwei-Geräte-Lauf. Der Design-Report
  `check_wave_balance.py` ist kein CI-Gate, wurde aber auf die 1.1.45-Balance
  angepasst (Pins 37/56/76 Abfahrten, Boss-off-W20 905, Hordenpuls-Schwelle
  0,75 s) und läuft ohne Stale-Meldungen mit Exit 0 durch; die Spielbalance
  selbst blieb unverändert.
