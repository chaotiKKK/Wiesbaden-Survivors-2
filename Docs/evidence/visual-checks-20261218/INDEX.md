# Belege: Gerenderte Sichtprüfung der offenen Punkte (18. Dezember 2026)

Stand: finaler Editor-Build nach den beiden Sichtprüfungs-Fixes
(`WS2TouchControls.cpp` Linkshänder-Randausrichtung, `WS2Hud.cpp`
Ergebnisbild-Umbruch). Gerendert offscreen mit WARP (Software-D3D12),
1280×720, getrennte `-UserDir`-Ordner, keine Änderung an Tag `v1.1.43`,
`Dist/Release-1.1.43` oder veröffentlichten Paketen.

## Optionen (Punkte 6/7)

- `options/desktop_options_top.png`: Optionen oben; `Weniger Blitzen · AUS`,
  Sehhilfe-Modus, Auto-Qualität.
- `options/desktop_options_accessibility.png`: `Weniger Blitzen`-Zeile und
  volle Hilfe zu Blitzdämpfung, KAMERAEFFEKTE sowie den Statusformen
  (Gift drei Punkte, Brand Dreieck, Verlangsamung Quadrat, Markierung Kreuz,
  Betäubung zwei Balken).
- `options/desktop_options_motion.png`: `KAMERAEFFEKTE VOLL` und Hilfe.
- `options/desktop_options_autoquality.png`: `Auto-Qualität · AN · ZIEL 60 FPS`
  und volle Hilfe.
- `options/options_touch.png` und `options/options_touch_left.png`:
  `TOUCH-LAYOUT · Tippe eine Taste, um ihre Aktion zu wechseln.`,
  `Touch-Hand` mit `Rechtshänder` vor und `Linkshänder` nach dem Klick.
- Logs: `logs/options_desktop.txt` (`OPTIONS PROOF DONE mode=desktop fails=0`,
  alle Zeilen `inside=1`/`textInside=1`), `logs/options_touch.txt`
  (`OPTIONS PROOF TOUCH HAND before=0 after=1 result=PASS`,
  `OPTIONS PROOF DONE mode=touch fails=0`), `logs/options_touch_config.txt`
  (`[WS2.Touch]`, `LeftHanded=True`).

## Statusanzeigen (Punkt 6)

- `hud/status_glyphs.png`: fünf Panzer mit je einem Status; sichtbar Gift
  (drei Punkte), Brand (Dreieck), Verlangsamung (Quadrat), Markierung (Kreuz),
  Betäubung (zwei Balken).
- Log: `logs/status.txt` (`STATUS PROOF SETUP result=PASS spawned=5`,
  `STATUS PROOF DONE`).

## Einstieg, HUD und Ergebnisbild (Punkt 8)

- `hud/hud_wave1_desktop.png`: Welle-1-HUD mit Karte `ERSTE SCHRITTE`
  (BEWEGUNG · W A S D, LADEN, SCHUTZBEREICH, ZWEITWAFFE) vollständig unter den
  oberen HUD-Karten, ohne Überlappung.
- Erster Laden-Hinweis: `ERSTER LADEN · Kauf eine Zweitwaffe oder ein Angebot.
  Mit Fertig geht es weiter.` sichtbar in
  `Docs/evidence/hero_weapons-20261218/hud_shots/david_shop.png`.
- `outcome/defeat_result.png`, `outcome/victory_result.png`: Desktop-Ergebnisbild
  Niederlage/Sieg mit Ziel-Zeile, Beste-Waffe-Zeile und Knöpfen ohne
  Überlappung.
- `outcome/defeat_result_touch.png`, `outcome/victory_result_touch.png`:
  Touch-/Mobil-Layout; lange Zeilen umbrechen mit Abstand zu den Knöpfen.
- Logs: `logs/outcome_defeat.txt`, `logs/outcome_defeat_touch.txt`,
  `logs/outcome_victory.txt`, `logs/outcome_victory_touch.txt`
  (`RUN OUTCOME SHOT ...`, `RUN OUTCOME PROOF RESULT mode=solo|victory_quick
  result=PASS`).

## Touch-HUD rechts/links

- `hud/touch_hud_right.png`: rechtshändig, D-Pad am linken und
  Gesichtsknöpfe am rechten Rand.
- `hud/touch_hud_left.png`: linkshändig mit gespeichertem `LeftHanded=True`,
  Gesichtsknöpfe am linken und D-Pad am rechten Rand; keine Überdeckung der
  Erste-Schritte-Karte.
- `logs/hud_layout_touch_right.txt`, `logs/hud_layout_touch_left.txt`,
  `logs/touch_left.txt`, `logs/touch_right.txt`.
- Fix aus der Sichtprüfung: In `WS2TouchControls.cpp` rutschten linkshändig
  beide Knopfgruppen zur Bildmitte (HAlign innen) und überdeckten die Karte;
  jetzt bleiben die Gruppen an den äußeren Rändern und nur die Gruppen tauschen.

## LAN-Wartelobby (Punkt 3)

- `lan/lan_waiting_lobby.png`: `LAN-WARTELOBBY` mit
  `EINLADUNGSCODE 2ZR0-000H-WRAP`, `ADRESSE 127.0.0.1:7777`, sichtbarem
  QR-Code, Spielerliste, Chat und Wartehinweis.
- Log: `logs/lan_lobby.txt` (`UI PROOF QR tag=lan_invite_qr found=1 ...
  viewport=1280x720`, `UI PROOF TEXT tag=lan_invite_code ... text="2ZR0-000H-WRAP"`,
  `LAN PROOF DONE code=2ZR0-000H-WRAP`).
- Testhost nur Loopback (`-ws2lanshotproof -ws2testhost=1
  -MULTIHOME=127.0.0.1 -UDPMESSAGING_TRANSPORT_ENABLE=false`), kein echter
  Broadcast und kein WLAN.

## Build und Prüfungen

- `logs/build_editor_final.txt`: `RELEASE_BUILD_OK` (Editor-Build, Exit 0).
- Ergebnisbild-Fix: In `WS2Hud.cpp` überdeckten umgebrochene Ziel-/Waffe-Zeilen
  die Knöpfe (Desktop und Mobil); feste Breite 680 px plus `WrapTextAt(680)`
  behebt es für beide Textzeilen in beiden Layouts.

## Offene Grenzen

- WARP-Software-Rendering statt Hardware-GPU; kein physisches Touch-/Android-
  Gerät, keine echte Fingerbedienung, keine Graustufen-/Farbsehschwäche-
  Simulation und kein Blitzvergleich im laufenden Gefecht.
- QR-Code im Screenshot sichtbar, aber nicht mit Kamera gescannt; Serverliste
  nicht gerendert/angeklickt; kein reales Zwei-Geräte-WLAN.
- Kein hörbarer Audio-Beleg.
