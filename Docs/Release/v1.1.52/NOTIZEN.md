# Wiesbaden Survivors 2 · 1.1.52 (Windows und Android)

Stand 20. Dezember 2026. 1.1.52 behebt die Boss-Balance-Lücke in Welle 5, die
in der [Fernkampf-Messung vom 19. Dezember](../../Fernkampf-Messung-20261219.md)
aufgefallen war, und macht die 20-Wellen-Kampagne wieder gewinnbar. Version
1.1.52, Android-Versionscode 69.

**Veröffentlichung:** 20. Dezember 2026, 07:49:54 MEZ, öffentliches `latest` mit
neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.52
(Tag `v1.1.52`, Commit `2359504b79bcc78c2eba8d778423951976a55ded`).

## Das ist neu

### Boss-Balance Welle 5

- **Bergbahn startet Phase 1 mit Rally.** Der Bergbahn-Koloss nutzt in Phase 1
  jetzt `rally` statt `bulwark` (Phasen `rally` / `mend` / `blink`). Der
  Schild aus `bulwark` hielt Phase 1 bei Petra rund 9 Sekunden länger und
  kostete sie den Lauf; `rally` stärkt stattdessen die Begleiter. Die globalen
  `bulwark`-Werte bleiben unverändert (Start 16/18/20 %, Cap 28/32/36 %), und
  alle vier Boss-Fähigkeiten kommen weiterhin vor.
- **Sichere Phasensprünge (`blink`).** Statt eines einzigen Sprungziels prüft
  der Boss bis zu zwölf Landepunkte rund um den Spieler. Eine Landung zählt
  nur, wenn der Abstand zum Spieler mindestens
  `max(120, 0,75 × Sprungweite)` beträgt und sich der Boss mindestens
  4 Einheiten bewegt. Ist kein Punkt sicher, setzt der Sprung 1,5 s aus
  (`skipped=no_safe_landing` im Trace). Ein Sprung in die Arena-Ecke auf den
  Spieler ist damit ausgeschlossen.
- **Faire Boss-Salven.** Schüsse aus Boss-Mustern tragen jetzt `bBossVolley`
  und treffen denselben Spieler höchstens einmal pro 0,22 s. Ein
  `cablewhip`-Ring kann nicht mehr mit neun Strahlen im selben Frame
  aufaddieren (vorher 89,61 Schaden in einem Frame). Reguläre Schützen-,
  Spitter- und Bomber-Bolzen sind nicht betroffen.

### Unverändertes Spiel

- Fernkampf-Gegner, Waffen, Gegner-Roster, HUD, Klang, Haptik, Brandmauer,
  LAN-Koop und der ausdrückliche Android-Update-Download entsprechen 1.1.51.
  Die Änderungen aus 1.1.51 (Delta-Helfer unter Windows PowerShell 5.1,
  Upload-Log nur je Lauf) bleiben enthalten.

## Prüfungen und Belege

- **Build und Pakete:** Shipping, Editor und BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`); Android-BuildCookRun
  `PASS`; Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.52 apk_bytes=323299851
  budget_bytes=350000000`; Delta 1.1.51 → 1.1.52 `PASS` (6 geändert,
  0 entfernt, 100.540.813 Bytes, 95,9 MiB); Update-Simulation 1.1.51 → 1.1.52
  `PASS` (Download 582.542.536 Bytes, 30 Einträge, Neustart ohne neue
  Anfrage); `RELEASE_ALL_LOCAL_OK`, Log `Build/release_all_1.1.52_local.log`.
- **Automation:** `Automation RunTests WS2`: **177/177 Success**, 0
  Fehlschläge, Exit 0 (`Build/boss-balance-20261220/automation_full.log`).
- **Kampagnenproofs:** 20 Wellen **2/2 Victory** (Bollwerk/ranged Seed 81201
  und Petra/melee Seed 2026; `Build/boss-balance-20261220/`).
- **Balance-Skripte:** `check_cpp_balance.py` `balanced`,
  `check_wave_balance.py` und `check_progression.py` Exit 0.
- **Python und Android:** Workflow-Module 275 Tests OK (1 übersprungen,
  `Build/python_workflow_1.1.52.log`); `test_release_147_ux` und
  `test_check_android_arm64_device` 26 Tests OK;
  `check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `check_android_release.py --version 1.1.52` `ANDROID_ARTIFACT_OK 1.1.52
  arm64-v8a 323299851
  D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA`.
- **Veröffentlichung:** `RELEASE_ALL_OK  v1.1.52 verified and public (9 assets)`
  (`Build/release_all_1.1.52_publish.log`) und `RELEASE_ALL_OK  verified
  published release v1.1.52` (`Build/release_all_1.1.52_verify.log`); der
  wartende Tag-Lauf `50591536741` wurde abgebrochen, `Python-Tests` auf dem
  Commit `2359504` ist grün (Lauf `50591533887`).

Alle Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.52.md](../../Release-1.1.52.md).

## Offene Punkte

- **Manuelle Spielprüfung:** Die 20-Wellen-Proofs laufen deterministisch
  (60 Hz, Campaign-Proof-AI). Eine manuelle Partie mit der neuen
  Boss-Balance steht aus.
- **Geräteabhängig:** LAN mit zwei echten Geräten, Leistung und Wärme auf dem
  Telefon, echtes In-App-Update auf einem physischen Android-Gerät, hörbare
  Abnahme von Klang und Haptik sowie die vollständige Sichtprüfung der
  1.1.52-APK (Versionscode 69) stehen aus.
- **Keystore-Sicherung:** Der gepinnte Debug-Keystore liegt weiterhin nur auf
  diesem Rechner; eine Sicherung außerhalb des Rechners steht aus.
- **Runner:** Der selbstgehostete Runner `WS2-HP-UE59` ist offline; 1.1.52
  wird deshalb lokal gebaut, geprüft und über denselben Draft-first-Pfad von
  `Tools/release_all.py` veröffentlicht.
