# Sichtbelege, Balance und Stabilität – 1.1.30 (Windows)

Stand 15. Dezember 2026 (finaler Fixstand). 1.1.30 schließt die Mission ab:
Waffen schwächer, Gegner zäher, weniger Fernkampf und mehr Horden zum Kiten.
Jede sichtbare Änderung ist mit echten, aus dem gepackten Shipping-Build
aufgenommenen Bildern belegt; jeder dabei gefundene Defekt ist behoben.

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
- **Summoner- und Boss-Add-Spawns sind telegraphiert.** Neue Gegner aus
  Beschwörungen laufen über `QueueTelegraphedSpawn` (0,64 s Vorwarnung) und
  werden als `CrowdSpawnTelegraphs` im GameState repliziert und zusammen mit
  den regulären `SpawnTelegraphs` als orange Schraffur gerendert. Der
  Automationstest `WS2.Combat.Boss.PartyDamage` prüft jetzt ausdrücklich, dass
  die Adds erst nach dem Schraffurfenster erscheinen und dabei den gespeicherten
  Party-Schadenmultiplikator behalten.
- **Giftblick zeigt wieder Waffe, Mesh und Cue.** Die Waffe „Giftblick“ wird
  als Tesla-Mesh dargestellt und spielt den Beam-Cue.
- **Sound-Cadence pro Waffe.** `LastWeaponByOwner` merkt sich jetzt Besitzer
  und Cue; ein Waffenwechsel unterdrückt den neuen Cue nicht mehr.
- **Shop passt auf einen Schirm.** Die Höhenbegrenzung sitzt außerhalb der
  Skalierung, lange Angebotstexte werden zweizeilig gekürzt, Rezepte sind bei
  Fusion standardmäßig offen, und Reroll sowie „Fertig“ bleiben sichtbar.
- **Spawn-Schraffur wird nur auf dem Schirm aufgenommen.** Der Capture wartet
  auf ein nicht-leeres Schraffurfeld innerhalb des Sichtbereichs (Projektion
  mit 90-px-Rand) und prüft das echte Zeitfenster.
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
| (c) Eigener Sound-Cue pro Waffe | `Build/audio_proof_1.1.30.log`, `Build/audio_proof_weapon_cues.txt`, `projectile/trace.log` | 45 Waffen erzeugen 45 verschiedene `weapon_*`-Cues im Lauf `pid=8756`; jede Zeile mit `channelOpen=1 audioDevice=1 soundEnabled=1 muted=0`. Die Zuordnung aus `SoundFor` ist 45/45 abgeglichen. |
| (d) Bodenwarnungen nur bei Bossen | `boss_warning.png` / `.jpg` + `boss_warning_trace.log`; `mortar.png` / `.jpg` + `mortar_trace.log` | Boss: Banner „BOSS · KURHAUS-KOLOSS · PHASE 1“ und orange Warnlinien (`BOSS WARN START` mit 11 Schüssen; `BOSS WARNING SHOT`). Regulärer Mörser: Flugaufnahme (`MORTAR FLIGHT SHOT` radius=74) ohne Bodenkreis. |
| (e) Schraffiertes Feld vor jedem Gegnerspawn | `spawn_telegraph.png` / `.jpg`, `spawn_trace.log` | Orange schraffierte Felder im Bild (oben links, oben rechts, links); Trace `SPAWN TELEGRAPH SHOT ... patches=4 stripes=20` aus echten `SpawnTelegraphs`. Summon- und Boss-Add-Spawns nutzen denselben Schraffurpfad. |
| (f) Todesburst mit Shards und Funkenkranz | `defeat_final_ordinary.png` / `.jpg`, `defeat_final_volatile.png` / `.jpg`, `defeat_final_arcane.png` / `.jpg`, `defeat_trace.log` | Pinke Diamant-Shards und radialer goldener Funkenkranz um den Todesort; Trace nennt Rolle, Profil, Alter, Bildschirmposition, Palette und gezeichnete Splash-Karten. |
| (g) Ein-Schirm-Shop | `shop.png` / `.jpg`, `shop_trace.log` | Gleichzeitig: 4 Angebote, 61 Material, 6 Waffenplätze, Rezeptliste (Thermoschock-Darts vollständig mit Formel, Beschreibung und „fehlt“; Glutpfeile darunter im Scrollbereich), „Waffen fusionieren“, Reroll „Neue Angebote“ und „Fertig“. Keine Kästen überlappen; die Rezeptliste endet vor der Waffenplatz-Zeile. Trace `SHOP HUD mode=shop cards=4 ...`. |

## Capture-Bedingungen (keine Schummel-Bilder)

- **Echter Build:** Jedes Trace-Log beginnt mit `RUN START` und dem
  Shipping-Pfad; die Screenshots werden im laufenden Spiel mit
  `FScreenshotRequest::RequestScreenshot` aufgenommen. Bilder oder Zustände
  werden nicht injiziert.
- **Projektil-Proof:** Jeder der 45 Schüsse läuft über `FireProofOnce()` auf
  dem echten Waffenslot. Der Capture-Zeitpunkt wird nur nach `bFired` gesetzt;
  vorher leert `ClearCombatFxForProof()` flüchtige Effekte. `PASS` verlangt
  `fired == expected == 45`. Alle 45 Aufnahmen enden vor dem Wellenende
  (Trace 22:06:48 PASS, Wellenende 22:06:54; kein Shop in den Bildern).
- **Muzzle-Proof:** 62 Aufnahmen angefordert und 62 verifiziert
  (`shots_requested=62 shots_verified=62`); jede Aufnahme wartet auf
  `ShotSettled` und protokolliert echte Weltpositionen von Mesh-Spitze,
  Emitter und Strahl.
- **Shop-Proof:** Capture nur bei echtem `State->bShopOpen`, vier Angeboten,
  sechs Waffenplätzen und aktivierten Fusionsrezepten; die `SHOP HUD`-Zeile
  protokolliert Kosten, Verfügbarkeit und Material.
- **Spawn-Proof:** Capture nur bei nicht-leerem `Patch`, aktivem Zeitfenster
  und mindestens einem Feld, das in den Bildschirm projiziert wird (90-px-Rand).
  Der Trace bestätigt 4 Patches und 20 Streifen.
- **Todesburst:** Capture nur im echten Rendering-Fenster von
  `PublishEnemyDefeat` (`ProgressCapture` bis 0,56), wenn die Position auf dem
  Schirm projiziert wird; Trace enthält Alter, Bildschirmposition und Palette.
- **Boss und Mörser:** Der Boss-Capture folgt auf echte `BOSS WARN START`-Cues
  (Serial, Phase, Muster, Schüsse); der Mörser-Capture auf einen echten
  Abschuss (`MORTAR FLIGHT SHOT` mit Start-/Einschlagzeit, Radius und
  Bildschirmposition).

## Prüfstatus (final)

- Editor-Build: `Result: Succeeded` (`Build/editor_build_1.1.30_final.log`).
- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3`
  (`Build/release_build_1.1.30_final.log`), Ausgabe
  `Dist/Release-1.1.30/Windows/WiesbadenSurvivors2.exe`.
- Automation: 113 Tests, 113 `Result={Success}`, 0 `Fail`
  (`Build/automation_full_1.1.30_final.log`). Der erste Lauf deckte auf, dass
  `WS2.Combat.Boss.PartyDamage` noch sofortige Boss-Adds erwartete; der Test
  prüft jetzt das Schraffurfenster vor dem Spawn und danach den erhaltenen
  Party-Multiplikator.
- Windows-Paket: `--verify` bestanden (`Build/package_verify_1.1.30_final.log`),
  33 Dateien im Staging-Manifest, 24 im Hauptarchiv, 3 Debug, 6 Engine-Extras.
  Das Archiv `WiesbadenSurvivors2-1.1.30.zip` wurde entpackt; alle 24
  Payload-Dateien (EXE, Shipping-EXE, Pak/UCAS/UTOC, Configs, Plugins) sind
  byteidentisch mit `Dist/Release-1.1.30/Windows` (bis auf die vom Packager
  neu geschriebene `SHA256SUMS.txt`).

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, aber kein Nachweis
  echten Spielspaßes. Die Werte brauchen eine Spielrunde mit echten Spielern.
- Android wurde in diesem Lauf nicht neu gebaut; die letzte Android-APK bleibt
  1.1.28 (StoreVersion 45). `Config/Android/AndroidEngine.ini` steht bereits
  auf 1.1.30 / StoreVersion 47.
- Meshy.ai: kein neues Modell ohne `MESHY_API_KEY`; nur vorhandene Assets.
- Kein Test über zwei echte Netze in diesem Lauf.
- Die Kopie der Release-Notizen unter `Docs/Release/v1.1.30/NOTIZEN.md` und
  dieses Dokument werden gemeinsam gepflegt.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.30.zip` | 449654758 | `E4C0ADD845699FBBB7409529AE56435C2293185F530E0D2E6B3B62B230BEA32C` |
| `WiesbadenSurvivors2-1.1.30-debug-symbols.zip` | 74993781 | `D34B5495DD988D400F370AAEF2EAD0664DD2127195BDD55F0AE88CFAA42732F2` |
| `WiesbadenSurvivors2-1.1.30-engine-extras.zip` | 21828121 | `D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B` |
| `WiesbadenSurvivors2-1.1.30.sha256` | 319 | `43C3F48DA545702323C88461D795B9436FD1CD54AD7031EC0AC1186B1B97FECD` |
