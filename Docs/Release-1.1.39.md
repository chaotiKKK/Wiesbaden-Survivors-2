# „Was ist neu“ lässt sich schließen – 1.1.39 (Windows und Android)

Stand 17. Dezember 2026. 1.1.39 baut auf dem veröffentlichten 1.1.38 auf und
behebt den blockierenden Willkommensdialog auf Android: Das Fenster „Was ist
neu“ hat jetzt eine immer sichtbare Schaltfläche **Schließen**, schließt sich
beim Start nach 20 Sekunden von selbst und lässt sich per Zurück-Taste oder
durch Tippen außerhalb schließen. Die Hinweisliste scrollt auf kleinen
Bildschirmen. Version 1.1.39, Android-Versionscode 56.

## Änderungen

- **Willkommensdialog „Was ist neu“ auf Android bedienbar.**
  - `WS2TitleMenu.cpp`: Das Fenster ist jetzt an die sichtbare Spielfläche
    angepasst. Breite und Höhe werden aus der Viewport-Größe und dem
    Slate-Anwendungsmaßstab berechnet (`TitleViewportSize`), damit die
    Schaltfläche **Schließen** auch auf kleinen oder hochskalierten
    Android-Anzeigen vollständig im Bild bleibt.
  - Die Hinweisliste steckt in einem `SScrollBox` mit sichtbarer
    Bildlaufleiste und Touch-Scrolling; auf Touch-Geräten sind Schrift und
    Innenabstände kompakter (Überschrift 34 pt, Punkte 26 pt, Padding 24).
  - Der Schließen-Knopf ist fest unter der Liste angeordnet
    (`MinDesiredWidth` 320 auf Touch) und wird nicht mehr aus dem Bild
    geschoben.
  - **Drei Schließwege:** Schaltfläche **Schließen** (früher „OK“),
    Android-Zurück/ESC über `SWS2BackNavigation` und Tippen bzw. Klicken auf
    den abgedunkelten Hintergrund über `SWS2TapToDismiss`.
  - **Automatisches Schließen:** `SWS2WhatsNewAutoClose` schließt den
    Start-Dialog nach 20 Sekunden (`WS2WhatsNew::WelcomeAutoCloseSeconds`,
    `ShouldAutoClose`). Ein später über „Was ist neu“ erneut geöffnetes
    Fenster bleibt offen, bis es geschlossen wird.
  - `DismissWhatsNew` ist mehrfachaufrufsicher, markiert die Version als
    gesehen (`MarkSeen`) und setzt den Fokus zurück auf **EINZELSPIELER**.
  - `TitleUsesTouchLayout` wertet `-ws2mobiletitleproof` jetzt auch im
    Shipping-Build aus, damit das Touch-Layout im Proof geprüft werden kann.
- **Proof und Tests.**
  - `WS2ReleaseUiProof.cpp`: neuer Modus `-ws2proof=whatsnew`. Er prüft, dass
    der Schließen-Knopf im Viewport liegt (`closeInside=1`), die Überschrift
    sichtbar ist, der Start-Dialog nach 20 Sekunden von selbst schließt
    (`AUTO closed=1 elapsed≈19.8 solo=1 result=PASS`), ein erneutes Öffnen per
    „Was ist neu“ mit Klick auf **Schließen** schließt und ein weiteres
    erneutes Öffnen per Klick außerhalb (24,24) schließt. Der bestehende
    Titel-Proof nutzt jetzt ebenfalls **Schließen**.
  - `WS2WhatsNewTest.cpp`: prüft die Auto-Schließ-Zeit und
    `ShouldAutoClose` (Startdialog ja, erneut geöffneter Dialog nein).
- **Version und Changelog.**
  - `Config/DefaultGame.ini`: `ProjectVersion=1.1.39`, `[WS2.ReleaseNotes]`
    `Tag=v1.1.39` mit neuer Zusammenfassung.
  - `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.39`,
    `StoreVersion=56`.
  - `WS2WhatsNew.cpp`: Eintrag 1.1.39 für den „Was ist neu“-Dialog.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`
  (`Build/release_all_1.1.39_local.log`): Shipping, Editor und BuildCookRun
  Exit 0; Windows-Paket und Android-Paket (`Android package verified`,
  `C:/WS2-Android-1.1.39/android-package.json`) erstellt; Update-Simulation
  1.1.38 → 1.1.39 bestanden (Windows-ZIP 578.653.520 Bytes, 30 Einträge,
  Paar-Feed bietet die Android-APK an, Neustart ohne neue Anfragen,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.39 (not published)`).
- Automationstests: die vollen 124 Tests liefen gegen den finalen Editor-Build
  mit **124 Success / 0 Fail**, `...Automation Test Queue Empty 124 tests
  performed.`, Exit 0 (`Build/automation_full_1.1.39.log`).
- Proof-Läufe gegen die finale Shipping-EXE
  (`Dist/Release-1.1.39/Windows/WiesbadenSurvivors2.exe`,
  `Build/proof_1139_final/`, `Build/run_batch11.log` → `BATCH11_DONE`, alle
  Proof-Marker bestanden, Exit 0):
  - „Was ist neu“: `WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540
    (Touch-Layout) und 800×450 (Touch-Layout). In allen drei Fällen
    `closeInside=1 heading=1`, Auto-Schließen
    `closed=1 elapsed=19.8/19.9/19.8 solo=1 result=PASS`, Schließen per Klick
    und per Klick außerhalb jeweils erfolgreich; die Klicks liegen im
    Viewport (`inside=1 down=1 up=1`).
  - Titel: 16:9 (`fails=0`), 21:9 (`fails=0`) und 1280×720 mit
    Touch-Layout (`fails=0`); der Klick auf **Schließen** liegt jeweils im
    Viewport.
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`.
  - Telegraph: Welle 1 `frames=4 of=4`, Welle 9 Schlussblock `frames=2 of=2`,
    Beschwörer `frames=4 of=4`.
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle
    `HUD PROOF DONE`.
- Evidence-Sammlung `Docs/Release/v1.1.39/evidence/` mit 75 Aufnahmen und 6
  Trace-Auszügen aus genau diesem finalen Lauf, Index in
  `Docs/Release/v1.1.39/evidence/INDEX.md`.
- Python-Gates: `package_windows_release.py --verify` (alle vier Pakete PASS),
  `--check-docs` (`DOC_ARTIFACTS_OK`), `--check-reproducible`
  (`REPRODUCIBLE_OK`), `check_character_evidence.py`, `check_progression.py`,
  `check_lobby_ui.py`, `check_doves_and_darts.py`,
  `check_android_release.py --version 1.1.39`
  (`ANDROID_ARTIFACT_OK 1.1.39 arm64-v8a 320440243 C08FCD...`),
  `git diff --check`; `check_release_workflow.py` mit `GITHUB_TOKEN`.
- Android-ARM64-APK nicht auf einem echten Gerät geprüft; die
  Touch-Layout-Prüfung lief über `-ws2mobiletitleproof` auf Windows.

## Finale Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.39.zip` | 476.892.566 | `F3142F7741B173FC26A266759AC4EF568215E4A3B3B6159458A2C1A7FA90C0F1` |
| `WiesbadenSurvivors2-1.1.39-debug-symbols.zip` | 74.882.116 | `4152267467B45D237D87E30F4B8EA3D325ED0684B4DB556A775FE0617A5D1C07` |
| `WiesbadenSurvivors2-1.1.39-engine-extras.zip` | 21.828.121 | `4E7F1F574AD6102EF6605A16EAC37AB9F9455BC3CDE97405CD617505352962BC` |
| `WiesbadenSurvivors2-1.1.39.sha256` | 319 | `CCF3FBC83D08432B186D866A735414E61FF2610AB8E8D5216AECDBBDB7A92356` |
| `WiesbadenSurvivors2-1.1.39-Android-arm64.apk` | 320.440.243 | `C08FCD38B153D99526B5D2212806DF1C161F76EC8723CABF7DBBA6E2956C76E3` |

Die Android-ARM64-APK hat den Versionscode 56, das Paket
`de.wiesbadensurvivors.ws2`, minSdk 26 und targetSdk 36.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.39 published and verified (7 assets)`; alle sieben
  Assets (Windows-ZIP, Android-APK, Debug-Symbole, Engine-Extras, zwei
  Prüfsummen-Sidecars und `SHA256SUMS.txt`) wurden über die GitHub-API mit
  Größe und SHA-256 geprüft. Öffentlich seit 17. Dezember 2026.
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.39

## Bekannte Grenzen

- Der Android-Build wurde gebaut, signiert und über den Proof im Touch-Layout
  geprüft, aber nicht auf einem realen ARM64-Telefon gestartet.
- Die übrigen Punkte aus 1.1.38 bleiben unverändert enthalten.
