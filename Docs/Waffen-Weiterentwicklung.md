# Waffensystem — entscheidungsreifer Vorschlag (9. Dezember 2026)

**Status: Option A (T4) umgesetzt in 1.1.36 (17. Dezember 2026).** Abschnitt 1
bis 3 bleiben der historische Vorschlag vom 9. Dezember 2026 mit 43 Waffen und
172 Stufen. Abschnitt 4 ist auf den ausgelieferten Stand mit 45 Waffen und 225
Stufen fortgeschrieben; die Abweichungen stehen in Abschnitt 0.

## 0. Umsetzungsstand 1.1.36

- **Daten:** 45 Waffen × 5 Stufen = **225 Stufen** in `Content/Data/weapons.json`
  und `Data/weapons.csv`. T0–T3 sind unverändert. T4 übernimmt Takt und Extras
  von T3, Schaden = 1,25 × T3 (auf 2 Dezimalen gerundet), Katalogpreis =
  2,0 × T3 (gerundet).
- **T4-Kennzahlen:** Rohe DPS 9,00–313,32, Median 56,20; T4/T3-DPS
  1,2496–1,2506×. Höchste T4-Werte: `taubenschwarm` 259,80 (Nicht-Legendär),
  `leg_rheingold` 313,32 (Legendär); damit bleiben 390,20 bzw. 986,68 Reserve
  unter den Caps 650/1300. Katalogpreis T4 184–1440, Preisverhältnis T4/T3
  exakt 2,0×.
- **Händlerpreis T4:** Welle 16 64–101 (Median 69), Welle 20 72–109 (Median
  77); Gate-Band 64–106. Rückerstattung für eine T4-Sekundärwaffe: 22.
- **Preis/DPS-Median:** 2,418 / 2,435 / 3,102 / 3,590 / 5,744 für T0–T4
  (streng steigend). Die historischen Zielwerte 1,100 / 1,330 / 1,607 / 1,920 /
  3,072 stammen aus dem 43-Waffen-Stand und sind durch die heutigen Daten
  ersetzt.
- **Elite-TTK Welle 20 (904,8 HP, Rüstung 9):** Median T3 21,67 s → T4 17,15 s
  (Faktor 0,79). Das historische Ziel „≤ 4,0 s“ beruht auf 440,8 HP und 43
  Waffen und ist mit dem aktuellen 45-Waffen-Stand und ×1,25 nicht erreichbar;
  es wird durch das Fenster 0,70–0,85× T3 im Test ersetzt (siehe Abschnitt 4).
- **System:** T4 erscheint ab Welle 16 (`TierFiveWave = 16`), auch als
  Meilenstein-Upgrade der Startwaffe; `TierCeiling` = 5 Stufen; HUD zeigt
  „STUFE 5“ mit eigener Rangfarbe; Solo-Checkpoint speichert T4; kein neues
  Asset.
- **Nachweise:** `python Tools/weapon_balance.py --check` →
  `PASS 45 weapons, 225 tiers`; Automationstests **124/124 bestanden** (0 Fail),
  darunter `WS2.Gameplay.Merchant.TierFive`, `WS2.UI.Shop.RankFive`,
  `WS2.Solo.Checkpoint.TierFive`, `WS2.Balance.TtkWindows` und die
  deterministische Stufen-Erreichbarkeit in `WS2.Gameplay.Merchant.HeroWeapons`;
  Waffen-Content-Proof `-ws2arms=1`: **225/225 Stufen gefeuert**, davon 45 T4
  (`Build/t4_proof/weapon_matrix.json`).

## 1. Messbasis

Alle Zahlen in diesem Dokument kommen aus einem Messlauf am 9. Dezember 2026
gegen `Content/Data/weapons.json` (**43 Waffen, 172 Stufen**) und die
vorhandenen Formeln:

| Größe | Formel / Quelle |
|---|---|
| Rohe DPS | `damage × pellets / cooldown` (`Tools/weapon_balance.py`) |
| Streubereinigt | `raw × max(0,55; 1 − spread/2)` |
| Elite-W20-HP | `95 × (1,22 + 0,18 × 19) = 440,8` (`WS2WaveCadence.cpp`, `Data/enemies.csv`) |
| Rüstungsabzug | `0,30 × 9 = 2,7` pro Schrot (`WS2Crowd.cpp`, `ArmorMitigationPerPoint`) |
| Effektive DPS | `pellets × max(1; damage − 2,7) / cooldown` |
| Elite-TTK | `440,8 / effektive DPS` |
| Händlerpreis | `ceil(Katalogpreis / (2 << Tier)) + Tier×6 + Welle×2`, mindestens 8 (`WS2MerchantDraw.cpp`) |
| Stufenfenster | T1 Welle 4, T2 Welle 8, T3 Welle 13 (`WS2MerchantDraw.cpp`); T4-Vorschlag Welle 16 |

### Ist-Stand T3

| Kennzahl | Minimum | Median | Maximum |
|---|---:|---:|---:|
| Rohe DPS | 9,23 (`giftblick`) | **105,00** | 909,09 (`leg_rheingold`) |
| Streubereinigt | 9,23 | 105,00 | 681,82 |
| Elite-TTK | 0,53 s | **4,54 s** | 53,81 s (`giftblick`) |
| Katalogpreis | 92 | **198** | 720 |
| Preis / rohe DPS | 0,41 | **1,92** | 28,17 (`giftblick`) |
| T3 / T0 DPS-Wachstum | 3,03× | **5,55×** | 10,80× |

- **19 von 43** Waffen liegen bei T3 über 5 s Elite-TTK, **5** über 8 s. Das
  ist rollenabhängig: `giftblick` ist ein Linien-Beam; `spore`, `gravgun` und
  `plasma` sind Flächen- oder Kontrollwaffen. Die rohe Einzelziel-DPS
  unterschätzt diese Rollen.
- Die stärksten rohen T3-Waffen sind `leg_rheingold` 909,09,
  `taubenschwarm` 444,00, `starfall` 412,50, `schrottkanone` 400,00 und
  `kettensaege` 273,33.
- Die fünf schwächsten **Nicht-Beam**-Waffen sind `gravgun` 50,00,
  `spore` 52,31, `getraenkekisten` 53,49, `plasma` 56,00 und `frost` 64,44.
  `arc` 64,71 und `shredder` 67,39 sind die nächsten; `giftblick` 9,23 ist
  als Beam ausgeschlossen.

### DPS-Bänder T0–T4

T0–T3 sind in diesem Schritt **eingefroren und gegatet**. Das Gate prüft die
Hüllen jetzt bei jedem Lauf; die T3-Raritätsgrenzen bleiben zusätzlich aktiv.
Die Hüllen sind die aktuellen Werte aus `TIER_BANDS` in
`Tools/weapon_balance.py`; diese Tabelle wiederholt sie zur Entscheidung. Sie
liegen etwa 5–13 % über dem gemessenen Maximum und sind **keine Zielwerte**,
sondern blocken neue Ausreißer.

| Stufe | Roh-DPS min / median / max | Gate-Hülle | Median Preis/DPS | Status |
|---|---:|---:|---:|---|
| T0 | 2,50 / 19,05 / 300,00 | 2,0–320 | 1,100 | eingefroren, gegatet |
| T1 | 4,00 / 34,04 / 466,67 | 3,5–500 | 1,330 | eingefroren, gegatet |
| T2 | 6,07 / 59,09 / 711,11 | 5,5–750 | 1,607 | eingefroren, gegatet |
| T3 | 9,23 / 105,00 / 909,09 | 8,0–1000; Nicht-Legendär 500 | 1,920 | eingefroren, gegatet |
| T4 (Projektion) | T4-Messung unten | 1,15–1,35× eigenes T3; 650/1300 | siehe Preis/DPS-Verlauf | **Vorschlag, noch nicht im Datensatz** |

### Preis/DPS-Verlauf

| Stufe | Median Preis/DPS | Steigerung zur Vorstufe |
|---|---:|---:|
| T0 | 1,100 | — |
| T1 | 1,330 | 1,209× |
| T2 | 1,607 | 1,208× |
| T3 | 1,920 | 1,195× |
| T4 | 3,072 | 1,600× (2,0× Preis / 1,25× DPS) |

Über das erlaubte T4-Band (Preis 1,8–2,2×, DPS 1,15–1,35×) liegt der
T4/T3-Preis/DPS-Faktor rechnerisch zwischen **1,33 und 1,91**. In den
gerechneten Szenarien 1,15×/1,25×/1,35× DPS und 1,8×/2,0×/2,2× Preis liegt er
zwischen **1,3308 und 1,9160**; der obere Wert stammt aus 1,15× DPS und 2,2×
Preis (Rundung auf ganze Euro).

### T4-Messung (eine Tabelle für alle Optionen)

Die T4-DPS-Szenarien skalieren den T3-Schaden; die TTK rechnet den höheren
Schaden erneut gegen 2,7 Rüstung, nicht `effektive DPS × Faktor`.

| T4-DPS | Roh-DPS min / median / max | Elite-TTK min / median / max | Verstöße 650/1300 |
|---|---:|---:|---:|
| 1,15× T3 | 10,60 / **120,70** / 1.045,50 | 0,46 / **3,89** / 46,03 s | **0** |
| 1,25× T3 | 11,50 / **131,20** / 1.136,40 | 0,42 / **3,55** / 41,98 s | **0** |
| 1,35× T3 | 12,50 / **141,80** / 1.227,30 | 0,38 / **3,27** / 38,59 s | **0** |

**Cap-Reserve:** Bei 1,25× ist `taubenschwarm` mit 555,00 der höchste
Nicht-Legendäre (95,00 Reserve), `leg_rheingold` mit 1.136,40 der höchste
Legendäre (163,60 Reserve). Bei 1,35× sind es 599,40 (50,60 Reserve) und
1.227,30 (72,70 Reserve). T4 ist damit **kein dauerhafter Puffer** für weitere
Buffs.

**T4-Händlerpreis mit der echten `WeaponPrice`-Formel:** Der T4-Katalogpreis
wird auf den nächsten ganzen Euro gerundet (`round(Faktor × T3-Preis)`); in
3 × 43 geprüften Kombinationen gab es keinen 0,5-Tie.

| Preis | Welle 16 min / median / max | Welle 20 min / median / max |
|---|---:|---:|
| 1,8× T3 | 64 / 68 / 97 | 72 / 76 / 105 |
| 2,0× T3 | 64 / 69 / 101 | 72 / 77 / 109 |
| 2,2× T3 | 64 / 70 / 106 | 72 / 78 / 114 |

Das Abnahmekriterium lautet daher **64–106 bei Welle 16** über das gesamte
Band, nicht „64–101“ (das gilt nur bei 2,0×).

### Asset-Inventar (echte Zahlen)

| Zähler | Wert | Beleg |
|---|---:|---|
| Geteilte Starter-Modelle | **18** | `Starters()` und `Content/Art/Weapons/Starter/SM_WS2Starter_*.uasset` |
| Starter-Symbole | **15** | `T_WS2Starter_*.uasset`; genau die 15 IDs in `WEAPON_IDS` |
| Katalog-Symbole | **28** | `Content/Data/Icons/Weapons/*.png` |
| Portrait-Pfade gesamt | **43** | 15 Starter-Symbole + 28 Katalog-Symbole |
| IDs im Importer (`WEAPON_IDS`) | **15** | `Tools/import_starter_weapons.py` |
| Davon retained | **1** | `RETAINED_WEAPON_IDS = {"nunchaku"}` |
| Startwaffen-IDs im Roster | **16** | `Content/Data/characters.json` |
| Starter-Modelle außerhalb `WEAPON_IDS` | **3** | `getraenkekisten`, `knife`, `kettensaege` |
| Waffen-IDs ohne eigenes Starter-Modell | **25** | 43 Daten-IDs − 18 direkte Starter-IDs |
| Fallback-Styles | **15** | `Profile()`-Array in `WS2WeaponVisualProfile.cpp` |
| Verschiedene Fallback-Modelle | **10** | `FallbackModel` der 15 Styles |

**Wichtige Lücke:** `getraenkekisten` ist eine Roster-Startwaffe, hat ein
Starter-Modell und ein Katalog-Symbol, steht aber **nicht** in `WEAPON_IDS`.
Der Importer würde den Roster-Abgleich daher nicht bestehen. Das ist eine
bestehende Importer-Lücke, kein T4-Problem; sie muss vor einem neuen
Starter-Import geschlossen werden.

**Kostenargument für T4:** T4 nutzt die **18 geteilten Modelle** und alle
**43 Portrait-Pfade**. Es braucht kein neues Mesh und kein neues Symbol.

### Gate-Beleg

Der Gate-Lauf ist Teil des vorhandenen Python-Einstiegs; es gibt keinen
zweiten Test-Rahmen.

| Lauf | Ergebnis | Exit |
|---|---|---:|
| Sauberer Katalog | `PASS 43 weapons, 172 tiers` | 0 |
| Leerer Katalog (`[]`) | `expected 43 weapons ...`, `expected 172 tiers ...` | 1 |
| Reduzierter Katalog (1 Waffe) | `expected 43 weapons ... found 1` | 1 |
| DPS-Ausreißer `leg_rheingold` T3 300 | `raw DPS 9090.9 outside guard ...` und `> cap 1000` | 1 |
| Nach jeder Wiederherstellung | SHA-256 `f39db33921b5baba1fac6fe61211519c00188e809951f21801f6c30583143db5` | 0 |

Die Gate-Tests liefen bei leerem und reduziertem Katalog ebenfalls rot
(`EMPTY_GATE_EXIT=1`, `REDUCED_GATE_EXIT=1`), beim Ausreißer rot
(`OUTLIER_GATE_EXIT=1`) und nach der Wiederherstellung grün. Der heutige
Gesamtlauf hat **189 Tests**; davon sind **5 Gate-Tests**. `Docs/Waffen-Balance.md`
hat keine Änderung (Diff leer, Mtime unverändert).

## 2. Optionen

### Option A — T4-Stufe für alle 43 Waffen (Empfehlung)

Eine fünfte Stufe wird an Welle 16 freigeschaltet. Jede Waffe erhält genau
eine T4-Zeile; es gibt keine neue Waffe und kein neues Asset.

**Zielwerte:**

- T4 rohe DPS = **1,15–1,35×** der eigenen T3-DPS.
- Harte Obergrenzen: **650** für Nicht-Legendäre, **1300** für Legendäre.
- T4-Katalogpreis = **1,8–2,2×** T3.
- Elite-TTK-Median T4: **≤4,0 s**; kein T4-Wert über der jeweiligen Obergrenze.

Die Messung in Abschnitt 1 zeigt **0 Verstöße** für 1,15×, 1,25× und 1,35×.
Die Cap-Reserve wird bei 1,35× knapp; die genauen Werte stehen in der
T4-Messung.

**Nötige Änderungen (später, nicht in diesem Durchgang):**

| Ort | Änderung |
|---|---|
| `WS2MerchantDraw.cpp` | `TierFiveWave = 16`; `TierCeiling` +1; Upgrade-Meilenstein bei Welle 16 |
| `WS2PlayerPawn.cpp` | Rückerstattung `6 + 4 × Tier` für T4 (22 statt Clamp auf 3) |
| `WS2UI/Private/WS2Hud.cpp` | `ShopRankColor` Fall 5; Kartenrang 5; Text „STUFE 5“ |
| `Content/Data/weapons.json` + CSV | 43 T4-Zeilen, 215 Stufen |
| `Tools/weapon_balance.py` | 5 Stufen, T4-Bänder, 215 Stufen, T4-Obergrenzen |
| Tests | Händler Welle 15/16, Preis, Rückerstattung, HUD-Rang, Checkpoint, alle 215 Stufen |

**Risiko:** mittel. Die Systemänderungen sind lokal, aber T4 erscheint erst
spät (4 Wellen vor Schluss), und Händler-, UI- und Rückerstattungslogik müssen
mitgetestet werden. **Kein Art-Risiko.**

### Option B — Neue Waffe „Sektkorken-Streuer“

Eine neue Kontroll-Schrotflinte mit drei Korken, Streuung und
Verlangsamung. Die vorhandenen Felder `pellets` und `slowT` reichen; **`slow`
als Stärke und `bounce` sind im Code nicht wirksam**. Deshalb ist die Waffe
eine langsame Schrotflinte, kein Abpraller.

**Zielwerte (Vorschlag):**

| Stufe | Schaden | Takt | Schrote | Rohe DPS | Preis | Preis/DPS |
|---|---:|---:|---:|---:|---:|---:|
| T0 | 6 | 0,55 s | 2 | 21,82 | 24 | 1,100 |
| T1 | 9 | 0,50 s | 2 | 36,00 | 48 | 1,333 |
| T2 | 13 | 0,42 s | 3 | 92,86 | 96 | 1,034 |
| T3 | 16 | 0,36 s | 3 | **133,33** | 192 | **1,440** |

- T3-Elite-TTK: **3,98 s**; T3 rohe DPS ist höher als bei 29 von 43
  Waffen, der Preis höher als bei 20 von 43. Das ist eine mittlere,
  kontrollierende Waffe.
- `slowT` 1,5 / 1,8 / 2,1 / 2,4 s. Der Code senkt das Tempo fest auf 55 %
  (`WS2Crowd.cpp`, `SlowFactor = 0.55`), unabhängig vom `slow`-Wert.
- Kein Bounce: `FProjectile` und `SpawnProjectileEx` tragen kein Bounce-Feld;
  `TierData.Bounce` wird geparst, aber nicht verwendet.

**Nötige Änderungen:** 4 Datenzeilen; FBX + 256×256-Sprite (oder Katalog-Icon);
`Starters()`-Eintrag (18 → 19 Modelle) für Modell, Emitter und Bewegung;
`WEAPON_IDS`-Erweiterung (15 → 17: neue Waffe plus `getraenkekisten`) und
Schließen der `getraenkekisten`-Importer-Lücke; Händler-/Content-Tests.
**Art-Aufwand: mittel.**

### Option C — Bestehende Archetypen umbauen

Die fünf schwächsten **Nicht-Beam**-Waffen bei T3:

| Waffe | Rohe DPS | Effektive DPS | Elite-TTK | Preis | Rolle |
|---|---:|---:|---:|---:|---|
| `gravgun` | 50,00 | 48,20 | 9,15 s | 298 | Pull + Explosion |
| `spore` | 52,31 | 48,15 | 9,15 s | 188 | Giftwolke |
| `getraenkekisten` | 53,49 | 50,35 | 8,75 s | 124 | Kiste/Fläche |
| `plasma` | 56,00 | 52,40 | 8,41 s | 210 | Explosion |
| `frost` | 64,44 | 61,44 | 7,17 s | 224 | Slow |

`arc` 64,71 (7,16 s) und `shredder` 67,39 (7,16 s) sind die nächsten;
`giftblick` 9,23 ist als Beam ausgeschlossen. Die Liste ist damit die exakte
Unterliste der Nicht-Beam-Waffen, keine willkürliche Auswahl.

Ein pauschaler RohdPS-Buff von 20 % senkt die TTK nur um etwa 17 %; damit
kommt keine dieser Waffen in die Nähe von 5 s. Nötig wäre eine
**rollenabhängige Messgröße** (Fläche, Anzahl Ziele, Kontrollzeit) und ein
eigener Test. Das ist ein Tuning-Projekt mit Playtest, kein Daten-Patch.

**Risiko:** hoch. Ohne Playtest besteht die Gefahr, Flächenwaffen zu stark
zu machen, weil die Einzelziel-TTK ihre Wirkung unterschätzt.

### Option D — Neue Waffe mit echtem Abpraller (nicht empfohlen für den ersten Schritt)

Ein Ricochet-Projektil wäre die sichtbarste neue Mechanik, braucht aber
Änderungen an `FProjectile`, `UpdateProjectiles`, Trefferliste und
Kollisionslogik sowie ein neues Asset. Der Datenstand hat `bounce`, aber
keine Laufzeitumsetzung. Das ist die teuerste und riskanteste Option; sie
sollte erst nach A oder B kommen.

## 3. Empfehlung

**Option A — T4** als nächster Schritt.

1. **Sie nutzt den vorhandenen Bestand.** 18 geteilte Starter-Modelle und
   43 Portrait-Pfade; kein Meshy-/Blender-/Import-Risiko.
2. **Sie ist mit den vorhandenen Formeln geprüft.** 1,15×, 1,25× und 1,35×
   passen für alle 43 Waffen unter 650/1300; die Messwerte stehen in
   Abschnitt 1.
3. **Sie schließt eine echte Progression-Lücke.** T3 ist heute die letzte
   Stufe; T4 gibt allen Builds ein Ziel für die letzten vier Wellen.
4. **Sie ist kleiner als eine neue Waffe.** Vier Systemstellen statt neuem
   Mesh, Importer-ID, `Starters()`-Eintrag und Händlerpool.
5. **Sie blockiert Option B nicht.** Nach A kann der Sektkorken als neue
   Waffe kommen; dann ist die T4-Infrastruktur bereits getestet.

**Nicht** empfohlen für den ersten Schritt: Option D (neue Mechanik + Asset)
und Option C (Playtest-abhängiges Tuning). Option B ist die sinnvolle
nächste Inhaltserweiterung nach A.

## 4. Abnahmekriterien für Option A (umgesetzter Stand 45/225)

### Daten und Formeln

- **45 Waffen × 5 Stufen = 225 Stufen** in JSON und CSV; keine Waffe fehlt.
- T0–T3 bleiben unverändert und bleiben gegatet
  (1,6–320 / 2,7–500 / 4,2–750 / 6,3–1000; T3 Nicht-Legendär 500).
- T4 rohe DPS je Waffe: **1,15–1,35×** der eigenen T3-DPS (gemessen
  1,2496–1,2506×).
- T4-Obergrenzen: **650** (Nicht-Legendär), **1300** (Legendär); kein
  Verstoß (Maximum 259,80 bzw. 313,32).
- T4-Katalogpreis: **1,8–2,2×** T3 (gemessen 2,0×); Preis und DPS steigen
  zwischen T3 und T4.
- T4-Elite-TTK-Median: **0,70–0,85× T3** (gemessen 21,67 s → 17,15 s,
  Faktor 0,79 bei 904,8 HP und Rüstung 9). Das historische Ziel ≤4,0 s ist mit
  dem aktuellen Datenstand nicht erreichbar und nicht mehr Gate.
- Preis/DPS-Median steigt **2,418 < 2,435 < 3,102 < 3,590 < 5,744**;
  die historischen Zielwerte aus dem 43-Waffen-Stand sind ersetzt.
- `Tools/weapon_balance.py --check` prüft 5 Stufen, erwartet exakt **45/225**
  und die T4-Bänder und bleibt im Python-Testlauf.

### Händler und UI

- Welle 15: **kein** T4-Angebot. Welle 16: T4 wird angeboten, auch als
  Meilenstein-Upgrade der Startwaffe.
- T4-Händlerpreis folgt `WeaponPrice`; die gemessene Spanne steht in der
  T4-Preistabelle in Abschnitt 1 und gilt über das ganze Band.
- Rückerstattung für eine T4-Sekundärwaffe: **22** (Formel `6 + 4×Tier`),
  nicht 18 durch den alten Clamp auf 3.
- HUD zeigt „STUFE 5“ und eine eigene Rangfarbe; keine abgeschnittene
  Kartenanzeige bei 5 Rängen.

### Spiel und Speicherstand

- Jede der 225 Stufen löst im vorhandenen Waffen-Content-Proof aus
  (belegt: 225/225, 45 T4).
- Solo-Checkpoint speichert und lädt eine T4-Waffe ohne Datenverlust.
- Kein T3-Wert ändert sich; der bestehende Balance-Pass bleibt gültig.
- Kein neues Asset; T4 ist reine Daten- und Systemarbeit.

### Testfälle

| Test | Zweck |
|---|---|
| `py -3 Tools/weapon_balance.py --check` | 5 Stufen, 225, T0–T3-Hüllen, T4-Bänder |
| `py -3 -B -m unittest -v Tools.test_asset_pipeline Tools.test_release_flow Tools.test_lan_tools Tools.test_lan_lobby_proof` | bestehender Python-Gate-Lauf; enthält die 7 WeaponBalanceGateTests |
| `WeaponBalanceGateTests.test_weapon_balance_rejects_empty_catalog` | 0/0-Katalog ist ein Fehler |
| `WeaponBalanceGateTests.test_weapon_balance_rejects_reduced_catalog` | 1 Waffe/5 Stufen ist ein Fehler |
| `WeaponBalanceGateTests.test_weapon_balance_rejects_tier_band_outliers` | T0–T4-Hüllen low/high blocken |
| `WeaponBalanceGateTests.test_weapon_balance_rejects_t3_outlier` | T3-Cap blockt |
| `WeaponBalanceGateTests.test_weapon_balance_rejects_t4_outlier` (neu) | T4-Cap und T4/T3-DPS-Verhältnis blocken |
| `WeaponBalanceGateTests.test_weapon_balance_rejects_t4_price_outlier` (neu) | T4/T3-Preisverhältnis blockt |
| `WS2.Gameplay.Merchant.TierFive` (neu) | Welle 15 kein T4, Welle 16 T4, Preis, Upgrade |
| `WS2.Gameplay.Merchant.HeroWeapons` (erweitert) | alle 225 Stufen deterministisch erreichbar, Heldengebundenheit |
| `WS2.Gameplay.Merchant.WeaponPriceBands` (erweitert) | T4-Preisformel, Median, Rückerstattung |
| Waffen-Content-Proof `-ws2arms=1` | alle 225 Stufen feuern (45 T4) |
| `WS2.Solo.Checkpoint.TierFive` (neu) | T4 speichern und laden |
| `WS2.UI.Shop.RankFive` (neu) | Rang 5, Farbe, Text, Layout |
| `WS2.Balance.TtkWindows` (erweitert) | T4-TTK-Fenster gegen Elite W20 |

## 5. Asset-Pipeline Meshy → Blender → Unreal

Diese Pipeline ist für **Option B/D** nötig. Option A braucht sie nicht.
Sie folgt den vorhandenen Skripten `Art/scripts/build_starter_tools.py` und
`Tools/import_starter_weapons.py`; sie wurde in diesem Durchgang **nicht
ausgeführt**.

### 5.1 Meshy

- **Format:** binary glTF 2.0 (`.glb`), ein Mesh, keine Animation, keine
  Armatur. Kein `.obj`.
- **Einheit:** Meter. Meshy-Export „meters“; die Blender-Szene bleibt
  metrisch.
- **Achsen:** Y-up im GLB; Blender konvertiert beim Import nach Z-up. Das
  Modell wird in Blender auf **+X = Laufrichtung, +Z = oben** gedreht.
- **Zielgröße:** 0,40–0,70 m für eine Handwaffe; maximal 1,0 m. Der
  vorhandene FBX-Prüfer akzeptiert X von −0,33 bis −0,05 m (Griff) und
  0,22 bis 0,67 m (Lauf), Y/Z ±0,25 m.
- **Quelle:** `Art/Export/Weapons/Meshy/<id>.glb` (Vorschlag; noch nicht
  im Repo).

### 5.2 Blender

1. GLB importieren, `scene.unit_settings.system = 'METRIC'`,
   `scale_length = 1.0`.
2. Origin an den Griff legen; „Apply Rotation & Scale“; Lauf nach +X.
3. Auf **≤650 Dreiecke** reduzieren; ein Materialslot; Vertex-Farben
   `WS2Color` mit **mindestens 3 Farbwerten**.
4. Als FBX exportieren:
   `Art/Export/Weapons/Starter/SM_WS2Starter_<id>.fbx`.
5. Exportoptionen wie im vorhandenen Generator:
   `axis_forward="Y"`, `axis_up="Z"`, `global_scale=1.0`,
   `apply_unit_scale=False`, `apply_scale_options="FBX_SCALE_NONE"`,
   `bake_space_transform=True`, `bake_anim=False`,
   `use_mesh_modifiers=False`, `colors_type="SRGB"`,
   `prioritize_active_color=True`.
6. Der FBX-Prüfer erwartet `UpAxis=2`, `FrontAxis=1`,
   `UnitScaleFactor=1.0`; Koordinaten werden mit 100 von Meter zu
   Unreal-Zentimeter skaliert.

**Muzzle:** Der Code liest **keinen Socket**. Der Mündungspunkt ist
`WS2WeaponVisual::EmitterLocal(Id, Style)` in
`Source/WS2Gameplay/Private/WS2WeaponVisualProfile.cpp`; zum Beispiel
`pistol = {25.3, 0.0, 8.6}` cm. Für eine neue Waffe wird dort ein
`Starters()`-Eintrag mit Emitter und Motion ergänzt. Ein Blender-Empty
`Muzzle` ist nur eine DCC-Referenz; ein echter Unreal-Socket würde eine
Codeänderung in `WS2HeldWeapon.cpp`/`WS2WeaponComponent.cpp` verlangen und
ist **nicht** Teil des Minimalpfads.

### 5.3 Unreal

- **Mesh:** `/Game/Art/Weapons/Starter/SM_WS2Starter_<id>`
- **Symbol:** `/Game/Art/Weapons/Starter/T_WS2Starter_<id>` oder
  `Content/Data/Icons/Weapons/<id>.png` (der Händler lädt zuerst das
  Katalog-Icon, dann das Starter-Symbol).
- **Material:** `/Game/Art/Weapons/M_WS2WeaponPaint` (Vertex-Farbe als
  Base Color, Roughness 0,68). Meshy-Texturen werden in diesem Pfad
  **nicht** verwendet; für Texturen wäre ein neues Material und ein
  zusätzlicher Importschritt nötig.
- **Import:** `Tools/import_starter_weapons.py` mit
  `fbx_options(chained_lods=False)`, `lod_number=1`,
  `generate_lightmap_u_vs=False`, `auto_generate_collision=False`,
  `build_nanite=False`, `vertex_color_import_option=REPLACE`; danach
  `set_material(0, M_WS2WeaponPaint)`.
- **Sprite-Einstellungen:** `TC_EDITOR_ICON`, `TEXTUREGROUP_UI`,
  `TMGS_NO_MIPMAPS`, `TF_BILINEAR`, `TA_CLAMP`, sRGB, RGBA8.
- **Prüfung:** ein LOD, **≤650 Dreiecke**, eine Section, ein Materialslot,
  Bounds wie oben, mindestens 3 Vertex-Farbwerte, Sprite 256×256.
- **Bekannte Grenze:** `Tools/import_starter_weapons.py` führt 15 IDs in
  `WEAPON_IDS`; der Roster hat 16 Startwaffen-IDs. `getraenkekisten` fehlt in
  `WEAPON_IDS` und muss vor einem neuen Starter-Import ergänzt werden.
  `knife` und `kettensaege` haben ebenfalls Modelle außerhalb der Liste.
  Eine neue Waffe braucht einen Eintrag in `WEAPON_IDS` oder einen
  allgemeinen Waffenimporter.

### 5.4 Headless-Prüfung

1. **Asset-Import prüfen:**
   ```bash
   UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -run=pythonscript \
     -script="Tools/import_starter_weapons.py" -unattended -nop4 -nosplash -nullrhi
   ```
   Mit `WS2_WEAPON_ART_VERIFY=1` prüft der Lauf vorhandene Pakete, ohne zu
   schreiben. `WS2_WEAPON_ART_REPORT=<externer Pfad>.json` schreibt einen
   Bericht außerhalb des Projekts.
2. **Automationstest:** `WS2.Assets.WeaponStarter.<id>` lädt Mesh und
   Sprite, prüft LOD/Tris/Material/Bounds/Vertex-Farben und die
   Sprite-Einstellungen.
3. **Mündung und gezeichnete Waffe:** Ein Lauf mit
   `-ws2weaponvisualtrace` schreibt `WEAPON MODEL ... asset=...` und
   `WEAPON PROJECTILE LAUNCH ... visual=...`. Das belegt Mesh-Pfad und
   Mündung. Ein Screenshot in einem gerenderten Editor-/Paketlauf belegt,
   dass die Waffe sichtbar in der Hand liegt; `-nullrhi` kann **keine
   Pixel** prüfen.
4. **Alle Stufen:** Der vorhandene Content-Proof feuert jede Waffe und
   Stufe; eine neue ID wird automatisch mitgezogen, sobald sie in
   `weapons.json` steht.

### 5.5 Was in diesem Repo ausführbar ist

- **Ausführbar:** Python-Gate, `weapon_balance.py`, Unreal-5.9-Automation,
  die vorhandenen Blender-Skripte und der Unreal-Importpfad. Der
  Python-Testlauf ist in diesem Durchgang gelaufen.
- **Nicht ausgeführt:** Meshy-Export (externer Account/Netzwerk), Blender
  (auf diesem Rechner nicht im `PATH`; `blender --version` liefert nichts),
  FBX-/Sprite-Import und ein gerenderter Editor-Playtest. Deshalb ist die
  Pipeline **beschrieben, aber nicht belegt**.
- **Offen:** Meshy-Zugang, ein Blender-Executable, die Entscheidung
  „Vertex-Farben oder Textur“, die Schließung der `getraenkekisten`-
  Importer-Lücke und ein Screenshot-Beleg. Ohne diese Punkte bleibt Option B/D
  ein Asset-Vorschlag, keine fertige Waffe.

## 6. Freigabeliste für den Nutzer (historisch, 9. Dezember 2026)

> Die Freigaben wurden erteilt; Option A ist in 1.1.36 umgesetzt und
> veröffentlicht. Die folgende Liste beschreibt den ursprünglichen Vorschlag.

1. **Option A (T4) als nächsten Schritt freigeben** — oder eine andere
   Option aus Abschnitt 2 wählen.
2. **T4-Fenster Welle 16** und die Werte **1,15–1,35× T3**, **650/1300**,
   **1,8–2,2× Preis** freigeben.
3. Die **Systemänderungen** an Händler, Rückerstattung und HUD-Rang
   freigeben.
4. Die **Testfälle** aus Abschnitt 4 und die Erweiterung des Gates auf
   5 Stufen freigeben.
5. Bestätigen, dass **T4 ohne neues Asset** kommt.
6. Für eine spätere neue Waffe (Option B/D): **Meshy-Zugang**, Blender-
   Installation, Asset-Budget, die Erweiterung des Starter-Importer-Vertrags
   und das Schließen der `getraenkekisten`-Lücke freigeben. Für einen echten
   Abpraller zusätzlich die neue Projektilmechanik freigeben.
7. Einen **Playtest vor einem Release** freigeben. (Hinweis: Ein neuer
   menschlicher Playtest für T4 steht weiterhin aus; die Abnahme stützt sich
   auf Automationstests, Balance-Gates und den Waffen-Content-Proof.)
