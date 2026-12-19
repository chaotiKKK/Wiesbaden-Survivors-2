# QR-Code: Android-Download

Im Windows-Hauptmenü erscheint alle 90 Sekunden für 16 Sekunden ein nicht anklickbarer QR-Code mit Beschriftung „ANDROID-APK DOWNLOAD · MIT DEM HANDY SCANNEN“. Er liegt oben rechts, außerhalb des Laufbands; die helle Ruhezone ist vier Module breit. Auf Android wird kein QR-Code eingeblendet. Das Bild ist fest in Slate aus schwarz-weißen Modulen gezeichnet, ohne externen Bilddienst oder neue Laufzeitabhängigkeit.

Der Code enthält `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk`. Damit er funktioniert, muss jedes relevante öffentliche **normale** GitHub-Release (nicht Pre-Release) zusätzlich zur versionierten APK ein identisches Asset `WiesbadenSurvivors2-Android-arm64.apk` enthalten. Die versionierten Windows-/Android-Assets bleiben für den bestehenden Update-Feed erforderlich. Vor Veröffentlichung SHA-256 des Alias mit der versionierten APK vergleichen; danach URL anonym und mit echtem Download prüfen. GitHub `latest` ignoriert Pre-Releases. Ein älteres normales Release bleibt solange Ziel, bis das neue normale Release samt Alias veröffentlicht wurde.

`python Tools/test_android_download_qr.py` prüft Matrix, hinterlegte Adresse und Ruhezone; benötigt das Python-Paket `qrcode`. Das beweist weder das öffentliche Ziel noch die Scanbarkeit des tatsächlichen Slate-Bilds. UE-Kompilierung, Windows-Sichtprüfung/QR-Scan (verschiedene Bildschirmauflösungen) und tatsächlicher APK-Download sind offen.

## Ursache und Behebung (19. Dezember 2026)

Der QR-Code im Windows-Client führte ins Leere: Die feste URL
`releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk` antwortete mit
HTTP 404, weil das Release v1.1.47 (und die Releases davor) nur die versionierte
APK `WiesbadenSurvivors2-1.1.47-Android-arm64.apk` enthielt. `Tools/release_all.py`
lud nur die versionierten Namen hoch und prüfte das Alias-Asset nicht, obwohl
dieses Dokument es verlangt.

Behoben:

- `Tools/release_all.py` führt `WiesbadenSurvivors2-Android-arm64.apk` als
  Pflicht-Asset `android_alias` in `network_asset_names`, erzeugt es in
  `prepare_upload_assets` aus derselben APK und prüft in `verify_published`,
  dass es vorhanden ist und denselben SHA-256 wie die versionierte APK hat.
  `--verify-only` erwartet seither neun Assets.
- `Tools/test_release_flow.py` prüft Aufnahme und Digest-Gleichheit sowie die
  Fehlerfälle fehlendes und abweichendes Alias-Asset.
- Das Alias-Asset `WiesbadenSurvivors2-Android-arm64.apk` wurde dem
  öffentlichen Release v1.1.47 hinzugefügt: 323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`,
  identisch zur versionierten APK.
- Anonymer Download über die QR-URL: HTTP 200, 323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`.
  `python Tools/release_all.py --version 1.1.47 --android-out
  Dist/Android-1.1.47 --verify-only` → Exit 0,
  `RELEASE_ALL_OK verified published release v1.1.47` (neun Assets);
  `releases/latest` bleibt `v1.1.47`.
- `python -m unittest discover -s Tools -p "test_*.py"` → 289 Tests OK
  (`skipped=1`).

Weiterhin offen: Die Kamera-Sichtprüfung des QR-Codes auf einem entsperrten
Telefon (kein Gerät angeschlossen); das Ziel der QR-URL ist per echtem Download
und Prüfsumme belegt. Belege:
[Docs/Release/v1.1.47/evidence/INDEX.md](Release/v1.1.47/evidence/INDEX.md).
