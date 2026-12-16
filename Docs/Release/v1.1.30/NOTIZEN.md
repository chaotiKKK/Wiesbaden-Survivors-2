# Sichtbelege, Balance und Stabilität – 1.1.30 (Windows und Android)

Stand 16. Dezember 2026 (Guardian-Fix und Android-Startfix). 1.1.30 schließt
die Mission ab: Waffen schwächer, Gegner zäher, weniger Fernkampf und mehr
Horden zum Kiten. Alle sichtbaren Punkte sind mit echten Bildern aus dem
gepackten Shipping-Build belegt; gefundene Defekte sind behoben und neu
aufgenommen. Windows-Paket und Android-APK wurden aus dem finalen Stand gebaut
und auf einem Poco mit Android 17 geprüft.

> **Review-Nachtrag 16. Dezember 2026:** Der optionale Tanzmodus wurde aus dem
> Quellstand entfernt, weil Titelbild und Arena-Darstellung nicht release-fähig
> waren und Belege sowie Tests fehlten. Die alten Titel-Platzhalter wurden
> durch Meshy-Grafiken ersetzt (Logo, Button, Panel, Wolke, Sonne); die
> Beschriftungen nutzen Atkinson Hyperlegible Bold. **TTK-Nachtrag (nur
> Quellstand):** Der Balance-Check zieht die Grenzen auf 30 s (Welle 20 mit
> Pistole T3) und 40 s (wellengerechte Pistole) enger; Elite-Wache,
> Kolosswache und Panzer haben im Quellstand 145, 140 bzw. 120 Basis-HP (statt
> 205/208/126). Die
> bereits veröffentlichten 1.1.30-Pakete bleiben unverändert und enthalten noch
> den Tanzmodus, die alten Titel-Grafiken und die früheren HP-Werte. Ein neuer
> Build/Release ist nötig, damit der bereinigte Stand ausgeliefert wird.
> Editor-Build erfolgreich (`Build/editor_build_1.1.30_review.log`),
> Titel-Sichtbeleg `Build/TitleReview2_small.jpg`,
> `WS2.Combat.Boss.GuardianAura` erneut `Result={Success}`
> (`Build/automation_guardian_review.log`). Nach dem TTK-Nachtrag erneut
> geprüft: Editor-Build `RELEASE_BUILD_OK` (`Build/editor_build_1.1.30_ttk.log`),
> Guardian-Test `Result={Success}` (`Build/automation_guardian_ttk.log`),
> Balance-Check Exit 0, Doku-Check `DOC_ARTIFACTS_OK`
> (`Build/docs_check_ttk.log`), `git diff --check` Exit 0.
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

## Was neu ist

- **Guardian-Aura schützt jetzt auch den Boss.** Die Schadensdämpfung der
  Guardian-Aura (×0,78 im Radius 360) gilt jetzt auch für Bosse; vorher war
  der Boss von der Aura-Prüfung in `WS2Crowd.cpp` ausgenommen, nicht von
  `DamageEnemy`. Der Guardian selbst bleibt ausgenommen. Automatisiert geprüft
  in `WS2.Combat.Boss.GuardianAura` (Adds, Boss, Radius, Tod).
- **Waffen schwächer.** Der letzte Balancing-Schritt senkt alle 45 Waffen in
  allen vier Stufen (180/180 Stufen) auf `×0,78` Schaden; gegenüber 1.1.28
  liegt der Schaden im Schnitt bei rund 58 % (Spannweite etwa 33 % bis 101 %).
  Der Vorschlaghammer bleibt in den Stufen 0 und 1 praktisch unverändert
  (101 %), sinkt in Stufe 2 und 3 aber auf rund 65 %. Feuerraten, Krit-Werte
  und Projektilzahlen sind unverändert.
- **Gegner halten mehr aus (veröffentlichtes 1.1.30-Paket).** Die Trefferpunkte
  steigen gegenüber 1.1.28 bei den 27 Typen außer der Brut auf etwa das 2,12-
  bis 2,25-Fache (im Schnitt ×2,16); im letzten Schritt wurden ihre Basis-HP
  mit ×1,35 multipliziert (auf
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
  1–20: 141 → 25 von 6.145 → 6.668 Gegnern); vollständige Tabelle in
  [Combat-Balancing-2026-12-16.md](../../Combat-Balancing-2026-12-16.md).
- **Titelmenü und helle Arena-Böden.** Der Titel hat Fokus-Highlight,
  Laden-Button und Meshy-Grafiken (Logo, Button, Panel, Wolke, Sonne); die
  Beschriftungen nutzen Atkinson Hyperlegible Bold. Die Boden-Texturen der
  sieben Schauplätze sind aufgehellt.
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
- **Android startet wieder.** Die Fokus-Pause rief auf jedem Tick
  `FPlatformApplicationMisc::IsThisApplicationForeground()` auf. Diese Funktion
  ist auf Android nicht implementiert und löste einen Fatal Error aus; die App
  beendete sich dadurch nach etwa zwei Sekunden. `TickFocusPause` nutzt jetzt
  `FApp::HasFocus()` (auf Desktop dieselbe Abfrage, auf Android sicherer
  Standard). Auf dem Poco lief 1.1.30 danach im Titel und im Solo-Lauf bis zum
  Händler nach Welle 1 ohne Fatal Error.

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

- Editor-Build: `Result: Succeeded`
  (`Build/editor_build_1.1.30_guardian.log`).
- Release-Build (finaler Stand mit Android-Startfix): `RELEASE_BUILD_OK
  steps=3 attempts=3`, `BUILD SUCCESSFUL`
  (`Build/release_build_1.1.30_final.log`).
- Automation (Guardian-Fix): 116 Tests, 116 `Result={Success}`, 0 `Fail`
  (`Build/automation_full_1.1.30_guardian.log`); Guardian-Fokus 5/5 Success
  (`Build/automation_boss_guardian.log`). Der Android-Startfix ändert nur die
  Plattformabfrage in `TickFocusPause`; er ist auf dem Poco-Gerät geprüft.
- Windows-Paket: `--verify` bestanden (`Build/package_verify_1.1.30_final.log`),
  33 Dateien im Staging-Manifest, 24 im Hauptarchiv, 3 Debug, 6 Engine-Extras.
- Android-Build: `Android package verified`, `BUILD SUCCESSFUL`
  (`Build/android_1.1.30_fix.log`), APK 299.822.135 Bytes, SHA-256
  `0C0662868FFA178B8B33A8F59F2867537E46C07E2770965D168EA8D898360B62`,
  Versionscode 47, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.
- Android-Gerätetest auf dem Poco (`f030379a`, Modell `24117RK2CG`, Android
  17/API 37, arm64-v8a): `ANDROID_ARM64_ACCEPTANCE_OK`
  (`Build/android_device_1.1.30.json`), Installation als Update
  (`versionName=1.1.30`, `versionCode=47`, `minSdk 26`, `targetSdk 36`),
  Titelmenü und Solo-Lauf mit Touch bis Welle 1 und zum Händler, kein Fatal
  Error und kein Exit von `ensurvivors.ws2` (`Build/android_1.1.30_device/`).
  Die ursprünglichen Gerätedaten wurden wiederhergestellt; 1.1.30 startet
  danach mit dem alten Profil.

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, kein Nachweis echten
  Spielspaßes.
- Android ist nur auf einem Gerät geprüft (Poco, Android 17, arm64-v8a):
  Installation als Update, Titelmenü, Solo-Start mit Touch, Welle 1 bis zum
  Händler. Kein vollständiger Run, kein Android-LAN/Online über zwei Geräte
  und keine Leistungsmessung auf dem Telefon. Adreno-Vulkan meldet vorhandene
  Shader-/Pipeline-Warnungen, die das Spiel nicht mehr beenden. Die Fokus-Pause
  unterbricht Solo-Läufe auf Android nicht.
- Die neuen Meshy-Titelgrafiken sind im Editor geprüft, aber noch nicht in
  einem neuen Windows-Paket oder auf Android.
- Kein Test über zwei echte Netze in diesem Lauf.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.30.zip` | 456402994 | `DD4D50391D820799491679C5C9C554D7D42F71B517CD43C4A0078CB2EC92B061` |
| `WiesbadenSurvivors2-1.1.30-debug-symbols.zip` | 74645613 | `DC919714858B82EDD483AB56731306C1AC23284543A5D35EA7AC63DB92F1CA88` |
| `WiesbadenSurvivors2-1.1.30-engine-extras.zip` | 21828121 | `D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B` |
| `WiesbadenSurvivors2-1.1.30.sha256` | 319 | `97FE7FB0DAACA4ED5555B3669CEBE7E80FE385793850629CB8D46BF36ACF7081` |
| `WiesbadenSurvivors2-1.1.30-Android-arm64.apk` | 299.822.135 | `0C0662868FFA178B8B33A8F59F2867537E46C07E2770965D168EA8D898360B62` |
