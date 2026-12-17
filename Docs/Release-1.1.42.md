# Neuer Charakter David ersetzt Kiosk-Manni – 1.1.42 (Windows und Android)

Stand 17. Dezember 2026. 1.1.42 baut auf dem veröffentlichten 1.1.41 auf und
tauscht den Charakter Kiosk-Manni gegen David aus. Die gelieferte Figur
`model (17).glb` wird als statische 3D-Figur in das Spiel eingebaut; Spielwerte,
Startwaffe und Fähigkeitenmechanik bleiben erhalten. Version 1.1.42,
Android-Versionscode 59.

## Änderungen

- **Charakterdaten David statt Kiosk-Manni.**
  - `Content/Data/characters.json` und `Data/characters.csv` enthalten statt
    `manni` jetzt `david`: Name **David**, Rolle „Kumpel · Ökonom“,
    Beschreibung „Der Kumpel von nebenan in der grauen College-Jacke. Lässt
    sich von keiner Welle unterkriegen und teilt seinen Erfolg mit dem Team.“,
    Farben `#6fb7ff`/`#b9dcff`, Skin `normal`/`#e2c3a4`/`none`/`none`/`#8d8d86`.
  - Werte unverändert: `luck +25`, `harvest +4`, `maxHp +10`, `speed -5`,
    Startwaffe `pistol`, Team-Bonus `primitive` mit `luck +20`, `harvest +3`.
  - Fähigkeit: interne ID `kiosk` bleibt (Zuordnung in
    `WS2HeroAbility.cpp` und `validate_brandmauer_mod.py` unverändert), der
    Anzeigename wechselt von „Kiosk-Stoß“ zu **„Power-Paket“**, Beschreibung
    „Wirft ein Power-Paket mit Material. Nahe Teammitglieder erhalten Heilung
    und Angriffstempo.“, Abklingzeit 15 s.
- **Neues Figuren-Asset David (statisch).**
  - Quelle: `C:/Users/HP/Downloads/model (17).glb`, 63.038.672 Bytes,
    SHA-256 `1FD9E2178F59FDF4D1EE24F6611ACE99CB35E2DD84A8DB9965AED9D987BAA741`.
    Das GLB ist ein statisches Mesh in T-Pose (1,75 m, 1.134.902 Dreiecke,
    8192er-Textur, keine Knochen/Animationen).
  - `Art/scripts/prepare_david.py` (Blender 5.2, Aufruf mit
    `--input <glb>`) senkt die Arme um 74° um die Schultergelenke ab (nur
    Vertices mit `z >= 1,15 m` und `|x| > 0,165 m`, weiche Überblendung bis
    `|x| = 0,265 m`), vereinfacht auf **11.800 Dreiecke** (gleiches Budget wie
    die animierten Meshy-Figuren), skaliert die eingebettete Textur von 8192
    auf **2048** (`T_Base.png`) und exportiert `SM_David.fbx` auf 170 uu
    (BoxExtent.Z ≈ 85).
  - Exportdateien unter `Art/Export/Invasion/Meshy/David/`: `SM_David.fbx`
    (644.860 Bytes, SHA-256
    `EAC9105AA8D6F7D6B9511DE98F80E2533F15D5B2563326F9C1DBD1196B0D27F7`),
    `T_Base.png` (6.146.550 Bytes, SHA-256
    `48BFDA6E7318E933BD15008EE1F27EFDF0F31E01AFA9A54A18299A124E71C481`),
    `blender-report.json`. Sichtprobe: `Build/david_preview/david_front.png`,
    `david_quarter.png`.
  - Import über `Tools/import_invasion.py` mit neuem Modus `-ws2david`
    (`david_assets()`, maximal 12.000 Dreiecke für dieses Asset):
    `UnrealEditor-Cmd.exe WiesbadenSurvivors2.uproject -unattended -nop4
    -nosplash -NoLiveCoding -ExecCmds="Interchange.FeatureFlags.Import.FBX 0"
    -ExecutePythonScript="Tools/import_invasion.py" -ws2david`. Bericht
    `Build/invasion-david-import.json`: 11.800 Dreiecke, Material
    `/Game/Art/Invasion/Meshy/David/M_CharacterPBR`, Bounds Origin
    `(0.282, -0.954, 85.023)`, Extent `(15.000, 42.525, 84.980)`; Log
    `Build/david_import.log`.
  - Versionierte Assets unter `Content/Art/Invasion/Meshy/David/`:
    `SM_David.uasset` (702.318 Bytes, SHA-256
    `E74530BAC602791D1D96E2879CB4FEDFB0BA783BE397C944D58A28AB9F4F134A`),
    `T_Base.uasset` (6.338.191 Bytes, SHA-256
    `25E653F6089EC0EA0B14AAF3373F34C7A8E6CFAFE76907E22D5B894A829147C8`),
    `M_CharacterPBR.uasset` (12.090 Bytes, SHA-256
    `BCE29D734E0B25350806DE902BC2C20EA9A0581F989A5588384C27BCB14A088F`).
- **Statische Figur im Spiel.**
  - `Source/WS2Gameplay/Private/WS2PlayerPawn.cpp` (`BuildVisual`): Für
    `HeroId == "david"` lädt die Waffe `SM_David`, entfernt alte
    Material-Overrides, setzt die Höhe auf 126 uu (Scale 0,741), zentriert die
    Bounds über dem Aufstellpunkt und lässt `HeroRig` verborgen (kein
    Skelett/VAT). Trace: `HERO VISUAL hero=david mesh=SM_David static=1
    height=126.0 scale=0.741 material=M_CharacterPBR`.
  - `Source/WS2Gameplay/Private/WS2HeroPreview.cpp`/`.h`: neue Komponente
    `StaticCharacter`; `ShowHero("david")` zeigt `SM_David` mit derselben
    Kamera und Höhe (126 uu) wie die geriggten Figuren und blendet Haltewaffe
    und Skelett aus; `UpdatePose` bewegt die Figur leicht zur Seite und neigt
    sie um ±7°, ohne Skelett-/Socket-Zugriffe. Trace: `HERO PREVIEW hero=david
    mesh=SM_David weapon=none grip=none visible=1 material=M_CharacterPBR
    forwardYaw=0.0 static=1`.
  - `Source/WS2Gameplay/Private/WS2PlayerController.cpp`: Standardheld in
    Test-/Direktverbindungswegen von `manni` auf `david` umgestellt (5
    Stellen), damit `-ws2hero` und Proof-Läufe ohne Argument David verwenden.
  - `Tools/import_invasion.py`: `-ws2david`-Modus und
    `max_triangles`-Parameter für `import_model` (Standard bleibt 4000).
  - Proof-Werkzeuge auf `-ws2hero=david` bzw. `hero=david` umgestellt:
    `lan_session_proof.py`, `run_lan_acceptance.py`, `run_lan_resilience.py`,
    `run_packaged_mp_proof.py`, Fixtures in `test_lan_tools.py`,
    `test_muzzle_proof.py`, `test_release_flow.py`.
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.42`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.42` mit Zusammenfassung zu David.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.42`,
    `StoreVersion=59`.
  - `WS2WhatsNew.cpp`: Eintrag 1.1.42 für den „Was ist neu“-Dialog.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`
  (`Build/release_all_1.1.42_local.log`): Shipping, Editor und BuildCookRun
  Exit 0; Windows-Pakete und Android-Paket (`Android package verified`,
  `C:/WS2-Android-1.1.42/android-package.json`) erstellt; Update-Simulation
  1.1.41 → 1.1.42 bestanden (Update-ZIP 580.981.096 Bytes, 30 Einträge,
  Paar-Feed bietet die Android-APK an, Neustart ohne neue Anfragen,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.42 (not published)`).
- Automationstests: die vollen 124 Tests liefen gegen den finalen Quellstand
  mit **124 Success / 0 Fail**, `...Automation Test Queue Empty 124 tests
  performed.`, Exit 0 (`Build/automation_full_1.1.42.log`).
- Proof-Läufe gegen die finale Shipping-EXE
  (`Dist/Release-1.1.42/Windows/WiesbadenSurvivors2.exe`,
  `Build/proof_1142_final/`, `Build/run_batch14.log` → `BATCH14_DONE`):
  - „Was ist neu“: `WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540
    (Touch-Layout) und 800×450 (Touch-Layout), mit `closeInside=1 heading=1`,
    Auto-Schließen `closed=1 elapsed=19.9 solo=1 result=PASS`.
  - Titel: 16:9, 21:9 und 1280×720 mit Touch-Layout jeweils
    `TITLE PROOF DONE fails=0`; Version „1.1.42“ sichtbar.
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`.
  - Telegraph: Welle 1 `frames=4 of=4` (`serial=5`, `incoming=5`), Welle 9
    Schlussblock `frames=2 of=2` (`serial=207`, `incoming=6`), Beschwörer
    `frames=4 of=4`.
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle
    `HUD PROOF DONE`, Exit 0.
  - **David in der finalen EXE:** 1920×1080 auf `warmerdamm` und 2560×1080
    auf `kurpark`, jeweils mit `-ws2hero=david`: Trace
    `HERO VISUAL hero=david mesh=SM_David static=1 height=126.0 scale=0.741
    material=M_CharacterPBR`, `PLAYER JOIN ... hero=david`, `RUN START ...
    hero=David`; Screenshots `david/david_hero.png`,
    `david/david_hero_wide.png` zeigen David in der Arena sowie HUD „David“
    und Fähigkeit „Power-Paket“. Beide Läufe Exit 0.
  - Hinweis zu zwei Läufen: `title169` und `camera` hatten im Parallel-Lauf
    ihre Prüfung jeweils mit `TITLE PROOF DONE fails=0` bzw.
    `CAMERA PROOF DONE result=PASS fails=0` abgeschlossen, verließen den
    Prozess aber nicht innerhalb des Zeitlimits (Exit 124). Beide wurden
    einzeln mit frischem Profil wiederholt und endeten mit Exit 0; die
    Evidence stammt aus diesen Wiederholungen.
- Evidence-Sammlung `Docs/Release/v1.1.42/evidence/` mit 81 Aufnahmen
  (einschließlich zwei David-Aufnahmen) und 8 Trace-Auszügen aus diesem Lauf,
  Index in `Docs/Release/v1.1.42/evidence/INDEX.md`.
- Python-Gates: `package_windows_release.py --verify` (alle vier Pakete PASS),
  `--check-docs`, `--check-reproducible`, `check_character_evidence.py`,
  `check_progression.py`, `check_lobby_ui.py`, `check_doves_and_darts.py`,
  `check_android_release.py --version 1.1.42`, `git diff --check`;
  `check_release_workflow.py` mit `GITHUB_TOKEN`.
- Android-ARM64-APK nicht auf einem echten Gerät geprüft.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.42.zip` | 479.186.998 | `30FF9CD82DFFCA5AA6BA6A283A6F7D541BC910A5F8C1A720AA975F9AC631AEED` |
| `WiesbadenSurvivors2-1.1.42-debug-symbols.zip` | 74.910.165 | `548F61CF4B23BC7F517CE66801600A861720166F81C3B96B13250ACAC9B6BB73` |
| `WiesbadenSurvivors2-1.1.42-engine-extras.zip` | 21.828.121 | `FF7D694826E4AE15E8EE9209E109D9DC3DE1AA988469E0511AFA2B18F7D9B4D0` |
| `WiesbadenSurvivors2-1.1.42.sha256` | 319 | `98C22FF5619FB1C7E3AC04DCD9D2CFCA7CC4B15A7A3FCB76F4C21C8F0BC09D5D` |
| `WiesbadenSurvivors2-1.1.42-Android-arm64.apk` | 322.943.387 | `1620F72306BC6958CCBB1E0C917573EC7ADCD26DB9AA116DDEE1961FE9515C2F` |

Die Android-ARM64-APK hat den Versionscode 59, das Paket
`de.wiesbadensurvivors.ws2`, minSdk 26 und targetSdk 36.

## Veröffentlichung

- Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.42
- Am 17. Dezember 2026 über `Tools/release_all.py` hochgeladen, öffentlich
  geschaltet und mit `--verify-only` nachgeprüft:
  `RELEASE_ALL_OK v1.1.42 published and verified (7 assets)` und
  `RELEASE_ALL_OK verified published release v1.1.42` (Logs
  `Build/release_all_1.1.42_publish.log`,
  `Build/release_all_1.1.42_verify.log`). Alle sieben Assets (Windows-ZIP,
  Android-APK, Debug-Symbole, Engine-Extras, zwei Prüfsummen-Sidecars und
  `SHA256SUMS.txt`) sind auf GitHub öffentlich und wurden mit Größe und
  SHA-256 über die GitHub-API bestätigt.

## Bekannte Grenzen

- Die Android-APK wurde gebaut, signiert und verifiziert, aber nicht auf einem
  realen ARM64-Telefon gestartet.
- Die statische David-Vorschau in der LAN-Lobby (`SWS2HeroPreview`) wurde
  kompiliert und ist im selben Pfad wie die Arenafigur verdrahtet, aber nicht
  separat per Screenshot geprüft; die Arena-Läufe mit David sind belegt.
- `Tools/validate_brandmauer_mod.py` meldet unabhängig von dieser Änderung
  fehlende vierstufige Tiers bei `brandmauer_schildstoss` und
  `brandmauer_ordnungsgewehr` (bestehende Brandmauer-Prüfung, nicht Teil der
  Release-Gates).
