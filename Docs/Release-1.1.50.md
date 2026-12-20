# Release 1.1.50 (Windows und Android)

Stand 20. Dezember 2026. 1.1.50 ist **veröffentlicht** mit Bresche- und
Splitter-System, sichtbarer Bresche-Druckanzeige, Klang und Haptik,
überarbeiteter Charakter- und Waffenbewegung, belastbarer Build-Leiste sowie
dem ausdrücklichen Android-Update-Download. Version 1.1.50, Android-Versionscode
67. Die Pakete wurden lokal mit `Tools/release_all.py` gebaut, geprüft und
über denselben Draft-first-Pfad veröffentlicht, weil der self-hosted Runner
`WS2-HP-UE59` offline ist.

Änderungen und Prüfungen im Detail stehen in
[Release-Notizen 1.1.50](Release/v1.1.50/NOTIZEN.md). Die Paketwerte unten
stammen aus dem lokalen Lauf `RELEASE_ALL_LOCAL_OK` (Log
`Build/release_all_1.1.50_local.log`).

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.50` / `Tag=v1.1.50`
  samt kurzem Release-Notiz-Text; `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.50` / `StoreVersion=67` (vorher 66); Eintrag `1.1.50`
  in `WS2WhatsNew.cpp`, die Einträge ab 1.1.47 bleiben erhalten.
- **Bresche und Splitter:** Druck aus tatsächlich entzogenen HP; nach 4 Sekunden
  brüchig mit ×1,30 HP-Schaden, kurzer Betäubung für Nicht-Bosse und
  Ketten-Splittern im Radius 170; Status-Bit 32 und sechste Glyphe „Brüchig“;
  12-Segment-Druckanzeige am Gegner mit `BreschePct` im Snapshot; Schwellen-Floor
  für schwache Gegner von 14 auf 6; zwölf neue Klang-Cues und drei
  Haptik-Ereignisse.
- **Charakter und Waffen:** Stage-3-Charakteranimation mit weichen Übergängen
  zwischen Leerlauf, Gehen und Laufen, Ausweichen, Treffer-Flinch und
  Bewegungsausrichtung; aktive und getragene Waffen folgen dem aktuellen Ziel
  statt dem letzten Schuss; prozedurale Szenenklang-Ebene.
- **Build-Leiste und HUD:** `BuildSynergyText` mit Zeichenzahl-Schwellen ist
  durch getrennte Widgets für Titel, Zustand, „NÄCHSTE STUFE“ mit geschütztem
  Leerzeichen und dynamische Hinweiszeilen ersetzt; Hinweise werden an
  Doppelpunkt und `, ` (dezimal-sicher) geteilt; Waffen- und Hinweiszeilen
  wachsen zur Laufzeit ohne feste Obergrenze; mobile, LowVision- und
  Textskalierungsfehler behoben.
- **Android-Update:** Manueller Download nach Tipp auf `HERUNTERLADEN` mit
  Größen- und WLAN-Hinweis, Zustimmung je Release-Marke
  (`WS2UpdateConsent.h`, `WS2.Update.AndroidConsent`), dynamische
  Knopfaufschrift auch im Brandmauer-Banner; Windows lädt weiter automatisch.
- **Release-Pfad:** Öffentliche Prüfsumme des QR-Alias-Links in
  `Tools/release_all.py`; Testgate um `test_android_update_install`,
  `test_download_size` und `test_update_delta` erweitert; Geräteabnahme-Default
  auf 1.1.50 (67) aktualisiert.

## Veröffentlichte Assets

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.50-Windows-x64.zip` | 479.456.314 | `D7D886C6B426E83D1FB25A00C2BEF53C0B8D05EA917BBDCE4DEB6AEF2DC721E4` |
| `WiesbadenSurvivors2-1.1.50-Windows-x64.sha256` | 109 | `7D7BEC15F45EC6FD7F088D2090C02B3B73C2AC8C4093730A627FB5F22A06EDFE` |
| `WiesbadenSurvivors2-1.1.50-Android-arm64.apk` | 323.295.823 | `FC98574AD99D9C32282D71D33E17359069A8FF7E2BDE739A117D40AEE01D1064` |
| `WiesbadenSurvivors2-1.1.50-Android-arm64.sha256` | 111 | `A4DDF7D386E9DBB750BAF540F6D5D6288E10649DC17166D207790D4EED5AC0C1` |
| `WiesbadenSurvivors2-1.1.50-debug-symbols.zip` | 76.307.125 | `26C31261A9FA206BAD64CAC1F4BB9645B712EACA450C349258E87F3D04274094` |
| `WiesbadenSurvivors2-1.1.50-engine-extras.zip` | 21.828.121 | `CE8B085E93BDB45CC50705C7AC6D47BDDB40EEE472F50F495889FFB3744941E6` |
| `WiesbadenSurvivors2-Android-arm64.apk` (QR-Alias) | 323.295.823 | `FC98574AD99D9C32282D71D33E17359069A8FF7E2BDE739A117D40AEE01D1064` |
| `WiesbadenSurvivors2-1.1.49-to-1.1.50-Windows-x64-delta.zip` | 102.021.595 | `56EFA61F5C5C9447041F7C00AEB7E7F7B6E5C45E027D8E567C77AC6FFAFB5807` |
| `SHA256SUMS.txt` | 220 | `526C6BE572DAB79E4B6E0F3B6837586C2105E95B238382944B6E16D303666891` |

`SHA256SUMS.txt` listet die Windows-ZIP und die versionierte Android-APK mit
denselben Digests; die beiden Sidecars nennen jeweils eine Datei mit `*`. Der
QR-Alias ist bytegleich mit der versionierten APK.

Die lokale Spiegelung in `Dist` enthält zusätzlich die Staging-Ordner
`Release-1.1.50` und `Android-1.1.50`, die versionierten Sidecars und die
Alias-Seitendatei `WiesbadenSurvivors2-Android-arm64.apk.sha256` (104 Bytes,
SHA-256 `FE8CFC9DA8CEA7211BBB2C7E81A040935001EAE7F39EC5EAD435C8557426B93D`).

## Android-APK

- Paket `de.wiesbadensurvivors.ws2`, Version `1.1.50`, Versionscode 67,
  minSdk 26, targetSdk 36, ABI `arm64-v8a`, Texturformat `ETC2`.
- 323.295.823 Bytes, SHA-256
  `FC98574AD99D9C32282D71D33E17359069A8FF7E2BDE739A117D40AEE01D1064`.
- Signatur: APK Signature Scheme v2 gültig, ein Signer, Zertifikat
  `C=US, O=Android, CN=Android Debug`, SHA-256
  `34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`
  (gepinnt in `Tools/package_android.py`).
- Download-Größenbudget: 323.295.823 Bytes bei Budget 350.000.000 Bytes,
  26.704.177 Bytes Luft (`DOWNLOAD_SIZE_OK 1.1.50`).
- `python Tools/check_android_release.py --version 1.1.50` prüft APK, Receipt,
  Fingerprint, Sidecar und Release-Dokumente.

## Windows und Delta

- Windows-ZIP 479.456.314 Bytes, SHA-256
  `D7D886C6B426E83D1FB25A00C2BEF53C0B8D05EA917BBDCE4DEB6AEF2DC721E4`.
- Debug-Symbole 76.307.125 Bytes und Engine-Extras 21.828.121 Bytes.
- Delta `1.1.49 → 1.1.50`: 102.021.595 Bytes (97,3 MiB), SHA-256
  `56EFA61F5C5C9447041F7C00AEB7E7F7B6E5C45E027D8E567C77AC6FFAFB5807`;
  8 geänderte und 0 entfernte Dateien.

## Build und Prüfungen

- **Release-Build:** Shipping `PASS`, Editor `PASS`, BuildCookRun `PASS`,
  `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`; Staging
  `Dist/Release-1.1.50/Windows/WiesbadenSurvivors2.exe`.
- **Windows-Paket:** `package_windows_release.py --verify` PASS (33
  Manifestdateien), `--check-docs` `DOC_ARTIFACTS_OK`.
- **Android:** `PASS Android BuildCookRun`, `Android package verified`,
  anschließend Download-Größen-Gate, Receipt und APK-v2-Signatur bestanden.
- **Automation:** `Automation RunTests WS2` → **177/177 `Success`**, 0
  Fehlschläge, Exit 0 (`Build/automation_1.1.50_full.log`), inklusive
  `WS2.Update.AndroidConsent`, `WS2.Combat.HeroAnimation.StageThreeTransitions`,
  `WS2.Combat.CharacterMotion.StageThreeTransitions`,
  `WS2.Audio.StageThree.ProceduralLayer`, `WS2.Combat.Bresche.CrowdIntegration`,
  `WS2.Movement.BodyFacing`, `WS2.HeroRunAttackContinuity` und
  `WS2.HUD.StageOne.PreviewAndBuildText`.
- **HUD-Proofs (vor dem Versions-Bump, gleicher Code):** `stageone` mit
  Leonidas 26 Checks, Sebastian/Unterstützung 26, TextPercent 135 % 26,
  Touch/Mobil 25, LowVision 160 % 26 und Touch/Mobil mit aktivem
  Synergie-Zustand 25 – alle `PASS`, 0 Fehler, inklusive Welle-4-Event-Vorschau
  und `textInside=1`; `death` 3 Checks `PASS`. Belege unter
  `Build/hud-visual-20261219/`.
- **Update-Simulation:** 1.1.49 → 1.1.50 `PASS` (Download 582.679.317 Bytes,
  SHA-256 `01c543ad6fb602c51c29e73da6be43ba52ee178be99c97f7b33997bc088a62e6`,
  30 Einträge entpackt, Neustart ohne neue Download-Anfrage).
- **Python:** Release-, Update-, QR-, Größen-, Delta- und Geräte-Tests grün
  (`Build/python_release_1.1.50.log`); `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Lokaler Gesamtlauf:** `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.50
  (not published)`, Exit 0, Log `Build/release_all_1.1.50_local.log`.

## Veröffentlichung

1.1.50 ist seit dem 20. Dezember 2026, 01:42:10 MEZ
(`published_at=2026-12-20T00:42:10Z`), als öffentliches `latest` mit neun Assets
unter https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.50
veröffentlicht. Tag `v1.1.50` zeigt auf Commit
`446df1e78b7a5f2315e132f5ac2ce563d8f500c8`. Die Veröffentlichung lief lokal
über `python Tools/release_all.py --version 1.1.50 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.50 --skip-build --skip-package --skip-sim`
(Draft anlegen, alle Assets hochladen, Größe, SHA-256, Prüfsummen, QR-Alias,
APK-v2-Signatur und `releases/latest` prüfen, erst dann `--latest` setzen);
Log `Build/release_all_1.1.50_publish2.log` endet mit
`RELEASE_ALL_OK  v1.1.50 verified and public (9 assets)`. Ein erster
Upload-Versuch brach mit HTTP 408 ab; der wiederholte Lauf lud alle Assets
vollständig hoch. Die unabhängige Nachprüfung
`python Tools/release_all.py --version 1.1.50 --verify-only --android-out
C:/WS2-Android-1.1.50` meldete `RELEASE_ALL_OK  verified published release
v1.1.50` (`Build/release_all_1.1.50_verify.log`). Der Tag-Workflow-Lauf
`50558114838` wartete auf den offline gegangenen Runner `WS2-HP-UE59` und wurde
abgebrochen; gebaut und veröffentlicht wurde deshalb lokal. Der nachgelagerte
Branch-Commit `d47663d` behebt zwei Werkzeugprobleme (Delta-Entpacken unter
Windows PowerShell 5.1/.NET Framework 4.8 und Upload-Log-Retry), ist nicht
Teil des Tags `v1.1.50` und in 1.1.51 enthalten.

## Offene Punkte

- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die vollständige Sichtprüfung der
  1.1.50-APK (Versionscode 67) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Bresche im Spiel:** Die Druckanzeige ist regel-, Snapshot- und
  client-pulsgetestet; Playtest im Getümmel und Mischbewertung der neuen Cues
  stehen aus.
