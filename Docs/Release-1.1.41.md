# Neues Titelbild und neues Titelmenü – 1.1.41 (Windows und Android)

Stand 17. Dezember 2026. 1.1.41 baut auf dem veröffentlichten 1.1.40 auf und
stellt den Titelbildschirm um: Das neue Gruppenbild mit dem Wiesbadener Team
füllt den Hintergrund, das Menü liegt kompakt am unteren Rand, Logo und
Studio stehen oben links und der QR-Hinweis sitzt oben rechts. Die Figuren
bleiben dabei frei sichtbar. Version 1.1.41, Android-Versionscode 58.

## Änderungen

- **Neues Titelbild.**
  - `Content/Data/TitleWiesbaden.jpg` ist durch das neue Gruppenbild ersetzt
    (1280×720, RGB-JPEG, 464.945 Bytes, SHA-256
    `5A0A353AF2372F49926B1E7E8D8F6B8C63BB44E0E5CD2A6C9FEF10B67A93F7EE`).
    Es zeigt das Wiesbadener Team vor der Skyline mit fliegenden Untertassen.
- **Titelmenü neu angeordnet.**
  - `Source/WS2Gameplay/Private/WS2TitleMenu.cpp`: Logo und Studio-Plakette
    stehen oben links; die Credits liegen in der Logo-Plakette. Das Menü ist
    ein kompaktes Dock am unteren Bildrand mit drei Reihen:
    - Reihe 1: **Spiel starten**, **Mehrspieler**, **Laden**
    - Reihe 2: **Brandmauer**, **Waffenfusion**, **Optionen**,
      **Wie spiele ich?**, **Steuerung**
    - Reihe 3: **Spiel teilen**, **Was ist neu**, **Nach Update suchen**,
      **Beenden**
  - Der QR-Hinweis liegt oben rechts (`View.X - Size.X - 20`, `y = 16`) statt
    über der früheren Hand-Position und überdeckt keine Gesichter.
  - Der Hintergrund-Gradient ist oben und unten weicher (Deckung 0,16 oben,
    0,34 unten), damit Logo und Dock lesbar bleiben und die Bildmitte frei
    bleibt.
  - Das Layout ist responsiv: Buttonhöhe 50 px am Desktop, 76 px mit Touch
    (64 px kompakt), 38 px am Desktop in kompakter Höhe (< 560 px
    Viewport-Höhe); die Dock-Innenbreite ist auf 1480 px (Desktop) bzw.
    1240 px (Touch) begrenzt.
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.41`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.41` mit neuer Zusammenfassung.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.41`,
    `StoreVersion=58`.
  - `WS2WhatsNew.cpp`: Eintrag 1.1.41 für den „Was ist neu“-Dialog.
- **Prüf-Harness für Wellen-Telegramme.**
  - `Source/WS2Gameplay/Private/WS2WeaponEffects.cpp`: Bei einem
    Proof-Wiederholungsversuch wird `bProofFrameMoveDone` zurückgesetzt, und
    die Schlussblock-Aufnahme startet erst unter der Proof-Zeitlupe. Das
    betrifft nur die Proof-Auswertung, nicht das Spielverhalten.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`
  (`Build/release_all_1.1.41_local.log`): Shipping, Editor und BuildCookRun
  Exit 0; Windows-Paket und Android-Paket (`Android package verified`,
  `C:/WS2-Android-1.1.41/android-package.json`) erstellt; Update-Simulation
  1.1.40 → 1.1.41 bestanden (Update-ZIP 578.609.919 Bytes, 30 Einträge,
  Paar-Feed bietet die Android-APK an, Neustart ohne neue Anfragen,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.41 (not published)`).
- Automationstests: die vollen 124 Tests liefen gegen den finalen Quellstand
  mit **124 Success / 0 Fail**, `...Automation Test Queue Empty 124 tests
  performed.`, Exit 0 (`Build/automation_full_1.1.41.log`).
- Proof-Läufe gegen die finale Shipping-EXE
  (`Dist/Release-1.1.41/Windows/WiesbadenSurvivors2.exe`,
  `Build/proof_1141_final/`, `Build/run_batch13.log` → `BATCH13_DONE`):
  - „Was ist neu“: `WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540
    (Touch-Layout) und 800×450 (Touch-Layout), mit `closeInside=1`,
    Auto-Schließen `elapsed=19.9 solo=1 result=PASS`.
  - Titel: 16:9, 21:9 und 1280×720 mit Touch-Layout jeweils
    `TITLE PROOF DONE fails=0`; Buttons liegen im sichtbaren Bereich
    (Desktop 50 px, Touch 50,6 px).
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`.
  - Telegraph: Welle 1 `frames=4 of=4`, Welle 9 Schlussblock `frames=2 of=2`
    (`serial=193`, `incoming=7`), Beschwörer `frames=4 of=4`.
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle
    `HUD PROOF DONE`.
  - Die Lanes für Welle 9, Kamera/Persistenz und Bosse wurden nach dem
    Parallel-Lauf einzeln mit frischem Profil wiederholt, weil parallele
    Grafikkasten-Timing-Schwankungen die Proben verfälschten; die
    aufgeführten Ergebnisse stammen aus diesen sauberen Einzel-Läufen mit
    derselben finalen EXE.
- Evidence-Sammlung `Docs/Release/v1.1.41/evidence/` mit 79 Aufnahmen und 7
  Trace-Auszügen aus diesem Lauf, Index in
  `Docs/Release/v1.1.41/evidence/INDEX.md`.
- Python-Gates: `package_windows_release.py --verify` (alle vier Pakete PASS),
  `--check-docs`, `--check-reproducible`, `check_character_evidence.py`,
  `check_progression.py`, `check_lobby_ui.py`, `check_doves_and_darts.py`,
  `check_android_release.py --version 1.1.41`, `git diff --check`;
  `check_release_workflow.py` mit `GITHUB_TOKEN`.
- Android-ARM64-APK nicht auf einem echten Gerät geprüft.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.41.zip` | 476.874.915 | `9EAC91CD88A6DBA04657769F15A4D00556614626444C2F7FB732B19FBA885F37` |
| `WiesbadenSurvivors2-1.1.41-debug-symbols.zip` | 74.848.675 | `8EA90E0D285617895281FC09FC67492CC086A38CA96D0F90569B32D78AD04DEA` |
| `WiesbadenSurvivors2-1.1.41-engine-extras.zip` | 21.828.121 | `CE5ED3E18CD3AB66F12A48AC07A11997F22B7F695B1E48DE91D40141292AA3DD` |
| `WiesbadenSurvivors2-1.1.41.sha256` | 319 | `024EB84C6E9C7DC3CCCCFE85EF70C371D492A8A47E179547077B24D81204D6D6` |
| `WiesbadenSurvivors2-1.1.41-Android-arm64.apk` | 320.427.131 | `DBACA4F4493CE3E21E19F3E4DF4E7153E57976C6BD2DACBC263B245719CB3F23` |

Die Android-ARM64-APK hat den Versionscode 58, das Paket
`de.wiesbadensurvivors.ws2`, minSdk 26 und targetSdk 36.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.41 published and verified (7 assets)`
  (`Build/release_all_1.1.41_publish.log`, Exit 0; `--verify-only` →
  `RELEASE_ALL_OK verified published release v1.1.41`,
  `Build/release_all_1.1.41_verify.log`); alle sieben Assets (Windows-ZIP,
  Android-APK, Debug-Symbole, Engine-Extras, zwei Prüfsummen-Sidecars und
  `SHA256SUMS.txt`) wurden über die GitHub-API mit Größe und SHA-256 geprüft.
  Öffentlich seit 17. Dezember 2026.
- Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.41

## Bekannte Grenzen

- Die Android-APK wurde gebaut, signiert und verifiziert, aber nicht auf einem
  realen ARM64-Telefon gestartet.
- Die übrigen Punkte aus 1.1.40 (Durchlaufen durch Gegner) und 1.1.39
  (schließbarer „Was ist neu“-Dialog) bleiben unverändert enthalten.
