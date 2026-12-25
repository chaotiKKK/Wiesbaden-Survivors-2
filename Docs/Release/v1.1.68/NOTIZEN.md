# Wiesbaden Survivors 2 · 1.1.68 (Windows und Android)

Stand 25. Dezember 2026. 1.1.68 ergänzt eine optionale Angriffswarnung für
normale Gegner, macht Gegner-Warntöne klarer und erleichtert die
Fusionsentscheidung im Shop. Version 1.1.68, Android-Versionscode 85.

## Änderungen

### Angriffswarnung und Gegnerklänge

- Neue, standardmäßig **AUS**geschaltete Option `Angriffswarnung für normale
  Gegner` unter `OPTIONEN` → `LESBARKEIT UND FARBEN`, direkt unter „Weniger
  Blitzen“; dieselbe Einstellung erscheint im Pausenmenü. Gespeichert wird sie
  in `WS2.Interface` unter `EnemyDangerMarkers`; im Entwicklungs-Build setzt
  `-ws2dangerproof` die Option nur für den Lauf. Ein Start oder Umschalten
  wirkt sofort, ohne Neustart.
- Eingeschaltet zeigen telegrafierte Angriffe von Nichtboss-Gegnern wieder
  klare Bodenmarkierungen (Melee-, Schützen-, Mörser- und Exploder-Marker sowie
  die zugehörigen Warnpfeile). Bosswarnungen bleiben wie bisher. Ausgeschaltet
  bleibt die aufgeräumte 1.1.67-Ansicht unverändert: keine Nichtboss-Marker,
  nur Boss-Warnungen.
- Die sieben Warntöne normaler Gegner (`DangerMeleeRunner`, `DangerMeleeWalker`,
  `DangerRangedBolt`, `DangerRangedSpitter`, `DangerRangedBurst`, `DangerMortar`,
  `DangerExploder`) sind kräftigere Alarmpuls-Muster mit höherem Pegel und
  heben sich deutlicher von Waffen-, Treffer- und Bossklängen ab. Mit
  eingeschalteter Option spielen sie zusätzlich lauter (Pegel 0,62 statt 0,42);
  Boss- und übrige Klänge bleiben unverändert.
- Live belegt mit `-ws2dangerproof` (Option EIN) sind alle vier Touch-Profile
  (`right`, `left`, `oneR`, `oneL`, jeweils Touch 130 %) bei Text 135 %/HUD 100 %
  sowie im Profil `right` zusätzlich Text 100 %/HUD 100 % und Text 100 %/135 %
  mit HUD 80 %; die übrigen Kombinationen decken die Automationstests ab. Die
  Option kollidiert nicht mit HUD, Touch-Bedienung oder bestehenden Optionen.
  Standard bleibt AUS, Bosswarnungen bleiben unverändert.

### Shop-Fusionen

- Die Karten zeigen jetzt datengetrieben aus `Content/Data/fusion_recipes.json`
  und den gehaltenen Waffenplätzen:
  - `FUSION MIT DEINER WAFFE` – das Angebot fusioniert mit der gehaltenen Waffe,
  - `FUSIONSBASIS` – Angebot ist die Basis, der Partner fehlt noch,
  - `FUSIONSZUTAT` – Angebot ist Zutat für ein Rezeptziel ohne gehaltene Basis.
- Darunter folgt die Vorschau `Wird <Fusion> · Danach: <Gewinne>` aus derselben
  Rezeptlogik wie die echte Fusion (`PreviewRecipeGains`), bei mehreren
  möglichen Rezepten zuerst das gesteckte Fusionsziel, dann die Fusion mit
  gehaltener Waffe, fertige Rezepte, weniger fehlende Partner und das
  spezifischere Rezept.
- Fehlende Partner nennen `Fehlt nur noch: <Name>` oder `Fehlt: <Name, Name>`.
  Die Kartenzeilen sind auch für Screenreader und die Fusionshinweise im Shop
  verfügbar. Kauf und Fusion selbst bleiben unverändert.
- Markierungen, Vorschau und fehlende Partner sind in Desktop- und Mobilkarten
  bei 100 %/135 % Text umbruchfähig und mit allen Profilen ohne Überlauf oder
  Überlappung geprüft, einschließlich 135 % Text mit unveränderter
  Standard-HUD-Skalierung 100 %. Dort schrumpfen die Vergleichszeilen einzeilig
  in einer `SScaleBox` und die Shop-Designbreite wächst mit (`LargeTextWidthBoost`
  1,30), statt zu klemmen; bei 100 % Text erhalten Karten mit Fusionszeilen einen
  1,12-fach breiteren Canvas, damit die Breitenschwelle 0,80 hält. Der Lauf mit
  HUD 80 % bleibt Teil der Proof-Matrix.
- Die Desktop-Fusionsansicht startet ohne die Rezeptliste; der Button „Rezepte“
  öffnet und schließt sie. Dadurch bleiben die Karten bei 1280×720 und 100 % Text
  über der Lesbarkeitsgrenze (Skala 0,725 statt 0,581; `MinReadableShopScale`
  ≥ 0,70 im Test wieder geprüft). Die Preiszeile skaliert bei großen Texten
  herunter, statt Preis und Fehlbetrag zu klemmen. Die ungenutzte alte
  Hilfsfunktion `FusionOfferHint` ist entfernt.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.68`, `Tag=v1.1.68`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.68`,
  `StoreVersion=85`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.68; `Tools/check_android_arm64_device.py`: erwartet `1.1.68` (85).
- `Tools/release_all.py`: Der `StoreVersion`-Vergleich liest die vorherige
  `Config/Android/AndroidEngine.ini` jetzt ohne UTF-8-BOM (Python-`configparser`
  lehnte das BOM ab); Regressionstest in `Tools/test_release_flow.py`.
- Shipping-Link: `SWS2Hud::HasShopCardsWithExtraRows()` und
  `SWS2Hud::UpdateShopCardsScrollLimit()` stehen jetzt außerhalb von
  `#if !UE_BUILD_SHIPPING`; vorher fehlten beide im Shipping-Link (LNK2019), weil
  sie nur in den Proof-Guard gerutscht waren. Das Editor-Verhalten bleibt gleich.

## Prüfungen und Release-Build

- Editor-Build `WiesbadenSurvivors2Editor Win64 Development`: Succeeded
  (`Build/build_editor_1.1.68.log`).
- UE-Automation `WS2.` auf dem finalen Build: 234 Tests, 0 Fehler
  (`Build/automation_1.1.68.log`); `WS2.UI.Shop.LayoutGeometry` prüft die
  Fusionskarten mit echten Slate-Widgets in Desktop 1280×720, Mobil 1600×720
  und Mobil schmal 1024×720 bei 100 %/135 % Text; `WS2.Input.Touch` 6 Success,
  0 Fail (`Build/ui_rule_mobile/round2_touch_tests.log`).
- Python-Tests `python -m unittest discover -s Tools -p "test_*.py"`: 443 Tests
  OK, 2 Umgebungs-Skips (`Build/unittest_1.1.68.log`).
- `python Tools/check_touch_controls.py`: `TOUCH_CONTROLS_CHECK_OK controls=10
  tests=6` (`Build/check_touch_controls_1.1.68.log`).
- Sichtbelege Runde 2 (`Docs/evidence/mobile-rule-20261225/`): 28 Profil-Läufe
  `exit=0`, `png=True`, `proof135=True`, `FAILED 0` (`round2_profiles_probe.log`);
  `check_round2_profiles.py` prüft die 20 Pflichtbilder mit `PROFILE_CHECK_OK`.
  Zwölf Shop-Proofs (right/left/oneR/oneL × [Text 100 %/HUD 100 %, Text 135 %/HUD 80 %,
  Text 135 %/HUD 100 %], Touch 130 %): `exit=0 done_pass=True fusion_partner=True
  proof135=True`, `FAILED 0` (`round2_shop_proofs.log`), je 6 Zustände inklusive
  `fusion_partner`, jeder Zustand `result=PASS fails=0`, `clipped=0`, `widthShare` ≥ 0,65
  bei Text 135 % bzw. ≥ 0,80 bei Text 100 %, `fusion_offer_check result=PASS` mit
  sichtbarem `FUSION MIT DEINER WAFFE`, Vorschau `Wird …` und `Fehlt nur noch: Teslaspule`.
  Sieben Danger-Marker-Läufe mit `-ws2dangerproof` (Option EIN, Standard AUS), `nonboss≥1`,
  `option=AN` und sichtbarer Nichtboss-Bodenmarkierung: right/left/oneR/oneL bei Text 135 %/HUD 100 %,
  right bei Text 100 %/HUD 100 % sowie right bei Text 135 %/HUD 80 % und Text 100 %/HUD 80 %
  (`round2_danger_*_proof.log`, `round2_danger_right_100_proof.log`,
  `round2_danger_right_135_hud80_proof.log`, `round2_danger_right_100_hud80_proof.log`, Screenshots
  `after_danger_marker_*`). Dazu ein Options-Lauf mit sichtbarer Zeile
  `Angriffswarnung für normale Gegner · AN` (`round2_options_danger_proof.log`, Screenshot
  `after_options_danger_markers.png`) im Evidence-Paket `Docs/evidence/mobile-rule-20261225/`
  (Beschreibung in `INDEX.md`). `check_evidence.py` endet mit `EVIDENCE_CHECK_OK`.
- Release-Lauf vom Stand 1.1.68: `python Tools/release_all.py --version 1.1.68
  --stop-after-sim --ue-root D:/Epic-Unreal/UE_5.9 --zen-cache
  D:/WS2-Android-Zen` mit Shipping, Editor, BuildCookRun, Windows-ZIP,
  Android-APK, Delta und Update-Simulation 1.1.67 → 1.1.68 (531.676.799 Bytes,
  30 Einträge, kein neuer Download nach Neustart); `RELEASE_ALL_LOCAL_OK
  v1.1.68` (`Build/release_all_1.1.68_local.log`). Download-Gate:
  `apk_bytes=232942891 budget_bytes=285000000 headroom_bytes=52057109`.
- Windows-ZIP: 427.564.857 Bytes, SHA-256
  `882901F0AFF19184618126D54F5C8F580B3F72B6AC86B4A0D13B758603E78933`.
- Android-APK: 232.942.891 Bytes (Budget 285.000.000), SHA-256
  `F957AF8E848A27F220E0AE71BA153A76FA70FA90417323F92B8FD605567676BC`.
- Debug-Symbole: 77.188.987 Bytes; Engine-Extras: 21.828.121 Bytes.
- Delta 1.1.67 → 1.1.68: 102.976.736 Bytes (8 geändert, 0 entfernt), SHA-256
  `A1255AEF3321DD48774B3C88FA8DD9FE6757923655B5B8A80FA8E4E22C42C52B`.
- `python Tools/package_windows_release.py --check-docs`: `DOC_ARTIFACTS_OK`.
- Offen: ARM64-Gerätecheck auf dem Poco F7 Pro (kein ADB-Gerät verbunden);
  Upload/Veröffentlichung auf GitHub nicht ausgeführt (lokaler Lauf).
