# Späte Nahkampf-Horden – 1.1.32 (Windows und Android)

Stand 16. Dezember 2026. 1.1.32 baut auf 1.1.31 auf und ändert nur die späten
Wellen ab Welle 13. Die veröffentlichten 1.1.31-Pakete bleiben unverändert.

## Was neu ist

- **Späte Horden ab Welle 13.** Horden-Typen mit Basis-HP <= 100 erhalten ab
  Welle 13 zusätzlich +5 % HP je Welle (Welle 13: +5 %, Welle 20: +40 %).
  Schwere Einzelziele (Panzer 120, Elite-Wache 145, Kolosswache 140) bleiben
  auf der bisherigen Kurve. Basis-HP, Waffenwerte, Spawn-Gewichte und die
  Wellen 1–12 sind unverändert.
- **Beschworene Splitterlinge.** Ab Welle 13 nutzen sie Wellen-HP und
  Wellen-Schaden. In Welle 1–12 bleiben sie bei 18 HP und Schaden 1,0.
- **Build-Kollision behoben.** Zwei anonyme Konstanten in den Settings-Dateien
  heißen jetzt eindeutig; der Unity-Build kompiliert sauber.
- **Erhalten aus 1.1.31.** Schadenszahlen über Gegnern (normal weiß, Krit gelb,
  schwarze Kontur), 22 % weniger Waffenschaden (×0,78), mehr Gegner-HP,
  deutlich weniger Fernkampf, größere Nahkampf-Horden, bereinigtes Titelmenü,
  hellere Böden und Android-Startfix.

## Messung (finale Proof-Läufe, 16. Dezember 2026)

| Lauf | Held | Strategie | Seed | Ergebnis | HP am Ende | Zeit s |
|---|---|---|---:|---|---:|---:|
| `final_v1132_20261216/r_bollwerk_81201` | Bollwerk | ranged | 81201 | victory W20, 3502 Kills, Level 22 | 357,60/368,20 | 1095,35 |
| `final_v1132_20261216/s_petra_2026` | Petra | melee | 2026 | victory W20, 4769 Kills, Level 26 | 371,12/371,12 | 983,20 |

- **Zusammensetzung:** 5730 Roster-Picks, davon 5658 Nahkampf (98,74 %),
  68 Support (1,19 %) und 4 Fernkampf (0,070 %); höchster Fernkampfanteil
  einer Welle 0,42 % (W7), W20 mit 0/158. Der Roster-HP-Pool steigt von
  999.464 (1.1.31) auf 1.146.515,5.
- **Fernkampf:** 3498 normale Kills, Ø 6,45 Treffer, Ø TTK 3,86 s, 3,7 %
  1-Treffer-Kills. Block 15–19: 6,13 Treffer / 2,92 s / 4,1 % (1.1.31: 5,41 /
  2,29 s / 5,6 %). W20: 5,52 Treffer / 1,61 s / 2,2 % (1.1.31: 4,46 / 1,45 s /
  6,9 %).
- **Nahkampf:** 4765 normale Kills, Ø 5,02 Treffer, Ø TTK 2,05 s, 3,8 %
  1-Treffer-Kills. Block 15–19: 4,71 Treffer / 1,30 s / 4,2 % (1.1.31: 4,04 /
  0,88 s / 8,7 %). W20: 3,78 Treffer / 0,28 s / 9,3 % bei nur 54 Kills in
  30,4 s (kurzer Bosskampf mit +92-%-Schadensbuild); die W20-Einzel-TTK ist
  deshalb schwach belastbar, der 1-Treffer-Anteil liegt unter 10 %.
- **Splitterlinge:** Ranged 1,36 → 2,67 Treffer; 1-Treffer-Anteil 70–84 % →
  32,6 % (14 von 43 in W9–12 mit 18 HP). Ab Welle 13 skaliert.
- **Waffen:** Ranged 1.103.462 Waffenschaden bei 603.745,9 Gegner-Kill-HP
  (182,8 %, 99,2 % Kills mit Waffen-Credit); Melee 1.244.714 bei 884.336,0
  (140,8 %, 97,8 %). Höchste Einzelwaffe 27,7 % (Schienenkanone) bzw. 27,6 %
  (Nunchaku); kein Einzelwaffen-Durchlauf.
- **Schaden genommen:** Ranged 3402,15 (1.1.31: 3277,19), Melee 8231,84
  (1.1.31: 7973,13). Beide Läufe gewinnen Welle 20.

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.32.zip` | 454.222.809 | `3945873FCEE41D882582345C294742057559169DF393D177A87A603B8E4859D9` |
| `WiesbadenSurvivors2-1.1.32-debug-symbols.zip` | 75.175.975 | `908625D14557762BFE2FFD592D26C7FF1F60D788CAD08E3529D3529F6126AFD3` |
| `WiesbadenSurvivors2-1.1.32-engine-extras.zip` | 21.828.121 | `DC446AA3B341B8D96EBC652F586C4E40ABAA23E8FAA6E21912A1D809E5046955` |
| `WiesbadenSurvivors2-1.1.32.sha256` | 319 | `5B4CADF23DF68785AF80A1F7B5AFC6AE0D4A7D7B095D4417012A4C02E4E7E8F7` |
| `WiesbadenSurvivors2-1.1.32-Android-arm64.apk` | 297.284.411 | `29DADDDD9A8805A9AC57796D58EFBD0A0B6FA05C79010FC12C226918F718C5CF` |

Android: Versionscode 49, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.32-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.32-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei. Die Veröffentlichung ist mit Tag `v1.1.32`
auf GitHub erfolgt und über die API geprüft (7 Assets, Größe und SHA-256).

## Bekannte Grenzen

- Der Melee-W20-Lauf hat nur 54 Kills in 30,4 s; die W20-Einzel-TTK ist
  schwach belastbar. Die robuste Spätphase ist Block 15–19.
- Die Balance ist mit Proof-Bots (fester Seed, feste Strategie) gemessen, kein
  menschlicher Spieltest.
- Android ist für 1.1.32 nicht auf einem Gerät geprüft; kein Test über zwei
  echte Netze in diesem Lauf.
