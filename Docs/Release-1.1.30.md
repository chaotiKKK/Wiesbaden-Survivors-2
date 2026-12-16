# Sichtbelege, Balance und Stabilität – 1.1.30 (Windows)

Stand 16. Dezember 2026 (Guardian-Fix). 1.1.30 schließt die Mission ab:
Waffen schwächer, Gegner zäher, weniger Fernkampf und mehr Horden zum Kiten.
Jede sichtbare Änderung ist mit echten, aus dem gepackten Shipping-Build
aufgenommenen Bildern belegt; jeder dabei gefundene Defekt ist behoben. Das
Windows-Paket wurde mit dem Guardian-Fix neu gebaut.

## Guardian-Fix und Tanzmodus

- **Guardian-Aura schützt jetzt auch den Boss.** Die Schadensdämpfung der
  Guardian-Aura gilt nicht mehr nur für normale Gegner; der Boss ist nicht
  länger von `DamageEnemy` ausgenommen. Automatisiert geprüft in
  `WS2.Combat.Boss.GuardianAura`.
- **Optionaler Tanzmodus.** In den Einstellungen schaltbar (Standard: aus).
  Titel und Arena zeigen tanzende Figuren zur eigenen Spur `WS2_DanceMode`;
  die Arena-Tänzer stehen hinter der Absperrung und haben keine Kollision.

## Balance

- **Gegner halten mehr aus.** Die Trefferpunkte steigen auf etwa das 1,6-Fache:
  Läufer 11 → 18, Brut 5 → 8, Schlurfer 20 → 32, Drohne 13 → 21, Schütze
  17 → 27, Spucker 22 → 35, Mörser 34 → 54, Wächter 52 → 83, Sirene 40 → 64.
- **Gegner teilen härter aus.** Der Schaden steigt um 15 %: Läufer 6 → 7,
  Brut 3 → 4, Schlurfer 8 → 9, Drohne 6 → 7, Sirene 6 → 7.
- **Weniger Fernkampf, mehr Horde.** Die Gewichte der Fernkämpfer sinken
  deutlich (Schütze 7 → 3, Spucker 5 → 2, Mörser 4 → 2, Wächter 3 → 1,
  Sirene 4 → 2, Drohne 22 → 12 mit Pack 2 → 1). Läufer (42 → 58, Pack 1 → 2),
  Bruten (36 → 52, Pack 2 → 3) und Schlurfer (32 → 46, Pack 1 → 2) kommen
  häufiger und in größeren Gruppen, damit Kiten und Hordenkontrolle im
  Vordergrund stehen.

## Behobene Defekte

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
- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3`
  (`Build/release_build_1.1.30_guardian.log`), Ausgabe
  `Dist/Release-1.1.30/Windows/WiesbadenSurvivors2.exe`.
- Automation: 116 Tests, 116 `Result={Success}`, 0 `Fail`
  (`Build/automation_full_1.1.30_guardian.log`); Guardian-Fokus 5/5 Success
  (`Build/automation_boss_guardian.log`). `WS2.Combat.Boss.PartyDamage`
  prüft Quelle, Add-KI, das Schraffurfenster vor dem Spawn und danach den
  erhaltenen Party-Multiplikator.
- Windows-Paket: `--verify` bestanden (`Build/package_verify_1.1.30_guardian.log`),
  33 Dateien im Staging-Manifest, 24 im Hauptarchiv, 3 Debug, 6 Engine-Extras.
  Das Archiv `WiesbadenSurvivors2-1.1.30.zip` wurde entpackt; alle 24
  Payload-Dateien (EXE, Shipping-EXE, Pak/UCAS/UTOC, Configs, Plugins, LAN-Helfer)
  sind byteidentisch mit dem Staging `Dist/Release-1.1.30`; die enthaltene
  `SHA256SUMS.txt` listet 24 Einträge und jede Prüfsumme stimmt.

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, aber kein Nachweis
  echten Spielspaßes. Die Werte brauchen eine Spielrunde mit echten Spielern.
- Android wurde in diesem Lauf nicht neu gebaut; die letzte Android-APK bleibt
  1.1.28 (StoreVersion 45). `Config/Android/AndroidEngine.ini` steht bereits
  auf 1.1.30 / StoreVersion 47.
- Meshy.ai: kein neues Modell ohne `MESHY_API_KEY`; nur vorhandene Assets.
- Tanzmodus: Einige Titel-Tänzer nutzen vorhandene Uploads ohne vollständige
  Textur und wirken dadurch blasser.
- Kein Test über zwei echte Netze in diesem Lauf.
- Die Kopie der Release-Notizen unter `Docs/Release/v1.1.30/NOTIZEN.md` und
  dieses Dokument werden gemeinsam gepflegt.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.30.zip` | 452718980 | `7C0F2E0332FD5473392C19C9FEA62A4C86EF834BDA1C400A705BA4C8F1949E55` |
| `WiesbadenSurvivors2-1.1.30-debug-symbols.zip` | 75346055 | `80B4E45F28343E46B661E6E5883FF3DD7862DDC1D69D6609732C2DAFFFBB4D4E` |
| `WiesbadenSurvivors2-1.1.30-engine-extras.zip` | 21828121 | `D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B` |
| `WiesbadenSurvivors2-1.1.30.sha256` | 319 | `D1FA2529AE4A6420182E9124DBC1046092A8AE85671238CDD48A508BE2C4B2E3` |
