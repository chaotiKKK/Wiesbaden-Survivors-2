# Kleinere und zuverlässigere Updates: Delta, Fortsetzen, Hintergrund (18. Dezember 2026)

## Ziel und Änderung

Punkt 4 der Verbesserungsliste. Windows-Installationen können ein kleineres
Delta-Paket laden, abgebrochene Downloads werden mit der vorhandenen
Teil-Datei per HTTP-Range fortgesetzt, und der Update-Dienst versucht einen
unterbrochenen Download im Hintergrund automatisch weiter. Android bleibt
beim vollständigen signierten APK, weil der bestehende Installer-Vertrag ein
vollständiges Paket prüft.

## Delta-Update (Windows)

- **Feed-Format.** Ein optionales Asset
  `WiesbadenSurvivors2-<basis>-to-<ziel>-Windows-x64-delta.zip` darf neben
  dem vollständigen Windows-ZIP und dem APK im Release liegen. Das Paar aus
  vollständigem Windows-ZIP und Android-APK bleibt Pflicht
  (`bDownloadPairedUpdates=True`); ein Release ohne Paar wird weiter nicht
  angeboten. Der Parser (`WS2UpdateCheck.cpp`) akzeptiert nur Assets unter dem
  festen GitHub-Download-Root, mit gültigem `sha256:`-Digest, Größe bis 2 GiB
  und einer parsbaren Basisversion, die älter als die Zielversion ist.
- **Auswahl.** `WS2Update::SelectWindowsDelta` liefert das Delta nur, wenn
  die installierte Version (ohne führendes `v`) exakt der Basisversion
  entspricht und das Delta kleiner als das vollständige ZIP ist. Sonst lädt
  die App das vollständige Paket. Android (`#if PLATFORM_ANDROID`) wählt
  immer `Release.Android` und nie ein Delta.
- **Erzeugung.** `Tools/package_windows_delta.py --base <Release-alt> --target
  <Release-neu> --from <alt> --to <neu> --output <zip>` erzeugt ein
  deterministisches ZIP (fester ZIP-Zeitstempel, sortierte Einträge, Deflate 9)
  mit nur geänderten/neuen Laufzeitdateien und `WS2_DELTA.json`. PDBs,
  Debug-Symbole und optionale Engine-Extras werden über denselben Split wie
  beim Windows-Paketer ausgeschlossen; `SHA256SUMS.txt` wird aus den
  Laufzeitdateien neu gebildet und mitgeliefert. Entfernte Dateien stehen mit
  ihrem Basis-Hash im Manifest. Das Manifest enthält `format` (`ws2-delta-1`),
  `base_version`, `target_version`, `asset_name`, `files` (mit `base_sha256`,
  `sha256`, `size`) und `removed`.
- **Release-Ablauf.** `Tools/release_all.py` baut das Delta automatisch aus dem
  vorherigen gestagten Release-Ordner (`Dist/Release-<alt>` und
  `Dist/Release-<neu>`), wenn beide vorhanden sind; gibt es keine
  Laufzeitunterschiede, wird der Schritt übersprungen. `prepare_upload_assets`
  nimmt höchstens ein passendes Delta-Asset zusätzlich in die Upload-Liste
  auf; mehrere Delta-Dateien für dieselbe Zielversion werden abgelehnt.
  `--verify-only` prüft ein lokal vorhandenes Delta mit. `SHA256SUMS.txt`
  bleibt unverändert (Windows-ZIP + APK).
- **Anwenden.** Neben einem geprüften Delta schreibt der Dienst
  `Apply-WS2Update.ps1` in den Update-Ordner (und bei erkanntem
  Release-Wurzelordner zusätzlich `Apply-WS2Update.cmd`, das Skript,
  Delta-Datei und `-InstallDir` vorbelegt). Das Skript ist im Header
  `WS2UpdateApplyScript.h` eingebettet; der Python-Test extrahiert genau
  diesen Text und führt ihn aus. Es prüft Format, Versionen, Hash-Werte,
  Basis-Hashes aller zu ändernden/entfernten Dateien und Zielpfade (keine
  absoluten Pfade, kein `..`, kein Laufwerkswechsel, Ziel bleibt im
  Installationsordner). Unbekannte vorhandene Zieldateien werden nicht
  überschrieben. Bei Fehler wird aus einem Backup zurückgerollt; ein zweiter
  Lauf erkennt `WS2_DELTA_ALREADY_APPLIED`. Das Delta wird nicht automatisch
  ausgeführt; der Nutzer startet die `.cmd`/das Skript, optional mit
  `-RestartExe` und `-WaitPid`.

## Fortsetzen nach Verbindungsabbruch

- `WS2UpdateResume.h`: reine Regeln für `.part`-Pfad, `Range: bytes=N-`,
  Parsen von `Content-Range` (`bytes start-end/total` oder `/*`),
  Resume-Offset (nur kleinere Teil-Dateien), Retry-Backoff und
  Release-Wurzel-Erkennung. Automationstest `WS2.Update.ResumeAndRetry`.
- `FWS2UpdateArchive` schreibt in eine stabile Datei
  `<Paketname>.part` im Update-Ordner. Bei einer Teil-Datei öffnet es den
  Writer im Append-Modus; die ersten Bytes müssen zur erwarteten Größe
  passen. `Finish()` verlangt alle Bytes ohne Stream-Fehler; die Datei wird
  erst nach asynchroner SHA-256-Prüfung (`VerifySavedPackage` im ThreadPool)
  nach `<Paketname>` verschoben. Fehler lassen die Teil-Datei stehen; eine
  korrupte Teil-Datei wird gelöscht.
- `FinishDownload` prüft den Status: bei Range-Anfrage ist `206` erwartet;
  `Content-Range` muss bei Start und Gesamtgröße passen. Antwortet der Server
  auf `Range` mit `200` oder `416` (Range ignoriert) oder mit einer falschen
  `Content-Range`, wird die Teil-Datei verworfen und einmal ohne Range frisch
  gestartet (`WS2 UPDATE resume fallback=fresh`). Eine abgelehnte
  wiederaufgenommene Teil-Datei (Hash falsch) wird gelöscht und frisch
  geladen. Ändert sich der Feed während des Downloads, wird die alte
  Teil-Datei verworfen und das neue Paket geladen.
- Beim Beenden der App bleibt eine Teil-Datei liegen; ein späterer Start
  setzt sie über denselben Pfad fort (eine vollständige `.part` wird direkt
  verifiziert).

## Hintergrund-Download und Wiederholung

- `UWS2UpdateService` registriert in `EnsureStarted` einen `FTSTicker`
  (1-s-Poll) und entfernt ihn in `Deinitialize`. Nach einem
  Verbindungsabbruch oder unvollständigen Antworten wird die Teil-Datei
  behalten und automatisch mit Backoff erneut versucht:
  3 s, 6 s, 12 s, 24 s, 30 s (maximal fünf automatische Versuche, reine Regel
  `RetryDelaySeconds`/`ShouldAutoRetry`). Nach fünf Fehlversuchen bleibt nur
  der manuelle Knopf `ERNEUT VERSUCHEN`; ein manueller Lauf setzt den Zähler
  zurück. Während des Wartens zeigt die Statuszeile
  `Version <x>: Verbindung unterbrochen, wird automatisch fortgesetzt.`, der
  Knopf `WIRD GELADEN …` und der Fortschrittsbalken bleibt unbestimmt
  (`IsDownloadActive`). Der Ticker läuft unabhängig vom aktuellen Menü, also
  auch während einer laufenden Partie, und endet beim Schließen der App.
  Hash-Fehler eines frisch geladenen Pakets führen nicht in eine automatische
  Endlosschleife.
- Die bisherige Fortschrittsanteil-Logik (`WS2UpdateProgress`) bleibt; bei
  einer Range-Antwort wird der Resume-Offset auf die empfangenen Bytes
  addiert.

## Belege

- Editor-Build: `python Tools/release_build.py --version 1.1.43 --step editor
  --ue-root D:/Epic-Unreal/UE_5.9` → `RELEASE_BUILD_OK` (Exit 0).
- Automation: 128 `WS2.`-Tests, 128 `Success`, 0 `Fail`/`Error`, Log
  `Build/automation_update.log`; Auszug
  `Docs/evidence/updateaccess-20261218/automation_tests.txt`. Neu/erweitert:
  `WS2.Update.ResumeAndRetry` (Range-Header, Content-Range, Offsets,
  Backoff-Grenzen, leere Release-Wurzel), `WS2.Update.PairedRelease`
  (Delta-Parsing, Basisversion, zu großes Delta, ungültige Basis wird
  ignoriert), `WS2.Update.VerifiedArchive` (Finish/Move, Teil-Datei überlebt
  Abbruch, Append-Resume, falsche Größe verweigert Append, Discard,
  Hash-Prüfung vor Move).
- Python: `python -m unittest Tools.test_release_flow Tools.test_asset_pipeline
  Tools.test_lan_tools Tools.test_update_delta Tools.test_android_update_install`
  → 208 Tests OK; `python Tools/test_update_delta.py` → 9 Tests OK
  (Delta-Inhalt, Reproduzierbarkeit, Ablehnung leerer/gleicher Versionen,
  Release-Flow-Aufruf, Apply-Skript: Anwenden, Idempotenz, Basisänderung
  bricht ohne Änderung ab, vorhandene unbekannte Zieldatei bleibt, unsichere
  Pfade werden abgelehnt). `Tools.test_android_update_install` 13 Tests OK
  (Android-Vertrag unverändert: vollständiges APK). Belege:
  `Docs/evidence/updateaccess-20261218/python_tests.txt`.
- Headless-Loopback-Proof `Tools/run_update_resume_proof.py --editor
  <UnrealEditor-Cmd.exe> --project <uproject>` gegen einen lokalen Feed mit
  Delta + vollständigem Paar, Editor `-game -nullrhi`:
  - Szenario `resume`: Delta gewählt (`delta=2 full=0 apk=0`), erste Antwort
    nach 333.843 Bytes abgeschnitten, Teil-Datei behalten
    (`download incomplete ... offset=333843`), automatischer Retry nach 3 s,
    zweite Anfrage `Range: bytes=333843-` mit Status 206,
    `download complete ... resume=333843`, `package result=verified ...
    source=delta resumed=1`, Größe/Hash stimmen, keine `.part` mehr,
    `Apply-WS2Update.ps1` geschrieben; das Skript wendet das Delta auf eine
    Installationskopie an (`WS2_DELTA_APPLIED target=1.2.0 files=3 removed=1`,
    alle Zieldateien stimmen, `old.bin` entfernt).
  - Szenario `ignore-range`: Server beantwortet den Range-Retry mit 200 und
    vollem Paket; der Dienst verwirft die Teil-Datei
    (`resume fallback=fresh ... reason=ignored`), startet ohne Range neu,
    verifiziert (`source=delta resumed=0`) und stellt das Paket korrekt ab.
  - Ausgabe: `UPDATE_RESUME_PROOF_OK`; Belege
    `Docs/evidence/updateaccess-20261218/proof_summary.txt` und
    `update_resume_proof.json`.
- `git diff --check` grün; `python Tools/package_windows_release.py --version
  1.1.43 --check-docs` → `DOC_ARTIFACTS_OK` (unverändert; `Dist` nicht
  angefasst).

## Offene Grenzen

- Es wurde kein neues Release gebaut oder veröffentlicht; Tag `v1.1.43`,
  `Dist/Release-1.1.43` und die veröffentlichten Pakete sind unberührt. Ein
  echtes Delta-Asset für 1.1.43 existiert daher nicht im GitHub-Release; das
  Delta-Paketieren ist an Test-Fixtures und der Release-Ablauf-Verdrahtung
  belegt, nicht an einem echten 1.1.43→Folgeversion-Paket.
- Die echte In-App-Update-Abnahme auf einem Android-Gerät bleibt offen (kein
  Gerät/Emulator-Lauf); Android nutzt unverändert das vollständige APK und
  den bestehenden Installer/FileProvider-Vertrag.
- Der PowerShell-Helfer wurde per Python-Test und im Loopback-Proof
  (Delta auf eine Test-Installation) ausgeführt, aber nicht per Doppelklick
  über `Apply-WS2Update.cmd` in einer echten gepackten Installation und nicht
  auf einem frischen Windows-Rechner mit Restriktionen (SmartScreen/EDR)
  geprüft. Die Erkennung des Release-Wurzelordners im gepackten Build ist nur
  über die Hilfsfunktion/den Editor-Lauf mit `install_root=none` berührt; der
  `.cmd`-Wrapper wird erst bei erkannter Release-Wurzel geschrieben.
- Ein Verbindungsabbruch über einen echten Internet-/GitHub-Abruf und ein
  Wiederaufnehmen nach vollständigem App-Neustart wurden nicht live
  durchgespielt; der Proof testet den Abbruch + automatischen Retry in
  derselben Sitzung gegen Loopback, die Automation prüft die Teil-Datei- und
  Append-Regeln.
- Die Windows-Update-Aktion öffnet weiterhin nur den Downloadordner; das
  Delta wird nicht automatisch installiert.
