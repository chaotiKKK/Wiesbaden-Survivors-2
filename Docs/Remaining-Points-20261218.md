# Restliche Verbesserungspunkte (18. Dezember 2026)

Stand nach Bearbeitung der Liste vom 18.12.2026, 09:19, auf Basis 1.1.43.
Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten
Paketen; keine neuen Binär-Assets. Punkte 3 (Endlos/Täglich) und 6
(Boss-Telegramme, gebündelte Schadenszahlen, Offscreen-Pfeile) waren bereits
erledigt (`89fccf5`). Belege: [Docs/evidence/remaining-points-20261218/INDEX.md](evidence/remaining-points-20261218/INDEX.md).

## 1. Diagnose und Hardware-Abnahme

- **Umgesetzt:** `WS2Diagnostics` (FPS, Bildzeit, Qualitätsstufe,
  Auto-Qualität, Gerät, Sitzungsstart, letzter Absturz) und Sitzungsmarker
  `Saved/WS2/SessionState.txt`/`LastCrash.txt` (`BeginSession` in `StartPlay`,
  `MarkCleanExit` in `EndPlay`). Optionskarte `DIAGNOSE` mit Livewerten und
  Textkopie der Zusammenfassung.
- **Geprüft:** Automation `WS2.Options.Diagnostics`; Editor-Build.
- **Offene Grenze:** echte Geräte- und Hardware-Abnahme (60-FPS-Ziel, Wärme,
  Touch mit echten Fingern, QR-Scan, Audio) ist ohne physisches Gerät und ohne
  Hardware-GPU nicht möglich. Nur WARP/Headless belegt.

## 2. Internet-Koop per Einladungslink oder Code (Prototyp)

- **Umgesetzt:** `WS2NetRelay` (reine Helfer für 6-stelligen Code ohne
  verwechselbare Zeichen, `ws2-relay://CODE@host:port`-Link, Parsing) mit
  Automation `WS2.Network.RelayCode`. UDP-Relay-Prototyp `Tools/ws2_relay.py`
  (Server, Host-Proxy, Gast-Proxy; reine Standardbibliothek, keine
  Spielpaket-Änderung) und Loopback-Test `Tools/test_ws2_relay.py`
  (Registrierung, Durchleitung, zwei Gäste mit getrennten Host-Quellports).
- **Geprüft:** 4 Python-Tests OK; Python-Gesamtsuite 246 Tests OK.
- **Offene Grenze:** Es gibt keinen gehosteten Relay und keinen echten
  Internet-Test über zwei Netze. Die Relay-Anbindung ist nicht in der
  Spiel-UI verdrahtet; der Code ist vorbereitet, der Link-Editor folgt mit
  einem erreichbaren Relay. Die Gravity-Suche lieferte keinen passenden
  UDP-Relay-Dienst im Katalog.

## 3. (erledigt, siehe RunModes-Telegraphs-20261218.md)

## 4. Mehr Gegner-, Boss- und Arena-Vielfalt

- **Umgesetzt:** `WS2ArenaEvents` mit drei Bausteinen, die die vorhandenen
  Gegnermodelle und Daten wiederverwenden:
  - **Arena-Ereignisse** auf geraden Wellen (nicht auf Bosswellen):
    `ELITEALARM` (Elite-Pack +10 % XP), `GOLDRAUSCH` (doppelte Materialien),
    `STURM` (+15 % Gegnertempo), `BLUTMOND` (+20 % Schaden, +20 % XP).
    Deterministisch aus Arena, Seed und Welle; Ankündigung als Toast und
    Wellenstatus `WELLE n · EVENT` (HUD zeigt den Zusatz).
  - **Wellenmuster** (`SCHWARM`, `FERNKAMPF`, `PANZER`, `ELITE`, sonst
    `GEMISCHT`) mit Gewichtsmultiplikatoren 2,6–3,2 für die passende Klasse;
    jede Klasse bleibt verfügbar.
  - **Elite-Fähigkeiten** für Elite-Klasse (`elite`, `juggernaut`, `mirror`,
    `vampire`): `ROBUST` (+45 % LP), `FLINK` (+25 % Tempo, +10 % Schaden),
    `BRUTAL` (+35 % Schaden), deterministisch je Welle.
  - Proof-Slices (`-ws2shortrun`/Roster-Proof) bleiben unverändert; Schalter
    `-ws2arenaevents=1` erzwingt Ereignisse, `-ws2noevents` schaltet sie ab.
- **Bossphasen:** bereits vorher datengetrieben vorhanden (alle 8 Bosse in
  `bosses.json` mit 3 Phasen inkl. Aufgaben, Arena-Zuständen und Add-KI);
  nicht neu erweitert.
- **Geprüft:** Automation `WS2.Wave.ArenaEvents`; Headless-Lauf mit
  `-ws2arenaevents=1`: `ARENA EVENT wave=2 event=sturm pattern=SCHWARM`,
  Welle 2 mit 61 Gegnern; Wellen 1/3 `pattern=FERNKAMPF`/`ELITE`.
- **Offene Grenze:** keine neuen 3D-Modelle; nur Mechanik- und
  Zusammensetzungsvielfalt. Keine Sichtprüfung der Toast-Anzeige.

## 5. Meisterschaftsziele und Bedrohungsstufen

- **Umgesetzt:** `WS2Mastery` (reine Formeln) und Profilfelder
  `HeroMasteryXp`, `ArenaMedals`, `SelectedThreatTier` (inkl. Export/Import
  in `ws2-profile-1`). Pro Held: Meisterschaftsstufe 1–20 (500 XP/Stufe),
  Titel `Neuling`/`Kämpfer`/`Veteran`/`Meister`/`Legende`; XP aus Kills plus
  Siegbonus. Pro Arena: Bronze/Silber/Gold je nach Bedrohungsstufe des
  Sieges, Bestwert bleibt. Bedrohungsstufen `NORMAL`, `SCHWER`, `ALBTRAUM`,
  `MEISTER` mit Gegner-LP/Schaden/Tempo sowie XP-/Materialbonus; frei ab
  1/3/5 Medaillen. Optionskarte `BEDROHUNGSSTUFE` mit Wechsel und
  Meisterschaftsanzeige; Lobby-Zeile zeigt Medaillen und Meisterschaft;
  `StartSolo` übergibt `ws2threat`; `CommitProfile` schreibt XP/Medaillen und
  verknüpft mit den automatischen Sicherungen.
- **Geprüft:** Automation `WS2.Progression.MasteryAndThreat`; Headless-Proof
  `-ws2threat=1`: `RUN THREAT tier=1 name=SCHWER hp=1.35 ...` und
  `PROFILE saved ... threat=1 mastery=Leonidas masteryXp=1 medals=0`.
- **Offene Grenze:** Medaillenvergabe bei Sieg ist nur über die Formeltests
  belegt (Proof endete mit Niederlage in Welle 1); keine Sichtprüfung der
  Optionskarte.

## 7. Laden- und Fusionserklärung

- **Umgesetzt:** HUD-Helfer `BuildSummary`, `FusionOverview`,
  `FusionOfferHint`, `ShopBuildHelp`; Shop zeigt Build-Zusammenfassung,
  Fusionsübersicht und Tipp; `FusionOfferTag` nutzt den Hinweis als Fallback
  ohne angepinntes Ziel.
- **Geprüft:** Automation `WS2.UI.Shop.BuildGuide`.
- **Offene Grenze:** keine neue Sichtprüfung des Shop-Layouts.

## 8. Touch-Komfort und Barrierefreiheit

- **Umgesetzt:** `WS2Touch::FLayout` um Ein-Hand-Profil (`BothHands`,
  `OneHandRight`, `OneHandLeft`), Vibrationsschalter, Cluster-Verschiebung
  (±100 in 25-%-Schritten, Presets), Haptik `ImpactLight`; Optionszeilen
  `Touch-Profil`, `Vibration` und Verschiebe-Pfeile; Overlay nutzt
  `MeasureOverlay`-Metriken.
- **Geprüft:** Automation `WS2.Input.Touch.*` (6 Tests) und erweiterte
  Layout-/Sanitize-Tests; Editor-Build.
- **Offene Grenze:** kein physisches Touch-/Android-Gerät; keine Sicht- oder
  Fingerprüfung der neuen Optionszeilen.

## 9. Spielstand-Backups, Export und Import

- **Umgesetzt:** `WS2ProfileBackup` mit Slots
  `WS2ProfileBackup-YYYYMMDD-HHMMSS` (max. 5), Text-Export
  `Saved/WS2/ProfileExport.ws2save` (`ws2-profile-1`, `key=value`), Import mit
  vorheriger Sicherung; automatische Sicherung nach jedem `CommitProfile`;
  beschädigter Hauptslot fällt auf den neuesten Backup zurück. Optionskarte
  `SPIELSTAND` mit Sichern/Exportieren/Importieren; Mastery-/Medaillenfelder
  werden mit exportiert/importiert.
- **Geprüft:** Automation `WS2.Profile.BackupAndTransfer`; im Proof
  `backup=WS2ProfileBackup-20261218-123252`.
- **Offene Grenze:** kein Gerätewechsel-Test; kein Cloud-Sync.

## 10. Koop-Komfort in der Lobby

- **Umgesetzt:** `WS2LanLobbyRules` um Verbindungsqualität
  (`gut` ≤60 ms, `mittel` ≤140 ms, `sonst schlecht`, `unbekannt`),
  Bereit-Zusammenfassung, Einstellungszeile und Roster-Zeilen mit
  Host-Kennzeichnung/Qualität; Host-RPC `ServerKickLobbyPlayer` (entfernt
  Mitspieler, Gast wird mit Begründung zurück ins Hauptmenü geschickt, Log
  `LAN LOBBY kick slot=%d ok=%d`); Einstellungsblock
  `SPIEL-EINSTELLUNGEN` mit `EINSTELLUNGEN BESTÄTIGEN`.
- **Geprüft:** Automation `WS2.Network.LanComfort`; Editor-Build.
- **Offene Grenze:** kein Zwei-PC-Test; Kick-Buttons und Bestätigungsblock
  sind nicht visuell geprüft.

## 11. Automatisierte Layoutprüfung

- **Umgesetzt:** `WS2HudLayout` (Standard-Viewports Desktop 1280×720,
  1920×1080, 2560×1080; Touch 1280×720, 1920×1080, 2560×1600; Shop-Skalierung,
  Karten-/Ergebnisbreiten, Touch-Maße) und Automation
  `WS2.UI.Layout.Viewports`.
- **Geprüft:** Automation grün; Editor-Build.
- **Offene Grenze:** reine Logikprüfung, kein Screenshot-Vergleich; die
  CI-/Pipeline-Anbindung über die vorhandenen Testläufe hinaus ist nicht
  eingerichtet.

## Gesamtprüfung

- Editor-Build `release_build.py --version 1.1.43 --step editor`: `PASS`,
  `RELEASE_BUILD_OK`, Exit 0 (nach manuellem Zwischenbau mit separatem
  UBT-Log, weil ein fremder PaxAeterna-Build kurzzeitig das globale UBT-Log
  sperrte).
- Automation `Automation RunTests WS2`: **153/153 `Success`**, 0 `Fail`,
  Exit 0 (vorher 144, +9 neue Tests: Diagnostics, BackupAndTransfer,
  BuildGuide, Viewports, LanComfort, MasteryAndThreat, ArenaEvents,
  RelayCode und ein zusätzlicher Touch-Test).
- Python: `Ran 246 tests ... OK (skipped=1)` (inkl. 4 Relay-Loopback-Tests);
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`.
- Headless-Proofs: `-ws2threat=1 -ws2runoutcomeproof=solo` (Bedrohung,
  Mastery, Backup) und `-ws2arenaevents=1` (Ereignis/Muster). Beide Prozesse
  wurden nach dem Nachweis per Timeout beendet (Exit 124), wie bei früheren
  Proofs.
- `git diff --check` sauber (nur CRLF-Hinweise).
