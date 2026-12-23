# Telefonabnahme Branch-Build 1.1.54 (Poco F7 Pro, 21. Dezember 2026)

Gerät: Poco F7 Pro (`f030379a`), 3200×1440, Android, Paket
`de.wiesbadensurvivors.ws2`. Einstellungen während der Aufnahmen (Stand
21. Dezember; Reset auf Standard und Normalstart-Nachweis am 22. Dezember in
[`reset-20261222/INDEX.md`](reset-20261222/INDEX.md); Layout-Fix-Nachprüfung am
22. Dezember erneut bei 135 %/HUD 80 %/Hochkontrast und anschließendem Reset in
[`layoutfix-20261222/INDEX.md`](layoutfix-20261222/INDEX.md); MuzzleProof-Lauf
`fused-held` mit demselben APK am 22. Dezember 23:58 und anschließendem Reset
mit finalem Kaltstart in
[`muzzleproof-20261222/INDEX.md`](muzzleproof-20261222/INDEX.md);
In-App-Update auf 1.1.55 und Sichtprüfung der 1.1.55-APK am 23. Dezember in
[`update-20261223/INDEX.md`](update-20261223/INDEX.md)):
Schriftgröße 135 %, Hochkontrast an, HUD-Skalierung 80 %, Musik an. Alle
Aufnahmen sind echte Touch-Bedienung; die JPG-Dateien sind auf 1600×720
verkleinerte Fassungen der 3200×1440-PNG-Screencaps.
`v2_waiting_real.png`, `v2_hostbtn2.png` und `haptic2_zugabe_spent.png` liegen
zusätzlich in voller Auflösung bei.

## Buildzuordnung der Aufnahmen

Die Telefonaufnahmen stammen von früheren Branch-Builds, **nicht** vom zuletzt
gebauten APK 262.074.511 Bytes. Zuordnung anhand der Build-Logs in `Build/` und
der Dateizeitstempel:

- **Build 262.074.487 Bytes** (`Build/mobilefix_android_package.log`, fertig
  12:36): Haptik- und finaler Normaldurchlauf, aufgenommen 12:37–12:45
  (`haptic2_*`, `vib_*`, `haptic_*`, `final_*` einschließlich
  `final_lobby.jpg`/`final_lobby.png` mit Zeitstempel 12:40–12:42,
  `hero_preview_crop.png`, `shop_icon_crop.png`).
- **Build 262.078.543 Bytes** (`Build/mobilefix_android_package3.log`, fertig
  13:01): LAN-Lobby, echter LAN-Koop, Warteschirm, `lan_trace.txt` und
  `muzzle_proof.log` (13:14), aufgenommen 13:01–13:14 (`v2_*`).
- **Build 262.074.511 Bytes** (`Build/mobilefix_android_package4.log`, fertig
  13:20): damaliges letztes APK mit dem zusätzlichen `fused-held-*`-Shot im MuzzleProof.
  Es wurde **nicht installiert**, weil das Telefon während des Builds die
  ADB-Verbindung verlor. Aus diesem Build gibt es keine Aufnahmen, keinen
  Logcat-Abschluss und keine Geräteprüfung.
- **Layout-Fixes dieser Runde** (Rezeptzeile, Chat/Fertig, Kopfgeld/Elite,
  Lobby-Glyphen) sind im Branch gebaut. Der `mobilefix4`-Bau
  (`C:/WS2-Android-1.1.54-mobilefix4/`, 262.074.559 Bytes, SHA-256
  `b8f0e529…5057859d`, `Build/mobilefix4_android_package.log`) wurde nicht
  installiert; an seiner Stelle steht der Layout-Fix-Bau aus dem Arbeitsstand
  vom 22. Dezember:
  `C:/WS2-Android-1.1.54-layoutfix-20261222/WiesbadenSurvivors2-Android-arm64.apk`,
  **262.242.935 Bytes**, SHA-256 `59a5e33f…da2d`, Version 1.1.54, Code 71
  (`Build/layoutfix_android_package_20261222.log`). Er ist auf dem Poco
  installiert, und die vier Layout-Fixes sind bei 135 %/Hochkontrast am Gerät
  belegt (Screenshots, Trace, Logcat, Reset, finaler Kaltstart:
  [`layoutfix-20261222/INDEX.md`](layoutfix-20261222/INDEX.md)). Die
  Windows/WARP-Belege dazu liegen unter
  `Docs/evidence/android-mobile-states-20261220/` (100 %),
  `Docs/evidence/android-mobile-states-20261221-135/` (Text 135 %, HUD 80 %),
  `Docs/evidence/android-mobile-states-20261221-chat/` (dasselbe mit echtem
  Chat-Knopf in allen vier Shop-Zuständen inklusive Levelup) und
  `Docs/evidence/android-bounty-proof-20261221/` (Welle 1 mit Kopfgeld und
  Elite).

## LAN-Lobby und Mehrspieler-Menü (135 % / Hochkontrast)

- `v2_title.jpg` – Titelmenü bei 135 %/HC.
- `v2_multi_bottom.jpg` – Mehrspieler-Lobby unten, Buttons erreichbar.
- `v2_relay_a.jpg` – oberer Mehrspieler-Bereich: `ONLINE-PARTIE ERÖFFNEN` und
  `INTERNET-PARTIE ÜBER RELAY`, darunter `RELAY-SERVER` und `RELAY ÖFFENTLICH`
  sowie der Hinweis `Relay: nicht eingerichtet (lokal/LAN möglich)`; Labels
  über den Eingaben, keine abgeschnittenen Texte.
- `v2_relay_c.jpg` – Adressfeld `127.0.0.1:7777` vollständig, `VERBINDEN` und
  `LAN SUCHEN` nebeneinander vollständig, eigener LAN-Zugang
  (`DEIN LAN-ZUGANG · Code 3G58-06EH-WR90 · 192.168.1.157:7777`) sichtbar,
  Überschrift zweizeilig komplett.
- `v2_hostbtn2.jpg` (auch `.png`) – Relay-Felder `RELAY-SERVER` und
  `RELAY ÖFFENTLICH` sowie die beiden Online-Knöpfe; keine abgeschnittenen
  Texte. Das Adressfeld mit `VERBINDEN`/`LAN SUCHEN` zeigt `v2_relay_c.jpg`.
- `v2_hosted.jpg`, `v2_hosted_peer.jpg` – Host-Wartelobby (Invite
  `3G58-06EH-WR90`, Arena `neroberg`), beigetretener Gast sichtbar.
- `v2_host_guestready.jpg`, `v2_host_bothready.jpg`, `v2_host_bottom.jpg` –
  Bereitschaftsstatus beider Spieler und Startknopf. `v2_host_bottom.jpg`
  zeigt noch die alte Lobby-Fußzeile mit Ersatzglyphen (`Rathaus · Brunnen ·
  Rad`); der Fix auf Wortsymbole ist unten beschrieben.

## Echter LAN-Koop bis zum Warteschirm

- `v2_coop_wave1.jpg` – gemeinsame Welle 1 nach `RUN START players=2 full=1`.
- `v2_coop_shop.jpg`, `v2_coop_after_levelup.jpg`,
  `v2_coop_shop_regular.jpg` – Shop mit Stufenaufstieg und regulärem Angebot.
  `v2_coop_shop_regular.jpg` zeigt noch den alten Defekt: Das Chat-Overlay
  verdeckt den `Fertig`-Knopf; der Fix ist unten beschrieben.
- `v2_waiting_raw.jpg`, `v2_waiting_real.jpg` (auch `.png`) – echter
  Warteschirm: `Warten auf Mitspieler …`, Welle-2-Vorschau, Hinweis auf die
  Schelle und Touch-Y-Knopf `Schelle` vollständig lesbar.
- `v2_slap_try.jpg` – Tap auf den Schelle-Knopf; der 0,23-s-Flash beim
  Empfänger wurde nicht im Bild gefangen (Grenze, kein Fehlerbeleg).
- `lan_trace.txt` – Android-Trace des Laufs: `LAN HOST
  bind=0.0.0.0:7777 local=192.168.1.157:7777 arena=neroberg`,
  `LAN WAITING LOBBY role=host`, `PLAYER JOIN slot=1 ... players=2`,
  `RUN START players=2 full=1 arena=neroberg`, `SHOP intermission wave=1`,
  `SHOP pick ... buyerSlot=0/1`, `SHOP player ready wave=1 revision=3`.

## Haptik (Usage=Game, Prioritätsereignisse)

- `haptic_proof_trace2.txt` – Trace: `bresche_break` 64× 45 ms,
  `flow_ready` 3× 60 ms, `zugabe_spent` 1× 50 ms, `level_up` 2× 65 ms,
  jeweils `usage=game`; `FLOW ZUGABE consumed` und `ABILITY CAST ... zugabe=1`.
- `vib_after_zugabe2.txt` – `dumpsys vibrator_manager`: Einträge mit
  `usage: unknown usage 14` (USAGE_GAME), Status `finished`, Steps 45/50/60/65
  ms, `amplitude=1,00`.
- `vib_bresche_break.txt` – früherer Dumpsys-Beleg derselben Usage.
- `haptic2_flow_ready_3.jpg` – Flow-Stufe 3 am Telefon.
- `haptic2_zugabe_spent.jpg` (auch `.png`), `haptic_bresche_screen.jpg` –
  Zugabe ausgelöst und Bresche-Kampfzustand.

## Finaler Normaldurchlauf (Titel, Lobby, Welle 1, Shop, Fusion, Pause, Optionen)

- `final_title.jpg`, `final_lobby.jpg`, `final_lobby_confirmed.jpg`,
  `final_lobby_start.jpg` – Titel, Lobby, Figur bestätigt, Startknopf.
- `final_wave1_a.jpg`, `final_wave1_b.jpg`, `final_wave1_c.jpg` – Welle 1 mit
  Warnstreifen und Meshy-Figuren. `final_wave1_b.jpg` zeigt noch den alten
  Defekt: Schadenszahlen lagen über dem Kopfgeld-Panel und der Elite-Leiste;
  der Fix ist unten beschrieben.
- `final_shop_wave1.jpg` – Shop mit vier Karten, Preisen, Inventar und
  Vertrags-Knöpfen bei 135 %.
- `final_fusion_select.jpg`, `final_fusion_p2.jpg`–`p5.jpg` – Fusion im
  Inventar, Rezeptseiten 1–5. `final_fusion_select.jpg` zeigt noch den alten
  Defekt auf Seite 1 (`… verlangsamen Gegne` vor dem `›`-Knopf); der Fix ist
  unten beschrieben und im 135-%-WARP-Proof belegt.
- `final_pause.jpg`, `final_options.jpg` – Pause und Optionen.

## Behobene Layout-Defekte dieser Runde (Code und Prüfweg)

Die vier im Audit gemeldeten Darstellungsfehler sind im Branch-Code behoben.
Die Belege sind WARP-Läufe mit derselben Slate-Oberfläche, darunter zwei neue
Live-Läufe mit echtem Chat-Widget im 135-%-Shop bzw. mit Kopfgeld-Panel und
Elite-Leiste in Welle 1, sowie UI-Automationstests. Die erneute Telefonaufnahme
mit dem Layout-Fix-APK vom 22. Dezember 2026 liegt vollständig in
[`layoutfix-20261222/INDEX.md`](layoutfix-20261222/INDEX.md); der Windows-
Shipping-Build 1.1.54 vom 20. Dezember ist mit diesem APK nicht
netzwerkkompatibel (Details dort).

1. **Fusions-Rezeptzeile bei 135 % (Seite 1 Thermoschock-Darts):**
   `FusionRecipeRowMobile` in `WS2Hud.cpp` nutzt statt einer
   `SScaleBox(ScaleToFitX)` eine `SWrapBox`: Formel und Beschreibung sind
   eigene Slots, bei Platzmangel bricht der Beschreibungsblock auf Zeile 2 um,
   `‹`/`›` und `ZIEL` bleiben stehen. Nachweis:
   `Docs/evidence/android-mobile-states-20261221-135/ui_state_proof.log`
   (`config textPercent=135 interfaceScalePercent=80`,
   `DONE result=PASS fails=0 states=5`, alle fünf `recipe_page`-Zeilen mit
   `formulaFits=1 formulaInside=1 descriptionFits=1 descriptionInside=1
   clipped=0`, Seite 2 `Thermoschock-Darts` vollständig) und
   `recipe_1..5.png`. Automation `WS2.UI.Layout.MobileStates` prüft den
   `Fusion135`-Positivfall sowie negative Clipping-Fälle für Formel und
   Beschreibung (`recipe_text_clipped`). Derselbe 135-%-Lauf mit sichtbarem
   Chat-Knopf (`Docs/evidence/android-mobile-states-20261221-chat/`) misst
   alle fünf Rezeptseiten erneut mit `clipped=0`. Telefon (22. Dezember,
   Layout-Fix-APK): `layoutfix-20261222/INDEX.md` (`fix1_fusion_recipe_page1.jpg`,
   `fix1_fusion_recipe_page2.jpg`; beide Seiten vollständig, `‹`/`›`/`ZIEL`
   sichtbar).
2. **Chat-Overlay über `Fertig` im Koop-Shop:** Der Footer reserviert bei
   sichtbarem Touch-Chat-Knopf 180 logische Pixel
   (`WS2HudLayout::Constants::LanChatShopReserve`); `WS2LanChat` synchronisiert
   das Flag über `SWS2Hud::SetLanChatCornerVisible`, und die Chat-Vorschau wird
   bei offenem Shop ausgeblendet. Automation `WS2.UI.Layout.MobileStates`
   prüft den Positivfall `CoopShop` (Chat-Ecke 1460,636,122,66; `Fertig`
   1230,656,123,52) und den Negativfall mit alter Footer-Geometrie
   (`Fertig` 1451,656,123,52 → `shop_button_overlapped_by_chat`) sowie
   Chat außerhalb des Viewports (`chat_corner_outside_viewport`).
   **Live-Nachweis Chat/Fertig und Levelup:** Der 135-%-/HUD-80-%-Lauf mit
   `-ws2mobileuistatechat` zeigt das echte Slate-Chat-Widget
   (`WS2LanChat`, Proof-Guard `#if !UE_BUILD_SHIPPING`) in allen vier
   Shop-Zuständen; die Proof-Auswertung liest die tatsächliche
   Chat-Knopf-Geometrie aus `LanChatWidget` (`chat
   state=reserved_sold/fusion/contract/levelup visible=1
   rect=1495.7,662.0,92.3,46.0`) und die echten Footer-Knöpfe:
   `Fertig` endet bei 1385.3 (`reserved_sold`), 1366.2 (`fusion`) bzw. 1397.0
   (`contract`), also mindestens 98.7 px links vom Chat-Knopf; im
   `levelup`-Zustand reserviert dieselbe Footer-/Karten-Reserve 180 logische
   Pixel, die drei Karten sind je 447.5 px breit und die dritte endet bei
   1391.2 (104.5 px links vom Chat-Knopf), alle Texte `fits=1`. Alle Zustände
   `result=PASS fails=0`, `DONE result=PASS fails=0 states=5`, kein
   `shop_button_overlapped_by_chat`
   (`Docs/evidence/android-mobile-states-20261221-chat/ui_state_proof.log`,
   fünf 1600×720-PNGs). Entfernt man die Footer- oder Karten-Reserve, rutscht
   der echte `Fertig`-Knopf bzw. die dritte Levelup-Karte unter den Chat-Knopf
   und die laufende Prüfung `CheckMobileStateSnapshot` schlägt mit
   `shop_button_overlapped_by_chat` fehl. Telefon (22. Dezember, Layout-Fix-APK,
   echter LAN-Koop): `layoutfix-20261222/INDEX.md`
   (`fix2_shop_coop_fertig_chat.jpg`; `Fertig` links von `Chat` ohne
   Überdeckung).
3. **Kopfgeld-Panel über Elite-Leiste:** Die Schadenszahlen werden in
   `SWS2Hud::OnPaint` jetzt vor `SCompoundWidget::OnPaint` (unter den
   HUD-Kindern) gezeichnet, statt die Karten zu übermalen; der Abstand des
   Elite-Slots wurde von 6 auf 10 erhöht. **Live-Nachweis Welle 1 mit Elite:**
   WARP-Lauf ohne `-ws2shoptestsolo` mit `-ws2elite=1` spawnt
   `BOUNTY SPAWN wave=1 enemy=juggernaut affix=BRUTAL reward=+18 Material`
   (`Docs/evidence/android-bounty-proof-20261221/trace.log`); die echte
   Slate-Messung in `hud_layout.txt` (18 Proben) zeigt Kopfgeld-Panel
   `672.13,122.31,255.74,123.32` (Unterkante 245.63) und Elite-Leiste
   `672.13,252.28,255.74,48.31/48.23` (Oberkante 252.28), also 6,65 px
   Abstand ohne Überlappung; Sichtbeleg `bounty_wave1.png` (1600×720). Die
   Zeichenreihenfolge der Schadenszahlen selbst ist nicht separat mit einem
   Screenshot bei aktiven Schadenszahlen belegt; die Sichtprobe am Telefon mit
   dem Layout-Fix-APK liegt vor (`layoutfix-20261222/INDEX.md`,
   `fix3_wave2_bounty_elite_damage.jpg`: Kopfgeld-Panel, Elite-Leiste und
   Schadenszahlen ohne Überlappung).
4. **Lobby-Fußzeile ohne Ersatzglyphen:** `SymbolLabel` in
   `WS2LobbyMiniGameRules.h` liefert `RATHAUS`, `BRUNNEN`, `RAD` und `?` statt
   `▲ ● ◆`; die Beschreibung lautet „Paare: Rathaus, Brunnen und Rad.“, die
   Kartenlabels skalieren per `SScaleBox` (`WS2LobbyMiniGame.cpp`).
   Automation `WS2.UI.LobbyMiniGame.MemoryRules` prüft die Wortsymbole und
   ASCII-Sicherheit (grün). Telefon (22. Dezember, Layout-Fix-APK, echte
   LAN-Wartelobby): `layoutfix-20261222/INDEX.md`
   (`fix4_lobby_memory_footer.jpg` mit „Paare: Rathaus, Brunnen und Rad.“,
   `fix4_lobby_memory_wordlabels.jpg` mit `BRUNNEN`/`RATHAUS`).

## 1024er-Texturen (Sichtprüfung)

- `hero_preview_crop.png` – Lobby-Vorschau der Meshy-Figur (1024er-Base-Map).
- `shop_icon_crop.png` – Shop-Icon (separates 160-px-PNG, keine der 31
  Texturen).
- `fused-wasser_tesla.jpg`, `fused-schrot_frost.jpg` – Fused-Modelle
  `Gewitterstrahl` und `Eisschrot` in Nahaufnahme (1024er-Texturen).
- `fused-dart_thermoschock.jpg`, `fused-dart_glut.jpg`,
  `fused-dart_frost.jpg` – Wurf-Shots der drei Dart-Rezepte aus dem Lauf mit
  `mobilefix3`; das gehaltene Modell ist während des 44-ms-Wurfs ausgeblendet.
  Die gehaltenen Modelle zeigen die am 22. Dezember 2026 nachgeholten Shots
  (`fused-held-dart_*.jpg`; 5 `fused-held-*`-Shots, `shots_requested=70
  shots_verified=70`): violettes Dreiring-Gerät, roter Nadeldart, rosa
  Kristalldart. Belege und Bildzuordnung:
  [`muzzleproof-20261222/INDEX.md`](muzzleproof-20261222/INDEX.md).
- `muzzle_proof.log` – `MUZZLE PROOF RESULT weapons=48 chains=3 fused=5
  shots_requested=65 shots_verified=65`. Der Lauf entstand mit Build
  262.078.543; danach wurde nur der Proof um einen Shot vor dem Wurf
  (`fused-held-*`) ergänzt (Build 262.074.511, nicht installiert; der Shot ist
  im Quellstand und damit im installierten Layout-Fix-APK vom 22. Dezember
  enthalten), um die drei gehaltenen Dart-Modelle am Telefon zu zeigen. Dieser
  Lauf wurde am 22. Dezember 2026 23:58 mit dem Layout-Fix-APK nachgeholt:
  `MUZZLE PROOF RESULT weapons=48 chains=3 fused=5 shots_requested=70
  shots_verified=70`, 5 `fused-held-*`-Shots, 0 fehlend
  ([`muzzleproof-20261222/INDEX.md`](muzzleproof-20261222/INDEX.md)).

## Offene Punkte (Stand 23. Dezember 2026)

ADB-Stand 23. Dezember 2026: Das Poco F7 Pro (`f030379a`) ist verbunden. Auf
dem Gerät erledigt und belegt:

- **Reset und Normalstart:** Zurücksetzen der Telefoneinstellungen und
  Normalstart ohne Proof-Kommandozeile; Belege in
  [`reset-20261222/INDEX.md`](reset-20261222/INDEX.md). Der am 22. Dezember
  gemeldete Fehler (kein Intro/Hauptmenü, direkt Leonidas-Arena, hängende
  Kamera) kam von der `UECommandLine.txt` aus dem MuzzleProof-Lauf vom
  21. Dezember 13:14; die Datei ist entfernt. Spielstände und Update-Verlauf
  blieben unverändert; `LastCrash.txt` und `Updates/*.apk` blieben liegen. Die
  Proof-Reste (`WS2PackageTrace.log`, `Saved/WS2/MuzzleProof`) wurden nach dem
  MuzzleProof-Lauf vom 22. Dezember 2026 aus dem App-Ordner entfernt (siehe
  [`layoutfix-20261222/INDEX.md`](layoutfix-20261222/INDEX.md)).
- **Layout-Fix-APK:** `C:/WS2-Android-1.1.54-layoutfix-20261222/`
  `WiesbadenSurvivors2-Android-arm64.apk`, 262.242.935 Bytes, SHA-256
  `59a5e33f…da2d`, Version 1.1.54/Code 71, ist installiert (ersetzt
  `mobilefix3`). Alle vier Layout-Fixes sind bei 135 %/Hochkontrast per
  Screenshot und Trace belegt; danach Standardwerte, keine Proof-/Trace-
  Kommandodateien, finaler Kaltstart mit nur APK-Kommandozeile (Intro →
  Titelmenü): [`layoutfix-20261222/INDEX.md`](layoutfix-20261222/INDEX.md).
- **MuzzleProof `fused-held` auf dem Gerät:** Lauf am 22. Dezember 2026 23:58
  mit dem installierten Layout-Fix-APK: `MUZZLE PROOF RESULT weapons=48
  chains=3 fused=5 shots_requested=70 shots_verified=70`, 5 `fused-held-*`-Shots
  (gehaltene Dart-Modelle `ThermoschockDarts`, `Glutpfeile`, `Frostpfeile`
  sowie `Gewitterstrahl`, `Eisschrot`), 0 fehlend; Proof-Log, Trace, Logcat
  und Shots, danach zweiter Reset und finaler Kaltstart (23. Dezember 2026
  00:04). Belege:
  [`muzzleproof-20261222/INDEX.md`](muzzleproof-20261222/INDEX.md),
  [`layoutfix-20261222/INDEX.md`](layoutfix-20261222/INDEX.md).
- **LAN-Koop mit Windows-Shipping (23. Dezember 2026):** Der Windows-Shipping-
  Build aus dem Branch-Stand (Code 1.1.55, Projektversion 1.1.54) lief mit dem
  installierten APK 1.1.54 als Gast am Telefon-Host durch Wellen 1 und 2 samt
  Shops (01:53–01:58); Guest-Trace, Host-Trace, Screenshots (Telefon; Gast:
  Shop und Welle 2), Build-Hashes und Endstand in
  [`coop-20261223/INDEX.md`](coop-20261223/INDEX.md).
- **In-App-Update 1.1.54 → 1.1.55 und Sichtprüfung 1.1.55 (23. Dezember
  2026):** Das Poco F7 Pro hat sich per In-App-Update von 1.1.54 (Code 71) auf
  die veröffentlichte 1.1.55-APK (Code 72, 262.243.935 Bytes, SHA-256
  `a1363913…a62f`) aktualisiert (02:24:38–02:28:05): Banner, WLAN-Download mit
  Abbruch bei 44 % und Fortsetzen (`.part` 121.794.807 → 157.561.712 Bytes),
  SHA-256-Prüfung, `UPDATE INSTALLIEREN` → Android-Resolver → Google-
  Paketinstaller, MIUI-Dialog „Riskante App“ übersprungen. Danach Titel
  „Version 1.1.55“ ohne Banner, Kaltstart 02:29:59, alle vier Layout-Fixes bei
  135 %/HUD 80 %/Hochkontrast belegt (Rezepte 1/5 und 2/5, Koop-Shop `Fertig`
  links von `Chat` mit Windows-Shipping 1.1.55, Welle-2-Kopfgeld/Elite/
  Schadenszahlen, Lobby-Fußzeile und Wortlabels), Standardwerte zurück,
  finaler Kaltstart 02:41:53 mit nur APK-Kommandozeile; 10 Spielstände
  byte-identisch. Belege:
  [`update-20261223/INDEX.md`](update-20261223/INDEX.md).
- **In-App-Update 1.1.53 → 1.1.54 und Rückkehr auf 1.1.55 (23. Dezember
  2026):** Die veröffentlichte 1.1.53-APK wurde per `adb install -r -d` auf
  dem Poco F7 Pro installiert (Spielstände erhalten) und der In-App-Weg
  1.1.53 → 1.1.54 mit dem dokumentierten QA-Feed-Schalter
  `-ws2updateapi=` auf die echte GitHub-Release v1.1.54 durchlaufen:
  Update-Hinweis, WLAN-Download von GitHub mit Abbruch bei 50 % und
  Fortsetzen (`.part` 170.065.179 → 203.325.228 Bytes), SHA-256-Prüfung
  (`c6e1668a…0247`), `UPDATE INSTALLIEREN` → Android-Resolver → Google-
  Paketinstaller, MIUI-Dialog „Riskante App“ übersprungen, Titel „Version
  1.1.54“, 10 Spielstände unverändert. Die Speicherprüfung ist neu in 1.1.54
  und im 1.1.53-Updater nicht enthalten; die Aufräumroutine des 1.1.54-Updaters
  wurde mit dem Folge-Update 1.1.54 → 1.1.55 über den öffentlichen Feed
  belegt (alte `.part`-Dateien weg), die Freiraum-Sperre bei 88 GB frei nicht
  ausgelöst (Automation `WS2.Update.StorageSpace` Success). Telefon danach
  wieder auf 1.1.55/72, Original-`Updates/`-Ordner und Spielstände
  unverändert. Belege:
  [`update-1153-1154-20261223/INDEX.md`](update-1153-1154-20261223/INDEX.md).

Gerätegebunden: keine offenen Punkte mehr (Stand 23. Dezember 2026); auch
der frühere Weg 1.1.53 → 1.1.54 ist auf dem Telefon belegt. Das
Telefon läuft auf der veröffentlichten 1.1.55-APK (Code 72); der
Windows-Kompatibilitätsbuild `Dist/Release-1.1.55-phone154/Windows/` bleibt
für die frühere APK 1.1.54 dokumentiert, der normale Release-Build 1.1.55
passt zur Android-APK 1.1.55 (Code 72).

Nicht gerätegebunden, weiter offen:

- Die Hörbarkeit der Musikqualität BINKA 40 ist nicht geprüft (Q40).
- Der Empfänger-Flash der Schelle wurde nicht als Screenshot gefangen
  (0,23 s); der Server-Pfad und der Warteschirm-Knopf sind belegt.
- Kein Mensch hat eine vollständige Runde gespielt (Rang 1 bleibt extern).
