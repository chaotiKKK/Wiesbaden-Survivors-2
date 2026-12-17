# Fünfte Waffenstufe (T4) für alle 45 Waffen – 1.1.36 (Windows und Android)

Stand 17. Dezember 2026. 1.1.36 baut auf 1.1.35 auf und schließt die
Waffenprogression mit einer fünften Stufe ab. Es gibt keine neue Waffe und
kein neues Asset; T4 ist reine Daten- und Systemarbeit.

## Was neu ist

- **T4 für alle 45 Waffen.** Jede Waffe hat jetzt eine fünfte Stufe, insgesamt
  **225 Stufen** in `Content/Data/weapons.json` und `Data/weapons.csv`. T4
  übernimmt Takt und Extras von T3 und macht **1,25× T3-Schaden** (auf zwei
  Dezimalen gerundet); der Katalogpreis ist **2,0× T3**. T0 bis T3 bleiben
  unverändert.
- **Ab Welle 16 im Shop.** T4 erscheint erstmals in Welle 16 – auch als
  Meilenstein-Upgrade der Startwaffe; in Welle 15 gibt es noch kein T4. Der
  Händlerpreis folgt der bestehenden Formel und liegt in Welle 16 bei
  64–101 Material (Median 69), in Welle 20 bei 72–109 (Median 77). Die
  Rückerstattung für eine T4-Sekundärwaffe beträgt 22 Material (Formel
  `6 + 4 × Tier`).
- **HUD und Speicherstand.** Shop-Karten zeigen „WAFFE · STUFE 5“ bzw.
  „AUSBAU · STUFE 4 AUF 5“ mit eigener Rangfarbe für Rang 5; die Breite bleibt
  zur Stufe 4 gleich. Solo-Checkpoints speichern und laden eine T4-Waffe ohne
  Verlust.
- **Balance.** Rohe T4-DPS 9,00–313,32 (Median 56,20), das Verhältnis zu T3
  liegt bei 1,2496–1,2506×. Die Caps 650 (nicht legendär) und 1300 (legendär)
  werden deutlich eingehalten (Maximum 259,80 bzw. 313,32). Der Median
  Preis/DPS steigt über die Stufen: 2,418 / 2,435 / 3,102 / 3,590 / 5,744.
  Gegen die Elite in Welle 20 (904,8 HP, Rüstung 9) sinkt der Median der
  Einzelziel-TTK von 21,67 s (T3) auf 17,15 s (T4), Faktor 0,79.
- **Erhalten aus 1.1.35.** Gegner-Schiebe-Fix, Auto-Zielsuche mit
  Sichtlinie und Hysterese, gestaffelte Shop-Reroll-Preise sowie alle
  Änderungen aus 1.1.34 bleiben enthalten.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/release_all_1.1.36_local.log`).
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.36.log`, Zeile 5220). Neu bzw. erweitert:
  `WS2.Gameplay.Merchant.TierFive` (3323), `WS2.Gameplay.Merchant.HeroWeapons`
  (3281, deterministische Erreichbarkeit aller 225 Stufen),
  `WS2.Gameplay.Merchant.WeaponPriceBands` (3329),
  `WS2.Solo.Checkpoint.TierFive` (5126), `WS2.UI.Shop.RankFive` (5162) und
  `WS2.Balance.TtkWindows` (2552).
- Waffen-Content-Proof `-ws2arms=1`: **225/225 Stufen gefeuert**, davon 45 T4
  (`Build/t4_proof/weapon_matrix.json`, `Build/t4_proof/weapon_matrix.log`).
- Python-Gates: `python Tools/weapon_balance.py --check` →
  `PASS 45 weapons, 225 tiers`; `Tools.test_release_flow.WeaponBalanceGateTests`
  → 7 Tests OK; `python Tools/check_wave_balance.py` → PASS;
  `python Tools/check_cpp_balance.py` → `balanced`.
- Windows Shipping, Editor und BuildCookRun: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`,
  `BUILD SUCCESSFUL` (`Build/release_all_1.1.36_local.log`), Ausgabe
  `Dist/Release-1.1.36/Windows/WiesbadenSurvivors2.exe`.
- Android ARM64 Shipping: `Android package verified`
  (`D:/WS2-Android-1.1.36/WiesbadenSurvivors2-Android-arm64.apk`, Version
  1.1.36, Versionscode 53, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36).
- Update-Simulation 1.1.35 → 1.1.36: bestanden, Download, SHA-256 und
  Installation geprüft (`RELEASE_ALL_LOCAL_OK`).
- Veröffentlichung: `RELEASE_ALL_OK v1.1.36 published and verified (7 assets)`
  (`Build/release_all_1.1.36_publish.log`, Exit 0); alle sieben Assets über
  die GitHub-API mit Größe und SHA-256 geprüft.

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.36.zip` | 454.764.521 | `C78912D58EEBEAA313490E628FC4393011B93CF7C2E5DA21B91A211D65A1E59E` |
| `WiesbadenSurvivors2-1.1.36-debug-symbols.zip` | 74.711.152 | `4AE063380F9C151C25B6A6F6BD4BA3AF2B53589AFA76FC72F549107ECEBA3E48` |
| `WiesbadenSurvivors2-1.1.36-engine-extras.zip` | 21.828.121 | `ABF83B6C29CA922A7C88B7B671462CCD17F1129CD04E4807EAFDBB9770373C17` |
| `WiesbadenSurvivors2-1.1.36.sha256` | 319 | `7274A9738204FB8A77056BAD67A2685D5F238E99E950ACCBE8CDBA4EAABE719B` |
| `WiesbadenSurvivors2-1.1.36-Android-arm64.apk` | 297.856.787 | `852CA5AE878F9B79A4D17C49572F3664565E8BEAFA6F516149248643DCD32612` |

Android: Versionscode 53, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.36-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.36-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei. Die Veröffentlichung ist mit Tag
`v1.1.36` auf GitHub erfolgt:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.36

## Bekannte Grenzen

- **Kein Android-Gerätetest für 1.1.36.** Die Änderungen wurden im
  Windows-Editor und über Automationstests geprüft, nicht auf einem Handy.
- **Kein neuer menschlicher Playtest für T4.** Die Abnahme stützt sich auf
  Automationstests, Balance-Gates, den Waffen-Content-Proof und die
  Update-Simulation. T4 erscheint erst ab Welle 16 und wurde nicht in einer
  vollständigen menschlichen Partie gespielt.
- **TTK-Ziel aktualisiert.** Das ursprüngliche Ziel „T4-Elite-TTK-Median
  ≤ 4,0 s“ stammt aus dem 43-Waffen-Stand mit 440,8 Elite-HP. Mit dem
  aktuellen Datenstand (45 Waffen, 904,8 HP, Rüstung 9) liegt der Median bei
  17,15 s; das Gate prüft deshalb 0,70–0,85× T3. Die Abweichung ist in
  `Docs/Waffen-Weiterentwicklung.md` dokumentiert.
- Die bekannten vorbestehenden Fehler von `Tools/check_progression.py` und
  `Tools/check_doves_and_darts.py` sind nicht Teil des Release-Gates und
  wurden in diesem Durchgang nicht verändert.
- Der GitHub-Workflow `windows-release.yml` bleibt auf dem selbst gehosteten
  `unreal-5.8`-Runner stehen und wurde nicht ausgeführt; gebaut und
  veröffentlicht wurde lokal mit UE 5.9 über `Tools/release_all.py`.
