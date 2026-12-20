# Wiesbaden Survivors 2 · 1.1.53 (Windows und Android)

Stand 20. Dezember 2026. 1.1.53 schließt die Test- und Härtungspunkte aus dem
Audit von 1.1.52 und macht den Boss-Salvenschutz in Koop fair. Die Balance
bleibt unverändert. Version 1.1.53, Android-Versionscode 70.

**Veröffentlichung:** 20. Dezember 2026, 08:54:02 MEZ, öffentliches `latest` mit
neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.53
(Tag `v1.1.53`, Commit `79a5a6c45b869309fde52a183662f2ce885ed30d`).

## Das ist neu

### Boss-Salven in Koop und auf der Projektuhr

- **Koop-Reihenfolge:** Bei einem Boss-Salvenschuss wird ein noch geschützter
  Spieler jetzt übersprungen, damit ein ungeschützter Partner im selben Frame
  getroffen werden kann. Wurde niemand getroffen, wird der Schuss wie bisher
  verbraucht; im Einzelspieler ändert sich nichts. Ausgeschiedene Spieler
  werden aus der Sperrkarte entfernt.
- **0,22-s-Fenster auf der Projektuhr:** Der Salven-Schutz vergleicht nicht
  mehr mit der Weltzeit, sondern mit `BossVolleyClock`, die nur mit den
  gegnerischen Projektilen voranschreitet und mit dem Spiel pausiert. Das
  Verhalten bleibt gleich (ein Treffer je Spieler pro 0,22 s), ist aber ohne
  Eingriff in privaten Zustand prüfbar.

### Mehr automatisierte Tests

- **Blink ohne sicheren Landepunkt:** In einer engen Testarena wird geprüft,
  dass der Boss an seiner Position bleibt, nach 1,5 s erneut versucht und
  `skipped=no_safe_landing` (mit `ability=blink`) in den Trace schreibt.
- **Trefferfenster:** Drei Salvenschüsse im selben Frame treffen nur einmal;
  ein Schuss bei +0,10 s nach dem Treffer wird blockiert; nach +0,25 s trifft
  der nächste wieder. Die Zeit schreitet nur über
  `UpdateEnemyProjectiles(Dt)` fort.
- **Kontrollschuss:** Zwei gewöhnliche Schüsse im selben Frame treffen beide.
- **Koop-Reihenfolge:** Zwei überlappende Spieler werden bei zwei
  Salvenschüssen im selben Frame je einmal getroffen; der geschützte Spieler
  verbraucht den zweiten Schuss nicht vor der Prüfung des Partners.

### Unverändertes Spiel

- Balance, Gegner, Waffen, HUD, Klang, Haptik, Brandmauer, LAN-Koop und der
  ausdrückliche Android-Update-Download entsprechen 1.1.52. Die
  20-Wellen-Proofs liefern identische Werte wie 1.1.52.

## Prüfungen und Belege

- **Build und Pakete:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.53 apk_bytes=323302007
  budget_bytes=350000000`; Delta 1.1.52 → 1.1.53 `PASS` (6 geändert,
  0 entfernt, 100.540.835 Bytes, 95,9 MiB); Update-Simulation 1.1.52 → 1.1.53
  `PASS` (Download 582.528.989 Bytes, 30 Einträge, Neustart ohne neue
  Anfrage); `RELEASE_ALL_LOCAL_OK`, Logs `Build/release_all_1.1.53_local.log`
  und `Build/release_all_1.1.53_local_finish.log`.
- **Automation:** `Automation RunTests WS2`: **177/177 Success**, 0
  Fehlschläge, Exit 0
  (`Build/boss-balance-20261220/automation_full_1.1.53.log`).
- **Kampagnenproofs:** 20 Wellen **2/2 Victory** (Bollwerk/ranged Seed 81201
  und Petra/melee Seed 2026; `Build/boss-balance-20261220/`).
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** Workflow-Module 275 Tests OK (1 übersprungen,
  `Build/python_workflow_1.1.53.log`); `test_release_147_ux` und
  `test_check_android_arm64_device` 26 Tests OK;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `check_android_release.py --version 1.1.53` `ANDROID_ARTIFACT_OK 1.1.53
  arm64-v8a 323302007
  B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B`.
- **Veröffentlichung:** `RELEASE_ALL_OK  v1.1.53 verified and public (9 assets)`
  (`Build/release_all_1.1.53_publish.log`) und `RELEASE_ALL_OK  verified
  published release v1.1.53` (`Build/release_all_1.1.53_verify.log`); die
  wartenden Tag-Läufe `50597233219` und `50597291671` wurden abgebrochen,
  `Python-Tests` auf dem Commit `79a5a6c` ist grün (Lauf `50597230237`).

Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.53.md](../../Release-1.1.53.md).

## Offene Punkte

- **Manuelle Spielprüfung:** Die 20-Wellen-Proofs laufen deterministisch
  (60 Hz, Campaign-Proof-AI). Eine manuelle Partie mit der aktuellen
  Boss-Balance steht aus.
- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die vollständige Sichtprüfung der
  1.1.53-APK (Versionscode 70) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.53
  wird deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht.
