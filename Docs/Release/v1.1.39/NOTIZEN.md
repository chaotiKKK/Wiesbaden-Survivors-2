# Wiesbaden Survivors 2 · 1.1.39 (Windows und Android)

Stand 17. Dezember 2026. 1.1.39 behebt den blockierenden „Was ist neu“-Dialog
auf Android. Version 1.1.39, Android-Versionscode 56.

## Das ist neu

- **„Was ist neu“ lässt sich jetzt schließen.** Der Knopf **Schließen** bleibt
  auch auf kleinen Android-Bildschirmen vollständig sichtbar. Die Hinweisliste
  ist scrollbar.
- **Drei Schließwege:** Schaltfläche **Schließen**, die Android-Zurück-Taste
  (oder ESC) und Tippen bzw. Klicken außerhalb des Fensters.
- **Automatisch schließen:** Der Startdialog schließt sich nach 20 Sekunden von
  selbst. Wer das Fenster später über „Was ist neu“ öffnet, behält es offen,
  bis er es schließt.
- **Erhalten aus 1.1.38:** Spawn-Vorwarnung, HUD-Überlagerungsfix,
  3rd-Person-Kamera und die acht texturierten, animierten Bosse.

## Prüfstatus

- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`, Shipping,
  Editor und BuildCookRun Exit 0; Android `Android package verified`;
  Update-Simulation 1.1.38 → 1.1.39 bestanden
  (`RELEASE_ALL_LOCAL_OK`, `Build/release_all_1.1.39_local.log`).
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.39.log`).
- Proof-Lauf gegen die finale Shipping-EXE: `WHATSNEW PROOF DONE fails=0` bei
  1920×1080, 960×540 und 800×450; `closeInside=1`, Auto-Schließen nach
  19,8–19,9 s mit `solo=1 result=PASS`, Schließen per Klick und per Klick
  außerhalb; Titel 16:9, 21:9 und 1280×720 Touch `fails=0`; Kamera, Telegraph,
  Bosse (8/24) und HUD (8 Aufnahmen) bestanden. Alle Proof-Läufe Exit 0. Die
  Evidence-Sammlung mit 75 Aufnahmen und 6 Trace-Auszügen liegt in
  [Docs/Release/v1.1.39/evidence/INDEX.md](evidence/INDEX.md).
- Windows-Paket `WiesbadenSurvivors2-1.1.39.zip`: 476.892.566 Bytes, SHA-256
  `F3142F7741B173FC26A266759AC4EF568215E4A3B3B6159458A2C1A7FA90C0F1`;
  Debug-Symbole 74.882.116 Bytes, SHA-256
  `4152267467B45D237D87E30F4B8EA3D325ED0684B4DB556A775FE0617A5D1C07`;
  Engine-Extras 21.828.121 Bytes, SHA-256
  `4E7F1F574AD6102EF6605A16EAC37AB9F9455BC3CDE97405CD617505352962BC`.
  `--verify`, `--check-docs` und `--check-reproducible` bestehen.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.39-Android-arm64.apk`:
  320.440.243 Bytes, SHA-256
  `C08FCD38B153D99526B5D2212806DF1C161F76EC8723CABF7DBBA6E2956C76E3`,
  Versionscode 56, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36. Gebaut und verifiziert, aber nicht auf einem Gerät geprüft.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.39 published and verified (7 assets)`; alle sieben
  Assets wurden über die GitHub-API mit Größe und SHA-256 geprüft. Öffentlich
  seit 17. Dezember 2026.
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.39

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.39.md](../../Release-1.1.39.md).
