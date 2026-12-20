# QR-Code: Android-Download

Im Windows-Hauptmenü erscheint alle 90 Sekunden für 16 Sekunden ein nicht anklickbarer QR-Code mit Beschriftung „ANDROID-APK DOWNLOAD · MIT DEM HANDY SCANNEN“. Er liegt oben rechts, außerhalb des Laufbands; die helle Ruhezone ist vier Module breit. Auf Android wird kein QR-Code eingeblendet. Das Bild ist fest in Slate aus schwarz-weißen Modulen gezeichnet, ohne externen Bilddienst oder neue Laufzeitabhängigkeit.

Der Code enthält `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk`. Damit er funktioniert, muss jedes relevante öffentliche **normale** GitHub-Release (nicht Pre-Release) zusätzlich zur versionierten APK ein identisches Asset `WiesbadenSurvivors2-Android-arm64.apk` enthalten. Die versionierten Windows-/Android-Assets bleiben für den bestehenden Update-Feed erforderlich. Vor Veröffentlichung SHA-256 des Alias mit der versionierten APK vergleichen; danach URL anonym und mit echtem Download prüfen. GitHub `latest` ignoriert Pre-Releases. Ein älteres normales Release bleibt solange Ziel, bis das neue normale Release samt Alias veröffentlicht wurde.

`python Tools/test_android_download_qr.py` prüft die Matrix gegen die Python-Referenz `qrcode` (optionaler Skip, wenn das Paket fehlt), dekodiert das aus der Matrix gerenderte Bild mit einem echten Decoder (`zxing-cpp`, alternativ `pyzbar`/OpenCV) und prüft die Verankerung von `WS2Share.cpp` und `WS2TitleMenu.cpp`. Das Ziel der URL und der echte APK-Download sind damit ohne Telefon belegt; die Kamera-Sichtprüfung des Slate-Bilds auf einem entsperrten Telefon bleibt offen.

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
- `python -m unittest discover -s Tools -p "test_*.py"` → 292 Tests OK
  (`skipped=2`).

## Decode-Beweis ohne Telefon (19. Dezember 2026)

`Tools/test_android_download_qr.py` prüft jetzt die gesamte Kette bis zum
fertigen Link:

- Die Matrix `WS2AndroidDownloadQr::Rows` wird gelesen und wie in
  `SWS2AndroidDownloadQr::OnPaint` (`WS2TitleMenu.cpp`) als weißes QR-Feld mit
  schwarzen Modulen auf einer dunklen Karte gezeichnet. Der Test prüft, dass
  der Title-Renderer weiterhin `WS2AndroidDownloadQr::Rows`, `::Size` und den
  Header verwendet, und dass `WS2Share.cpp` für Teilen, Kopieren und Telegram
  ausschließlich `WS2AndroidDownloadQr::Url` nutzt (keine zweite URL-Konstante).
- Das gerenderte Bild wird mit dem echten Decoder `zxing-cpp 3.2.2` bei den
  Modulgrößen 2 px, 3 px und 6 px (1× und 3× DPI) dekodiert. Alle drei
  Ergebnisse sind exakt
  `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk`
  und damit identisch zur erwarteten Alias-URL aus
  `release_all.network_asset_names(1.1.47)["android_alias"]` und zum
  Teilen-Link.
- Der Live-Lauf `WS2_QR_LIVE_CHECK=1 python Tools/test_android_download_qr.py`
  ruft die dekodierte URL anonym ab: `QR_LIVE_OK http=200
  bytes=323178899 sha256=29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`.
  Das Beweisbild (`module=3`, 183×183) liegt unter
  [Docs/Release/v1.1.47/evidence/qr_alias_render.png](Release/v1.1.47/evidence/qr_alias_render.png)
  und wird von `zxing-cpp` ebenfalls exakt zur Alias-URL dekodiert.
- Der Standardlauf (`python -B -m unittest -v Tools.test_android_download_qr`)
  überspringt nur den Live-Abruf (ohne `WS2_QR_LIVE_CHECK=1`) und die
  `qrcode`-Referenz, falls `qrcode` fehlt; ohne Decoder werden die
  Decode-Tests sauber übersprungen. Der GitHub-Workflow `Python-Tests`
  installiert `pillow`, `qrcode` und `zxing-cpp` und führt das Modul aus.

Belege: `Build/qr_decode_live_1.1.47.log`,
[Docs/Release/v1.1.47/evidence/INDEX.md](Release/v1.1.47/evidence/INDEX.md).

Weiterhin offen: Die Kamera-Sichtprüfung des QR-Codes auf einem entsperrten
Telefon (kein Gerät angeschlossen); Decode der gerenderten Matrix und echter
APK-Download mit Prüfsumme sind belegt.

## Nachtrag 19. Dezember 2026: öffentliche Alias-Prüfung und Direktdownload

- `Tools/release_all.py` prüft den QR-Alias jetzt nicht nur über die GitHub-API,
  sondern nach der Veröffentlichung und bei `--verify-only` (wenn das Release
  `releases/latest` ist) anonym per HTTP-HEAD auf
  `https://github.com/<repo>/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk`.
  Erwartet werden HTTP 200 und die exakte Asset-Größe aus dem Release; der Check
  wiederholt Netzfehler und eine noch veraltete Alias-Größe mit der
  Release-Retry-Policy und schlägt bei 404 oder abweichender Größe laut fehl.
  Damit ist der historische 404-Fehler direkt im Release-Gate abgedeckt.
- Der Windows-Tag-Workflow führt vor dem Shipping-Build
  `Tools.test_release_flow`, `Tools.test_android_download_qr`,
  `Tools.test_android_update_install`, `Tools.test_download_size` und
  `Tools.test_update_delta` aus; ein Fehler stoppt den Lauf, bevor gebaut oder
  veröffentlicht wird.
- Die Seite `Spiel teilen` bietet unter Windows den dauerhaften Knopf
  `Android-App herunterladen`, der dieselbe Alias-URL im Browser öffnet. Der
  bisherige QR-Ticker im Hauptmenü bleibt unverändert; der Link ist damit auch
  außerhalb des 16-Sekunden-Fensters direkt erreichbar.
- **Öffentliche Prüfsumme zum Alias:** `verify_latest_release` prüft zusätzlich
  anonym per GET `https://github.com/<repo>/releases/latest/download/SHA256SUMS.txt`.
  Die Zeile für `WiesbadenSurvivors2-<Version>-Android-arm64.apk` muss zum
  SHA-256-Digest des Alias-Assets aus der GitHub-API passen; die Antwort ist
  auf 64 KiB begrenzt, Netzfehler und veraltete Prüfsummen werden mit der
  Release-Retry-Policy wiederholt. Damit lässt sich der Alias-Download prüfen:
  `sha256sum WiesbadenSurvivors2-Android-arm64.apk` muss dem Android-Eintrag
  in `releases/latest/download/SHA256SUMS.txt` entsprechen. Die Funktionen
  heißen `probe_public_text` und `verify_public_latest_checksum`; Tests stehen
  in `Tools/test_release_flow.py`.
