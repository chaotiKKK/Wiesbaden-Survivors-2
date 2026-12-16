# Sichtbelege, Balance und Stabilität – 1.1.30 (Windows und Android)

Stand 16. Dezember 2026 (Guardian-Fix und Android-Startfix). 1.1.30 schließt
die Mission ab: Waffen schwächer, Gegner zäher, weniger Fernkampf und mehr
Horden zum Kiten. Jede sichtbare Änderung ist mit echten, aus dem gepackten
Shipping-Build aufgenommenen Bildern belegt; jeder dabei gefundene Defekt ist
behoben. Windows-Paket und Android-APK wurden aus dem finalen Stand gebaut und auf einem Poco mit Android 17 geprüft.

> **Review-Nachtrag 16. Dezember 2026:** Der optionale Tanzmodus wurde aus dem
> Quellstand entfernt, weil Titelbild und Arena-Darstellung nicht release-fähig
> waren und Belege sowie Tests fehlten. Die alten Titel-Platzhalter wurden
> durch Meshy-Grafiken ersetzt (Logo, Button, Panel, Wolke, Sonne); die
> Beschriftungen nutzen Atkinson Hyperlegible Bold. Die bereits
> veröffentlichten 1.1.30-Pakete bleiben unverändert und enthalten noch den
> Tanzmodus sowie die alten Titel-Grafiken. **TTK-Nachtrag (nur Quellstand):**
> Der Balance-Check zieht die Grenzen auf 30 s (Welle 20 mit Pistole T3) und
> 40 s (wellengerechte Pistole) enger; Elite-Wache, Kolosswache und Panzer
> haben im Quellstand 145, 140 bzw. 120 Basis-HP (statt 205/208/126). Die veröffentlichten
> 1.1.30-Pakete enthalten weiterhin die alten Werte. Ein neuer Build/Release
> ist nötig, damit der bereinigte Stand ausgeliefert wird. Editor-Build
> erfolgreich (`Build/editor_build_1.1.30_review.log`), Titel-Sichtbeleg
> `Build/TitleReview2_small.jpg`, `WS2.Combat.Boss.GuardianAura` erneut
> `Result={Success}` (`Build/automation_guardian_review.log`). Nach dem
> TTK-Nachtrag erneut geprüft: Editor-Build `RELEASE_BUILD_OK`
> (`Build/editor_build_1.1.30_ttk.log`), Guardian-Test `Result={Success}`
> (`Build/automation_guardian_ttk.log`), Balance-Check Exit 0, Doku-Check
> `DOC_ARTIFACTS_OK` (`Build/docs_check_ttk.log`), `git diff --check` Exit 0.
> **Horden-Nachtrag (nur Quellstand):** Die Wellen-Picks steigen auf
> 50 + 8·Welle (Boss-Begleitung 28/42/56/75), `MaxAliveCap` auf 1024 (vorher
> 896). Die Range-Gewichte halbieren sich auf 0,1–0,3; die Packs von
> `charger`, `ghost`, `leech`, `spliter` und `vampire` wachsen von 2 auf 3,
> die Gewichte von `charger`/`spliter` auf 30/24 und die Kern-Horden
> `runner`/`swarm`/`walker` auf 130/120/100. Im 20-Wellen-Check steigen die
> Spawns von 5.313 auf 6.624 (+24,7 %), der Fernkampf-Anteil sinkt von
> 0,40 % (21) auf 0,12 % (8) und die Kern-Horden von 3.814 auf 4.832
> (+26,7 %); Waffen- und Gegner-Schaden bleiben unverändert, die TTK-Grenzen
> 30 s/40 s bleiben grün (W20 Kolosswache 28,16 s; langsamster Kill Panzer
> W7/T1 39,37 s). Editor-Build `RELEASE_BUILD_OK`
> (`Build/editor_build_1.1.30_horde.log`), `WS2.Combat.WaveEntry.RimBeats`
> und `WS2.Combat.Boss.GuardianAura` `Result={Success}`
> (`Build/automation_waveentry_horde.log`, `Build/automation_guardian_horde.log`),
> Balance-Check Exit 0 (`Build/balance_check_horde.log`), Doku-Check
> `DOC_ARTIFACTS_OK` (`Build/docs_check_horde.log`), `git diff --check` Exit 0.
> Die veröffentlichten 1.1.30-Pakete bleiben unverändert (alte Gewichte,
> Packs, Picks, `MaxAliveCap` 896, HP 205/208/126).

## Guardian-Fix

- **Guardian-Aura schützt jetzt auch den Boss.** Die Schadensdämpfung der
  Guardian-Aura (×0,78 im Radius 360) gilt jetzt auch für Bosse; vorher war
  der Boss von der Aura-Prüfung in `WS2Crowd.cpp` ausgenommen, nicht von
  `DamageEnemy`. Der Guardian selbst bleibt ausgenommen. Automatisiert geprüft
  in `WS2.Combat.Boss.GuardianAura` (Adds, Boss, Radius, Tod).


## Balance

Alle Zahlen vergleichen 1.1.28 mit dem veröffentlichten 1.1.30-Stand, sofern
nicht anders genannt; die vollständige Tabelle und der Messlauf stehen in
[Combat-Balancing-2026-12-16.md](Combat-Balancing-2026-12-16.md). Für den
bereinigten Quellstand gelten zusätzlich der TTK-Nachtrag im Review-Kasten
(Elite-Wache 145, Kolosswache 140, Panzer 120 Basis-HP) und der Horden-Nachtrag
(Range-Gewichte, Nahkampf-Packs, Wellen-Picks, `MaxAliveCap` 1024).

- **Waffen schwächer.** Der letzte Balancing-Schritt senkt alle 45 Waffen in
  allen vier Stufen (180/180 Stufen) auf `×0,78` Schaden; gegenüber 1.1.28
  liegt der Schaden im Schnitt bei rund 58 % (Spannweite etwa 33 % bis 101 %).
  Der Vorschlaghammer bleibt in den Stufen 0 und 1 praktisch unverändert
  (101 %), sinkt in Stufe 2 und 3 aber auf rund 65 %. Feuerraten, Krit-Werte
  und Projektilzahlen sind unverändert.
- **Gegner halten mehr aus.** Die Trefferpunkte steigen gegenüber 1.1.28 bei
  den 27 Typen außer der Brut auf etwa das 2,12- bis 2,25-Fache (im Schnitt
  ×2,16); im letzten Schritt wurden ihre Basis-HP mit ×1,35 multipliziert (auf
  ganze HP gerundet, tatsächlicher Faktor 1,33–1,38). Die Brut steigt im letzten
  Schritt von 8 auf 18 HP (×2,25) und gegenüber 1.1.28 von 5 auf 18 (×3,6):
  Läufer 11 → 24, Brut 5 → 18, Schlurfer
  20 → 43, Drohne 13 → 28, Schütze 17 → 36, Spucker 22 → 47, Mörser 34 → 73,
  Wächter 52 → 112, Sirene 40 → 86.
- **Gegner teilen härter aus.** Der Basisschaden steigt bei 23 von 28 Typen
  (15× um 1, 7× um 2, Elite-Wache um 3): Läufer 6 → 7, Brut 3 → 4, Schlurfer
  8 → 9, Rammer 14 → 16, Panzer 13 → 15, Elite-Wache 18 → 21, Kolosswache
  16 → 18, Sirene 6 → 7.
- **Weniger Fernkampf, mehr Horde.** Die Gewichte aller sieben Fernkämpfer
  sinken deutlich (Schütze 20 → 0,6, Spucker 16 → 0,4, Kreisel 16 → 0,6,
  Mörser 13 → 0,4, Bomberdrohne 12 → 0,6, Sirene 9 → 0,4, Wächter 11 → 0,2).
  Läufer (30 → 93, Pack 1 → 2), Bruten (26 → 83, Pack 1 → 3) und Schlurfer
  (24 → 74, Pack 1 → 2) kommen häufiger und in größeren Gruppen, damit Kiten
  und Hordenkontrolle im Vordergrund stehen. Die Support-Gewichte sinken
  ebenfalls (Sanitäter 11 → 4, Schildträger 11 → 5, Beschwörer 9 → 4, Weber
  15 → 4). Im 20-Wellen-Messlauf ohne Bosse sinkt der Fernkampf-Anteil in der
  geplanten Queue im letzten Balancing-Schritt von 2,3 % auf 0,4 % (Wellen
  1–20: 141 → 25 von 6.145 → 6.668 Gegnern).

## Titelmenü, Böden und behobene Defekte

- **Titelmenü und helle Arena-Böden.** Der Titel hat Fokus-Highlight,
  Laden-Button und Meshy-Grafiken (Logo, Button, Panel, Wolke, Sonne);
  die Beschriftungen nutzen Atkinson Hyperlegible Bold. Die Boden-Texturen der
  sieben Schauplätze sind aufgehellt (Kurpark, Innenstadt, Warmerdamm,
  Rheinufer, Neroberg, Schlachthof, Labor).
- **Waffenmodelle farbig und deutlich kleiner.** Die Laufzeitfarbe der
  getragenen Waffen nutzt `M_WS2WeaponTint` mit Sättigung mindestens 0,94 und
  Helligkeit 0,45–0,72. Alle 45 Waffenmodelle sind im finalen Muzzle-Proof
  erfasst; der direkte Vergleich mit 1.1.28 zeigt kleinere, kräftig gefärbte
  Modelle statt großer weißer Silhouetten.
- **Waffen-FX und Projektile pro Waffe unterscheidbar.** `WeaponFxColor`
  (Sättigung mindestens 0,96, Helligkeit 0,45–0,60) ersetzt den bisherigen
  Weiß-Mix in Mündungsfeuer, Projektilen und Wasserstrahl. Die Mündungsstärke
  sinkt von 2,45 auf 1,35, der Weißanteil im Kern von 0,68 auf 0,07 (Wasser
  0,34/0,14). Jedes Projektil trägt seine Waffenfarbe ohne Aufhellung, eine
  eigene Layer-Kennung aus Palette und Bauteil sowie eine palettenabhängige
  Silhouettenvariante (Länge, Breite, Drehung). `FWS2NetProjectile.WeaponId`
  repliziert die Waffenkennung für Clients. Der Laserzirkel zeichnet jetzt
  sechs kräftige Bögen um den echten Aura-Radius statt zwei dünner Arme.
- **Kettenblitze treffen im Beweis ein Ziel.** Der Projektil-Proof setzt vor
  jedem Schuss ein Nicht-Boss-Ziel in 120 Einheiten Entfernung (innerhalb der
  kleinsten Kettenreichweite 150) und leert zuvor alle flüchtigen Effekte
  (`ClearCombatFxForProof`). Dadurch zeigen Tesla, Blitzableiter und
  Leg-Neroberg ihre Kette sichtbar, und jeder Schuss ist isoliert.
- **Summoner- und Boss-Add-Spawns sind telegraphiert und sichtbar.** Neue
  Gegner aus Beschwörungen laufen über `QueueTelegraphedSpawn` (0,64 s
  Vorwarnung), werden als `CrowdSpawnTelegraphs` im GameState repliziert und
  zusammen mit den regulären `SpawnTelegraphs` als orange Schraffur gerendert.
  Jeder Eintrag trägt jetzt `EnemyId` und `Source` (`EWS2SpawnTelegraphSource`:
  WaveBeat, Summoner, BossAdd); die Traces nennen Spawn-Typ und Quelle.
  Boss-Adds erscheinen auf einem Ring außerhalb der Boss-Silhouette (92 Einheiten
  Abstand zur visuellen Boss-Grenze, auf der Spielerseite): Vorher lagen ihre
  Schraffurfelder unter dem Boss-Mesh und waren im Bild nicht zu sehen.
  Der Automationstest `WS2.Combat.Boss.PartyDamage` prüft jetzt ausdrücklich
  Quelle, Add-KI, das Schraffurfenster vor dem Spawn und den erhaltenen
  Party-Schadenmultiplikator.
- **Giftblick zeigt wieder Waffe, Mesh und Cue.** Die Waffe „Giftblick“ wird
  als Tesla-Mesh dargestellt und spielt den Beam-Cue.
- **Sound-Cadence pro Waffe.** `LastWeaponByOwner` merkt sich jetzt Besitzer
  und Cue; ein Waffenwechsel unterdrückt den neuen Cue nicht mehr.
- **Shop passt auf einen Schirm.** Die Höhenbegrenzung sitzt außerhalb der
  Skalierung, lange Angebotstexte werden zweizeilig gekürzt, Rezepte sind bei
  Fusion standardmäßig offen, und Reroll sowie „Fertig“ bleiben sichtbar.
- **Spawn-Schraffur wird nur auf dem Schirm aufgenommen.** Der Capture wartet
  auf ein nicht-leeres Schraffurfeld innerhalb des Sichtbereichs (Projektion
  mit 90-px-Rand) und prüft das echte Zeitfenster. Mit
  `-ws2crowdtelegraphshot=` wird gezielt ein Summoner- oder Boss-Add-Feld aus
  `CrowdSpawnTelegraphs` aufgenommen: mitten im echten 0,64-s-Fenster
  (mindestens 0,12 s nach Start, mindestens 0,18 s vor dem Impact). Auf dem
  Host muss der passende Eintrag in `PendingCrowdSpawns` vor `SpawnAt` noch
  existieren; auf dem Client werden replizierter Eintrag und Zeitfenster
  geprüft. Die Trace nennt Rolle, Serial, `id`, `source`, Start, Impact,
  Restzeit, Bildschirmposition sowie Patch- und Streifenzahl.
- **Projektil-Capture fasst auch Einzelteile.** Die Bedingung prüft
  `Parts.Num() > 0` statt nur zwei Teile oder ein Mesh.
- **Fusion per Kommandozeile.** `-ws2fusion` wird auch als bare Schalter
  erkannt.
- **Android startet wieder.** Die Fokus-Pause rief auf jedem Tick
  `FPlatformApplicationMisc::IsThisApplicationForeground()` auf. Diese Funktion
  ist auf Android nicht implementiert und löste einen Fatal Error aus; die App
  beendete sich dadurch nach etwa zwei Sekunden. `TickFocusPause` nutzt jetzt
  `FApp::HasFocus()` (auf Desktop dieselbe Abfrage, auf Android sicherer
  Standard). Auf dem Poco lief 1.1.30 danach im Titel und im Solo-Lauf bis zum
  Händler nach Welle 1 ohne Fatal Error.

## Gerenderte Belege aus dem gebauten Spiel

Alle finalen Bilder liegen unter `Build/evidence_1.1.30/final/` und stammen
aus dem gepackten Shipping-Build (`Dist/Release-1.1.30/Windows`). Die
Trace-Logs nennen den Pfad der Shipping-EXE, Laufzeit-PID und die geprüften
Zustände.

| Punkt | Beleg (final) | Ergebnis im Bild |
| --- | --- | --- |
| (a) Waffenmodelle farbig und kleiner | `muzzle/shots/weapon-*.png` (45 Modelle), `muzzle/sheet_01..06.jpg`, `muzzle/compare_1.1.28_vs_1.1.30.jpg`, `muzzle/muzzle_proof.log` | 62/62 Aufnahmen: alle 45 Waffenmodelle plus 3 Ketten, 5 Fusionen und Ring/Wasserschläuche. Modelle in Gelb, Orange, Cyan, Pfirsich, Grün, Pink, Violett und Blau; Vergleich zeigt sie deutlich kleiner als 1.1.28. |
| (b) Waffen-FX und Projektile sichtbar und pro Waffe unterscheidbar | `projectile/proj_<id>.png` (45), `proj_zoom_01..05.jpg`, `proj_full_01..05.jpg`, `detail_1.jpg`, `projectile/trace.log` | 45/45 Schüsse (`result=PASS`): z. B. Blitzableiter gelbe Kette, Tesla cyan Kette, Leg-Neroberg violette Kette, Laserzirkel sechs cyan Ringbögen, Vortex magenta Ring, Giftblick grüner Strahl, Löschwasser blauer Strahl, Sternenbogen pinke Bögen, Flammenwerfer orange, Plasma cyan, Schrottkanone gelb, Getränkekiste roter Kasten, Taubenschwarm blaue Vögel, Raketen/Nagler/Messer/Speer eigene Silhouetten und Farben. |
| (c) Eigener Sound-Cue pro Waffe | `Build/audio_proof_1.1.30.log`, `Build/audio_proof_weapon_cues.txt`, `projectile/trace.log` | 45 Waffen erzeugen 45 verschiedene `weapon_*`-Cues im Lauf `pid=35788` (53 Cue-Trigger bis zum Proof-Ergebnis); jede Zeile mit `channelOpen=1 audioDevice=1 soundEnabled=1 muted=0`. Die Zuordnung aus `SoundFor` ist 45/45 abgeglichen. |
| (d) Bodenwarnungen nur bei Bossen | `boss_warning.png` / `.jpg` + `boss_warning_trace.log`; `mortar.png` / `.jpg` + `mortar_trace.log` | Boss: Banner „BOSS · KURHAUS-KOLOSS · PHASE 1“ und orange Warnlinien (`BOSS WARN START` mit 11 Schüssen; `BOSS WARNING SHOT`). Regulärer Mörser: Flugaufnahme (`MORTAR FLIGHT SHOT` radius=74) ohne Bodenkreis. |
| (e) Schraffiertes Feld vor jedem Gegnerspawn | `spawn_telegraph.png` / `.jpg`, `spawn_trace.log`; `boss_add_telegraph.png` / `.jpg`, `boss_add_telegraph_trace.log`; `boss_add_telegraph_client.png` / `.jpg`, `boss_add_telegraph_client_trace.log`, `boss_add_telegraph_client_host_trace.log` | Summoner: ein orange schraffiertes Feld oben rechts im Bild; Trace `CROWD SPAWN TELEGRAPH serial=1 id=shardling source=summoner ... start=3.798 impact=4.438` und `SPAWN TELEGRAPH SHOT ... patches=1 stripes=5`. Boss-Add (Host): zwei orange Schraffurfelder klar neben dem Boss; Trace `BOSS WARN START serial=1 boss=kurhaus phase=3 pattern=lasergrid`, `BOSS WARN RESOLVE ...`, `CROWD SPAWN TELEGRAPH serial=1 id=runner source=bossadd bossAddAI=orbiter ... start=2.031 impact=2.671`, `CROWD TELEGRAPH SHOT role=authority ... now=2.153 ... remaining=0.518 screen=(1080.1,499.4) viewport=1920x1080 ... patches=2 stripes=10 pending=2`, danach `CROWD SPAWN RELEASED ... now=2.672` (0,519 s nach der Aufnahme). Boss-Add (Client, replizierter Pfad): im 1280x720-Clientbild dieselben zwei Schraffurfelder; Trace `CROWD TELEGRAPH SHOT role=client ... serial=1 id=runner source=bossadd now=7.429 start=7.305 impact=7.945 remaining=0.516 screen=(195.1,383.7) viewport=1280x720 crowdTelegraphs=2 ... pending=-1`; Host-Trace dazu `BOSS WARN START serial=1 ...`, `CROWD SPAWN TELEGRAPH serial=1 ... start=7.305 impact=7.945`, `CROWD SPAWN RELEASED ... now=7.946`. |
| (f) Todesburst mit Shards und Funkenkranz | `defeat_final_ordinary.png` / `.jpg`, `defeat_final_volatile.png` / `.jpg`, `defeat_final_arcane.png` / `.jpg`, `defeat_trace.log` | Pinke Diamant-Shards und radialer goldener Funkenkranz um den Todesort; Trace nennt Rolle, Profil, Alter, Bildschirmposition, Palette und gezeichnete Splash-Karten. |
| (g) Ein-Schirm-Shop | `shop.png` / `.jpg`, `shop_trace.log` | Gleichzeitig: 4 Angebote (Heilnadelwerfer 12, Supernova-Kern 140, Serverfarm 84, Herzensglut 125), 50 Material, 6 Waffenplätze, Rezeptliste (Thermoschock-Darts vollständig mit Formel, Beschreibung und „fehlt“; Glutpfeile darunter im Scrollbereich), „Waffen fusionieren“, Reroll „Neue Angebote · 7 Material“ und „Fertig“. Keine Kästen überlappen; die Rezeptliste endet vor der Waffenplatz-Zeile. Trace `SHOP HUD mode=shop cards=4 affordable=1 materials=50 costs=12,140,84,125 available=1,1,1,1 owned=0,0,0,0`. |

## Capture-Bedingungen (keine Schummel-Bilder)

- **Echter Build:** Jedes Trace-Log beginnt mit `RUN START` und dem
  Shipping-Pfad; die Screenshots werden im laufenden Spiel mit
  `FScreenshotRequest::RequestScreenshot` aufgenommen. Bilder oder Zustände
  werden nicht injiziert.
- **Projektil-Proof:** Jeder der 45 Schüsse läuft über `FireProofOnce()` auf
  dem echten Waffenslot. Der Capture-Zeitpunkt wird nur nach `bFired` gesetzt;
  vorher leert `ClearCombatFxForProof()` flüchtige Effekte. `PASS` verlangt
  `fired == expected == 45`. Alle 45 Aufnahmen enden vor dem Wellenende
  (Trace 22:57:13 PASS, Wellenbericht 22:57:20; kein Shop in den Bildern).
- **Muzzle-Proof:** 62 Aufnahmen angefordert und 62 verifiziert
  (`shots_requested=62 shots_verified=62`); jede Aufnahme wartet auf
  `ShotSettled` und protokolliert echte Weltpositionen von Mesh-Spitze,
  Emitter und Strahl.
- **Shop-Proof:** Capture nur bei echtem `State->bShopOpen`, vier Angeboten,
  sechs Waffenplätzen und aktivierten Fusionsrezepten; die `SHOP HUD`-Zeile
  protokolliert Kosten, Verfügbarkeit und Material.
- **Spawn-Proof (Wellen/Summoner):** Capture nur bei nicht-leerem `Patch`,
  aktivem Zeitfenster und mindestens einem Feld, das in den Bildschirm projiziert
  wird (90-px-Rand). Der Trace nennt die Schraffurfelder und Streifen
  (`patches=1 stripes=5` in der finalen Aufnahme) sowie die vorherige
  `CROWD SPAWN TELEGRAPH`-Zeile mit `source=summoner`.
- **Summon-/Boss-Add-Proof:** Capture nur aus sichtbaren Einträgen von
  `CrowdSpawnTelegraphs` mit Quelle `Summoner` oder `BossAdd`, im mittleren
  echten Vorwarnfenster (`elapsed >= 0,12 s`, `remaining >= 0,18 s`), mit
  Bildschirmprojektion ins Innere des Viewports (90-px-Rand) und ohne laufenden
  Screenshot. Auf dem Host wird zusätzlich der noch nicht freigegebene
  `PendingCrowdSpawns`-Eintrag (gleiche Serial, gleiche Quelle, gleiche EnemyId,
  `Now < SpawnAt`) verlangt; auf dem Client werden der replizierte Eintrag und
  das Zeitfenster verlangt. Die Aufnahme wird nicht injiziert und stammt aus
  `FScreenshotRequest`; die Trace-Zeit liegt vor `CROWD SPAWN RELEASED` und nennt
  Rolle, Restzeit und Bildschirmposition. Die Client-Aufnahme wurde mit echtem
  Listen-Server (`-ws2testhost=1`) und Client (`-ws2testjoin=127.0.0.1`) im
  selben Build erzeugt.
- **Todesburst:** Capture nur im echten Rendering-Fenster von
  `PublishEnemyDefeat` (`ProgressCapture` bis 0,56), wenn die Position auf dem
  Schirm projiziert wird; Trace enthält Alter, Bildschirmposition und Palette.
- **Boss und Mörser:** Der Boss-Capture folgt auf echte `BOSS WARN START`-Cues
  (Serial, Phase, Muster, Schüsse); der Mörser-Capture auf einen echten
  Abschuss (`MORTAR FLIGHT SHOT` mit Start-/Einschlagzeit, Radius und
  Bildschirmposition).

## Prüfstatus (final)

- Editor-Build: `Result: Succeeded`
  (`Build/editor_build_1.1.30_guardian.log`).
- Release-Build (finaler Stand mit Android-Startfix): `RELEASE_BUILD_OK
  steps=3 attempts=3`, `BUILD SUCCESSFUL`, `AutomationTool exiting with
  ExitCode=0` (`Build/release_build_1.1.30_final.log`), Ausgabe
  `Dist/Release-1.1.30/Windows/WiesbadenSurvivors2.exe`.
- Automation (Guardian-Fix): 116 Tests, 116 `Result={Success}`, 0 `Fail`
  (`Build/automation_full_1.1.30_guardian.log`); Guardian-Fokus 5/5 Success
  (`Build/automation_boss_guardian.log`). Der Android-Startfix ändert nur die
  Plattformabfrage in `TickFocusPause`; er ist auf dem Poco-Gerät geprüft.
- Windows-Paket: `--verify` bestanden (`Build/package_verify_1.1.30_final.log`),
  33 Dateien im Staging-Manifest, 24 im Hauptarchiv, 3 Debug, 6 Engine-Extras;
  `WiesbadenSurvivors2-1.1.30.sha256` stimmt mit den drei Archiven überein.
- Android-Build (finaler Stand mit Android-Startfix): `Android package
  verified`, `BUILD SUCCESSFUL`, `ANDROID_FIX_EXIT:0`
  (`Build/android_1.1.30_fix.log`), APK 299.822.135 Bytes, SHA-256
  `0C0662868FFA178B8B33A8F59F2867537E46C07E2770965D168EA8D898360B62`,
  Versionscode 47, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.
- Android-Gerätetest (Poco `f030379a`, Modell `24117RK2CG`, Android 17/API 37,
  arm64-v8a): `ANDROID_ARM64_ACCEPTANCE_OK` (`Build/android_device_1.1.30.json`);
  APK als Update installiert (`versionName=1.1.30`, `versionCode=47`,
  `minSdk 26`, `targetSdk 36`). Das Titelmenü ist sichtbar
  (`Build/android_1.1.30_device/title_fixed.png`), Touch startet einen
  Solo-Lauf bis Welle 1 und weiter bis zum Händler nach Welle 1
  (`Build/android_1.1.30_device/gameplay_fixed.png`); die App blieb im
  Vordergrund und `logcat_fixed_run.txt` enthält keinen Fatal Error und keinen
  Exit von `ensurvivors.ws2`. Die ursprünglichen Gerätedaten (`Saved`,
  `UECommandLine.txt`) wurden wiederhergestellt; 1.1.30 startet danach mit dem
  alten Profil (`title_fixed_restored_saved.png`, PID 16152).

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, aber kein Nachweis
  echten Spielspaßes. Die Werte brauchen eine Spielrunde mit echten Spielern.
- Android ist nur auf einem Gerät geprüft (Poco, Android 17, arm64-v8a):
  Installation als Update, Titelmenü, Solo-Start mit Touch, Welle 1 bis zum
  Händler. Kein vollständiger Run, kein Android-LAN/Online über zwei Geräte
  und keine Leistungsmessung auf dem Telefon. Adreno-Vulkan meldet vorhandene
  Shader-/Pipeline-Warnungen, die das Spiel nicht mehr beenden. Die Fokus-Pause
  unterbricht Solo-Läufe auf Android nicht (`FApp::HasFocus()` liefert dort
  `true`).
- Die neuen Meshy-Titelgrafiken sind im Editor geprüft, aber noch nicht in
  einem neuen Windows-Paket oder auf Android.
- Kein Test über zwei echte Netze in diesem Lauf.
- Die Kopie der Release-Notizen unter `Docs/Release/v1.1.30/NOTIZEN.md` und
  dieses Dokument werden gemeinsam gepflegt.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.30.zip` | 456402994 | `DD4D50391D820799491679C5C9C554D7D42F71B517CD43C4A0078CB2EC92B061` |
| `WiesbadenSurvivors2-1.1.30-debug-symbols.zip` | 74645613 | `DC919714858B82EDD483AB56731306C1AC23284543A5D35EA7AC63DB92F1CA88` |
| `WiesbadenSurvivors2-1.1.30-engine-extras.zip` | 21828121 | `D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B` |
| `WiesbadenSurvivors2-1.1.30.sha256` | 319 | `97FE7FB0DAACA4ED5555B3669CEBE7E80FE385793850629CB8D46BF36ACF7081` |
| `WiesbadenSurvivors2-1.1.30-Android-arm64.apk` | 299.822.135 | `0C0662868FFA178B8B33A8F59F2867537E46C07E2770965D168EA8D898360B62` |
