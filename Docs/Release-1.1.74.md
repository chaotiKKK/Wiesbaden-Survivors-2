# Release 1.1.74

Kurznotiz zur Veröffentlichung: 1.1.74 ist ein Wartungsupdate. Spiel, Balance,
Bedienung und Darstellung bleiben wie in 1.1.73; neu sind die
Release-Werkzeuge, die Manifest-basierte Release-Dokumentation, die Prüfung
der Designdokumente, das Telefon-/LAN-Testpaket und die getrennte
Android-Prüfsumme. Details:
[Docs/Release/v1.1.74/NOTIZEN.md](Release/v1.1.74/NOTIZEN.md).

## Artefakte 1.1.74

Endstand aus dem Release-Lauf vom 27. Dezember 2026:

Alle Größen, Hashes und Prüfwerte stehen im Build-Manifest
`Docs/Release/v1.1.74/manifest.json` (einzige Quelle); der folgende Block wird
mit `python Tools/release_docs.py --sync --version 1.1.74` erzeugt:

<!-- RELEASE_VALUES:BEGIN -->
- Windows-ZIP: 427.577.562 Bytes, SHA-256 `0dbf87fb7bc439870c8e39fe50b189b328ed5fd1829e332fde28a209e3c44106`
- Android-APK: 232.961.011 Bytes, SHA-256 `6549f13256b6d49d638aed16f6179ff6228280ee89534482577a057c3543e9bc`
- Delta 1.1.73 → 1.1.74: 101.503.049 Bytes, SHA-256 `0d2e3282ed56c348f69b6ce4e0c89269ff57ae34be04fdb0a1e621422fdbf6cb`
- Debug-Symbole: 76.685.417 Bytes, SHA-256 `3187bb3e5d23ef9ea702c88c249721688873f63979ea2b15cf3709831281f449`
- Engine-Extras: 21.828.121 Bytes, SHA-256 `8f867a2effd6224d041ddec1332722a6b4ec8d0bf1328917e8f34e32578cdf46`
- Äußere `.sha256`: 319 Bytes, SHA-256 `4679b54039497161252bf5cb82950c1e86270d64fbacff65a0511beaeb07af2e`
- `SHA256SUMS.txt`: 220 Bytes, SHA-256 `7d874be6a4d9ea2c9db24bc4a4521f704447ad4c609417ffae29f10917e61618`
- Update-Simulation: 531.198.315 Bytes, 30 Einträge
- Prüfwerte: Download-Budget 285.000.000 Bytes, APK 232.961.011 Bytes, Luft 52.038.989 Bytes, Python-Tests 463 OK (1 Skip), Delta 6 geändert / 0 entfernt
- Version 1.1.74 · Android-Versionscode 91 · Paket `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`

| Artefakt | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.74-Windows-x64.zip` | 427.577.562 | `0dbf87fb7bc439870c8e39fe50b189b328ed5fd1829e332fde28a209e3c44106` |
| `WiesbadenSurvivors2-1.1.74-Android-arm64.apk` | 232.961.011 | `6549f13256b6d49d638aed16f6179ff6228280ee89534482577a057c3543e9bc` |
<!-- RELEASE_VALUES:END -->

- **Release-Ablauf:** `Tools/release_finalize.py` prüft Notizen und Doku,
  setzt und schiebt Tag `v1.1.74`, veröffentlicht über `Tools/release_all.py
  --skip-build --skip-package --skip-sim`, wartet auf die Tag-Workflows
  `Windows release` und `Python-Tests`, prüft den Preflight-Schritt „Check
  documented artifacts“ und verifiziert Tag, Release, 9 Assets und den
  Release-Text gegen `Docs/Release/v1.1.74/NOTIZEN.md`.
- **Release-Doku aus einer Quelle:** `Docs/Release/v1.1.74/manifest.json` hält
  Größen, Hashes und Prüfwerte zentral; `Tools/release_docs.py --sync` setzt
  die Blöcke `RELEASE_VALUES` und `DIST_ARTIFACTS` in README, AGENTS, HANDOFF,
  dieses Dokument und das LAN-Runbook. `Tools/check_doc_facts.py` prüft
  aktuelle Design-Dokumente anhand von `Config/WS2DocFactsPolicy.json`.
- **Testpaket und Prüfsumme:** `Tools/run_phone_test_round.py` legt einen
  Rundenordner mit `PRUEFLISTE.md`, Fotos und Diagnosebericht an;
  `Docs/Pruefliste-Telefon-LAN-Test.md` hält die Prüfpunkte fest.
  `Tools/package_android.py` schreibt Fingerprint-Schema 2 mit getrennten
  Prüfsummen für Laufzeit (`code_sha256`) und Werkzeuge (`support_sha256`).
- **Lokaler Lauf:** Build, Paketierung und Update-Simulation
  `RELEASE_ALL_LOCAL_OK` (`Build/release_all_1.1.74_local.log`);
  Veröffentlichung `RELEASE_ALL_OK v1.1.74 verified and public (9 assets)`
  (`Build/release_all_1.1.74_publish.log`); GitHub-Release `v1.1.74` ist
  Latest mit 9 Assets und Release-Notizen gleich
  `Docs/Release/v1.1.74/NOTIZEN.md`.

### Android-APK 1.1.74

Die Android-Zeile im generierten Block oben nennt Paket, Version, Versionscode,
minSdk, targetSdk und `arm64-v8a`; die APK trägt die v2-Signatur mit dem
Release-Signer.

## Offen

- Menschliche Telefon-Testrunde (BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl, Ergebnisbildschirm per Touch) und LAN-Test mit zwei echten
  Geräten.
- Android-Gerätecheck 1.1.74 ohne ADB-Gerät nicht möglich.
- Selbst gehosteter Windows-Runner `WS2-HP-UE59` offline; der Tag-Lauf
  überspringt den Windows-Job deshalb sauber und dokumentiert, der lokale Lauf
  mit UE 5.9 hat gebaut und veröffentlicht.
