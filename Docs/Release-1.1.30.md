# Sichtbelege, Balance und Stabilität – 1.1.30 (Windows)

Stand 15. Dezember 2026. 1.1.30 schließt die 1.1.29-Mission ab: Jede sichtbare
Änderung ist mit Captures aus dem gebauten Spiel belegt, und die dabei
gefundenen Defekte sind behoben.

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

- **Waffen-Tint lit statt unlit.** `M_WS2Color` war unlit und wirkte im Licht
  weiß. Die Laufzeitfarbe nutzt jetzt `M_WS2WeaponTint` (lit, Sättigung
  mindestens 0,78, Helligkeit 0,55–0,88), damit jede Waffe ihre Farbe behält.
- **Giftblick zeigt wieder Waffe, Mesh und Cue.** Die Waffe „Giftblick“ wird
  als Tesla-Mesh dargestellt und spielt den Beam-Cue.
- **Sound-Cadence pro Waffe.** `LastWeaponByOwner` merkte sich nur den
  Besitzer, nicht den Cue. Beim Waffenwechsel unterdrückte die Cadence den
  neuen Cue. Der Schlüssel kombiniert jetzt Besitzer-Hash und Cue.
- **Shop passt auf einen Schirm.** Die Höhenbegrenzung sitzt jetzt außerhalb
  des `SScaleBox`, damit die Skalierung greift. Lange Angebotstexte werden auf
  zwei Zeilen gekürzt, damit sie nicht unter die Preisleiste rutschen.
  Rezepte sind bei aktivierter Fusion standardmäßig offen, und der
  Reroll-Knopf bleibt neben dem Inventar sichtbar.
- **Spawn-Schraffur wird nur auf dem Schirm aufgenommen.** Der Capture fordert
  das Bild nur an, wenn das Schraffurfeld tatsächlich im Sichtbereich liegt.
- **Projektil-Capture fasst auch Einzelteile.** Die Bedingung prüft jetzt
  `Parts.Num() > 0` statt nur zwei Teile oder ein Meshes.
- **Fusion per Kommandozeile.** `-ws2fusion` wird auch als bare Schalter
  erkannt, nicht nur als Map-Option.

## Gerenderte Belege aus dem gebauten Spiel

Alle Bilder liegen unter `Build/evidence_1.1.30/` und stammen aus dem
gepackten Shipping-Build (`Dist/Release-1.1.30/Windows`).

| Punkt | Beleg | Ergebnis im Bild |
| --- | --- | --- |
| Waffen nicht mehr weiß, kleiner | `weapon-00-pistol.jpg`, `weapon-02-shotgun.jpg`, `ring-loadout.jpg`, `weapon-42-giftblick.jpg` | Waffen in Gelb, Pfirsich, Blau, Grün und Violett, deutlich kleiner als die Figur |
| Waffen-FX und Projektile sichtbar und unterscheidbar | `proj2/proj_*.png`, `proj2_montage.jpg`, `proj2_zoom.jpg` | 15 Starterwaffen feuern; Railgun-Cyan-Beam, Löschwasser-Blau-Beam, Nunchaku-Bogen, Musiknoten, Sonic-Ring, Hammer-Ring, Dart-Pfeil, Schrot-Pellets und Sniper-Streak sind unterscheidbar |
| Eigener Sound-Cue pro Waffe | `Build/audio_proof_1.1.30.log`, `Build/audio_proof_weapon_cues.txt` | 45 verschiedene `sfx=weapon_*`-Cues im Lauf `pid=19408` ausgelöst, darunter `weapon_giftblick` und `weapon_tesla` |
| Bodenwarnungen nur bei Bossen | `boss_warning.png` / `.jpg`, `mortar.png` / `.jpg` | Boss zeigt Banner „KURHAUS-KOLOSS · PHASE 1“ mit orangen Warnlinien; regulärer Mörser zeigt keinen Bodenkreis |
| Schraffierte Fläche vor Gegnerspawn | `spawn_telegraph.png` / `.jpg` | Zwei orange schraffierte Felder unten rechts auf dem Schirm, während Gegner erscheinen |
| Todesburst aus Shards und Funkenkranz | `defeat_ordinary.png`, `defeat_armored.png`, `defeat_arcane.png` (plus `.jpg`) | Shards und radialer Funkenkranz beim Tod sichtbar |
| Ein-Schirm-Shop | `shop_final7.png` / `.jpg` | Angebote (4), Material (60), Waffenplätze (6), Rezepte (Thermoschock-Darts, Glutpfeile), „Waffen fusionieren“, Reroll und „Fertig“ gleichzeitig auf einem Schirm, ohne Überlappung |

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/editor_build_1.1.30_fix9.log`).
- Release-Build: `RELEASE_BUILD_OK steps=3`
  (`Build/release_build_1.1.30_fix9.log`), Ausgabe
  `Dist/Release-1.1.30/Windows/WiesbadenSurvivors2.exe`.
- Automation: 113 Tests, alle `Result={Success}`, 0 `Fail`
  (`Build/automation_full_1.1.30_final.log`).
- Windows-Paket: `--verify` bestanden, 33 Dateien im Staging-Manifest, 24 im
  Hauptarchiv (`Build/package_verify_1.1.30.log`).

## Bekannte Grenzen

- Die Balance ist berechnet und automatisiert geprüft, aber kein Nachweis
  echten Spielspaßes. Die Werte brauchen eine Spielrunde mit echten Spielern.
- Android wurde in diesem Lauf nicht neu gebaut; die letzte Android-APK bleibt
  1.1.28 (StoreVersion 45). `Config/Android/AndroidEngine.ini` steht bereits
  auf 1.1.30 / StoreVersion 47.
- Meshy.ai: kein neues Modell ohne `MESHY_API_KEY`; nur vorhandene Assets.
- Kein Test über zwei echte Netze in diesem Lauf.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.30.zip` | 449654099 | `59F9798722A08CFDAD64584CDA3FFFBB1E8E056D263A50DC10A2399AC3EC910D` |
| `WiesbadenSurvivors2-1.1.30-debug-symbols.zip` | 74811499 | `F6F18ECBB53F1BB6057266C0CDA6ABE0AAC26EC3A9A9C86143B0454FC8C8C617` |
| `WiesbadenSurvivors2-1.1.30-engine-extras.zip` | 21828121 | `D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B` |
| `WiesbadenSurvivors2-1.1.30.sha256` | 319 | `8C3CB4C6EE1021928FC7AB20325D0A97438A9600F3BED843992066C56F6240BA` |
