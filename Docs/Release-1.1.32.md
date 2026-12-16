# Späte Nahkampf-Horden – 1.1.32 (Windows und Android)

Stand 16. Dezember 2026. 1.1.32 baut auf dem veröffentlichten 1.1.31 auf.
Geändert wird nur die späte Gegner-HP ab Welle 13; Waffen, Basis-HP,
Spawn-Gewichte und die Wellen 1–12 bleiben unverändert. Details und Messläufe
stehen in [Combat-Balancing-2026-12-16.md](Combat-Balancing-2026-12-16.md).

## Änderung

- **Späte Horden-HP.** `WS2WaveCadence.cpp` führt `EnemyHealthScaleFor` und
  `IsLateHordeWave` ein. Horden-Typen mit Basis-HP <= 100 erhalten ab Welle 13
  zusätzlich +5 % HP je Welle (Welle 20: +40 %). Panzer, Elite-Wache und
  Kolosswache bleiben auf der Basiskurve. `WS2WaveDirector.cpp` nutzt die
  Funktion für Spawn und Roster-Trace.
- **Splitterlinge.** Beschworene `shardling` nutzen ab Welle 13 Wellen-HP und
  Wellen-Schaden; in Welle 1–12 bleiben sie bei 18 HP / Schaden 1,0.
  Boss-Adds bleiben unskaliert.
- **Build-Kollision.** Anonyme Konstanten in `WS2ImpactMotionSettings.cpp` und
  `WS2EffectDensitySettings.cpp` umbenannt (C2374/C2086 im Unity-Build).
- **Tests/Check.** `WS2WaveEntryTest.cpp` prüft die Spät-Horden-Stufe und die
  unveränderte schwere Kurve; `Tools/check_wave_balance.py` bildet die Stufe
  nach.

## Verworfene Zwischenstände

| Versuch | Änderung | Messung | Grund |
|---|---|---|---|
| tune1 | `HealthPerWave` 0,35 + Basis-HP-Shifts | Ranged verliert W5; Melee gewinnt W20 | Frühphase zu hart |
| tune2 | Spät-Horden +5 %/Welle, Splitterlinge ab W9 skaliert | Ranged verliert W10; Melee gewinnt W20 | W9/10-Splitterlinge 18 → 60 HP |
| tune4 | Boss-Adds ab W13 voll skaliert | Ranged verliert W20 (1802 s) | Bosskampf blockiert |
| tune5 | Boss-Adds mit 35 % Skalierungsanteil | Melee bleibt >500 s in W20-Bossphase 1 | Schild-Adds blockieren |
| tune6 | Spät-Horden +7 %/Welle | Ranged verliert W13 | zu hart ab W13 |
| Endstand | +5 %/Welle, Splitterlinge ab W13, Boss-Adds unskaliert | beide Proof-Läufe gewinnen W20 | übernommen |

## Messung finale Proof-Läufe (16. Dezember 2026)

| Lauf | Held | Strategie | Seed | Ergebnis | Kills | Level | HP Ende | Zeit s |
|---|---|---|---:|---|---:|---:|---:|---:|
| `r_bollwerk_81201` | Bollwerk | ranged | 81201 | victory W20 | 3498 + 4 Bosse | 22 | 357,60/368,20 | 1095,35 |
| `s_petra_2026` | Petra | melee | 2026 | victory W20 | 4765 + 4 Bosse | 26 | 371,12/371,12 | 983,20 |

- Roster beider Läufe: 5730 Picks, 5658 Nahkampf (98,74 %), 68 Support
  (1,19 %), 4 Fernkampf (0,070 %); Maximum pro Welle 0,42 % (W7); W20 0/158.
  Roster-HP-Pool 1.146.515,5.
- Ranged: 3498 Kills, Ø 6,45 Treffer, Ø TTK 3,86 s, 3,7 % 1-Treffer.
  Block 15–19: 6,13 / 2,92 s / 4,1 %. W20: 5,52 / 1,61 s / 2,2 %.
- Melee: 4765 Kills, Ø 5,02 Treffer, Ø TTK 2,05 s, 3,8 % 1-Treffer.
  Block 15–19: 4,71 / 1,30 s / 4,2 %. W20: 3,78 / 0,28 s / 9,3 % (n=54,
  30,4 s; schwach belastbar).
- Splitterlinge Ranged: 1,36 → 2,67 Treffer, 1-Treffer 70–84 % → 32,6 %
  (14/43 aus W9–12 mit 18 HP).
- Waffen: Ranged 1.103.462 Schaden / 603.745,9 Kill-HP (182,8 %, 3469/3498
  Kills mit Waffen-Credit); Melee 1.244.714 / 884.336,0 (140,8 %, 4660/4765).
  Top-Anteile Ranged: Schienenkanone 27,7 %, Noten-Sturm 25,6 %; Melee:
  Nunchaku 27,6 %, Kettensäge 23,1 %, Vorschlaghammer 18,4 %.
- Schaden genommen: Ranged 3402,15; Melee 8231,84.

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.32.zip` | 454222809 | `3945873FCEE41D882582345C294742057559169DF393D177A87A603B8E4859D9` |
| `WiesbadenSurvivors2-1.1.32-debug-symbols.zip` | 75175975 | `908625D14557762BFE2FFD592D26C7FF1F60D788CAD08E3529D3529F6126AFD3` |
| `WiesbadenSurvivors2-1.1.32-engine-extras.zip` | 21828121 | `DC446AA3B341B8D96EBC652F586C4E40ABAA23E8FAA6E21912A1D809E5046955` |
| `WiesbadenSurvivors2-1.1.32.sha256` | 319 | `5B4CADF23DF68785AF80A1F7B5AFC6AE0D4A7D7B095D4417012A4C02E4E7E8F7` |
| `WiesbadenSurvivors2-1.1.32-Android-arm64.apk` | 297.284.411 | `29DADDDD9A8805A9AC57796D58EFBD0A0B6FA05C79010FC12C226918F718C5CF` |

Android: Versionscode 49, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/playtest_horde_20261216/build_final_stdout.log`),
  `WS2.Combat.WaveEntry.RimBeats`: **Result={Success}**
  (`Build/playtest_horde_20261216/final_v1132_20261216/waveentry_test.log`).
- `Tools/check_wave_balance.py`: Exit 0 (`Build/playtest_horde_20261216/final_balance.md`);
  W20 Schlurfer 9,83 s, Juggernaut 28,16 s, Basis-Kurve W20 6,24×.
- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3`, `BUILD SUCCESSFUL`
  (`Build/release_all_1.1.32_local.log`), Ausgabe
  `Dist/Release-1.1.32/Windows/WiesbadenSurvivors2.exe`.
- Windows-Paket: `--verify` bestanden (`Build/package_verify_1.1.32.log`),
  33 Dateien im Staging, 24 im Hauptarchiv, 3 Debug, 6 Engine-Extras;
  `.sha256` stimmt mit den drei Archiven überein.
- Android-Build: `Android package verified`, `BUILD SUCCESSFUL`
  (`D:/WS2-Android-1.1.32/android-build.log`), APK 297.284.411 Bytes,
  SHA-256 `29DADDDD9A8805A9AC57796D58EFBD0A0B6FA05C79010FC12C226918F718C5CF`,
  Versionscode 49, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36;
  nicht auf einem Gerät geprüft.
- Update-Simulation 1.1.31 → 1.1.32: bestanden
  (`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.32 (not published)` in
  `Build/release_all_1.1.32_local.log`).
- `Tools/package_windows_release.py --check-docs`: `DOC_ARTIFACTS_OK`.
- Veröffentlichung: `RELEASE_ALL_OK v1.1.32 published and verified (7 assets)`
  (`Build/release_all_1.1.32_publish.log`, Exit 0); Release-URL
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.32 ;
  sieben Assets über die API geprüft, Größe und SHA-256 stimmen mit den lokalen
  Dateien überein (Windows, Android, Debug-Symbole, Engine-Extras, Prüfsummen).

## Bekannte Grenzen

- Der Melee-W20-Lauf hat nur 54 Kills in 30,4 s; die W20-Einzel-TTK ist
  schwach belastbar. Block 15–19 ist die robuste Spätphase.
- Proof-Bots mit festem Seed und fester Strategie, kein menschlicher Spieltest.
- Android nicht auf einem Gerät geprüft; kein Test über zwei echte Netze in
  diesem Lauf.
