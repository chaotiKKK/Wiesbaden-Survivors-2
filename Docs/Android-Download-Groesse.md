# Android-Download: Groesse, Messung und Budget (Stand Rang 5, 20. Dezember 2026)

## Nachtrag 24. Dezember 2026: Release 1.1.66 (lokal gebaut)

Die 1.1.66-APK aus dem lokalen Release-Lauf (`C:/WS2-Android-1.1.66`) misst
232.591.059 Bytes (232,6 MB) und liegt damit 52.408.941 Bytes unter dem Budget
von 285.000.000 Bytes. Gegenüber 1.1.65 (232.587.499 Bytes) sind das +3.560
Bytes; die neue Frame-/Haptik-Aufzeichnung ist im Shipping-Build enthalten,
aber standardmäßig aus. Die eingebetteten Spieldaten messen 151.302.100
Bytes. Die 1.1.66-APK hat Versionscode 83; die Veröffentlichung und der
ARM64-Gerätecheck mit dieser finalen APK stehen aus, weil das Poco F7 Pro die
Verbindung verlor. Der Praxislauf mit dem Shipping-Kandidaten (232.591.535
Bytes, mit sechs Screenshots während des Gefechts und Touch-Tippserien) ist in
`Docs/evidence/android-perf-20261224/INDEX.md` belegt; ein screenshotfreier
Messlauf und die finale Geräteabnahme stehen aus.

## Nachtrag 24. Dezember 2026: Release 1.1.65

Die finale 1.1.65-APK aus dem Release-Lauf (`C:/WS2-Android-1.1.65`) misst
232.587.499 Bytes (232,6 MB) und liegt damit 52.412.501 Bytes unter dem Budget
von 285.000.000 Bytes. Gegenüber 1.1.64 (230.021.319 Bytes) sind das
+2.566.180 Bytes durch das neue Meshy-Modell mit PBR-Texturen und die vier
Fluch-Symbole; die 1024er-Texturgrenze bleibt aktiv. Die eingebetteten
Spieldaten messen 151.302.083 Bytes. Die 1.1.65-APK hat Versionscode 82 und
bestand den ARM64-Gerätecheck auf dem Poco F7 Pro (`ANDROID_ARM64_ACCEPTANCE_OK`,
`Build/android_1.1.65_device/`).

## Nachtrag 24. Dezember 2026: Release 1.1.64

Die finale 1.1.64-APK aus dem Release-Lauf (`C:/WS2-Android-1.1.64`) misst
230.021.319 Bytes (230,0 MB) und liegt damit 54.978.681 Bytes unter dem Budget
von 285.000.000 Bytes. Gegenüber 1.1.63 (229.561.327 Bytes) sind das
+459.992 Bytes durch den GROXS-Umbau (neues Brillenmaterial, gelbes T-Shirt,
RAM-Schriftzug) und die übrigen Inhalte; die 1024er-Texturgrenze bleibt aktiv.
Die eingebetteten Spieldaten messen 148.738.566 Bytes. Die 1.1.64-APK hat
Versionscode 81 und bestand den ARM64-Gerätecheck auf dem Poco F7 Pro
(`ANDROID_ARM64_ACCEPTANCE_OK`, `Build/android_1.1.64_device/`).

## Nachtrag 24. Dezember 2026: Android-Texturgrenze 1024 (1.1.63)

Die Android-Texturgruppen sind im Android-Geraeteprofil auf hoechstens 1024
Pixel begrenzt (`Config/DefaultDeviceProfiles.ini`, `[Android DeviceProfile]`,
20 Gruppen; UI, Pixels2D, 8BitData, 16BitData und Bokeh bleiben unveraendert).
Die Regel gilt nur fuer den Android-Cook und die Android-Geraeteprofile; der
Windows-Cook und die Editor-Anzeige behalten die volle Quellaufloesung.

Gemessen mit `Tools/check_download_size.py` an zwei frischen lokalen Paketen
mit demselben Quellstand (24. Dezember 2026):

| Paket | Bytes | MB |
|---|---:|---:|
| vorher (`D:/WS2-Android-1.1.62-shrink-before`) | 262.035.439 | 262,04 |
| nachher (`D:/WS2-Android-1.1.62-shrink-after2`) | 229.560.755 | 229,56 |
| Ersparnis | -32.474.684 | -32,47 (-12,4 %) |

Die finale 1.1.63-APK aus dem Release-Lauf (`C:/WS2-Android-1.1.63`) misst
229.561.327 Bytes und liegt damit 55.438.673 Bytes unter dem Budget von
285.000.000 Bytes; die 1.1.62-APK hatte 262.246.415 Bytes.

Die eingebetteten Spieldaten sinken von 180.825.785 auf 148.351.102 Bytes
(-32.474.683). Die groessten gemessenen Ordner-Rueckgaenge (gekochtes
UTOC-Inhalt, unkomprimierte Groesse): `Art/Arena/Warmerdamm` 9,97 -> 3,31 MB,
`Art/Invasion/Meshy` 24,72 -> 21,29 MB, `Art/Arena/OpenGround` 3,73 -> 1,25 MB,
`Art/Brandmauer/shield_automaton` 2,75 -> 0,90 MB,
`Art/Brandmauer/parliament_arena` 1,99 -> 0,49 MB,
`Art/Brandmauer/light_core` 2,20 -> 0,72 MB,
`Art/Arena/Innenstadt` 2,07 -> 0,93 MB, `Art/Arena/Kurpark` 2,03 -> 1,18 MB.
Unveraendert blieben unter anderem `Art/Audio/Music` (22,0 MB),
Shader-Code (10,8 MB), `Engine/Content/EngineMaterials` (7,8 MB) und
`Engine/Plugins/Interchange` (3,1 MB).

Zusaetzlich kompiliert `Source/WS2Gameplay/Private/WS2StageThreeAudio.cpp` mit
dem Android-Clang wieder: die Schleife mit sofortigem `break` wurde durch
einen einfachen Iterator-Aufruf ohne Verhaltensaenderung ersetzt.

Nicht angefasst wurden weitere Hebel, weil sie ohne Geraetepruefung ein
Laufzeit- oder Kompatibilitaetsrisiko waeren oder den PC veraendern wuerden:
`Engine/Content/SlateDebug/Fonts/LastResort.ttf` (5,4 MB, keine saubere
Projekt-Ausschlussregel), `Engine/Content/EngineMaterials` und
`Engine/Plugins/Interchange` (rund 11 MB, Engine-Laufzeitinhalt),
OpenGL ES 3.1 als Vulkan-Rueckfall, niedrigere Musik-BINKA-Qualitaet unter 40
(auch PC-betreffend), weitere Plugin-/Slate-Debug-Inhalte sowie ungenutzte
lose Dateien unter `Content/Data` (kein projektseitiger Datei-Ausschluss in den
Staging-Regeln; zusammen rund 1 MB). Das Android-APK enthaelt weiterhin keine
Proof-Marker oder Proof-Flags.

Rang 5 der Rangfolge ist umgesetzt: Die Android-APK sinkt von 323,3 MB auf
262,0 MB (Ziel etwa 265 MB). Gemessen mit `Tools/check_download_size.py` an der
veroeffentlichten 1.1.54-APK (`Dist/WiesbadenSurvivors2-1.1.54-Android-arm64.apk`,
323.310.655 Bytes, SHA-256 `C6E1668A…E10247`) und am lokalen Rang-5-Bau
`C:/WS2-Android-1.1.54-rank5-final/WiesbadenSurvivors2-Android-arm64.apk`
(262.033.727 Bytes, SHA-256
`e0650ca79bfa3897d734621c9a9d04a0eaeac6f1215c1d061b1ece42faa3c5bf`).
Der lokale Bau traegt Version 1.1.54 / Versionscode 71, ABI arm64-v8a,
Signatur v2 mit dem gepinnten Zertifikat `34ee8756…a1c9` und
`main.obb.png` eingebettet; er ist **nicht veroeffentlicht**. `Dist` und Tag
`v1.1.54` sind unveraendert.

## Ergebnis

| Paket | Bytes | MB | Delta |
|---|---:|---:|---:|
| APK 1.1.54 veroeffentlicht | 323.310.655 | 323,3 | Basis |
| APK Rang 5 lokal | 262.033.727 | 262,0 | -61.276.928 (-19,0 %) |

Das Ziel „etwa 265 MB“ ist erreicht (2,97 MB darunter). Die Zahlen sind aus dem
Paket gelesen, nicht geschaetzt.

## Womit die 262,0 MB ankommen

| Teil | Bytes | MB | Hinweis |
|---|---:|---:|---|
| `assets/main.obb.png` (Spieldaten) | 180.825.206 | 180,8 | in der APK unkomprimiert gespeichert |
| `lib/arm64-v8a/libUnreal.so` | 75.753.917 | 75,8 | unkomprimiert 195,0 MB, in der APK gepackt |
| `classes*.dex` | 4.081.635 | 4,1 | |
| `resources.arsc` + `res/` | 786.068 | 0,8 | |
| weitere `lib/*.so` | 455.632 | 0,5 | swappy, vkquality, psoservice |
| Rest | 26.085 | 0,0 | |

## Was in den Spieldaten steckt

| Ordner (gekocht) | vorher MB | nachher MB | Delta MB | Bemerkung |
|---|---:|---:|---:|---|
| `Art/Invasion/Meshy` | 63,4 | 24,7 | -38,7 | Normal- und Base-Maps der Figuren auf 1024 |
| `Art/Audio/Music` | 28,6 | 22,0 | -6,6 | BINKA-Qualitaet 40 statt 80, weiter unkomprimiert |
| `Art/Weapons/Fused` | 22,1 | 6,0 | -16,0 | 15 Waffen-Texturen auf 1024 |
| Shader-Code | 10,8 | 10,8 | 0,0 | unveraendert |
| `Art/Arena/Warmerdamm` | 10,0 | 10,0 | 0,0 | unveraendert |
| `Engine/Content/EngineMaterials` | 7,8 | 7,8 | 0,0 | u. a. `FastBlueNoise`, `New_LUT`; nicht angefasst |
| `Art/Weapons/Starter` | 4,1 | 4,1 | 0,0 | unveraendert |
| `Art/Arena/OpenGround` | 3,7 | 3,7 | 0,0 | unveraendert |
| `Engine/Plugins/Interchange` | 3,1 | 3,1 | 0,0 | Plugin-Inhalt; nicht angefasst |

In der `main.obb.png` liegen `WiesbadenSurvivors2-Android_ETC2.ucas`
(142.259.600 Bytes, vorher 203.524.304), `WiesbadenSurvivors2-Android_ETC2.pak`
(28.832.369), `Engine/Content/SlateDebug/Fonts/LastResort.ttf` (5.395.052),
`global.ucas` (3.776.320), die beiden `.utoc` (298.792 und 890),
`TessellationTable.bin` (259.568), `LastResort.tps` (930) und
`StagedBuild_WiesbadenSurvivors2.ini` (3).

Die direkten Asset-Einsparungen addieren sich auf 61,3 MB:

| Hebel | vorher Bytes | nachher Bytes | Delta Bytes |
|---|---:|---:|---:|
| 7 Meshy-Normal-Maps (`T_Normal`) | 34.792.379 | 9.447.681 | -25.344.698 |
| 9 Meshy-Base-Maps (`T_Base`) | 17.928.437 | 4.620.093 | -13.308.344 |
| 15 Fused-Texturen (`model_texture_0/1/2`) | 22.055.869 | 6.031.949 | -16.023.920 |
| 3 Musik-Titel | 28.605.292 | 22.024.609 | -6.580.683 |

## Umgesetzte Hebel

Getrackte Unreal-Assets wurden ueber `Tools/optimize_android_download.py`
innerhalb von `UnrealEditor-Cmd` gesetzt und gespeichert. Die Quellen und
PNG-Dateien bleiben unveraendert; der Cook baut die Karten kleiner.

1. **Meshy-Normal-Maps auf 1024.** Alle sieben vorhandenen `T_Normal`-Assets
   (`Jasmin`, `Leonidas`, `Sebastian`, `scharfschuetze`, `Sylvia`, `marleen`,
   `oe`) haben `max_texture_size=1024` statt Plattform-Maximum (Quelle 2048).
   Gemessen: 34,8 → 9,4 MB, **-25,3 MB**.
2. **Meshy-Base-Maps auf 1024.** Alle neun `T_Base`-Assets (`David`, `Jasmin`,
   `Leonidas`, `Sebastian`, `Sylvia`, `Ulrike`, `marleen`, `oe`,
   `scharfschuetze`) haben `max_texture_size=1024`. Ein erster Cook nur mit
   Normal-Maps, Fused-Texturen und Musik endete bei 275.347.643 Bytes
   (275,3 MB) und lag damit noch 10,3 MB ueber dem Ziel; die Base-Maps
   schliessen diese Luecke. Gemessen: 17,9 → 4,6 MB, **-13,3 MB**.
3. **Fused-Waffen-Texturen auf 1024.** Alle 15 Texturen der fuenf Waffen
   (`ThermoschockDarts`, `Glutpfeile`, `Frostpfeile`, `Gewitterstrahl`,
   `Eisschrot`; je `model_texture_0`, `_1`, `_2`) haben
   `max_texture_size=1024`. Gemessen: 22,1 → 6,0 MB, **-16,0 MB**.
4. **Musik mit BINKA-Qualitaet 40.** Die drei Titel
   (`SW_WS2Title_SteelAndNerve`, `SW_WS2Arena_LaserLikeTieFighter`,
   `SW_WS2Arena_LaserLikeTieFighterAlt`) wurden von `compression_quality=80`
   auf `40` gesetzt (`ProjectDefined`, im Cook als BINKA aufgeloest). Der
   Cook loggt `... mit BINKA mit der Qualitaet 40` und 6.375 KB, 7.864 KB sowie
   7.280 KB Ausgabe. Gemessen: 28,6 → 22,0 MB, **-6,6 MB**. Die Hoerbarkeit
   am Geraet ist noch offen.
5. **Engine-Ballast bewusst nicht angefasst.** `Engine/Plugins/Interchange`
   (3,1 MB), `EngineMaterials` mit `FastBlueNoise`/`New_LUT` (7,8 MB) und
   `LastResort.ttf` (5,4 MB) bleiben im Paket. Ein Ausschluss waere weitere
   rund 13 MB, ist aber ohne Geraetepruefung ein Laufzeitrisiko; das Ziel war
   ohne ihn erreichbar.

## Werkzeuge und Reproduktion

- `Tools/android_download_plan.py` haelt den Plan deklarativ fest: 31 Texturen
  (9 Base + 7 Normal + 15 Fused, jeweils max. 1024) und 3 Musik-Titel
  (BINKA-Qualitaet 40). `Tools/test_android_download_plan.py` prueft den Plan
  mit **4 Tests** (inklusive Existenz aller 34 Assets). Der Verhaltenstest
  `test_second_optimizer_run_changes_nothing` fuehrt den Optimizer zweimal mit
  einem Unreal-Stub aus: Lauf 1 aendert und speichert 34 Assets, Lauf 2 hat
  `changed=0`, `saved=0` und exakt dieselben Datei-mtimes. Ersatz fuer den
  frueheren Quelltext-Regex.
- `Tools/test_download_size.py` hat **10 Tests**, darunter die echten
  Budgetaufrufe: 1.1.48, 1.1.52, 1.1.53 und 1.1.54 liefern 350.000.000 /
  335.000.000 Bytes, 1.1.55 liefert 285.000.000 / 275.000.000 Bytes.
- `Tools/optimize_android_download.py` setzt den Plan in Unreal um, speichert
  nur tatsaechlich geaenderte Assets (ein zweiter Lauf laesst Dateien und
  Content-mtimes unberuehrt) und schreibt einen JSON-Bericht mit
  Vorher/Nachher-Werten. Bei fehlendem Asset, falschem Typ oder nicht
  gespeicherter Eigenschaft bricht es mit Fehler ab.
- `Tools/check_download_size.py` bevorzugt bei `--android-dir` jetzt die APK im
  lokalen Ausgabeverzeichnis auch dann, wenn `Dist` eine veroeffentlichte APK
  derselben Version enthaelt (`test_android_dir_wins_over_a_published_apk_of_the_same_version`).

Befehle (Git Bash; der UE-Python-Aufruf braucht einen absoluten Skriptpfad,
weil Unreal relative Pfade zum Engine-Binary-Ordner aufloest):

```bash
WS2_ANDROID_OPT_REPORT="D:/WS2-FamilyFriendsBeta-1.1.23/Build/rank5-android-size/asset_optimization.json" \
D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe \
  D:/WS2-FamilyFriendsBeta-1.1.23/WiesbadenSurvivors2.uproject \
  -unattended -nop4 -nosplash -NoLiveCoding -stdout -FullStdOutLogOutput \
  -ExecutePythonScript="D:/WS2-FamilyFriendsBeta-1.1.23/Tools/optimize_android_download.py"

python Tools/package_android.py --out C:/WS2-Android-1.1.54-rank5-final \
  --ue-root D:/Epic-Unreal/UE_5.9 --zen-cache C:/WS2-Android-Zen-1.1.51
python Tools/check_download_size.py \
  --android-dir C:/WS2-Android-1.1.54-rank5-final \
  --json-out Build/rank5-android-size/download_size_final.json --top 20
```

Belege (gitignoriertes `Build/`):
`Build/rank5-android-size/asset_optimization.json` (Endstand: 31 Texturen,
3 Musik-Titel, 0 Fehler; letzter Lauf aendert die 9 Base-Maps),
`asset_optimization_pass1.json` (erster Lauf: 22 Texturen gesetzt; die Musik
wurde wegen einer zu engen Typ-Pruefung fuer `ProjectDefined` noch als Fehler
verworfen und im zweiten Lauf nachgeholt),
`asset_optimization_pass2.json` (Musik 80 → 40, 3 geaendert),
`asset_optimization_ue.log`, `download_size_final.json` (262.033.727 Bytes),
`download_size_pass1.json` (275.347.643 Bytes), `package_final_stdout.log`
(BuildCookRun `PASS`, `Android package verified`) und `package_stdout.log`
(erster Lauf). Ein Wiederholungslauf mit `asset_optimization_rerun.json`
bestaetigt `changed=0`, unveraenderte Content-mtimes und einen weiter
passenden Build-Fingerprint (`Build/rank5-android-size/fingerprint_check.log`).
Der Build nutzt `Saved/StagedBuilds/Android_ETC2` und `C:/WS2-Android-Zen-1.1.51`.
Ein direkter Aufruf der Budgetfunktion fuer 1.1.48, 1.1.52, 1.1.53, 1.1.54 und
1.1.55 ist in `Build/rank5-android-size/budget_matrix.log` festgehalten.

## Budget-Regel

- `Tools/check_download_size.py` prueft die APK gegen **285.000.000 Bytes**
  (Warnung ab 275.000.000). Der Rang-5-Bau hat 262.033.727 Bytes und damit
  **22.966.273 Bytes (23,0 MB) Luft** bis zum Budget; ab 12.966.273 Bytes
  (13,0 MB) Zuwachs greift die Warnung.
- `Tools/check_android_release.py` bricht mit `ANDROID_ARTIFACT_FAILED` ab, wenn
  die APK ueber dem Budget liegt. `Tools/release_all.py` faehrt den Bericht nach
  dem Paketieren als Schritt `download size` und bricht vor Upload und
  Simulation ab, wenn er scheitert.
- Budget absichtlich aendern: `APK_BUDGET_BYTES` in `Tools/check_download_size.py`.
  Fuer einen einmaligen Lauf: `--max-apk-mb <n>`.
- Alle veroeffentlichten Versionen bis einschliesslich 1.1.54 bleiben ueber
  `LEGACY_BUDGET` / `LEGACY_LAST_VERSION` bei 350.000.000 / 335.000.000 Bytes,
  damit ihre unveraenderlichen Pakete weiter mit ihrem historischen Budget
  pruefbar sind. Neue Versionen (ab 1.1.55) und lokale Bauten (`--android-dir`)
  nutzen 285.000.000 / 275.000.000; der Rang-5-Bau wurde mit 285.000.000
  gemessen.

## Offen und Grenzen

- **Hoerbare Abnahme:** BINKA-Qualitaet 40 ist am Telefon noch nicht gehoert
  (Q40). Haptik mit `USAGE_GAME` und der LAN-Koop mit Windows-Gast sind am
  Telefon belegt (`Docs/evidence/phone-abnahme-20261221/INDEX.md`).
- **Sichtpruefung:** die Figuren-Texturen (9 Meshy-Base, 7 Meshy-Normal) und
  die Fused-Texturen von `Gewitterstrahl` und `Eisschrot` (6) wurden am
  21. Dezember 2026 auf dem Poco F7 Pro gesichtet. Die drei Fused-Dart-Modelle
  (`ThermoschockDarts`, `Glutpfeile`, `Frostpfeile`) werden waehrend des
  44-ms-Wurfs ausgeblendet; ihre gehaltenen Modell-Shots (`fused-held-*`)
  wurden mit dem installierten Layout-Fix-APK am 22. Dezember 2026 nachgeholt
  (5 Shots, `shots_requested=70 shots_verified=70`, 0 fehlend;
  `Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`).
  Status und offene Punkte stehen an der einen Stelle
  `Docs/evidence/phone-abnahme-20261221/INDEX.md` unter
  `Offene Punkte (Stand 23. Dezember 2026)`; Layout-Fix-Nachweis am Telefon,
  Reset und finaler Kaltstart:
  `Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`. Alle 31
  Texturen bleiben auf 1024.
- **Geraetepruefung:** Android-Geraeteabnahme (Rang 2) und Testrunde mit
  Menschen (Rang 1) bleiben extern offen. Die Rang-9-Telefonabnahme mit dem
  Branch-Build 1.1.54 ist am 21. Dezember 2026 durchgefuehrt
  (`ANDROID_ARM64_ACCEPTANCE_OK`, Update 1.1.53->1.1.54 per adb inkl.
  Datenpruefung, 30-min-Dauerlauf, 12 Screenshots (3 Skript, 9 eigene)); Lauf 2
  mit gehaertetem FPS-Gate (Historie) und Lauf 3 mit dem finalen Skript (kein
  `gfxinfo`-Fallback) ebenfalls `ANDROID_ARM64_ACCEPTANCE_OK` (Exit 0, alle 13
  Checks `true`, `errors=[]`, 167 von 181 Proben aus fortgeschriebener
  `Perf.json`, 0 Proben aus `gfxinfo`, je 9 Screenshots in `run2_gehaertet/`
  und `run3_final/`, zusammen 30; Belege in
  `Docs/evidence/android-device-20261221/INDEX.md`); Rang 10 ist am
  veroeffentlichten GitHub-Release live abgeglichen.
- **Branch-APK mit Layout-Fixes:** `C:/WS2-Android-1.1.54-layoutfix-20261222/`
  `WiesbadenSurvivors2-Android-arm64.apk`, 262.242.935 Bytes, 22,8 MB unter
  dem 285-MB-Budget, Version 1.1.54 / Code 71, SHA-256 `59a5e33f…da2d`,
  nicht veroeffentlicht, am 22. Dezember 2026 auf dem Poco installiert und mit
  den vier Layout-Fixes belegt
  (`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`).
  Vorgaenger `C:/WS2-Android-1.1.54-mobilefix4/` (262.074.559 Bytes) ist
  ueberholt.
- **Fingerprint-Grenze:** `check_android_release.py --version 1.1.54` und
  `check_release_workflow.py` scheitern am Fingerprint des veroeffentlichten
  1.1.54-Pakets, weil der Branch Content/Quellen aendert, ohne Version oder
  `Dist` zu ueberschreiben. Das ist in `HANDOFF.md` praezise als bekannte,
  Rang 5 nicht blockierende Grenze dokumentiert; der Rang-5-Bau selbst hat
  `FINGERPRINT_OK` und besteht das 285-MB-Groessengate.
- **Engine-Ballast:** die rund 13 MB Reserve (Interchange, `New_LUT`,
  `FastBlueNoise`, `LastResort.ttf`) bleibt absichtlich unangetastet.
- `main.obb.png` muss laut Android-Paketierung unkomprimiert in der APK liegen
  bleiben; daran aendert Rang 5 nichts.

## Sichtpruefung 1024er-Texturen am Telefon (21. Dezember 2026)

- **Umfang:** 31 Texturen laut `Tools/android_download_plan.py`: 9 Meshy-Base-Maps
  (`David`, `Jasmin`, `Leonidas`, `Sebastian`, `Sylvia`, `Ulrike`, `marleen`,
  `oe`, `scharfschuetze`), 7 Meshy-Normal-Maps (`Jasmin`, `Leonidas`,
  `Sebastian`, `scharfschuetze`, `Sylvia`, `marleen`, `oe`) und 15 Fused-Texturen
  (3 Slots je Modell fuer `ThermoschockDarts`, `Glutpfeile`, `Frostpfeile`,
  `Gewitterstrahl`, `Eisschrot`). Zusaetzlich 3 Musik-Titel auf BINKA 40
  (Hoerprobe Q40 bleibt offen).
- **Figuren:** Die Figurentexturen wurden an den sichtbaren Meshy-Figuren in
  der Lobby-Vorschau (`hero_preview_crop.png`), im MuzzleProof-Close-up (David)
  und im Gameplay (`final_wave1_*.jpg`, Held und Gegner) bei 135 % Schrift und
  Hochkontrast geprueft. Die 1024er-Base-Maps zeigen Gesicht, Kleidung und
  Farben klar; die Normal-Maps halten die Beleuchtung stabil. Kein
  verschwommenes oder fehlendes Textur-Asset im Spielabstand.
- **Fused-Waffen:** `-ws2shoptestsolo=1 -ws2muzzleproof=1` am Telefon:
  `MUZZLE PROOF RESULT weapons=48 chains=3 fused=5 shots_requested=65
  shots_verified=65` (Lauf mit `mobilefix3`, 21. Dezember). `Gewitterstrahl`
  (`wasser_tesla`) und `Eisschrot` (`schrot_frost`) sind in Nahaufnahme und im
  gehaltenen Modell scharf (`fused-wasser_tesla.jpg`, `fused-schrot_frost.jpg`);
  ihre 6 Texturen sind ohne Fehlfarbe/Platzhalter. Mit dem Layout-Fix-APK
  wurde der Lauf am 22. Dezember 2026 wiederholt und um die fuenf
  `fused-held-*`-Shots ergaenzt: `MUZZLE PROOF RESULT weapons=48 chains=3
  fused=5 shots_requested=70 shots_verified=70`, 0 fehlend; die gehaltenen
  Dart-Modelle (`fused-held-dart_thermoschock/-glut/-frost.jpg`) zeigen das
  violette Dreiring-Geraet, den roten Nadeldart und den rosa Kristalldart
  ohne Fehlfarbe/Platzhalter
  (`Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`). Ein
  Upgrade aller 31
  Texturen auf 2048 wuerde rund 54,7 MB zusaetzlich brauchen und das
  285-MB-Budget (`262.242.935 Bytes`, 22,8 MB Luft im Branch-Build) sprengen.
- **Shop:** Die Shop-Icons sind separate 160-px-PNGs (`shop_icon_crop.png`),
  keine der 31 1024er-Texturen; sie sind im Shop (`final_shop_wave1.jpg`)
  scharf und unverzerrt.
- **Ergebnis:** Alle 31 Texturen bleiben auf 1024; keine Rueckkehr auf 2048.
  Belege: `Docs/evidence/phone-abnahme-20261221/`.

## Abgrenzung Windows

Der Windows-Delta `1.1.47 → 1.1.48` ist 474,9 MB gross (voller Download
479,4 MB). Er enthaelt die ganze `WiesbadenSurvivors2-Windows.ucas` (374,2 MB
gepackt) und die Shipping-EXE (74,1 MB gepackt), weil beide bei jedem Build neu
entstehen. Ein Datei-Delta hilft dort nicht; nur ein Block-Delta wuerde wirken.
Das betrifft Windows, nicht den Android-Download.
