# Drei weitere heldengebundene Zweitwaffen (18. Dezember 2026)

Punkt 5 der Verbesserungsliste ist damit auch in der Breite ausgebaut: Zusätzlich
zu den bisherigen heldengebundenen Zweitwaffen gibt es je eine weitere taktische
Zweitwaffe für Leonidas, David und Petra. Der Katalog wächst von 45 Waffen/225
Tiers auf **48 Waffen/240 Tiers**. Die drei Waffen haben eigene Daten, fünf
Stufen, Preise, Audio-Cues und HUD-Fallbacks, nutzen aber bewusst vorhandene
Starter-Meshes/-Texturen; es wurden keine neuen Binär-Assets angelegt. Weder
Tag `v1.1.43` noch `Dist/Release-1.1.43` oder veröffentlichte Pakete wurden
verändert.

## Katalog und Daten

| Waffe | Id | Held | Typ | Farbe | Stufenpreise (T1–T5) | Vorhandenes Mesh / Icon | Eigener Cue |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Schaumfächer | `leonidas_schaumfaecher` | Leonidas | `cone` | `#2ec4f1` | 24 / 48 / 96 / 200 / 400 | `loeschwasser` / `loeschwasser` | `weapon_leonidas_schaumfaecher` |
| Goliathschleuder | `david_goliathschleuder` | David | `projectile` | `#74c0fc` | 24 / 48 / 96 / 200 / 400 | `sniper` / `sniper` | `weapon_david_goliathschleuder` |
| Rüstungsbrecher | `petra_ruestungsbrecher` | Petra | `melee` | `#ffb24a` | 24 / 48 / 96 / 200 / 400 | `hammer` / `hammer` | `weapon_petra_ruestungsbrecher` |

Alle drei Einträge stehen am Ende von `Content/Data/weapons.json` (je 5 Tiers);
`Data/weapons.csv` wurde mit 15 Zeilen synchronisiert (240 Datenzeilen gesamt).
Die Preise 24/48/96/200/400 halten die bisherigen Preis-Mitten (Ladenöffnung 14,
Welle 4 26, T5 69) exakt ein; die Ladenpreise der neuen Stufen sind 14/26/40/57/69.

### Schaumfächer (Leonidas)

- Typ `cone`, Skalierung `ranged 0.7 / elem 0.3`, Element `ice`; der echte
  Feuerpfad erzeugt drei Kegelprojektile und verlangsamt das Ziel.
- Schaden T1→T5: `7,2 / 10,4 / 15,6 / 23,0 / 29,2`; Takt:
  `0,42 / 0,40 / 0,38 / 0,36 / 0,36 s`.
- Kegel: `0,70 / 0,75 / 0,80 / 0,85 / 0,85`; Verlangsamung:
  `35 / 40 / 45 / 50 / 50 %` für `1,10 / 1,25 / 1,40 / 1,60 / 1,60 s`;
  Rückstoß: `80 / 100 / 120 / 150 / 150`.

### Goliathschleuder (David)

- Typ `projectile`, Skalierung `ranged 0.9`; schwerer Durchschlag mit
  Rüstungsdurchdringung, Betäubung und Rückstoß.
- Schaden T1→T5: `14,5 / 21,5 / 31,5 / 46,5 / 59,0`; Takt:
  `1,15 / 1,08 / 1,00 / 0,92 / 0,92 s`; Geschwindigkeit:
  `880 / 920 / 960 / 1000 / 1000`.
- Durchschlag: `3 / 3 / 4 / 5 / 5`; Rüstungsdurchdringung:
  `30 / 35 / 40 / 45 / 45 %`; Betäubung:
  `0,25 / 0,30 / 0,35 / 0,40 / 0,40 s`; Rückstoß:
  `140 / 160 / 180 / 220 / 220`.

### Rüstungsbrecher (Petra)

- Typ `melee`, `meleeRange 150`, Skalierung `melee 1.0`; breiter Bogen mit
  Rüstungsdurchdringung, Betäubung und Rückstoß.
- Schaden T1→T5: `18,0 / 26,5 / 38,5 / 56,5 / 72,0`; Takt:
  `1,25 / 1,15 / 1,05 / 0,98 / 0,98 s`.
- Bogen: `1,5 / 1,6 / 1,7 / 1,8 / 1,8`; Rüstungsdurchdringung:
  `35 / 40 / 45 / 50 / 50 %`; Betäubung:
  `0,5 / 0,6 / 0,7 / 0,8 / 0,8 s`; Rückstoß:
  `180 / 220 / 260 / 300 / 300`.

## Anbindung

- **Darstellung:** `WS2WeaponVisualProfile.cpp` ordnet die neuen Ids den
  vorhandenen Styles `Water`, `Slug` und `Steel`, den vorhandenen Meshes
  `loeschwasser`, `sniper` und `hammer` sowie eigenen Cues zu. `WS2Hud.cpp`
  ergänzt die HUD-Fallbacks `loeschwasser`, `sniper` und `hammer` mit
  70-%-Katalogfarben-Tint (Schaumfächer kühl/cyan, Goliathschleuder blau,
  Rüstungsbrecher warm/orange). Es gibt keine neuen PNG-/`.uasset`-Dateien.
- **Audio:** `WS2Audio.h/.cpp`, `WS2AudioPalette.cpp`, `WS2AudioMix.cpp` und
  `WS2AudioMix.h` kennen die drei neuen Cues
  `WeaponLeonidasSchaumfaecher`, `WeaponDavidGoliathschleuder` und
  `WeaponPetraRuestungsbrecher` (Trace-Namen `weapon_leonidas_schaumfaecher`,
  `weapon_david_goliathschleuder`, `weapon_petra_ruestungsbrecher`). Die
  synthetische Palette erzeugt je drei unterscheidbare Varianten; die
  Waffenschuss-Signaturreichweite reicht bis `WeaponPetraRuestungsbrecher`.
- **Laden und Heldenbindung:** Die Waffen sind nur für ihren Helden kaufbar;
  ein fremder Held erhält `InvalidOffer` und sieht die Waffe nie im
  Händlerangebot. Die eigene Waffe erscheint im Eröffnungsangebot als
  `ZWEITWAFFE · STUFE 1` zum Händlerpreis der Stufe 1 (14) und lässt sich
  T1→T5 im selben Slot ausbauen; ein zweiter T5-Kauf meldet
  `AlreadyEquipped`. Die Effektzeile kommt generisch aus den Waffendaten und
  nennt auch `Rüstungsdurchdringung <x> %`; Waffenkarten zeigen sie vollständig
  (`FShopCard::bShowFullEffect`), Gegenstandskarten behalten die Kurzfassung.
- **Ladenkarten-Layout:** Die gerenderte Sichtprüfung fand zwei Layoutfehler,
  die behoben sind: Das Header-Label `ZWEITWAFFE · STUFE 1` wird jetzt per
  Fontmessung an die Kartenbreite eingepasst, und die Effektzeile nutzt einen
  `AutoHeight`-Slot mit Spacer vor dem Preisbalken sowie eine konservative
  Umbruchbreite (`TextWidth - 12`), damit die letzte Zeile nicht unter dem
  Preisbalken verschwindet. Lange Waffeneffekte nutzen 12/13 (Desktop) bzw.
  18/20 (Mobil), kurze Texte und Gegenstandskarten bleiben bei 16/23.
- **HUD und Feuerpfad:** Der Zweitwaffen-Slot meldet Name, Id, Stufe,
  Angriffsintervall und Bereitschaft. Getestet wird der echte Feuerpfad:
  Schaumfächer meldet `cone`/`spawned=3` und setzt `SlowTime > 0`;
  Goliathschleuder spawnt ein Projektil und betäubt das Ziel;
  Rüstungsbrecher trifft im Bogen (`hits=1`), betäubt und drückt das Ziel in
  Schussrichtung zurück.

## Laden-/HUD-Sichtprüfung (18. Dezember 2026)

Gerenderte Offscreen-Läufe mit Software-D3D12/WARP (`-RenderOffscreen -dx12
-sm6 -WARP -AllowSoftwareRendering -NoVSync -ForceRes -ResX=1280 -ResY=720`,
je Held ein eigenes `-UserDir`, `-ws2shopproof=1 -ws2shopmerchantproof`, Exit 0)
wurden für David, Petra und Leonidas gesichtet. Log-Belege: erster Laden zeigt
jeweils die eigene Waffe (`Goliathschleuder`/`Rüstungsbrecher`/`Schaumfächer`),
`SHOP pick=[0] kind=weapon id=... tier=0 cost=14`, danach `HUD CAPTURE` bei
1280×720 und `secondaryRow=26.64,264.91,218.45,17.66`. Die Screenshots zeigen:

- **Ladenkarten:** vollständiger Header `ZWEITWAFFE · STUFE 1` und vollständige
  Effektzeile ohne Abschneiden am Preisbalken — David: Schaden 14, Takt 1,15 s,
  Geschoss, Betäubt 0,2 s, Durchschlag 3, Rüstungsdurchdringung 30 %,
  Rückstoß 140; Petra: Schaden 18, Takt 1,25 s, Nahkampf, Betäubt 0,5 s,
  Rüstungsdurchdringung 35 %, Rückstoß 180; Leonidas: Schaden 7, Takt 0,42 s,
  Kegel, Verlangsamt 35 % für 1,1 s, Rückstoß 80.
- **HUD:** `ZWEITWAFFE · Goliathschleuder · Bereit`, `ZWEITWAFFE ·
  Rüstungsbrecher · Bereit` bzw. `ZWEITWAFFE · Schaumfächer · Bereit` mit
  grünem Balken; die Waffenzeile nennt die neue Zweitwaffe. Die Fallback-Icons
  sind blau (Sniper für David), warmgelb (Hammer für Petra) und cyan
  (Löschwasser für Leonidas) getönt (`WEAPON HUD SPRITE ... fallback=1`).

Belege: `Docs/evidence/hero_weapons-20261218/hud_shots/` (Vollbilder,
Ladenpanel, Karten-/HUD-Ausschnitte, Log-Auszüge, `hud_run_summary.txt`).

## Tests und Belege

- **Editor-Build:** `RELEASE_BUILD_OK` (`Build/hero_weapons_build_editor.log`).
- **Automation:** `WS2.` mit **141/141 `Success`, 0 `Fail`**
  (`Build/automation_full.log`). Der neue Test
  `WS2.Gameplay.HeroWeapons` (`WS2HeroWeaponsTest.cpp`) prüft für alle drei
  Waffen: Held/Bindung, 5 Stufen mit steigendem Schaden und Preis, monotone
  Effektwerte, Style/Modell/Cue, synthetische Clip-Varianten, HUD-Fallback und
  Tint, Ladenlabels/-effekt, Helden-Gating, Kauf und Ausbau T1→T5, HUD-Slot,
  Eröffnungsangebot und Ausschluss beim fremden Helden sowie den echten
  Feuerpfad auf Stufe 5.
- **Balance:** `python Tools/weapon_balance.py --check` → `PASS 48 weapons,
  240 tiers`; neue T4/T3-DPS-Verhältnisse 1,27 / 1,269 / 1,274; TTK-Median-
  Verhältnis 0,783; `check_wave_balance.py` und `check_cpp_balance.py` grün.
- **Python-Suiten:** `python -m unittest discover -s Tools -p "test_*.py"` →
  242 Tests OK (`skipped=1`, `Build/hero_weapons_python_tests.txt`);
  `test_muzzle_proof.py` + `test_melee_balance_data.py` 21/21 OK;
  `test_release_flow.py` 75/75 OK (`Docs/evidence/hero_weapons-20261218/`).
- **Mündungs-Proof:** Die Erwartungen in `Tools/check_muzzle_proof.py` und
  `Tools/test_muzzle_proof.py` stehen auf 48 Waffen und 65 Aufnahmen
  (`48 + 2 held + 4 Ring/Schlauch + 1 Ingame + 3 Ketten + 5 Fused + 1 Ability
  + 1 Live`). Der Selbstabbruch-Guard des Proof-Starts wurde von `-ws2quit=200`
  auf `-ws2quit=3000` erhöht, weil fremde GPU-Last auf der Maschine wiederholt
  D3D12-Payload-Timeouts und damit lange Frames verursachte; Parser und
  Prüfschwellen blieben unverändert. Weil eine fremde Shipping-Anwendung die
  GPU dauerhaft zu 100 % auslastete und ein Hardware-D3D12-Lauf hängen blieb,
  lief der Proof offscreen mit Software-D3D12
  (`-RenderOffscreen -dx12 -sm6 -WARP -AllowSoftwareRendering -NoVSync
  -ForceRes -ResX=640 -ResY=360`). Der frische Lauf auf dem finalen Build
  endete mit `warp_exit=0` und `real=49.794`;
  `python Tools/check_muzzle_proof.py --log Saved/WS2/MuzzleProof/muzzle_proof.log`
  → `MUZZLE_PROOF_OK weapons=48/48 chains=3/3 fused=5/5 shots=65/65
  stream_counts=3x2 live_samples=10 live_max_streams=2
  live_max_start_delta=2.408 live_max_tip_delta=0.000` (Schwelle 3,0 cm
  unverändert). Die neuen Zeilen `idx=45/46/47` melden `fired=1`; alle 65
  PNG-Aufnahmen liegen vor.
- **Belege:** `Docs/evidence/hero_weapons-20261218/` (Build, Automation,
  Python, Balance, Proof-Log und -Aufnahmen in `muzzle_shots/` sowie
  Laden-/HUD-Screenshots in `hud_shots/`, Übersicht in `INDEX.md`).
- **Dokumentation:** `Docs/WEAPON-MUZZLE-PROOF.md` auf 48/65 aktualisiert;
  `Docs/SecondaryWeapons-20261218.md` und `Docs/Brandmauer-20261218.md`
  verweisen auf diesen Stand; `HANDOFF.md` ergänzt.

## Offene Grenzen

- Keine neuen Binär-Assets: Die drei Waffen verwenden absichtlich die
  vorhandenen Meshes/Texturen von Löschwasser, Sniper und Hammer sowie
  HUD-Fallbacks; eigene Silhouetten oder Icons wurden nicht angelegt.
- Kein LAN-/Android-Gerätelauf speziell mit den drei neuen Waffen; geprüft
  sind Editor-Build, Headless-Automation und der gerenderte Mündungs-Proof.
- Die gerenderte Laden-/HUD-Sichtprüfung der drei neuen Waffen ist per
  WARP-Screenshots erledigt (siehe oben und `hud_shots/`); die Läufe waren
  offscreen/Software-D3D12, kein Hardware-GPU- oder Geräte-Screenshot. Die
  gerenderten Mündungs-Proof-Aufnahmen der drei Waffen wurden gesichtet:
  `weapon-45-leonidas_schaumfaecher.png` zeigt das cyanfarbene
  Löschwasser-Mesh mit Schaum-Projektilen, `weapon-46-david_goliathschleuder.png`
  das blaue Sniper-Mesh mit Durchschlag-Projektil und
  `weapon-47-petra_ruestungsbrecher.png` den warmgelben Hammer mit Bogen.
  Die Aufnahmen stammen aus dem 640×360-WARP-Lauf.
- Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete blieben
  unverändert.
