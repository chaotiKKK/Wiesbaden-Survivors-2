# Wiesbaden Survivors 2 · 1.1.46 (Windows und Android)

Stand 18. Dezember 2026. 1.1.46 räumt den Solo-Einstieg auf, bringt die
Arena-Auswahl für freigeschaltete Arenen zurück und korrigiert den
Touch-Hinweis. Die APK wurde auf einem physischen ARM64-Telefon über 1.1.45
installiert und gestartet. Version 1.1.46, Android-Versionscode 63.

## Das ist neu

- **Solo-Einstieg aufgeräumt.** `EINZELSPIELER` öffnet den Bildschirm
  `EINZELSPIELER` mit `FIGUR UND ARENA WÄHLEN` statt der Koop-Überschrift
  `PARTIE EINRICHTEN`. Team-Boni und die lange Host-/Relay-/LAN-Anleitung
  erscheinen nur noch im Mehrspieler-Modus. Auf dem Telefon sind Abstände und
  Panel-Ränder kompakter, sodass Figur, Arena und Start schneller erreichbar
  sind.
- **Arena-Auswahl zurück.** Die Arena-Zeile ist ein Knopf und wechselt durch
  alle per Profil-Level freigeschalteten Arenen (sieben Arenen, Stufen 1–4).
  Die empfohlene Arena bleibt vorausgewählt; Profil-Level, Bestwelle und die
  nächste Freischaltung bleiben sichtbar. Bei nur einer freigeschalteten Arena
  bleibt der Knopf deaktiviert. Brandmauer bleibt fest an die Innenstadt
  gebunden.
- **Touch-Hinweis korrigiert.** Die Erste-Schritte-Karte nennt auf
  Touch-Geräten `BEWEGUNG · Stick / Steuerkreuz` statt `W A S D`; Desktop
  bleibt bei `WASD`.
- **Erhalten aus 1.1.45:** lesbarer Android-Shop, synchrone
  Spawn-Vorankündigungen mit rund einer Sekunde Vorlauf, ausblendbare
  Einsteiger-Tipps, HUD-Größe 80–140 %, leichtere Wellen 1–4 und die teilbare
  tägliche Herausforderung samt Diagnose-Export.

## Prüfstatus

- Editor-Build `PASS`; Shipping, Editor und BuildCookRun `PASS`
  (`Build/release_all_1.1.46.log`, `RELEASE_ALL_LOCAL_OK`). Automation
  `Automation RunTests WS2`: **158 von 158 bestanden, 0 Fehlschläge**, Exit 0
  (`Build/automation_1.1.46.log`), inklusive neuem Test
  `WS2.UI.Lobby.ArenaSelection` und angepasstem Touch-Hinweis-Test.
- Python: **283 Tests OK** (`skipped=1`); `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`; `check_wave_balance.py` Exit 0;
  Brandmauer-, Progression- und ARM64-Geräteprüfung OK. Windows-Paket:
  `--verify` `PASS` (33 Manifestdateien, 24 Archivdateien, 457,2 MiB ZIP);
  `--check-docs` → `DOC_ARTIFACTS_OK`; `check_android_release.py --version
  1.1.46` → `ANDROID_ARTIFACT_OK`; `git diff --check` Exit 0.
- Android: `PASS Android BuildCookRun`, APK verifiziert (ARM64,
  323.169.179 Bytes); Update-Simulation 1.1.45 → 1.1.46 `PASS`.
- Gerät `24117RK2CG` (Android 17, API 37, arm64-v8a): 1.1.46 per
  `adb install -r` über 1.1.45 installiert (Versionscode 63, Daten erhalten),
  Start `Status: ok`, Vordergrundprozess mit AdrenoGLES-Initialisierung, kein
  Absturz in Logcat. Die Sichtprüfung der neuen Menüs auf dem Telefon stand
  beim Veröffentlichungszeitpunkt wegen aktivem Sperrbildschirm aus; die
  1.1.45-Baseline mit den drei Fehlerbildern ist belegt.

## Downloads und Prüfsummen

- Windows-Paket `WiesbadenSurvivors2-1.1.46-Windows-x64.zip`: 479367203
  Bytes, SHA-256
  `0384779CEE0B2B6DE2625336272EFA42C2384AD9CC0CF8AE720C042E6558B9BE`;
  Debug-Symbole 75572330 Bytes, SHA-256
  `99C673B48EFCFEB4FE11D5E565BEF7822C55466F682AF8ECF94FAECF9F121A8D`;
  Engine-Extras 21828121 Bytes, SHA-256
  `7FBA264548532EBFAEE29A86F872C85E5EBF524FB266A7522E45FC9ECA34B644`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.46-Android-arm64.apk`:
  323169179 Bytes, SHA-256
  `AE45EA0BEA916109E3E24A1F22045F4C7063E4BA8001EA6DE9B6449DF6EB0757`,
  Versionscode 63, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.
- Windows-Delta 1.1.45 → 1.1.46:
  `WiesbadenSurvivors2-1.1.45-to-1.1.46-Windows-x64-delta.zip`, 474895019
  Bytes, SHA-256
  `340011C2DDD2519E63CCC65922B00D0ED46CAB523D1A3AA2BDB06101F49B62B1`.
- GitHub-Release (18. Dezember 2026):
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.46

## Bekannte Grenzen

- Die Sichtprüfung der 1.1.46-Menüs auf dem Telefon war wegen aktivem
  Sperrbildschirm nicht möglich. Installation, Versionswechsel, Start und
  Prozesslauf sind belegt; die neuen UI-Texte und die Arena-Schaltfläche sind
  durch Automation und Quelltextprüfung abgesichert.
- Kein LAN-Test mit zwei realen Geräten (Windows-Host ↔ Android-Gast) und
  keine neue Audio- oder Barrierefreiheitsprüfung; die Rangfolge der nächsten
  Themen steht in [Docs/Naechste-Schritte-20261218.md](../../Naechste-Schritte-20261218.md)
  (auf GitHub: `Docs/Naechste-Schritte-20261218.md`).
- Keine Änderung an Waffen, Gegnern, Wellenkurven oder Binär-Assets.
