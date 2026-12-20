# Wiesbaden Survivors 2 · 1.1.54 (Windows und Android)

Stand 20. Dezember 2026. 1.1.54 ist ein Fehlerbehebungs- und Nachweis-Release:
Der Update-Download prüft vor dem Start den freien Speicherplatz und räumt alte
Teil-Dateien auf, die mobile Wellen-Vorschau ist breiter und die längste
Detailzeile passt hinein. Dazu kommt der reproduzierbare Boss-Balance-Runner.
Die Balance bleibt gegenüber 1.1.53 unverändert. Version 1.1.54,
Android-Versionscode 71.

**Veröffentlichung:** 20. Dezember 2026, 14:58:45 MEZ, öffentliches `latest` mit
neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.54
(Tag `v1.1.54`, Commit `9bd26ad01331b38fc2cd54a9d34aed79ddc204b5`).

## Das ist neu

### Update-Download: Speicherplatz und alte Teil-Dateien

- **Speicherprüfung vor dem Start:** Vor einem Update-Download prüft das Spiel
  auf Windows und Android den freien Speicherplatz. Benötigt werden die noch
  fehlenden Paketbytes plus 16 MiB Reserve
  (`[WS2.Update] PartReserveBytes=16777216`); ein bereits vorhandenes
  `.part`-Paket wird angerechnet.
- **Klare Meldung bei zu wenig Platz:** Reicht der Platz nicht, startet kein
  Download. Das Spiel zeigt „Nicht genug Speicherplatz für Version X: benötigt
  werden Y MB, verfügbar sind Z MB. Bitte Speicher freigeben und erneut
  versuchen.“ Im Log steht
  `WS2 UPDATE download blocked reason=storage ... required=... free=...`.
- **Alte Teil-Dateien:** `.part`-Dateien anderer Pakete werden vor dem Download
  entfernt; das eigene `.part` bleibt für die Fortsetzung erhalten. Kann das
  System den freien Platz nicht melden, bleibt der Transfer wie bisher möglich.
- **Tests:** Die neue Automation `WS2.Update.StorageSpace` prüft Anforderung,
  Grenzfälle, Fortsetzung, Meldung und Aufräumen; der Android-Vertrag in
  `Tools/test_android_update_install.py` sichert die Aufrufe und die Konfiguration.

### Mobile Wellen-Vorschau

- **Breitere Karte:** Auf Touch-Geräten ist die Vorschaukarte 540 statt 520
  Design-Pixel breit; Desktop bleibt bei 600. Die längste Ereignis-Detailzeile
  (`GOLDRAUSCH: Doppelte Materialien in dieser Welle.`) und die längste
  Überschrift (`WELLE 18 · FERNKAMPF · GOLDRAUSCH`) passen vollständig in die
  Karte, ebenso beide Auftrags-Knöpfe mit ihren drei Textzeilen.
- **Erweiterte Proofs:** Die UI-Proofs prüfen Textgröße gegen den gerenderten
  Rahmen (`textFits`, `fits`), die Lage in der Karte (`inCard`) und den
  vollständigen Button-Text. Der Proof-Modus `previewcard` rendert die längste
  Überschrift deterministisch. Belege: `Build/hud-visual-20261220/` (Stage One
  Desktop 33 Checks, Touch 32 Checks; Vorschaukarte je 5 Checks, alle `fails=0`).
- **Testanker:** `WS2.HUD.StageOne.PreviewAndBuildText` verankert die längste
  Detailzeile, den festen Boss-Text und die längste Überschrift.

### Boss-Balance-Nachweis reproduzierbar

- **Runner:** Der getrackte Runner `Tools/run_boss_balance_proofs.py` baut den
  Editor, startet beide 20-Wellen-Kampagnen, führt die Fernkampf-Proofs,
  `WS2.Update`, `WS2.Combat.Boss`, die Balance-Skripte und die isolierte
  `bulwark`-Messung aus und schreibt `EVIDENCE.txt`, `summary.json` und
  `commands.log`. Aufruf:
  `python Tools/run_boss_balance_proofs.py <OUT_DIR>`.
- **Blink-Trace und Tests:** Der Blink-Trace loggt zusätzlich `landingDistance`
  und `minLanding`. Die Tests schärfen das 0,22-s-Salvenfenster (0,21 s
  blockiert, 0,02 s später treffen), pinnen die Konstanten und die
  Bergbahn-Phasenfolge `rally` / `mend` / `blink`. Die 5 Tests in
  `Tools/test_run_boss_balance_proofs.py` sind grün.
- **Unveränderte Balance:** Die reproduzierbaren 20-Wellen-Proofs aus 1.1.53
  gewinnen 2/2 mit denselben Werten (Bollwerk/ranged Seed 81201 und
  Petra/melee Seed 2026; siehe
  [Boss-Balance 20. Dezember 2026](../../Boss-Balance-20261220.md)). Es gibt
  keine Spiel- oder Balance-Änderung in 1.1.54.

### Unverändertes Spiel

- Balance, Gegner, Waffen, Arenen, Klang, Haptik, Brandmauer und LAN-Koop
  entsprechen 1.1.53. Windows lädt Updates weiter automatisch, Android weiter
  nur nach ausdrücklichem Tipp; neu ist die Speicherprüfung vor dem Download.
  Der Vorschau-Override `-ws2proofpreview=...` und der Handle `GetPreviewCard`
  sind auf den Nicht-Shipping-Build begrenzt; die Release-UI-Prüfungen sind
  Shipping-safe und laufen nur über den Proof-Modus.

## Prüfungen und Belege

- **Build und Pakete:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.54
  apk_bytes=323310655 budget_bytes=350000000 headroom_bytes=26689345`; Delta
  1.1.53 → 1.1.54 `PASS` (6 geändert, 0 entfernt, 100.551.287 Bytes,
  95,9 MiB); Update-Simulation 1.1.53 → 1.1.54 `PASS` (Download 582.592.703
  Bytes, 30 Einträge, Neustart ohne neue Anfrage);
  `RELEASE_ALL_LOCAL_OK  local steps passed for v1.1.54 (not published)`,
  Exit 0, Log `Build/release_all_1.1.54_local.log`.
- **Automation:** `Automation RunTests WS2`: **178/178 Success**, 0
  Fehlschläge, Exit 0 (`Build/automation_full_1.1.54.log`), inklusive
  `WS2.Update.StorageSpace` und `WS2.Update` 11/11.
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** 374 Python-Testläufe aus 18 Modulen OK (1 übersprungen;
  `test_release_flow` läuft doppelt geladen,
  `Build/python_workflow_1.1.54.log`); `test_release_147_ux` und
  `test_check_android_arm64_device` 26 Tests OK;
  `test_android_update_install` 18 Tests OK; `test_run_boss_balance_proofs`
  5 Tests OK; `package_windows_release.py --verify` `PASS staged manifest
  files=33`; `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `check_android_release.py --version 1.1.54` `ANDROID_ARTIFACT_OK 1.1.54
  arm64-v8a 323310655
  C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247`.
- **Veröffentlichung:** `RELEASE_ALL_OK  v1.1.54 verified and public (9 assets)`
  (`Build/release_all_1.1.54_publish.log`) und `RELEASE_ALL_OK  verified
  published release v1.1.54` (`Build/release_all_1.1.54_verify.log`); der
  wartende Tag-Lauf `50632739265` wurde abgebrochen, `Python-Tests` auf dem
  Commit `9bd26ad` ist grün (Lauf `50632737401`).

Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.54.md](../../Release-1.1.54.md).

## Offene Punkte

- **Manuelle Spielprüfung:** Die 20-Wellen-Proofs laufen deterministisch
  (60 Hz, Campaign-Proof-AI). Eine manuelle Partie mit der aktuellen
  Boss-Balance steht aus.
- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die vollständige Sichtprüfung der
  1.1.54-APK (Versionscode 71) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.54
  wurde deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht.
