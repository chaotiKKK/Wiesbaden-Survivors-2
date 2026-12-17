# Wiesbaden-Skyline, Gegner-Kollision und ruhiges UI – 1.1.34 (Windows und Android)

Stand 17. Dezember 2026. 1.1.34 baut auf dem veröffentlichten 1.1.33 auf und
bündelt die Änderungen seit diesem Release: neue Gegner-Kollision, neuer
Titelbildschirm mit Wiesbadener Skyline, einheitliches UI-Design, die
Jasmin-und-Henry-Seite sowie aufgeräumte Menüs und Buttonmapping-Seiten.

## Änderungen

- **Gegner-Kollision.** `AWS2Crowd::ResolvePlayerAgainstEnemies` hält die
  Spielfigur aus lebenden Gegnern heraus: Die Figur wird an ihnen gebremst und
  gleitet an ihnen entlang, statt sie zu verschieben. `ResolveOverlapsOnce`
  verschiebt Gegner nicht mehr vom Spieler weg; Gegner-Trennung und
  Kessel-Lücken bleiben erhalten. Im LAN werden die replizierten
  Gegner-Positionen (`FWS2NetEnemy`, inklusive `bFlying`) genutzt.
- **Titelbildschirm.** `SWS2TitleBackdrop` lädt das neue Panorama
  `Content/Data/TitleWiesbaden.jpg`: unten die Wiesbadener Skyline mit
  Marktkirche, Kurhaus, Neroberg und Russischer Kirche, darüber Himmel mit
  Wolken. Die alte 3D-Invasions-Ebene (`SWS2TitleInvasionAlpha`) und die
  animierten Suchscheinwerfer, Sterne und Feuerwerke sind entfernt. Titelpanel,
  Logo, QR-Karte und Versionsleiste bleiben.
- **UI-Design.** Neue Texturen in `Content/Data/UI/` für Paneele, Karten,
  Schaltflächen (normal, Hover, gedrückt, deaktiviert, primär) und Titel-Logo.
  `WS2InterfaceStyle` nutzt Schiefer, Stahlblau und Messing; Menüs,
  Schaltflächen und Beschriftungen sind zentriert und gegen Überlauf per
  `SScaleBox` gesichert. Betroffen sind Titel, Optionen, Lobby, Heldauswahl,
  Steuerung, Credits, Teilen, Anleitung, Laufmenü, Gamepad-Raster und der
  kompakte Touch-Titel.
- **Jasmin und Henry.** `WS2WhatsNew::FReleaseInfo` und `FindReleaseInfo`
  liefern die strukturierte Seite „Was ist neu“ mit zwei Screenshots
  (`Content/Data/Guide/jasmin_henry.jpg`, `henry_einsatz.jpg`) und geprüften
  Werten zu Guten Ratschlägen, Schimpftirade und Henrys Biss.
- **Titel aufgeräumt.** „199X · Geburtstagsedition“ und „PRESS START“ sind
  entfernt; die untere Leiste zeigt nur „Version 1.1.34“ und optional „Beta 2“.
- **Buttonmapping und Gamepad-Layout.** Geräte-Reiter, Gamepad-Raster und
  Tastenauswahl sind zentriert und überlappen nicht mehr; der Touch-Titel passt
  bei 1920 × 1080 ohne Scrollbalken.
- **Update-Hinweise.** `WS2UpdateService::SanitizeReleaseNotes` ersetzt Pfeile
  in Versionshinweisen durch `->`.
- **Erhalten aus 1.1.33.** Buttonmapping, Touch-Layout, Projektil-Konturen,
  Heldenvorschau mit Henry und später Horden-Schub ab Welle 16.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/edit_build_1134_final.log`).
- Automationstests: `WS2.Movement.EnemyBlock`, `WS2.Movement.HitchSafety` und
  `WS2.Combat.Crowd.KesselGaps` bestanden
  (`Build/automation_movement_1134.log`).
- Titel-UI-Test 1280 × 720 und 1024 × 768: 62 PASS, 0 FAIL, keine fehlenden
  Glyphen (`Build/uitest_load_1280.log`, `Build/uitest_load_1024.log`,
  `Build/UiLoad1280`, `Build/UiLoad1024`, `Build/verify_title_uitest_1134.log`).
- Menütest: `WS2 MENUTEST RESULT pass=1 fails=0` (`Build/menu_test_1134.log`).
- Shop-Klicktest: `WS2 SHOPTEST RESULT pass=1 buy=1 reroll=1 reserve=1
  reserveTested=1 ready=1` (`Build/shop_test_1134.log`).
- Sichtbeleg Titelbildschirm 1280 × 720: Wiesbadener Skyline unten, Wolkenhimmel
  oben, Menü und QR-Karte lesbar (`Build/UiLoad1280/UiFocus_0_initial.png`).
- Windows Shipping, Editor und BuildCookRun: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`,
  `BUILD SUCCESSFUL` (`Build/release_all_1.1.34_local.log`), Ausgabe
  `Dist/Release-1.1.34/Windows/WiesbadenSurvivors2.exe`.
- Android ARM64 Shipping: `Android package verified`
  (`D:/WS2-Android-1.1.34/WiesbadenSurvivors2-Android-arm64.apk`, Version
  1.1.34, Versionscode 51, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36).
- Update-Simulation 1.1.33 → 1.1.34: bestanden, Download, SHA-256 und
  Installation geprüft (`RELEASE_ALL_LOCAL_OK`, noch nicht veröffentlicht).

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.34.zip` | 454.763.240 | `534884FD6CBD028CB016DCE8EE6F85EDCE0D5F5F81A349A43338B03E1D3AEA76` |
| `WiesbadenSurvivors2-1.1.34-debug-symbols.zip` | 75.401.182 | `3E08252198C5067F8A2A477801768AD639438420E4DB6822135FA64511F2B6A7` |
| `WiesbadenSurvivors2-1.1.34-engine-extras.zip` | 21.828.121 | `6E49F4CB49024B121C24049DC94D289589D2499792B09EF519DA6DBB34D94E45` |
| `WiesbadenSurvivors2-1.1.34.sha256` | 319 | `C691DCFEA0D536BA5EFA64E2D7D1764865A61BE552FFEEF1C49A506FA7ADCD71` |
| `WiesbadenSurvivors2-1.1.34-Android-arm64.apk` | 297.856.015 | `5540C288AD55B1AA47A718F8B4A82DDDA8B25D6B06C4AF9E96C7352A58B3EAC4` |


Android: Versionscode 51, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.34-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.34-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei. Die Veröffentlichung ist mit Tag `v1.1.34`
auf GitHub erfolgt und über die API geprüft (7 Assets, Größe und SHA-256).

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.34 published and verified (7 assets)`
  (`Build/release_all_1.1.34_publish.log`, Exit 0).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.34
- Sieben Assets über die API geprüft: Größe und SHA-256 stimmen mit den lokalen
  Dateien überein (Windows, Android, Debug-Symbole, Engine-Extras, Prüfsummen).

## Bekannte Grenzen

- **Kein Android-Gerätetest für 1.1.34.** Die Änderungen wurden im
  Windows-Editor und im Windows-Touch-Layout geprüft, nicht auf einem Handy.
- Die Gegner-Kollision ist über Automationstests und Quelltext belegt, nicht
  über einen neuen menschlichen Spieltest. Fliegende Gegner und laufende
  Boss-Angriffe blockieren die Spielfigur weiterhin nicht.
- Im LAN gleitet die lokale Vorhersage an den zuletzt replizierten
  Gegner-Positionen entlang; der Server bleibt maßgeblich.
- Der GitHub-Workflow `windows-release.yml` bleibt auf dem selbst gehosteten
  `unreal-5.8`-Runner stehen und wurde nicht ausgeführt; gebaut und
  veröffentlicht wurde lokal mit UE 5.9 über `Tools/release_all.py`.
