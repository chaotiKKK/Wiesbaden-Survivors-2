# Nächste Schritte – Stand 19. Dezember 2026

Dieser Stand trennt meinen Beitrag von den parallelen Änderungen anderer
Sitzungen im selben Arbeitsbaum `D:/WS2-FamilyFriendsBeta-1.1.23`. Der
Arbeitsbaum enthält viele uncommittete Änderungen. Ich habe nichts committet,
nichts gepusht und keine Pakete veröffentlicht. Fremde Dateien und Prozesse
habe ich nicht verändert.

## Mein Beitrag: Signaturzertifikat gepinnt

Mein umgesetzter Beitrag ist die Schranke für das Android-Signaturzertifikat.

- `Tools/package_android.py` hält den erwarteten Digest in
  `RELEASE_SIGNER_SHA256` fest:
  `34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9`.
- `verify_apk` ruft `apksigner verify --verbose --print-certs` auf und verlangt
  genau ein Zertifikat mit diesem Digest. Fehlt das Zertifikat, gibt es mehrere
  oder weicht der Digest ab, bricht die Prüfung ab. Der Digest steht als
  `signer_sha256` in `android-package.json`.
- `check_android_release.py` prüft `signer_sha256` im Receipt und übergibt den
  Pin an `verify_apk`. `release_all.py`, `package_lan_pair.py` und
  `package_android.py` nutzen dieselbe Prüfung im Paket- und
  Veröffentlichungspfad.
- Neu: `package_android.py` prüft den Debug-Keystore
  (`%USERPROFILE%\.android\debug.keystore`) schon vor dem langen Build mit
  `keytool` gegen denselben Pin. Fehlt der Keystore oder trägt er ein anderes
  Zertifikat, steht der Grund in `blocking_prerequisites` und der Lauf endet
  vor dem Kochen.
- Doku: `Docs/Android-Update-Installation.md`. Tests:
  `Tools/test_android_update_install.py` und `Tools/test_release_flow.py`.

### Prüfung gegen die echte 1.1.48-APK

- Datei: `Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk`,
  323.181.171 Bytes, SHA-256
  `861a92a1701682b841bb2ee2ff7a051b02071c773ceba2e2267c218f1ac038ce6`
  (von `sha256sum` bestätigt), unverändert.
- Direkter Aufruf von `package_android.verify_apk` mit dem echten Pin ergibt
  `ACCEPTED signer_sha256=34ee…a1c9`.
- Mit einer falschen Erwartung (`0…0`) bricht `verify_apk` ab mit:
  `The Android APK signer certificate is 34ee…a1c9, expected 000…; existing
  installations could not install this update`.
- `keystore_signer_sha256` liefert mit `keytool` und dem echten Debug-Keystore
  denselben Pin.
- `python -m unittest Tools.test_android_update_install Tools.test_release_flow`
  läuft grün (103 Tests). Details stehen im Abschlussbericht.
- `python Tools/check_android_release.py --version 1.1.48` endet derzeit mit
  `ANDROID_ARTIFACT_FAILED: … android-build-fingerprint.json does not match the
  current source/cook state: code_sha256`. Ursache sind parallele
  C++-Änderungen im Arbeitsbaum, nicht die Zertifikatsschranke. Dieselbe
  Ursache trifft `Tools/check_release_workflow.py`. Sobald der Quellstand
  wieder zum Paket passt, greift die Schranke auch dort.

## Parallele Änderungen anderer Sitzungen (nicht mein Beitrag)

Diese Punkte sind im selben Arbeitsbaum von anderen Sitzungen umgesetzt worden.
Sie gehören nicht zu meinem Beitrag.

- **Workflow-Testgate vor dem Shipping-Build:**
  `.github/workflows/windows-release.yml` führt vor dem Shipping-Build
  `Tools.test_release_flow`, `Tools.test_android_download_qr`,
  `Tools.test_android_update_install`, `Tools.test_download_size`,
  `Tools.test_android_download_plan`, `Tools.test_update_delta` und
  `Tools.test_check_android_arm64_device` aus (Stand Rang 5/9/10).
  `Tools/check_release_workflow.py` prüft dieses Gate.
- **Öffentlicher QR-Probe:** `Tools/release_all.py` prüft den Alias-Link
  `releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk` anonym per
  `curl`-HEAD auf HTTP 200 und exakte Asset-Größe. Der Probe läuft im
  Veröffentlichungspfad und bei `--verify-only` für die neueste Version. Tests
  stehen in `Tools/test_release_flow.py`; Doku in
  `Docs/Android-QR-Download-20261211.md`.
- **Download-Größenbudget:** `Tools/check_download_size.py` zerlegt die APK und
  setzt ein Budget von 350 MB (Warnung ab 335 MB; historischer Stand, aktuell
  285/275 MB für neue Bauten, siehe Rang-5-Nachtrag und
  `Docs/Android-Download-Groesse.md`). `check_android_release.py` bindet die
  Prüfung ein und meldet `DOWNLOAD_SIZE OK/WARN`. `release_all.py` führt das
  Gate vor dem Delta-Paket aus. Tests stehen in `Tools/test_download_size.py`.
- **Direktdownload-Knopf:** Die Windows-Teileite bekommt den Knopf
  `Android-App herunterladen` über `WS2Share::OpenAndroidDownload`
  (`WS2Share.cpp/.h`, `WS2TitleMenu.cpp`). Der Test in
  `Tools/test_android_download_qr.py` prüft das.
- **Solo-Checkpoint speichert Stufenkarten-Zähler:** Der Checkpoint speichert,
  prüft und lädt `StatPickCounts`. Ein neuer Held setzt die Zähler zurück.
  Dazu gehören `WS2PlayerPawn.cpp`, `WS2SaveGame.h`,
  `WS2SoloCheckpointTest.cpp` (Test `WS2.Solo.Checkpoint.PickDecay`),
  `Tools/check_progression.py` und `Docs/Gameplay-Progression-20261210.md`.
- **Gerätebelege 1.1.48:** In `Docs/evidence/android-device-20261219/` liegen
  Belege einer anderen Sitzung. Danach wurde die 1.1.48-APK per
  `adb install -r` über 1.1.46 auf dem Telefon `f030379a` installiert
  (`Success`, 14 s). Das Telefon wurde danach getrennt; die Prüfung ohne Gerät
  meldet `ANDROID_ARM64_ACCEPTANCE_BLOCKED`. Diese Belege belegen die
  ADB-Installation, nicht das In-App-Update.

## Aktuelle Rangfolge nach Nutzen

1. **Signaturzertifikat und Keystore-Vorprüfung (mein Beitrag, umgesetzt).**
   Ohne passendes Zertifikat bricht jedes In-App-Update und `adb install -r`.
   Der Pin schützt jede neue Veröffentlichung. Die Vorprüfung spart einen
   langen Build mit falschem Schlüssel. Offen bleibt nur eine Sicherung des
   Keystores außerhalb dieses Rechners.
2. **Android-Geräteabnahme (offen, hoher Nutzen).** Die ADB-Installation von
   1.1.46 auf 1.1.48 ist belegt. Offen sind das echte In-App-Update auf dem
   Telefon, LAN mit zwei Geräten, Leistung und Wärme sowie Audio und
   Barrierefreiheit mit dem Finger. Das Telefon ist derzeit getrennt.
3. **Android-Download ohne automatischen 323-MB-Download (mein Vorschlag,
   offen).** `UWS2UpdateService::HandleResponse` startet den Voll-Download auf
   Android sofort, sobald `bDownloadPairedUpdates` aktiv ist. Besser wäre ein
   Hinweis mit Knopf „Herunterladen“ und einer Erinnerung an WLAN, bevor die
   APK geladen wird. Das braucht eine C++-Änderung und einen Gerätetest.
4. **Fernkampf-Gegner sichtbarer machen (mein Vorschlag, offen, nicht
   angefasst).** Fernkampfgegner sind im Getümmel schwer zu erkennen. Eine
   andere Sitzung misst gerade in `D:/WS2-Balance-20261212`. Ich ändere keine
   Balance-Werte ohne eigene Messung.
5. **Testgate erweitern (fremder Beitrag, kleine Lücke).** Das Gate vor dem
   Shipping-Build sollte auch `Tools.test_android_update_install` und
   `Tools.test_download_size` ausführen. Dann schützt es den Zertifikat-Pin und
   das Größenbudget automatisch.
6. **Prüfsumme für den Alias-Link (offen, geringer Nutzen).** Der öffentliche
   Probe prüft Erreichbarkeit und Größe. Eine kleine Prüfsummendatei neben dem
   versionierten APK würde zusätzlich die Integrität des Alias-Downloads
   belegen.
7. **Keystore-Sicherung (offen, geringer Aufwand).** Der Keystore liegt nur
   lokal. Eine verschlüsselte Sicherung verhindert, dass der Pin nach einem
   Rechnerwechsel neue Updates blockiert.

## Nächste Schritte

1. Testgate um die beiden fehlenden Testmodule erweitern, sobald die andere
   Sitzung an den Dateien fertig ist.
2. Android-Geräteabnahme starten, sobald das Telefon wieder verfügbar ist.
3. Danach den manuellen Download-Knopf im Update-Dienst umsetzen.
4. Fernkampf-Anteil erst nach Abschluss der laufenden Balance-Messung messen
   und ändern.

## Nachtrag 19. Dezember 2026: Rangfolge umgesetzt

Umgesetzt sind die drei lokal umsetzbaren Punkte mit dem größten Nutzen:

1. **Android-Download ohne automatischen 323-MB-Download (Punkt 3).**
   `UWS2UpdateService` startet auf Android erst nach Tipp auf `HERUNTERLADEN`.
   Der Banner nennt Größe und WLAN-Empfehlung; die Zustimmung gilt nur für
   genau eine Release-Marke. Windows lädt unverändert automatisch. Regeln in
   `WS2UpdateConsent.h`, Automationstest `WS2.Update.AndroidConsent`, Vertrag in
   `Tools/test_android_update_install.py`, Doku in
   `Docs/Android-Update-Installation.md`.
2. **Testgate vor dem Shipping-Build erweitert (Punkt 5).**
   `.github/workflows/windows-release.yml` und `python-tests.yml` führen jetzt
   zusätzlich `Tools.test_android_update_install`, `Tools.test_download_size`
   und `Tools.test_update_delta` aus. `Tools/check_release_workflow.py` verlangt
   alle fünf Module im Gate vor dem Shipping-Build.
3. **Öffentliche Prüfsumme für den Alias-Link (Punkt 6).**
   `Tools/release_all.py` prüft nach dem anonymen HEAD auf den Alias zusätzlich
   anonym per GET die stabile `releases/latest/download/SHA256SUMS.txt` gegen
   den Alias-Digest. Fehler und alte Prüfsummen laufen über die Retry-Policy;
   Nutzer können den Alias-Download damit gegen dieselbe Datei prüfen. Doku in
   `Docs/Android-QR-Download-20261211.md`.

Weiter offen und nicht ohne externe Voraussetzung machbar:

- **Android-Geräteabnahme (Punkt 2):** braucht ein verbundenes Telefon; das
  echte In-App-Update, LAN mit zwei Geräten, Leistung/Wärme, Audio und
  Barrierefreiheit mit dem Finger sind nicht geprüft.
- **Fernkampf-Gegner sichtbarer (Punkt 4):** andere Sitzung misst Balance; keine
  Änderung an fremden Gameplay-Dateien ohne eigene Messung.
- **Keystore-Sicherung (Punkt 7):** braucht eine verschlüsselte Sicherung
  außerhalb dieses Rechners durch den Nutzer; der Keystore bleibt unangetastet.
- **Download-Größe (323 MB):** mögliche Verkleinerungen brauchen einen neuen
  Android-Cook und mehr freien Speicher als die vorhandenen 9,1 GB auf `D:`.
  *(Historischer Stand; durch Rang 5 erledigt: 262,0 MB, siehe Nachtrag unten.)*

## Nachtrag 19. Dezember 2026: Fernkampf gemessen, Brandmauer-Banner dynamisch

Details und Messprotokoll stehen in `Docs/Fernkampf-Messung-20261219.md`; die
Logs liegen unter `Build/ranged-measurement-20261219/`.

1. **Fernkampf-Messung ausgeführt, kein Gameplay-Fehler gefunden.**
   `-ws2shooterproof=1` lief **5/5 PASS**, `-ws2enemycoverproof` lief
   **9/9 PASS** (auf `warmerdamm`). Gemessen wurden 9 HP Schaden pro Schützen-
   bzw. Spitter-Bolzen und 15 HP pro Mörser, 0,56 s/0,50 s/0,34 s Windup,
   Flugzeiten 0,56 s/0,42 s/1,35 s, 57 Einheiten Ausweichabstand, 0 Schaden
   durch Deckung/Ausweichen/Stun/Reichweitenende und endliche Reichweiten
   (720/700/820/620 Einheiten). Schussintervall 1,9 s ergibt 4,74 HP/s pro
   Bahn (maximal 2 Bahnen pro Spieler = 9,47 HP/s). Die Messung zeigt faire
   Gewinn- und Verlustfenster; daher wurde kein Gameplay-Code geändert.
   `python Tools/check_wave_balance.py` bleibt PASS.
2. **Brandmauer-Banner zeigt den dynamischen Knopftext.**
   `WS2BrandmauerScreen.h/.cpp` binden `FUpdateActions.ActionLabel` an den
   Knopf; `ShowBrandmauer` in `WS2PlayerController.cpp` setzt es additiv aus
   `GetActionLabel()`, ohne den fremden LowVision-Diff anzutasten. Auf Android
   steht vor dem Tipp `Version <x> ist verfügbar · <n> MB · Download über WLAN
   empfohlen.` und `HERUNTERLADEN`; danach folgen Laden, Fehler, Installieren
   oder Öffnen. Neuer Vertragstest in `Tools/test_android_update_install.py`.
   Eine gerenderte Sichtprüfung des Banners steht aus.
3. **Aktuelle 20-Wellen-Proofs enden in Welle 5 mit Defeat; Ursache sind die
   Boss-Fähigkeiten `blink` und `bulwark`, nicht Fernkampf.** Isolierter
   Vergleichslauf (nur `bergbahn`-`ability`-Felder temporär geändert, JSON
   danach wiederhergestellt): Basis 0/2; `bulwark`/`mend` aus (nur `blink`)
   weiter 0/2; `blink` aus lässt Bollwerk mit 4126 Kills W20 gewinnen, Petra
   verliert weiter mit 155 Kills; alle drei Fähigkeiten aus = 2/2 Siege W20;
   Petra nur `bulwark` = Defeat W5 identisch, nur `mend` = Sieg W20 (3654
   Kills). Konkret: `blink` (Phase 3) tötet Bollwerk nach Ecken-Clamp über den
   Cablewhip-Ring mit 9/9 Strahlen in einem Frame (89,61 Schaden);
   `bulwark` (Phase 1) absorbiert bei Petra 867 Schild, verlängert Phase 1 um
   9,1 s und sie stirbt mit 0 Projektil-Schaden an Nahkampf/Weber-Kontakt.
   Fernkampf-Anteil Welle 5: regulärer Roster `ranged=0`; nur Boss-Bomber-
   Bolzen 30,61 (12,27 %) bei Bollwerk und 0 bei Petra. Kein Gameplay- oder
   Boss-Code geändert; offene Boss-Balance-Lücke, Details und Messmatrix in
   `Docs/Fernkampf-Messung-20261219.md`.
4. **Checks:** Editor-Build Succeeded; Automation `WS2.Update` 10/10 Success
   inkl. `AndroidConsent` und `WS2.HUD.StageOne.PreviewAndBuildText` Success;
   Python-Gate 131 Tests OK (1 Skip); `check_release_workflow.py` PASS;
   `git diff --check` Exit 0.
5. **HUD-Sichtprüfung und -Härtung (Offscreen):** Flow-Leiste (Stufe 1/3, 2/3,
   Zugabe bereit), Build-Leiste, Wellen-Vorschau mit Auftragsbuttons,
   gewählter Auftrag, aktive Kopfgeld-Karte mit Elite-Karte sowie Todes-Coach
   gerendert und als Screenshots geprüft. Die Build-Leiste rendert Titel,
   Zustand, „NÄCHSTE STUFE“ mit geschütztem Leerzeichen (U+00A0), Hinweiszeile und
   Bonus-Zeilen als getrennte Widgets; der Hinweis wird an Doppelpunkt und
   `, ` (Komma mit Leerzeichen; Dezimalkommas bleiben zusammen) in kurze
   semantische Zeilen geteilt. `BuildSynergyText` mit den
   Zeichenzahl-Schwellen ist ersetzt durch `SynergyTitleText`,
   `SynergyStateText` und `SynergyThresholdText`; Hinweis- und Waffenzeilen
   werden zur Laufzeit aus den Daten aufgebaut (keine feste Zeilenobergrenze),
   lange Zeilen schrumpfen per ScaleBox, bevor sie clippen. Die Vorschau-Karte
   wurde zusätzlich mit dem Arena-Event „WELLE 4 · ELITE · ELITEALARM“ und
   seiner Detailzeile gerendert (`stageone_preview_event.png`; der Proof
   aktiviert Arena-Events für Welle 4 selbst). Auftragsbuttons prüfen im Proof
   jetzt zusätzlich `textInside` als echte Assertion
   (`ReleaseButtonTextInside`), nicht nur Position/Enabled. Screenshot-Ordner
   unter `Build/hud-visual-20261219/`: `final_stageone_leonidas/` (Leonidas,
   1920x1080, 26 Checks), `final_stageone_support/`
   (Sebastian/Unterstützung, 26 Checks), `final_text135/`
   (TextPercent 135 %, 26 Checks), `final_mobile/` (Touch/Mobil 1280x720,
   25 Checks), `extra_lowvision160/` (LowVision/TextPercent 160 %, 26 Checks),
   `extra_mobile_support/` (Touch/Mobil mit aktivem Synergie-Zustand,
   25 Checks) und `final_death/` (`death_coach.png`, 3 Checks); Proof-Checks
   `stageone` und `death`: alle PASS, 0 Fehler. Sichtprüfung bei 135 %,
   LowVision 160 % und Touch/Mobil behob: „30 s“-Orphan auf der mobilen Kopfgeld-Karte (NBSP),
   geclippte Fähigkeits-/Waffen-/Zweitwaffen-Zeilen der linken Karte bei
   135 % (zweizeilige Fähigkeitskarte, eine Zeile pro Waffe, ScaleBox) sowie
   Einzelwort-Umbruch der Event-Detailzeile bei 135 % (Desktop skaliert
   Vorschauzeilen auf eine Zeile). Automation `WS2.Update` 10/10 Success
   inkl. `WS2.HUD.StageOne.PreviewAndBuildText` Success (neue Assertions für
   die NBSP-Schwelle, den getrennten Zustand und den Hinweis-Split);
   Python-Gate und `git diff --check` Exit 0. Für den Unity-Build bleibt die
   lokale Variable `Gap` in `WS2ShooterProof.cpp` als `ShooterGap` umbenannt
   (Namenskollision mit `WS2StageThreeAudio.cpp`).
   **Nachtrag 2026-12-20 – Boss- und Arena-Event-Vorschau:** Der `stageone`-Proof
   wartet nach dem Event-Screenshot auf die Wellen-5-Vorschau und prüft
   `WELLE 5 · BOSSWELLE` / `Bosskampf: Der Boss beendet die Welle, sobald er fällt.`.
   Standard-, Event- (`ELITEALARM` = längste Event-Detailzeile) und Boss-Vorschau
   prüfen Headline, Detailzeile und Auftragsbuttons gegen das echte
   `LayoutPreviewCard`-Rechteck (`inCard=1`, `fits=1`). Für jeden Auftragsbutton
   prüft der Proof zusätzlich `textInside=1` (Textblock liegt innerhalb der
   Button-Grenzen) und `textFits=1` (benötigte Textgröße passt in den gerenderten
   Textblock, kein Abschneiden), vergleicht den kompletten dreizeiligen Button-Text
   mit Name/Beschreibung/Belohnung und loggt pro Textblock
   `UI PROOF BUTTON TEXT ... desired=... fits=1`; die `UI PROOF BUTTON`-Zeile
   escaped Zeilenumbrüche und bleibt einzeilig. Dieselbe Prüfung deckt die zweite
   Button-Montage im Shop-Panel ab (`stageone_shop_contract_*`, nach Welle 3 vor
   dem Event-Preview). Der Proof läuft dafür ohne `-ws2noboss=1` und beendet vor
   dem Start von Welle 5. Belege:
   `Build/hud-visual-20261220/desktop_stageone/` (1920x1080, 33 Checks PASS) und
   `Build/hud-visual-20261220/mobile_stageone/` (Touch/Mobil 1280x720, 32 Checks
   PASS), jeweils mit `stageone_preview_event.png` und
   `stageone_preview_boss.png`. Für die längste mögliche Event-Überschrift
   (`WELLE 18 · FERNKAMPF · GOLDRAUSCH`) rendert der neue Proof-Modus `previewcard`
   mit `-ws2proofpreview=18:2:2:0` die Karte deterministisch:
   `Build/hud-visual-20261220/desktop_previewcard/preview_longest.png` (1920x1080)
   und `mobile_previewcard/preview_longest.png` (1280x720 Touch), je 5 Checks PASS
   inklusive `inCard=1`, `fits=1` und Auftragsbuttons in der Karte. Die mobile
   Vorschau-Karte ist dafür von 520 auf 540 Design-Pixel verbreitert (Touch bricht
   weiter um; die längste Detailzeile überschritt ihre Textbox zuvor um 3,7 px).
   Die längste Detailzeile, der feste Boss-Text und die längste Überschrift sind
   im Automationstest `WS2.HUD.StageOne.PreviewAndBuildText` verankert (Success);
   Editor-Build Succeeded. Reproduktion (Editor-Binary, `DIR` = Belegordner;
   vollständige Kommandozeile jeweils in `DIR/engine.log`):
   `UnrealEditor.exe WiesbadenSurvivors2.uproject "L_Arena?autostart=1?arena=kurpark?hero=leonidas" -game -RenderOffscreen -d3d12 -sm6 -NoVSync -nosound -nosplash -nop4 -unattended -nopause -ws2nofocuspause -ws2shot=-1 -ForceRes -ResX=1920 -ResY=1080 -ws2invuln=1 -ws2quit=420 -ws2proof=stageone -ws2arenaevents=1 -ws2proofdir=DIR -ws2trace=DIR/trace.log -UserDir=DIR/user -abslog=DIR/engine.log`;
   Touch zusätzlich `-ResX=1280 -ResY=720 -ws2touchcontrols -ws2mobilehudproof`,
   für die Überschrift `-ws2proof=previewcard -ws2proofpreview=18:2:2:0 -ws2quit=240`
   ohne `-ws2arenaevents=1`.

Weiter offen bleiben die Android-Geräteabnahme (kein Telefon verbunden), der
vollständige Android-Cook/Platz für die 323-MB-Verkleinerung (durch Rang 5
erledigt: 262,0 MB), die Off-Machine-Keystore-Sicherung mit Nutzer-Passphrase
(erledigt, siehe Keystore-Backup), die Sichtprüfung des Brandmauer-Banners und
die Boss-Balance in Welle 5 (`blink`/`bulwark` bei `bergbahn`; `mend` ist
nicht ursächlich; erledigt, siehe Boss-Balance-Nachtrag).

## Nachtrag 20. Dezember 2026: Boss-Balance Welle 5 behoben

Die letzte lokal behebbare Spiel-Lücke aus der Fernkampf-Messung ist
umgesetzt; Details in [Boss-Balance 20. Dezember 2026](Boss-Balance-20261220.md),
Logs unter `Build/boss-balance-20261220/`. Die Nachprüfung ist mit
`python Tools/run_boss_balance_proofs.py <OUT_DIR>` reproduzierbar (erzeugt alle
Logs, `EVIDENCE.txt`, `summary.json`, `blink_trace.txt` und die isolierte
`bulwark`-Messung selbst).

1. **Bergbahn Phase 1:** `bulwark` → `rally` in `Content/Data/bosses.json`
   (Phasen `rally`/`mend`/`blink`); globale `bulwark`-Werte unverändert.
2. **Sichere Blink-Landungen:** zwölf Kandidatenwinkel, Mindestabstand
   `max(120, 0,75 × BlinkDistance)`, sonst Aussetzen mit erneutem Versuch nach
   1,5 s (`skipped=no_safe_landing` im Trace).
3. **Trefferschutz für Boss-Salven:** `bBossVolley`-Schüsse treffen denselben
   Spieler nur einmal pro 0,22 s; Rücksetzen in `ClearAll`.
4. **Neue Tests:** Assertions in `WS2BossPhaseAbilitiesTest.cpp` für
   Blink-Kandidaten, Eck-Blink und Salven-Schutz. Editor-Build Succeeded;
   Automation `RunTests WS2` **177/177 Success**; `check_cpp_balance.py`
   balanced, `check_wave_balance.py` und `check_progression.py` Exit 0.
5. **Kampagnenproofs:** Bollwerk/ranged Seed 81201 und Petra/melee Seed 2026
   gewinnen beide W20 (**2/2**), 3979 bzw. 3438 Kills.

Weiter offen bleiben nur die externen Punkte: Android-Geräteabnahme (Telefon
weiterhin nicht erreichbar), echte LAN-Prüfung mit zwei Geräten,
In-App-Update am Gerät, hörbare Abnahme, Sichtprüfung der APK,
Off-Machine-Keystore-Sicherung (erledigt, siehe Keystore-Backup) und die
mögliche Verkleinerung des 323-MB-Pakets (erledigt durch Rang 5: 262,0 MB,
siehe Nachtrag unten).

## Nachtrag 20. Dezember 2026: Balance-Prüflauf erweitert (Rang 4)

`Tools/run_boss_balance_proofs.py` prüft jetzt standardmäßig eine feste Matrix
aus 20 Kampagnen über 7 Helden, alle 7 Arenen, 8 Seeds und alle 4
Bedrohungsstufen (NORMAL, SCHWER, ALBTRAUM, MEISTER). Acht Wächterläufe müssen
Welle 20 gewinnen und decken jede Arena ab; zwölf Erkundungsproben haben eine
Mindestwellen-Grenze als Regressionsschutz, darunter je höhere Stufe eine
Probe außerhalb Kurparks und mit einem Helden außerhalb des Baseline-Duos. Jede
Kampagne muss Held, Heldname, Arena, Einzelspielerfelder, Strategie und Stufe
im Trace bestätigen. `--baseline-only` führt weiterhin nur die beiden
veröffentlichten Kurpark-Läufe aus. Der vollständige Lauf endete mit
**20/20 PASS** (8 Siege, 12 Proben-Niederlagen), Evidenz `overall=PASS`.
Keine Balancewerte geändert. Details, Ergebnisse und die 19 Runner-Tests:
[Balance-Matrix 20. Dezember 2026](Balance-Matrix-20261220.md).

## Nachtrag 20. Dezember 2026: Android-APK auf 262 MB verkleinert (Rang 5)

Die Android-APK sinkt von 323,3 MB auf **262,0 MB** (323.310.655 →
262.033.727 Bytes, -61.276.928 Bytes / -19,0 %; Ziel etwa 265 MB). Der lokale
Bau `C:/WS2-Android-1.1.54-rank5-final/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `e0650ca79bfa3897d734621c9a9d04a0eaeac6f1215c1d061b1ece42faa3c5bf`,
Version 1.1.54 / Versionscode 71, Signatur v2 mit Zertifikat `34ee8756…a1c9`)
ist nicht veröffentlicht; `Dist` und Tag `v1.1.54` sind unverändert.

Umgesetzt wurden drei Hebel an getrackten Assets über
`Tools/optimize_android_download.py` (Plan in `Tools/android_download_plan.py`):
7 Meshy-Normal-Maps und 9 Base-Maps auf 1024 (−38,7 MB zusammen), 15
Fused-Waffen-Texturen auf 1024 (−16,0 MB) sowie die drei Musik-Titel auf
BINKA-Qualität 40 (−6,6 MB). Ein erster Cook ohne die Base-Maps erreichte
275.347.643 Bytes; die Base-Maps schlossen die Restlücke zum Ziel. Der
Engine-Ballast (`Interchange`, `New_LUT`, `FastBlueNoise`, `LastResort.ttf`,
rund 13 MB) blieb als Laufzeitrisiko bewusst unangetastet. Der neue Build
lief mit `BuildCookRun PASS` und `Android package verified`; die
Größengrenze steht jetzt auf 285.000.000 Bytes (Warnung 275.000.000) mit
23,0 MB Luft. Belege unter `Build/rank5-android-size/` und Details in
[Docs/Android-Download-Groesse.md](Android-Download-Groesse.md). Tests:
`Tools.test_android_download_plan` (4, darunter der Verhaltenstest
`test_second_optimizer_run_changes_nothing` für `changed=0` und unveränderte
Datei-mtimes), `Tools.test_download_size` (10, inklusive Budgetfälle 1.1.48,
1.1.52, 1.1.53, 1.1.54 alt sowie 1.1.55 neu), `Tools.test_release_flow` (96) und
`Tools.test_asset_pipeline` (26) — 122 Tests — OK; `Tools.test_android_download_plan` läuft
jetzt auch im CI-Testgate (zusammen mit den anderen Release-Tool-Tests). Der
bekannte Fingerprint-Konflikt von
`check_android_release.py`/`check_release_workflow.py` gegen das
veröffentlichte 1.1.54-Paket ist in `HANDOFF.md` als bekannte, Rang 5 nicht
blockierende Grenze dokumentiert; der Rang-5-Bau hat `FINGERPRINT_OK`.

Weiter offen bleiben die externen Punkte: Testrunde mit Menschen (Rang 1),
Android-Geräteabnahme (Rang 2), hörbare Abnahme der Musik Q40 und Sichtprüfung
der 1024er-Texturen am Telefon; die vollständige Rangfolge mit Status steht in
`HANDOFF.md`. `Content/Data/bosses.json` ist unverändert. Die frühere offene
Angabe „Download-Größe (323 MB)“ ist damit erledigt.

## Nachtrag 20. Dezember 2026: Rang 9 und Rang 10 offline umgesetzt

Rang 9 (Abnahmeskript) und Rang 10 (Release-Text-Abgleich) sind offline
umgesetzt und gemockt getestet; offen ist nur die externe Abnahme am Telefon
(Rang 9) bzw. am veröffentlichten GitHub-Release (Rang 10). Details und Belege
stehen in `HANDOFF.md`; die Rang-5-Messwerte bleiben unverändert
(262.033.727 Bytes, Budget 285.000.000 Bytes).

- `Tools/check_android_arm64_device.py`: `--update-from-apk` (Altversion
  installieren, neue APK darüber, Daten/`firstInstallTime` erhalten),
  `--duration-seconds`/`--metrics-interval` (Dauerlauf mit FPS, Thermal/Akku
  und Speicher) sowie `--screenshot-dir`/`--screenshot-count`/
  `--screenshot-interval` (PNG-Screenshots); bestehende Argumente bleiben
  kompatibel. `Tools/test_check_android_arm64_device` hat 32 Tests OK.
- `Tools/release_all.py`: `verify_published()` vergleicht den GitHub-Release-
  Text mit `Docs/Release/v<version>/NOTIZEN.md`; Abweichung, fehlender Text
  oder fehlende lokale Notiz enden klar mit `RELEASE_ALL_FAILED` und Exit 1,
  identischer Text besteht; `python Tools/release_all.py --version 1.1.54
  --verify-only --android-out C:/WS2-Android-1.1.54` endet mit
  `RELEASE_ALL_OK` und Exit 0. `Tools.test_release_flow` hat 96 Tests OK
  (zusammen mit `Tools.test_asset_pipeline` 26 Tests = 122).
- Alle betroffenen Suiten zusammen: `Tools.test_android_download_plan` (4),
  `Tools.test_download_size` (10), `Tools.test_release_flow` (96),
  `Tools.test_asset_pipeline` (26), `Tools.test_check_android_arm64_device`
  (32) — 168 Tests OK, Exit 0.
