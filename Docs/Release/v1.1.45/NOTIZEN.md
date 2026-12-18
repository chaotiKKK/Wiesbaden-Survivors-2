# Wiesbaden Survivors 2 · 1.1.45 (Windows und Android)

Stand 18. Dezember 2026. 1.1.45 setzt das Tester-Feedback um: ein Android-Shop,
der die Höhe füllt und lesbar bleibt, synchrone Spawn-Vorankündigungen mit rund
einer Sekunde Vorlauf, ausblendbare Einsteiger-Tipps, eine einstellbare
HUD-Größe und etwas leichtere erste Wellen.
Version 1.1.45, Android-Versionscode 62.

## Das ist neu

- **Android-Shop lesbar und groß.** Der mobile Händler zeigt keine
  Fusionsübersicht und keine Bauhilfe; die Karte nutzt mit kompakteren
  Abständen und Kartenmaßen die verfügbare Bildschirmhöhe (bei 1920×1080 etwa
  1400×1000 px). Schriften, Karten und „Fertig“ bleiben lesbar und
  überlappen nicht.
- **Spawn-Vorankündigungen rechtzeitig und synchron.** Reguläre Wellen-Beats
  kündigen sich 1,10 s vorher an, Catch-up-Beats 0,42 s und Summoner-/Boss-Adds
  0,85 s. Bodenflecken sind 24 % größer, die Streifen breiter und das
  HUD-Warnband zeigt `VORWARNUNG · <Anzahl> GEGNER · <Restzeit>` aus denselben
  replizierten Zeilen wie der Spawn. Angekündigte Gegner werden beim
  Fälligwerden nicht mehr wegen Kamera- oder Spielerabstand verworfen. Die
  Catch-up-Gruppe steigt auf bis zu zehn Gegner, damit die Schlussblöcke der
  Wellen 16–19 rechtzeitig erscheinen.
- **Einsteiger-Tipps ausblendbar.** Die Karte `ERSTE SCHRITTE` in Welle 1 hat
  jetzt den Knopf `Tipp ausblenden`. Ein Klick blendet sie dauerhaft aus; die
  Option `EINSTEIGER-TIPPS · AN/AUS` schaltet sie wieder ein, und
  „Auf Standard zurücksetzen“ stellt den Ursprung wieder her.
- **HUD-Größe einstellbar.** Die Option `HUD-GRÖSSE` bietet 80, 90, 100, 110,
  125 und 140 %. Sie skaliert HUD-Schriften und feste HUD-Maße, nicht Menüs
  oder Spielwelt.
- **Leichtere erste Läufe.** In den Wellen 1–4 erscheinen weniger Gegner
  (Welle 1: 16, Welle 2: 24, Welle 3: 32, Welle 4: 40 Picks statt 24/32/40/48
  zuvor; Basis 8 statt 16). Ab Welle 5 bleibt der Anstieg wie bisher, Waffen
  und Schaden bleiben unverändert.
- **Tages-Herausforderung teilen und Diagnose mit echtem Log.** Die tägliche
  Herausforderung erzeugt einen teilbaren Code
  `WS2-DAILY-1|date=…|seed=…|score=…|wave=…|kills=…|level=…|materials=…`,
  zeigt „Heute: X / Bestwert: Y“ und prüft eingegebene Codes mit klarer
  Meldung. Der Diagnose-Export liest die laufende echte Logdatei mit und
  enthält echte `[LOG]`-Zeilen.
- **Erhalten aus 1.1.44:** Endlosmodus, tägliche Herausforderung,
  Boss-Telegramme und Boss-Fähigkeiten mit Schild, Internet-Koop per Relay,
  Meisterschaft, Backups, Lobby-Kick, Touch-Komfort und alle früheren Punkte.

## Prüfstatus

- Editor-Build `PASS`, `RELEASE_BUILD_OK`; Automation **157 von 157 bestanden,
  0 Fehlschläge** (`Build/automation_feedback4.log`), Exit 0.
- Python: **280 Tests OK** (`skipped=1`); `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`; `package_windows_release.py --version 1.1.45
  --check-docs` → `DOC_ARTIFACTS_OK`; `check_android_release.py --version
  1.1.45` → `ANDROID_ARTIFACT_OK`; `git diff --check` Exit 0 (nur
  CRLF-Hinweise).
- Windows: Shipping, Editor und BuildCookRun `PASS`, `RELEASE_BUILD_OK`
  (`Build/release_all_1.1.45_build.log`); Windows-Paket mit `--verify`
  geprüft (24 Dateien, 457,2 MiB; Debug-Symbole, Engine-Extras und Sidecar
  `PASS`).
- Android: `PASS Android BuildCookRun`, `Android package verified`
  (ARM64, 323.169.651 Bytes; `Build/package_android_1.1.45.log`).
- Gerenderte Proofs (WARP): Optionskarte Desktop/Touch `fails=0`;
  Onboarding Desktop/Mobil `PASS`; Spawn-Sync `PASS` (`lead=1.001`,
  `aliveAfter=4`); mobiler Shop bei 1920×1080 gesichtet; Daily-Share `PASS`.
  Alle Belege:
  [Docs/evidence/tester-feedback-20261218/INDEX.md](../../../evidence/tester-feedback-20261218/INDEX.md).

## Downloads und Prüfsummen

- Windows-Paket `WiesbadenSurvivors2-1.1.45.zip`: 479358056 Bytes,
  SHA-256 `082106F3D8ADFA8899D20FFCCC0E992ABAF6F935DD9C8E5447F1060AE99B01F3`;
  Debug-Symbole `75883859` Bytes, SHA-256
  `8A1D30B41FB158DABA3C94EB02B070E607EC775B2B7FB8831A3C15410BD1C60A`;
  Engine-Extras `21828121` Bytes, SHA-256
  `757860CA710D2B51CF201465992E745091B2A59615C6B3F6F69DD5721D2183D0`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.45-Android-arm64.apk`:
  323169651 Bytes, SHA-256
  `3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2`,
  Versionscode 62, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.
- GitHub-Release (18. Dezember 2026):
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.45

## Bekannte Grenzen

- Kein Test auf einem physischen ARM64-Telefon; die Android-APK wurde nur
  gebaut, signiert und verifiziert. Die UI-Proofs liefen per WARP mit
  Touch-Steuerung im Editor.
- Kein LAN-Test mit zwei realen Geräten für die replizierten
  Spawn-Vorankündigungen.
- `check_wave_balance.py` ist kein CI-Gate, aber auf die 1.1.45-Balance
  angepasst (Pins 37/56/76, Boss-off-W20 905, Hordenpuls-Schwelle 0,75 s)
  und mit `PASS`, Exit 0 grün.
