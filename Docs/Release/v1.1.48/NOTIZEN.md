# Wiesbaden Survivors 2 · 1.1.48 (Windows und Android)

Stand 19. Dezember 2026. 1.1.48 nimmt die Release- und QR-Nachträge seit
dem 1.1.47-Tag auf: Der Tag-Workflow baut mit Unreal Engine 5.9,
veröffentlicht alle Pakete zuerst als Draft und prüft vor der Freigabe
Assets, Prüfsummen, QR-Alias und APK-Signatur. Waffen, Figuren, Gegner,
Arenen, Audio und Content bleiben gegenüber 1.1.47 unverändert. Version
1.1.48, Android-Versionscode 65.

**Veröffentlicht:** 19. Dezember 2026 als
[GitHub-Release v1.1.48](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.48)
(`latest`, neun Assets); Tag `v1.1.48` zeigt auf Commit `574cae2`, der
[Tag-Lauf 50479498219](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50479498219)
war erfolgreich.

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
- **Unverändertes Spiel.** Alle Änderungen aus 1.1.47 bleiben enthalten:
  vollständige Audio-/Musikabdeckung mit Lautstärkeregelung, Barrierefreiheit
  mit eigenem Hochkontrast, Textskalierung und Beschriftungen sowie die
  LAN-Beitritts-UX.
- **Version:** 1.1.48, Android-Versionscode 65; `WS2WhatsNew.cpp` enthält einen
  neuen Eintrag `1.1.48`, der 1.1.47-Eintrag bleibt erhalten.

## Prüfungen

- Lokaler Release-Lauf mit Shipping-, Editor- und Windows-Build,
  Android-ARM64-Paket, Delta 1.1.47 → 1.1.48 und Update-Simulation
  1.1.47 → 1.1.48: Exit 0, `RELEASE_ALL_LOCAL_OK`.
- GitHub-Tag-Lauf `50479498219`: erfolgreich nach 50m26s; Draft geprüft,
  Release öffentlich als `latest` mit neun Assets, Windows-Delta 8 geändert,
  0 entfernt, 452,9 MiB, `PASS  APK signature` (v2),
  `PASS  SHA256SUMS.txt`, `PASS  releases/latest = v1.1.48`,
  `RELEASE_ALL_OK  v1.1.48 verified and public (9 assets)`.
- Python-Gesamtsuite 318 Tests OK (`skipped=2`); Release-Flow-Suite 86 Tests
  OK, davon `ReleaseAllTests` 29 Tests OK; 1.1.47-UX-/Versionsgate 4 Tests OK;
  `check_android_release.py --version
  1.1.48` → `ANDROID_ARTIFACT_OK`; `--check-docs` → `DOC_ARTIFACTS_OK`;
  `check_release_workflow.py` → `RELEASE_WORKFLOW_PREFLIGHT_OK`.
- Lokaler Kandidat: Windows-Paket `--verify` → `PASS staged manifest
  files=33`; Android-APK Versionscode 65, Paket `de.wiesbadensurvivors.ws2`,
  minSdk 26, targetSdk 36, Signatur v2 gültig; Delta 6 geändert, 0 entfernt,
  95,8 MiB.
- Genaue Größen, SHA-256-Werte und Belege stehen in
  [Docs/Release-1.1.48.md](../../Release-1.1.48.md) und unter
  [Docs/Release/v1.1.48/evidence/INDEX.md](evidence/INDEX.md).

## Offen und geräteabhängig

- **LAN mit zwei echten Geräten:** Windows-Host und Android-Gast im selben
  WLAN, zwei Wellen, Lobby/Kick/Reconnect und Spawn-Synchronität mit Logs auf
  beiden Geräten.
- **Leistung, Bildrate und Wärme auf dem Telefon:** Messreihe über drei
  Wellen mit `gfxinfo`/Frametimes und Temperatur; Auto-Qualität und
  Startstufe bleiben ohne Geräteprüfung unbestätigt.
- **In-App-Update auf physischem Gerät:** Update-Suche, Download, Fortschritt,
  Wiederaufnahme und Neustart über den Update-Banner sind auf Desktop und in
  der Simulation belegt, nicht auf dem Telefon durchgespielt.
- **Hörbare Audio- und Barrierefreiheitsabnahme mit echtem Finger /
  Farbsehschwäche:** Lautstärke- und Balanceprüfung auf Telefonlautsprecher,
  Laptop und Kopfhörer sowie Linkshänder-/140-%-HUD-Lauf und
  Kontrast-/Blitzprüfung im Gefecht stehen noch aus.
- **Geräte- und Sichtprüfung am Telefon:** Die 1.1.48-APK wurde auf dem Poco
  `f030379a` per `adb install -r` installiert (`Success`, Exit 0, 14 s). Der
  frühere read-only `check_android_arm64_device.py`-Lauf meldete
  `ANDROID_ARM64_ACCEPTANCE_OK`, belegte aber nur Gerät und APK-Datei. Das
  Skript ist jetzt der vollständige Abnahmecheck (Version 1.1.48/65,
  APK-Hash, Kaltstart, stabiler Vordergrund, kein Crash/ANR; sonst Exit 1 mit
  differenziertem Urteil); 22 Vertragstests sind grün, der reale Lauf ohne
  Gerät endete mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1). Direkt nach
  der Installation war das Telefon nicht mehr per USB/ADB verbunden.
  Versionsabfrage nach der Installation, App-Start, Hash-Nachweis, Testplan
  und Sichtprüfung stehen daher aus; exakte Befehle und Belege stehen in
  `Docs/evidence/android-device-20261219/INDEX.md`.
