# Release 1.1.48 (Windows und Android) – Release-Kandidat

Stand 19. Dezember 2026. 1.1.48 ist als Release-Kandidat vorbereitet und
**nicht veröffentlicht**: Tag `v1.1.48` ist nicht angelegt oder gepusht, es
gibt keine 1.1.48-Pakete in `Dist` und keinen GitHub-Lauf. `Dist` und die
`DIST_ARTIFACTS`-Blöcke in `README.md`, `AGENTS.md` und
`Docs/LAN_VALIDATION_RUNBOOK.md` beschreiben weiterhin die veröffentlichte
1.1.47.

Gegenüber 1.1.47 ändern sich keine Spielinhalte: Waffen, Figuren, Gegner,
Arenen, Audio und Content bleiben unverändert. Der Kandidat nimmt die Release-
und QR-Nachträge seit dem 1.1.47-Tag auf.

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.48` /
  `Tag=v1.1.48` samt kurzem Release-Notiz-Text;
  `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.48` /
  `StoreVersion=65` (vorher 64); Eintrag `1.1.48` in `WS2WhatsNew.cpp`, der
  Eintrag `1.1.47` bleibt erhalten.
- **Draft-first-Veröffentlichung:** `.github/workflows/windows-release.yml`
  veröffentlicht über `Tools/release_all.py` statt direkt per GitHub-Action.
  Alle Assets landen zuerst in einem Draft. Vor jedem `--latest` prüft
  `publish_release()` Pflicht-Assets, Größe, SHA-256, Prüfsummendateien,
  QR-Alias und APK-v2-Signatur und kontrolliert danach die öffentliche Sicht
  sowie `releases/latest`. Fehler lassen das Release Draft; öffentliche
  Releases werden nur geprüft und nie verändert. Der Checkout nutzt
  `persist-credentials: false`, der Workflow-Token ist nur im Publish-Schritt
  gesetzt.
- **Preflight:** `Tools/check_release_workflow.py` scannt alle verfolgten
  Skripte auf direkte Release-Schreibbefehle (nur `release_all.py` darf
  veröffentlichen), dry-runt zwölf Fehler-/Erfolgsszenarien des
  Draft→Prüfung→Publish-Pfads und prüft Workflow, Kommandos, Doku-Blöcke und
  das Android-Paket. `Tools/test_release_flow.py` deckt Draft-Prüfung,
  Asset-Download, APK-Signatur, Latest-Prüfung und öffentliche
  Unveränderlichkeit mit 27 `ReleaseAllTests` ab.
- **UE-5.9-Tag-Workflow:** Der Workflow läuft auf dem selbstgehosteten Runner
  `unreal-5.9`, sucht UE 5.9 in `UE_ROOT`, `ProgramFiles` und
  `D:\Epic-Unreal\UE_5.9` und prüft `Engine/Build/Build.version` auf 5.9.
  `Tools/release_build.py` nutzt ohne `UE_ROOT` den Standardpfad `UE_5.9`.
  Der Preflight erzwingt Label, Locator und Versionsprüfung und lehnt
  `unreal-5.8`/`UE_5.8` im Workflow ab.
- **QR-Download:** Der QR-Code zeigt auf den stabilen APK-Alias
  `WiesbadenSurvivors2-Android-arm64.apk`; `Tools/test_android_download_qr.py`
  dekodiert die QR-Matrix aus dem Quellstand und prüft Share-Link und
  Alias-URL. Der Live-Download-Nachweis der 1.1.47-APK ist in
  `Docs/Release/v1.1.47/evidence/INDEX.md` dokumentiert.
- **Dokumentation:** Diese Datei, `Docs/Release/v1.1.48/NOTIZEN.md`,
  README-Hinweis auf den Kandidaten und HANDOFF-Abschnitt. Die
  `DIST_ARTIFACTS`-Blöcke bleiben bis zum 1.1.48-Paket bei 1.1.47.
  `Tools/test_release_147_ux.py` prüft den aktuellen Versions-Bump und den
  erhaltenen 1.1.47-Eintrag.
- **Android-Gate im Preflight:** `Tools/check_release_workflow.py` meldet
  sichtbar `SKIP`, solange `Dist` noch kein Android-Paket für 1.1.48 enthält.
  Sobald `Android-1.1.48` oder die versionierte 1.1.48-APK existiert, läuft
  `check_android_release.py --version 1.1.48` vollständig; ein unvollständiges
  1.1.48-Paket schlägt fehl.

## Dateien und Prüfsummen

Noch nicht gebaut. Für 1.1.48 liegen keine Archive, APK, SHA-256-Werte oder
Bytegrößen vor. Die 1.1.47-Werte in `README.md`, `AGENTS.md` und
`Docs/LAN_VALIDATION_RUNBOOK.md` bleiben unverändert, bis der Release-Build
`Dist/Release-1.1.48` und `Dist/Android-1.1.48` erzeugt und die drei
`DIST_ARTIFACTS`-Blöcke mit den dann gemessenen Werten aktualisiert.

## Prüfungen (Release-Kandidat)

- Preflight: `GH_TOKEN` gesetzt, `python Tools/check_release_workflow.py` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK` (184 gescannte Skripte, 12 Draft-Dry-Run-
  Zeilen, Doku-Blöcke passen zu `Dist` 1.1.47, sichtbarer `SKIP` für
  `Android-1.1.48`).
- `ReleaseAllTests`: 27 Tests OK.
- CI-Suite: 220 Tests OK (`skipped=1`).
- 1.1.47-UX-/Versionsgate: 4 Tests OK (aktueller Bump 1.1.48/65 und
  erhaltener 1.1.47-Eintrag).
- `python -m py_compile`, YAML-Parsing und `git diff --check`: OK.
- **Nicht ausgeführt:** UE-Build, Cook, Windows-/Android-Paketierung,
  Update-Simulation, `package_windows_release.py --version 1.1.48 --verify`,
  `check_android_release.py --version 1.1.48`, native Automation, Gerätelauf
  und ein echter Tag-Workflow-Lauf. Dafür fehlen der 1.1.48-Build (und auf
  `D:` mindestens 20 GiB freier Speicher) sowie ein registrierter
  `unreal-5.9`-Runner.

## Offene Schritte bis zur Veröffentlichung

1. Mindestens 20 GiB auf `D:` freimachen und
   `python Tools/check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9 --android`
   bis `UE59_BUILD_ENV_OK` bringen.
2. Lokal `python Tools/release_all.py --version 1.1.48 --ue-root D:/Epic-Unreal/UE_5.9 --stop-after-sim`
   ausführen, `package_windows_release.py --version 1.1.48 --verify`,
   `--check-docs` und `check_android_release.py --version 1.1.48` prüfen.
3. Die drei `DIST_ARTIFACTS`-Blöcke sowie die Größen-/SHA-256-Abschnitte in
   dieser Datei und den Release-Notizen mit den echten 1.1.48-Werten
   aktualisieren; die 1.1.48-Belege ergänzen.
4. Einen registrierten `unreal-5.9`-Runner einrichten (Label `unreal-5.9`,
   `UE_ROOT` setzen) und die Releasereife auf dem geprüften Commit feststellen.
5. Commit und Tag `v1.1.48` pushen, den Tag-Workflow beobachten und das
   veröffentlichte Release mit `--verify-only` prüfen.
6. Die geräteabhängigen Punkte aus 1.1.47 (LAN mit zwei echten Geräten,
   Leistung/Thermik am Telefon, In-App-Update am Gerät, hörbare Abnahme und
   Sichtprüfung am Telefon) bleiben ausdrücklich offen.
