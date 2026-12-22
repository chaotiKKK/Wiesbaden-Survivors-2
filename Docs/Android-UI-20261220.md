# Android-Bedienung und Barrierefreiheit (20./21. Dezember 2026)

Runde zum Nutzerfeedback vom 20. Dezember 2026: In Welle 1 sollen auf dem
Telefon keine Informationskarten erscheinen, die erst weggeklickt werden
müssen; der Shop war auf Android viel zu klein. Am 21. Dezember wurden
zusätzlich die mobilen Nicht-Standard-Zustände bei 1600×720 (20:9, Poco-F7-Pro-
Logik) gerendert und geprüft: Warten auf Mitspieler mit Schelle, Level-up-Shop,
Shop mit vorgemerkter und verkaufter Karte, ausgewählter Vertrag sowie Fusion
im Inventar. Die Änderungen liegen im Branch; nichts ist veröffentlicht oder gepusht.
`Content/Data/bosses.json` und die veröffentlichte `Dist`-APK 1.1.54 sind
unverändert.

## Welle 1 auf dem Telefon

- Die Karte `ERSTE SCHRITTE` mit dem Knopf `Tipp ausblenden` wird im mobilen
  HUD ausgeblendet (`!bMobileLayout`, Sichtbarkeit `Collapsed` in
  `WS2Hud.cpp`); sie ist damit unsichtbar und nicht fokussierbar. Auf dem
  Desktop bleibt sie wie bisher option-gesteuert und schließbar.
- Die oberen HUD-Karten sind responsiv: linke Statuskarte höchstens 500
  logische Pixel (29 % der Breite), Vorschaukarte höchstens 540 (35 %), die
  mittlere Wellenkarte bleibt 330 breit. Die Layoutprüfung stellt sicher, dass
  sich linke Karte, Vorschau und Wellenkarte nicht überlappen
  (`WS2.UI.Layout.Viewports`, `WS2HudLayout::CheckViewport`). Im gerenderten
  Wartezustand sind linke Statuskarte (`left=9.3,8.0,333.0,204.9`) und
  Wellenkarte (`wave=690.1,8.0,219.8,104.0`) sichtbar und werden auf
  Überlappung, Shop-Überdeckung und Viewport-Grenzen geprüft; die Vorschau- und
  Stat-Karte bleiben dort wie im Shop ausgeblendet, damit keine doppelten
  Vertrags-Knöpfe außerhalb des Shops liegen. In den Shop-Zuständen sind die
  oberen Karten bewusst ausgeblendet; der Snapshot weist das mit
  `topCards=0 topCardsHiddenByDesign=1 reason=shop_open` aus.
- Der Shop-Schelle-Knopf (`Y`, „Schelle“) erscheint nur, wenn die Aktion
  `Slap` verfügbar ist (`ShopVisibility` in `WS2TouchControls.cpp`). Die
  `Y`-Taste im Touch-Feld bleibt sichtbar, ist aber nur aktiv, wenn `Slap`
  erlaubt ist. Der Shop-Schelle-Knopf hat 90 statt 320 Einheiten Abstand nach
  oben.
- Beleg mit neuem Build 24 (WARP 1600×720 Touch, `-ws2mobilehudproof`,
  `-ws2proof=onboarding`):
  `Docs/evidence/android-mobile-states-20261220/onboarding/onboarding_after.png`;
  Log `ONBOARDING PROOF RESULT result=PASS fails=0 mobile=1 hint=0 hidden=0
  hintGone=1 closeGone=1` und `ONBOARDING PROOF DONE result=PASS fails=0
  mobile=1` (`Build/ui-fix-20261220/onboarding_final24/`); `hud_layout` ohne
  Onboarding-Karte (`card=9.32,7.99,333.00,204.95`,
  `preview=none`, `shop=none`). Die Onboarding-Karte ist auch in allen fünf
  gerenderten Nicht-Standard-Zuständen aus (`onboarding=0`).

## Shop auf dem Telefon

- Die Shop-Breite kommt aus `WS2HudLayout::ShopWidthForViewport` (logisch
  1240–1640 px, Höhenbezug 700 px, 96 % der verfügbaren Höhe). Der Shop ist
  mobil mit `SScaleBox` `ScaleToFit`/`Both` und einer festen äußeren
  Höhenreservierung (`HeightOverride` = 96 % der logischen Viewporthöhe)
  ausgestattet. Die logische Viewporthöhe und -breite kommt aus der
  Slate-Ebene unter dem Game-Viewport-DPI-Scaler
  (`IGameLayerManager::GetViewportWidgetHostGeometry()`, Fallback
  `GetCachedGeometry()`); bei einer Skalenänderung (andere Auflösung oder
  Drehung) wird das Layout neu berechnet (`SWS2Hud::Tick`).
- Mobil verdichtet: Kopfzeile Titel und Material in einer Zeile, Vorschau
  einzeilig, Vertrags-Knöpfe zweizeilig, Angebotskarten mit Porträt 54,
  Titel 23, Art 17, Effekt 14/15/16 je nach Länge (vollständig, ohne
  `…`-Kürzung), Preis 23, Fehlbetrag 21 und Vormerken 19; Inventar (Slots 40
  Mindesthöhe, Titel 19, Aktion 16, per Schriftmessung an die Spaltenbreite
  angepasst) und Fußzeile kompakt. Die langen Hinweiszeilen unter
  den Karten (Erstkauf-Hilfe und Build-Zusammenfassung) bleiben auf dem Telefon
  ausgeblendet, damit die Karten groß bleiben; auf dem Desktop bleiben sie
  sichtbar. Die Desktop-Anordnung ist sonst unverändert (dort weiterhin
  `DownOnly`, volle Texte).
- Für Händler-Zustände (`bCanSkipShop`) ist die äußere Shop-Höhe auf 700
  Design-Einheiten fixiert (`MinDesiredHeight`), das Panel füllt die Höhe
  (`FillHeight(1)`); zusätzliche Vertrags- oder Fusionszeilen schrumpfen den
  Shop damit nicht mehr. Warten auf Mitspieler und Level-up behalten ihre
  kompakte Panel-Höhe (Warten 227,6 px = 31,6 %, Level-up 344,5 px = 47,9 %);
  Händler- und Fusionsshop liegen bei 98,8 % Breite / 96,0 % Höhe.
- Fusion im Inventar (mobil): Die Rezeptliste ist ein Pager mit genau einem
  vollständigen Rezept pro Seite (Formel, Beschreibung, Seite
  `n/5`), Pfeilknöpfen `‹`/`›` und dem rezeptgebundenen `ZIEL`/`ZIEL LÖSEN`-Knopf.
  Die Seite wechselt per echtem Touch-Wisch (links = weiter, rechts = zurück,
  `SWS2RecipeSwipePanel`) oder per Tap auf `‹`/`›`; die frühere 880-Einheiten-
  Scroll-Leiste und der Hinweis `Rezepte wischen ›` sind entfernt. Formel und
  Beschreibung stehen in einer `SWrapBox` als eigene Slots (14/13 px): Passen
  beide zusammen, bleibt die Zeile einzeilig; bei 135 % Text bricht der
  Beschreibungsblock auf Zeile 2 um, ohne die `‹`/`›`- oder `ZIEL`-Knöpfe zu
  verschieben oder Text abzuschneiden. Der `Wird:`-Vorschautext bleibt einzeilig; „Rezepte
  schließen“ und „Fusion bestätigen/abbrechen“ sitzen in der Fußzeile. Die
  Desktop-Rezeptliste und der Desktop-Fusionsknopf bleiben unverändert.
- Belege (WARP 1600×720 Touch, `-ws2mobilehudproof`, Build 24):
  - Standard-Shop: `Build/ui-fix-20261220/shop_mobile_final3/shots/shop_mobile.png`
    (Build 10, `shop=11.76,27.99,1576.48,685.35` = 98,5 % Breite / 95,2 %
    Höhe); im neuen Lauf `shop=9.4,22.1,1581.2,691.2` = 98,8 % / 96,0 %.
  - Vier Karten mit vollständigem Effekttext (`Fluch des Zorns` und
    `Fluch des Echos` ohne `…`), Preise, Vormerken, Inventar, `Neue Angebote`
    und `Fertig` ohne Überlappung.
  - Desktop-Gegenprobe (Build 10): `shop=259.88,30.79,760.24,666.57` in
    1280×720; in diesem Lauf wurde nur der Mobil-Proof neu gerendert, der
    Desktop-Pfad blieb unverändert.

## Nicht-Standard-Zustände auf dem Telefon (1600×720)

Der Proof-Treiber `AWS2PlayerController::TickMobileHudStateProof` (Flag
`-ws2mobileuistatedir=<Ordner>`, mit `-ws2fusion -ws2mobileuistatehold`)
rendert fünf Zustände nacheinander, wartet je Zustand 1,0 s auf das stabile
Layout und fordert dann den Screenshot an. Die Fusion wird über echte
UI-Pfade erreicht und bedient: `ClickReleaseButton` auf `Waffen fusionieren`,
Tap auf Inventar-Slot 0 (Basis) und Slot 1 (Zutat), echter Touch-Wisch von
Rezeptseite 1 auf 2, Tap auf den `ZIEL`-Knopf der zweiten Rezeptzeile
(`Thermoschock-Darts` → `ZIEL LÖSEN`, `goal=dart_thermoschock`), Weiterblättern
über `›` durch die Seiten 3–5, Zurückblättern über `‹` auf Seite 2 und erst
dann der Fusion-Screenshot. Jede Rezeptseite wird zusätzlich als eigener
1600×720-Screenshot (`fusion_recipes/recipe_1..5.png` im Evidenzordner) und Logzeile
`recipe_page` mit `formulaFits=1 formulaInside=1 descriptionFits=1
descriptionInside=1 clipped=0` festgehalten.

Jede Aufnahme wird mit `WS2HudLayout::CheckMobileStateSnapshot` gegen Viewport,
Shop-Fläche, sichtbare Buttons (inkl. Text-Passung), Karten samt Effekttexten,
Titeln und Preisen, alle sichtbaren HUD-Texte, Rezeptzeilen, obere HUD-Karten,
Onboarding und zustandsspezifische Texte geprüft. Die Geometrie-Schwellen sind
eng um die gemessenen 1600×720-Werte geführt: Breite `widthShare` 0,980–0,990;
Höhe `heightShare` Warten 0,313–0,319, Level-up 0,476–0,482, Händler (inkl.
Fusion) 0,957–0,963. Ergebnis:
`MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5`; alle fünf
Screenshots sind 1600×720. Für den 135-%-Lauf (Text 135 %, HUD 80 %) lockert
`CheckMobileStateSnapshot` nur die starren 100-%-Share-Bänder
(`widthShare` 0,800–0,990, `heightShare` max. 0,990); Text-, Button-, Karten-
und Rezept-Fit-Prüfungen bleiben streng.

| Zustand | Screenshot | Shop (Breite×Höhe, Anteil) | Buttons | Karten/Effekte lesbar | Kerninhalt |
| --- | --- | --- | --- | --- | --- |
| Warten auf Mitspieler | `waiting.png` | 1581,4×227,6 (98,8 % / 31,6 %) | 3/3 (1 Touch) | 0/0 | Titel, Hinweis, `Y \| Schelle` sichtbar+aktiv; 2 obere HUD-Karten (`left`, `wave`) gemessen, Angebote aus |
| Vorgemerkt + verkauft | `reserved_sold.png` | 1581,2×691,2 (98,8 % / 96,0 %) | 18/18 | 4/4 | `Vormerkung lösen`, `Nicht verfügbar`; 4 Karten; obere Karten bewusst aus (`shop_open`) |
| Fusion im Inventar | `fusion.png` | 1581,2×691,2 (98,8 % / 96,0 %) | 22/22 | 4/4 | Seite 2/5 `REZEPT · Thermoschock-Darts · SAMMELN 0/2 · Dartpfeile + Feuerwehrflammer + Frostkanone — Dartpfeile entzünden und verlangsamen Gegner.`, `Wird: Gewitterstrahl …`, `ZIEL LÖSEN`, `Basis gewählt`, `Zutat gewählt`, `Fusion bestätigen` |
| Ausgewählter Vertrag | `contract.png` | 1581,2×691,2 (98,8 % / 96,0 %) | 16/16 | 4/4 | `GEWÄHLT · OHNE TREFFER …`, `AUFTRAG · OHNE TREFFER …`; 4 Karten; obere Karten bewusst aus (`shop_open`) |
| Level-up-Shop | `levelup.png` | 1581,4×344,5 (98,8 % / 47,9 %) | 3/3 | 3/3 | `Stufenaufstieg · Übersicht`, 3 kostenlose Stat-Karten; obere Karten bewusst aus (`shop_open`) |

In allen Zuständen gilt: `onboarding=0`, alle Buttons innerhalb des Viewports
und des Shops (Touch-Buttons ausgenommen), alle Effekttexte vollständig (ohne
`…`/`...`, Wunschgröße passt in die Box, innerhalb Karte und Shop), Karten-
Titel und Preise 4/4 bzw. 3/3 lesbar, sichtbare HUD-Texte 18/18, 37/37, 46/46,
37/37 und 16/16 ohne Clipping. Der Wartezustand prüft zwei obere HUD-Karten
(`candidates=4 visible=2 hiddenByDesign=0 reason=waiting_on_peers`); die vier
Shop-Zustände melden `candidates=4 visible=0 hiddenByDesign=1 reason=shop_open`.
`candidates=4` belegt, dass alle vier oberen Karten (`left`, `wave`, `preview`,
`stats`) tatsächlich ausgewertet und in Shop-Zuständen nachweislich
eingeklappt sind; der Validator lehnt `hiddenByDesign` mit sichtbaren Karten
(`top_cards_hidden_but_visible`) und ohne diese Messung
(`top_cards_policy_unmeasured`) ab. Die Fusion protokolliert
alle fünf Rezeptseiten mit `clipped=0` (Reihenfolge 1→2 per Wisch mit
`handled=1 inside=1`, 2→3→4→5 per `›`, 5→4→3→2 per `‹`), die ZIEL-Auswahl auf
Seite 2 und den kompletten Effekttext; die Rezeptseiten liegen zusätzlich als
`fusion_recipes/recipe_1..5.png` vor. Die Bilder und das Protokoll liegen unter
`Docs/evidence/android-mobile-states-20261220/` (`waiting.png`,
`reserved_sold.png`, `fusion.png`, `contract.png`, `levelup.png`,
`fusion_recipes/`, `ui_state_proof.log`).

Gefundene und behobene Darstellungsfehler dieser Runde:
- Die horizontale Rezeptleiste zeigte nur einen Teil der Rezepte; die zweite
  Zeile samt Effekttext war verdeckt. Ersetzt durch den einzeiligen Pager mit
  vollem Rezept pro Seite, Touch-Wisch und `‹`/`›`; der Hinweis `Rezepte
  wischen ›` ist entfernt.
- Im Wartezustand zeigte die Vorschaukarte zwei zusätzliche Vertrags-Knöpfe
  außerhalb des Shops (`button_outside_shop`). Die Vorschaukarte bleibt jetzt
  wie in den Shop-Zuständen ausgeblendet; im Wartezustand werden linke Karte
  und Wellenkarte geprüft.
- Die zweizeilige Rezeptzeile ließ die Fusionshöhe über 700 Einheiten wachsen;
  die `ScaleBox` verkleinerte dadurch den Shop und Karten-Effekttexte bzw.
  HUD-Text clippten. Formel und Beschreibung stehen jetzt als eigene Slots in
  einer `SWrapBox`, Karten/Preise/Inventar sind kompakter; der Shop erreicht
  98,8 % Breite / 96,0 % Höhe, alle 46 HUD-Texte und 4/4 Effekttexte passen.
- Der ZIEL-LÖSEN-Marker wurde wegen Groß-/Kleinschreibung des `Ö` nicht
  gefunden; die Prüfung nutzt `ZIEL LÖSEN` in Großschreibung.
- Leere Karten-Klickflächen (ohne eigenen Text) und früher aus der Scroll-Leiste
  geclippte ZIEL-Knöpfe wurden als Textfehler gezählt; die Snapshot-Erfassung
  prüft effektive Sichtbarkeit/Clipping statt veralteter Null-Geometrie.

## Layout-Fixes nach Audit (21. Dezember 2026)

Die vier im Audit gemeldeten Layout-Defekte sind im Branch-Code behoben und
durch laufende Prüfungen belegt (WARP 1600×720 mit Text 135 % / HUD 80 % und
UI-Automation). Die erneute Telefonaufnahme mit dem Layout-Fix-APK vom
22. Dezember 2026 ist durchgeführt (Screenshots, Trace, Reset und finaler
Kaltstart in
`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`):

1. **Rezeptseite 1 bei 135 %:** `FusionRecipeRowMobile` nutzt eine `SWrapBox`
   mit getrennten Slots für Formel und Beschreibung (14/13 px); bei Platzmangel
   bricht die Beschreibung auf Zeile 2 um, `‹`/`›` und `ZIEL` bleiben
   unverändert erreichbar. Beleg:
   `Docs/evidence/android-mobile-states-20261221-135/ui_state_proof.log`
   (`config textPercent=135 interfaceScalePercent=80`,
   `DONE result=PASS fails=0 states=5`; alle fünf `recipe_page`-Zeilen
   `formulaFits=1 formulaInside=1 descriptionFits=1 descriptionInside=1
   clipped=0`; Seite 2 `Thermoschock-Darts` vollständig) und
   `recipe_1..5.png`. `WS2.UI.Layout.MobileStates` prüft `Fusion135` positiv
   und negative Clipping-Fälle (`recipe_text_clipped`).
2. **Chat-Overlay über `Fertig` im Koop-Shop:** `WS2LanChat` meldet den
   sichtbaren Touch-Chat-Knopf über `SWS2Hud::SetLanChatCornerVisible`; der
   Footer reserviert dann 180 logische Pixel
   (`WS2HudLayout::Constants::LanChatShopReserve`), die Chat-Vorschau ist bei
   offenem Shop ausgeblendet. `WS2.UI.Layout.MobileStates` prüft
   `CoopShop` positiv und die alte Footer-Geometrie negativ
   (`Fertig` 1451,656,123,52 → `shop_button_overlapped_by_chat`) sowie
   `chat_corner_outside_viewport`. **Live-Lauf 135 %/HUD 80 % mit echtem
   Chat-Widget** (`-ws2mobileuistatechat`, Proof-Guard nur außerhalb Shipping):
   Chat-Knopf `1495.7,662.0,92.3,46.0` in `reserved_sold`, `fusion`, `contract`
   und `levelup`; `Fertig` endet bei 1385.3
   (`reserved_sold`), 1366.2 (`fusion`) und 1397.0 (`contract`) – mindestens
   98.7 px Abstand. Im `levelup` reserviert dieselbe 180-px-Reserve Platz
   rechts der Kartenreihe: drei Karten à 447.5 px, die dritte endet bei 1391.2
   (104.5 px links vom Chat-Knopf), Effekttexte `fits=1`. `DONE result=PASS
   fails=0 states=5`, alle fünf Rezeptseiten `clipped=0`
   (`Docs/evidence/android-mobile-states-20261221-chat/`).
3. **Kopfgeld-Panel über Elite-Leiste:** `SWS2Hud::OnPaint` zeichnet die
   Schadenszahlen jetzt vor `SCompoundWidget::OnPaint` (unter den HUD-Kindern)
   statt über die Karten; der Elite-Slot-Abstand steigt von 6 auf 10.
   **Live-Lauf Welle 1 mit Elite** (`-ws2elite=1`, ohne Shop-Start):
   `BOUNTY SPAWN wave=1 enemy=juggernaut affix=BRUTAL`; gemessen in
   `Docs/evidence/android-bounty-proof-20261221/hud_layout.txt` (18 Proben):
   Kopfgeld-Panel `672.13,122.31,255.74,123.32` (Unterkante 245.63),
   Elite-Leiste `672.13,252.28,255.74,48.31/48.23` (Oberkante 252.28),
   6,65 px Abstand, Sichtbeleg `bounty_wave1.png` (1600×720). Die
   Zeichenreihenfolge der Schadenszahlen selbst war im WARP-Lauf nicht separat
   mit aktivem Schadenszahlen-Screenshot belegt; die Sichtprobe am Telefon mit
   dem Layout-Fix-APK liegt vor (`fix3_wave2_bounty_elite_damage.jpg` in
   `Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/`).
4. **Lobby-Fußzeile ohne Ersatzglyphen:** `SymbolLabel` liefert `RATHAUS`,
   `BRUNNEN`, `RAD` und `?`; die Beschreibung lautet „Paare: Rathaus, Brunnen
   und Rad.“, die Kartenlabels skalieren per `SScaleBox`
   (`WS2LobbyMiniGame.cpp`, `WS2LobbyMiniGameRules.h`).
   `WS2.UI.LobbyMiniGame.MemoryRules` prüft Wortsymbole und ASCII-Sicherheit.

Neuer Branch-APK-Stand: `C:/WS2-Android-1.1.54-layoutfix-20261222/`
`WiesbadenSurvivors2-Android-arm64.apk`, 262.242.935 Bytes (22,8 MB unter dem
285-MB-Budget, Version 1.1.54 / Code 71, SHA-256 `59a5e33f…da2d`), am
22. Dezember 2026 auf dem Poco installiert und mit den vier Layout-Fixes bei
135 %/Hochkontrast belegt
(`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`); nicht
veröffentlicht. Der frühere `mobilefix4`-Bau (262.074.559 Bytes) ist überholt.

Mit demselben APK lief am 22. Dezember 2026 23:58 der MuzzleProof-Lauf
inklusive der fünf neuen `fused-held-*`-Shots: `MUZZLE PROOF RESULT weapons=48
chains=3 fused=5 shots_requested=70 shots_verified=70` (0 fehlend); danach
erneut Reset und finaler Kaltstart
(`Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`).

## Übrige Standardansichten (Android)

- Titel, Solo/Party, Optionen (Touch) und Ergebnispanel wurden anhand der
  vorhandenen Telefonbelege aus 1.1.45 gesichtet
  (`Docs/evidence/android-device-20261218/baseline_1.1.45/`): Titel und
  Menüs sind lesbar, das Ergebnispanel ist groß und vollständig. Mit dem
  Branch-Build 1.1.54 (Shipping, 21. Dezember 2026) liegen neue
  Telefon-Screenshots vom Poco F7 Pro vor: Titel mit Ladehinweis (vor/nach dem
  Update 1.1.53→1.1.54), Solo-Lobby, Solo-Bestätigung, Spielstart, Gameplay in
  Welle 1 und Niederlagen-Karte (`Docs/evidence/android-device-20261221/INDEX.md`);
  die Ansichten sind vollständig und lesbar. Optionen, Shop, Fusion und
  Level-up wurden in diesem Lauf auf dem Telefon nicht geöffnet; Optionen und
  Ergebnispanel wurden in dieser Runde nicht geändert.

## Prüfungen

- Editor-Build: `Result: Succeeded` (`Build/layout-fix_editor9.log`).
- Automation fokussiert (21. Dezember 2026): **3/3 Success**, Exit 0
  (`WS2.UI.Layout.Viewports`, `WS2.UI.Layout.MobileStates` mit
  `Fusion135`-Positivfall, Negativfällen für abgeschnittene Rezeptformel und
  -beschreibung, `CoopShop`-Positivfall und Chat-Überdeckungs-Negativfall,
  135-%-Proof-Log-Assertions aus
  `Docs/evidence/android-mobile-states-20261221-135/ui_state_proof.log`,
  Live-Chat-Assertions (inklusive Levelup-Kartenabstand) aus
  `Docs/evidence/android-mobile-states-20261221-chat/ui_state_proof.log`,
  Kopfgeld/Elite-Geometrie-Assertion aus
  `Docs/evidence/android-bounty-proof-20261221/hud_layout.txt`,
  `WS2.UI.LobbyMiniGame.MemoryRules` mit Wortlabel-/ASCII-Asserts;
  `Build/layout-fix_automation4.log`).
- Python: **421 Tests OK** (2 übersprungen), Exit 0
  (`py -3 -m unittest discover -s Tools -p "test_*.py"`), darunter
  `test_layout_screenshots` mit den fünf 1600×720-Zuständen, den fünf
  Rezeptseiten-Shots, der 135-%-Prüfung, dem Live-Chat-Lauf mit echten
  `Fertig`/Chat-Rechtecken und dem Live-Kopfgeld/Elite-Lauf
  (`Build/final_python_gates3.log`);
  `check_touch_controls.py` → `TOUCH_CONTROLS_CHECK_OK controls=10 tests=6`.
- Rang-5-Schutz: `bosses.json` und `Dist/WiesbadenSurvivors2-1.1.54-Android-arm64.apk`
  (323.310.655 Bytes, SHA-256 `c6e1668a…e10247`) unverändert;
  `check_download_size.py --version 1.1.54 --dist Dist` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655 budget_bytes=350000000`;
  `--android-dir C:/WS2-Android-1.1.54-rank5-final` →
  `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=262033727 budget_bytes=285000000`.
- `git diff --check` für die geänderten Quellen sauber.

## Telefonabnahme Branch-Build 1.1.54 (21. Dezember 2026)

Zusätzlich zu den gerenderten WARP-Zuständen wurden die Nicht-Standard-Zustände
auf dem Poco F7 Pro (`f030379a`, 3200×1440) mit echtem Touch bei 135 % Schrift
und Hochkontrast durchgespielt und belegt
(`Docs/evidence/phone-abnahme-20261221/`):

- **LAN-Lobby ohne Clipping:** Die Touch-Lobby stapelt Labels über den
  Eingabefeldern, zeigt `RELAY-SERVER`/`RELAY ÖFFENTLICH` und die Adresse
  vollständig, legt `VERBINDEN` und `LAN SUCHEN` in eine eigene Zeile und lässt
  die Überschrift umbrechen. `v2_relay_c.jpg` zeigt das Adressfeld mit
  `VERBINDEN`/`LAN SUCHEN`; `v2_hostbtn2.jpg` zeigt die Relay-Felder und die
  Online-Knöpfe (`v2_relay_a.jpg`).
- **Echter LAN-Koop bis zum Warteschirm:** Der Poco hostete `neroberg`
  (`LAN HOST bind=0.0.0.0:7777 local=192.168.1.157:7777`, Invite
  `3G58-06EH-WR90`), ein Windows-Shipping-Gast trat per `-ws2join=192.168.1.157`
  bei (`PLAYER JOIN slot=1 ... players=2`) (Aufnahme vom 21. Dezember mit
  `mobilefix3`; mit dem Layout-Fix-Build vom 22. Dezember ist der
  Windows-Shipping-Build 1.1.54 wegen geänderter Replikationsklassen nicht
  netzwerkkompatibel, Koop-Beleg dort mit Editor-`-game`-Gast:
  `Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`). Beide
  klickten `BEREIT`, der Host
  startete (`RUN START players=2 full=1`), Welle 1 lief 20 s, danach
  `SHOP intermission wave=1`; beide wählten den Stufenaufstieg
  (`SHOP pick ... buyerSlot=0/1`), der Host drückte `Fertig`
  (`SHOP player ready wave=1 revision=3`). Der echte Warteschirm zeigt
  `Warten auf Mitspieler …`, die Welle-2-Vorschau, den Hinweis auf die Schelle
  und den Touch-Y-Knopf `Schelle` vollständig (`v2_waiting_real.jpg`,
  Vollbild `v2_waiting_real.png`). Die Schelle wurde getippt (`v2_slap_try.jpg`),
  der 0,23-s-Empfänger-Flash wurde nicht im Bild gefangen (optional, offen).
- **Haptik mit Usage=Game:** `WS2Haptics` sendet auf Android API 31+ mit
  `VibrationAttributes.USAGE_GAME` (14); `FlowReady` und `ZugabeSpent` umgehen
  den gemeinsamen Mindestabstand. Trace: `HAPTIC event=bresche_break
  duration=45 usage=game` (64×), `flow_ready duration=60 usage=game` (3×),
  `zugabe_spent duration=50 usage=game` (1×), `level_up duration=65
  usage=game` (2×). `dumpsys vibrator_manager` zeigt `usage: unknown usage 14`
  mit `finished`-Steps 45/50/60/65 ms und `amplitude=1,00`
  (`vib_after_zugabe2.txt`, `haptic_proof_trace2.txt`,
  `haptic2_flow_ready_3.jpg`, `haptic2_zugabe_spent.jpg`,
  `haptic_bresche_screen.jpg`).
- **Shop, Fusion, Pause, Optionen:** Die alten Telefonaufnahmen bei 135 %
  (`v2_waiting_real.jpg`, `final_wave1_*.jpg`, `final_shop_wave1.jpg`,
  `final_fusion_select.jpg`, `final_fusion_p2..5.jpg`, `final_pause.jpg`,
  `final_options.jpg`) zeigen zugleich die vier Audit-Defekte
  (Rezeptseite 1 abgeschnitten, Chat über `Fertig`, Schadenszahlen über
  Kopfgeld/Elite, Lobby-Ersatzglyphen). Die Korrekturen sind im Branch per
  WARP 135 %/HUD 80 % (inklusive Live-Chat-Widget in allen vier
  Shop-Zuständen inklusive Levelup), Welle-1-Lauf mit Kopfgeld/Elite und
  Automation belegt. Die erneute Telefonaufnahme mit dem Layout-Fix-APK vom
  22. Dezember 2026 ist durchgeführt: alle vier Fixes sind am Gerät bei
  135 %/Hochkontrast per Screenshot und Trace belegt, danach Reset auf
  Standard und finaler Kaltstart
  (`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`).

## Offen

- Rang-9-Telefonabnahme mit dem Branch-Build 1.1.54 ist am 21. Dezember 2026
  durchgeführt: Lauf 1 (`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0; Update
  1.1.53→1.1.54, 30-min-Dauerlauf, 12 Screenshots: 3 Skript, 9 eigene); Lauf 2
  mit gehärtetem FPS-Gate als Historie (`ANDROID_ARM64_ACCEPTANCE_OK`, 9
  Screenshots in `run2_gehaertet/`); Lauf 3 mit dem finalen Skript (kein
  `gfxinfo`-Fallback, `find_crash_hits` mit Wortgrenze) bestätigte die
  Abnahme endgültig (Exit 0, alle 13 Checks `true`, `errors=[]`; 167 von 181
  Proben aus fortgeschriebener `Perf.json`, 0 Proben aus `gfxinfo`; 9
  Screenshots in `run3_final/`, zusammen 30;
  `Docs/evidence/android-device-20261221/INDEX.md`).
  Der Proof der fünf Nicht-Standard-Zustände lief weiter auf Windows/WARP und
  wurde am 21. Dezember zusätzlich am Telefon durchgespielt (siehe Abschnitt
  `Telefonabnahme Branch-Build 1.1.54`). Das Zurücksetzen der
  Telefoneinstellungen und der Normalstart ohne Proof-Kommandozeile sind am
  22. Dezember 2026 auf dem Gerät erledigt
  (`Docs/evidence/phone-abnahme-20261221/reset-20261222/INDEX.md`). Die
  Layout-Fixes sind mit dem Layout-Fix-APK vom 22. Dezember 2026 am Telefon
  belegt (`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`).
  Der MuzzleProof-Lauf `fused-held` wurde mit demselben APK am 22. Dezember
  2026 nachgeholt (`Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`);
  gerätegebunden offen bleibt nur das In-App-Update. Status und offene Punkte
  stehen an der einen Stelle `Docs/evidence/phone-abnahme-20261221/INDEX.md`
  unter `Offene Punkte (Stand 23. Dezember 2026)`.
- Die mobile Angebotskarte ist weiterhin als eigene Funktion neben der
  Desktop-Karte umgesetzt; eine gemeinsame Kartenfunktion wäre ein separates
  Refactoring.
