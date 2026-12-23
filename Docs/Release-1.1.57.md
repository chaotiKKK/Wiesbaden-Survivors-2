# Release 1.1.57 (Windows und Android)

Stand 23. Dezember 2026. 1.1.57 ist ein Layout-, Performance- und
Stabilitäts-Update für Mobilgeräte: Die HUD-Anzeigen rücken auf dem Telefon
weiter nach rechts unter die Gegner-/Statistik-Karte, die Aktionsbuttons
rücken weiter nach unten, die automatische Qualitätsregelung erkennt
einzelne Ruckler und stellt auf Android die Auflösung stufenweise ein, und
die Boss-Silhouette greift nicht mehr auf Renderdaten zu. Balance und
Spielinhalte bleiben gegenüber 1.1.56 unverändert. Version 1.1.57,
Android-Versionscode 74.

Änderungen, Messwerte und Prüfungen im Detail stehen in den
[Release-Notizen 1.1.57](Release/v1.1.57/NOTIZEN.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.57_local.log`).

## Änderungen

- **Mobiles HUD rechts unter der Stat-Karte:** In `WS2Hud.cpp` liegen
  Stat-Karte und HUD-Stapel auf Touch-Geräten in einer rechten Spalte
  (`TopStackWidget`/`StatCardWidget`/`CardsBody` als `SVerticalBox`);
  `StackRight = Width - Margin` in `WS2HudLayout.cpp`. Desktop behält den
  zentrierten Stapel.
- **Touch-Buttons weiter unten:** `WS2TouchControls.h` setzt
  `BottomEdgeInset=8`.
- **AutoQuality:** `WS2AutoQuality.h`/`.cpp` ergänzen `HitchFrameMs`
  (`TargetFrameMs * 2.6`), `WorstFrameMs` und die Hitch-Regel (`"hitch"`).
- **Android-Auflösung und AA:** `WS2VideoOptions.h`/`.cpp` setzen
  `AutoQualityResolutionPercent(Tier) = {55,70,85,100}`,
  `ApplyAutoQualityResolution`, `RestoreUserResolutionScale` und
  `DefaultAntiAliasing` (Android 1, sonst 2); `TickAutoQuality` in
  `WS2PlayerController.cpp` wendet sie an und stellt sie zurück;
  `Config/Android/AndroidEngine.ini` setzt `r.AntiAliasingMethod=1`.
- **HUD/GameMode:** `WS2GameState.cpp` setzt HUD-Felder einzeln zurück und
  nutzt `MetaText` per `Reset`/`Appendf`; `WS2GameMode.cpp` baut
  `FusionRecipes` nur bei offenem Shop, kopiert `ShopOffers` nur bei Bedarf
  und kopiert den HUD-Zustand nicht mehr jeden Frame.
- **Gegnerstatus:** `WS2Crowd.cpp` cached Glyph-Balken statisch, skaliert
  Ringbalken mit der EffectDensity und zeichnet Funken nur bei `Full`.
- **Absturzfix:** `GetBossVisualSilhouette` in `WS2Crowd.cpp` nutzt nur
  Bounds-Ecken (`GetBossVisualBox`) statt `Asset->GetRenderData()`.
- **Tests:** `WS2AutoQualityTest.cpp` um Hitch- und Auflösungsstufen-Tests
  erweitert.
- **Balance und Daten:** `Content/Data` und alle Spielregeln sind unverändert.

## Version und Paket

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.57` /
  `Tag=v1.1.57`
- **Android:** `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.57` / `StoreVersion=74` (vorher 73); Eintrag `1.1.57`
  in `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`
- **Geräteprüfung:** `Tools/check_android_arm64_device.py` erwartet
  standardmäßig 1.1.57 (74); `Tools/test_release_147_ux.py`,
  `Tools/test_check_android_arm64_device.py` und `Docs/Android-ARM64-Abnahme.md`
  sind auf 1.1.57 (74) aktualisiert.
- **Paket:** `de.wiesbadensurvivors.ws2`, Version `1.1.57`, Versionscode 74,
  minSdk 26, targetSdk 36, ABI arm64-v8a, Signatur v2 mit gepinntem Zertifikat
  `34ee8756…a1c9`.

## Paketwerte

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.57-Windows-x64.zip` | 419.728.417 | `4CB9E2BD390773A3F32B24F50F33E500DDA98AF82C82DC53B4F21D5680D0A96A` |
| `WiesbadenSurvivors2-1.1.57-Windows-x64.sha256` | 109 | `E4AB1B909652437BD10AB9E1E42CE0F0CE228115396DAC359A4FFBAE7551C91B` |
| `WiesbadenSurvivors2-1.1.57-Android-arm64.apk` | 262.250.919 | `5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051` |
| `WiesbadenSurvivors2-1.1.57-Android-arm64.sha256` | 111 | `A9E784DB59A45BA1D78E1137F4BAD1488ADF59044A2D5615A742640F37725A95` |
| `WiesbadenSurvivors2-1.1.57-debug-symbols.zip` | 77.079.576 | `93F245DF762AF88AA41D6FA0DDEC15CD89D83C60567570F8151B4FF46C710338` |
| `WiesbadenSurvivors2-1.1.57-engine-extras.zip` | 21.828.121 | `58A4D147CAFF0592CA358249C1EDA4BBD1174330AB7F316A7377F510F6952BF0` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 262.250.919 | `5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051` |
| `WiesbadenSurvivors2-1.1.56-to-1.1.57-Windows-x64-delta.zip` | 100.707.867 | `7A4C40D12A7D409FF383AE76750F2437FAA066646BF8FDD39B9B333A27719595` |
| `SHA256SUMS.txt` | 220 | `6B14B9F476B7A28A0EEBE95E0E89DAB3B50EB797A7A808ECFB1B6A66C697F760` |

## Prüfungen

- **Lokaler Build:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK  steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.57
  apk_bytes=262250919 budget_bytes=285000000 headroom_bytes=22749081`; Delta
  1.1.56 → 1.1.57 `PASS` (6 geändert, 0 entfernt, 100.707.867 Bytes, 96,0 MiB);
  Update-Simulation 1.1.56 → 1.1.57 `PASS` (2 Anfragen, 30 Einträge,
  Neustart ohne neue Anfrage); `RELEASE_ALL_LOCAL_OK  local steps passed for
  v1.1.57 (not published)`, Exit 0, Log `Build/release_all_1.1.57_local.log`.
- **Automation:** `Automation RunTests WS2`: **208/208 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_perf.log`); fokussierte
  AutoQuality-/Layout-/Touch-Tests 9/9 Success
  (`Build/automation_perf_focus.log`).
- **Python und Android:** 434 Python-Testläufe aus 23 Modulen OK
  (2 übersprungen), `Build/python_release_1.1.57.log`; `git diff --check` ohne
  Befund; `check_android_release.py --version 1.1.57`
  `ANDROID_ARTIFACT_OK 1.1.57 arm64-v8a 262250919
  5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051`
  (`Build/android_release_check_1.1.57.log`).
- **Sichtprüfung:** WARP-Screenshots bei 1600×720 mit 100 % sowie 135 % Schrift
  und HUD 80 % und im Low-Vision-Modus zeigen den rechtsbündigen Stapel unter
  der Stat-Karte, den tieferen A-Button mit sichtbarem Label und die passende
  Skalierung ohne Stat-Karte.
- **Gerätetest:** Poco F7 Pro (`f030379a`, Android 17): 1.1.57 (74) per
  `adb install -r` über 1.1.56 installiert (Fortschritt erhalten), WhatsNew,
  Solo-Start und Gameplay geprüft; Wave-5-Bosskampf rund 20 s bis Runde
  verloren ohne Absturz oder `FATAL` im Logcat. SurfaceFlinger TimeStats im
  Bossfenster: 1126 Frames, 0 Drops, 1057×16 ms, 25×25 ms, 3×33 ms, Ø 58,1 fps;
  die 1.1.56-Baseline ist ein längerer Lauf (17773 Frames, 11 Drops, 383×33 ms,
  Ø 61,0 fps), also kein gleich langer Vergleich.

## Veröffentlichung

1.1.57 wurde über den lokalen Draft-first-Pfad von `Tools/release_all.py` auf
GitHub veröffentlicht: am 23. Dezember 2026 um 12:38:39 CET
(`published_at=2026-12-23T11:38:39Z`) als öffentliches Release `latest` mit
neun Assets. Tag `v1.1.57` zeigt auf den Release-Commit
`572c9fccec40b658cfc903a0da7bc2f74b4afa7b`. Der Publish-Lauf
(`Build/release_all_1.1.57_publish.log`) prüfte alle neun Assets, die
APK-v2-Signatur, den anonymen QR-Download, `SHA256SUMS.txt` und
`releases/latest = v1.1.57` und endete mit Exit 0 und
`RELEASE_ALL_OK  v1.1.57 verified and public (9 assets)`. URL:
<https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.57>.
Der anschließende Lauf `--verify-only` endete mit Exit 0 und
`RELEASE_ALL_OK  verified published release v1.1.57`
(`Build/release_all_1.1.57_verify.log`). `check_android_release.py --version
1.1.57` meldet `ANDROID_ARTIFACT_OK 1.1.57 arm64-v8a 262250919
5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051`
(`Build/android_release_check_1.1.57.log`).

## Offene Punkte

- **Manuelle Spielprüfung:** Kein Mensch hat eine vollständige Runde oder
  mehrere Wellen mit 1.1.57 durchgespielt.
- **Gerätegebunden:** Der Absturz in Runde 3 wurde nicht über eine komplette
  Runde nachgestellt; der Bosskampf lief rund 20 s ohne Absturz. Kein
  Langzeit- oder Thermik-Lauf.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; Bau und
  Veröffentlichung laufen lokal über denselben Draft-first-Pfad.
