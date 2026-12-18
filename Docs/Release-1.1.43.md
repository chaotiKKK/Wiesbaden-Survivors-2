# Sichtbare Effekte, Statusanzeigen, dunklere Böden und nähere Kamera – 1.1.43 (Windows und Android)

Stand 18. Dezember 2026 (Nachträge; Release-Build vom 17. Dezember 2026).
1.1.43 baut auf dem veröffentlichten 1.1.42 auf.
Giftblick und Gegnerstatus sind jetzt deutlich sichtbar, die Arenaböden sind
dunkler und die Topdown-Kamera ist 10 % näher. Version 1.1.43,
Android-Versionscode 60.

## Änderungen

- **Giftblick („böser Blick“) deutlich sichtbar.**
  - `Source/WS2Gameplay/Private/WS2WeaponEffects.cpp`:
    - `EmitWeaponFx` setzt für den Toxin-Strahl (Giftblick) die Farbe
      `FLinearColor(0.58, 1.00, 0.16)` (Gelb-Limette) statt der bisherigen
      dunklen Palettenfarbe.
    - `Layer()` gibt dem Toxin-Strahl eine helle Mitte (`WhiteMix` 0,34 im Kern,
      0,06 außen) und höhere Intensität (Kern 1,08, außen 0,88).
    - Der Toxin-Zweig von `Beam` zeichnet zwei kräftige Strahlen mit breiterem
      Außen-Glow (`Width × 1,8`), heller Mitte (`Width × 0,72`), hellem
      Augen-Strahl (`Width × 1,45`), Augenfunkeln (Kreuz aus zwei Segmenten) und
      einem Einschlagstern aus sechs Funken. Die Breite startet bei 4,4 und
      fällt auf 1,35 (vorher 4,5 → 0,95; der erste Entwurf mit 9,0 war zu breit
      und wurde auf 4,4 reduziert).
    - `Segment()` lässt eigene Strahlen und Wasserstrahlen (`bOwnerBeam`) durch
      den Spieler-Schutzbereich, sodass Giftblick auch als Zweitwaffe sichtbar
      bleibt; nur echte Gefahrensignale (gegnerische Schüsse, Boss-Warnungen)
      verdecken sie weiterhin.
    - Der frühe Sichtbarkeitsfilter nutzt `Lifetime(Fx)` statt `Lifetime(Fx.Kind)`,
      damit die längere Giftblick-Lebensdauer greift.
  - `Source/WS2Gameplay/Private/WS2WeaponVisualProfile.cpp`:
    `Lifetime(const FWS2WeaponFx&)` liefert für Toxin-`Beam` 0,36 s statt der
    allgemeinen 0,20 s für `Beam`.
- **Statusanzeigen an Gegnern.**
  - `Source/WS2Gameplay/Public/WS2Crowd.h`: `FWS2NetEnemy::StatusFlags`
    (Bit 1 Gift, 2 Brand, 4 Langsam, 8 Markierung, 16 Betäubung) wird per
    `DOREPLIFETIME` im Net-Snapshot übertragen.
  - `Source/WS2Gameplay/Private/WS2Crowd.cpp`:
    - `EnemyStatusFlags(const FEnemy&)` liest `BurnTime`/`BurnStyle` (Toxin →
      Gift, sonst Brand), `SlowTime`, `AbilityMarkTime`, `AbilityStunTime` und
      `ShockTime`.
    - `EnsureEnemyStatusMeshes()` legt je Status eine Cube-Schicht für den
      Bodenring und eine Sphere-Schicht für Partikel an (10 ISM-Layer mit
      `CrowdColorMaterial()`, unlit, keine Schatten, keine Kollision).
    - `DrawEnemyStatus()` zeichnet pro aktivem Status einen pulsierenden,
      rotierenden Ring aus 8 Balken (Radius `max(24, Radius × 1,9 + 4)`) und
      passende Partikel: Gift 5 aufsteigende Bläschen, Brand 4 Glutfunken,
      Langsam 4 blau-weiße Eiskörner, Markierung 4 pulsierende Zielkreuz-Balken,
      Betäubung 3 gelbe Sterne über dem Kopf.
    - `UpdateRender()` und `WS2EnemyMotionRender.cpp` (`RenderClientEnemies`)
      rufen `EnsureEnemyStatusMeshes()` auf und übergeben die Status-Bits an
      `RenderEnemy()`; Host und Gäste zeichnen dieselben Anzeigen.
  - `Source/WS2Gameplay/Private/WS2Crowd.cpp`: `UpdateNetSnapshot()` füllt
    `Row.StatusFlags`.
- **Dunklere Untergründe.**
  - `Source/WS2Gameplay/Private/WS2Arena.cpp`: Der ganzflächige
    `GroundBrightnessWash` verwendet statt `{255, 246, 226, 64}` (BGRA, rund
    25 % warmes Weiß) jetzt `{28, 24, 20, 44}` (BGRA, rund 17 % dunkler Ton).
    Der Fallback-Multiplikator `BrightnessMul` sinkt von 1,85 auf 1,60.
    Kommentare an die neue Aufgabe angepasst.
- **Kamera 10 % näher.**
  - `Source/WS2Gameplay/Private/WS2CombatCameraFraming.h`:
    `CameraDistanceScale = 0.90`; `Height()` multipliziert den bisherigen
    Topdown-Abstand damit. Die 3rd-Person-Kamera in `WS2ArenaCamera.cpp` bleibt
    unverändert.
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.43`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.43` mit Zusammenfassung.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.43`,
    `StoreVersion=60`.
  - `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag 1.1.43 für den
    „Was ist neu“-Dialog.

## Prüfstatus

- Release-Build: Shipping, Editor und BuildCookRun Exit 0
  (`PASS shipping`, `PASS editor`, `PASS buildcookrun` in
  `Build/release_all_1.1.43_local.log`); Windows-Paket
  `package_windows_release.py --version 1.1.43 --verify` grün; Android
  `Android package verified: C:\WS2-Android-1.1.43\WiesbadenSurvivors2-Android-arm64.apk`;
  Update-Simulation 1.1.42 → 1.1.43 bestanden (Update-ZIP 581.497.950 Bytes,
  SHA-256 `28694ac4e13fa1587f44d0257102d01f1457fe030177cee1f0844d6c00ab5f80`,
  30 Einträge, Paar-Feed bietet die Android-APK an, Neustart ohne neue Anfragen,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.43 (not published)`).
- Automationstests: die vollen 124 Tests liefen gegen den finalen Quellstand
  mit **124 Success / 0 Fail**, `...Automation Test Queue Empty 124 tests
  performed.`, Exit 0 (`Build/automation_full_1.1.43.log`; Auszug in
  `Docs/Release/v1.1.43/evidence/traces/automation_tests.txt`).
- Proof-Läufe gegen die finale Shipping-EXE
  (`Dist/Release-1.1.43/Windows/WiesbadenSurvivors2.exe`,
  `Build/proof_1143_final/`, `Build/run_batch15.sh` → `BATCH15_DONE`):
  - „Was ist neu“: `WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540
    (Touch-Layout) und 800×450 (Touch-Layout), `closeInside=1 heading=1`;
    Auto-Schließen `WHATSNEW PROOF AUTO closed=1 elapsed=19.9 solo=1
    result=PASS`.
  - Titel: 16:9, 21:9 und 1280×720 mit Touch-Layout jeweils
    `TITLE PROOF DONE fails=0`; Statuszeile `Version 1.1.43`.
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`.
  - Telegraph: Welle 1 `frames=4 of=4` (`serial=5`, `incoming=5`), Welle 9
    Schlussblock `frames=2 of=2` (`serial=191`, `incoming=6`), Beschwörer
    `frames=4 of=4` (`incoming=1`).
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle
    `HUD PROOF DONE`, Exit 0.
  - David: 1920×1080 auf `warmerdamm` und 2560×1080 auf `kurpark`, jeweils
    `HERO VISUAL hero=david mesh=SM_David static=1 height=126.0 scale=0.741
    material=M_CharacterPBR`, `RUN START ... hero=David`; die Aufnahmen
    `david/david_hero.png` und `david/david_hero_wide.png` zeigen den dunkleren
    Boden, die nähere Kamera sowie HUD „David“ und „Power-Paket“.
  - Giftblick und Status: `-ws2projectileproof=1` feuerte alle 45 Waffen
    nacheinander (45 `WEAPON PROJECTILE PROOF FIRE`, 45 Aufnahmen);
    `giftblick/giftblick_beam.png` (`proj_giftblick.png`) zeigt den hellen
    Doppelstrahl und den grünen Gift-Ring mit Bläschen am Ziel;
    `giftblick/status_brand_betaubung_frost.png` (`proj_frost.png`) zeigt
    Brand- und Betäubungsring am Gegner. Die Ringe für Gift, Brand,
    Verlangsamung, Markierung und Betäubung nutzen denselben Renderpfad.
  - Giftblick als Zweitwaffe (18. Dezember 2026, Lauf 21 gegen dieselbe finale
    Shipping-EXE, Exit 0): `-ws2shoptestsolo=1 -ws2campaignproof` mit
    `-ws2arena=neroberg -ws2hero=sylvia -ws2campaignproofrunseed=1146` auf
    1920×1080; der Bot kaufte im ersten Laden Giftblick (`SHOP pick=[0]
    kind=weapon id=giftblick cost=16`, `WEAPON CARRY ... slot=1
    id=giftblick`), Hauptwaffe Dartpfeile (`LOADOUT weapon=dart`, `WEAPON STATS
    stage=COMPLETE weapon=dart`). Trace: 7 `GIFTBLICK`-Feuerungen, 4×
    `WEAPON FX VIEW kind=beam family=toxin ... slot=1`, 0× `SIGNAL PROTECT
    kind=beam`, 0× `SIGNAL PROTECT ... family=toxin ... slot=1` (nur
    Deko-Impacts `slot=-1` werden unterdrückt), `CAMPAIGN PROOF COMPLETE
    wave=2`. `giftblick/giftblick_secondary.png` zeigt HUD „Waffe Dartpfeile +
    Giftblick“, Doppelstrahl durch den Spieler-Schutzring zum Gegner, grünen
    Gift-Ring und Einschlagfunken (`traces/giftblick_secondary_proof.txt`).
  - Hinweis zu drei Läufen: `title169`, `camera` und `boss` hatten im
    Parallel-Lauf ihre Prüfung jeweils mit `TITLE PROOF DONE fails=0`,
    `CAMERA PROOF DONE result=PASS fails=0` bzw. `BOSS PROOF DONE bosses=8
    frames=24` abgeschlossen, verließen den Prozess aber nicht innerhalb des
    Zeitlimits (Exit 124). Alle drei wurden einzeln mit frischem Profil und
    Exit 0 wiederholt; die Evidence stammt aus diesen Wiederholungen. Der
    Touch-Titel (`title_mobile`) wurde ebenfalls einzeln mit Exit 0 gefahren.
- Evidence-Sammlung `Docs/Release/v1.1.43/evidence/` mit 88 Aufnahmen und
  11 Trace-Dateien, Index in `Docs/Release/v1.1.43/evidence/INDEX.md`.
- Python-Gates grün: `package_windows_release.py --version 1.1.43 --verify`
  (`PASS` für Manifest, Runtime-ZIP, Debug-ZIP, Engine-Extras und `.sha256`),
  `--check-docs` (`DOC_ARTIFACTS_OK`), `--check-reproducible`
  (`REPRODUCIBLE_OK`), `check_android_release.py --version 1.1.43`
  (`ANDROID_ARTIFACT_OK 1.1.43 arm64-v8a 322948091 41BFF1...F83B`),
  `check_progression.py`, `check_lobby_ui.py` (`LOBBY_UI_CHECK_OK checks=40`),
  `check_doves_and_darts.py` (`RESULT PASS`), `check_character_evidence.py`
  (`PASS: character import, assertions, evidence, paths and traces agree`),
  `git diff --check`; `check_release_workflow.py` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK`; `python -m unittest Tools.test_lan_tools
  Tools.test_android_update_install Tools.test_asset_pipeline` → 123 Tests OK
  (`Build/unittest_release_1.1.43.log`).
- Android-Ersatzprüfung (18. Dezember 2026, `traces/android_device_check.txt`):
  kein physisches ADB-Gerät angeschlossen, vorhandene AVDs/System-Images nur
  `x86_64`. Im AVD `ws2-qa-116` (Android 16/API 36, `x86_64,arm64-v8a`, 6,2 GB
  frei): Installation `Success` (`de.wiesbadensurvivors.ws2`,
  `versionName=1.1.43`, `versionCode=60`, `primaryCpuAbi=arm64-v8a`). Mit
  Software-GPU (`swiftshader_indirect`): Start `pid=3280`,
  `topResumedActivity=...GameActivity`, aber keine Darstellung
  (`android/android_emulator_launch.png`: „No Vulkan driver found! Vulkan failed
  to select physical device after passing profile checks.“). Mit `-gpu host`
  (Vulkan über NVIDIA GeForce RTX 5070 Laptop GPU, Emulator-Log
  `vulkan_mode_selected:host`, `Created VkInstance ... WiesbadenSurvivors2 ...
  UnrealEngine5.9`, GPU-Decompression-Pipeline für ETC2/ASTC): Start
  `pid=2996`,
  `topResumedActivity=de.wiesbadensurvivors.ws2/com.epicgames.unreal.GameActivity`;
  `android/android_emulator_menu.png` (2400×1080) zeigt den Titelbildschirm mit
  „Wiesbaden Survivors 2“, „Einzelspieler“/„Mehrspieler“ und „Version 1.1.43“.
  Mit `-gpu host` blieb der Emulator beim Laden der Arena hängen (Gast per
  `adb` nicht mehr erreichbar, Prozess nicht beendbar). Mit `-gpu lavapipe`
  (llvmpipe LLVM 21.1.2, Vulkan 1.4.318), Auflösung 1280×720 und
  `-AllowSoftwareRendering` in `UECommandLine.txt` lief eine gespielte Runde
  auf der AVD-Kopie `ws2-qa-116b` (Start `pid=5093`, `GameActivity`):
  „Einzelspieler“ → Leonidas → Kurpark, Welle 1 mit Timer, Gegnern, LP und
  Material, Bewegung per `input swipe`. `android/android_emulator_gameplay_1.png`
  zeigt Welle 1 bei 16 s, 110/110 LP, 9 Gegnern und Material 46;
  `android/android_emulator_gameplay_2.png` zeigt Welle 1 bei 10 s, 36/110 LP,
  23 Gegner, 2 besiegt und Material 48. Logcat: 0 Treffer für Fatals/Abstürze.
  Ein Test auf einem realen ARM64-Telefon war umgebungsbedingt nicht möglich.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.43.zip` | 479.187.535 | `57C1C41C7FB5285FAFED390A76F5FABF51B1959F14A140D7935924B41A391619` |
| `WiesbadenSurvivors2-1.1.43-debug-symbols.zip` | 75.429.134 | `DAFF5C3CBEE4488F847E920DE1186B9B5C7009D5B2A68376896E1205E451699D` |
| `WiesbadenSurvivors2-1.1.43-engine-extras.zip` | 21.828.121 | `706867A03037E1D3C5C8215774A049EC04BE91C95D85B932D92D7C1F12C5B2CB` |
| `WiesbadenSurvivors2-1.1.43.sha256` | 319 | `80CA94302FD11F194089033319C1E27D349F31ECFAEB97B172CFA521D0A5F788` |
| `WiesbadenSurvivors2-1.1.43-Android-arm64.apk` | 322.948.091 | `41BFF1C69BDD5FBD95375BE8134F5025C35C159A7298FA773FFFF42BF4C1F83B` |

Die Android-ARM64-APK hat den Versionscode 60, das Paket
`de.wiesbadensurvivors.ws2`, minSdk 26 und targetSdk 36.

## Veröffentlichung

- Am 17. Dezember 2026 veröffentlicht (`publishedAt` 22:48:42 UTC =
  23:48:42 MEZ), `isDraft=false`, `isPrerelease=false`.
- Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.43
- Über `Tools/release_all.py` hochgeladen und mit der GitHub-API gegen Größe
  und SHA-256 geprüft; sieben Assets: Windows-x64-ZIP (479.187.535 Bytes),
  Debug-Symbole (75.429.134), Engine-Extras (21.828.121), Android-ARM64-APK
  (322.948.091), Windows-Sidecar (109), Android-Sidecar (111), `SHA256SUMS.txt`
  (220). Logs: `Build/release_all_1.1.43_publish.log`
  (`RELEASE_ALL_OK v1.1.43 published and verified (7 assets)`) und
  `Build/release_all_1.1.43_verify.log`
  (`RELEASE_ALL_OK verified published release v1.1.43`).
- Tag `v1.1.43` zeigt auf Commit `6d98dbd`; dieser Doku-Nachtrag zum
  Veröffentlichungsstatus verschiebt den Tag nicht.

## Bekannte Grenzen

- Die Android-APK wurde gebaut, signiert und verifiziert. Ein Test auf einem
  realen ARM64-Telefon war umgebungsbedingt nicht möglich (kein ADB-Gerät
  angeschlossen). Die Ersatzprüfung im x86_64-Emulator belegt Installation,
  Start (1.1.43, Versionscode 60, `arm64-v8a`), den Titelbildschirm mit
  „Version 1.1.43“ (`android/android_emulator_menu.png`) und mit
  Software-Vulkan (`-gpu lavapipe`, `-AllowSoftwareRendering`) eine gespielte
  Runde in Kurpark, Welle 1 (`android/android_emulator_gameplay_1.png`,
  `android/android_emulator_gameplay_2.png`, `traces/android_device_check.txt`).
  Der Host-GPU-Weg (`-gpu host`) blieb beim Laden der Arena hängen; ohne
  Host-GPU und ohne `-AllowSoftwareRendering` meldet das Spiel „No Vulkan
  driver found!“ (`android/android_emulator_launch.png`).
- Aufräumzustand des Emulatorlaufs (18. Dezember 2026): Emulator, ADB-Daemon,
  `netsimd` und `crashpad_handler` sind beendet. Zwei QEMU-Prozesse
  (`qemu-system-x86_64-headless`, PID 27092 und PID 31260) aus den
  gescheiterten `-gpu host`-Versuchen ließen sich auch als Administrator nicht
  beenden (`taskkill /F /T`: „Von dieser Aufgabe wird momentan keine Instanz
  ausgeführt“, WMI/CIM `Terminate`: `ReturnValue=2`, .NET `Process.Kill()`:
  „Zugriff verweigert“). Sie hängen mit dem Host-GPU-Treiberhänger zusammen;
  ein Neustart von Windows räumt sie ab.
- `Tools/validate_brandmauer_mod.py` meldet unabhängig von dieser Änderung
  fehlende vierstufige Tiers bei `brandmauer_schildstoss` und
  `brandmauer_ordnungsgewehr` (bestehende Brandmauer-Prüfung, nicht Teil der
  Release-Gates).
