# Spawn-Vorwarnung, HUD und 3rd-Person-Kamera nachgebessert – 1.1.38

Stand 17. Dezember 2026. 1.1.38 baut auf dem veröffentlichten 1.1.37 auf und
behebt die im laufenden Spiel gefundenen Punkte: normale Wellen zeigen ihre
Vorwarnfläche wieder als Wellen-Spawn, der Schlussblock bleibt dem Roster-Rest
vorbehalten; HUD-Zeilen und Boss-Leiste überlagern sich nicht mehr und lange
Zahlen passen in den Rahmen; die 3rd-Person-Kamera weicht Wänden, Häusern, dem
Arena-Rand und engen Gassen aus; alle acht Bosse sind texturiert und animiert.

## Änderungen

- **Spawn-Vorwarnung sauber getrennt.** Ein Wellen-Puls wird jetzt einmal
  anhand seines eigenen Zeitfensters eingeordnet: Passt er mit regulären
  Beats hinein, bleibt die ganze Welle auf dem regulären Rhythmus. Nur zu
  lange Pulse wie der Schlussblock der Wellen 9–19 nutzen Catch-up-Beats mit
  größerem Schwung und kürzerem Vorlauf. Welle 1 zeigt „VORWARNUNG · 5 GEGNER
  · 0.5 s“ bis „0.2 s“; Welle 9 zeigt „SCHLUSSBLOCK · 3 GEGNER · 0.2 s“ bis
  „0.1 s“; Beschwörer-Adds zeigen „VORWARNUNG · 1 GEGNER · 0.5 s“ bis
  „0.2 s“.
- **HUD überlagert nicht mehr.** Vorwarnung, Schlussblock und Boss-Leiste
  stehen in eigenen Bereichen und skalieren ihre Texte herunter, statt zu
  überlappen oder aus dem Rahmen zu laufen. Geprüft mit sehr langen Zahlen und
  gleichzeitigem Schlussblock + Boss bei 16:9 und 21:9.
- **3rd-Person-Kamera weicht Geometrie aus.** Die Kamera wird aus Arenawand,
  Häusern und Blöcken herausgehalten und angehoben; enge Gassen in Kurpark
  (244 cm) und Innenstadt (120 cm) sind eigene Prüffälle. Die Umschaltung per
  Taste V und Option „Kamera · 3RD PERSON · AN/AUS“ bleibt über Neustarts
  erhalten.
- **Bosse sichtbar texturiert und animiert.** Alle acht Bosse sind mit
  Idle-Bewegung, Ladeanimation und Glut aufgenommen; Kurhaus und Marktturm
  nutzen ihre bemalten Modelle, die sechs übrigen das Textur-Material.
- **Erhalten aus 1.1.37 und 1.1.36.** Vorab-Spawnhinweise, Boss-Texturen und
  -Animationen, Kamera-Option und Update-Suche aus 1.1.37 sowie T4 für alle 45
  Waffen, Gegner-Schiebe-Fix, Auto-Zielsuche und Shop-Rerolls bleiben
  enthalten.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`, Shipping,
  Editor und BuildCookRun Exit 0; Android `Android package verified`;
  Update-Simulation 1.1.37 → 1.1.38 bestanden
  (`RELEASE_ALL_LOCAL_OK`, `Build/release_all_1.1.38_local.log`).
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.38.log`).
- Proof-Lauf gegen die finale Shipping-EXE: Kamera, Kamera-Persistenz,
  Innenstadt-Gasse `fails=0`; Welle 1, Welle 9 Schlussblock und Beschwörer mit
  vollständigen Frame-Zahlen; 8 Bosse / 24 Boss-Bilder; 8 HUD-Stressbilder bei
  16:9 und 21:9; Titel 16:9 und 21:9 `fails=0`. Die Evidence-Sammlung mit 69
  Aufnahmen und Trace-Auszügen liegt in
  [Docs/Release/v1.1.38/evidence/INDEX.md](evidence/INDEX.md).
- Windows-Paket `WiesbadenSurvivors2-1.1.38.zip`: 476.891.686 Bytes, SHA-256
  `4779CEEB63F3678EBD5B0ADA0DEB3271DFF2A361FDF7156907230ACA98FFA65F`;
  Debug-Symbole 75.581.648 Bytes, SHA-256
  `44F48C5A105247C49A6978A33D58D8323DEA428B47238ECC0B19131771207A06`;
  Engine-Extras 21.828.121 Bytes, SHA-256
  `3425FC5F0186E1669777DB8963538BE25D1E3FC3EAC833CD7C8AC56044C2CBDF`.
  `--verify`, `--check-docs` und `--check-reproducible` bestehen.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.38-Android-arm64.apk`:
  320.434.343 Bytes, SHA-256
  `6EF496F784B8313E27E1CA9EB73238F0CF068D106C42819D18CDF16C907E6F8E`,
  Versionscode 55, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36. Gebaut und verifiziert, aber nicht auf einem Gerät geprüft.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.38 published and verified (7 assets)`; alle sieben
  Assets (Windows-ZIP, Android-APK, Debug-Symbole, Engine-Extras, zwei
  Prüfsummen-Sidecars und `SHA256SUMS.txt`) wurden über die GitHub-API mit
  Größe und SHA-256 geprüft. Öffentlich seit 17. Dezember 2026.
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.38

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.38.md](../../Release-1.1.38.md).
