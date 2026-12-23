# Wiesbaden Survivors 2 · 1.1.55 (Windows und Android)

Stand 23. Dezember 2026. 1.1.55 ist das Ausbau-Release für Spielgefühl und
Mobiltauglichkeit: Die sechs Punkte der Ausbaurangfolge sind umgesetzt –
Gefahrensprache, Boss-Signaturen, Fusion und Waffenstufen, Koop-Signale,
Arena-Atmosphäre und Rundenfortschritt –, dazu kommt das Flow-Spielgefühl für
Gameplay, Grafik und Spielspaß. Die vier Layout-Fehler am Telefon sind
behoben, und die Android-APK ist durch 1024er-Texturen und BINKA 40 deutlich
kleiner. Die Balance bleibt gegenüber 1.1.54 unverändert. Version 1.1.55,
Android-Versionscode 72.

**Veröffentlichung:** 23. Dezember 2026, öffentliches `latest` mit neun Assets
unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.55
(Tag `v1.1.55`).

## Das ist neu

### Gefahrensprache (Ausbaurangfolge Punkt 1)

- **Eine Quelle für 16 Angriffsarten:** `Source/WS2Core/Public/WS2DangerLanguage.h`
  und `WS2DangerLanguage.cpp` enthalten Form/Muster, Farbe, Beschriftung und
  Klangnamen. Jede Gegner- und Bossangriffsart kündigt sich über Aufleuchten am
  Angreifer, eine eigene Boden-/Trefferform, einen hellen Geschosskern, einen
  eigenen prozeduralen Klang und bei Angriffen außerhalb des Sichtbereichs über
  einen beschrifteten Warnpfeil am Bildschirmrand an.
- **Nicht nur Farbe:** Läufer, Wucht, Bolzen, Spucker, Salve, Mörser, Exploder
  und alle Boss-Warnstile/Fähigkeiten (Ring, Fächer, Kreuz, Streuung, Ansturm,
  Bollwerk, Heilung, Blink, Rally) haben je eine eigene Form-/Muster-Kombination
  und einen eigenen Klang (`danger_*`, 16 neue `WS2Audio::ESfx`-Cues).
- **Weniger Blitze:** `WS2Danger::GlowScale(true)=0.55`; die Option „Weniger
  Blitze“ dämpft zusätzlich. Koop, Touch, Gamepad und Farbsehschwäche sind
  berücksichtigt; die Balance und alle Datenbanken bleiben unverändert.
- **Tests:** `WS2.Visual.DangerLanguage.Catalog`, `WS2.Audio.DangerLanguage.Cues`
  und `WS2.Visual.DangerLanguage.Runtime` prüfen Tabelle, Klänge und die echten
  Auslösepfade. Doku: [Gefahrensprache](Gefahrensprache-20261222.md).

### Boss-Signaturen (Punkt 2)

- **Acht eigene Auftritte:** Jeder der acht benannten Bosse (`kurhaus`,
  `nerobahn`, `kochbrunnen`, `rogueki`, `bergbahn`, `sirenkollektiv`,
  `thermalquelle`, `marktturm`) hat eine eigene Bewegungsart, ein eigenes
  Boden-Emblem, eine eigene Akzentfarbe, einen eigenen prozeduralen Klang
  (`boss_sig_*`) und ein eigenes Körper-/Laufmuster.
- **Nur Darstellung:** `Content/Data/bosses.json` wurde nicht angefasst; Leben,
  Tempo, Radius, Schaden, Phasen und Fähigkeiten stammen weiter aus der
  Datenbank. Die Schrittweite bleibt exakt `Speed * ArenaSpeedMul * Dt`.
- **Koop und HUD:** Der Boss-Index und der Signaturname werden repliziert; HUD
  und Einstellungen zeigen die Signatur, „Weniger Blitze“ dämpft den Puls.
- **Tests:** `WS2.Visual.BossSignatures.CatalogAndAudio` und
  `WS2.Visual.BossSignatures.Runtime`. Doku:
  [Boss-Signaturen](Boss-Signaturen-20261222.md).

### Fusion und Waffenstufen fühlbar (Punkt 3)

- **Banner, Abzeichen, Welt-Cues, Klänge, Haptik:** Waffenstufen 1–5 und die
  fünf Rezepte (`dart_thermoschock`, `dart_glut`, `dart_frost`, `wasser_tesla`,
  `schrot_frost`) zeigen Stufe, Name, Emblem und Farbe über Banner, dauerhafte
  HUD-Abzeichen, Boden-/Welt-Cues, eigene prozedurale Cues und Haptik
  (`WeaponUpgrade`, `Fusion`).
- **Unveränderte Balance:** `weapons.json` und `fusion_recipes.json` wurden nicht
  angefasst; es gibt keine neuen Binär-Assets.
- **Tests:** `WS2.Feel.UpgradeFeel.CatalogAndAudio`,
  `WS2.Feel.UpgradeFeel.WorldCueAndReduceFlash` und
  `WS2.Feel.UpgradeFeel.GameplayPath`. Doku:
  [Fusion und Waffenstufen](Fusion-Waffenstufen-20261222.md).

### Koop-Signale (Punkt 4)

- **Acht Signale:** `Down` (K. O.), `Revive` (WIEDER DA), `Ready` (BEREIT),
  `Slap` (SCHELLE), `Ability` (FÄHIGKEIT), `ZugabeReady` (ZUGABE BEREIT),
  `Zugabe` (ZUGABE) und `Evade` (AUSWEICHEN) erscheinen in der Partyleiste, als
  Banner, Bodenring und Randpfeil und haben je einen eigenen Klang (`coop_*`).
- **Klare Sprache und Slots:** Eigene Aktionen sprechen mit „DU …“, Mitspieler
  mit dem Heldnamen; vier feste Slotfarben unterscheiden die Spieler. Die
  Wiederbelebungszeit `DownReviveSeconds = 3,2` ist die einzige Quelle für
  Signal, HUD und Respawn-Timer.
- **Tests:** `WS2.Feel.CoopSignals.CatalogAndAudio`,
  `WS2.Feel.CoopSignals.WorldCueAndReduceFlash`, `WS2.Feel.CoopSignals.ShopPaths`
  und `WS2.Feel.CoopSignals.CombatPaths`. Doku:
  [Koop-Signale](Koop-Signale-20261222.md).

### Arena-Atmosphäre (Punkt 5)

- **Sieben unterscheidbare Arenen:** `kurpark` (Brunnennebel), `innenstadt`
  (Fassadenlicht), `schlachthof` (Kesseldampf), `labor` (Röhrenflackern),
  `rheinufer` (Uferwind), `warmerdamm` (Abendgold) und `neroberg` (Rosenwind)
  haben eigene Lichtstimmung, Dunst-/Schattenfarben, Welt-Motiv (Pollen,
  WindowGlow, SteamEmbers, LabSparks, RiverMist, EveningGold, SummitPetals),
  Intro-Zeile und Klang (`arena_mood_*`).
- **Lobby und HUD:** Die Arena-Auswahl nennt Label und Tagline; die Intro-Dauer
  beträgt einheitlich 4,6 s. Keine neuen Binär-Assets, keine Balance-Änderung.
- **Tests:** `WS2.Visual.ArenaAtmosphere.CatalogAndAudio` und
  `WS2.Visual.ArenaAtmosphere.Runtime`. Doku:
  [Arena-Atmosphäre](Arena-Atmosphaere-20261222.md).

### Rundenfortschritt und Abschluss (Punkt 6)

- **Gemeinsames Fortschrittsmodell:** `WS2RunProgress.*` ist die einzige Quelle
  für Wellenziel, Boss-Meilensteine, Fortschrittsbalken und Abschlusstexte. Das
  HUD zeigt unter dem Timer einen schmalen Balken mit Zeile wie
  `WELLEN 7/20 · Nächster Boss: Welle 10` (auf Touch kompakt `7/20 · Boss 10`).
- **Ehrlicher Abschluss:** Das Ergebnispanel verbindet Wellenstand und
  Profil-Bilanz (`CommitProfile` als einzige Quelle für Bestwelle, Meisterschaft
  und Medaille) über die echten Spielpfade.
- **Tests:** `WS2.Progress.ModelAndReplication`, `WS2.Progress.RuntimeFlow`,
  `WS2.Progress.RestartFinishedRun` und `WS2.Progress.SoloResume`; Doku:
  [Rundenfortschritt](Rundenfortschritt-20261222.md).

### Flow-Spielgefühl

- **Gameplay, Grafik und Spaß:** Das bestehende Flow-System (schnelle Kills →
  Stufe 1–3 → freie Zugabe) zeigt sich jetzt in allen drei Bereichen: Der
  Magnet wächst mit dem Flow (Radius 330 + 65 je Stufe, Tempo 900 + 90 je
  Stufe), um den Helden liegt eine Bodenaura (Stufe 1 drei blaue Bögen, Stufe 2
  sechs orange Bögen, Stufe 3 goldener Vollring mit vier Kronen-Balken), und
  bei Stufe 1 und 2 erscheint ein kurzer Callout `IM FLUSS · STUFE 1/3` bzw.
  `IM FLUSS · STUFE 2/3` mit `Kette %d · noch %d bis ZUGABE`.
- **Eine Quelle:** `WS2FlowFeel.*` enthält Magnet, Aura und Callout; der
  gemeinsame Bodenbalken-Baukasten `WS2GroundBars.*` wird auch von den
  Koop-Signalen genutzt. Keine neuen Gameplay-Regeln, keine Balance-Änderung.
- **Tests:** `WS2.Combat.Flow.FeelRulesAndCallout` und
  `WS2.Combat.Flow.FeelWorldAura`. Doku:
  [Flow-Spielgefühl](Flow-Spielgefuehl-20261222.md).

### Mobil-Feinschliff und Telefonabnahme

- **Vier Layout-Fehler behoben:** Die Fusions-Rezeptzeile passt bei 135 %
  Schrift vollständig; im Koop-Shop liegt `Fertig` frei links neben `Chat`
  (auch im Levelup mit Chat-Reserve); Kopfgeld, Elite-Leiste und Schadenszahlen
  überlagern sich nicht mehr; die Lobby zeigt Wörter statt Ersatzglyphen.
- **Am Gerät belegt:** Poco F7 Pro (`f030379a`) mit Layout-Fix-APK (1.1.54/71,
  262.242.935 Bytes) bei 135 % Schrift, HUD 80 % und Hochkontrast per
  Screenshot und Trace geprüft; danach Standardwerte wiederhergestellt, alle
  Proof-Dateien entfernt und Kaltstart mit nur APK-Kommandozeile (Intro →
  Titelmenü). Der MuzzleProof-Lauf `fused-held` bestätigt
  `shots_requested=70 shots_verified=70`, 5 `fused-held-*`-Shots, 0 fehlend.
  Belege:
  [Telefonabnahme](../evidence/phone-abnahme-20261221/INDEX.md),
  [Layout-Fix](../evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md),
  [MuzzleProof](../evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md).
- **Kleinere Android-APK:** 31 Texturen auf 1024 Pixel und Musik in BINKA 40
  senken die APK von 323.310.655 Bytes (1.1.54) auf 262.243.935 Bytes;
  die frühere 2048er-Rückkehr würde das 285-MB-Budget sprengen (Doku:
  [Android-Download-Größe](Android-Download-Groesse.md)).

### Balance unverändert

- `Content/Data/bosses.json`, `weapons.json`, `arenas.json` und
  `fusion_recipes.json` wurden nicht angefasst. Die 20-Wellen-Kampagnen- und
  Boss-Nachweise decken alle 20 Wellen ab (`Tools/run_boss_balance_proofs.py`,
  [Balance-Matrix](Balance-Matrix-20261220.md)).

## Prüfungen und Belege

- **Build und Pakete:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK  steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.55
  apk_bytes=262243935 budget_bytes=285000000 headroom_bytes=22756065`;
  Delta 1.1.54 → 1.1.55 `PASS` (10 geändert, 0 entfernt, 416.736.813 Bytes,
  397,4 MiB); Update-Simulation 1.1.54 → 1.1.55 `PASS` (Download
  524.839.176 Bytes, 30 Einträge, Neustart ohne neue Anfrage);
  `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.55 (not published)`,
  Exit 0, Log `Build/release_all_1.1.55_local.log`.
- **Automation:** `Automation RunTests WS2`: **208/208 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_1.1.55.log`).
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** 434 Python-Testläufe aus 23 Modulen OK
  (2 übersprungen), `Build/python_release_1.1.55.log`;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `package_windows_release.py --verify` `PASS staged manifest files=33`;
  `check_android_release.py --version 1.1.55` `ANDROID_ARTIFACT_OK 1.1.55
  arm64-v8a 262243935
  A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F`
  (`Build/android_release_check_1.1.55.log`);
  alle Werte im Detail stehen in [Docs/Release-1.1.55.md](../Release-1.1.55.md).
- **Gerät:** Siehe Mobil-Feinschliff oben; die 1.1.55-APK selbst wurde noch
  nicht auf dem Telefon installiert (Geräteabnahme der Layout-Fixes lief mit
  dem Branch-APK-Stand 1.1.54/71).

## Offene Punkte

- **Manuelle Spielprüfung:** Kein Mensch hat eine vollständige Runde mit 1.1.55
  gespielt (Rang 1 bleibt extern). Die 20-Wellen-Proofs und die Automationsläufe
  sind maschinelle Nachweise.
- **Gerätegebunden offen:** In-App-Update auf dem Telefon (Update-Hinweis,
  WLAN-Download, Speicherprüfung, Fortsetzen und Systemdialog) sowie die
  vollständige Sichtprüfung der 1.1.55-APK (Versionscode 72) auf echter
  Hardware stehen aus; belegt ist die `adb`-Installation auf dem Branch-Stand.
- **Nicht gerätegebunden offen:** Hörbarkeit der Musikqualität BINKA 40 (Q40),
  Empfänger-Flash der Schelle als Screenshot (0,23 s) und die menschliche
  Testrunde.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.55
  wurde deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht (offline laufender Tag-Workflow wird
  wie bei 1.1.54 abgebrochen).
