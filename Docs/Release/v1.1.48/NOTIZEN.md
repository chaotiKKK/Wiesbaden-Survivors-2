# Wiesbaden Survivors 2 · 1.1.48 (Windows und Android) – Release-Kandidat

Stand 19. Dezember 2026. 1.1.48 ist lokal gebaut und geprüft, aber **nicht
veröffentlicht**: Es gibt keinen Tag `v1.1.48`, keinen GitHub-Lauf und keinen
Upload. Die Pakete, Sidecars, das Delta 1.1.47 → 1.1.48 und `SHA256SUMS.txt`
liegen in `Dist`; 1.1.47 bleibt die zuletzt veröffentlichte Version. Version
1.1.48, Android-Versionscode 65.

## Das ist neu

- **UE-5.9-Tag-Workflow.** Der Tag-Workflow baut und veröffentlicht mit
  Unreal Engine 5.9. Er sucht die Engine in den UE-5.9-Pfaden, prüft
  `Build.version` auf 5.9 und läuft auf dem selbstgehosteten Runner mit dem
  Label `unreal-5.9`.
- **Sichereres Veröffentlichen.** Alle Pakete landen zuerst als Draft. Vor der
  Freigabe als „Latest“ werden Pflicht-Assets, Größen, SHA-256-Werte,
  Prüfsummendateien, der QR-Alias und die APK-v2-Signatur geprüft. Fehlt etwas
  oder ist etwas beschädigt, bleibt das Release Draft; bereits öffentliche
  Releases werden nicht mehr verändert.
- **QR-Download.** Der QR-Code zeigt auf den stabilen APK-Alias
  `WiesbadenSurvivors2-Android-arm64.apk`. Ein Test dekodiert die QR-Matrix aus
  dem Quellstand und prüft die Alias-URL; der Live-Download der 1.1.47-APK ist
  belegt.
- **Unverändertes Spiel.** Waffen, Figuren, Gegner, Arenen, Audio und Content
  bleiben gegenüber 1.1.47 unverändert. Alle Änderungen aus 1.1.47 bleiben
  enthalten: vollständige Audio-/Musikabdeckung mit Lautstärkeregelung,
  Barrierefreiheit mit eigenem Hochkontrast, Textskalierung und Beschriftungen
  sowie die LAN-Beitritts-UX.
- **Version:** 1.1.48, Android-Versionscode 65; `WS2WhatsNew.cpp` enthält einen
  neuen Eintrag `1.1.48`, der 1.1.47-Eintrag bleibt erhalten.

## Lokal gebaute Pakete

- Windows-ZIP `WiesbadenSurvivors2-1.1.48.zip`: 479.371.638 Bytes, SHA-256
  `EE798F5F500CC96346FF03C00FA926189B4E4B82CE86FB9DDCAA6DB757BF65C7`;
  Debug-Symbole 75.565.049 Bytes, Engine-Extras 21.828.121 Bytes, Sidecar
  319 Bytes.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.48-Android-arm64.apk`:
  323.179.191 Bytes, SHA-256
  `081EFF767CFD8BC72B5DAF3546153DEBC3F0D3EAAC82293C8CC99E90F73C960E`,
  Versionscode 65, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36,
  Signatur v2 gültig.
- Delta `WiesbadenSurvivors2-1.1.47-to-1.1.48-Windows-x64-delta.zip`:
  100.450.487 Bytes, SHA-256
  `F512734947AAEA53283EAA912D89540BA0E0FCE2C45ABB21E2C43A3B5FBD4786`
  (6 geändert, 0 entfernt, 95,8 MiB).
- Update-Simulation 1.1.47 → 1.1.48 bestanden; alle Einzelwerte stehen in
  [Docs/Release-1.1.48.md](../../Release-1.1.48.md) und im
  [Evidence-Index](evidence/INDEX.md).

## Prüfungen (Release-Kandidat)

- Lokaler Lauf `release_all.py --version 1.1.48 ... --stop-after-sim` → Exit 0,
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.48 (not published)`.
- Windows-Paket `--verify` → `PASS` (33 Manifestdateien); Python-Gesamtsuite
  310 Tests OK (`skipped=2`); `ReleaseAllTests` 27 Tests OK;
  1.1.47-UX-/Versionsgate 4 Tests OK.
- `check_android_release.py --version 1.1.48`, `--check-docs` und
  `check_release_workflow.py` sind im Evidence-Index belegt.
- Geräteprüfung: `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein ARM64-Gerät und kein
  nutzbarer Emulator angeschlossen).

## Noch offen bis zur Veröffentlichung

- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist registriert und
  online (Version 2.339.1, Labels `self-hosted`, `Windows`, `X64`,
  `unreal-5.9`, `gpu`). Er läuft in der Benutzersitzung; nach einem Neustart
  `C:/WS2-Actions-Runner/run.cmd` starten. Ein Tag-Lauf auf dem Runner steht
  aus.
- **Tag und Veröffentlichung:** `v1.1.48` ist nicht angelegt oder gepusht; der
  GitHub-Lauf und der Upload stehen aus.
- **Geräteabhängige Punkte aus 1.1.47:** LAN mit zwei echten Geräten,
  Leistung/Bildrate/Wärme am Telefon, In-App-Update auf einem physischen Gerät,
  hörbare Audio- und Barrierefreiheitsabnahme sowie Sichtprüfung am Telefon
  bleiben offen.
