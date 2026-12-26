# Release 1.1.70

Kurznotiz zur Veröffentlichung: Ergebnisstatistik nach dem Lauf („SCHADEN JE
QUELLE“ mit Schaden und Anteil je Waffe und Schadensweg auf dem
Ergebnis-Bildschirm nach Sieg und Niederlage) und die Option
„Bildschirm-Erschütterung aus“ (Standard: AUS), die Kamera-Impulse durch
Waffen, Treffer, Explosionen und Boss-Aktionen vollständig unterdrückt, ohne
Klang, Treffer-, Schadens- oder Warnfeedback zu ändern. Dazu alles aus 1.1.69
(Grafik-Politur). Details:
[Docs/Release/v1.1.70/NOTIZEN.md](Release/v1.1.70/NOTIZEN.md).

## Artefakte 1.1.70

Endstand aus dem Release-Lauf vom 26. Dezember 2026 (mit Touch-Layout-Fix):

- Windows-ZIP: 427.578.596 Bytes, SHA-256
  `8D2F2D73BF8468D8365D4592195822FFC1ADC41D9F7F856041272B0E064C23B3`.
- Android-APK: 232.951.727 Bytes, SHA-256
  `DFF8F689636E86ABA1E4BB9B717772E802BD2C4665AEDE2F46F703895EE7BC73`.
- Delta 1.1.69 → 1.1.70: 101.504.088 Bytes, SHA-256
  `DAAA9A8C74F864AB38A1116899E4A343E447189F63707B5CC99A41E01FDDBC5B`.
- Debug-Symbole: 76.855.024 Bytes; Engine-Extras: 21.828.121 Bytes;
  Update-Simulation: 531.362.356 Bytes, 30 Einträge, kein neuer Download nach
  Neustart.
- Tests (Endstand): UE-Automation `WS2.` 243 Tests, 0 Fehler; Python-Tests
  443 Tests OK (2 Umgebungs-Skips); `check_touch_controls` 10 Bedienelemente,
  6 Tests.
- Lokaler Lauf: `RELEASE_ALL_LOCAL_OK v1.1.70`, `DOC_ARTIFACTS_OK`; Gerätecheck
  Poco F7 Pro `ANDROID_ARM64_ACCEPTANCE_OK`; Veröffentlichung als
  GitHub-Release `v1.1.70` (Latest).

### Android-APK 1.1.70

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.70-Android-arm64.apk` | 232.951.727 | `DFF8F689636E86ABA1E4BB9B717772E802BD2C4665AEDE2F46F703895EE7BC73` |

Paket `de.wiesbadensurvivors.ws2`, Version 1.1.70, Versionscode 87, minSdk 26,
targetSdk 36, native `arm64-v8a`, v2-Signatur mit dem Release-Signer
`34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`.
