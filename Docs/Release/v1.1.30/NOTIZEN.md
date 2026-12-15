# Sichtbelege, Balance und Stabilität – 1.1.30 (Windows)

Stand 15. Dezember 2026 (finaler Fixstand). 1.1.30 schließt die Mission ab:
Waffen schwächer, Gegner zäher, weniger Fernkampf und mehr Horden zum Kiten.
Alle sichtbaren Punkte sind mit echten Bildern aus dem gepackten
Shipping-Build belegt; gefundene Defekte sind behoben und neu aufgenommen.

## Was neu ist

- **Gegner halten mehr aus.** Trefferpunkte etwa ×1,6: Läufer 11 → 18, Brut
  5 → 8, Schlurfer 20 → 32, Drohne 13 → 21, Schütze 17 → 27, Spucker 22 → 35,
  Mörser 34 → 54, Wächter 52 → 83, Sirene 40 → 64.
- **Gegner teilen härter aus.** Schaden +15 %: Läufer 6 → 7, Brut 3 → 4,
  Schlurfer 8 → 9, Drohne 6 → 7, Sirene 6 → 7.
- **Weniger Fernkampf, mehr Horde.** Fernkämpfer-Gewichte sinken (Schütze
  7 → 3, Spucker 5 → 2, Mörser 4 → 2, Wächter 3 → 1, Sirene 4 → 2, Drohne
  22 → 12 mit Pack 2 → 1). Läufer (42 → 58, Pack 1 → 2), Bruten (36 → 52,
  Pack 2 → 3) und Schlurfer (32 → 46, Pack 1 → 2) kommen häufiger und in
  größeren Gruppen.
- **Waffenmodelle farbig und kleiner.** `M_WS2WeaponTint` mit Sättigung
  mindestens 0,94 und Helligkeit 0,45–0,72; alle 45 Waffenmodelle sind
  farbig und deutlich kleiner als in 1.1.28.
- **Waffen-FX und Projektile pro Waffe.** `WeaponFxColor` (Sättigung
  mindestens 0,96, Helligkeit 0,45–0,60) statt Weiß-Mix; Mündungsstärke
  2,45 → 1,35, Weißanteil 0,68 → 0,07. Projektile tragen die Waffenfarbe,
  eine eigene Layer-Kennung und eine Paletten-Silhouette; `WeaponId` wird an
  Clients repliziert. Der Laserzirkel zeigt sechs kräftige Ringbögen.
- **Kettenblitze sichtbar im Beweis.** Der Projektil-Proof stellt ein Ziel in
  120 Einheiten vor den Spieler und leert vor jedem Schuss die flüchtigen
  Effekte, sodass Tesla, Blitzableiter und Leg-Neroberg ihre Ketten zeigen.
- **Summons und Boss-Adds mit sichtbarer Schraffur.** Beschworene Gegner
  erscheinen erst nach 0,64 s sichtbarer Schraffur (`QueueTelegraphedSpawn`,
  replizierte `CrowdSpawnTelegraphs`). Jeder Telegraph trägt jetzt `EnemyId`
  und `Source` (`WaveBeat`, `Summoner`, `BossAdd`); Boss-Adds spawnen auf einem
  Ring außerhalb der Boss-Silhouette (92 Einheiten Abstand, auf der Spielerseite),
  damit ihre Schraffurfelder nicht unter dem Boss-Mesh verschwinden. Der
  Automationstest prüft Quelle, Add-KI, Vorwarnfenster und den erhaltenen
  Party-Schadenmultiplikator.
- **Giftblick zeigt wieder Waffe, Mesh und Cue.** Tesla-Mesh und Beam-Cue.
- **Sound-Cadence pro Waffe.** Der Schlüssel kombiniert Besitzer und Cue,
  damit ein Waffenwechsel den neuen Cue nicht unterdrückt.
- **Shop passt auf einen Schirm.** Höhenbegrenzung außerhalb der Skalierung,
  zweizeilige Angebotstexte, Rezepte bei Fusion offen, Reroll und „Fertig“
  sichtbar.
- **Saubere Capture-Bedingungen.** Schraffur-Capture nur für ein Feld im
  Sichtbereich, Summon-/Boss-Add-Capture (`-ws2crowdtelegraphshot=`) im mittleren
  0,64-s-Fenster mit Host-Pending-Prüfung bzw. repliziertem Client-Feld,
  Projektil-Capture auch für einzelne Bauteile, Fusion per Kommandozeile.

## Gerenderte Belege

Alle finalen Bilder liegen unter `Build/evidence_1.1.30/final/` und stammen
aus dem gepackten Shipping-Build (`Dist/Release-1.1.30/Windows`).

| Punkt | Beleg | Ergebnis im Bild |
| --- | --- | --- |
| (a) Waffenmodelle farbig und kleiner | `muzzle/shots/weapon-*.png`, `muzzle/sheet_01..06.jpg`, `muzzle/compare_1.1.28_vs_1.1.30.jpg` | 62/62 Aufnahmen; alle 45 Modelle farbig, Vergleich mit 1.1.28 zeigt kleinere Waffen |
| (b) FX/Projektile sichtbar und unterscheidbar | `projectile/proj_<id>.png`, `proj_zoom_01..05.jpg`, `proj_full_01..05.jpg`, `detail_1.jpg` | 45/45 Schüsse PASS; eigene Farben und Formen je Waffe, Ketten bei Tesla/Blitzableiter/Leg-Neroberg, Ringbögen bei Laserzirkel/Vortex, Strahlen bei Giftblick/Löschwasser/Railgun |
| (c) eigener Sound-Cue pro Waffe | `Build/audio_proof_1.1.30.log`, `Build/audio_proof_weapon_cues.txt`, `projectile/trace.log` | 45 verschiedene `weapon_*`-Cues (53 Cue-Trigger, Lauf `pid=35788`), alle `channelOpen=1 audioDevice=1 soundEnabled=1 muted=0`, Zuordnung 45/45 |
| (d) Bodenwarnungen nur bei Bossen | `boss_warning.png` / `.jpg`, `mortar.png` / `.jpg` | Boss mit Banner und orangen Warnlinien; Mörser-Flug ohne Bodenkreis |
| (e) Schraffur vor jedem Gegnerspawn | `spawn_telegraph.png` / `.jpg`, `spawn_trace.log`; `boss_add_telegraph.png` / `.jpg`, `boss_add_telegraph_trace.log`; `boss_add_telegraph_client.png` / `.jpg`, `boss_add_telegraph_client_trace.log`, `boss_add_telegraph_client_host_trace.log` | Summoner: ein sichtbares oranges Schraffurfeld, Trace `source=summoner`, `patches=1 stripes=5`. Boss-Add Host: zwei Felder neben dem Boss, `source=bossadd`, `remaining=0.518`, 0,519 s vor `CROWD SPAWN RELEASED`. Boss-Add Client (repliziert): zwei Felder, `role=client`, `remaining=0.516`, Fenster in Host- und Client-Trace belegt. |
| (f) Todesburst mit Shards und Funkenkranz | `defeat_final_ordinary.png` / `.jpg`, `defeat_final_volatile.png` / `.jpg`, `defeat_final_arcane.png` / `.jpg` | Pinke Diamant-Shards und radialer goldener Funkenkranz |
| (g) Ein-Schirm-Shop | `shop.png` / `.jpg`, `shop_trace.log` | 4 Angebote (12/140/84/125 Material), 50 Material, 6 Waffenplätze, Rezeptliste (Thermoschock-Darts vollständig, Glutpfeile im Scrollbereich), „Waffen fusionieren“, Reroll (7 Material) und „Fertig“ gleichzeitig und ohne überlappende Kästen |

## Capture-Bedingungen

- **Echter Build:** Alle Bilder sind `FScreenshotRequest`-Aufnahmen aus dem
  laufenden Shipping-Build; Trace-Logs nennen Shipping-Pfad und `RUN START`.
- **Projektil-Proof:** 45 echte Waffen-Schüsse über `FireProofOnce()`, Capture
  nur nach `bFired`; `ClearCombatFxForProof()` isoliert jeden Schuss;
  `PASS` verlangt `fired == expected == 45`; alle Schüsse vor Wellenende.
- **Muzzle-Proof:** `shots_requested=62 shots_verified=62`, jede Aufnahme nach
  `ShotSettled`, mit echten Weltpositionen von Mesh-Spitze/Strahler.
- **Shop:** nur bei `bShopOpen`, 4 Angeboten und 6 Waffenplätzen; `SHOP HUD`
  protokolliert Kosten, Verfügbarkeit und Material.
- **Spawn:** nur bei nicht-leerem `Patch`, aktivem Zeitfenster und Projektion
  ins Bild (90-px-Rand); finale Trace `patches=1 stripes=5` mit vorheriger
  `CROWD SPAWN TELEGRAPH serial=1 id=shardling source=summoner`-Zeile.
- **Summon/Boss-Add:** nur aus sichtbaren `CrowdSpawnTelegraphs` mit Quelle
  `Summoner` oder `BossAdd`, im mittleren 0,64-s-Fenster (≥0,12 s nach Start,
  ≥0,18 s vor Impact), mit 90-px-Randprojektion. Host zusätzlich mit passendem
  `PendingCrowdSpawns`-Eintrag vor `SpawnAt`; Client mit repliziertem Eintrag.
  Die Client-Aufnahme stammt aus einem echten Listen-Server/Client-Lauf
  (`-ws2testhost=1`, `-ws2testjoin=127.0.0.1`) desselben Builds.
- **Todesburst:** nur im echten `PublishEnemyDefeat`-Fenster und bei
  Bildschirmposition; Trace nennt Profil, Alter, Position und Palette.
- **Boss/Mörser:** Boss-Capture nach echten `BOSS WARN START`-Cues, Mörser
  nach echtem `MORTAR FLIGHT SHOT`.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/edit_build_fix11a.log` für den
  Header-Neubau, `Build/edit_build_fix11c.log` für die letzte CPP-Stufe).
- Release-Build: `RELEASE_BUILD_OK steps=3`
  (`Build/release_build_1.1.30_fix11c.log`).
- Automation: 113 Tests, 113 `Result={Success}`, 0 `Fail`
  (`Build/automation_full_1.1.30_final.log`).
- Windows-Paket: `--verify` bestanden, 33 Dateien im Staging-Manifest, 24 im
  Hauptarchiv, 3 Debug, 6 Engine-Extras; ZIP entpackt und alle 24
  Payload-Dateien byteidentisch mit dem Staging
  (`Build/package_verify_1.1.30_final.log`).

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, kein Nachweis echten
  Spielspaßes.
- Android wurde in diesem Lauf nicht neu gebaut; die letzte Android-APK bleibt
  1.1.28. Die Android-Konfiguration steht bereits auf 1.1.30 / StoreVersion 47.
- Meshy.ai: kein neues Modell ohne `MESHY_API_KEY`; nur vorhandene Assets.
- Kein Test über zwei echte Netze in diesem Lauf.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.30.zip` | 449658414 | `0CC1575D7C6DC89EF80B233E93EDEDCA160643508D70CAE91043BA6022F90B30` |
| `WiesbadenSurvivors2-1.1.30-debug-symbols.zip` | 74988131 | `EAFE7658C6EC3BEDD4353EB1D70EB2287AF1B3ABFAE3F6A5FD807FDC2AE33B1E` |
| `WiesbadenSurvivors2-1.1.30-engine-extras.zip` | 21828121 | `D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B` |
| `WiesbadenSurvivors2-1.1.30.sha256` | 319 | `29BB076342EFEF7915202DDD1EB3DF93FBA38390E008A710088DE1B6E9B16025` |
