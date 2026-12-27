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
Wächter- und Laufzeitfarben-Änderungen):

- Windows-ZIP: 427.576.061 Bytes, SHA-256
  `1b54b3fbb99f0f14baaa5d6aba2727235e8f891e3a5108dda2a739c0051587b6`.
- Android-APK: 232.954.663 Bytes, SHA-256
  `f20c2a05f7863750c10fb03a17fbeb0c1e77c3267b792e84148021a80254a48f`.
- Delta 1.1.72 → 1.1.73: 101.501.552 Bytes, SHA-256
  `9eebe984fcedfe0e55da394e5d5bd5b29ed999dbf735b20e0c5b1f7eeaa48f0e`.
- Debug-Symbole: 77.329.861 Bytes, SHA-256
  `c198785ce08453434e49d7706edab0919c929e0901ab0e6987eb87cfe55473d2`;
  Engine-Extras: 21.828.121 Bytes, SHA-256
  `629b6a4203e81717d42d6dd728e3200f0fb3be89c3bc3338143c1eb64a006e2a`;
  äußere `.sha256`: 319 Bytes, SHA-256
  `a193f2e87426cd100fb1447a23868717cb338c7a6426bc298bd6048ab39de0ad`;
  Update-Simulation: 531.836.644 Bytes, 30 Einträge, kein neuer Download nach
  Neustart.
- Wächter: gemeinsame Policy `Config/WS2MarkerPalettePolicy.json`; beide
  Wächter scannen alle Dateien unter `Source` (Endungen `.cpp`, `.h`, `.hpp`,
  `.inl`) vollständig, ohne Schlüsselwort- oder Helper-Ausnahmen; einzige
  Ausnahme ist der Palettentest selbst für seine Negativ-Fixtures. Benannte
  Farben (`FLinearColor::Yellow`, `FColor::Yellow`, `FLinearColor::Orange`,
  `FColor::Orange`, `FLinearColor::Gold`, `FColor::Gold`) werden erkannt.
  Negativ-Nachweise mit eingeschleustem Gelb in `WS2Crowd.cpp`:
  `Build/negative_probe_python.log` und `Build/negative_probe_ue.log` rot,
  danach `Build/unittest_marker_1.1.73.log` und
  `Build/ue_automation_1.1.73.log` wieder grün.
- Tests: Python-Tests (373 Tests OK, 1 Umgebungs-Skip;
  `Build/unittest_1.1.73.log`); UE-Automation 20 Tests in 9 Gruppen (Flow,
  Evade, Clarity, GroundMarkers, CombatReadability, DangerLanguage,
  BossSignatures, CoopSignals, UpgradeFeel), 0 Fehler
  (`Build/automation_marker_suites_1.1.73.log`), darunter
  `WS2.Combat.Flow.FeelRulesAndCallout`, `WS2.Combat.Evade.*` und
  `WS2.Visual.GroundMarkers.NoYellowAmber`;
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
  apk_bytes=232954663 budget_bytes=285000000 headroom_bytes=52045337`;
  GitHub-Release `v1.1.73` ist Latest mit 9 Assets und Release-Notizen
  gleich `Docs/Release/v1.1.73/NOTIZEN.md`.

### Android-APK 1.1.73

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.73-Android-arm64.apk` | 232.954.663 | `f20c2a05f7863750c10fb03a17fbeb0c1e77c3267b792e84148021a80254a48f` |

Paket `de.wiesbadensurvivors.ws2`, Version 1.1.73, Versionscode 90, minSdk 26,
targetSdk 36, native `arm64-v8a`, v2-Signatur mit dem Release-Signer.

## Offen

- Menschliche Telefon-Testrunde (BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl, Ergebnisbildschirm per Touch) und LAN-Test mit zwei echten
  Geräten.
- Android-Gerätecheck 1.1.73 ohne ADB-Gerät nicht möglich.
- Selbst gehosteter Windows-Runner `WS2-HP-UE59` offline; der Tag-Lauf
  überspringt den Windows-Job deshalb sauber und dokumentiert, der lokale Lauf
  mit UE 5.9 hat gebaut und veröffentlicht.
