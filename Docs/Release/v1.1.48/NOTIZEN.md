# Wiesbaden Survivors 2 · 1.1.48 (Windows und Android) – Release-Kandidat

Stand 19. Dezember 2026. 1.1.48 ist ein Release-Kandidat und noch **nicht
veröffentlicht**: Es gibt noch keine 1.1.48-Pakete, keinen Tag `v1.1.48` und
keinen GitHub-Lauf. Version 1.1.48, Android-Versionscode 65.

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

## Prüfungen (Release-Kandidat)

- Preflight: `RELEASE_WORKFLOW_PREFLIGHT_OK` (184 gescannte Skripte, zwölf
  Draft-Dry-Run-Szenarien, Doku-Blöcke passen zu `Dist` 1.1.47, sichtbarer
  `SKIP` für das noch nicht gebaute Android-Paket 1.1.48).
- Python: `ReleaseAllTests` 27 Tests OK; CI-Suite 220 Tests OK (`skipped=1`);
  1.1.47-UX-/Versionsgate 4 Tests OK; `py_compile`, YAML-Parsing und
  `git diff --check` OK.
- Belege und offene Schritte stehen in
  [Docs/Release-1.1.48.md](../../Release-1.1.48.md) und
  [Docs/Release/v1.1.48/evidence/INDEX.md](evidence/INDEX.md).

## Noch offen bis zur Veröffentlichung

- **Noch kein 1.1.48-Build:** `Dist` enthält weiterhin die 1.1.47-Pakete.
  Windows-/Android-Paketierung, Update-Simulation, Größen und SHA-256-Werte für
  1.1.48 sowie die Verifikation der 1.1.48-APK stehen aus.
- **Noch kein Tag und kein GitHub-Lauf:** `v1.1.48` ist nicht angelegt oder
  gepusht; für den Tag-Workflow ist noch kein selbstgehosteter
  `unreal-5.9`-Runner registriert.
- **Geräteabhängige Punkte aus 1.1.47:** LAN mit zwei echten Geräten,
  Leistung/Bildrate/Wärme am Telefon, In-App-Update auf einem physischen Gerät,
  hörbare Audio- und Barrierefreiheitsabnahme sowie Sichtprüfung am Telefon
  bleiben offen.
