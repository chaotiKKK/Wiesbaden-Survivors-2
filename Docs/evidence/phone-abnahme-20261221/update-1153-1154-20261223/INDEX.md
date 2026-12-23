# In-App-Update 1.1.53 → 1.1.54 am Poco F7 Pro (23. Dezember 2026)

## Ergebnis

Der In-App-Update-Weg von **1.1.53 (Code 70)** auf **1.1.54 (Code 71)** wurde am
23. Dezember 2026 auf dem Poco F7 Pro (`f030379a`, Paket
`de.wiesbadensurvivors.ws2`) durchlaufen: Update-Hinweis, WLAN-Download mit
Abbruch und Fortsetzen, Systemdialog und Installation auf die veröffentlichte
1.1.54-APK sind belegt. Das Telefon stand vor dem Test auf 1.1.55 (Code 72) und
wurde danach per In-App-Update wieder auf 1.1.55 zurückgebracht; Endstand ist
die veröffentlichte 1.1.55-APK mit unveränderten Spielständen und
Original-`Updates/`-Ordner.

- **Update-Hinweis (1.1.53):** `01_1153_banner_1154.jpg`: „UPDATE Version 1.1.54
  ist verfügbar · 308 MB · Download über WLAN empfohlen.“ mit `HERUNTERLADEN`
  und `AUSBLENDEN`, unten „Version 1.1.53“. Kein automatischer Download ohne
  Tipp (`feed_hits.log` 03:11:42, `logcat_1153_start.log`).
- **WLAN-Download:** Start 03:12:38 per Tipp auf `HERUNTERLADEN`. Bei 50 %
  (154,5 / 308,3 MiB, `02_1153_progress_50pct.jpg`) um 03:13:05 per
  `am force-stop` abgebrochen; die `.part`-Datei blieb mit **170.065.179
  Bytes** liegen (`state_after_kill_1153.txt`). Neustart 03:13:23 (PID 9164)
  zeigte wieder den Hinweis, ohne Auto-Download (`03_1153_after_restart_banner.jpg`,
  `.part` unverändert). Nach Tipp auf `HERUNTERLADEN` 03:13:40 lief der
  Download vom alten Offset weiter: 59 % / 183,0 MiB
  (`04_1153_resume_59pct.jpg`), `.part` = 203.325.228 Bytes nach rund 4,5 s
  (`state_after_resume_tap_1153.txt`, +33.260.049 Bytes). Fertig 03:14:08:
  `WiesbadenSurvivors2-1.1.54-Android-arm64.apk`, **323.310.655 Bytes**,
  SHA-256 `c6e1668a14f89cf5f90da396fb3abd963d0fa93332bb7c3607b8c4fce6e10247`
  = Asset der veröffentlichten GitHub-Release `v1.1.54` (und identisch mit
  `Dist/WiesbadenSurvivors2-1.1.54-Android-arm64.apk`). Die APK kam über die
  WLAN-Verbindung des Telefons („Sebbo“, `192.168.1.157`) von der offiziellen
  GitHub-Release-URL; der lokale Feed-Server lieferte nur die Release-Liste
  (`feed_hits.log`: ausschließlich `GET /releases`, kein APK-Abruf).
- **Fortsetzen:** `.part` überstand den Force-stop; nach Neustart und Tipp
  sprang die Anzeige von 50 % auf 59 % und die Datei wuchs vom alten Offset
  weiter (kein Neustart bei 0). Gehört zum selben 1.1.53-Client wie der
  Download (Range-Fortsetzung, `WS2UpdateResume.h`).
- **Systemdialog:** `05_1153_verified_1154.jpg`: „Version 1.1.54 geprüft. APK
  installieren.“ / `UPDATE INSTALLIEREN`. Tipp 03:14:57; Logcat
  `WS2UpdateInstall(9164): installer opened
  path=…/Updates/WiesbadenSurvivors2-1.1.54-Android-arm64.apk authority=de.wiesbadensurvivors.ws2.ws2update`
  03:14:58. Android-Resolver „Öffnen mit“ (`06_chooser.jpg`:
  Paketinstallationsprogramm, Archiv-Betrachter, ASCII Camera) → `Einmalig` →
  Google-Paketinstaller „Diese App aktualisieren?“ (`07_installer_confirm.jpg`)
  → `Aktualisieren` 03:15:37. PackageManager 03:15:40: „Update package
  de.wiesbadensurvivors.ws2 …“ und „installation completed for
  package:de.wiesbadensurvivors.ws2“; App-Neustart PID 9813 03:15:41. Danach
  MIUI-Dialog „Riskante App“ (Version 1.1.54, `08_miui_risk_1154.jpg`) →
  `Überspringen` → „Scan überspringen?“ (`09_miui_skip_confirm.jpg`) →
  `Überspringen`; zurück im Spiel mit „Was ist neu in 1.1.54“
  (`10_1154_whatsnew_after_install.jpg`) und sauberem Titel „Version 1.1.54“
  (`11_title_1154.jpg`). Paket danach: **1.1.54 / Code 71**,
  `lastUpdateTime=2026-12-23 03:15:40`, `firstInstallTime=2026-12-09
  19:53:40` unverändert, Signatur `7c25a7d9` gleich, `base.apk` 323.310.655
  Bytes, SHA-256 `c6e1668a…0247` = veröffentlichte 1.1.54-APK; 10 Spielstände
  byte-identisch; Standard-INI `7595ae39…593b2` mit `SeenVersion=1.1.54`.
- **Speicherprüfung – wichtiger Befund:** Die Speicherprüfung vor dem Download
  und das Aufräumen alter Teil-Dateien wurden mit **1.1.54** neu eingeführt
  (`Docs/Release/v1.1.54/NOTIZEN.md`, `WS2UpdateStorage.h`; Tag `v1.1.53`
  enthält keine `WS2UpdateStorage`-Datei). Der Download, der von 1.1.53 auf
  1.1.54 führt, läuft im **1.1.53-Client** und hat diese Prüfung daher noch
  nicht. Um die Speicherprüfung des 1.1.54-Updaters auf dem Telefon zu prüfen,
  wurde im direkten Anschluss **1.1.54 → 1.1.55** über den öffentlichen
  GitHub-Feed (ohne Override, `GameActivity Using APK commandline`) in-App
  aktualisiert: Vor dem Tipp lagen zwei absichtlich angelegte alte
  `.part`-Dateien fremder Pakete in `Updates/` (`stale_parts_created_1154.txt`);
  3 s nach `HERUNTERLADEN` waren beide entfernt und die neue `.part` wuchs
  (`state_after_tap_1154_to_1155.txt`: 7.847.117 Bytes; `13_1154_progress_stale_cleanup.jpg`).
  Damit lief die Speicher-/Aufräumroutine des 1.1.54-Updaters vor dem
  Download. Die positive Speicherprüfung selbst ist in der Shipping-App weder
  sichtbar noch im Logcat (UE-Logs fehlen im Shipping-Logcat); der Telefon-Freiraum
  lag bei 88 GB, weit über den benötigten rund 324 MB (308,3 MiB + 16 MiB
  Reserve). Die Fehlermeldung bei zu wenig Platz („Nicht genug Speicherplatz
  für Version X …“) wurde auf dem Telefon daher **nicht** ausgelöst; sie ist
  durch die Automation `WS2.Update.StorageSpace` (`Success`, 178/178 Tests,
  `Build/automation_full_1.1.54.log`) und `Tools/test_android_update_install.py`
  (18 Tests OK) abgedeckt (Auszug in `storage_check_automation_excerpt.txt`).
- **Rückkehr auf 1.1.55 (23.12.2026, 03:17–03:20):** Der 1.1.54-Client zeigte
  über den öffentlichen Feed „Version 1.1.55 ist verfügbar · 250 MB · Download
  über WLAN empfohlen.“ (`12_1154_banner_1155.jpg`); Download 03:18:25–03:19:09
  (262.243.935 Bytes, SHA-256 `a1363913…a62f`), `14_1154_verified_1155.jpg`,
  Systemdialoge (`15_1154_chooser.jpg`, `16_1154_installer_confirm.jpg`,
  `17_miui_risk_1155.jpg`, `18_miui_skip_confirm_1155.jpg`), Installation
  03:19:52 (Code 72), „Was ist neu in 1.1.55“
  (`19_1155_whatsnew_after_install.jpg`), Titel „Version 1.1.55“
  (`20_title_1155.jpg`).

## Testrahmen und Vorgehen

- **Ausgangslage:** Telefon auf 1.1.55/72, 10 Spielstände, Standard-INI,
  Original-`Updates/`-Ordner mit 13 APKs (u. a. 1.1.54 und 1.1.55). Vorher
  wurden Zustand, Hashes und ein Backup von `SaveGames` und INI gesichert
  (`pre_state_1155.txt`, `saves_pre.sha256`, `backup_list.txt`).
- **Downgrade auf 1.1.53:** Die veröffentlichte 1.1.53-APK wurde von GitHub
  geladen (323.302.007 Bytes, SHA-256
  `b5cc0aed1f5e12201ae4dc37e4577b62d8a0521feff0255946c9f1e00669460b`, geprüft
  gegen `apk_1153_github.sha256`) und per `adb install -r -d` über 1.1.55
  installiert (03:08:05, `Success`). Paket danach 1.1.53/70, `base.apk`-Hash
  gleich der Release-APK, `firstInstallTime` unverändert, 10 Spielstände
  byte-identisch (`state_after_adb_downgrade_1153.txt`).
- **Feed für 1.1.54:** Der öffentliche Feed liefert jetzt 1.1.55 als neueste
  Version. Für den 1.1.53-Client wurde deshalb der dokumentierte QA-Schalter
  `-ws2updateapi=` genutzt: `UECommandLine.txt` mit
  `-ws2updateapi=http://127.0.0.1:18754/releases`; ein lokaler HTTP-Server am
  PC (über `adb reverse tcp:18754 tcp:18754`) lieferte als Antwort ein Array
  mit dem **echten GitHub-API-Releaseobjekt `v1.1.54`** (abgerufen am
  23.12.2026; Datei `feed_v1154_release.json`, 23.814 Bytes; alle Asset-URLs
  und `digest`-Werte unverändert, u. a. APK `sha256:c6e1668a…0247`). Die App
  lud die APK danach von der offiziellen GitHub-URL
  `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.54/WiesbadenSurvivors2-1.1.54-Android-arm64.apk`
  über ihr WLAN; der Server sah nur `GET /releases` (03:11:42 und 03:13:23 mit
  User-Agent `WiesbadenSurvivors2/1.1.53`, 03:16:21 mit `…/1.1.54`; 03:08:28
  lokaler `curl`-Selbsttest). Es gab keinen `-ws2updatedlbase`-Override.
- **Frischer Download:** Damit der 1.1.53-Client nicht die bereits
  vorhandene 1.1.54-APK aus `Updates/` wiederverwendet, wurde der komplette
  Ordner `Updates/` nach `Updates.keep` umbenannt und ein leeres `Updates/`
  angelegt (03:11). Nach allen Tests wurde der neue Ordner entfernt und
  `Updates.keep` nach `Updates` zurückbenannt; der Ordner ist wieder identisch
  mit dem Ausgangszustand (13 APKs, `updates_pre_names.txt` =
  `updates_final_names.txt`, `restore_updates_folder.txt`).
- **Keine Code- oder Release-Änderungen:** Die veröffentlichten APKs, die
  Release-Assets und `Docs/Release/v1.1.55/NOTIZEN.md` blieben unverändert.

## Ablauf (Zeiten vom Telefon, 23. Dezember 2026)

| Zeit | Ereignis | Beleg |
|---|---|---|
| 03:08:05 | `adb install -r -d` der veröffentlichten 1.1.53 (Code 70) | `state_after_adb_downgrade_1153.txt`, `apk_1153_github.sha256` |
| 03:11:41 | Start 1.1.53 mit Feed-Override; 03:11:42 `GET /releases` | `logcat_1153_start.log`, `feed_hits.log` |
| 03:12:20 | Update-Hinweis 1.1.54 (308 MB, WLAN) | `01_1153_banner_1154.jpg` |
| 03:12:38 | Tipp `HERUNTERLADEN`, Download startet | `02_1153_progress_50pct.jpg` |
| 03:13:05 | Force-stop bei 50 %; `.part` 170.065.179 B | `state_after_kill_1153.txt` |
| 03:13:23 | Neustart PID 9164, Hinweis erneut, kein Auto-Download | `03_1153_after_restart_banner.jpg`, `state_after_restart_1153.txt` |
| 03:13:40 | Tipp `HERUNTERLADEN` → Fortsetzen bei 59 % | `04_1153_resume_59pct.jpg`, `state_after_resume_tap_1153.txt` |
| 03:14:08 | Download fertig, 323.310.655 B, SHA-256 `c6e1668a…0247` | `state_verified_1153.txt` |
| 03:14:57 | `UPDATE INSTALLIEREN` → Resolver → Paketinstaller | `05_1153_verified_1154.jpg`, `06_chooser.jpg`, `07_installer_confirm.jpg`, `logcat_1153_install_open.log` |
| 03:15:40 | Paket-Update auf 1.1.54/71 abgeschlossen; PID 9813 | `state_after_update_1154.txt`, `logcat_1153_update.log` |
| 03:16:21 | MIUI-Dialoge übersprungen; Titel 1.1.54 | `08_miui_risk_1154.jpg`, `09_miui_skip_confirm.jpg`, `10_1154_whatsnew_after_install.jpg`, `11_title_1154.jpg` |
| 03:17:53 | Start 1.1.54 ohne Override; 03:18:12 Hinweis 1.1.55 | `12_1154_banner_1155.jpg`, `logcat_1154_banner.log` |
| 03:18:25 | `HERUNTERLADEN`; 03:18:28 alte `.part` weg, neue `.part` wächst | `stale_parts_created_1154.txt`, `state_after_tap_1154_to_1155.txt`, `13_1154_progress_stale_cleanup.jpg` |
| 03:19:09 | Download 1.1.55 fertig, 262.243.935 B, SHA `a1363913…a62f` | `state_verified_1154_to_1155.txt`, `14_1154_verified_1155.jpg` |
| 03:19:52 | Paket-Update auf 1.1.55/72 abgeschlossen; PID 10951 | `logcat_1154_update.log` |
| 03:20:4x | Titel 1.1.55; Original-`Updates/` wiederhergestellt | `19_1155_whatsnew_after_install.jpg`, `20_title_1155.jpg`, `restore_updates_folder.txt` |
| 03:21:13 | Finaler Kaltstart 1.1.55, PID 11642, nur APK-Kommandozeile | `21_final_intro.jpg`, `22_final_title_1155.jpg`, `phone_state.txt`, `final_logcat_full.log` |

## Endstand und Aufräumen

- Standard-INI `9d3a8c74…` (8352 Bytes; `TextPercent=100`,
  `InterfaceScalePercent=100`, `HighContrast=False`, `SeenVersion=1.1.55`,
  `EffectDensity=minimal`), Datei `GameUserSettings.final-standard.ini`.
- Paket 1.1.55/Code 72, `lastUpdateTime=2026-12-23 03:19:52`,
  `firstInstallTime=2026-12-09 19:53:40`, Signatur `7c25a7d9`, `base.apk`
  262.243.935 Bytes, SHA-256 `a1363913…a62f`; `phone_state.txt`.
- 10 Spielstände im Endstand byte-identisch mit dem Ausgangszustand
  (`saves_pre.sha256` = `saves_final.sha256`); `Updates/` wieder identisch mit
  dem Ausgangszustand (13 APKs, keine `.part`-, `.keep`- oder Reste-Dateien).
- Entfernt: `UECommandLine.txt`, `/data/local/tmp/ws2_cmd_1153.txt`,
  `adb reverse`, Feed-Server; `Saved/WS2/` enthält nur die üblichen Dateien.
  Finaler Kaltstart 03:21:13 (PID 11642) mit Intro → Titel „Version 1.1.55“;
  Logcat 5605 Zeilen, nur die zwei APK-Kommandozeilen-Zeilen
  (`final_logcat_commandline.txt`). Keine Windows-Gastprozesse.

## Belege (Dateien in diesem Ordner)

**Screenshots 1.1.53 → 1.1.54:** `00_1153_first_start_whatsnew.jpg` (erster
Start nach Downgrade mit „Was ist neu in 1.1.53“-Dialog vor dem Banner),
`01_1153_banner_1154.jpg`, `02_1153_progress_50pct.jpg`,
`03_1153_after_restart_banner.jpg`, `04_1153_resume_59pct.jpg`,
`05_1153_verified_1154.jpg`, `06_chooser.jpg`, `07_installer_confirm.jpg`,
`08_miui_risk_1154.jpg`, `09_miui_skip_confirm.jpg`,
`10_1154_whatsnew_after_install.jpg`, `11_title_1154.jpg`.

**Screenshots Speicher-/Aufräumroutine und Rückkehr auf 1.1.55:**
`12_1154_banner_1155.jpg`, `13_1154_progress_stale_cleanup.jpg`,
`14_1154_verified_1155.jpg`, `15_1154_chooser.jpg`,
`16_1154_installer_confirm.jpg`, `17_miui_risk_1155.jpg`,
`18_miui_skip_confirm_1155.jpg`, `19_1155_whatsnew_after_install.jpg`,
`20_title_1155.jpg`.

**Screenshots Endstand:** `21_final_intro.jpg`, `22_final_title_1155.jpg`.

**Feed/Testrahmen:** `feed_v1154_release.json`, `feed_hits.log`,
`uecommandline_1153_override.txt`, `apk_1153_github.sha256`,
`apk_1154_github.sha256`.

**Logs:** `logcat_1153_start.log`, `logcat_1153_before_kill.log`,
`logcat_1153_after_resume_tap.log`, `logcat_1153_download.log`,
`logcat_1153_install_open.log`, `logcat_1153_installer.log`,
`logcat_1153_update.log`, `logcat_1153_after_install.log`,
`logcat_1154_banner.log`, `logcat_1154_download.log`,
`logcat_1154_install.log`, `logcat_1154_update.log`, `logcat_1154_title.log`,
`logcat_key_events.txt`, `final_logcat_full.log`,
`final_logcat_commandline.txt`.

**Zustand, Hashes, Einstellungen:** `pre_state_1155.txt`,
`backup_list.txt`, `state_after_adb_downgrade_1153.txt`,
`state_after_kill_1153.txt`, `state_after_restart_1153.txt`,
`state_after_resume_tap_1153.txt`, `state_verified_1153.txt`,
`state_after_update_1154.txt`, `stale_parts_created_1154.txt`,
`state_after_tap_1154_to_1155.txt`, `state_verified_1154_to_1155.txt`,
`state_1155_before_folder_restore.txt`, `restore_updates_folder.txt`,
`phone_state.txt`, `saves_pre.sha256`, `saves_final.sha256`,
`updates_pre_names.txt`, `updates_final_names.txt`,
`GameUserSettings.final-standard.ini`, `storage_check_automation_excerpt.txt`,
`checks.txt`.

## Grenzen und Hinweise

- **Feed-Override für 1.1.54:** Der öffentliche Feed führt 1.1.55 als neueste
  Version; ein 1.1.53-Client würde darüber 1.1.55 anbieten. Für den Test
  „1.1.53 → 1.1.54“ wurde deshalb nur die Feed-Antwort über den dokumentierten
  QA-Schalter `-ws2updateapi=` auf die echte GitHub-Release `v1.1.54`
  begrenzt (lokaler Loopback-Server via `adb reverse`). Die APK selbst und
  ihre SHA-256 kamen unverändert von der offiziellen GitHub-Release-URL über
  WLAN; der Feed-Server lieferte keine Paketdaten.
- **Speicherprüfung:** Sie ist Bestandteil des 1.1.54-Updaters und war im
  1.1.53-Client noch nicht enthalten; im Lauf 1.1.53 → 1.1.54 konnte sie daher
  nicht greifen. Für 1.1.54 → 1.1.55 wurde die Aufräum-/Speicherroutine vor
  dem Download auf dem Telefon nachweislich ausgeführt (alte `.part`-Dateien
  verschwanden, Download startete). Die Sperrmeldung bei zu wenig Platz wurde
  auf dem Telefon nicht erzwungen (88 GB frei); sie ist über Automation und
  Android-Vertragstest abgedeckt (siehe `checks.txt` und
  `storage_check_automation_excerpt.txt`).
- **Shipping-Logcat:** Der Android-Shipping-Build schreibt keine `WS2 UPDATE`-Logzeilen
  ins Logcat; belegt sind die Update-Schritte über Screenshots,
  `.part`-Dateigrößen, Feed-Treffer, `WS2UpdateInstall`-Java-Log und
  PackageManager-Einträge. Das ist im `logcat_key_events.txt` zusammengefasst.
- **Systemdialoge:** Android-Resolver „Öffnen mit“ und MIUI-Dialoge „Riskante
  App“/„Scan überspringen?“ sind Telefon-Systemdialoge, keine App-Fehler.
- **Statische Aufnahmen:** Titel-/Dialog-Screenshots mit gleichem Inhalt können
  byte-identisch sein (z. B. `20_title_1155.jpg` und `22_final_title_1155.jpg`,
  wenn Uhrzeit/Statusanzeige nicht eingeblendet sind); es sind echte Aufnahmen
  aus dem jeweiligen Lauf.
- Die Release-Notizen (`Docs/Release/v1.1.55/NOTIZEN.md`) und die
  Release-Assets blieben unverändert; dieser Ordner und der Nachtrag in
  [`HANDOFF.md`](../../../../HANDOFF.md) halten die Prüfung fest.
