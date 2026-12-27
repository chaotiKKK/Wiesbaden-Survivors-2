# Release 1.1.73

Kurznotiz zur Veröffentlichung: 1.1.73 entfernt die letzten gelben und
amber-farbenen Boden- und Zielmarkierungen, bündelt alle Markierungsfarben in
der zentralen Palette `WS2GroundMarkers`, scannt sämtliche `Source`-Dateien
vollständig gegen Gelb/Amber und sichert das mit einer gemeinsamen
Wächter-Policy (`Config/WS2MarkerPalettePolicy.json`) für Python- und
UE-Wächter ab. Details:
[Docs/Release/v1.1.73/NOTIZEN.md](Release/v1.1.73/NOTIZEN.md).

## Artefakte 1.1.73

Endstand aus dem Release-Lauf vom 26. Dezember 2026 (Neubau nach den
Wächter- und Laufzeitfarben-Änderungen sowie dem Abgleich der Arena-Akzente
in `Content/Data/arenas.json`, der Bereinigung veralteter Farbbenennungen und
der Gestaltungsdokumente):

Alle Größen, Hashes und Prüfwerte stehen im Build-Manifest
`Docs/Release/v1.1.73/manifest.json` (einzige Quelle); der folgende Block wird
mit `python Tools/release_docs.py --sync --version 1.1.73` erzeugt:

<!-- RELEASE_VALUES:BEGIN -->
- Windows-ZIP: 427.578.951 Bytes, SHA-256 `e50cd5ccd285e21e15cd9c626ddb7c0098d4d12795b1d4535e98288c1df80282`
- Android-APK: 232.955.839 Bytes, SHA-256 `720157c468a677b70fe3c4035f3b490d5481e1446fbe57c5c5b703d1d4200c1a`
- Delta 1.1.72 → 1.1.73: 101.504.442 Bytes, SHA-256 `4da495e3542d366b99fc70214b36b62a629272bae090f2c8fdbdceb530f03bde`
- Debug-Symbole: 76.700.754 Bytes, SHA-256 `056930bfba9f7939307792447e43fb633fdb9fd4eb72aa8d8f8a4454ccfe55d6`
- Engine-Extras: 21.828.121 Bytes, SHA-256 `629b6a4203e81717d42d6dd728e3200f0fb3be89c3bc3338143c1eb64a006e2a`
- Äußere `.sha256`: 319 Bytes, SHA-256 `b185ab0a664441b7e6eaafebb9dcd6fa65a121d9b1911eb18a10820e217876e9`
- `SHA256SUMS.txt`: 220 Bytes, SHA-256 `7bab356ec6fa6c56da5f2d6452e1738db4baaf538e7378ddf95b54514612b640`
- Update-Simulation: 531.210.754 Bytes, 30 Einträge
- Prüfwerte: Download-Budget 285.000.000 Bytes, APK 232.955.839 Bytes, Luft 52.044.161 Bytes, Python-Tests 372 OK (1 Skip), Delta 6 geändert / 0 entfernt
- Version 1.1.73 · Android-Versionscode 90 · Paket `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`

| Artefakt | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.73-Windows-x64.zip` | 427.578.951 | `e50cd5ccd285e21e15cd9c626ddb7c0098d4d12795b1d4535e98288c1df80282` |
| `WiesbadenSurvivors2-1.1.73-Android-arm64.apk` | 232.955.839 | `720157c468a677b70fe3c4035f3b490d5481e1446fbe57c5c5b703d1d4200c1a` |
<!-- RELEASE_VALUES:END -->

- Wächter: gemeinsame Policy `Config/WS2MarkerPalettePolicy.json`; beide
  Wächter scannen alle Dateien unter `Source` (Endungen `.cpp`, `.h`, `.hpp`,
  `.inl`, `.cs`, `.xml`) vollständig, ohne Schlüsselwort- oder
  Helper-Ausnahmen; einzige
  Ausnahme ist der Palettentest selbst für seine Negativ-Fixtures. Benannte
  Farben (`FLinearColor::Yellow`, `FColor::Yellow`, `FLinearColor::Orange`,
  `FColor::Orange`, `FLinearColor::Gold`, `FColor::Gold`) werden erkannt.
  Negativ-Nachweise mit eingeschleustem Gelb in `WS2Crowd.cpp`:
  `Build/negative_probe_python.log` und `Build/negative_probe_ue.log` rot
  (Gelb-Helper), `Build/negative_probe_named_python.log` und
  `Build/negative_probe_named_ue.log` rot (benannte Farben
  `FLinearColor::Yellow`/`FLinearColor::Gold`), danach
  `Build/unittest_marker_1.1.73.log` und
  `Build/ue_automation_1.1.73.log` wieder grün.
- Tests: Python-Tests (372 Tests OK, 1 Umgebungs-Skip;
  `Build/unittest_1.1.73.log`); UE-Automation 20 Tests in 9 Gruppen (Flow,
  Evade, Clarity, GroundMarkers, CombatReadability, DangerLanguage,
  BossSignatures, CoopSignals, UpgradeFeel), 0 Fehler
  (`Build/automation_marker_suites_1.1.73.log`), darunter
  `WS2.Combat.Flow.FeelRulesAndCallout`, `WS2.Combat.Evade.*` und
  `WS2.Visual.GroundMarkers.NoYellowAmber`; zusätzlich 15 Tests in Arena-,
  Sichtlinien-, Fortschritts- und Progressionsgruppen, 0 Fehler
  (`Build/automation_arena_suites_1.1.73.log`), darunter der
  Akzentabgleich der Arena-Atmosphäre mit `arenas.json` und der Regelname
  `Abendrose`;
  `Tools/bump_release.py --check` `VERSION_SYNC_OK 1.1.73 (90)`,
  `Tools/package_windows_release.py --check-docs` `DOC_ARTIFACTS_OK`,
  `Tools/check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`,
  `Tools/check_android_release.py --version 1.1.73` `ANDROID_ARTIFACT_OK`.
- GitHub-CI auf Tag `v1.1.73` (finaler Commit): Der Tag-Workflow
  `Windows release` hat einen gehosteten `preflight`-Job auf `windows-latest`,
  der die vollständigen Python-Tests (16 Module), den Versions-Sync, die
  Doku-Artefaktprüfung gegen die veröffentlichten Release-Assets und den
  Workflow-Preflight ausführt und danach per Actions-API prüft, ob ein
  selbst gehosteter Runner online ist. Der Windows-`build`-Job hängt von
  diesem Ergebnis ab und wird bei fehlendem Runner sauber übersprungen und in
  der Job-Zusammenfassung dokumentiert; der Lauf bleibt grün. Der Workflow
  `Python-Tests` läuft zusätzlich bei Tags `v*`. Die konkrete Run-ID des
  grünen Tag-Laufs steht im Abschlussbericht und im GitHub-Actions-Verlauf.
- Lokaler Lauf: Build/Paketierung/Update-Simulation
  `RELEASE_ALL_LOCAL_OK` (`Build/release_all_1.1.73_local.log`);
  Veröffentlichung `RELEASE_ALL_OK v1.1.73 verified and public (9 assets)`
  (`Build/release_all_1.1.73_publish.log`); `DOWNLOAD_SIZE_OK 1.1.73
  apk_bytes=232955839 budget_bytes=285000000 headroom_bytes=52044161`;
  GitHub-Release `v1.1.73` ist Latest mit 9 Assets und Release-Notizen
  gleich `Docs/Release/v1.1.73/NOTIZEN.md`.

### Android-APK 1.1.73

Die Android-Zeile im generierten Block oben nennt Paket, Version, Versionscode,
minSdk, targetSdk und `arm64-v8a`; die APK trägt die v2-Signatur mit dem
Release-Signer.

## Offen

- Menschliche Telefon-Testrunde (BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl, Ergebnisbildschirm per Touch) und LAN-Test mit zwei echten
  Geräten.
- Android-Gerätecheck 1.1.73 ohne ADB-Gerät nicht möglich.
- Selbst gehosteter Windows-Runner `WS2-HP-UE59` offline; der Tag-Lauf
  überspringt den Windows-Job deshalb sauber und dokumentiert, der lokale Lauf
  mit UE 5.9 hat gebaut und veröffentlicht.
