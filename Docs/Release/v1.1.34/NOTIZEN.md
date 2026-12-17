# Wiesbaden-Skyline, Gegner-Kollision und ruhiges UI – 1.1.34 (Windows und Android)

Stand 17. Dezember 2026. 1.1.34 baut auf 1.1.33 auf.

## Was neu ist

- **Neuer Titelbildschirm.** Unten liegt die Wiesbadener Skyline mit
  Marktkirche, Kurhaus, Neroberg und Russischer Kirche, darüber ein weiter
  Himmel mit Wolken. Die alte 3D-Invasions-Ebene mit Untertassen, Lasern und
  Suchscheinwerfern ist entfernt. Titelpanel, Logo, QR-Karte und die untere
  Versionsleiste bleiben.
- **Gegner schieben behoben.** Spielerfiguren laufen nicht mehr durch Gegner
  und schieben sie auch nicht mehr durch die Arena. Die Bewegung bremst an
  lebenden Gegnern und gleitet an ihnen entlang
  (`AWS2Crowd::ResolvePlayerAgainstEnemies`). Die Gegner-Trennung untereinander
  und die Kessel-Lücken bleiben erhalten. Im LAN nutzen Clients die
  replizierten Gegner-Positionen.
- **Einheitliches UI-Design.** Neue, ruhige Texturen für Paneele, Karten und
  Schaltflächen (normal, Hover, gedrückt, deaktiviert, primär) sowie ein neues
  Titel-Logo. Die Palette ist Schiefer, Stahlblau und Messing. Menüs,
  Schaltflächen und Beschriftungen sind zentriert und passen ohne Überlauf in
  ihre Rahmen; lange Texte skalieren per `SScaleBox`. Das gilt für Titel,
  Optionen, Lobby, Heldauswahl, Steuerung, Credits, Teilen, Anleitung,
  Laufmenü, Gamepad-Raster und den kompakten Touch-Titel.
- **Jasmin und Henry.** Die Seite „Was ist neu“ stellt Jasmin und Henry mit
  Screenshots und geprüften Werten vor: Gute Ratschläge durchschlagen bis zu
  fünf Gegner und verlangsamen sie 1,6 bis 2,2 s; die Schimpftirade wirkt im
  Radius 330 mit 12 s Abklingzeit, 2,6 s Verlangsamung, 0,65 s Betäubung,
  Rückstoß 72 und +12 % Angriffstempo für nahe Teammitglieder. Henry beißt
  alle 1,5 s für 6 Schaden zu, verlangsamt 25 % und betäubt 0,12 s; er ist
  unverwundbar.
- **Titel aufgeräumt.** „199X · Geburtstagsedition“ und „PRESS START“ sind
  entfernt. Die untere Leiste zeigt nur noch „Version 1.1.34“ (und bei Bedarf
  „Beta 2“). „Was ist neu“ öffnet eine eigene, scrollbare Seite.
- **Buttonmapping und Gamepad-Layout.** Die Geräte-Reiter, das Gamepad-Raster
  und die Tastenauswahl sind zentriert und überlappen nicht mehr; der
  Touch-Titel passt bei 1920 × 1080 ohne Scrollbalken.
- **Update-Hinweise.** Pfeile in veröffentlichten Versionshinweisen werden für
  die Anzeige durch `->` ersetzt, damit keine fehlenden Glyphen entstehen.
- **Erhalten aus 1.1.33.** Buttonmapping mit Geräte-Auswahl, Touch-Layout,
  dunkle Projektil-Konturen, Heldenvorschau mit Henry und später Horden-Schub
  ab Welle 16 bleiben enthalten.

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
