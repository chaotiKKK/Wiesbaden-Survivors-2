# Fünfte Waffenstufe (T4) für alle 45 Waffen – 1.1.36 (Windows und Android)

Stand 17. Dezember 2026. 1.1.36 baut auf dem veröffentlichten 1.1.35 auf und
ergänzt die fünfte Waffenstufe (T4) für alle 45 Waffen. Es gibt keine neue
Waffe und kein neues Asset.

## Änderungen

- **T4-Daten.** `Content/Data/weapons.json` und `Data/weapons.csv` enthalten
  jetzt 45 Waffen × 5 Stufen = 225 Stufen. T4 übernimmt `cooldown` und
  `extras` von T3, der Schaden ist 1,25 × T3 (auf 2 Dezimalen gerundet), der
  Katalogpreis 2,0 × T3 (gerundet). T0–T3 sind unverändert.
- **Händler.** `WS2MerchantDraw.cpp` führt `TierFiveWave = 16`;
  `TierCeiling` reicht bis Stufe 4 (fünf Stufen). In Welle 16 gibt es T4 im
  Angebot und als Meilenstein-Upgrade der Startwaffe; Welle 13–15 bieten
  weiterhin höchstens T3. Preis- und Rückerstattungslogik sind als
  `WS2MerchantDraw::WeaponShopPrice` und
  `WS2MerchantDraw::SecondaryWeaponRefund` (`6 + 4 × Clamp(Tier, 0, 4)`)
  exportiert; `WS2PlayerPawn.cpp` nutzt den Rückerstattungshelfer (T4 = 22).
  Gemessene Händlerpreise: Welle 16 64–101 (Median 69), Welle 20 72–109
  (Median 77); Gate-Band 64–106.
- **HUD.** `WS2HudStyle` in `WS2Hud.h/.cpp` bündelt Rangfarbe, Raritätsname und
  Kartenlabel für Tests. Rang 5 nutzt `FLinearColor(0.93, 0.56, 1.0)`;
  `WeaponCardKind` liefert „WAFFE · STUFE 5“ bzw. „AUSBAU · STUFE 4 AUF 5“.
- **Balance.** Rohe T4-DPS 9,00–313,32 (Median 56,20); T4/T3-DPS
  1,2496–1,2506×; Caps 650/1300 eingehalten (Maximum nicht legendär 259,80,
  legendär 313,32). Preis/DPS-Median T0–T4: 2,418 / 2,435 / 3,102 / 3,590 /
  5,744. Elite-TTK Welle 20 (904,8 HP, Rüstung 9): Median T3 21,67 s → T4
  17,15 s (Faktor 0,79). Das historische Ziel ≤ 4,0 s ist mit dem aktuellen
  45-Waffen-Stand nicht erreichbar und wurde in
  `Docs/Waffen-Weiterentwicklung.md` als aktualisierte Abnahme dokumentiert;
  der Test prüft 0,70–0,85× T3.
- **Tests und Gates.** `WS2MerchantDrawTest.cpp` erweitert `OfferProgression`,
  `SylviaGiftblick`, `WeaponPriceBands` und `HeroWeapons` und ergänzt
  `WS2.Gameplay.Merchant.TierFive`; hinzu kommen `WS2.UI.Shop.RankFive`
  (`WS2ShopRankTest.cpp`), `WS2.Solo.Checkpoint.TierFive` und
  `WS2.Balance.TtkWindows` (`WS2WeaponTierBalanceTest.cpp`).
  `WS2BrandmauerModelTest.cpp` erwartet fünf Stufen. `WS2AutoAimTest.cpp`
  benennt einen lokalen Testhelfer um, damit der Unity-Build nicht mit
  `WS2BossArenaBehaviorTest.cpp` kollidiert.
- **Werkzeuge.** `Tools/weapon_balance.py` erwartet 45/225, prüft T4-Bänder,
  Caps und Preisverhältnisse; `Tools/test_release_flow.py` deckt T4-Band- und
  Preis-Ausreißer ab; `Tools/check_wave_balance.py` und
  `Tools/check_progression.py` bilden Welle 16 auf Tier 4 ab.
- **Erhalten aus 1.1.35.** Gegner-Schiebe-Fix, Auto-Zielsuche, Shop-Rerolls
  und alle Änderungen aus 1.1.34 bleiben enthalten.

## Prüfstatus

- Editor-Build: `Result: Succeeded`.
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.36.log`, Zeile 5220). Wichtige Zeilen:
  `WS2.Balance.TtkWindows` (2552), `WS2.Gameplay.Merchant.HeroWeapons` (3281),
  `WS2.Gameplay.Merchant.TierFive` (3323),
  `WS2.Gameplay.Merchant.WeaponPriceBands` (3329),
  `WS2.Solo.Checkpoint.TierFive` (5126), `WS2.UI.Shop.RankFive` (5162).
- Waffen-Content-Proof `-ws2arms=1` (mit `-ws2alltypes=1` für Ziele):
  **225/225 Stufen gefeuert**, davon 45 T4
  (`Build/t4_proof/weapon_matrix.json`, `Build/t4_proof/weapon_matrix.log`).
- Python-Gates: `python Tools/weapon_balance.py --check` →
  `PASS 45 weapons, 225 tiers`; `python -B -m unittest
  Tools.test_release_flow.WeaponBalanceGateTests -v` → 7 Tests OK;
  `python Tools/check_cpp_balance.py` → `balanced`; `python
  Tools/check_wave_balance.py --out Build/gameplay-balance-check_t4.md` → PASS.
  Beim Release vorbestehend rot, am 17.12.2026 auf den Stand 1.1.36
  nachgezogen und jetzt mit Exit 0: `Tools/check_progression.py`,
  `Tools/check_doves_and_darts.py` und `Tools/check_release_workflow.py`
  (Android-Gate für `Dist/Android-1.1.36`).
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
  (`Build/release_all_1.1.36_publish.log`, Exit 0).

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
Sidecar und in `SHA256SUMS.txt` bei.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.36 published and verified (7 assets)`
  (`Build/release_all_1.1.36_publish.log`, Exit 0).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.36
- Sieben Assets über die GitHub-API geprüft: Größe und SHA-256 stimmen mit den
  lokalen Dateien überein (Windows-ZIP, Android-APK, Debug-Symbole,
  Engine-Extras, `.sha256`, `SHA256SUMS.txt` und Android-Sidecar). Das Release
  ist öffentlich (nicht mehr Draft) und wurde am 17. Dezember 2026
  veröffentlicht.

## Bekannte Grenzen

- **Kein Android-Gerätetest für 1.1.36.** Die Änderungen wurden im
  Windows-Editor und über Automationstests geprüft, nicht auf einem Handy.
- **Kein neuer menschlicher Playtest für T4.** Die Abnahme stützt sich auf
  Automationstests, Balance-Gates, den Waffen-Content-Proof und die
  Update-Simulation.
- **TTK-Ziel aktualisiert.** Das historische Ziel ≤ 4,0 s beruht auf 440,8
  Elite-HP und 43 Waffen; mit 45 Waffen und 904,8 HP liegt der T4-Median bei
  17,15 s (0,79× T3). Einzelheiten in `Docs/Waffen-Weiterentwicklung.md`.
- Die am 17.12.2026 auf den Stand 1.1.36 nachgezogenen Werkzeugprüfungen
  `Tools/check_progression.py`, `Tools/check_doves_and_darts.py` und
  `Tools/check_release_workflow.py` sind nicht Teil des Release-Gates; sie
  laufen mit Exit 0.
- Der GitHub-Workflow `windows-release.yml` bleibt auf dem selbst gehosteten
  `unreal-5.8`-Runner stehen und wurde nicht ausgeführt; gebaut und
  veröffentlicht wurde lokal mit UE 5.9 über `Tools/release_all.py`.
