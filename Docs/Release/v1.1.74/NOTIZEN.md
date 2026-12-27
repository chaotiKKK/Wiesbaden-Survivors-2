# Wiesbaden Survivors 2 · 1.1.74 (Windows und Android)

Stand 27. Dezember 2026. 1.1.74 ist ein Wartungsupdate: Spiel, Balance,
Bedienung und Darstellung bleiben wie in 1.1.73. Neu sind Werkzeuge für den
Release-Ablauf, die Release-Dokumentation aus einem Manifest, die Prüfung der
Designdokumente, ein Telefon-/LAN-Testpaket und die getrennte
Android-Paketprüfsumme.

## Änderungen

### Release und Dokumentation

- **Release in einem Schritt:** `Tools/release_finalize.py` prüft Notizen und
  Doku, setzt und schiebt Tag `v<Version>`, veröffentlicht über
  `Tools/release_all.py --skip-build --skip-package --skip-sim`, wartet auf die
  Tag-Workflows `Windows release` und `Python-Tests`, prüft den
  Preflight-Schritt „Check documented artifacts“ nach der Veröffentlichung
  (bei übersprungenem Schritt wird nur der Preflight-Job per Actions-API
  wiederholt) und verifiziert Tag, öffentliches/latest-Release, 9 Assets und
  den Release-Text gegen `NOTIZEN.md`. `--dry-run` zeigt nur den Plan,
  `--verify-only` läuft ohne Tag, Veröffentlichung und `Dist`; der Workflow
  `Release nachprüfen` führt diese Nachprüfung über `workflow_dispatch` aus.
- **Release-Doku aus einem Manifest:** `Docs/Release/v1.1.74/manifest.json`
  speichert Größen, Hashes und Prüfwerte zentral. `Tools/release_docs.py
  --sync` setzt die Blöcke `RELEASE_VALUES` und `DIST_ARTIFACTS` in README,
  AGENTS, HANDOFF, Release-Dokument und LAN-Runbook; `--check-docs` prüft
  Manifest, Blöcke und Release-Notizen gegen `Dist` oder eine Asset-Liste.
- **Design-Doku-Prüfung:** `Tools/check_doc_facts.py` prüft die aktuellen
  Dokumente anhand von `Config/WS2DocFactsPolicy.json` auf falsche
  Farbaussagen (mit Verneinungs-, Entfernungs- und Historienregeln) und falsche
  Zahlen gegen `Content/Data`; historische Release-Notizen, `HANDOFF.md` und
  datierte Arbeitsstände sind ausgenommen.
- **CI-Gates:** Die neuen Testmodule laufen in beiden CI-Gates und im
  Preflight; `Tools/check_release_workflow.py` prüft zusätzlich Manifest-Doku,
  Design-Doku-Prüfung und den Finalize-Workflow. Der gehostete Tag-Preflight
  prüft die dokumentierten Artefakte gegen die veröffentlichten
  Release-Assets.
- **Telefon-/LAN-Testpaket:** `Tools/run_phone_test_round.py` legt pro Runde
  `PRUEFLISTE.md`, `photos/` und `diagnostics/` an, installiert die APK, prüft
  Kaltstart und Vordergrund, sammelt Geräteinfos, Logcat, Absturzpuffer und
  Sitzungsdaten und schreibt `diagnosebericht.md` und `report.json`. Ohne Gerät
  meldet das Skript `PHONE_TEST_ROUND_BLOCKED`; `--prepare-only` erzeugt nur den
  Ordner. Die Vorlage `Docs/Pruefliste-Telefon-LAN-Test.md` hält die
  Prüfpunkte für Telefon und LAN fest.
- **Android-Prüfsumme getrennt:** `Tools/package_android.py` schreibt
  Fingerprint-Schema 2 mit `code_sha256` für Laufzeit- und Paketdateien und
  `support_sha256` für Werkzeuge, Tests, Doku, Workflows und die
  Werkzeug-Policies. `Tools/check_android_release.py` meldet reine
  Werkzeug-Änderungen als `TOOLING_FINGERPRINT_DRIFT` ohne Paket-Neubau;
  Laufzeit-Drift bleibt ein Fehler. Schema-1-Fingerprints werden weiter
  akzeptiert.
- **Keine Spielwertänderung:** Gameplay, Waffen, Gegner, Balance, Steuerung
  und Oberfläche bleiben gegenüber 1.1.73 unverändert; alle Inhalte aus 1.1.73
  sind enthalten.

### Tests

- **Python-Tests:** 463 Tests OK, 1 Umgebungs-Skip (`Build/unittest_1.1.74.log`).
  Neu bzw. erweitert sind `Tools/test_release_docs.py`,
  `Tools/test_release_finalize.py`, `Tools/test_doc_facts.py`,
  `Tools/test_phone_test_round.py` und `Tools/test_package_fingerprint.py`.
- **Release-Lauf:** `python Tools/release_all.py --version 1.1.74 --ue-root
  D:/Epic-Unreal/UE_5.9 --stop-after-sim` bestand Shipping, Editor,
  BuildCookRun, Windows-ZIP, Android-APK, Download-Größenprüfung, Delta
  1.1.73 → 1.1.74 und Update-Simulation (`RELEASE_ALL_LOCAL_OK`,
  `Build/release_all_1.1.74_local.log`).
- **Wächter:** `python Tools/bump_release.py --check` meldet
  `VERSION_SYNC_OK 1.1.74 (91)`; `python Tools/release_docs.py --check-docs
  --version 1.1.74` meldet `RELEASE_DOCS_OK`; `python
  Tools/package_windows_release.py --check-docs` meldet `DOC_ARTIFACTS_OK`;
  `python Tools/check_doc_facts.py` meldet `DOC_FACTS_OK`; `python
  Tools/check_release_workflow.py` meldet `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `python Tools/check_android_release.py --version 1.1.74` meldet
  `ANDROID_ARTIFACT_OK`.

### Artefakte 1.1.74

- **Windows-ZIP:** 427.577.562 Bytes, SHA-256
  `0dbf87fb7bc439870c8e39fe50b189b328ed5fd1829e332fde28a209e3c44106`
- **Android-APK:** 232.961.011 Bytes, SHA-256
  `6549f13256b6d49d638aed16f6179ff6228280ee89534482577a057c3543e9bc`
- **Delta 1.1.73 → 1.1.74:** 101.503.049 Bytes, SHA-256
  `0d2e3282ed56c348f69b6ce4e0c89269ff57ae34be04fdb0a1e621422fdbf6cb`
  (6 geändert, 0 entfernt)
- **Debug-Symbole:** 76.685.417 Bytes, SHA-256
  `3187bb3e5d23ef9ea702c88c249721688873f63979ea2b15cf3709831281f449`
- **Engine-Extras:** 21.828.121 Bytes, SHA-256
  `8f867a2effd6224d041ddec1332722a6b4ec8d0bf1328917e8f34e32578cdf46`
- **Äußere `.sha256`:** 319 Bytes, SHA-256
  `4679b54039497161252bf5cb82950c1e86270d64fbacff65a0511beaeb07af2e`
- **`SHA256SUMS.txt`:** 220 Bytes, SHA-256
  `7d874be6a4d9ea2c9db24bc4a4521f704447ad4c609417ffae29f10917e61618`
- **Update-Simulation:** 531.198.315 Bytes, 30 Einträge
- **Prüfwerte:** Download-Budget 285.000.000 Bytes, APK 232.961.011 Bytes,
  Luft 52.038.989 Bytes, Python-Tests 463 OK (1 Skip), Delta 6 geändert /
  0 entfernt
- **Version 1.1.74 · Android-Versionscode 91 · Paket
  `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`**

### Android-APK 1.1.74

Die APK trägt Paket `de.wiesbadensurvivors.ws2`, Version `1.1.74`,
Versionscode 91, native `arm64-v8a` und die v2-Signatur mit dem Release-Signer.
Quelle `D:/WS2-Android-1.1.74/`, Spiegel `Dist/Android-1.1.74/` und
`Dist/WiesbadenSurvivors2-1.1.74-Android-arm64.apk`.

## Offen

- Menschliche Telefon-Testrunde (BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl, Ergebnisbildschirm per Touch) und LAN-Test mit zwei echten
  Geräten.
- Android-Gerätecheck 1.1.74 ohne ADB-Gerät nicht möglich; letzter bestandener
  Gerätecheck: 1.1.70 auf dem Poco F7 Pro.
- Selbst gehosteter Windows-Runner `WS2-HP-UE59` offline; der Tag-Lauf
  überspringt den Windows-Job sauber und dokumentiert, der lokale Lauf mit
  UE 5.9 hat gebaut und veröffentlicht.
