# Wiesbaden Survivors 2 · 1.1.41 (Windows und Android)

Stand 17. Dezember 2026. 1.1.41 bringt ein neues Titelbild und ein neu
angeordnetes Titelmenü. Version 1.1.41, Android-Versionscode 58.

## Das ist neu

- **Neues Titelbild.** Das Gruppenbild mit dem Wiesbadener Team vor der
  Skyline und den fliegenden Untertassen füllt den Titelbildschirm.
- **Menü kompakt am unteren Rand.** Logo und Studio stehen oben links, das
  Menü liegt in drei übersichtlichen Reihen unten. Die Figuren und Gesichter
  bleiben frei sichtbar.
- **QR-Hinweis oben rechts.** Der QR-Hinweis für den Android-Download sitzt
  in der oberen rechten Ecke und überdeckt keine Gesichter.
- **Erhalten aus 1.1.40:** Gegner blockieren die Spielfigur nicht mehr;
  Spielfiguren laufen durch lebende Gegner hindurch.
- **Erhalten aus 1.1.39 und früher:** schließbarer „Was ist neu“-Dialog,
  Spawn-Vorwarnung, HUD, 3rd-Person-Kamera, acht texturierte Bosse und alle
  weiteren Punkte.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`, Shipping,
  Editor und BuildCookRun Exit 0; Android `Android package verified`;
  Update-Simulation 1.1.40 → 1.1.41 bestanden
  (`RELEASE_ALL_LOCAL_OK`, `Build/release_all_1.1.41_local.log`).
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.41.log`), Exit 0.
- Proof-Läufe gegen die finale Shipping-EXE: `WHATSNEW PROOF DONE fails=0` bei
  1920×1080, 960×540 und 800×450; Titel 16:9, 21:9 und 1280×720 Touch
  `fails=0`; Kamera, Telegraph, Bosse (8/24) und HUD (8 Aufnahmen) bestanden.
  Wellen-, Kamera- und Boss-Lane liefen nach Timing-Schwankungen im
  Parallel-Lauf einzeln mit frischem Profil. Evidence mit 79 Aufnahmen und
  7 Trace-Auszügen in
  [Docs/Release/v1.1.41/evidence/INDEX.md](evidence/INDEX.md).
- Windows-Paket `WiesbadenSurvivors2-1.1.41.zip`: 476.874.915 Bytes, SHA-256
  `9EAC91CD88A6DBA04657769F15A4D00556614626444C2F7FB732B19FBA885F37`;
  Debug-Symbole 74.848.675 Bytes, SHA-256
  `8EA90E0D285617895281FC09FC67492CC086A38CA96D0F90569B32D78AD04DEA`;
  Engine-Extras 21.828.121 Bytes, SHA-256
  `CE5ED3E18CD3AB66F12A48AC07A11997F22B7F695B1E48DE91D40141292AA3DD`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.41-Android-arm64.apk`:
  320.427.131 Bytes, SHA-256
  `DBACA4F4493CE3E21E19F3E4DF4E7153E57976C6BD2DACBC263B245719CB3F23`,
  Versionscode 58, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36. Gebaut und verifiziert, aber nicht auf einem Gerät geprüft.

## Veröffentlichung

- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.41
- Die drei Windows-Archive, die Android-APK, zwei Prüfsummen-Sidecars und
  `SHA256SUMS.txt` werden über `release_all.py` veröffentlicht und danach
  über die GitHub-API geprüft.

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.41.md](../../Release-1.1.41.md).
