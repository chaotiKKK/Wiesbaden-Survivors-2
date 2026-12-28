## Release 1.1.75 (28. Dezember 2026)

1.1.75 ist ein Wartungsupdate: Spiel, Balance und Darstellung bleiben wie in
1.1.74; die Shop-Schelle im LAN kommt jetzt zuverlässig beim Gegenüber an
(Flash und Ton). Version `1.1.75`, Android-Versionscode `92`; Details in
`Docs/Release-1.1.75.md` und `Docs/Release/v1.1.75/NOTIZEN.md`.

- **Shop-Schelle im LAN:** `ServerRequestShopSlap` und `ClientPlayShopSlap`
  sind jetzt zuverlässig (Reliable) statt unzuverlässig; der Empfänger-Flash
  und der Treffer-Ton gingen im Zwei-Prozess-Beleg vorher in rund der Hälfte
  der Läufe verloren. Der Proof `WS2ShopIndependentNetProof` vergibt zwei
  echte Stufenaufstiege statt fester 20 XP und hält beide Prüf-Figuren für
  Welle 1 unverwundbar.
- **Release-Werkzeuge:** `Tools/release_finalize.py` wiederholt leere oder
  fehlerhafte Preflight-Job-Abfragen kurz und begrenzt (6 Versuche, 5 s
  Abstand) und bricht bei dauerhaften HTTP-Fehlern (401/403/404) sofort ab;
  Tests in `Tools/test_release_finalize.py`. `Docs/Runner-Ersatz.md` ist neu
  gegliedert (Einrichten, Labels, Wiederholung, lokaler Weg) und wird durch
  `Tools/test_release_runner_fallback.py` gesichert.
- **Offline-Vorprüfung der Telefonrunde:** Der Editor-Test
  `WS2.Audio.Binka40Probe` decodiert die drei Musik-Titel und misst Spitzen,
  RMS und integrierte Lautheit (ITU-R BS.1770-4) sowie repräsentative
  SFX-Clips; `Tools/measure_binka_levels.py` rechnet die Ausgabepegel mit den
  Musik- und Mixer-Konstanten und das Verhältnis Musik zu SFX. Die Belege für
  Ergebnisbildschirm-Scrollen (Screenshots) und den Empfänger-Flash der Schelle
  (Zwei-Prozess-Automation, `SHOP SLAP accepted by recipient`) stehen unter
  `Docs/evidence/phone-offline-1.1.75/INDEX.md`. Der Rundenordner wurde mit
  `python Tools/run_phone_test_round.py --prepare-only` angelegt.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.75
  --ue-root D:/Epic-Unreal/UE_5.9 --stop-after-sim` → `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.75_local.log`); Veröffentlichung über `python
  Tools/release_finalize.py --version 1.1.75` (ruft `release_all.py --version
  1.1.75 --skip-build --skip-package --skip-sim` auf) → `RELEASE_ALL_OK v1.1.75
  verified and public (9 assets)` (`Build/release_all_1.1.75_publish.log`).
- **Werte aus dem Build-Manifest:** `Docs/Release/v1.1.75/manifest.json` ist
  die einzige Quelle für Größen, Hashes und Prüfwerte; `python
  Tools/release_docs.py --sync --version 1.1.75` setzt den folgenden Block in
  die Dokumente ein.

<!-- RELEASE_VALUES:BEGIN -->
- Windows-ZIP: 428.586.185 Bytes, SHA-256 `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26`
- Android-APK: 233.916.991 Bytes, SHA-256 `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a`
- Delta 1.1.74 → 1.1.75: 428.452.461 Bytes, SHA-256 `7b9a5ad622a42382e73b0584b29854bf8b28d18a1b0fc2681f85be5c0f1e360c`
- Debug-Symbole: 77.970.929 Bytes, SHA-256 `6dadff1378756972395a618e31869f819da59f2c5dd68b1cbbbc5375f1d9a2e8`
- Engine-Extras: 21.828.119 Bytes, SHA-256 `8b286804fd39d0b5ae7e40457d9ec3800e49d9bf1c8f53c28b6b95425ee1e0d8`
- Äußere `.sha256`: 319 Bytes, SHA-256 `e8268acb68edf586c931b902847edeac596331cd89cbd5cae6e7b246e7fe90de`
- `SHA256SUMS.txt`: 220 Bytes, SHA-256 `4b2078697c0ae3ddf6037e9810003ac4779a476a666ccd4292d3de571a98fcbe`
- Update-Simulation: 533.523.222 Bytes, 30 Einträge
- Prüfwerte: Download-Budget 285.000.000 Bytes, APK 233.916.991 Bytes, Luft 51.083.009 Bytes, Python-Tests 468 OK (1 Skip), Delta 18 geändert / 0 entfernt
- Version 1.1.75 · Android-Versionscode 92 · Paket `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`

| Artefakt | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.75-Windows-x64.zip` | 428.586.185 | `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26` |
| `WiesbadenSurvivors2-1.1.75-Android-arm64.apk` | 233.916.991 | `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a` |
<!-- RELEASE_VALUES:END -->

## Release 1.1.74 (27. Dezember 2026)

1.1.74 ist ein Wartungsupdate: Spiel, Balance und Bedienung bleiben wie in
1.1.73. Version `1.1.74`, Android-Versionscode `91`; Details in
`Docs/Release-1.1.74.md` und `Docs/Release/v1.1.74/NOTIZEN.md`.

Die vier priorisierten Werkzeug-Punkte sind in 1.1.74 veröffentlicht.

- **Release-Ablauf:** `Tools/release_finalize.py` prüft Notizen und Doku,
  setzt/schiebt Tag `v<Version>`, veröffentlicht über `Tools/release_all.py
  --skip-build --skip-package --skip-sim`, wartet auf die Tag-Workflows
  `Windows release` und `Python-Tests`, prüft den Preflight-Schritt „Check
  documented artifacts“ nach der Veröffentlichung (bei übersprungenem Schritt
  wird nur der Preflight-Job per Actions-API wiederholt) und verifiziert Tag,
  öffentliches/latest-Release, 9 Assets und den Release-Text gegen `NOTIZEN.md`.
  `--dry-run` zeigt nur den Plan, `--verify-only` läuft ohne Tag/Veröffentlichung
  und ohne `Dist` (prüft zusätzlich den Inhalt von `SHA256SUMS.txt` und beiden
  `.sha256`-Sidecars über die Releases-API) auch im neuen Workflow
  `.github/workflows/release-finalize.yml` (`workflow_dispatch`, `actions: write`,
  `contents: read`). Tests: `Tools/test_release_finalize.py` (21 Tests).
- **Telefon-/LAN-Testpaket:** `Tools/run_phone_test_round.py` legt pro Runde
  `PRUEFLISTE.md` (Datum, Uhrzeit, Foto), `photos/` und `diagnostics/` an,
  installiert die APK, startet `Tools/check_android_arm64_device.py` (Kaltstart,
  Vordergrund, Absturz/ANR, Screenshot), sammelt Geräteinfos, Logcat,
  Absturzpuffer und die Sitzungsdaten des Spiels (`Saved/WS2/Perf.json`) und
  schreibt `diagnosebericht.md` und `report.json`. Ohne Gerät:
  `PHONE_TEST_ROUND_BLOCKED`; `--prepare-only` erzeugt nur den Ordner. Vorlage:
  `Docs/Pruefliste-Telefon-LAN-Test.md`; Tests: `Tools/test_phone_test_round.py`
  (13 Tests). Die eigentliche Testrunde bleibt beim Nutzer.
- **Paket-Prüfsumme getrennt:** `Tools/package_android.py` nutzt
  Fingerprint-Schema 2 (`code_sha256` nur Laufzeit/Paket, `support_sha256` für
  Werkzeuge/Tests/Doku/Workflows und die Werkzeug-Policies
  `Config/WS2MarkerPalettePolicy.json`/`Config/WS2DocFactsPolicy.json`).
  `Tools/check_android_release.py` meldet reine Support-Änderungen als
  `TOOLING_FINGERPRINT_DRIFT` ohne Neubau und bleibt grün; Laufzeit-Drift bleibt
  ein Fehler. Schema-1-Fingerprints werden über `legacy_code_sha256` weiter
  akzeptiert. Tests: `Tools/test_package_fingerprint.py` (8 Tests).
- **Release-Doku aus einer Quelle:** `Docs/Release/v1.1.74/manifest.json` hält
  Größen, Hashes und Prüfwerte zentral; `Tools/release_docs.py --sync` füllt die
  Blöcke `RELEASE_VALUES` und `DIST_ARTIFACTS` in README, AGENTS, HANDOFF,
  `Docs/Release-1.1.74.md` und `Docs/LAN_VALIDATION_RUNBOOK.md`,
  `--check-docs` prüft Manifest, Blöcke und `NOTIZEN.md` gegen `Dist` bzw. eine
  Asset-Liste. `Tools/check_doc_facts.py` mit `Config/WS2DocFactsPolicy.json`
  prüft alle aktuellen Dokumente auf falsche Farbaussagen (Ausnahmen müssen die
  Farbaussage im selben Satzteil regieren: Verneinung direkt vor der
  Farbnennung, regierendes Historien-/Entfernungswort davor, bejahendes
  Entfernungsverb direkt danach oder direkte Verneinung mit Prädikatsnomen
  „Gelb ist nicht die Markierungsfarbe.“; die Verneinung eines
  Entfernungszustands wird gemeldet; Historienwörter zählen vor der
  Farbnennung (auch mit Komma oder Doppelpunkt: „Formerly, the HUD was yellow.“, „Historisch gesehen: Der Rahmen war gelb.“, „Der Rahmen war ursprünglich gelb.“, „Der Rahmen war vormals gelb.“, „Der Rahmen war einst gelb.“, „The HUD used to be yellow.“, „The HUD was yellow in the past.“) oder direkt danach am Satzende („Der Rahmen war gelb früher.“, „Der Rahmen war gelb früher einmal.“, „Der Rahmen war gelb, historisch betrachtet.“, „Der Rahmen war gelb, laut Doku früher.“, „Gelb war der Rahmen früher.“, „The HUD was yellow (formerly).“), nicht in anderen Teilsätzen; ein späteres „und
  nicht …“, „und nicht entfernt“, „und war früher rot“ oder „sowie kein …“
  lässt eine positive Aussage nicht durch; Farbnamen umfassen auch englisch
  „yellow“ samt Hilfsverben und Kontraktionen („The HUD won't be yellow.“,
  „The HUD cannot be yellow.“, „The HUD is no more yellow.“, „The HUD used to be yellow.“, „The HUD is no longer yellow.“, „The HUD has not been yellow.“, „The HUD is by no means yellow.“, „The HUD never shows yellow.“ und
  „Formerly, the HUD was yellow.“ bleiben sauber; die Verneinung eines Entfernungszustands mit Kontraktion oder Modalverb wird gemeldet; positive aktive Aussagen mit markiert/erscheint/leuchtet und marks/appears/glows/indicates werden gemeldet, verneinte aktive Formen wie „Gelb markiert den Rahmen nicht.“ bleiben sauber) sowie Zusammensetzungen wie „goldgelb“, „gelblich“, „Goldton“ und „Gelb-Gold“; Verneinungen wie „weder …
  noch“, „isn't“, „No HUD element is yellow.“, „No HUD element can be yellow.“, „No HUD element shows yellow.“, „No HUD element is visibly yellow.“, „Kein Rahmen kann gelb sein.“, „Kein Rahmen zeigt Gelb.“, „Nirgends auf dem Boden ist der Kreis gelb.“, „Weder Rahmen noch Ring sind
  gelb.“, „Weder Rahmen noch Ring sind jemals gelb.“, „Weder Rahmen noch Ring sind sichtbar gelb.“, „Neither frame nor ring can be yellow.“, „Neither frame nor ring is visibly yellow.“, „Never is the HUD
  yellow.“, „The HUD is nowhere yellow.“, „Nirgends im HUD ist gelb zu sehen.“, „Der Rahmen ist nirgends gelb.“,
  „Niemals ist der Rahmen gelb.“, „Never has the HUD been yellow.“,
  „Weder ist der Rahmen gelb noch der Ring amber.“ und „Gelb ist der Rahmen nicht.“ zählen ebenfalls,
  die Verneinung eines Entfernungszustands dagegen nicht;
  „nicht ganz/vollständig/teilweise“, „durchaus nicht“, „keinesfalls“, „keineswegs“, „auf keinen Fall“, „in keinster Weise“, „nicht im Geringsten“, „by no means“, „under no circumstances“, „in no way“ und „nowhere near“ vor der Farbnennung und in Nachstellung
  („Der Rahmen ist nicht ganz gelb.“, „Der Rahmen ist keinesfalls gelb.“, „Der Rahmen ist auf keinen Fall gelb.“, „Der Rahmen ist in keinster Weise gelb.“, „Der Rahmen ist nicht im Geringsten gelb.“, „Der Rahmen ist nie und nimmer gelb.“, „Der Rahmen ist nicht immer gelb.“, „Der Rahmen war nicht früher gelb.“, „The HUD is in no way yellow.“, „The HUD is nowhere near yellow.“, „Gelb ist der Rahmen nicht ganz.“, „Gelb ist der Rahmen, keinesfalls.“, „Gelb ist der Rahmen, auf keinen Fall.“, „Gelb ist der Rahmen nicht im Geringsten.“, „Gelb ist der Rahmen nicht, ganz und gar nicht.“, „Gelb ist auf dem HUD nicht zu sehen.“, „Gelb wird auf dem HUD nicht angezeigt.“, „Der Rahmen ist nicht einmal gelb.“, „Gelb ist der Rahmen nicht im Entferntesten.“, „Unter keinen Umständen ist der Rahmen gelb.“, „Der Rahmen ist mitnichten gelb.“, „Kein Rahmen wurde gelb.“, „Weder Rahmen noch Ring wurden gelb.“, „Der Rahmen war seinerzeit gelb.“, „The HUD was yellow in earlier times.“, „The HUD didn't turn yellow.“, „No HUD row ought to be yellow.“ und „Die Markierung ist nicht grünlich-gelb.“) zählen; weitere Verbformen und Füllwörter (auch necessarily/normally/unbedingt/dauerhaft/grundsätzlich/zwingend/immer/wieder), präpositionale Verneinungen (in keiner Zeile, in/on no HUD row, auf keinem Rahmen), mehrteilige Bindestrich-Mischformen (grünlich-gelb, rot-grün-gelb), Historienwörter (seinerzeit, zu jener Zeit, zu dieser Zeit, back then, at that time), positive Partizipial- und Modalaussagen mit Farbe sowie noch ausstehende Entfernung (yet/still/likely/unlikely/going/about/due/bound to be removed, to be removed, zu entfernen, entfernt werden) sowie englische Doppelkontraktionen, ausstehendes Entfernen mit get/become, deutsche Konjunktiv-II-Formen (wäre/hätte), präpositionale Verneinungen mit Wörtern dazwischen, Grad- und Zeitadverbien, „in“ vor der Farbe sowie flektierte Artikel/Adjektive, weitere Historienphrasen (anno dazumal, vor Zeiten, vor Jahren, long ago, years ago), lange Nachstellungs-Historien, bejahte Entfernungssynonyme (verschwunden/gelöscht/beseitigt/gone/deleted/fehlt; verneintes „fehlt nicht“ wird gemeldet), Em-Dash-Listen und Komma-Nachsätze mit beliebigen Modifikatoren vor dem Entfernungsverb (Verneinung davor/danach und ausstehendes Entfernen werden gemeldet) sind abgedeckt; ergänzend bleiben Modifikatoren mit „ohne“/„without“ bejaht, Verneinungen nach „aber“ oder Gedankenstrich werden gemeldet, aufgeführte Präpositionen (darunter durch und seit), Artikel, flektierte Adjektive und Perfekt-Hilfsverben (have/has/had) zählen als Füllwörter, Listenketten über Gedankenstrich, Komma und Konjunktionen werden mitgeführt, enden aber an eigenständigen Teilsätzen (auch bei Komma oder Gedankenstrich, wenn nach der nächsten Farbe ein eigenes Prädikat folgt und keine längere Liste oder Konjunktion vorliegt); Klammerzusätze nach dem Entfernen ändern die Bejahung nicht, „nicht ohne“ gilt nur bei direkt davorstehender Verneinung (Füllwörter dazwischen erlaubt; Hebungen wie „unbedingt“ sind keine positive Aussage) als positive Aussage; eine wiederholte Absenz in einer Liste über Schrägstrich, & oder + bleibt verneinend, bis zu sechs Filler werden erkannt, und flektierte Formen wie „dunklen“/„dunklem“ sind abgedeckt; Nachstellungs-Historien sind nicht auf eine feste Wortzahl begrenzt; „Die Markierung ist gelb, wurde später entfernt.“ zählt als bejahtes Entfernen nach Komma; die Palette-Listen „Gelb & Amber“, „Gelb+Amber“ und „Gelb und/oder Amber“ bleiben ohne Gelb sauber; „nur/lediglich/bloß/only/just“
  nach einer Verneinung hebt sie auf, Adverbien vor einem verneinten
  Entfernungsverb werden gemeldet, „und/and/sowie“ trennen Satzteile für
  Historienausnahmen; „Kein Rahmen ist gelb.“ und „No HUD element is yellow and
  no marker is amber.“ zählen als Verneinung) und Zahlen gegen `Content/Data`;
  Release-Notizen, `Docs/ReleaseCandidate-*.md`, `Docs/Release/**`,
  `Docs/evidence/**`, `HANDOFF.md` und die in der Policy gelisteten datierten
  historischen Arbeitsstände sind ausgenommen. Rot/red gehört nicht zur erfassten Farbpalette und wird ausschließlich in der Doppelverneinung erfasst (Verneinungswort vor „ohne“/„without“ mit Rot/red dahinter, auch mit Füllwörtern, Formen wie rotes/rote/roten/roter/rotem, rötlich/rotfarben und Komposita wie dunkelrot/hellrot/tiefrot); einfache Rot-Beschreibungen wie „roter Down-Ring“ und Hebungen wie „nicht unbedingt ohne“ bleiben sauber.
  `AGENTS.md` nennt jetzt 8 Arenen (7 + Proberaum), 21 Helden und 48
  Waffen/240 Tiers wie README und Datenbestand. Tests: `Tools/test_release_docs.py`,
  `Tools/test_doc_facts.py`.
- **Integration:** Die fünf neuen Testmodule laufen in beiden CI-Gates und im
  Preflight; `Tools/check_release_workflow.py` prüft zusätzlich
  `release_docs.py --check-docs`, `check_doc_facts.py` und den
  Finalize-Workflow. Diese Nacharbeiten sind in Release 1.1.74 enthalten.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.74
  --ue-root D:/Epic-Unreal/UE_5.9 --stop-after-sim` → `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.74_local.log`); Veröffentlichung `python
  Tools/release_all.py --version 1.1.74 --skip-build --skip-package --skip-sim`
  → `RELEASE_ALL_OK v1.1.74 verified and public (9 assets)`
  (`Build/release_all_1.1.74_publish.log`).
- **Werte aus dem Build-Manifest:** `Docs/Release/v1.1.74/manifest.json` ist
  die einzige Quelle für Größen, Hashes und Prüfwerte; `python
  Tools/release_docs.py --sync --version 1.1.74` setzt den folgenden Block in
  die Dokumente ein.

Der aktuelle Werteblock steht im Abschnitt Release 1.1.75.

## Release 1.1.73 (26. Dezember 2026)

1.1.73 entfernt die letzten gelben und amber-farbenen Boden- und
Zielmarkierungen, bündelt alle Markierungsfarben in der zentralen Palette
`WS2GroundMarkers` und sichert das mit einer gemeinsamen Wächter-Policy und
vollständigem Quellscan ab. Version `1.1.73`, Android-Versionscode `90`;
Details in `Docs/Release-1.1.73.md` und `Docs/Release/v1.1.73/NOTIZEN.md`.

- **Änderungen:** Neue zentrale Palette `WS2GroundMarkers` mit 74 Farben ohne
  Gelb, Gold oder Amber; Stun-Ring eis-cyan, Bresche-Füllung kühlweiß,
  Shooter-Marker himmelblau; Rollen-, Lesbarkeits-, Koop-, Upgrade-, Flow-,
  Boss- und HUD-Cues aus der Palette; Fusionstints Lavendel/Korallenrot;
  EnemyAttack klar grün, Core-Weiß für Schuss-, Danger-, Mortar- und
  Boss-Defeat-Kerne; alle übrigen warmen Farbliterale in `Source` (u. a.
  `WS2Crowd.cpp`, `WS2BossDefeatRender.cpp`, `WS2PlayerPawn.cpp`,
  `WS2PlayerController.cpp`, Arena-, Brandmauer-, Titel- und UI-Akzente) sind
  auf Rose, Pflaume, Lavendel oder Kupferrot umgestellt. Spielwerte und
  Balance bleiben gleich. Die Arena-Akzente in `Content/Data/arenas.json`
  stimmen mit der Atmosphärentabelle überein (Warmer Damm heißt jetzt
  `Abendrose`); veraltete Farbbenennungen in Kommentaren, Proof-Helfern und
  den Gestaltungsdokumenten (Arena, Flow, Koop, Fusion, Boss-Signaturen) sind
  bereinigt.
- **Wächter:** `Config/WS2MarkerPalettePolicy.json` ist die einzige Quelle für
  `Tools.test_marker_palette` und `WS2.Visual.GroundMarkers.NoYellowAmber`
  (Palette, Detektor, benannte Farben, Scan-Wurzeln/-Endungen, einzige
  Ausnahme `WS2GroundMarkerPaletteTest.cpp`, strikte Dateien, Erwartungen,
  Crowd-Block, Negativ-Proben). Beide Wächter scannen alle `Source`-Dateien
  vollständig ohne Schlüsselwort- oder Helper-Ausnahmen; Negativ-Tests mit
  eingeschleustem Gelb in früher ausgenommenen Dateien werden nachweislich rot
  (`Build/negative_probe_python.log`, `Build/negative_probe_ue.log`), ebenso
  Proben mit benannten Farben
  (`Build/negative_probe_named_python.log`, `Build/negative_probe_named_ue.log`).
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.73
  --ue-root D:/Epic-Unreal/UE_5.9 --stop-after-sim` → Exit 0,
  `RELEASE_ALL_LOCAL_OK`; Beleg `Build/release_all_1.1.73_local.log`. Der
  Runner `WS2-HP-UE59` ist offline; der Lauf lief lokal mit UE 5.9.
  `DOWNLOAD_SIZE_OK 1.1.73 apk_bytes=232955839 budget_bytes=285000000
  headroom_bytes=52044161`; Delta 1.1.72 → 1.1.73 `PASS` (6 geändert,
  0 entfernt, 101.504.442 Bytes); Update-Simulation 1.1.72 → 1.1.73 `PASS`
  (531.210.754 Bytes, 30 Einträge, kein neuer Download nach Neustart).
  Veröffentlichung aus den fertigen `Dist`-Paketen mit
  `--skip-build --skip-package --skip-sim` → `RELEASE_ALL_OK v1.1.73 verified
  and public (9 assets)` in `Build/release_all_1.1.73_publish.log`.
- **Werte aus dem Build-Manifest:** `Docs/Release/v1.1.73/manifest.json` ist
  die einzige Quelle für Größen, Hashes und Prüfwerte; der aktuelle Block
  steht im Abschnitt Release 1.1.74.

- **Android-APK 1.1.73:** Paket `de.wiesbadensurvivors.ws2`, Versionscode 90,
  native `arm64-v8a`, v2-Signatur mit dem Release-Signer; Quelle
  `D:/WS2-Android-1.1.73/`, Spiegel `Dist/Android-1.1.73/` und
  `Dist/WiesbadenSurvivors2-1.1.73-Android-arm64.apk`.
- **Prüfungen:** Editor-Build `RELEASE_BUILD_OK steps=3 attempts=3`
  (`Build/release_all_1.1.73_local.log`); UE-Automation 20 Tests in 9 Gruppen
  (Flow, Evade, Clarity, GroundMarkers, CombatReadability, DangerLanguage,
  BossSignatures, CoopSignals, UpgradeFeel), 0 Fehler
  (`Build/automation_marker_suites_1.1.73.log`; Einzellauf-Wächter grün in
  `Build/ue_automation_1.1.73.log`), sowie 15 Tests in Arena-, Sichtlinien-,
  Fortschritts- und Progressionsgruppen, 0 Fehler
  (`Build/automation_arena_suites_1.1.73.log`); Python-Tests 372 Tests OK,
  1 Umgebungs-Skip (`Build/unittest_1.1.73.log`); die GitHub-CI auf Tag
  `v1.1.73` führt die nicht-Runner-abhängigen Prüfungen (Python-Tests,
  Versions-Sync, Doku-Artefakte gegen die Release-Assets,
  Workflow-Preflight) im gehosteten `preflight`-Job aus und überspringt den
  Windows-Build-Job bei offline Runner `WS2-HP-UE59` sauber und dokumentiert;
  `Tools/bump_release.py --check` → `VERSION_SYNC_OK 1.1.73 (90)`;
  `Tools/check_release_workflow.py` → `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `Tools/package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`;
  `Tools/check_android_release.py --version 1.1.73` → `ANDROID_ARTIFACT_OK`.
- **Gerätecheck:** Für 1.1.73 nicht möglich (kein Gerät per ADB verbunden);
  letzter bestandener Gerätecheck: 1.1.70 (87) auf dem Poco F7 Pro.
- **Menschliche Testrunden bleiben offen:** Telefon-Testrunde und LAN-Test mit
  zwei Geräten (`Docs/Plan-Naechstes-Release.md`).

## Release 1.1.72 (26. Dezember 2026)

1.1.72 entfernt die letzten gelben Bodenkreise und verbessert die
Release-Werkzeuge. Version `1.1.72`, Android-Versionscode `89`; Details in
`Docs/Release-1.1.72.md` und `Docs/Release/v1.1.72/NOTIZEN.md`.

- **Änderungen:** Goldring beim perfekten Ausweichen entfernt (Zeitlupe,
  Adrenalin, Erstattung, Klang, Haptik, Banner, Koop-Signal bleiben); goldene
  Bodenkreise von Notfall-Geschütz, Powerchord, Power-Paket und Sprengsatz
  entfernt; Abschleppkralle-Linie und Bullseye-Dart-Cue blau; Sprengsatz-Burst
  magenta (statt orange). Werte und übrige Fähigkeitsfarben gleich.
- **Release-Werkzeuge:** `Tools/bump_release.py --version <Version>` und
  `--check`; neue Testmodule `test_release_runner_fallback`,
  `test_release_147_ux`, `test_camera_impact_debug_gate` und
  `test_bump_release` in beiden CI-Gates; `check_release_workflow.py` prüft die
  Spiegelung der Testmodule; `PyYAML` wird in beiden Workflows installiert.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.72
  --ue-root D:/Epic-Unreal/UE_5.9` → Exit 0, `RELEASE_ALL_OK v1.1.72 verified
  and public (9 assets)`; Beleg `Build/release_all_1.1.72_local.log`. Der
  Runner `WS2-HP-UE59` ist offline; der Lauf lief lokal mit UE 5.9.
  `DOWNLOAD_SIZE_OK 1.1.72 apk_bytes=232953311 budget_bytes=285000000
  headroom_bytes=52046689`; Delta 1.1.71 → 1.1.72 `PASS` (6 geändert,
  0 entfernt, 101.504.368 Bytes); Update-Simulation 1.1.71 → 1.1.72 `PASS`
  (531.331.049 Bytes, 30 Einträge, kein neuer Download nach Neustart).
- **Windows-ZIP 1.1.72:** 427.578.875 Bytes, SHA-256
  `6c66b897d9b6033638c6ccb4167615fb1cc3dfa7ae37625c7c66aa8f95338b9c`;
  Debug-Symbole 76.814.959 Bytes, Engine-Extras 21.828.121 Bytes.
- **Android-APK 1.1.72:** 232.953.311 Bytes, SHA-256
  `4898bfdb8b3b401beed47181a8bbbcc36480db346307b10ca56841057b3644c3`, Paket
  `de.wiesbadensurvivors.ws2`, Versionscode 89, native `arm64-v8a`, v2-Signatur;
  Quelle `D:/WS2-Android-1.1.72/`, Spiegel `Dist/Android-1.1.72/` und
  `Dist/WiesbadenSurvivors2-1.1.72-Android-arm64.apk`.
- **Prüfungen:** Editor-Build `RELEASE_BUILD_OK steps=3 attempts=3`
  (`Build/release_all_1.1.72_local.log`); UE-Automation `WS2.Combat.Evade`
  2 Tests, 0 Fehler (`Build/automation_evade_1.1.72.log`); Python-Tests
  462 Tests OK, 2 Umgebungs-Skips (`Build/unittest_1.1.72.log`);
  `Tools/bump_release.py --check` → `VERSION_SYNC_OK 1.1.72 (89)`;
  `Tools/check_release_workflow.py` → `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `Tools/package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`.
- **Gerätecheck:** Für 1.1.72 nicht möglich (kein Gerät per ADB verbunden);
  letzter bestandener Gerätecheck: 1.1.70 (87) auf dem Poco F7 Pro.
- **Menschliche Testrunden bleiben offen:** Telefon-Testrunde und LAN-Test mit
  zwei Geräten (`Docs/Plan-Naechstes-Release.md`).

## Release 1.1.71 (26. Dezember 2026)

1.1.71 ist ein Wartungsupdate: Spiel, Balance und Bedienung bleiben wie in
1.1.70. Version `1.1.71`, Android-Versionscode `88`; Details in
`Docs/Release-1.1.71.md` und `Docs/Release/v1.1.71/NOTIZEN.md`.

- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.71
  --ue-root D:/Epic-Unreal/UE_5.9` → Exit 0, `RELEASE_ALL_OK v1.1.71 verified
  and public (9 assets)`; Beleg `Build/release_all_1.1.71_local.log`. Der
  Runner `WS2-HP-UE59` ist offline; der Lauf lief lokal mit UE 5.9.
  `DOWNLOAD_SIZE_OK 1.1.71 apk_bytes=232953395 budget_bytes=285000000
  headroom_bytes=52046605`; Delta 1.1.70 → 1.1.71 `PASS` (6 geändert,
  0 entfernt); Update-Simulation 1.1.70 → 1.1.71 `PASS` (531.277.262 Bytes,
  30 Einträge, kein neuer Download nach Neustart).
- **Windows-ZIP 1.1.71:** 427.577.845 Bytes, SHA-256
  `b0821ca34060de95b11470ef6203815b68d35c5f5e465f03d6ddc834f29add5e`.
- **Android-APK 1.1.71:** 232.953.395 Bytes, SHA-256
  `c29b7719a7ef8cc17da91590c65ff28c1f286fb7ecca72fcd58e470b8b7e1538`, Paket
  `de.wiesbadensurvivors.ws2`, Versionscode 88, native `arm64-v8a`.
- **Release-Werkzeuge:** `--draft-only` in `Tools/release_all.py`;
  `RELEASE_RUNNER_LABELS`-Fallback für den Runner (`Docs/Runner-Ersatz.md`).
- **Menschliche Testrunden bleiben offen:** Telefon-Testrunde und LAN-Test mit
  zwei Geräten (`Docs/Plan-Naechstes-Release.md`).

## Release 1.1.70 (26. Dezember 2026)

1.1.70 bringt die Ergebnisstatistik nach dem Lauf („SCHADEN JE QUELLE“) mit
scrollbarem Touch-Layout und die Option „Bildschirm-Erschütterung aus“; alles
aus 1.1.69 ist enthalten. Version `1.1.70`, Android-Versionscode `87`;
Details in `Docs/Release-1.1.70.md` und `Docs/Release/v1.1.70/NOTIZEN.md`.

- **Lokaler Release-Lauf (Endstand mit Touch-Layout-Fix):** `python
  Tools/release_all.py --version 1.1.70 --ue-root D:/Epic-Unreal/UE_5.9
  --stop-after-sim` → Exit 0, `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.70_final_local.log`); Shipping, Editor, BuildCookRun
  `PASS` (`RELEASE_BUILD_OK steps=3 attempts=3`), Windows-ZIP, Android-APK,
  `DOWNLOAD_SIZE_OK 1.1.70 apk_bytes=232951727 budget_bytes=285000000
  headroom_bytes=52048273`, Delta 1.1.69 → 1.1.70 `PASS` (6 geändert, 0
  entfernt), Update-Simulation 1.1.69 → 1.1.70 `PASS` (531.362.356 Bytes, 30
  Einträge, kein neuer Download nach Neustart).
- **Android-APK 1.1.70:** 232.951.727 Bytes, SHA-256
  `DFF8F689636E86ABA1E4BB9B717772E802BD2C4665AEDE2F46F703895EE7BC73`,
  Paket `de.wiesbadensurvivors.ws2`, Versionscode 87, minSdk 26, targetSdk 36,
  native `arm64-v8a`, v2-Signatur mit dem Release-Signer,
  `ANDROID_ARTIFACT_OK`. Quelle `D:/WS2-Android-1.1.70/`, Spiegel
  `Dist/Android-1.1.70/` und `Dist/WiesbadenSurvivors2-1.1.70-Android-arm64.apk`.
- **Windows-ZIP 1.1.70:** 427.578.596 Bytes, SHA-256
  `8D2F2D73BF8468D8365D4592195822FFC1ADC41D9F7F856041272B0E064C23B3`;
  Debug-Symbole 76.855.024 Bytes, Engine-Extras 21.828.121 Bytes.
- **Gerätecheck Poco F7 Pro (`f030379a`, Android 17/API 37):**
  `adb install -r` der 1.1.70-APK über 1.1.69 `Success`; Upgrade-Pfad
  1.1.69 → 1.1.70 per `check_android_arm64_device.py --update-from-apk`
  bestanden; frische Installation `ANDROID_ARM64_ACCEPTANCE_OK` (Kaltstart,
  Vordergrund 15 s, kein `FATAL EXCEPTION`/ANR). Belege:
  `Docs/evidence/android-device-20261226-1.1.70/INDEX.md`.
- **Menschliche Testrunde bleibt offen** (z. B. BINKA-40-Hörbarkeit,
  Flash-Empfänger, Spielgefühl auf dem Telefon); sie ist kein Agentenschritt.

## Nachtrag 23. Dezember 2026: In-App-Update 1.1.53 → 1.1.54 und Rueckkehr auf 1.1.55 am Poco F7 Pro

Der In-App-Update-Weg **1.1.53 (Code 70) → 1.1.54 (Code 71)** wurde am
23. Dezember 2026 auf dem Poco F7 Pro (`f030379a`) vollstaendig durchlaufen:
Die veroeffentlichte 1.1.53-APK (323.302.007 Bytes, SHA-256 `b5cc0aed…69460b`)
wurde per `adb install -r -d` ueber 1.1.55 installiert (03:08:05; Spielstaende
und Daten blieben erhalten). Der oeffentliche Feed fuehrt inzwischen 1.1.55 als
neueste Version; deshalb wurde fuer den 1.1.53-Client nur die Feed-Antwort
ueber den dokumentierten QA-Schalter `-ws2updateapi=` auf die echte
GitHub-Release `v1.1.54` begrenzt (Loopback-Server via `adb reverse`, echte
GitHub-API-Daten mit unveraenderten Asset-URLs und Digests, kein
`-ws2updatedlbase`-Override). Der vorhandene `Updates/`-Ordner wurde fuer den
Test nach `Updates.keep` umbenannt, damit die 1.1.54-APK nicht wiederverwendet
wird, und danach unveraendert zurueckbenannt.

Belegt sind: Update-Hinweis „Version 1.1.54 ist verfuegbar · 308 MB · Download
ueber WLAN empfohlen.“ mit `HERUNTERLADEN` auf 1.1.53 (03:12:20); WLAN-Download
ab 03:12:38 von der offiziellen GitHub-Release-URL (Feed-Server nur
`GET /releases`); Abbruch per `am force-stop` bei 50 % (03:13:05, `.part`
170.065.179 Bytes); Neustart 03:13:23 ohne Auto-Download; Fortsetzen ab altem
Offset nach Tipp 03:13:40 (59 % / 183,0 MiB, `.part` 203.325.228 Bytes; kein
Neustart bei 0); Download-Ende 03:14:08 mit 323.310.655 Bytes und SHA-256
`c6e1668a…0247` (veroeffentlichte 1.1.54-APK); `UPDATE INSTALLIEREN` →
Android-Resolver „Oeffnen mit“ (Einmalig) → Google-Paketinstaller „Diese App
aktualisieren?“ (Aktualisieren 03:15:37) → PackageManager „installation
completed“ 03:15:40 → App-Neustart PID 9813; MIUI-Dialoge „Riskante App“ und
„Scan ueberspringen?“ uebersprungen; Titel „Version 1.1.54“. Paket danach
1.1.54/71, `lastUpdateTime=2026-12-23 03:15:40`, `firstInstallTime`
unveraendert, Signatur `7c25a7d9`, `base.apk`-Hash = veroeffentlichte
1.1.54-APK, 10 Spielstaende byte-identisch.

**Speicherpruefung:** Sie wurde mit 1.1.54 neu eingefuehrt (`WS2UpdateStorage.h`,
Cleanup alter `.part`-Dateien); der 1.1.53-Client, der den Download auf 1.1.54
ausfuehrt, hat sie noch nicht (Tag `v1.1.53` ohne `WS2UpdateStorage`). Fuer die
Geraetepruefung der 1.1.54-Speicher-/Aufraeumroutine wurde direkt anschliessend
per In-App-Update **1.1.54 → 1.1.55** ueber den oeffentlichen Feed aktualisiert
(ohne Override): Zwei vor dem Tipp kuenstlich angelegte alte `.part`-Dateien
fremder Pakete waren 3 s nach `HERUNTERLADEN` entfernt, die neue `.part` wuchs;
Download 03:18:25–03:19:09 (262.243.935 Bytes, SHA-256 `a1363913…a62f`),
Systemdialoge, Installation 03:19:52 auf 1.1.55/72. Die positive Speicherpruefung
selbst ist in der Shipping-App weder sichtbar noch im Logcat; der Freiraum lag
bei 88 GB (benoetigt rund 324 MB). Die Sperrmeldung bei zu wenig Platz wurde
auf dem Telefon nicht ausgeloest; sie ist ueber `WS2.Update.StorageSpace`
(Success, 178/178 Tests) und `Tools/test_android_update_install.py` (18 Tests OK)
abgedeckt.

**Endstand:** `Updates/` wieder identisch mit dem Ausgangszustand (13 APKs),
`UECommandLine.txt`, `/data/local/tmp`-Reste, `adb reverse` und Feed-Server
entfernt; finaler Kaltstart 03:21:13 (PID 11642) Intro → Titel „Version
1.1.55“, Logcat nur APK-Kommandozeile; Standard-INI `9d3a8c74…`,
`SeenVersion=1.1.55`; 10 Spielstaende byte-identisch mit vorher. Belege:
`Docs/evidence/phone-abnahme-20261221/update-1153-1154-20261223/`
([`INDEX.md`](Docs/evidence/phone-abnahme-20261221/update-1153-1154-20261223/INDEX.md)).
Release-Assets und `Docs/Release/v1.1.55/NOTIZEN.md` blieben unveraendert.

## Nachtrag 23. Dezember 2026: In-App-Update auf 1.1.55 und Sichtpruefung der 1.1.55-APK am Poco F7 Pro

Das Poco F7 Pro (`f030379a`, `192.168.1.157`) hat sich am 23. Dezember 2026 per
**In-App-Update** von 1.1.54 (Code 71) auf die veroeffentlichte
**1.1.55-APK (Code 72, 262.243.935 Bytes, SHA-256
`a13639134c545ac10a5f8fc05b3b45517ec2773a91f10c0dfcc13e14f4c8a62f`)**
aktualisiert (02:24:38–02:28:05): Update-Banner, WLAN-Download mit
`am force-stop` bei 44 % (`.part` 121.794.807 Bytes), Neustart mit erneutem
Banner, Fortsetzen ab altem Offset (sofort 53 % / 134,2 MiB, `.part`
157.561.712 Bytes), Download-Ende mit SHA-256-Pruefung („Version 1.1.55
geprueft.“), `UPDATE INSTALLIEREN` → Android-Resolver „Oeffnen mit“ (Einmalig)
→ Google-Paketinstaller „Diese App aktualisieren?“ (Aktualisieren) →
PackageManager „installation completed“ 02:28:05, App-Neustart PID 30293
02:28:06 mit APK-Kommandozeile. Danach MIUI-Systemdialog „Riskante App“
(Version 1.1.55) uebersprungen; kein App-Fehler. Paket danach 1.1.55/72,
`lastUpdateTime=2026-12-23 02:28:05`, `firstInstallTime=2026-12-09 19:53:40`
unveraendert, Signatur `7c25a7d9` gleich, `base.apk` SHA-256 = veroeffentlichte
APK (`Dist/WiesbadenSurvivors2-1.1.55-Android-arm64.apk`); kein `adb install`
noetig. Titel danach „Version 1.1.55“ ohne Update-Banner; 10 Spielstaende
byte-identisch; INI nur `SeenVersion=1.1.54` → `1.1.55`; Kaltstart 02:29:59
(PID 30844) Intro → Titel mit nur APK-Kommandozeile im Logcat.

Sichtpruefung der 1.1.55-APK (Layout-Fixes bei 135 %/HUD 80 %/Hochkontrast):
Fix 1 Rezepte 1/5 und 2/5 vollstaendig lesbar; Fix 2 im LAN-Koop-Shop mit
Windows-Shipping 1.1.55 (`Dist/Release-1.1.55/Windows`, Gast David) als
Telefon-Host (Leonidas, `192.168.1.157:7777`, neroberg): Gast 02:36:55
beigetreten, `RUN START players=2` 02:38:30, `SHOP intermission wave=1
revision=1 materials=54` 02:38:50, `Fertig` klar links von `Chat`; Fix 3 im
Solo-Lauf 02:41:01–02:41:27: Kopfgeldpanel, ELITE-Leiste und Schadenszahlen
(`6 ×2`, `41 ×16`, `8`) ohne Ueberlappung, Trace `BOUNTY SPAWN wave=2` /
`BOUNTY KILL wave=2`; Fix 4 in der LAN-Wartelobby: Fusszeile, 6 Karten und
Wortlabels `RATHAUS`/`BRUNNEN`. Danach Standard-INI zurueck (`TextPercent=100`,
`InterfaceScalePercent=100`, `HighContrast=False`, `SeenVersion=1.1.55`,
Hash `9d3a8c74…`), `UECommandLine.txt`, Trace und `/data/local/tmp`-Reste
entfernt; finaler Kaltstart 02:41:53 (PID 4106) Intro → Titel „Version
1.1.55“, Logcat 6391 Zeilen mit nur APK-Kommandozeile; 10 Spielstaende
byte-identisch mit vor dem Update; `Updates/` enthaelt die 1.1.55-APK ohne
`.part`-Reste. Belege: `Docs/evidence/phone-abnahme-20261221/update-20261223/`
([`INDEX.md`](Docs/evidence/phone-abnahme-20261221/update-20261223/INDEX.md)).
Der Host-Trace von L1 wurde vor L2 geloescht und liegt nicht als Rohdatei bei;
L1 ist ueber Gast-Trace, Screenshots und die live abgerufenen Host-Trace-Zeilen
belegt. Release-Assets und `Docs/Release/v1.1.55/NOTIZEN.md` blieben
unveraendert. Damit sind die geraetegebundenen offenen Punkte der 1.1.55
(In-App-Update und Sichtpruefung der APK Code 72) erledigt.

## Nachtrag 23. Dezember 2026: Windows-Shipping fuer Telefon-APK 1.1.54 gebaut und LAN-Koop geprueft

Der Windows-Shipping-Build wurde aus dem aktuellen Branch-Stand (HEAD `e6f9a1a`,
Code `3a2db3a`, Release 1.1.55) mit **Projektversion 1.1.54** neu gebaut, damit
seine UE-Netzwerkversion zur installierten Telefon-APK 1.1.54 (Code 71) passt:
`Dist/Release-1.1.55-phone154/Windows/` (gitignoriert; Launcher 174.592 Bytes,
SHA-256 `57740a59…6a37`; Shipping-EXE 188.887.552 Bytes, SHA-256
`771135f4…0230`; BuildCookRun `PASS`, 147,53 s, `BUILD SUCCESSFUL`, Exit 0,
Log `Build/release_buildcookrun_phone154.log`, Kopie im Belegordner).
Einzige Aenderung am Arbeitsbaum war temporaer `ProjectVersion=1.1.54` in
`Config/DefaultGame.ini`;
danach zurueckgesetzt, Arbeitsbaum sauber. `Dist/Release-1.1.55`
(Projektversion 1.1.55, fuer Android-APK 1.1.55) und die Release-Assets blieben
unveraendert.

Ursache der Unvertraeglichkeit: `FNetworkVersion::GetLocalNetworkVersion`
bezieht `ProjectVersion` in die CRC32-Netzwerkversion ein. Der normale
Shipping-Build 1.1.55 (Projektversion 1.1.55) wird vom Telefon-Host 1.1.54
schon beim Handshake abgelehnt (Gast-Trace: `LAN JOIN`, lokaler
`arena=kurpark`-Zwischenstand, sofort `PRUNE 1 -> 0`/`LOGOUT`, Host ohne
`PLAYER JOIN`; Versuche 01:35 und 01:38). Mit Projektversion 1.1.54 trat ein
Editor-`-game`-Gast bei (`PLAYER JOIN slot=1 ... players=2` 01:48:20, Gast in
`arena=neroberg`); die Replikationsklassen des Branch-Stands passen also zur
APK 1.1.54.

Koop-Test am 23. Dezember 2026 mit dem Poco F7 Pro (`f030379a`, APK 1.1.54/71,
`192.168.1.157`) als Host (Leonidas; temporaere `UECommandLine.txt`:
`-ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2CoopTrace.log
-ws2invuln=1`, PID 20827) und dem Kompatibilitaets-Shipping-Gast (David,
PID 3168, `-ws2join=192.168.1.157 -ws2hero=david -windowed -ResX=1280
-ResY=720 -UserDir=... -ws2trace=...`):

- 01:34:29 `LAN HOST bind=0.0.0.0:7777 local=192.168.1.157:7777 arena=neroberg`,
  `LAN WAITING LOBBY role=host`; 01:53:17 Host `PLAYER JOIN slot=2 ...
  hero=david ... players=2`, Gast `ARENA MOOD arena=neroberg` und
  `LAN WAITING LOBBY role=client`; kein `PRUNE`/`LOGOUT` in der Sitzung.
- 01:55:27 `RUN START players=2 full=1 arena=neroberg hero=Leonidas
  run=930A384876314324AB2DA24138F75171 serial=1`; Welle 1 bis 01:55:47, Shop 1
  (`materials=55`), Vorschau `WELLE 2 · PANZER · ELITEALARM`.
- 01:56:47 Host bereit, 01:57:04 Gast bereit (`SHOP player ready wave=1
  revision=1/2`), 01:57:06 `WAVE START RESUME run=1 wave=2`; Welle 2 mit
  `WAVE REPORT wave=2 players=2 text=KAMPFBERICHT  ·  Welle 2`, Shop 2
  (`SHOP intermission wave=2 revision=3 materials=58`) und Vorschau
  `WELLE 3 · FERNKAMPF` 01:57:31. Gespeicherte Screenshots: Telefon (Lobby-
  Buttons, Welle 1 mit David 80/110 LP, Shop, Welle 2, Titel) und Gast (Shop
  nach Welle 1, Welle 2 mit Leonidas 110/119 LP); ein Gast-Blick auf Welle 1
  wurde nur live gesehen, nicht gespeichert.
- 01:59:05 Gast beendet; Telefon-App `force-stop`, `UECommandLine.txt` und
  `WS2CoopTrace.log` entfernt; Kaltstart 01:59:26 (PID 25081) nur mit
  APK-Kommandozeile, Titel `Version 1.1.54` bei 100 % ohne Hochkontrast; alle
  10 Spielstaende vor/nach bytegleich; `Saved/WS2/` nur `LastCrash.txt`,
  `Perf.json`, `SessionState.txt`.

Belege, Hashes, Trace-Auszuege und Dateiliste:
`Docs/evidence/phone-abnahme-20261221/coop-20261223/INDEX.md` und
`.../build_compat.txt`. Geraetegebunden offen bleibt das In-App-Update auf
1.1.55 (Telefon weiter auf 1.1.54; nach dem Update passt der normale
Release-Build 1.1.55); nicht geraetegebunden offen: BINKA 40, Empfaenger-Flash,
menschliche Testrunde.

## Nachtrag 23. Dezember 2026: MuzzleProof `fused-held` nachgeholt, zweiter Reset und Kaltstart

Mit dem installierten Layout-Fix-APK (262.242.935 Bytes, SHA-256
`59a5e33f…da2d`) lief am 22. Dezember 2026 23:58 der MuzzleProof-Lauf samt
neuem `fused-held-*`-Shot (temporäre `UECommandLine.txt`:
`-ws2trace=.../WS2MuzzleTrace.log -ws2invuln=1 -ws2muzzleproof=1
-ws2shoptestsolo=1`, PID 9263, Start-Logcat archiviert):
`MUZZLE PROOF RESULT weapons=48 chains=3 fused=5 shots_requested=70
shots_verified=70 live_samples=11 live_max_streams=2
live_max_start_delta=99.258 live_max_tip_delta=0.000 real=41.357`, 5
`fused-held-*`-Shots, 0 fehlend. Belege (Proof-Log, Trace, Logcat, gehaltene
und Schuss-Shots):
`Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`. Danach
wurde das Telefon erneut auf Standard gesetzt, `UECommandLine.txt`,
`WS2MuzzleTrace.log`, `WS2PackageTrace.log` und `Saved/WS2/MuzzleProof/`
wurden entfernt und der finale Kaltstart (23. Dezember 2026 00:04:16, PID
10321) nutzt nur die APK-Kommandozeile (2 Treffer aus 5557 Logcat-Zeilen) mit
Intro → Titelmenü:
`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`.
Gerätegebunden offen bleibt nur das In-App-Update; nicht gerätegebunden offen
sind BINKA 40, der Empfänger-Flash und die menschliche Testrunde
(`Docs/evidence/phone-abnahme-20261221/INDEX.md`, `Offene Punkte (Stand
23. Dezember 2026)`).

## Nachtrag 22. Dezember 2026: Layout-Fix-APK am Telefon belegt, danach Standard und Kaltstart

Der Branch-Arbeitsstand ist als Android-Shipping-APK gebaut und auf dem Poco
F7 Pro (`f030379a`) installiert:
`C:/WS2-Android-1.1.54-layoutfix-20261222/WiesbadenSurvivors2-Android-arm64.apk`,
262.242.935 Bytes, Version 1.1.54 / Code 71, SHA-256 `59a5e33f…da2d`
(`Build/layoutfix_android_package_20261222.log`). Zwei minimale Shipping-Guards
waren dafür nötig (`WS2Hud.cpp`-Testgetter, `WS2UpgradeFeel.cpp`-
`static_assert`/`FallbackCheck`). Bei 135 % Schrift, HUD 80 % und Hochkontrast
sind alle vier Layout-Fixes am Gerät per Screenshot und Trace belegt
(Lobby-Fußzeile/Wortlabels, Koop-Shop `Fertig` links von `Chat`,
Kopfgeld/Elite/Schadenszahlen, Rezeptseiten 1/5 und 2/5). Der Koop lief mit
einem Editor-`-game`-Gast aus demselben Quellstand; der Windows-Shipping-Build
1.1.54 vom 20. Dezember ist wegen geänderter Replikationsklassen nicht
netzwerkkompatibel und wurde direkt nach dem Login getrennt. Danach wurden die
Standardwerte wiederhergestellt, alle Proof-/Trace-Kommandodateien entfernt und
der finale Kaltstart zeigt nur die APK-Kommandozeile mit Studio-Intro →
Titelmenü (Logcat, Screenshots, INI-Endstand). Belege und offene Punkte:
`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`,
`Docs/evidence/phone-abnahme-20261221/INDEX.md`.

## Nachtrag 22. Dezember 2026: Telefon zurückgesetzt, Normalstart bestätigt

Das Poco F7 Pro (`f030379a`) ist wieder verbunden. Die aus dem MuzzleProof-Lauf
vom 21. Dezember liegen gebliebene `UECommandLine.txt` (Ursache für fehlendes
Intro/Hauptmenü, direkten Leonidas-Arena-Start und die hängende Proof-Kamera)
ist entfernt; die noch gespeicherten von den Standardwerten abweichenden
Werte (135 % Schrift, Hochkontrast, HUD 80 %, Master 61 %, Pixel-Filter an,
Effektdichte minimal) sind über „Alle
Einstellungen zurücksetzen“ auf Standard gesetzt (Schrift 100 %, HUD 100 %,
Hochkontrast aus, Audio 100 %, Pixel-Filter aus, Effektdichte voll). Ein
Kaltstart ohne Übersteuerung zeigt laut Logcat (`Using APK commandline`, nur
`-project=...`) und Screenshots Studio-Intro und Titelmenü. Ein zusätzlicher
Kaltstart mit temporärem reinem Trace-Flag (danach entfernt) belegt im Trace
`STARTUP studio` → `STARTUP title canLoad=1` (0 `RUN START`, 0
`MUZZLE PROOF`) und nach Touch-Auswahl `RUN START ... arena=neroberg
hero=Leonidas`; Einzelspieler mit Leonidas in `neroberg` ist per Touch
spielbar (gehaltene D-Pad-Tasten bewegen Held und Kamera). Belege:
`Docs/evidence/phone-abnahme-20261221/reset-20261222/INDEX.md`.

## Nachtrag 22. Dezember 2026: Flow-Spielgefühl für Gameplay, Grafik und Spielspaß

Auftrag „Gameplay, Grafik und Spielspaß verbessern“: Das Flow-System meldet
sich jetzt in allen drei Bereichen, ohne Balance-, JSON- oder Asset-Änderung.
`Source/WS2Core/Public/WS2FlowFeel.h`/`WS2FlowFeel.cpp` sind die einzige Quelle
für Magnet (Radius 330 + 65 je Stufe, Tempo 900 + 90 je Stufe), die komplette
Bodenaura und den Callout. Die Aura-Tabelle (`FAuraStyle`) trägt auch
Bogenzahl, Bogenlücke, Segmentzahl, Balkenbreite/-höhe, Überlappung,
Konturfarbe, Konturbreite/-zversatz, Boden-Z (8,2), Drehung und Kronen-Balken
(Offset, Breite, Höhe, Winkel); Stufe 1 = 3 blaue Bögen (5 Balken, Lücke
0,46 rad, Breite 3,8), Stufe 2 = 6 orange Bögen (4 Balken, Lücke 0,30 rad,
Breite 4,6), Stufe 3 = goldener Vollring (1 Bogen ohne Lücke, 18 Balken,
Breite 5,4) mit 4 Kronen-Balken. `WS2PlayerPawn` rendert nur noch generisch
über den neuen gemeinsamen Bodenbalken-Baukasten
`Source/WS2Gameplay/Public/WS2GroundBars.h`/`WS2GroundBars.cpp` (`CreateMesh`,
`FlushMesh`, `Polar`, `Segment`, `AddBar`, `AddArc`), den auch
`WS2CoopSignalsRender.cpp` statt seiner eigenen Kopien nutzt (Standardwerte
2,6/0,05 für Koop-Signale, Flow-Tabelle übergibt 2,4/0,04). `MaxStage` ist ein
Alias auf `WS2StageOne::MaxFlowStage`, der Callout-Bereich kommt aus
`CalloutFirstStage = 1` und `CalloutLastStage = MaxStage - 1` (`static_assert`
in `WS2FlowFeel.cpp`). Die Callout-Aktivregel steht einmal in `WS2FlowFeel::IsCalloutActive` (der
Controller übergibt sie an `AdvanceCallout`, das `FlowCalloutTime` bei Shop,
Niedergang, inaktiver Welle und Ergebnis leert); `SWS2Hud::FlowCalloutVisible()`
prüft nur `FlowCalloutTime > 0` und Text. `UpdateFlowAura` schreibt bei jedem
Stufenwechsel Akzent- und Konturfarbe aus der aktiven Tabellenzeile in die
beiden MIDs. `FlowChainKills` ist `UPROPERTY(Replicated)`
mit `DOREPLIFETIME` neben `FlowStage`/`FlowProgress`, damit LAN- und
Relay-Clients die echte Kette statt `Kette 0` zeigen; Felder `FlowChainKills`
und `FlowCallout*` liegen in `FWS2RunState`; `SWS2Hud` zeigt die Karte
zwischen Koop-Signal-Banner und Arena-Intro. Callout bei Stufe 1/2:
`IM FLUSS · STUFE n/3`, `Kette n · noch x bis ZUGABE`, 1,4 s, Deckkraft
0,95; mit „Wenige Blitze“ Puls ×0,35 und Deckkraft höchstens 0,72; ein
Stufenabfall (auch 2 → 1) leert den Callout sofort, Stufe 3 nutzt das
vorhandene Banner `DEINE ZUGABE IST BEREIT`. Gameplay:
`AWS2Crowd::UpdatePickups` nutzt Magnet und Tempo der Flow-Stufe des nächsten
Spielers (Aufnahme weiter 55; Ablauf-Gutschrift über `PreserveExpiredPickup`
unverändert, Wirtschaft gleich). Grafik: `AWS2PlayerPawn::UpdateFlowAura`
(direkt nach `UpdateFlowLight` im Tick) baut zwei
`UInstancedStaticMeshComponent`-Ebenen (Kontur + Akzent,
`/Engine/BasicShapes/Cube`, `/Game/Art/M_WS2Color` mit MID `Color`) auf
`Style.GroundZ` um den Helden, rotierend und über `AuraPulse` pulsierend;
ausgeblendet bei Liegen, Shop, inaktiver Welle, beendetem Ergebnis und
Dedicated Server. Tests: `WS2.Combat.Flow.FeelRulesAndCallout` (Tabelle inklusive gepinnter
Altwerte 66/76/86, Boden 8,2, Kontur 2,4/0,04, Bereich, `IsCalloutActive`-
Wahrheitstabelle, `CPF_Net`, Callout-Automat, HUD mit Timer-Regel),
`WS2.Combat.Flow.FeelWorldAura` (Balkenzahl, Breite, Kontur, Boden-Z und
Akzent-/Konturfarbe auf allen drei Stufen direkt gegen die Tabelle) und `WS2.Combat.WavePickup.FlowMagnet`
(Laufzeit mit echtem `UpdatePickups`: Stufe 0 zieht Drop bei 300 ein; Drop
bei 360 außerhalb läuft ab und wird erst bei Wellenende gutgeschrieben; Drop
bei 500 bleibt auf Stufe 0 liegen und wird auf Stufe 3 gezogen);
`WS2.Combat.WavePickup.Expiry` nutzt Ablageplätze `PickupMagnetRadius(0)+30`.
Proof `-ws2proof=stageone` prüft `flow_callout1`, `flow_callout1_sub`,
`flow_callout2`, `flow_callout2_sub` und `flow_callout3_hidden`. Endstand:
Editor-Build `Succeeded` (`Build/p14_build.log`), Automation `WS2.`
**208/208 Success**, 0 Fehlschläge (`Build/p14_auto_full.log`), Python
**434 Tests OK** (skipped=2, `Build/p14_python_tests.log`),
`DOWNLOAD_SIZE_OK 1.1.54 ... apk_bytes=323310655 headroom_bytes=26689345`,
`git diff --check` sauber. Sichtbelege mit dem End-Build, Desktop 1920×1080
(PID 15444) und Touch 1280×720 (PID 30688):
`STAGE ONE HUD PROOF DONE result=PASS fails=0`, Callouts jeweils
`inside=1 fits=1`; sechs Screenshots per Auge geprüft (blau/orange/gold,
Bild gegenüber vorherigem Build unverändert). Belege:
`Docs/evidence/flow-spielgefuehl-20261222/INDEX.md`, Beschreibung:
`Docs/Flow-Spielgefuehl-20261222.md`. Keine echte Android-Hardware und kein
Gamepad-Lauf in dieser Runde; nichts committet oder gepusht.

## Nachtrag 22. Dezember 2026: Punkt 6 im Live-Koop mit zweiseitigem Urteil belegt

Punkt 6 wurde in echten Zwei-Spieler-Koop-Runden geprüft: zwei getrennte
Spielprozesse auf einem PC über Loopback (Host Desktop 1280×720, Client Touch
1600×720 mit 135 % Textskalierung, je eigenes `-UserDir`, Port 7793, echte
`Saved/SaveGames` unberührt). Host-Proof `-ws2runoutcomeproof=coop` mit
Peer-Gate `-ws2requirepeer=1` (nur Host-Kommandozeile; `bRequirePeerBeforeRun`
in `WS2GameMode.cpp`, auch für `final`), Koop-Ablauf in
`WS2RunOutcomeProof.cpp` (123 Kills, Boss-Abschluss 5 → 10 → 20, natürlicher
Sieg) und `RUN PROGRESS VIEW`-Logging in `WS2PlayerController.cpp`.

**Zweiseitiges Urteil:** Der Client prüft in `UpdateRunOutcomeProof` seinen
replizierten HUD-Stand und die tatsächlich angezeigten HUD-Texte
(`GetRunProgressTextForTest`, `GetResultProgressTextForTest`,
`GetResultSummaryTextForTest`, `GetRunProgressFractionForTest` sowie die
tatsächlich angezeigten umgebrochenen Texte
`GetResultProgressDisplayTextForTest`/`GetResultSummaryDisplayTextForTest`),
loggt `RUN COOP PROOF CLIENT result=PASS ... progressDisplay=[...]
summaryDisplay=[...]` und sendet die Werte/Texte per Server-RPC
`ServerSubmitCoopProofVerdict` an den Host. Der RPC akzeptiert nur Slot 1; der
Host speichert das Urteil one-shot in `ReceiveCoopProofClientVerdict`
(`RUN COOP PROOF CLIENT_VERDICT received=1 result=PASS ...`), wartet in
`CoopStepAwaitClientVerdict` höchstens 8 s, vergleicht alle Felder sowie
`track`/`resultTrack`/`summary` und die Anzeige-Texte (ohne Leerzeichen) mit
seinem autoritativen `BuildHudState`-Stand, loggt `RUN COOP PROOF CLIENT_ACCEPTED
... displayMatch=1` und beendet erst dann mit `Finish(true, ...)`. `Finish` setzt ein PASS ohne empfangenes PASS-Urteil auf
FAIL zurück. Endstand (`Build/p11_build.log`): `RUN COOP PROOF RESULT mode=coop
result=PASS reason=coop_progress_and_summary_client_confirmed run=1
outcome=victory wave=20 cleared=20 target=20 players=2 kills=123 profileRuns=1
bestWave=20 bestBefore=0 levelBefore=1 level=11 xpGain=223 newBest=1 applied=1
medal=1 profileMedal=1 clientVerdictReceived=1 clientVerdictPass=1
clientVerdictRun=1 ...`; Profil gespeichert (`runs=1 bestWave=20 kills=123
mastery=Leonidas masteryXp=223 medals=1`). Negativläufe mit
`-ws2coopverdict=fail` → Host `result=FAIL reason=client_verdict_failed
... clientVerdictReceived=1 clientVerdictPass=0`; mit `-ws2coopverdict=suppress`
→ Host `result=FAIL reason=client_verdict_missing ... clientVerdictReceived=0
clientVerdictPass=0` nach 8 s, Client `result=SUPPRESSED clientOk=1 sent=0`;
mit `-ws2coopverdict=mismatch` (PASS mit verfälschtem `summaryDisplay`) → Host
`result=FAIL reason=client_verdict_hud_mismatch ... clientVerdictReceived=1
clientVerdictPass=1`.
Die laufende Track-Zeile unterscheidet sich nur als beabsichtigte Desktop-/Touch-
Kurzform (`WELLEN 20/20 · Arena abgeschlossen` vs. `20/20 · Arena geschafft`);
der Client zeigt im Siegpanel erwartungsgemäß `Warte auf den Gastgeber.` und
nur `Zum Hauptmenü`. Außerdem bricht der Host-Proof bei fehlendem Peer nach
120 s mit `coop_run_did_not_start` ab.

Gefundene und behobene Abweichung: Im 135-%-Touch-Ergebnispanel verdeckte die
Zielzeile die letzte Bilanzzeile (`Arena-Medaille: Bronze`). In
`WS2Hud.cpp`/`WS2Hud.h` werden Fortschritt, Bilanz, Ziel und Beste Waffe jetzt
vorab auf 640 px umbrochen (`*DisplayText()`, `AutoWrapText(false)`) und bei
`TextPercent() > 100` mit `MeasureWrappedHudTextHeight` (2,25 × Glyphenhöhe je
Zeile + 6) ausreichend hoch reserviert; bei 100 % bleibt das Desktop-Layout
kompakt. Die Endstand-Aufnahme ersetzt
`Docs/evidence/rundenfortschritt-20261222/touch/victory_result_135.png`.
Belege: `Docs/evidence/rundenfortschritt-20261222/INDEX.md` (sechzehn
Screenshots, davon vier unter `coop/`, sowie Markerlogs inklusive vier
sechs Negativ-Markerlogs) und `Docs/Rundenfortschritt-20261222.md` (Abschnitt
„Live-Koop mit zwei Prozessen“). Endstand-Prüfungen: Editor-Build `Succeeded`
(`Build/p11_build.log`), Automation `WS2.` **205/205 Success**, 0 Fehlschläge
(`Build/p11_auto_full.log`, `WS2.Progress.` 4/4), Python **434 Tests OK
(2 skipped)** (`Build/p11_python.log`), `check_download_size.py`
`DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655 ... headroom_bytes=26689345`
(`Build/p11_size.log`), `git diff --check` sauber (`Build/p11_diffcheck.log`),
`bosses.json`/`weapons.json`/`fusion_recipes.json` unverändert (Exit 0,
`Build/p11_json_diff.log`). Rohlogs: `Build/coop-progress-20261222/`,
`Build/coop-proof-negative-{fail,suppress,mismatch}/`, Stdout
`Build/coop_run_stdout.log`, `Build/coop_{normal,fail,suppress,mismatch}_stdout.log`. Grenze: zwei Prozesse auf
einem PC über Loopback, kein physisches zweites Gerät; echtes Telefon und
andere Textskalierungen als 100 %/135 % bleiben ungeprüft. Alle Punkte 1–6 der
Ausbaurangfolge bleiben umgesetzt; keine offenen Punkte.

## Nachtrag 22. Dezember 2026: Fortschritt sichtbar abschließen (Punkt 6) umgesetzt

Punkt 6 der Ausbaurangfolge ist umgesetzt und mit Build, Automation und
Python-Tests belegt:
[Docs/Rundenfortschritt-20261222.md](Docs/Rundenfortschritt-20261222.md).
Kurz: Geschaffte Wellen, Wellenziel und nächste Boss-Welle laufen in einem
gemeinsamen Modell (`WS2RunProgress`) und werden als Fortschrittsbalken samt
Track-Zeile in der Wellenkarte sowie als Fortschritt + Abschlussbilanz im
Ergebnisbild gezeigt (Profil-Level vorher auf nachher, Meisterschafts-XP, neue
Bestwelle/Tagesrekord, neu freigeschaltete Arenen, Arena-Medaille). Die
sieben rohen Felder (`WavesCleared`, `WaveTarget`, `RunBestWaveBefore`,
`RunSummaryXpGain`, `RunSummaryMedal`, `bRunSummaryNewBest`,
`bRunSummaryProfileApplied`) sind im `AWS2GameState` repliziert und in
`GetLifetimeReplicatedProps` registriert; `StartRun`, `OnWaveCleared`,
`FinishRun` und `BuildHudState` sind angebunden, die Abschlussbilanz kommt
direkt aus dem echten `CommitProfile`. `RestartFinishedRun` und
`RestoreSoloCheckpoint` setzen die neuen Felder zurück bzw. fort und werden
über die echten Pfade automatisiert geprüft: `WS2.Progress.RestartFinishedRun`
(Neustart nach Sieg mit zurückgesetzten Fortschritts-/Bilanzfeldern, Ziel 20,
Welle 1, NetState/HUD konsistent) und `WS2.Progress.SoloResume`
(`WavesCleared = NextWave - 1`, HUD/Director konsistent, inklusive Randfall
`NextWave = 1 → WavesCleared = 0`), jeweils ohne Disk-Schreibzugriff. Der
Abschluss nutzt weiterhin die bestehenden `Win`/`Defeat`-Cues. Balance,
`Content/Data/bosses.json`, `weapons.json` und `fusion_recipes.json` sind
unverändert; keine neuen Binär-Assets. Geprüft (Endstand): Editor-Build
`Succeeded` (`Build/p9_build3.log`), Automation `WS2.` **205/205 Success**
(`Build/p9_auto_full.log`, darunter `WS2.Progress.` 4/4 und
`WS2.UI.Layout.` 2/2), Python **434 Tests OK (2 skipped)**
(`Build/p9_python.log`), `check_download_size.py` grün
(`headroom_bytes=26689345`, `Build/p9_size.log`), `git diff --check` sauber
(`Build/p9_diffcheck.log`). Die Sichtprüfung im laufenden Spiel mit zwölf
Screenshots (Desktop 1280×720, Touch 1600×720, Offscreen/WARP, isolierte
`-UserDir`) ist unter `Docs/evidence/rundenfortschritt-20261222/INDEX.md`
belegt und in `Docs/Rundenfortschritt-20261222.md` beschrieben: Die
überlappenden Ergebniszeilen und der auf Touch abgeschnittene
Todes-Coach-Tipp wurden in `WS2Hud.cpp` behoben (eigene
`SBox.WidthOverride(680.f)`-Kapseln, `WrapTextAt(656.f)` und
`.Margin(FMargin(0.f, 0.f, 0.f, 10.f))` am Tipp), und das fehlende
`→`-Glyph der Bilanz wurde durch `auf` in `WS2RunProgress.cpp` ersetzt. Die
Wellenkarte ist mit gefülltem Balken bei 25 % (Welle 6, 5/20) und 95 %
(Welle 20, 19/20, längste Zeile `WELLEN 19/20 · Letzte Welle:
Arena-Abschluss` bzw. Touch `19/20 · Boss 20`) auf Desktop und Touch belegt;
die Touch-Ergebnispanels sind bei 100 % und 135 % Textskalierung
(`-ws2textpercentproof=135`) ohne Überlappung, Abschneiden oder verdeckte
Buttons sichtbar. Auf einem echten Telefon, mit anderen Textskalierungen als
100 %/135 % und mit einem physischen zweiten Gerät im Live-Koop wurde nicht
 gesichtet; der Loopback-Lauf mit zwei Prozessen ist im Nachtrag oben belegt.
Alle Punkte 1–6 der
Ausbaurangfolge sind damit umgesetzt; keine offenen Punkte.

## Nachtrag 22. Dezember 2026: Arena-Atmosphäre (Punkt 5) umgesetzt

Punkt 5 der Ausbaurangfolge ist umgesetzt und mit Build, Automation und
Python-Tests belegt:
[Docs/Arena-Atmosphaere-20261222.md](Docs/Arena-Atmosphaere-20261222.md).
Kurz: Jede der sieben Arenen hat ein eigenes Mood aus Label, Tagline,
Akzentfarbe, Dunst-/Schatten-Tönung der Wolken, eigenem Welt-Motiv
(`Pollen`, `WindowGlow`, `SteamEmbers`, `LabSparks`, `RiverMist`,
`EveningGold`, `SummitPetals`), Intro-Karte und eigenem Klang
(`arena_mood_*`, sieben Cues). `StartRun` setzt die Mood-Felder und den
4,6-s-Intro-Timer und sendet `MulticastArenaIntro`; der `AWS2GameState`
repliziert Label, Tagline, Akzent, Intro-Zeit und -Dauer (alle fünf Felder in
`GetLifetimeReplicatedProps` registriert). Die Wellenkarte
zeigt dauerhaft das Mood-Label, beim Run-Start erscheint die Intro-Karte
im oberen HUD-Stapel, die Lobby nennt `Label · Tagline`; „Weniger Blitze“
dämpft Flackern und Intro-Deckkraft, Legacy/Dedicated-Server bleiben ohne
Mood-Ebene. Balance, `Content/Data/bosses.json`, `weapons.json` und
`fusion_recipes.json` sind unverändert; keine neuen Binär-Assets. Geprüft:
Editor-Build `Succeeded`, fokussiert `WS2.Visual.ArenaAtmosphere` 2/2,
Automation `WS2.` **201/201 Success**, Python **434 Tests OK (2 skipped)**,
`check_download_size.py` grün (`headroom_bytes=26689345`),
`git diff --check` sauber. Ein neuer Sicht-Screenshot von Intro-Karte,
Wellenkarte, Lobby-Zeile und Welt-Motiven wurde nicht erstellt. Offen
bleibt nur Punkt 6 (Fortschritt sichtbar abschließen).

## Nachtrag 22. Dezember 2026: Koop-Signale (Punkt 4) umgesetzt

Punkt 4 der Ausbaurangfolge ist umgesetzt und mit Build, Automation und
Python-Tests belegt:
[Docs/Koop-Signale-20261222.md](Docs/Koop-Signale-20261222.md).
Kurz: Acht Signale (Down, Revive, Ready, Slap, Ability, ZugabeReady, Zugabe,
Evade) sind in einer gemeinsamen Tabelle (`WS2CoopSignals`) definiert und
werden aus den echten Pfaden `OnPlayerDown`/Revive-Tick, `SkipShop`,
`TryShopSlap`, `TryHeroAbility`, `RegisterFlowKill` und `TryPerfectEvade`
ausgelöst. Jedes Signal zeigt ein HUD-Banner im oberen Stapel, einen
Boden-Cue mit Art-Emblem und Slot-Ring, bei Down einen Randpfeil mit
Restzeit und einen lokalen prozeduralen Klang (`coop_*`, acht Cues); im Shop
wartet eine Partyleiste mit LP/Status und der Warteschirm nennt den Status
aller Spieler. `FWS2CoopPlayer::WorldPos`/`bZugabeReady`, die sechs
Signal-Felder im `AWS2GameState` und `AWS2Crowd::CoopSignalCues` sind
repliziert; „Weniger Blitze“ dämpft Puls und Banner, ohne den Cue zu
entfernen. Klänge filtern je Client (eigene Aktionen außer Ready/Slap
übersprungen, Slap-Ziel überspringt den gemeinsamen Cue). Balance,
`Content/Data/bosses.json`, `weapons.json` und `fusion_recipes.json` sind
unverändert; keine neuen Binär-Assets. Geprüft: Editor-Build `Succeeded`,
Automation `WS2.` **199/199 Success**, Python **434 Tests OK (2 skipped)**,
`check_download_size.py` grün (`headroom_bytes=26689345`),
`git diff --check` sauber. Ein neuer Sicht-Screenshot von Partyleiste,
Banner, Welt-Cue und Randpfeil wurde nicht erstellt. Offen bleiben die
Punkte 5–6 (Arena-Atmosphäre, Fortschritt sichtbar abschließen).

## Nachtrag 22. Dezember 2026: Fusion/Waffenstufen (Punkt 3) umgesetzt

Punkt 3 der Ausbaurangfolge ist umgesetzt und mit Build, Automation und
Python-Tests belegt:
[Docs/Fusion-Waffenstufen-20261222.md](Docs/Fusion-Waffenstufen-20261222.md).
Kurz: Waffenstufen und Fusionen erzeugen ein Akzent-Banner im Shop
(`STUFENAUFSTIEG · …`/`FUSION · …`, Pips, Fade), dauerhafte Abzeichen
`STUFE N · Rezeptname` unter Primär- und Sekundärwaffe (auch auf Touch/Mobil
und bei Sehhilfe/LowVision als kompakte Zeile), einen Welt-Cue mit
Bodenring, Pips/Diamant bzw. Rezept-Emblem und Lichtbalken, eigene
prozedurale Klänge (`weapon_tier_up`, `fusion_complete`) und Haptik
(`WeaponUpgrade` 45 ms, `Fusion` 70 ms). Stufen, Fusion-Cues und Banner werden
im Koop repliziert; „Weniger Blitze“ dämpft Puls, Balken und Banner, ohne den
Cue zu entfernen. Touch- und Gamepad-Wege nutzen weiterhin die bestehenden
Kauf-/Fusionspfade. Balance, `Content/Data/weapons.json` und
`Content/Data/fusion_recipes.json` sind unverändert; keine neuen
Binär-Assets. Geprüft: Editor-Build `Succeeded`, Automation `WS2.`
**195/195 Success**, Python **434 Tests OK (2 skipped)**,
`check_download_size.py` grün, `git diff --check` sauber. Ein neuer
Sicht-Screenshot von Banner, Abzeichen und Welt-Cue wurde nicht erstellt.
Offen bleiben die Punkte 4–6 (Koop-Signale, Arena-Atmosphäre, Fortschritt
sichtbar abschließen).

## Nachtrag 22. Dezember 2026: Boss-Signaturen (Punkt 2) umgesetzt

Punkt 2 der Ausbaurangfolge ist umgesetzt und mit Build, Automation und
Python-Tests belegt:
[Docs/Boss-Signaturen-20261222.md](Docs/Boss-Signaturen-20261222.md).
Kurz: Jeder der acht Bosse hat eine eigene Signatur aus Name, Boden-Emblem,
Akzentfarbe, prozeduralem Klang sowie einem eigenen Bewegungs- und
Körper-Gait-Muster (`WS2BossSignatures`). Die Bewegung bleibt ein
Einheitsvektor mit unverändertem Speed-Betrag; `Content/Data/bosses.json` ist
unangetastet. Auftritt und Phasenwechsel erzeugen replizierte
`BossSignatureCues` und spielen den Boss-Cue; der HUD-Bossname zeigt den
Signaturnamen. „Weniger Blitze“ dämpft Puls und Körperpuls; die Gefahrensprache
aus Punkt 1 bleibt unverändert. Geprüft: Editor-Build `Succeeded`, Automation
`WS2.` **192/192 Success**, Python **434 Tests OK (2 skipped)**,
`check_download_size.py` grün, `git diff --check` sauber. Ein neuer
Sicht-Screenshot des Renderfensters wurde nicht erstellt.

## Nachtrag 22. Dezember 2026: Gefahrensprache (Punkt 1) umgesetzt

Punkt 1 der Ausbaurangfolge ist umgesetzt und mit Build, Automation und
Python-Tests belegt:
[Docs/Gefahrensprache-20261222.md](Docs/Gefahrensprache-20261222.md).
Kurz: 16 Gefahrenarten (7 Gegner-, 5 Boss-Angriffsmuster, 4 Boss-Fähigkeiten)
haben je eigene Form/Muster, eigenen prozeduralen Klang, Aufleuchten am
Angreifer, sichtbare Boden-/Trefferform, hellen Geschosskern und bei
Angriffen außerhalb des Bildes einen beschrifteten Randpfeil. Die Daten werden
im Koop repliziert; „Weniger Blitze“ dämpft die neuen Effekte über
`WS2Danger::GlowScale/CoreScale/PulseScale`, ohne Konturen und Formen zu
entfernen. Status-, Bresche- und Elite-Anzeigen bleiben unverändert. Balance
und `Content/Data/bosses.json` sind unverändert; keine neuen Binär-Assets.
Geprüft: Editor-Build `Succeeded`, Automation `WS2.` **190/190 Success**,
Python **434 Tests OK (2 skipped)**, `check_download_size.py`
`DOWNLOAD_SIZE_OK`, `git diff --check` sauber. Ein neuer Sicht-Screenshot des
Renderfensters wurde nicht erstellt.

#### Ausbaurangfolge (Stand 22. Dezember 2026)

1. **Gefahrensprache für alle Gegnerangriffe — umgesetzt** (siehe Nachtrag
   oben und [Docs/Gefahrensprache-20261222.md](Docs/Gefahrensprache-20261222.md)).
2. **Boss-Signaturen — umgesetzt** (siehe Nachtrag oben und
   [Docs/Boss-Signaturen-20261222.md](Docs/Boss-Signaturen-20261222.md)).
3. **Fusion/Waffenstufen fühlbar — umgesetzt** (siehe Nachtrag oben und
   [Docs/Fusion-Waffenstufen-20261222.md](Docs/Fusion-Waffenstufen-20261222.md)).
4. **Koop-Signale — umgesetzt** (siehe Nachtrag oben und
   [Docs/Koop-Signale-20261222.md](Docs/Koop-Signale-20261222.md)).
5. **Arena-Atmosphäre — umgesetzt** (siehe Nachtrag oben und
   [Docs/Arena-Atmosphaere-20261222.md](Docs/Arena-Atmosphaere-20261222.md)).
6. **Fortschritt sichtbar abschließen — umgesetzt** (siehe Nachtrag oben und
   [Docs/Rundenfortschritt-20261222.md](Docs/Rundenfortschritt-20261222.md)).

## Nachtrag 21. Dezember 2026: Telefonabnahme Branch-Build 1.1.54

Am 21. Dezember 2026 wurde der Branch-Build 1.1.54 mit echtem Touch auf dem
Poco F7 Pro (`f030379a`, 3200×1440) bei 135 % Schrift und Hochkontrast
abgenommen. Devices, Captions und Buildzuordnung stehen in
`Docs/evidence/phone-abnahme-20261221/INDEX.md`: Die Telefonaufnahmen stammen
von den früheren Builds **262.074.487 Bytes** (`package.log`, Haptik/finaler
Durchlauf) und **262.078.543 Bytes** (`package3.log`, LAN/Koop/Warteschirm,
MuzzleProof); das letzte APK **262.074.511 Bytes** (`package4.log`, mit
`fused-held-*`-Shot) wurde **nicht installiert**, weil das Telefon während des
Builds die ADB-Verbindung verlor. Der `mobilefix4`-Bau (262.074.559 Bytes,
SHA-256 `b8f0e529…5057859d`, `Build/mobilefix4_android_package.log`) ist
überholt: Aktueller Branch-APK-Stand mit allen Layout-Fixes ist der
Layout-Fix-Bau vom 22. Dezember
(`C:/WS2-Android-1.1.54-layoutfix-20261222/WiesbadenSurvivors2-Android-arm64.apk`,
262.242.935 Bytes, SHA-256 `59a5e33f…da2d`,
`Build/layoutfix_android_package_20261222.log`), installiert und am Telefon
belegt (siehe Nachtrag oben und
`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`).

- **Haptik:** Android API 31+ sendet mit `VibrationAttributes.USAGE_GAME` (14),
  `FlowReady` und `ZugabeSpent` umgehen den Mindestabstand. Am Telefon belegt:
  `bresche_break` 64× 45 ms, `flow_ready` 3× 60 ms, `zugabe_spent` 1× 50 ms,
  `level_up` 2× 65 ms mit `usage=game`; `dumpsys vibrator_manager` zeigt
  `usage: unknown usage 14` (`Docs/evidence/phone-abnahme-20261221/`).
- **LAN-Lobby (135 %):** Adaptives Touch-Layout mit Labels über den Feldern,
  vollen Relay-/Adressfeldern, `VERBINDEN` + `LAN SUCHEN` in eigener Zeile und
  umbrechender Überschrift. Bildzuordnung: `v2_relay_c.jpg` zeigt das
  Adressfeld `127.0.0.1:7777` mit `VERBINDEN`/`LAN SUCHEN`; `v2_hostbtn2.jpg`
  zeigt die Relay-Felder und Online-Knöpfe.
- **Echter LAN-Koop:** Poco hostete `neroberg` (`192.168.1.157:7777`, Invite
  `3G58-06EH-WR90`), Windows-Shipping-Gast trat bei; `RUN START players=2
  full=1`, Welle 1, Shop, Stufenaufstieg beider Spieler, `Fertig` →
  `SHOP player ready wave=1 revision=3` und Warteschirm
  (`v2_waiting_real.jpg/.png`).
- **Vier Audit-Layoutdefekte im Code behoben:**
  1. Rezeptzeile bei 135 %: `FusionRecipeRowMobile` nutzt eine `SWrapBox` mit
     getrennten Slots für Formel und Beschreibung (14/13 px); alle fünf
     Rezeptseiten sind vollständig, `‹`/`›` und `ZIEL` erreichbar.
  2. Chat über `Fertig`: Footer und Levelup-Kartenreihe reservieren bei
     sichtbarem Touch-Chat-Knopf 180 logische Pixel (`LanChatShopReserve`);
     `WS2LanChat` setzt das Flag über `SWS2Hud::SetLanChatCornerVisible`;
     Chat-Vorschau ist im Shop aus.
  3. Kopfgeld/Elite: Schadenszahlen werden in `SWS2Hud::OnPaint` vor
     `SCompoundWidget::OnPaint` (unter den HUD-Kindern) gezeichnet; der
     Elite-Slot-Abstand steigt von 6 auf 10. Live-Lauf mit Elite:
     `Docs/evidence/android-bounty-proof-20261221/` (18 Proben:
     Kopfgeld `672.13,122.31,255.74,123.32`, Elite
     `672.13,252.28,255.74,48.31/48.23`, 6,65 px Abstand, Sichtbeleg
     `bounty_wave1.png`).
  4. Lobby-Glyphen: `SymbolLabel` liefert `RATHAUS`, `BRUNNEN`, `RAD`, `?`
     statt `▲ ● ◆`; Beschreibung „Paare: Rathaus, Brunnen und Rad.“, Karten
     skalieren per `SScaleBox`.
- **Prüfungen (dieser Stand):** Editor-Build `Result: Succeeded`
  (`Build/layout-fix_editor9.log`); WARP 100 % `DONE result=PASS fails=0
  states=5` (`Docs/evidence/android-mobile-states-20261220/`); WARP mit Text
  135 % / HUD 80 % `config textPercent=135 interfaceScalePercent=80`,
  `DONE result=PASS fails=0 states=5`, alle fünf Rezeptseiten `clipped=0`
  (`Docs/evidence/android-mobile-states-20261221-135/`); Live-Lauf 135 %/HUD
  80 % mit echtem Chat-Widget `DONE result=PASS fails=0 states=5`, Chat-Knopf
  `1495.7,662.0,92.3,46.0`, `Fertig` endet mindestens 98.7 px links davon
  (`Docs/evidence/android-mobile-states-20261221-chat/`, Chat auch im
  `levelup`-Zustand sichtbar, Karten enden 104.5 px links davon); Live-Lauf
  Welle 1 mit Elite (`BOUNTY SPAWN wave=1 enemy=juggernaut`) und gemessenem
  Abstand Kopfgeld/Elite 6,65 px (`Docs/evidence/android-bounty-proof-20261221/`,
  Schadenszahlen-Layering nicht separat mit aktivem Schadenszahlen-Screenshot
  belegt);
  UE-Automation `WS2.UI.Layout.Viewports`, `WS2.UI.Layout.MobileStates`,
  `WS2.UI.LobbyMiniGame.MemoryRules` **3/3 Success** Exit 0
  (`Build/layout-fix_automation4.log`) mit `Fusion135`-Positivfall,
  Rezept-Clipping-Negativfällen, `CoopShop`-Positivfall,
  Chat-Überdeckungs-Negativfall (`shop_button_overlapped_by_chat`),
  135-%-Proof-Log-Assertions, Live-Chat-Assertions und
  Kopfgeld/Elite-Geometrie-Assertion; Android-BuildCookRun `PASS`,
  `Android package verified` (`Build/mobilefix4_android_package.log`);
  Python-Gates (421 Tests, 2 übersprungen) und `git diff --check` sauber.
- **Status, Belege und offene Punkte:** an einer Stelle in
  `Docs/evidence/phone-abnahme-20261221/INDEX.md` (Telefonabnahme und `Offene
  Punkte (Stand 23. Dezember 2026)`); Layout-Fix-APK, Geräte-Nachweis, Reset
  und finaler Kaltstart in
  `Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md`;
  MuzzleProof `fused-held` in
  `Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`. Version
  1.1.54, `Content/Data/bosses.json`, `Dist`-APK und Release bleiben
  unverändert; nichts veröffentlicht oder gepusht.

## Release 1.1.55 (23. Dezember 2026)

1.1.55 ist das Ausbau-Release für Spielgefühl und Mobiltauglichkeit. Die
sechs Punkte der Ausbaurangfolge sind umgesetzt – Gefahrensprache, Boss-
Signaturen, Fusion und Waffenstufen, Koop-Signale, Arena-Atmosphäre und
Rundenfortschritt –, dazu kommt das Flow-Spielgefühl für Gameplay, Grafik und
Spielspaß. Die vier Layout-Fehler am Telefon sind behoben; die Android-APK ist
mit 31 Texturen auf 1024 Pixel und Musik in BINKA 40 von 323.310.655 auf
262.243.935 Bytes geschrumpft. Die Balance bleibt gegenüber 1.1.54
unverändert (`bosses.json`, `weapons.json`, `arenas.json`,
`fusion_recipes.json` unangetastet). Version `1.1.55`, Android-Versionscode
`72` (`StoreVersion=72`), Eintrag `1.1.55` in `WS2WhatsNew.cpp`;
`check_android_arm64_device.py` erwartet standardmäßig 1.1.55 (72).

Details stehen in `Docs/Release-1.1.55.md`, `Docs/Release/v1.1.55/NOTIZEN.md`
und den Feature-Dokus `Docs/Gefahrensprache-20261222.md`,
`Docs/Boss-Signaturen-20261222.md`, `Docs/Fusion-Waffenstufen-20261222.md`,
`Docs/Koop-Signale-20261222.md`, `Docs/Arena-Atmosphaere-20261222.md`,
`Docs/Rundenfortschritt-20261222.md`, `Docs/Flow-Spielgefuehl-20261222.md`.

Lokaler Gesamtlauf mit `Tools/release_all.py --version 1.1.55 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.55 --sim-work
D:/WS2-Update-Sim-1.1.55 --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim`:
Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und BuildCookRun `PASS`
(`RELEASE_BUILD_OK  steps=3 attempts=3 waited=0s`), Android-BuildCookRun `PASS`,
Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.55 apk_bytes=262243935
budget_bytes=285000000 headroom_bytes=22756065`, Delta 1.1.54 → 1.1.55
`PASS` (10 geändert, 0 entfernt, 416.736.813 Bytes, 397,4 MiB),
Update-Simulation 1.1.54 → 1.1.55 `PASS` (Download 524.839.176 Bytes,
30 Einträge, Neustart ohne neue Anfrage),
Log `Build/release_all_1.1.55_local.log`. Automation `Automation RunTests WS2`:
**208/208 Success**, 0 Fehlschläge, Exit 0
(`Build/automation_full_1.1.55.log`), inklusive `WS2.Visual.DangerLanguage.*`,
`WS2.Audio.DangerLanguage.Cues`, `WS2.Visual.BossSignatures.*`,
`WS2.Feel.UpgradeFeel.*`, `WS2.Feel.CoopSignals.*`,
`WS2.Visual.ArenaAtmosphere.*`, `WS2.Progress.*`,
`WS2.Combat.Flow.FeelRulesAndCallout` und `WS2.Combat.Flow.FeelWorldAura`.
434 Python-Testläufe aus 23 Modulen OK (2 übersprungen), `Build/python_release_1.1.55.log`; `package_windows_release.py --verify` `PASS staged manifest
files=33`; `check_cpp_balance.py` `balanced`, `check_wave_balance.py` und
`check_progression.py` Exit 0; `check_release_workflow.py`
`RELEASE_WORKFLOW_PREFLIGHT_OK`; `check_android_release.py --version 1.1.55`
`ANDROID_ARTIFACT_OK 1.1.55 arm64-v8a 262243935 A13639134C545AC10A5F8FC05B3B45517EC2773A91F10C0DFCC13E14F4C8A62F`
(`Build/android_release_check_1.1.55.log`).

Die Veröffentlichung lief über den Draft-first-Pfad von
`Tools/release_all.py --version 1.1.55 --ue-root D:/Epic-Unreal/UE_5.9
--android-out C:/WS2-Android-1.1.55 --skip-build --skip-package --skip-sim`:
Draft anlegen, alle Assets hochladen, Größe, SHA-256, Prüfsummen, QR-Alias,
APK-v2-Signatur und `releases/latest` prüfen, erst dann `--latest` setzen.
Log `Build/release_all_1.1.55_publish.log` endet mit
`RELEASE_ALL_OK  v1.1.55 verified and public (9 assets)`; die unabhängige
Nachprüfung `python Tools/release_all.py --version 1.1.55 --verify-only
--android-out C:/WS2-Android-1.1.55` meldete `RELEASE_ALL_OK  verified
published release v1.1.55` (`Build/release_all_1.1.55_verify.log`). 1.1.55 ist
seit dem 23. Dezember 2026, 01:17:07 MEZ
(`published_at=2026-12-23T00:17:07Z`), öffentliches `latest` mit neun Assets
unter https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.55;
Tag `v1.1.55` zeigt auf Commit `3a2db3a192ab810b437e6ccb25616d96bb233f9f`.
Der wartende Tag-Lauf `51203150193` wurde abgebrochen, `Python-Tests` auf
`3a2db3a` ist grün (Lauf `51203145889`). Offen bleiben das In-App-Update
auf dem Telefon und die Sichtprüfung der 1.1.55-APK auf echter Hardware
(Geräteabnahme der Layout-Fixes lief mit dem Branch-APK-Stand 1.1.54/71), BINKA
40 (Q40), der Empfänger-Flash der Schelle als Screenshot und die menschliche
Testrunde.

## Release 1.1.54 (20. Dezember 2026)

1.1.54 ist ein Fehlerbehebungs- und Nachweis-Release. Der Update-Download prüft
vor dem Start den freien Speicherplatz (noch fehlende Paketbytes plus 16 MiB
Reserve, `PartReserveBytes=16777216`; vorhandene `.part`-Dateien werden
angerechnet) und zeigt bei zu wenig Platz die benötigte und verfügbare Größe;
Benötigter und freier Platz sind im Log `WS2 UPDATE download blocked
reason=storage` enthalten. Alte `.part`-Dateien anderer Pakete werden entfernt, das eigene
`.part` bleibt für die Fortsetzung erhalten. Die mobile Vorschaukarte ist 540
statt 520 Design-Pixel breit, sodass die längste Ereignis-Detailzeile und beide
Auftrags-Knöpfe hineinpassen. Der Boss-Balance-Nachweis läuft reproduzierbar
mit `Tools/run_boss_balance_proofs.py`; der Blink-Trace loggt zusätzlich
`landingDistance` und `minLanding`. Der Vorschau-Override
(`-ws2proofpreview=...`) und der Handle `GetPreviewCard` sind auf den
Nicht-Shipping-Build begrenzt; die Release-UI-Prüfungen sind Shipping-safe und
laufen nur im Proof-Modus. Die Balance bleibt gegenüber 1.1.53 unverändert.
Version `1.1.54`, Android-Versionscode `71` (`StoreVersion=71`), Eintrag
`1.1.54` in `WS2WhatsNew.cpp`; `check_android_arm64_device.py` erwartet
standardmäßig 1.1.54 (71).

Lokaler Gesamtlauf mit `Tools/release_all.py --version 1.1.54 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.54 --sim-work
D:/WS2-Update-Sim-1.1.54 --zen-cache C:/WS2-Android-Zen-1.1.51 --stop-after-sim`:
Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und BuildCookRun `PASS`
(`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`), Android-BuildCookRun `PASS`,
Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=323310655
budget_bytes=350000000 headroom_bytes=26689345`, Delta 1.1.53 → 1.1.54 `PASS`
(6 geändert, 0 entfernt, 100.551.287 Bytes, 95,9 MiB), Update-Simulation
1.1.53 → 1.1.54 `PASS` (Download 582.592.703 Bytes, 30 Einträge, Neustart ohne
neue Anfrage), Log `Build/release_all_1.1.54_local.log`. Automation
`Automation RunTests WS2`: **178/178 Success**, 0 Fehlschläge, Exit 0
(`Build/automation_full_1.1.54.log`), inklusive `WS2.Update.StorageSpace` und
`WS2.Update` 11/11; `check_cpp_balance.py` `balanced`, `check_wave_balance.py`
und `check_progression.py` Exit 0; 374 Python-Testläufe aus 18 Modulen OK
(1 übersprungen; `test_release_flow` läuft doppelt geladen,
`Build/python_workflow_1.1.54.log`), `test_release_147_ux`
und `test_check_android_arm64_device` 26 Tests OK, `test_android_update_install`
18 Tests OK, `test_run_boss_balance_proofs` 5 Tests OK;
`package_windows_release.py --verify` `PASS staged manifest files=33`;
`check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
`check_android_release.py --version 1.1.54` `ANDROID_ARTIFACT_OK 1.1.54
arm64-v8a 323310655
C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247`
(`Build/android_release_check_1.1.54.log`).

Wichtigste Paketwerte: Windows-ZIP 479.472.217 Bytes, SHA-256
`1110AC6A146DEE0928E9842E011AC06486D1346954B0BF5A5218129B38E4B209`;
Android-APK 323.310.655 Bytes, SHA-256
`C6E1668A14F89CF5F90DA396FB3ABD963D0FA93332BB7C3607B8C4FCE6E10247`
(`WiesbadenSurvivors2-1.1.54-Android-arm64.apk`, Paket
`de.wiesbadensurvivors.ws2`, Versionscode 71, minSdk 26, targetSdk 36, ABI
arm64-v8a, Signatur v2 mit gepinntem Zertifikat `34ee8756…a1c9`); QR-Alias
bytegleich; Delta `WiesbadenSurvivors2-1.1.53-to-1.1.54-Windows-x64-delta.zip`
100.551.287 Bytes, SHA-256
`07A360F1AC198FF41B6C1BC353FECACF4C83E1926475469ACA94B6E37A1FB40C`.
`SHA256SUMS.txt` 220 Bytes, SHA-256
`0694B6A413B2A233A235997B4C849F1849751AD00442D4DBEDC7082368BE900A`. Alle
Werte stehen in [Docs/Release-1.1.54.md](Docs/Release-1.1.54.md), die
Änderungen in [Docs/Release/v1.1.54/NOTIZEN.md](Docs/Release/v1.1.54/NOTIZEN.md).

Veröffentlichung: 1.1.54 ist **veröffentlicht**. Tag `v1.1.54` zeigt auf
Commit `9bd26ad01331b38fc2cd54a9d34aed79ddc204b5`; das Release ist seit dem
20. Dezember 2026, 14:58:45 MEZ (`published_at=2026-12-20T13:58:45Z`), als
öffentliches `latest` mit neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.54
verfügbar. Weil Runner `WS2-HP-UE59` offline ist, wurde es lokal über
denselben Draft-first-Pfad von `Tools/release_all.py` veröffentlicht; Log
`Build/release_all_1.1.54_publish.log` endet mit
`RELEASE_ALL_OK  v1.1.54 verified and public (9 assets)` (Exit 0). Die
unabhängige Nachprüfung `python Tools/release_all.py --version 1.1.54
--verify-only --android-out C:/WS2-Android-1.1.54` meldete
`RELEASE_ALL_OK  verified published release v1.1.54`
(`Build/release_all_1.1.54_verify.log`, Exit 0). Der wartende Tag-Lauf
`50632739265` wurde abgebrochen; `Python-Tests` auf `9bd26ad` ist grün (Lauf
`50632737401`).

Nachtrag 20. Dezember 2026 (Branch, nicht im Tag `v1.1.54`): Der
Balance-Prüflauf ist auf eine feste Matrix aus 20 Kampagnen über 7 Helden,
alle 7 Arenen, 8 Seeds und alle 4 Bedrohungsstufen erweitert
(`Tools/run_boss_balance_proofs.py`); `--baseline-only` bleibt erhalten.
Jede höhere Stufe hat eine Probe außerhalb Kurparks und mit einem Helden
außerhalb des Baseline-Duos. Matrix, Ergebnisse und Tests stehen in
[Docs/Balance-Matrix-20261220.md](Docs/Balance-Matrix-20261220.md). Der
vollständige Lauf endete mit **20/20 PASS** (8 Siege, 12 Proben-Niederlagen),
19 Runner-Tests OK. Die Spiel- und Balancewerte bleiben unverändert.

Nachtrag 20. Dezember 2026 (Branch, nicht im Tag `v1.1.54`): **Rang 5 ist
abgeschlossen.** Die Android-APK sinkt von 323,3 MB auf **262,0 MB**
(323.310.655 → 262.033.727 Bytes, -61.276.928 Bytes / -19,0 %, Ziel etwa
265 MB). Der lokale, nicht veröffentlichte Bau liegt unter
`C:/WS2-Android-1.1.54-rank5-final/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `e0650ca79bfa…faa3c5bf`, Version 1.1.54, Versionscode 71, Signatur v2
mit Zertifikat `34ee8756…a1c9`). Gesenkt wurden 7 Meshy-Normal-Maps und 9
Base-Maps auf 1024 (−38,7 MB), 15 Fused-Waffen-Texturen auf 1024 (−16,0 MB)
sowie die Musik auf BINKA-Qualität 40 (−6,6 MB); Engine-Ballast blieb bewusst
unangetastet. `Tools/android_download_plan.py` hält den Plan fest,
`Tools/optimize_android_download.py` setzt ihn in Unreal um (Beleg:
`Build/rank5-android-size/asset_optimization.json`, 31 Texturen, 3 Titel,
0 Fehler). Der neue Build hat `BuildCookRun PASS` und
`Android package verified`; die Größengrenze liegt jetzt bei **285.000.000
Bytes** (Warnung 275.000.000, `Tools/check_download_size.py`), der Bau hat
23,0 MB Luft. Veröffentlichte Versionen bis einschließlich 1.1.54 behalten
über `LEGACY_BUDGET`/`LEGACY_LAST_VERSION` das historische Budget
350.000.000 / 335.000.000; neue Versionen ab 1.1.55 und lokale
`--android-dir`-Bauten nutzen 285.000.000 / 275.000.000. Geprüft mit echten
Aufrufen für 1.1.48, 1.1.52, 1.1.53, 1.1.54 (jeweils alt) und 1.1.55 (neu).

Tests und Belege: `Tools.test_android_download_plan` **4 Tests** (darunter der
Verhaltenstest `test_second_optimizer_run_changes_nothing`: erster Lauf ändert
und speichert 34 Assets, zweiter Lauf `changed=0`, `saved=0`, alle Datei-mtimes
exakt gleich); `Tools.test_download_size` **10 Tests** (inklusive Budgetfälle
1.1.48/1.1.52/1.1.53/1.1.54 alt und 1.1.55 neu); `Tools.test_release_flow`
(96) und `Tools.test_asset_pipeline` (26) — **122 Tests**, alle Exit 0. Der Unreal-Report
`Build/rank5-android-size/asset_optimization_rerun.json` zeigt `changed=0,
failed=0, saved=0`; `content_mtime_diff.txt` ist leer und
`fingerprint_check.log` meldet `FINGERPRINT_OK`. Größenprüfung:
`DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=262033727 budget_bytes=285000000
headroom_bytes=22966273` (Exit 0). `git diff --check` ist sauber,
`Content/Data/bosses.json` und die veröffentlichte `Dist`-APK 1.1.54
(323.310.655 Bytes, SHA-256 `C6E1668A…E10247`) sind unverändert; nichts ist
committet oder veröffentlicht. Details, Messwerte und Reproduktion:
[Docs/Android-Download-Groesse.md](Docs/Android-Download-Groesse.md).

Bekannte, Rang 5 nicht blockierende Grenze: `Tools/check_android_release.py
--version 1.1.54` und `Tools/check_release_workflow.py` scheitern derzeit am
Build-Fingerprint des unveränderten veröffentlichten 1.1.54-Pakets in `Dist`
(`android-build-fingerprint.json ... does not match the current source/cook
state: code_sha256, content_sha256, content_mtime_ns, binary_sha256,
binary_mtime_ns`). Ursache: Der Branch ändert die Content-Assets aus Rang 5
und hat bereits Quell-/Binärabweichungen, ohne Version, Tag oder `Dist` zu
überschreiben. Das Größengate für 1.1.54 bleibt `DOWNLOAD_SIZE OK 1.1.54
apk_bytes=323310655 budget_bytes=350000000`; alle übrigen Workflow-Prüfungen
bestehen. Der Rang-5-Bau wird separat per `--android-dir` mit
`DOWNLOAD_SIZE_OK 1.1.54 apk_bytes=262033727 budget_bytes=285000000
headroom_bytes=22966273` und `FINGERPRINT_OK` geprüft. Die vollständige
Release-Prüfung wird mit der nächsten Version 1.1.55 neu erstellt; Rang 5 ist
dadurch nicht blockiert. Logs: `Build/rank5-android-size/fingerprint_check.log`,
`published_release_check.log`, `workflow_check.log`, `download_size_final.json`.

Nachtrag 20. Dezember 2026 (Branch, nicht im Tag `v1.1.54`): **Rang 9 und
Rang 10 sind offline umgesetzt und getestet.**

- **Rang 9 — Abnahmeskript erweitert.** `Tools/check_android_arm64_device.py`
  deckt zusätzlich ab: `--update-from-apk OLD_APK` installiert die Altversion
  per `adb install -r -d`, sichert deren `firstInstallTime` und `dataDir`,
  installiert die neue `--apk` darüber per `adb install -r` und verlangt
  Erfolg, erwartete Version sowie unveränderte `firstInstallTime` und gleichen
  `dataDir` als Beleg für erhaltene Daten (sonst
  `ANDROID_ARM64_ACCEPTANCE_UPDATE_FAILED`). Die eigentlichen Spielstände
  prüft zusätzlich die externe Telefonabnahme. `--duration-seconds` mit
  `--metrics-interval` führt den Dauerlauf mit Vordergrund-/PID-Überwachung
  aus und sammelt Speicher (`dumpsys meminfo`), Akkutemperatur
  (`dumpsys battery`), Thermalstatus/-werte (`dumpsys thermalservice`) sowie
  FPS aus `WS2 PERF ... avg=...fps` (Logcat) oder Gfxinfo-Frame-Delta;
  fehlende Messwerte enden mit `ANDROID_ARM64_ACCEPTANCE_METRICS_FAILED`,
  Verlust von Vordergrund/PID mit `..._SOAK_FAILED`, Crash/ANR mit
  `..._CRASH_DETECTED`. Am Telefon müssen `WS2 PERF` oder Gfxinfo FPS
  liefern; sonst meldet das Skript fehlende Messwerte. `--screenshot-dir`,
  `--screenshot-count` und `--screenshot-interval` nehmen PNG-Screenshots per
  `adb exec-out screencap -p` auf; ungültige oder fehlende Bilder enden mit
  `..._SCREENSHOT_FAILED`. Alle bisherigen Argumente und Defaults bleiben
  unverändert; die adb-Aufrufe laufen über die injizierbaren/mockbaren
  Modulfunktionen `run`, `run_bytes` und `shell`. `Tools/test_check_android_arm64_device`
  hat **32 Tests** (Update-Erfolg/-Fehler, Datenverlust/fehlende
  `firstInstallTime` bzw. `dataDir`, Dauerlauf-Messwerte/fehlende Werte/
  Vordergrundverlust/Crash, Screenshot-Erfolg/-Fehler, Parser) und läuft mit
  Exit 0. Externe Abnahme: nur der echte Lauf am physischen Telefon mit Alt-
  und Neu-APK.
- **Rang 10 — Release-Text-Abgleich.** `Tools/release_all.py` vergleicht in
  `verify_published()` den GitHub-Release-Text (`body`) mit
  `Docs/Release/v<version>/NOTIZEN.md` (Zeilenenden und abschließende
  Leerzeichen normalisiert). Fehlender oder abweichender Text führt mit
  klarer Meldung `release text does not match ...NOTIZEN.md` zu `ReleaseError`
  und über die CLI zu `RELEASE_ALL_FAILED` mit Exit 1; identischer Text
  besteht. Fehlt die lokale Notiz bei vorhandenem Release-Text, endet die
  Prüfung ebenso klar mit `local release notes are missing ...NOTIZEN.md`;
  nur synthetische Fixtures ohne Body und ohne Notiz bleiben ausgenommen.
  Das gilt für Draft-Prüfung, Veröffentlichung und `--verify-only`.
  `Tools/test_release_flow` hat **96 Tests** (Abgleich OK, Abweichung,
  fehlender Body, fehlende Notiz, CLI-Exit 1, alle bestehenden Release-Tests
  grün) und läuft mit Exit 0. Live: `python Tools/release_all.py --version
  1.1.54 --verify-only --android-out C:/WS2-Android-1.1.54` meldet
  `RELEASE_ALL_OK  verified published release v1.1.54` (Exit 0, Log
  `Build/rank9-10/release_all_verify_only_1.1.54.log`); der GitHub-Release-Text
  von v1.1.54 ist identisch mit `Docs/Release/v1.1.54/NOTIZEN.md`. Externe
  Abnahme: derselbe Abgleich am veröffentlichten GitHub-Release/API bei
  künftigen Veröffentlichungen; 1.1.54 ist damit bereits per API geprüft.

Belege: `Build/rank9-10/device_tests.log`,
`Build/rank9-10/release_tests.log`,
`Build/rank9-10/release_all_verify_only_1.1.54.log`,
`Build/rank9-10/all_tests.log`.

#### Rangfolge nach Nutzen (Stand 20. Dezember 2026)

1. **Testrunde mit echten Spielern auf 1.1.54 — extern offen.** 3–5 Personen;
   Welle 1–5/10/20, Solo/Koop, Bresche-Ring, Fernkampf, Boss-Warnungen, Laden,
   Fusion, Ton, Touch und Schwierigkeit. Computer-Proofs ersetzen das nicht.
2. **Android-Geräteabnahme 1.1.54 — extern offen.** Telefon getrennt; zuerst
   In-App-Update 1.1.53→1.1.54 (Hinweis, WLAN, Download, Speicherprüfung,
   Fortsetzen, Prüfsumme, Systemdialog, Versionscode 71), danach Kaltstart,
   30 min mit FPS/Wärme, Touch/Ton/Vibration/Screenshots und LAN mit zweitem
   Gerät. Dazu gehören die hörbare Prüfung der Rang-5-Musik (Q40) und die
   Sichtprüfung der 1024er-Texturen am Telefon.
3. **Keystore-Sicherung — abgeschlossen.** Verschlüsselte Sicherung außerhalb
   des Repos, Wiederherstellung bytegleich geprüft;
   [Docs/Release/Android-Keystore-Backup.md](Docs/Release/Android-Keystore-Backup.md).
4. **Balance-Matrix — abgeschlossen.** 20/20 PASS (8 Siege, 12 Proben),
   19 Runner-Tests; `Build/balance-matrix-20261220/runner_final/EVIDENCE.txt`,
   [Docs/Balance-Matrix-20261220.md](Docs/Balance-Matrix-20261220.md).
5. **APK von 323 MB auf etwa 265 MB — abgeschlossen** (dieser Nachtrag):
   262.033.727 Bytes, Budget 285/275 MB.
6. **Bresche an Aufträge/Bosse/perfektes Ausweichen koppeln — offen, bewusst
   nach Rang 1.** Die Planung verlangt zuerst die menschliche Testrunde sowie
   Lesbarkeit/Leistung im Getümmel; keine Gameplay-/Balanceänderung vorher.
7. **Build-Rechner — extern offen.** Runner `WS2-HP-UE59` ist offline; der
   lokale Buildweg ist belegt, ein fester Ersatz braucht Rechner/Infrastruktur.
8. **Echte Vorversions-Spielstände als Kompatibilitätstest — extern offen.**
   Lokal liegen `Saved/SaveGames/WS2Profile.sav`, `WS2SoloRun.sav` und
   `WS2SoloRunBackup.sav` vom 15. Dezember 2026; ihre Herkunft ist nicht als
   echte 1.1.53/1.1.54-Spielstände belegt. Als feste Fixtures fehlen echte
   Profil-, Solo-Checkpoint- und Backup-Dateien aus 1.1.53/1.1.54; synthetische
   Tests ersetzen sie nicht.
9. **Abnahmeskript erweitern — offline umgesetzt und getestet; externe Abnahme
   offen (Telefon).** Update-Ablauf, Dauerlauf mit FPS/Wärme/Speicher,
   Screenshots und Logcat sind in `Tools/check_android_arm64_device.py`
   ausführbar und mit 32 gemockten Tests abgesichert (siehe Nachtrag). Es
   bleibt nur der echte Lauf am physischen Telefon mit Alt- und Neu-APK.
10. **GitHub-Release-Text automatisch mit `NOTIZEN.md` abgleichen — offline
    umgesetzt und getestet; externe Abnahme offen (veröffentlichter
    GitHub-Release/API).** `verify_published()` prüft den Release-Text jetzt
    gegen die Release-Notiz; 1.1.54 wurde per API live abgeglichen, künftige
    Veröffentlichungen prüft der Lauf am veröffentlichten GitHub-Release.

Rang 5 ist abgeschlossen. Rang 9 und Rang 10 sind offline umgesetzt und
getestet; es bleibt nur die externe Abnahme am Telefon (Rang 9) bzw. am
veröffentlichten GitHub-Release (Rang 10). Kein weiterer offline umsetzbarer
Rang ist offen. Extern offen bleiben die menschliche Testrunde (Rang 1, davon
abhängig Rang 6), die Android-Geräteabnahme (Rang 2, zusammen mit der
Telefonabnahme für Rang 9), die Runner-Infrastruktur (Rang 7) und echte
Vorversions-Spielstände (Rang 8). Der
Android-Signaturschlüssel liegt zusätzlich verschlüsselt
unter `C:\Users\HP\WS2-Android-Keystore-Backup\` (außerhalb des Repos); die
Wiederherstellung wurde bytegleich geprüft. Die Passphrase liegt nur beim
Nutzer. Anleitung:
[Docs/Release/Android-Keystore-Backup.md](Docs/Release/Android-Keystore-Backup.md).

Nachtrag 20. Dezember 2026 (Branch, nicht im Tag `v1.1.54`):
**Android-Bedienung in Welle 1 und Shop.** Die Onboarding-Karte `ERSTE SCHRITTE`
(inklusive `Tipp ausblenden`) wird im mobilen HUD ausgeblendet
(`Visibility Collapsed`); Desktop bleibt option-gesteuert. Die oberen HUD-Karten
sind responsiv (linke Karte max. 500/29 %, Vorschau max. 540/35 %, Wellenkarte
330) und überlappen nicht; der Shop-Schelle-Knopf (`Y`) erscheint nur, wenn
`Slap` verfügbar ist (die `Y`-Taste im Touch-Feld bleibt sichtbar, aber nur
dann aktiv). Der mobile Shop nutzt eine responsive logische Breite
(1240–1640 px, Bezugshöhe 700, 96 % der Höhe) mit fester äußerer
Höhenreservierung und `ScaleBox`/`Both`; die logische Viewportgröße kommt aus
der Slate-Ebene unter dem Game-Viewport-DPI-Scaler
(`IGameLayerManager::GetViewportWidgetHostGeometry()`, Neuberechnung bei
Skalenwechsel). Mobil sind Kopfzeile, Vorschau, Vertrags-Knöpfe, Angebotskarten
mit vollständigem Effekttext (15–17 px je nach Länge), Inventar und Fußzeile
kompakt; die langen Hinweiszeilen unter den Karten sind mobil ausgeblendet.
Desktop bleibt unverändert (94-%-Höhenkappe, `DownOnly`, Hinweiszeilen und
bisherige Kartendarstellung). Belege (WARP, Build 10): Welle 1 `PASS` ohne
Onboarding-Karte
(`Build/ui-fix-20261220/onboarding_mobile_final/shots/onboarding_after.png`),
Mobil-Shop 1600×720 `shop=11.76,27.99,1576.48,685.35` = 98,5 % Breite /
95,2 % Höhe mit vollständigem Effekttext
(`Build/ui-fix-20261220/shop_mobile_final3/shots/shop_mobile.png`, vorher
859×465 px), Desktop-Shop 1280×720 `shop=259.88,30.79,760.24,666.57`
vollständig sichtbar mit Hinweiszeilen
(`Build/ui-fix-20261220/shop_desktop_final2/shots/shop_desktop.png`).
Editor-Build `Result: Succeeded`, Automation **8/8 Success**
(`WS2.UI.Layout.Viewports`, `WS2.UI.Onboarding.Hints`, `WS2.Input.Touch.*`),
174 Python-Tests OK, `check_touch_controls.py` OK. Rang-5-Schutz unverändert:
`bosses.json` und `Dist`-APK 1.1.54 (323.310.655 Bytes, SHA-256
`C6E1668A…E10247`) unverändert, `DOWNLOAD_SIZE_OK` mit 350.000.000 (Dist) und
285.000.000 (Rang-5-Bau `C:/WS2-Android-1.1.54-rank5-final`). Nichts
committet oder veröffentlicht; die echte Telefonabnahme (Rang 9) bleibt
offen. Details: [Docs/Android-UI-20261220.md](Docs/Android-UI-20261220.md).

Nachtrag 21. Dezember 2026 (Branch, nicht im Tag `v1.1.54`):
**Mobile Nicht-Standard-Zustände bei 1600×720 gerendert und über echte
UI-Pfade belegt.** Der Proof-Treiber `-ws2mobileuistatedir` (mit `-ws2fusion
-ws2mobileuistatehold`) erreicht die Fusion durch Tap auf `Waffen
fusionieren`, Slot 0 (Basis) und Slot 1 (Zutat), wechselt per echtem
Touch-Wisch von Rezeptseite 1 auf 2, tippt dort auf `ZIEL` (`Thermoschock-
Darts` → `ZIEL LÖSEN`), blättert per `›` über die Seiten 3–5 und per `‹`
zurück auf Seite 2. Die Rezeptliste ist jetzt ein einzeiliger Pager mit einem
vollständigen Rezept samt Effekttext pro Seite (Pfeilknöpfe, Zähler `n/5`);
die alte horizontale Scroll-Leiste und `Rezepte wischen ›` sind entfernt.
Warten auf Mitspieler prüft zwei obere HUD-Karten (`left`, `wave`) auf
Überlappung und Viewport-Grenzen; in den Shop-Zuständen sind die oberen
Karten bewusst ausgeblendet und als `candidates=4 visible=0 hiddenByDesign=1
reason=shop_open` ausgewiesen (alle vier Karten gemessen; der Validator lehnt
`hiddenByDesign` mit sichtbaren Karten ab). Die Snapshot-Prüfung umfasst zusätzlich Karten-Titel, Preiszeilen,
alle sichtbaren HUD-Texte (18/18, 37/37, 46/46, 37/37, 16/16) und die
Rezeptzeilen (alle fünf Seiten `clipped=0`, je eigener Screenshot unter
`fusion_recipes/recipe_1..5.png`) mit engen Schwellen: Breite 0,980–0,990;
Höhe Warten 0,320–0,326, Level-up 0,491–0,497, Händler 0,957–0,963, Fusion
0,953–0,959. Log: `MOBILE UI STATE PROOF DONE result=PASS fails=0 states=5`;
Button-Zahlen 3/3, 18/18, 22/22, 16/16, 3/3; Effekte 0/0, 4/4, 4/4, 4/4, 3/3
vollständig lesbar; Shop 1575,3×688,6 (98,5 % / 95,6 %) in der Fusion,
1581,4×232,6 (Warten), 1581,2×691,2 (Händler/Vertrag), 1581,4×355,5
(Level-up); `onboarding=0` in allen Zuständen. Bilder/Log:
`Docs/evidence/android-mobile-states-20261220/`. Onboarding neu mit Build 24
geprüft: `ONBOARDING PROOF RESULT result=PASS fails=0 mobile=1 hint=0`
(`onboarding_final24/`, Evidenz unter `.../onboarding/`). Editor-Build
`Result: Succeeded` (`build24.log`); Automation **9/9 Success**
(`WS2.UI.Layout.MobileStates` mit neuen Positivfällen, engen Schwellen und
Negativfällen u. a. für abgeschnittenen Rezepttext sowie gerendertem
Proof-Log; `automation24.log`); Python **176 Tests OK** (`python_tests25.log`,
inkl. Negativfall für abgeschnittenen Rezepttext); `check_touch_controls.py`
OK. Rang-5-Schutz weiter unverändert (`bosses.json`, `Dist`-APK 1.1.54,
323.310.655 Bytes, SHA-256 `c6e1668a…e10247`, `DOWNLOAD_SIZE_OK` für
350/285 MB). Nichts committet oder gepusht; die echte Telefonabnahme (Rang 9)
bleibt offen. Details:
[Docs/Android-UI-20261220.md](Docs/Android-UI-20261220.md).

Nachtrag 21. Dezember 2026 (Abend, Branch): **Rang 9 am physischen
Poco-Telefon extern abgenommen.** Frischer Android-Shipping-Build des
Branch-Arbeitsstands (`C:/WS2-Android-1.1.54-rank9/WiesbadenSurvivors2-Android-arm64.apk`,
262.072.635 Bytes, SHA-256 `766baa12…2167`, `DOWNLOAD_SIZE_OK` bei 285 MB;
Shipping-Guard-Fehler in `WS2Hud.h`/`WS2Hud.cpp`/`WS2ReleaseUiProof.cpp`
vorher behoben) auf `f030379a` (Poco F7 Pro, Android 17/API 37): Update-Test
1.1.53 (70) → 1.1.54 (71) per `adb install -r -d`/`-r` mit erhaltenen Daten
(`firstInstallTime` unverändert, gleiche `dataDir`, Solo-Spielstände
bytegleich, Titel-Ladehinweis `Welle 5 · Leonidas · NEROBERG-ARENA`
erhalten), Kaltstart `Status: ok` (`TotalTime: 611` ms), 30-min-Dauerlauf
(1800 s geplant, 2036,7 s, 900 Vordergrund-/PID-Proben, 181 Messproben): kein
Vordergrundverlust, kein PID-Wechsel, 0 Crash/ANR, PSS 516.397–606.259 kB,
Akkutemperatur 36,4–37,4 °C, Thermalstatus 0 in allen Proben. FPS aus
`Saved/WS2/Perf.json` (Shipping loggt kein `WS2 PERF`, `gfxinfo` zählt nur
HWUI-Frames): 181 Proben, min 28,08 (Rundendurchschnitt nach Neustart), max
61,43, Mittel 48,3, Median 54,7; die 49 Perf-Proben vor dem Automatik-Start
(06:52:31–07:00:37; erster Lauf ab 06:50:38 samt Niederlagen-Karte, ein
manueller Neustart) lagen bei 59,86–61,32 fps (Mittel 60,06); ab 07:00:37
steuerte eine Automatik (Feuern, Joystick, `Erneut spielen`) die Partie und
protokollierte bis 07:26:11 94 kurze Neustarts, die jeweils in Welle 1
endeten. `Tools/check_android_arm64_device.py` liest `Perf.json` dafür per
`run-as` und wertet Xiaomis `SmartPower`-Zeile `died->visible` nicht mehr als
Crash (der erste Versuch war ein Fehlalarm, archiviert unter
`Build/rank9-device-20261221/attempt1_false_positive/`); **40 Tests OK**
(eingefrorene `Perf.json` und der erste `Perf.json`-Wert als reine
Vergleichsbasis gelten als fehlende FPS; `gfxinfo` zählt nie als FPS;
Crash-Blöcke zählen nur für ihr `Process:`-Paket, native Tombstones werden
über `>>> <pkg> <<<` samt `Fatal signal` erkannt).
Lauf 2 (21.12.2026, ab 07:47) wiederholte die Abnahme mit derselben
Branch-APK und dem gehärteten Skript vor dem Audit-Ausbau:
`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0, alle 13 Checks `true`, `errors=[]`;
Kaltstart `TotalTime: 575` ms, 30-min-Dauerlauf (1800 s geplant, 2041,66 s,
900 Vordergrund-/PID-Proben, 181 Messproben), 0 Crash/ANR, PSS
486.433–619.346 kB, 34,2–37,3 °C, Thermalstatus 0. FPS-Gate: 167 der 181
Proben aus fortgeschriebener `Perf.json` (kein gleiches `t` in Folge; min
28,2, max 61,88, Mittel 54,6, Median 58,16), 14 Proben verworfen (erste
Vergleichsbasis, 13-mal unverändertes `t`), `gfxinfo` konstant 8 Frames; die
Automatik (07:49:06–08:17:26) protokollierte 105 Neustarts, alle in Welle 1.
Lauf 3 (21.12.2026, ab 09:10) prüfte das finale Skript (kein
`gfxinfo`-Fallback; `find_crash_hits` mit Wortgrenze vor `Process:`):
Versuch 1 brach mit `ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED` an fünf
Fehlalarmen auf `ActivityManager: Slow operation: … startProcess: …` ab
(archiviert unter `Build/rank9-device-20261221/run3_attempt1_false_positive/`);
nach der Korrektur samt Regressionstest bestand Versuch 2 mit
`ANDROID_ARM64_ACCEPTANCE_OK`, Exit 0, allen 13 Checks `true`, `errors=[]`:
`TotalTime: 561` ms, 1800 s geplant / 2066,13 s gelaufen, 900
Vordergrund-/PID-Proben, 181 Messproben, 0 Crash/ANR, PSS
473.553–605.689 kB, 35,9–37,2 °C, Thermalstatus 0; 167 Proben aus
fortgeschriebener `Perf.json` (min 28,2, max 61,72, Mittel 45,2, Median
47,16), 14 verworfen (Vergleichsbasis, 13-mal unverändertes `t`), 0 Proben
aus `gfxinfo`; Automatik 09:11:21–09:45:05 mit 117 Neustarts, alle in
Welle 1. Belege:
[Docs/evidence/android-device-20261221/INDEX.md](Docs/evidence/android-device-20261221/INDEX.md)
— Lauf 3 in `run3_final/` (9 Screenshots: 3 Skript, 6 eigene), Lauf 2 als
Historie in `run2_gehaertet/` (9: 3 Skript, 6 eigene), Lauf 1 als Historie
im Hauptordner (12: 3 Skript, 9 eigene), zusammen 30 Screenshots.
Offen bleiben die Hörprobe BINKA 40 (Q40) und die menschliche Testrunde
(Rang 1); Haptik mit `USAGE_GAME`, der LAN-Koop mit Windows-Gast und die
Sichtprüfung der 1024er-Figuren- und Fused-Texturen (die drei gehaltenen
Dart-Modelle seit dem MuzzleProof-Lauf vom 22. Dezember 2026) sind in
`Docs/evidence/phone-abnahme-20261221/` belegt. Stand der Telefonabnahme
(Reset, Layout-Fix-Nachweis am Gerät, MuzzleProof `fused-held`, offene
Punkte): `Docs/evidence/phone-abnahme-20261221/INDEX.md`,
`Docs/evidence/phone-abnahme-20261221/layoutfix-20261222/INDEX.md` und
`Docs/evidence/phone-abnahme-20261221/muzzleproof-20261222/INDEX.md`. Rang 2
(Geräteabnahme 1.1.54) ist für `adb`-Update, Kaltstart, 30-min-Dauerlauf und
Screenshots belegt, für die übrigen Punkte offen.

Die C++-Shipping-Guard-Fixes des Branch-Builds sind Teil des Branch-Commits,
weil sie ausschließlich neuen UI-Code schützen und ohne ihn nicht eigenständig
existieren können: `#if !UE_BUILD_SHIPPING` um die Mobile-Proof-Helfer
und `TickMobileHudStateProof` samt `#else`-Shipping-Stub in
`WS2ReleaseUiProof.cpp`, Guards um die neuen Mobile-Proof-Getter in
`WS2Hud.cpp`, die shipping-guarded Funktion `GetMobileRecipeNameForPage`, das aus
dem Guard verschobene `GetMobileRecipeCount` und die Pager-Hilfe
`MobileRecipeSlotIndex` in `WS2Hud.h`/`WS2Hud.cpp`, der Guard um
`OpenProofLevelUpShop`/`GrantProofFusionPartner` in
`WS2GameMode.h`/`WS2GameMode.cpp` sowie die Deklaration
`TickMobileHudStateProof` in `WS2PlayerController.h`. Proof-Treiber,
Layout-Snapshots (`WS2HudLayout::FMobileStateSnapshot`) und Pager-API fehlen in
HEAD; ein Guard-Fix ohne diesen UI-Satz wäre nur ein Platzhalter. Die Guards in
HEAD (`ReleasePreviewCard`) bleiben unverändert. Die Rang-9-Absätze in
`Docs/Android-UI-20261220.md` und `Docs/Android-Download-Groesse.md` sind
Bestandteil des Commits zur Rang-9-Abnahme; die übrigen UI- bzw.
Rang-5-Abschnitte dieser Dateien bleiben im Arbeitsbaum.

Zum Abnahmezeitpunkt nichts committet oder veröffentlicht; Rang-5-Schutz
unverändert (`bosses.json`, `Dist`-APK 1.1.54, 323.310.655 Bytes, SHA-256
`c6e1668a…e10247`).

## Release 1.1.53 (20. Dezember 2026)

1.1.53 schließt die Audit-Punkte zu 1.1.52 ohne Balance-Änderung (Details:
[Docs/Boss-Balance-20261220.md](Docs/Boss-Balance-20261220.md)): Der
Blink-Skip-Pfad (kein sicherer Landepunkt: Position unverändert, 1,5 s Retry,
`skipped=no_safe_landing` im Trace) ist durch eine Automation-Assertion
abgedeckt. Das 0,22-s-Trefferfenster des Salvenschutzes läuft auf
`BossVolleyClock` (nur in `UpdateEnemyProjectiles` um `max(0, Dt)`
fortgeschrieben, in `ClearAll` zurückgesetzt) und wird durch einen Test mit
fortschreitender Projektuhr belegt; dazu kommen ein Kontrolltest für zwei
gewöhnliche Schüsse im selben Frame und ein Koop-Reihenfolge-Test (geschützter
Spieler verbraucht den Schuss nicht vor Prüfung eines ungeschützten Partners).
`BlinkCandidateDegrees` nutzt eine Tabelle, `WS2PackageTrace` hat den Test-Hook
`GCaptureLines`; `Docs/Boss-Balance-20261220.md` zitiert keine nicht
vorhandene Log-Datei mehr und nutzt „durchlaufen ihre Phasen wie zuvor“.
Version `1.1.53`, Android-Versionscode `70` (`StoreVersion=70`), Eintrag
`1.1.53` in `WS2WhatsNew.cpp`.

Lokaler Gesamtlauf mit `Tools/release_all.py --version 1.1.53 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.53 --sim-work
D:/WS2-Update-Sim-1.1.53 --zen-cache C:/WS2-Android-Zen-1.1.51
--stop-after-sim`: Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und
BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`),
Android-BuildCookRun `PASS`, Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.53
apk_bytes=323302007 budget_bytes=350000000 headroom_bytes=26697993`.
Delta 1.1.52 → 1.1.53 und Update-Simulation wurden im Nachlauf mit
`--skip-build --skip-package --stop-after-sim` erneut ausgeführt: Delta `PASS`
(6 geändert, 0 entfernt, 100.540.835 Bytes, 95,9 MiB), Update-Simulation
1.1.52 → 1.1.53 `PASS` (Download 582.528.989 Bytes, 30 Einträge, Neustart ohne
neue Anfrage), `RELEASE_ALL_LOCAL_OK`, Logs
`Build/release_all_1.1.53_local.log` und
`Build/release_all_1.1.53_local_finish.log`. Editor-Build Succeeded
(`Build/boss-balance-20261220/editor_build_1.1.53.log`), Automation
`Automation RunTests WS2`: **177/177 Success**, 0 Fehlschläge, Exit 0
(`Build/boss-balance-20261220/automation_full_1.1.53.log`), `WS2.Combat.Boss`
7/7 Success (`automation_boss_1.1.53.log`); Kampagnenproofs 2/2 Victory W20
(Bollwerk/ranged Seed 81201: 3979 Kills, Level 24, 399,12 HP, 1082,683 s;
Petra/melee Seed 2026: 3438 Kills, Level 21, 277,38 HP, 1079,000 s);
`check_cpp_balance.py` `balanced`, `check_wave_balance.py` und
`check_progression.py` Exit 0; Python-Workflow-Module 275 Tests OK
(1 übersprungen, `Build/python_workflow_1.1.53.log`), `test_release_147_ux`
und `test_check_android_arm64_device` 26 Tests OK;
`check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`;
`check_android_release.py --version 1.1.53` `ANDROID_ARTIFACT_OK 1.1.53
arm64-v8a 323302007
B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B`
(`Build/android_release_check_1.1.53.log`).

Wichtigste Paketwerte: Windows-ZIP 479.461.760 Bytes, SHA-256
`5DA4DCBBB1B127810D10CB5D77BA6899380496AE39F3AC385D39E3EE05113EFB`;
Android-APK 323.302.007 Bytes, SHA-256
`B5CC0AED1F5E12201AE4DC37E4577B62D8A0521FEFF0255946C9F1E00669460B`
(`WiesbadenSurvivors2-1.1.53-Android-arm64.apk`, Paket
`de.wiesbadensurvivors.ws2`, Versionscode 70, minSdk 26, targetSdk 36, ABI
arm64-v8a, Signatur v2 mit gepinntem Zertifikat `34ee8756…a1c9`); QR-Alias
bytegleich; Delta `WiesbadenSurvivors2-1.1.52-to-1.1.53-Windows-x64-delta.zip`
100.540.835 Bytes, SHA-256
`5EA9F1E6F123183A80733E30D62CCBF72E92C938991369318FB085B24DB21AB4`.
`SHA256SUMS.txt` 220 Bytes, SHA-256
`0F4A3DC9316DABFE8B2403F391A7D337CF2114AD299AE371BFE59A591CCAC50A`. Alle
Werte stehen in [Docs/Release-1.1.53.md](Docs/Release-1.1.53.md), die
Änderungen in [Docs/Release/v1.1.53/NOTIZEN.md](Docs/Release/v1.1.53/NOTIZEN.md).

Veröffentlichung: 1.1.53 ist **veröffentlicht**. Tag `v1.1.53` zeigt auf
Commit `79a5a6c45b869309fde52a183662f2ce885ed30d`; das Release ist seit dem
20. Dezember 2026, 08:54:02 MEZ (`published_at=2026-12-20T07:54:02Z`), als
öffentliches `latest` mit neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.53
verfügbar. Weil Runner `WS2-HP-UE59` offline ist, wurde es lokal über
denselben Draft-first-Pfad von `Tools/release_all.py` veröffentlicht
(`RELEASE_ALL_OK  v1.1.53 verified and public (9 assets)`,
`Build/release_all_1.1.53_publish.log`); die unabhängige Nachprüfung mit
`python Tools/release_all.py --version 1.1.53 --verify-only --android-out
C:/WS2-Android-1.1.53` meldete `RELEASE_ALL_OK  verified published release
v1.1.53` (`Build/release_all_1.1.53_verify.log`). Die wartenden Tag-Läufe
`50597233219` und `50597291671` wurden abgebrochen; `Python-Tests` auf
`79a5a6c` ist grün (Lauf `50597230237`).

Offen bleiben die geräteabhängigen Punkte (LAN mit zwei echten Geräten,
Telefon-Leistung/Wärme, echtes In-App-Update am Gerät, hörbare Abnahme,
Sichtprüfung der 1.1.53-APK), die manuelle Spielprüfung der Boss-Balance und
die Keystore-Sicherung.

## Release 1.1.52 (20. Dezember 2026)

1.1.52 behebt die Boss-Balance-Lücke in Welle 5 (Details:
[Docs/Boss-Balance-20261220.md](Docs/Boss-Balance-20261220.md)): Bergbahn
Phase 1 nutzt `rally` statt `bulwark` (Phasen `rally`/`mend`/`blink`), `blink`
prüft bis zu zwölf Landekandidaten mit Mindestabstand
`max(120, 0,75 × BlinkDistance)` und setzt ohne sicheren Punkt 1,5 s aus, und
Boss-Salven (`bBossVolley`) treffen denselben Spieler nur einmal pro 0,22 s.
Die globalen `bulwark`-Werte blieben unverändert. Version `1.1.52`,
Android-Versionscode `69` (`StoreVersion=69`), Eintrag `1.1.52` in
`WS2WhatsNew.cpp`.

Lokaler Gesamtlauf mit `Tools/release_all.py --version 1.1.52 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.52 --sim-work
D:/WS2-Update-Sim-1.1.52 --zen-cache C:/WS2-Android-Zen-1.1.51
--stop-after-sim`: Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und
BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`),
Android-BuildCookRun `PASS`, Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.52
apk_bytes=323299851 budget_bytes=350000000 headroom_bytes=26700149`, Delta
1.1.51 → 1.1.52 `PASS` (6 geändert, 0 entfernt, 100.540.813 Bytes, 95,9 MiB),
Update-Simulation 1.1.51 → 1.1.52 `PASS` (Download 582.542.536 Bytes, 30
Einträge, Neustart ohne neue Anfrage). Automation `Automation RunTests WS2`:
**177/177 Success**, 0 Fehlschläge, Exit 0
(`Build/boss-balance-20261220/automation_full.log`); Kampagnenproofs 2/2
Victory W20 (Bollwerk/ranged Seed 81201: 3979 Kills, Level 24, 399,12 HP,
1082,683 s; Petra/melee Seed 2026: 3438 Kills, Level 21, 277,38 HP,
1079,000 s); `check_cpp_balance.py` `balanced`, `check_wave_balance.py` und
`check_progression.py` Exit 0; Python-Workflow-Module 275 Tests OK
(1 übersprungen, `Build/python_workflow_1.1.52.log`), `test_release_147_ux`
und `test_check_android_arm64_device` 26 Tests OK;
`check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`.

Wichtigste Paketwerte: Windows-ZIP 479.461.742 Bytes, SHA-256
`92F5E9310787BF653221D5CB2AC2E04D8639E9836E57F58F6B756A394F3D736A`;
Android-APK 323.299.851 Bytes, SHA-256
`D954DA40AE2E670CCF3D2D8B9573D3D1918BF437A5702260066043FBB7FDDFFA`
(`WiesbadenSurvivors2-1.1.52-Android-arm64.apk`, Paket
`de.wiesbadensurvivors.ws2`, Versionscode 69, minSdk 26, targetSdk 36, ABI
arm64-v8a, Signatur v2 mit gepinntem Zertifikat `34ee8756…a1c9`); QR-Alias
bytegleich; Delta `WiesbadenSurvivors2-1.1.51-to-1.1.52-Windows-x64-delta.zip`
100.540.813 Bytes, SHA-256
`BB9E1376EBFCB967567655DC2CF5CC3AD738D68221AA95ACF6A0AD550FE1FBF0`.
`SHA256SUMS.txt` 220 Bytes, SHA-256
`01F45D24DEF6B98E20F64D274E446B04ECC76E778A7EE929C7DD07E6FDF16AEE`. Alle
Werte stehen in [Docs/Release-1.1.52.md](Docs/Release-1.1.52.md), die
Änderungen in [Docs/Release/v1.1.52/NOTIZEN.md](Docs/Release/v1.1.52/NOTIZEN.md).

Veröffentlichung: 1.1.52 ist **veröffentlicht**. Tag `v1.1.52` zeigt auf
Commit `2359504b79bcc78c2eba8d778423951976a55ded`; das Release ist seit dem
20. Dezember 2026, 07:49:54 MEZ (`published_at=2026-12-20T06:49:54Z`), als
öffentliches `latest` mit neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.52
verfügbar. Weil Runner `WS2-HP-UE59` offline ist, wurde es lokal über
denselben Draft-first-Pfad von `Tools/release_all.py` veröffentlicht
(`RELEASE_ALL_OK  v1.1.52 verified and public (9 assets)`,
`Build/release_all_1.1.52_publish.log`); die unabhängige Nachprüfung mit
`python Tools/release_all.py --version 1.1.52 --verify-only --android-out
C:/WS2-Android-1.1.52` meldete `RELEASE_ALL_OK  verified published release
v1.1.52` (`Build/release_all_1.1.52_verify.log`). Der wartende Tag-Lauf
`50591536741` wurde abgebrochen; `Python-Tests` auf `2359504` ist grün (Lauf
`50591533887`). Ein nachgelagerter Branch-Commit nach `f98e350` härtet den
Salven-Schutz für Koop (ein geschützter Spieler wird übersprungen, damit ein
ungeschützter Partner im selben Frame getroffen werden kann; ohne Treffer
wird der Schuss wie bisher verbraucht) und räumt `BossVolleyNextHitAt` in
`RemovePlayer`/`PrunePlayers` auf; Editor-Build Succeeded, `WS2.Combat.Boss`
7/7 Success (`Build/boss-balance-20261220/automation_boss4.log`). Er ist nicht
Teil des Tags `v1.1.52`. Offen bleiben die geräteabhängigen Punkte
(LAN mit zwei
echten Geräten, Telefon-Leistung/Wärme, echtes In-App-Update am Gerät,
hörbare Abnahme, Sichtprüfung der 1.1.52-APK), die manuelle Spielprüfung der
neuen Boss-Balance und die Keystore-Sicherung.

## Release 1.1.51 (20. Dezember 2026)

1.1.51 ist ein Fehlerbehebungs-Release gegenüber 1.1.50 ohne Spieländerungen:
Der Windows-Delta-Helfer entpackt sein ZIP ohne `Expand-Archive -Force` (über
`System.IO.Compression.ZipFile`/`ExtractToFile` mit Pfadprüfung) und läuft
dadurch auch unter Windows PowerShell 5.1 mit .NET Framework 4.8;
`Tools/release_all.py` liest in `run_upload` für die Fehlerklassifikation nur die
Ausgabe des aktuellen Uploads. Version `1.1.51`, Android-Versionscode `68`
(`StoreVersion=68`), Eintrag `1.1.51` in `WS2WhatsNew.cpp`.

Lokaler Gesamtlauf mit `Tools/release_all.py --version 1.1.51 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.51 --sim-work
D:/WS2-Update-Sim-1.1.51 --zen-cache C:/WS2-Android-Zen-1.1.51
--stop-after-sim`: Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und
BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`),
Android-BuildCookRun `PASS` und APK verifiziert, Download-Größenbudget
`DOWNLOAD_SIZE_OK 1.1.51 apk_bytes=323294959 budget_bytes=350000000`, Delta
1.1.50 → 1.1.51 `PASS` (6 geändert, 0 entfernt, 100.539.360 Bytes, 95,9 MiB),
Update-Simulation 1.1.50 → 1.1.51 `PASS` (Download 582.549.505 Bytes, 30
Einträge, Neustart ohne neue Anfrage). Automation `Automation RunTests WS2`:
**177/177 Success**, 0 Fehlschläge, Exit 0
(`Build/automation_1.1.51_full.log`); Python-Workflow-Module 301 Tests OK
(1 übersprungen, `Build/python_workflow_1.1.51.log`); `check_cpp_balance.py`
`balanced`, `check_wave_balance.py` und `check_progression.py` Exit 0,
`check_release_workflow.py` `RELEASE_WORKFLOW_PREFLIGHT_OK`.

Wichtigste Paketwerte: Windows-ZIP 479.460.287 Bytes, SHA-256
`A3FE1A04E1C2ABDC8D3771B866D5606C3C5D759C92FF723C53CED75BAA34A5B7`;
Android-APK 323.294.959 Bytes, SHA-256
`ED840571EFE2380B612DD83252C7C51E42B8009AED2316B5D25B464B0ED2F943`
(`WiesbadenSurvivors2-1.1.51-Android-arm64.apk`, Paket
`de.wiesbadensurvivors.ws2`, Versionscode 68, minSdk 26, targetSdk 36, ABI
arm64-v8a, Signatur v2 mit gepinntem Zertifikat `34ee8756…a1c9`); QR-Alias
bytegleich; Delta `WiesbadenSurvivors2-1.1.50-to-1.1.51-Windows-x64-delta.zip`
100.539.360 Bytes, SHA-256
`2EB8DF71504C1B3FCC32912EE985B98BCC3602DDBC73C94003292120586FF3B3`.
`SHA256SUMS.txt` 220 Bytes, SHA-256
`3A73EF7FCE6C0B7FFA87665DCADBAC635E4488B6F2BF85E57DC3249247966D6E`. Alle
Werte stehen in [Docs/Release-1.1.51.md](Docs/Release-1.1.51.md), die
Änderungen in [Docs/Release/v1.1.51/NOTIZEN.md](Docs/Release/v1.1.51/NOTIZEN.md).

Veröffentlichung: 1.1.51 ist **veröffentlicht**. Tag `v1.1.51` zeigt auf
Commit `883f8e15f95eeba648baf41a36585168b1c1392b`; das Release ist seit dem
20. Dezember 2026, 02:27:40 MEZ (`published_at=2026-12-20T01:27:40Z`), als
öffentliches `latest` mit neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.51
verfügbar. Weil Runner `WS2-HP-UE59` offline ist, wurde es lokal über
denselben Draft-first-Pfad von `Tools/release_all.py` veröffentlicht
(`RELEASE_ALL_OK  v1.1.51 verified and public (9 assets)`,
`Build/release_all_1.1.51_publish.log`); die unabhängige Nachprüfung mit
`python Tools/release_all.py --version 1.1.51 --verify-only --android-out
C:/WS2-Android-1.1.51` meldete `RELEASE_ALL_OK  verified published release
v1.1.51` (`Build/release_all_1.1.51_verify.log`). Der wartende Tag-Lauf
`50563483223` wurde abgebrochen. Der nachgelagerte Branch-Commit `f178b8d`
startet Windows PowerShell im Delta-Test mit sauberem `PSModulePath` und ist
nicht Teil des Tags `v1.1.51`; `Python-Tests` auf `f178b8d` ist grün (Lauf
`50563995266`). Offen bleiben die geräteabhängigen Punkte (LAN mit zwei
echten Geräten, Telefon-Leistung/Wärme, echtes In-App-Update am Gerät,
hörbare Abnahme, Sichtprüfung der 1.1.51-APK) und die Keystore-Sicherung.

## Release 1.1.50 (20. Dezember 2026)

Version 1.1.50 fasst den Arbeitsstand seit 1.1.49 zusammen: Stage-3-Charakter-
und Waffenbewegung (026c015), Stage Zwei mit Bresche, Splitter, Druckanzeige,
Klang und Haptik (39c5163) sowie die uncommitteten Beiträge zu Build-Leiste/HUD,
manifester Android-Update-Zustimmung, öffentlicher Alias-Prüfsumme und
Release-Testgate. Version `1.1.50`, Android-Versionscode `67`
(`StoreVersion=67`), Eintrag `1.1.50` in `WS2WhatsNew.cpp`.

Lokaler Gesamtlauf mit `Tools/release_all.py --version 1.1.50 --ue-root
D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.50 --sim-work
C:/WS2-Update-Sim-1.1.50 --zen-cache C:/WS2-Android-Zen-1.1.50
--stop-after-sim`: Exit 0, `RELEASE_ALL_LOCAL_OK`; Shipping, Editor und
BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s`), Windows-
Paket verifiziert (`--verify`, `--check-docs`), Android-BuildCookRun `PASS` und
APK verifiziert, Download-Größenbudget `DOWNLOAD_SIZE_OK 1.1.50
apk_bytes=323295823 budget_bytes=350000000`, Delta 1.1.49 → 1.1.50 `PASS`
(8 geändert, 0 entfernt, 102.021.595 Bytes, 97,3 MiB), Update-Simulation
1.1.49 → 1.1.50 `PASS` (Download 582.679.317 Bytes, 30 Einträge, Neustart ohne
neue Anfrage). Automation `Automation RunTests WS2`: **177/177 Success**, 0
Fehlschläge, Exit 0 (`Build/automation_1.1.50_full.log`). HUD-Proofs mit dem
vorherigen Build desselben Codes: `stageone` 26/26/26/25/26/25 Checks und
`death` 3 Checks, alle `fails=0` (`Build/hud-visual-20261219/`).

Wichtigste Paketwerte: Windows-ZIP 479.456.314 Bytes, SHA-256
`D7D886C6B426E83D1FB25A00C2BEF53C0B8D05EA917BBDCE4DEB6AEF2DC721E4`;
Android-APK 323.295.823 Bytes, SHA-256
`FC98574AD99D9C32282D71D33E17359069A8FF7E2BDE739A117D40AEE01D1064`
(`WiesbadenSurvivors2-1.1.50-Android-arm64.apk`, Paket
`de.wiesbadensurvivors.ws2`, Versionscode 67, minSdk 26, targetSdk 36, ABI
arm64-v8a, Signatur v2 mit gepinntem Zertifikat `34ee8756…a1c9`); QR-Alias
bytegleich; Delta `WiesbadenSurvivors2-1.1.49-to-1.1.50-Windows-x64-delta.zip`
102.021.595 Bytes, SHA-256
`56EFA61F5C5C9447041F7C00AEB7E7F7B6E5C45E027D8E567C77AC6FFAFB5807`.
`SHA256SUMS.txt` 220 Bytes, SHA-256
`526C6BE572DAB79E4B6E0F3B6837586C2105E95B238382944B6E16D303666891`. Alle
Werte stehen in [Docs/Release-1.1.50.md](Docs/Release-1.1.50.md), die
Änderungen in [Docs/Release/v1.1.50/NOTIZEN.md](Docs/Release/v1.1.50/NOTIZEN.md).

Veröffentlichung: 1.1.50 ist **veröffentlicht**. Tag `v1.1.50` zeigt auf
Commit `446df1e78b7a5f2315e132f5ac2ce563d8f500c8`; das Release ist seit dem
20. Dezember 2026, 01:42:10 MEZ (`published_at=2026-12-20T00:42:10Z`), als
öffentliches `latest` mit neun Assets unter
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.50
verfügbar. Weil Runner `WS2-HP-UE59` offline ist, wurde es lokal über
denselben Draft-first-Pfad von `Tools/release_all.py` veröffentlicht
(`RELEASE_ALL_OK  v1.1.50 verified and public (9 assets)`,
`Build/release_all_1.1.50_publish2.log`); die unabhängige Nachprüfung mit
`python Tools/release_all.py --version 1.1.50 --verify-only --android-out
C:/WS2-Android-1.1.50` meldete `RELEASE_ALL_OK  verified published release
v1.1.50` (`Build/release_all_1.1.50_verify.log`). Der wartende Tag-Lauf
`50558114838` wurde abgebrochen. Der nachgelagerte Branch-Commit `d47663d`
behebt zwei Werkzeugprobleme (Delta-Entpacken unter Windows PowerShell
5.1/.NET Framework 4.8 und Upload-Log-Retry) und ist nicht Teil des Tags
`v1.1.50`. Offen bleiben die geräteabhängigen Punkte (LAN mit zwei echten
Geräten, Telefon-Leistung/Wärme, echtes In-App-Update am Gerät, hörbare
Abnahme, Sichtprüfung der 1.1.50-APK) und die Keystore-Sicherung.

## Uncommitteter Arbeitsstand: Stage Zwei (19. Dezember 2026)

Zusätzlich zum veröffentlichten Stand 1.1.49 liegt im Arbeitsbaum ein nicht
committeter, nicht veröffentlichter Beitrag "Stage Zwei" (kein Version-Bump):
neues **Bresche-/Splitter-System** (Druck aus tatsächlich entzogenen HP,
4 s brüchig mit ×1,30 HP-Schaden, kurze Betäubung für Nicht-Bosse,
Ketten-Splitter im Radius 170, Status-Bit 32 und sechste Glyphe "Brüchig"),
**sichtbare Bresche-Druckanzeige am Gegner** (12-Segment-Ring mit dunkler Spur,
Bernstein-Füllung, Führungspunkt und kurzem 0,22-s-Aufbau-Puls; geht beim
Bruch in den brüchigen Statusring über; netzwerkfähig über das neue Byte
`FWS2NetEnemy::BreschePct` im bestehenden Gegner-Snapshot, Client-Puls lokal
erkannt, keine HUD-Datei angefasst), **Balance-Justierung für schwache Gegner**
(Schwellen-Floor von 14 auf 6 gesenkt, damit `swarm`/`runner`/`flyer`/`exploder`
auf der 32-%-Kurve liegen und die Deckung mit typischen Treffern bei 40 %
Rest-HP statt erst beim Tod brechen; belegt durch `WS2.Combat.Bresche.WeakThresholds`),
**12 neue Paletten-Klang-Cues** für Flow, Zugabe, Aufträge, Kopfgeld,
Arena-Kill und Bresche sowie **drei neue Haptik-Ereignisse** (`FlowReady`,
`ZugabeSpent`, `BrescheBreak`). Editor-Build erfolgreich (`BUILD_RC=0`, Log
`Build/build_bresche_ui_editor2.log`); voller WS2-Testlauf **173 Tests,
173 Erfolge, 0 Fehlschläge** (`TEST_RC=0`, Log
`Build/automation_bresche_ui_full2.log`), inklusive der bisherigen 172 Tests,
dem neuen Schwellen-Test und den erweiterten Druckanzeige-Prüfungen (Regeln,
Byte-Kodierung, Puls, Snapshot, Client-Puls, Ringsegmente). Einmalige
Abschlussprüfung durch den Auditor; lohnende Befunde selbst behoben
(doppelter `ContractFailed`-Cue, Zugabe-Haptik verdrängte Ability-Haptik, tote
Grenzwerte, Druckbasis ohne Overkill, testbare Cue-Priorität; in der
Druckanzeige-Runde: Überlappung der Ringbahnen bei großen Gegnern über
`PressureRingLayout`, Füllrichtung Uhrzeigersinn, Trennung von Core-Regeln und
Präsentationshelfern in `WS2StatusGlyphs`, toter Rückgabewert entfernt,
direkter Zeichenpfad-Test für `DrawBreschePressure`). Kein Playtest,
kein Anhören, keine visuelle Begutachtung der Druckanzeige im Spiel, keine
Geräte- oder LAN-Prüfung. Die sechs fremden uncommitteten Dateien anderer
Sitzungen blieben von mir unangetastet; während der Arbeit änderten andere
Sitzungen zusätzlich `WS2PlayerController.cpp` und `WS2Hud.cpp` weiter.
Details, Werte und offene Punkte:
[Docs/Stage-Zwei-Bresche-und-Klang.md](Docs/Stage-Zwei-Bresche-und-Klang.md).

## Release 1.1.49 (19. Dezember 2026)

Version 1.1.49 ist **veröffentlicht**. Tag `v1.1.49` zeigt auf Commit
`5005486397d40d1050ffb9ed246165be03a6d13f`; der GitHub-Tag-Lauf `50500364269`
baute und prüfte 1.1.49 auf Runner `WS2-HP-UE59` und veröffentlichte das
Release am 19. Dezember 2026, 16:46:45 MEZ (`published_at=2026-12-19T15:46:45Z`),
als öffentliches `latest` mit neun Assets. Version 1.1.49, Android-Versionscode
66. Die unabhängige Prüfung mit
`python Tools/release_all.py --version 1.1.49 --verify-only` meldete
`RELEASE_ALL_OK verified published release v1.1.49` (APK-v2-Signatur,
Prüfsummen, QR-Alias mit 323.231.311 Bytes, `releases/latest`). Der
Veröffentlichungsschritt des Tag-Laufs endete `success`; der Lauf wurde als
`failure` abgeschlossen, weil Runner `WS2-HP-UE59` während des nachgelagerten,
nicht blockierenden Artifact-Uploads offline ging. Der Runner ist derzeit
offline und muss vor dem nächsten Tag-Lauf wieder gestartet werden; das
Workflow-Artifact des Laufs fehlt. Details,
Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.49.md](Docs/Release-1.1.49.md) und in den
[Release-Notizen 1.1.49](Docs/Release/v1.1.49/NOTIZEN.md). Der lokale `Dist`
enthält weiterhin die 1.1.48-Pakete; die `DIST_ARTIFACTS`-Blöcke beschreiben
diese. Weitere uncommittete Quelländerungen einer parallelen Sitzung an
Evade-, HUD- und Interface-Dateien sind nicht Teil von 1.1.49.

## Release 1.1.48 (19. Dezember 2026)

Version 1.1.48 ist gebaut, getaggt und **veröffentlicht**. Der lokale Lauf endete am 19. Dezember 2026 mit Exit 0 und
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.48 (not published)`. Tag
`v1.1.48` zeigt auf Commit `574cae2ac7c41151a5fb6ea1ec59f12a5d09c159`; der
GitHub-Tag-Lauf `50479498219` war erfolgreich und veröffentlichte 1.1.48 am
19. Dezember 2026, 12:35:34 MEZ, als öffentliches `latest`-Release mit neun
Assets. `Dist` enthält inzwischen die veröffentlichten Workflow-Pakete; die
`DIST_ARTIFACTS`-Blöcke passen dazu. Die früheren Werte des lokalen
Kandidatenlaufs weichen leicht ab und stehen in den Build-Logs. Details:
[Docs/Release-1.1.48.md](Docs/Release-1.1.48.md),
[Release-Notizen 1.1.48](Docs/Release/v1.1.48/NOTIZEN.md),
[Belege 1.1.48](Docs/Release/v1.1.48/evidence/INDEX.md).

- **Version:** `ProjectVersion=1.1.48` / `Tag=v1.1.48`,
  `VersionDisplayName=1.1.48` / `StoreVersion=65` (vorher 64), Eintrag
  `1.1.48` in `WS2WhatsNew.cpp`; der 1.1.47-Eintrag bleibt erhalten.
  Keine Gameplay-, Content- oder Binär-Asset-Änderungen gegenüber 1.1.47.
- **Inhalt:** Release- und QR-Nachträge seit dem 1.1.47-Tag: Draft-first-Tag-
  Workflow über `Tools/release_all.py` (Asset-/Größen-/SHA-256-/Prüfsummen-/
  APK-v2-Signaturprüfung vor `--latest`, Fehler lassen Draft, öffentliche
  Releases unveränderlich, einzelner Veröffentlicher), UE-5.9-Workflow mit
  Runner-Label `unreal-5.9` und `Build.version`-Prüfung sowie stabiler
  QR-APK-Alias mit dekodiertem QR-Test.
- **Build und Pakete (lokaler Kandidat):** `release_all.py --version 1.1.48 --ue-root
  D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.48 --sim-work
  C:/WS2-Update-Sim-1.1.48 --zen-cache C:/WS2-Android-Zen-1.1.48
  --stop-after-sim` → Exit 0; `PASS shipping`, `PASS editor`,
  `PASS buildcookrun`, `PASS archive`, `RELEASE_BUILD_OK steps=3 attempts=3
  waited=0s`; `PASS Android BuildCookRun` (30m 01s), `Android package
  verified`; Delta `WiesbadenSurvivors2-1.1.47-to-1.1.48-Windows-x64-delta.zip`
  `PASS` (6 geändert, 0 entfernt, 95,8 MiB, 100.450.487 Bytes, SHA-256
  `F512734947AAEA53283EAA912D89540BA0E0FCE2C45ABB21E2C43A3B5FBD4786`);
  Update-Simulation 1.1.47 → 1.1.48 `PASS` (Download 581.840.195 Bytes,
  SHA-256 `9c54e31b82def73dccbbe986c593a12d1077334ed5b0b318cce1a5d422077923`,
  30 Einträge entpackt, Neustart ohne neue Download-Anfrage);
  `STOP after simulation; nothing uploaded`.
- **Windows-Paket:** `Dist/WiesbadenSurvivors2-1.1.48.zip` (479.373.294 Bytes,
  SHA-256 `0705357DB5919A97198B0DE5F7210558AF60CA86C50468CFBE2DF8C5B22E613F`),
  Debug-Symbole 75.613.122 Bytes (`332C51DA011265E09A18133DD2E65667E62F6CB40DB0DD977EC7625F3F029DE9`),
  Engine-Extras 21.828.121 Bytes (`913265806B9EFDBC6AA902D7E946F50972FDA22AA95F6D173F245126DFBC5F85`),
  Outer-Sidecar 319 Bytes (`E29D171D5CA8F38D1595E393BE3DAB25BF073316DEC035DD55423FA2C15290FE`),
  Alias `WiesbadenSurvivors2-1.1.48-Windows-x64.zip`; `--verify` → Exit 0,
  `PASS staged manifest files=33`.
- **Android-ARM64-APK:** `WiesbadenSurvivors2-1.1.48-Android-arm64.apk`
  (323.181.171 Bytes, SHA-256
  `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`,
  Versionscode 65, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36,
  Signatur v2 gültig); Spiegel `Dist/Android-1.1.48/` und
  `Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk`, QR-Alias bytegleich.
- **Tests:** Python `Ran 318 tests in 48.595s`, `OK (skipped=2)`;
  Release-Flow-Suite `Ran 86 tests in 9.384s`, OK, davon `ReleaseAllTests`
  29 Tests OK; 1.1.47-UX-/Versionsgate 4 Tests OK;
  `check_android_release.py --version 1.1.48` → `ANDROID_ARTIFACT_OK`;
  `package_windows_release.py --version 1.1.48 --check-docs` →
  `DOC_ARTIFACTS_OK`; `check_release_workflow.py` mit `GH_TOKEN` →
  `RELEASE_WORKFLOW_PREFLIGHT_OK` (184 Skripte, 12 Draft-Dry-Run-Zeilen,
  Doku-Blöcke passen zu `Dist` 1.1.48, Android-Gate vollständig);
  `release_all.py --version 1.1.48 --android-out C:/WS2-Android-1.1.48
  --verify-only` → `RELEASE_ALL_OK  verified published release v1.1.48`.
- **Gerät (Poco `f030379a`):** Die 1.1.48-APK wurde per `adb install -r`
  installiert (`Performing Streamed Install` / `Success`, Exit 0, 14 s). Der
  frühere read-only `check_android_arm64_device.py`-Lauf vor der Installation
  war grün (`ANDROID_ARM64_ACCEPTANCE_OK`, Gerät `hardware-arm64`, APK 1.1.48
  (65) `861A…8CE6`), belegte aber nur Gerät und APK-Datei. Das Skript ist jetzt
  der vollständige Abnahmecheck: lokale APK, installierte Version 1.1.48/65/ABI,
  installierter APK-Hash, `am force-stop` + `am start -W`, 15 s stabiler
  Vordergrund und kein Crash/ANR; sonst Exit 1 mit differenziertem Urteil. 22
  Vertragstests sind grün; der reale Lauf ohne Gerät endete mit
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (Exit 1). Direkt nach der Installation war
  das Telefon nicht mehr am USB-Bus (`adb devices -l` leer, PnP
  `Present=False`, `adb connect 192.168.1.157:5555` abgelehnt);
  Versionsabfrage nach der Installation, APK-Hash, App-Start und Testplan auf
  dem Gerät stehen daher aus. Details, Blocker und exakte Befehle:
  [Android-Geräteprüfung 1.1.48](Docs/evidence/android-device-20261219/INDEX.md)
  und Abschnitt „Android-ARM64-Geräteprüfung 1.1.48“ unten.
- **Speicher:** 130 Altdateien nach GitHub-Abgleich (Name, Größe, SHA-256)
  gelöscht, 16,915 GiB freigegeben; `D:` 8,46 → 25,378 GiB frei;
  `check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9 --android` →
  `UE59_BUILD_ENV_OK`.
- **Runner:** Selbstgehosteter Runner `WS2-HP-UE59` registriert und online
  (Version 2.339.1, Labels `self-hosted`, `Windows`, `X64`, `unreal-5.9`,
  `gpu`; Verzeichnis `C:/WS2-Actions-Runner`). Er läuft in der
  Benutzersitzung; nach einem Neustart `C:/WS2-Actions-Runner/run.cmd` starten.
  Beleg: [Runner-Log](Docs/Release/v1.1.48/evidence/traces/github_runner.log).
- **Dist-Wiederherstellung:** `Dist` war außerhalb des Laufs entfernt; die
  1.1.48-Pakete wurden aus dem erhaltenen Staging-Build, der Android-Quelle
  und dem öffentlichen 1.1.47-Release bytegenau wiederhergestellt
  (`--verify`, `--check-docs`, Android- und Workflow-Gate grün). Beleg:
  [Dist-Wiederherstellung](Docs/Release/v1.1.48/evidence/traces/dist_restore_1_1_48.log).
- **Dist-Abgleich nach Veröffentlichung:** `Dist` wurde auf die veröffentlichten
  Workflow-Pakete aktualisiert (Windows-ZIP 479.373.294 Bytes, Android-APK
  323.181.171 Bytes, Delta 474.901.106 Bytes, `SHA256SUMS.txt` 220 Bytes);
  `package_windows_release.py --version 1.1.48 --verify` → `PASS staged
  manifest files=33`, `check_android_release.py --version 1.1.48` →
  `ANDROID_ARTIFACT_OK`, `--check-docs` → `DOC_ARTIFACTS_OK`. Beleg:
  [Dist-Prüfung](Docs/Release/v1.1.48/evidence/traces/dist_published_checks.log).
- **Veröffentlicht:** GitHub-Release `v1.1.48` ist öffentlich und `latest`
  (neun Assets; Windows-x64 479.373.294 Bytes
  `0705357DB5919A97198B0DE5F7210558AF60CA86C50468CFBE2DF8C5B22E613F`,
  Android-APK 323.181.171 Bytes
  `861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`,
  QR-Alias gleich, Delta 474.901.106 Bytes
  `181C92AF240D1785C13C5B6FC3892177605CD7B2013DBD35D518047333A86532`,
  `SHA256SUMS.txt` 220 Bytes
  `2398059F9544B036A1654EA157791C901342863C020E0B84F3C5FF8D174AEE4E`).
  Workflow-Lauf
  [`50479498219`](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50479498219)
  war erfolgreich, endete mit `RELEASE_ALL_OK  v1.1.48 verified and public
  (9 assets)` und bestätigte `releases/latest = v1.1.48`. Zwei vorherige
  Tag-Läufe waren an einer Python-Syntaxwarnung in `Tools/unreal_step.py`
  (behoben in `a7a6f0e`) und der Installationstoken-Prüfung in
  `Tools/release_all.py` (behoben in `574cae2`) gescheitert; Tag `v1.1.48`
  zeigt auf `574cae2`. Belege:
  [Evidence-Index](Docs/Release/v1.1.48/evidence/INDEX.md).
- **Offen und geräteabhängig:** die bekannten Punkte aus 1.1.47 (LAN mit zwei
  echten Geräten, Leistung/Thermik am Telefon, In-App-Update auf physischem
  Gerät, hörbare Audio-/Barrierefreiheitsabnahme, vollständige Geräte- und
  Sichtprüfung am Telefon). Die 1.1.48-APK ist installiert (`Success`); nach
  dem USB-Verlust des Telefons fehlen nur noch der Geräteanschluss sowie
  Versionsbestätigung, APK-Hash, App-Start und der Testplan/Sichtprüfung auf
  dem Gerät (geschärfter Check und 22 Vertragstests grün; Lauf ohne Gerät
  korrekt `ANDROID_ARM64_ACCEPTANCE_BLOCKED`).

## Android-ARM64-Geräteprüfung 1.1.48 (19. Dezember 2026)

Stand 19. Dezember 2026, 13:45 MEZ. Telefon: Poco `f030379a` (Modell
`24117RK2CG`, Android 17 / API 37, ABI `arm64-v8a`, kein Emulator, kein
Native-Bridge). APK: `Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk`
(323.181.171 Bytes, SHA-256
`861A92A1701682B841BB2E2FF7A051B02071C773CEBA2E2267C218F1AC038CE6`).
Vollständige Belege: [Docs/evidence/android-device-20261219/INDEX.md](Docs/evidence/android-device-20261219/INDEX.md).

- **Ausgangsstand:** 1.1.46 (`versionCode=63`, `primaryCpuAbi=arm64-v8a`,
  `firstInstallTime=2026-12-09 19:53:40`, `lastUpdateTime=2026-12-19 00:48:49`).
- **Historischer Geräte-/APK-Check vor Installation (alter read-only
  Skriptstand):**
  `python Tools/check_android_arm64_device.py --apk
  Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk --json
  Build/android_1.1.48_device/device_check_pre.json` → Exit 0,
  `PASS f030379a: hardware-arm64`, `PASS apk: de.wiesbadensurvivors.ws2 1.1.48
  (65) minSdk=26 targetSdk=36 native=arm64-v8a 323181171 bytes
  sha256=861A…8CE6`, `ANDROID_ARM64_ACCEPTANCE_OK`. Der damalige Check belegte
  nur Gerät und APK-Datei, nicht Installation oder Start; er ist nach dem
  geschärften Skriptstand kein Abnahmebeleg.
- **Installation:** `adb -s f030379a install -r
  Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` → `Performing Streamed
  Install` / `Success`, Exit 0, 14 s
  ([install_1.1.48.txt](Docs/evidence/android-device-20261219/install_1.1.48.txt)).
- **Geschärfter Abnahmecheck (aktueller Skriptstand):**
  `Tools/check_android_arm64_device.py` verlangt jetzt standardmäßig die
  veröffentlichte 1.1.48-APK und prüft lokale APK-Identität, installierte
  `versionName=1.1.48`/`versionCode=65`/`primaryCpuAbi=arm64-v8a`, den
  installierten APK-SHA256 (`pm path` + `sha256sum`), `am force-stop`,
  `logcat -c`, `am start -W` (`Status: ok`, Startzeitpunkt/Aktivität), 15 s
  stabilen Vordergrund mit gleichem PID und kein `FATAL EXCEPTION`/ANR im
  Fenster. Ohne diese Nachweise oder ohne Gerät endet es mit Exit 1 und
  differenziertem `ANDROID_ARM64_ACCEPTANCE_*`-Urteil. 22 Vertragstests in
  `Tools/test_check_android_arm64_device.py` sind grün (Exit 0). Der reale Lauf
  ohne Gerät am 19. Dezember 2026, 13:45 MEZ lieferte lokale APK-Identität
  `PASS`, dann `ANDROID_ARM64_ACCEPTANCE_BLOCKED` und Exit 1. `check_poco_qa.py`
  bleibt ein QA-Paar-/Paket-Erhalt-Teilziel ohne Versions-/Start-/Crash-Prüfung.
  Belege:
  [acceptance_no_device_1.1.48.txt](Docs/evidence/android-device-20261219/acceptance_no_device_1.1.48.txt),
  [acceptance_no_device_1.1.48.json](Docs/evidence/android-device-20261219/acceptance_no_device_1.1.48.json),
  [acceptance_tests_1.1.48.txt](Docs/evidence/android-device-20261219/acceptance_tests_1.1.48.txt).
- **Blocker nach Installation:** Unmittelbar danach war `f030379a` nicht mehr
  am USB-Bus (`adb devices -l` leer; Windows-PnP `Present=False` für
  `USB\VID_2717&PID_FF48\F030379A` und `VID_18D1&PID_4E11\F030379A`; Poco per
  WLAN `192.168.1.157` pingbar, `adb connect 192.168.1.157:5555` abgelehnt;
  ADB-Server-Neustart und 45 s Polling halfen nicht; Watcher bis 13:31 ohne
  Gerät, erneute Anschlussversuche um 13:33, 13:43 und 13:45 ohne Gerät;
  [reconnect_attempts_1.1.48.txt](Docs/evidence/android-device-20261219/reconnect_attempts_1.1.48.txt)).
  Damit ist `versionName=1.1.48` auf dem Gerät **nicht** per adb belegt,
  obwohl der Installationsbefehl `Success` meldete; APK-Hash, App-Start und
  Testplan liefen nicht. Die früheren Blocker-Belege:
  [disconnect_1.1.48.txt](Docs/evidence/android-device-20261219/disconnect_1.1.48.txt),
  [device_check_after_disconnect_1.1.48.txt](Docs/evidence/android-device-20261219/device_check_after_disconnect_1.1.48.txt).
- **Nächste Befehle nach erneutem USB-Verbinden und Entsperren:**

  ```bash
  ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"
  mkdir -p Build/android_1.1.48_device
  "$ADB" devices -l   # muss f030379a device zeigen
  "$ADB" connect 192.168.1.157:5555   # optional erneut kabellos versuchen
  "$ADB" -s f030379a shell dumpsys package de.wiesbadensurvivors.ws2 \
    | grep -E 'versionName|versionCode|primaryCpuAbi' \
    | tee Build/android_1.1.48_device/version.txt
  # Erwartet: versionName=1.1.48, versionCode=65, primaryCpuAbi=arm64-v8a
  # Falls noch 1.1.46: "$ADB" -s f030379a install -r Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk

  python Tools/check_android_arm64_device.py \
    --apk Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk \
    --json Build/android_1.1.48_device/android-arm64-acceptance.json \
    --logcat-out Build/android_1.1.48_device/acceptance-logcat.txt
  # Exit 0 + ANDROID_ARM64_ACCEPTANCE_OK nur bei Version 1.1.48/65, ABI arm64-v8a,
  # installiertem APK-Hash 861a92a1...8ce6, Status: ok, 15 s stabilem Vordergrund
  # und keinem FATAL EXCEPTION/ANR im Fenster; sonst Exit 1 mit differenziertem Urteil.

  # Zusatzbelege nach dem Lauf (App bleibt im Vordergrund):
  "$ADB" -s f030379a shell 'dumpsys activity activities | grep -E "topResumedActivity|mResumedActivity"' \
    | tee Build/android_1.1.48_device/activity.txt
  "$ADB" -s f030379a exec-out screencap -p > Build/android_1.1.48_device/title.png
  grep -E 'FATAL EXCEPTION|ANR in|WS2 PERF|LAN |UPL Init' \
    Build/android_1.1.48_device/acceptance-logcat.txt > Build/android_1.1.48_device/logcat_filtered.txt
  ```

- **Verbleibende manuelle Sichtprüfung auf dem Telefon:** Nach dem Start
  `EINZELSPIELER` antippen und `"$ADB" -s f030379a exec-out screencap -p >
  Build/android_1.1.48_device/solo.png` ausführen. Prüfen: Kopf
  `EINZELSPIELER`, Untertitel `FIGUR UND ARENA WÄHLEN`, kein `Team-Bonus`,
  keine lange Host-/Relay-/LAN-Anleitung; Arena-Knopf wechselt z. B.
  `NEROBERG-ARENA` → `KURPARK` → `INNENSTADT`; `PARTIE STARTEN` ist ohne
  langes Scrollen erreichbar (`solo_arena.png`). `PARTIE STARTEN` antippen,
  in Welle 1 prüfen: `ERSTE SCHRITTE` zeigt `BEWEGUNG · Stick / Steuerkreuz`
  (nicht `WASD`), Touch-Joystick und Aktionsknöpfe reagieren, Gegner/HUD sind
  sichtbar (`wave1.png`); Pause/Resume und Home-Rückkehr ohne Neustart oder
  schwarzes Bild (`resume.png`). Danach wie oben Logcat sichern und
  `WAVE 1 start` prüfen. Die vollständige Liste (10-Minuten-Lauf, LAN mit
  Windows-Host, In-App-Update, Audio/Barrierefreiheit) steht im
  [Evidenzdokument](Docs/evidence/android-device-20261219/INDEX.md).

## Tag-Release-Workflow auf UE 5.9 umgestellt (19. Dezember 2026)

- `.github/workflows/windows-release.yml` nutzt das Runner-Label
  `unreal-5.9`, sucht die Engine in `UE_ROOT`, `ProgramFiles`,
  `C:\Program Files\Epic Games\UE_5.9` und `D:\Epic-Unreal\UE_5.9`, prüft
  `Engine/Build/Build.version` auf 5.9 und meldet fehlende UE-5.9-Installationen
  klar. Der Draft-first-Publish-Schritt (`release_all.py --skip-build --skip-sim`)
  und seine Prüfungen bleiben unverändert.
- `Tools/release_build.py` nutzt ohne `UE_ROOT` den UE-5.9-Standardpfad;
  `Tools/check_release_workflow.py` erzwingt Label, Locator und 5.9-Prüfung und
  lehnt `unreal-5.8`/`UE_5.8` im Release-Workflow ab. `Tools/test_release_flow.py`
  prüft den UE-5.9-Fallback. `.github/actionlint.yaml` führt nur noch
  `unreal-5.9` und `gpu`.
- Preflight und Tests laufen lokal grün; ein echter GitHub-Actions-Lauf auf
  einem registrierten `unreal-5.9`-Runner ist weiterhin nicht live belegt.

## Release-Pfad gehärtet (19. Dezember 2026)

- `.github/workflows/windows-release.yml` veröffentlicht nicht mehr direkt
  per `softprops/action-gh-release`, sondern baut Windows und Android und ruft
  danach `Tools/release_all.py --version $env:VERSION --skip-build --skip-sim
  --android-out Dist/Android-<version>` mit `GH_TOKEN` auf. Kein Workflow
  enthält mehr einen direkten Veröffentlichungsbefehl.
- `Tools/release_all.py` legt alle Assets zuerst in einem Draft-Release ab
  (Windows-ZIP, Sidecars, Debug-Symbole, Engine-Extras, versionierte APK,
  QR-Alias, `SHA256SUMS.txt`, optionales Delta). Die Draft-Prüfung lädt nun
  auch die Prüfsummendateien über den authentifizierten Asset-Endpunkt,
  vergleicht Größe und SHA-256 aller Assets, prüft die APK mit `apksigner`
  (v2, Paket, Version, ABI) und veröffentlicht erst danach mit `--latest`
  und anschließender `releases/latest`-Kontrolle. Fehler lassen das Release
  Draft; bestehende öffentliche Releases werden nur geprüft und nie mutiert.
- `Tools/check_release_workflow.py` dry-runt den Draft→Prüfung→Publish-Pfad
  mit synthetischen Assets (Erfolg, korrupte Prüfsumme, unvollständiges
  öffentliches Release) und scannt alle Workflows auf verbotene direkte
  Veröffentlichungen. `Tools/test_release_flow.py` deckt Draft-Prüfung,
  APK-Signatur, Asset-Download, Latest-Prüfung und öffentliche Unveränderlichkeit
  ab. Kein neues Release/Tag angelegt; kein Workflow-Lauf auf GitHub.
- Nachprüfung auf dem committeten Stand: `publish_release()` verlangt selbst
  alle erwarteten Assets und führt vor jedem `gh release edit --draft=false
  --latest` die vollständige Draft-Prüfung aus; erst danach prüft es die
  öffentliche Sicht und `releases/latest`. Der Workflow-Checkout nutzt
  `persist-credentials: false`, und der Preflight scannt alle verfolgten
  Skripte auf direkte Release-Schreibbefehle sowie im Dry-Run jedes fehlende
  Pflicht-Asset und einen Signaturfehler.
- Die frühere offene CI-Umstellung von `unreal-5.8`/`UE_5.8` auf UE 5.9 ist
  inzwischen erfolgt (siehe oberen Abschnitt und `Docs/BUILD-UE59.md`).

## Release 1.1.47 (18. Dezember 2026)

Version 1.1.47 setzt die voll implementierbaren P1-Punkte aus
[Docs/Naechste-Schritte-20261218.md](Docs/Naechste-Schritte-20261218.md) um:
Audio (vollständige Sound-/Musikabdeckung und Lautstärkeregelung),
Barrierefreiheit (Hochkontrast, Textskalierung, Beschriftungen, Touch-Ziele)
sowie die ohne zweites Gerät prüfbare LAN-Beitritts-UX. Die geräteabhängigen
Punkte (LAN mit zwei echten Geräten, Leistung/Thermik, In-App-Update am Gerät,
hörbare Abnahme, Sichtprüfung am Telefon) bleiben ausdrücklich offen. Details:
[Docs/Release-1.1.47.md](Docs/Release-1.1.47.md),
[Release-Notizen 1.1.47](Docs/Release/v1.1.47/NOTIZEN.md),
[Belege 1.1.47](Docs/Release/v1.1.47/evidence/INDEX.md).

- **Version:** `ProjectVersion=1.1.47` / `Tag=v1.1.47`,
  `VersionDisplayName=1.1.47` / `StoreVersion=64`, Eintrag `1.1.47` in
  `WS2WhatsNew.cpp`. Keine neuen Binär-Assets; Waffen, Gegner und
  Wellenkurven unverändert.
- **Audio:** `ESfx::PerfectEvade` hat wieder Klangerzeugung im modernen Mixer
  (3 Varianten, Peak 0,56). Nach Sieg/Niederlage läuft im Ergebnisbildschirm
  `Hauptmenue_Abend_ueber_Wiesbaden` statt Stille (`ERecordedContext::Result`,
  `TickRecordedMusic`); neue Tests `WS2.Audio.FullCoverage` (74 SFX, 6
  Menütöne), `WS2.Audio.VolumeMix` (Mix, Clamping, Persistenz, Musik-Schalter)
  und `WS2.Audio.RecordedMusicAssets` (7 Musikdateien). Lautstärkeregler
  speichern sofort, haben Prozent-Beschriftungen und spielen beim Musik-Regler
  eine Vorschau mit `MusicGain()` über `WS2MenuAudio::PlayWithGain`.
- **Barrierefreiheit:** Unabhängiger persistierter Hochkontrast
  (`KONTRAST · HOCH`) in `WS2InterfaceStyle` für Panels, Karten, Schaltflächen,
  Rahmen und Textkonturen; Sehhilfe-Modus aktiviert ihn automatisch.
  `ResetPreferences()` und `WS2VideoOptions::ResetAll` setzen alle
  Lesbarkeitsoptionen zurück. Zugängliche Beschriftungen für Musik-Schalter,
  Bewegungseffekt, Figuren-/Host-/LAN-Schaltflächen; Touch-Felder bleiben
  selbst bei 85 % über 48 logischen Pixeln (Shop >64).
- **LAN-UX:** `WS2LanLobbyRules.h` ergänzt `TrimJoinInput`,
  `FormatLanHostLabel`, `FormatLanHostAccessibleLabel`,
  `FormatLanHostHeading`, `LanSearchButtonLabel`, `FormatLocalLanHint`.
  Host-Zeilen zeigen Arena-Anzeigenamen und Live-Zähler, der Suchknopf zeigt
  `SUCHE LÄUFT …` und ist während der Suche gesperrt; leere Eingaben werden mit
  Meldung und Hinweiston abgefangen; eigener LAN-Zugang (Code + Adresse),
  Hinweistexte und größere Touch-Innenabstände stehen am Beitritt.
- **Tests/Build:** Editor-Build `PASS`; Automation `Automation RunTests WS2`
  → **161/161 `Success`**, 0 `Fail`, Exit 0 (`Build/automation_1.1.47.log`);
  Python **287 Tests OK** (`skipped=1`); `check_lobby_ui.py`
  `LOBBY_UI_CHECK_OK`; `check_touch_controls.py` OK; `weapon_balance --check`
  PASS 48 Waffen/240 Stufen; `check_wave_balance.py` Exit 0;
  Brandmauer-/Progression-Check OK; `check_android_arm64_device.py`
  `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein ARM64-Gerät angeschlossen);
  `package_windows_release.py --version 1.1.47 --verify` PASS (33
  Manifestdateien); `--check-docs` `DOC_ARTIFACTS_OK`;
  `check_android_release.py --version 1.1.47` `ANDROID_ARTIFACT_OK`;
  `check_release_workflow.py` Exit 0; `git diff --check` Exit 0.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.47
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.47
  --sim-work C:/WS2-Update-Sim-1.1.47 --zen-cache C:/WS2-Android-Zen-1.1.47
  --stop-after-sim` → Exit 0, Shipping/Editor/BuildCookRun `PASS`,
  `PASS Android BuildCookRun`, `Android package verified`, Delta 1.1.46 →
  1.1.47 `PASS` (8 geändert, 0 entfernt, 452,9 MiB), Update-Simulation
  1.1.46 → 1.1.47 `PASS`, `RELEASE_ALL_LOCAL_OK local steps passed for
  v1.1.47 (not published)` (`Build/release_all_1.1.47.log`).
- **Android/Gerät:** Die 1.1.47-APK (`323.178.899` Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`,
  Versionscode 64) wurde gebaut und signiert (v2) geprüft; ein neuer
  Geräte- oder Sichtprüfungslauf war wegen fehlendem ARM64-Telefon nicht
  möglich. Offen und geräteabhängig: LAN mit zwei echten Geräten,
  Leistung/Thermik am Telefon, In-App-Update am Gerät, hörbare
  Audio-/Barrierefreiheitsabnahme und Sichtprüfung am Telefon.
- **Veröffentlicht:** Am 19. Dezember 2026 über `Tools/release_all.py
  --version 1.1.47 --android-out Dist/Android-1.1.47 --skip-build
  --skip-package --skip-sim` als Draft angelegt, mit acht Assets hochgeladen
  (nach QR-Nachtrag neun), per GitHub-API gegen Größe und SHA-256 geprüft
  und öffentlich geschaltet (`publishedAt` 2026-12-19T01:33:30Z = 02:33:30 MEZ,
  `isDraft=false`,
  `isPrerelease=false`, GitHub „Latest“; `releases/latest` liefert `v1.1.47`);
  `--verify-only` bestätigte `RELEASE_ALL_OK verified published release
  v1.1.47`. Neun Assets (acht ursprünglich plus stabiler QR-Alias
  `WiesbadenSurvivors2-Android-arm64.apk`, 323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`):
  Windows-x64-ZIP (479.370.428 Bytes), Windows-Sidecar
  (109), Android-ARM64-APK (323.178.899), Android-Sidecar (111), Debug-Symbole
  (75.706.674), Engine-Extras (21.828.121), `SHA256SUMS.txt` (220) und Delta
  1.1.46 → 1.1.47 (474.898.240 Bytes). Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.47.
  Logs: `Build/release_all_1.1.47_publish.log` und
  `Build/release_all_1.1.47_verify.log`; Belege:
  [Docs/Release/v1.1.47/evidence/INDEX.md](Docs/Release/v1.1.47/evidence/INDEX.md).

- **QR-Code-Nachtrag (19. Dezember 2026):** Der QR-Code im Windows-Titelmenü
  und der Teilen-Link zeigen auf das feste Alias-Asset
  `WiesbadenSurvivors2-Android-arm64.apk` unter `releases/latest/download/`;
  dieses Alias fehlte im Release v1.1.47 (HTTP 404). `Tools/release_all.py`
  führt den Alias jetzt als Pflicht-Asset mit Digest-Gleichheit zur
  versionierten APK; `Tools/test_release_flow.py` prüft Aufnahme und
  Fehlerfälle. Das Alias-Asset wurde dem Release v1.1.47 hinzugefügt
  (323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`).
  Anonymer Download über die QR-URL: HTTP 200 und identische Prüfsumme;
  `release_all.py --version 1.1.47 --android-out Dist/Android-1.1.47
  --verify-only` → `RELEASE_ALL_OK verified published release v1.1.47`
  (neun Assets), `releases/latest` bleibt `v1.1.47`. **Decode-Beweis:**
  `Tools/test_android_download_qr.py` zeichnet die Matrix aus
  `WS2AndroidDownloadQr.h` wie `SWS2AndroidDownloadQr::OnPaint` (Module 2, 3,
  6), dekodiert sie mit `zxing-cpp 3.2.2` exakt zur Alias-URL, prüft die
  Nutzung derselben Konstante in `WS2Share.cpp` und ist im Python-Tests-Workflow
  samt `pillow`/`qrcode`/`zxing-cpp` verankert (Skips ohne Decoder). Live-Lauf
  `WS2_QR_LIVE_CHECK=1`: `QR_LIVE_OK http=200 bytes=323178899
  sha256=29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`;
  Gesamtsuite 292 Tests OK (`skipped=2`). Beweisbild:
  [qr_alias_render.png](Docs/Release/v1.1.47/evidence/qr_alias_render.png).
  Die Kamera-Sichtprüfung des QR-Codes auf einem entsperrten Telefon bleibt
  offen.

## Release 1.1.46 (18. Dezember 2026)

Version 1.1.46 setzt die höchstpriorisierten Punkte aus dem Projekt-Ranking
[Docs/Naechste-Schritte-20261218.md](Docs/Naechste-Schritte-20261218.md) um:
aufgeräumter Solo-Einstieg ohne Koop-/Netzwerktexte und ohne Team-Bonus,
Arena-Auswahl für alle freigeschalteten Arenen sowie Touch-Hinweis
`Stick / Steuerkreuz` statt `WASD`. Details:
[Docs/Release-1.1.46.md](Docs/Release-1.1.46.md),
[Release-Notizen 1.1.46](Docs/Release/v1.1.46/NOTIZEN.md),
[Android-Geräteprüfung](Docs/Android-Geraetepruefung-1.1.46.md).

- **Version:** `ProjectVersion=1.1.46` / `Tag=v1.1.46`,
  `VersionDisplayName=1.1.46` / `StoreVersion=63`, Eintrag `1.1.46` in
  `WS2WhatsNew.cpp`. Keine neuen Binär-Assets; `Content/Data/arenas.json`
  unverändert (7 Arenen, Freischaltstufen 1–4).
- **Solo:** `ShowPartyMenu` zeigt `EINZELSPIELER` / `FIGUR UND ARENA WÄHLEN`,
  blendet `Team-Bonus` aus und ersetzt die Host-/Relay-/LAN-Anleitung durch
  Rekord plus Arena-Hinweis. Touch-Abstände kompakter (Untertitel 12,
  Panel 42×30, Kopf 46).
- **Arena:** `WS2ArenaProgression::CollectUnlockedArenas` und
  `NextArenaIndex`; die Arena-Zeile ist ein `SWS2FocusButton`, der durch alle
  freigeschalteten Arenen zykelt (bei einer Arena deaktiviert). Empfohlene
  Arena bleibt Startindex; Brandmauer bleibt Innenstadt.
- **Touch-Hinweis:** `WS2Hud::OnboardingHintText` nutzt bei `bMobileLayout`
  fest `Stick / Steuerkreuz`; Desktop bleibt `WASD`.
- **Tests/Build:** Editor-Build `PASS`; Automation `Automation RunTests WS2`
  → **158/158 `Success`**, 0 `Fail`, Exit 0 (`Build/automation_1.1.46.log`),
  inkl. neuem `WS2.UI.Lobby.ArenaSelection`; Python **283 Tests OK**
  (`skipped=1`); `weapon_balance --check` PASS 48 Waffen/240 Stufen;
  `check_wave_balance.py` Exit 0; Brandmauer-/Progression-Check OK;
  `check_android_arm64_device.py` `ANDROID_ARM64_ACCEPTANCE_OK`;
  `package_windows_release.py --version 1.1.46 --verify` PASS (33
  Manifestdateien); `--check-docs` `DOC_ARTIFACTS_OK`;
  `check_android_release.py --version 1.1.46` `ANDROID_ARTIFACT_OK`;
  `git diff --check` Exit 0.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.46
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.46
  --sim-work C:/WS2-Update-Sim-1.1.46 --zen-cache C:/WS2-Android-Zen-1.1.46
  --stop-after-sim` → Exit 0, Shipping/Editor/BuildCookRun `PASS`,
  `PASS Android BuildCookRun`, `Android package verified`, Delta 1.1.45 →
  1.1.46 `PASS` (8 geändert, 0 entfernt, 452,9 MiB), Update-Simulation
  `PASS`, `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.46 (not published)`
  (`Build/release_all_1.1.46.log`).
- **Gerät:** Auf `24117RK2CG` (Android 17, API 37, arm64-v8a) wurde 1.1.45
  mit den drei UX-Befunden gesichtet (Screenshots in
  [Docs/evidence/android-device-20261218/INDEX.md](Docs/evidence/android-device-20261218/INDEX.md)).
  1.1.46 (`323.169.179` Bytes, SHA-256
  `AE45EA0BEA916109E3E24A1F22045F4C7063E4BA8001EA6DE9B6449DF6EB0757`,
  `versionCode=63`) wurde per `adb install -r` darüber installiert
  (`lastUpdateTime=2026-12-19 00:48:49`, Daten erhalten), startete mit
  `Status: ok`, lief als PID 32754 im Vordergrund mit AdrenoGLES-Initialisierung
  und ohne `FATAL`/`ANR` im Logcat. Die Sichtprüfung der 1.1.46-Menüs war wegen
  aktivem Sperrbildschirm nicht möglich; kein PIN umgangen. Offen bleiben
  Sichtprüfung am Gerät, LAN mit zwei echten Geräten, Geräteleistung/Thermik,
  Audio, Barrierefreiheit und In-App-Update am Gerät.
- **Veröffentlicht:** Am 18. Dezember 2026 über `Tools/release_all.py
  --version 1.1.46 --android-out Dist/Android-1.1.46 --skip-build
  --skip-package --skip-sim` als Draft angelegt, mit acht Assets hochgeladen,
  per GitHub-API gegen Größe und SHA-256 geprüft und öffentlich geschaltet
  (`publishedAt` 2026-12-19T00:16:08Z = 01:16:08 MEZ, `isDraft=false`,
  `isPrerelease=false`, GitHub „Latest“); `--verify-only` bestätigte
  `RELEASE_ALL_OK verified published release v1.1.46`. Acht Assets:
  Windows-x64-ZIP (479.367.203 Bytes), Windows-Sidecar (109), Android-ARM64-APK
  (323.169.179), Android-Sidecar (111), Debug-Symbole (75.572.330),
  Engine-Extras (21.828.121), `SHA256SUMS.txt` (220) und Delta 1.1.45 →
  1.1.46 (474.895.019 Bytes). Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.46.
  Logs: `Build/release_all_1.1.46_publish.log` und
  `Build/release_all_1.1.46_verify.log`; Belege:
  [Docs/Release/v1.1.46/evidence/INDEX.md](Docs/Release/v1.1.46/evidence/INDEX.md).
  Tag `v1.1.46` zeigt auf Commit
  `b62886d344a5d486508335ea7844882db6eac7fa`; Tag `v1.1.45` bleibt auf
  `5e7672c1a6a593af3cbe2e81d56da01b859a2070`.

## Relay-Server live geprüft (18. Dezember 2026)

Der Windows-Relay-Server (`Tools/ws2_relay_server.py`) wurde auf dem echten
Windows-PC live geprüft und um vier dabei gefundene Fehler bereinigt. Keine
Änderung an Spielcode oder 1.1.45-Paketen; Windows-ZIP und Android-APK haben
weiterhin Größe/SHA-256 wie in der 1.1.45-Doku. Kein Push.

- **Firewall live:** Die fehlende Regel `WS2 Relay Server UDP 7780` wurde per
  UAC angelegt (`status=added_elevated`), danach `Enabled=True Direction=Inbound
  Action=Allow Profile=Any Protocol=UDP LocalPort=7780 LocalAddress=Any`.
  Telefon im WLAN (`192.168.1.157`) → PC `192.168.1.100:7780`: `WS2REG ABC234`
  → `WS2REG-OK ABC234`; Server-Log `[HOST] Raum ABC234 registriert von
  192.168.1.157:38016`.
- **UPnP live:** Starlink-Router (`192.168.1.1`, HTTP-Titel `Starlink`) ohne
  UPnP-IGD; SSDP-M-SEARCH an Multicast/`192.168.1.1:1900`/`:49152` → 0
  Antworten; Server meldet `Kein UPnP-Internetgateway gefunden.` Echte
  UPnP-Portfreigabe daher auf diesem Anschluss nicht möglich (Mapping bleibt
  per Mock getestet).
- **Öffentliche IPv4 live:** `145.224.83.97` per HTTPS-Echo und im Server
  erkannt; direkter UDP-Test vom Telefon im Mobilfunk (`10.33.2.46`, WLAN aus)
  an `145.224.83.97:7780` blieb ohne Antwort (Starlink-CGNAT blockiert Inbound).
- **Host/Gast über zwei Netze:** Pinggy-UDP-Tunnel baute an diesem Abend nicht
  auf (`waiting for connection`); daher temporärer Pinggy-Free-TCP-Tunnel
  `qultg-2a0d-3344-520e-4610-fcff-3761-82fb-affd.run.pinggy-free.link:34727`
  plus lokaler TCP→UDP-Eingangsadapter auf 7780. Relay-Server mit
  `--public-host <host>:34727`; Host = echter `RelayHostProxy` + UDP-Echo auf
  dem PC; Gast = Telefon `f030379a` im Mobilfunk per `adb shell nc` (gesperrt,
  daher Protokollstrecke statt Spiel-UI). `WS2JOIN TRN234` → `WS2JOIN-OK`; zwei
  Nutzdatenpakete je Richtung (`guest_packets=3 host_packets=3` inkl. `QUIT`,
  74/89 Bytes) live in der Statusdatei; Link
  `ws2-relay://TRN234@…run.pinggy-free.link:34727` ohne doppelten Port.
- **Behobene Fehler:** (1) `_run_powershell_script` `UnicodeDecodeError` bei
  cp1252/`0x81` → `errors="replace"`; (2) `--public-host host:port` verdoppelte
  den Port (`host:port:port` in Link/Config/Status) → `parse_public_endpoint`/
  `format_endpoint`; (3) Statusdatei ließ Paket-/Bytezähler bis zum nächsten
  Raumereignis veraltet → Aktualisierung ca. 1×/s; (4) `parse_public_ip`
  verwirft jetzt CGNAT (`100.64.0.0/10`) und RFC1918.
- **Tests/EXE:** `test_ws2_relay_server.py` 31 Tests OK, `test_ws2_relay.py`
  4 Tests OK, Python-Gesamtsuite 283 Tests OK (`skipped=1`), `weapon_balance`
  PASS, `--check-docs` `DOC_ARTIFACTS_OK`, `git diff --check` Exit 0. EXE neu
  gebaut (10.206.530 Bytes): Smoke Exit 0, Loopback-Host/Gast-Proof Exit 0
  inkl. externem Port `relay.example.org:26950` und Live-Zählern vor dem
  Beenden. Belege: [Docs/evidence/relay-live-20261218/INDEX.md](Docs/evidence/relay-live-20261218/INDEX.md),
  Anleitung aktualisiert: [Docs/Relay-Server-Windows.md](Docs/Relay-Server-Windows.md).
- **Grenzen:** CGNAT/kein UPnP beim Starlink-Anschluss lässt sich nicht auf
  PC-Seite beheben; der Live-Zwei-Netz-Lauf nutzte temporären TCP-Tunnel +
  Adapter und die Relay-Protokollstrecke (Telefon gesperrt), nicht die
  Spiel-UI. Der frühere 1.1.44-Spiel-UI-Lauf über Mobilfunk/Pinggy bleibt in
  `Docs/evidence/remaining-points-20261218/final-e2e-r9/` belegt.

## Release 1.1.45 (18. Dezember 2026)

Version 1.1.45 setzt das priorisierte Tester-Feedback um: lesbarer Android-Shop,
synchrone Spawn-Vorankündigungen mit rund einer Sekunde Vorlauf, ausblendbare
Einsteiger-Tipps, HUD-Größe 80–140 %, leichtere Wellen 1–4 (16/24/32/40 Picks
statt 24/32/40/48) und die teilbare tägliche Herausforderung samt
Diagnose-Export mit echten Logzeilen. Details:
[Docs/Release-1.1.45.md](Docs/Release-1.1.45.md),
[Docs/Release/v1.1.45/NOTIZEN.md](Docs/Release/v1.1.45/NOTIZEN.md),
[Docs/Tester-Feedback-20261218.md](Docs/Tester-Feedback-20261218.md),
[Docs/evidence/tester-feedback-20261218/INDEX.md](Docs/evidence/tester-feedback-20261218/INDEX.md).
Der Stand ist seit 18. Dezember 2026 veröffentlicht (GitHub-Release 1.1.45); Tag `v1.1.44`
und `Dist/Release-1.1.44` blieben unverändert, keine neuen Binär-Assets.

- **Version:** `ProjectVersion=1.1.45` / `Tag=v1.1.45`,
  `VersionDisplayName=1.1.45` / `StoreVersion=62`, Eintrag `1.1.45` in
  `WS2WhatsNew.cpp`.
- **Umgesetzt:** mobiler Shop ohne Fusionsübersicht/Bauhilfe, kompakter und
  `ShopMobileWidth=1400` mit `StretchDirection Both` (Desktop bleibt
  `DownOnly`); Spawn-Vorlauf 1,10/0,42/0,85 s, 24 % größere Bodenflecken,
  kräftigeres HUD-Warnband, `ForceNetUpdate()`, keine Kamera-/
  Spielerabstand-Drops beim Fälligwerden, Catch-up-Gruppe bis zehn Gegner für
  die Schlussblöcke W16–19; „Tipp ausblenden“ mit
  `WS2.Interface/OnboardingHidden` und Option `EINSTEIGER-TIPPS · AN/AUS`;
  Option `HUD-GRÖSSE · 80–140 %` (`WS2.Interface/InterfaceScalePercent`,
  `HudFont`/`HudMetric`); `StandardRosterPicks` Basis W1–4 8 statt 16; Waffen
  unverändert.
- **Windows-Paket:** `Dist/WiesbadenSurvivors2-1.1.45.zip` (479.358.056 Bytes,
  SHA-256 `082106F3D8ADFA8899D20FFCCC0E992ABAF6F935DD9C8E5447F1060AE99B01F3`),
  Debug-Symbole 75.883.859 Bytes (SHA-256
  `8A1D30B41FB158DABA3C94EB02B070E607EC775B2B7FB8831A3C15410BD1C60A`),
  Engine-Extras 21.828.121 Bytes (SHA-256
  `757860CA710D2B51CF201465992E745091B2A59615C6B3F6F69DD5721D2183D0`),
  Sidecar `WiesbadenSurvivors2-1.1.45.sha256` 319 Bytes (SHA-256
  `CFB334298E21D5A1C7457811FAFE9393765C3CCD8650BE8CC619A9BF54C522EE`).
  `release_build.py --step all` → `PASS shipping`, `PASS editor`, `PASS
  buildcookrun`, `RELEASE_BUILD_OK steps=3`
  (`Build/release_all_1.1.45_build.log`); `package_windows_release.py
  --verify` bestanden (`PASS staged manifest files=33`,
  `Build/package_windows_1.1.45.log`, `Build/verify_windows_1.1.45.log`).
- **Android-ARM64-APK:** `WiesbadenSurvivors2-1.1.45-Android-arm64.apk`,
  SHA-256 `3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2`,
  323.169.651 Bytes, Versionscode 62, Paket
  `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36; Quelle
  `C:/WS2-Android-1.1.45/`, Spiegel `Dist/Android-1.1.45/` und
  `Dist/WiesbadenSurvivors2-1.1.45-Android-arm64.apk`.
  `PASS Android BuildCookRun`, `Android package verified`
  (`Build/package_android_1.1.45.log`).
- **Tests:** Automation `Automation RunTests WS2` → **157/157 `Success`**,
  0 `Fail`, Exit 0 (`Build/automation_feedback4.log`); Python `Ran 280 tests ...
  OK (skipped=1)`; `weapon_balance.py --check` → `PASS 48 weapons, 240
  tiers`; `package_windows_release.py --version 1.1.45 --check-docs` →
  `DOC_ARTIFACTS_OK`; `check_android_release.py --version 1.1.45` →
  `ANDROID_ARTIFACT_OK`; `git diff --check` Exit 0 (nur CRLF-Hinweise).
  Zusätzlich Editor-Build `PASS editor` (`Build/tester_feedback_editor_12.log`).
- **Gerenderte Proofs (WARP, Editor-Build):** Optionskarte Desktop/Touch
  `fails=0` (HUD-Größe 100 → 110 %, Tipps AN → AUS → AN, Diagnose-Export mit
  echten `[LOG]`-Zeilen); Onboarding Desktop/Mobil `PASS` (`hidden=1
  hintGone=1 closeGone=1`); Spawn-Sync `PASS` (`lead=1.001 count=4
  aliveAfter=4`, Plan `arrival=1.501`, Release `time=1.704`); mobiler Shop
  bei 1920×1080 gesichtet (Panel ~1400×1000 px); Daily-Share `PASS` (Datum
  2026-12-18, Seed 1323782819, Score 1.000.010, „Heute: 1.000.010 /
  Bestwert: 1.000.010“). Belege:
  [Docs/evidence/tester-feedback-20261218/INDEX.md](Docs/evidence/tester-feedback-20261218/INDEX.md).
- **Veröffentlicht:** Am 18. Dezember 2026 über `Tools/release_all.py --version
  1.1.45 --android-out Dist/Android-1.1.45 --skip-build --skip-package --skip-sim`
  als Draft angelegt, mit acht Assets hochgeladen, per GitHub-API gegen Größe und
  SHA-256 geprüft und öffentlich geschaltet (`publishedAt`
  2026-12-18T22:50:01Z = 23:50:01 MEZ, `isDraft=false`, `isPrerelease=false`,
  GitHub „Latest“); `--verify-only` bestätigte
  `RELEASE_ALL_OK verified published release v1.1.45`. Acht Assets: Windows-x64-ZIP
  (479.358.056 Bytes), Windows-Sidecar (109), Android-ARM64-APK (323.169.651),
  Android-Sidecar (111), Debug-Symbole (75.883.859), Engine-Extras (21.828.121),
  `SHA256SUMS.txt` (220) und Delta 1.1.44 → 1.1.45 (100.436.908 Bytes, SHA-256
  `B5BC057F93E2B512AEC1C1832AE357C2B5E24F5971E0F608A83FC1138EA331BA`).
  Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.45.
  Logs: `Build/release_all_1.1.45_publish.log` und
  `Build/release_all_1.1.45_verify.log`; Belege:
  [Docs/Release/v1.1.45/evidence/INDEX.md](Docs/Release/v1.1.45/evidence/INDEX.md).
  Tag `v1.1.45` zeigt auf Commit `5e7672c1a6a593af3cbe2e81d56da01b859a2070`
  (Release-Notizen); dieser Doku-Nachtrag verschiebt den Tag nicht.
- **Grenzen:** kein physischer Android-Gerätetest, kein LAN-Lauf mit zwei
  realen Geräten, Proofs nur per WARP (~2 fps); `check_wave_balance.py` ist
  an die 1.1.45-Balance angepasst (Pins 37/56/76, Boss-off-W20 905,
  Hordenpuls-Schwelle 0,75 s) und endet mit Exit 0.
  Die 1.1.45-Pakete und ihre Hashes blieben durch die reine Prüfwerkszeug-
  Anpassung unverändert.

## Release 1.1.44 (18. Dezember 2026)

Version 1.1.44 baut auf dem veröffentlichten 1.1.43 auf und bringt
Endlosmodus und tägliche Herausforderung, Boss-Telegramme, datengetriebene
Boss-Fähigkeiten mit sichtbarem Schild, Internet-Koop per Relay-Link samt
Windows-Relay-Server sowie die restlichen Komfort-, Schutz- und
Übersichtspunkte. Details: [Docs/Release-1.1.44.md](Docs/Release-1.1.44.md),
[Docs/Release/v1.1.44/NOTIZEN.md](Docs/Release/v1.1.44/NOTIZEN.md),
[Docs/Release/v1.1.44/evidence/INDEX.md](Docs/Release/v1.1.44/evidence/INDEX.md).
Tag `v1.1.43`, `Dist/Release-1.1.43` und die veröffentlichten 1.1.43-Pakete
blieben unverändert; keine neuen Binär-Assets.

- **Version:** `ProjectVersion=1.1.44` / `Tag=v1.1.44`,
  `VersionDisplayName=1.1.44` / `StoreVersion=61`, Eintrag `1.1.44` in
  `WS2WhatsNew.cpp`.
- **Umgesetzt:** Endlos/Täglich (`WS2RunModes.h`, Run-State/GameMode/Controller),
  Boss-Telegramme, gebündelte Schadenszahlen und Offscreen-Pfeile; 24
  Bossphasen-Fähigkeiten (`bulwark`/`mend`/`blink`/`rally`) mit replizierten
  HUD-/Schildfeldern, Bosskarte, einzeiligem Toast und Schildring/Puls/Bruch
  (`WS2BossAbilities.h`, `WS2BossShieldVisual.h`); Relay-Transport, Lobby-
  und Optionsfelder für Internet-Koop (`WS2NetRelay.h`, `WS2RelayTransport`,
  `UWS2RelaySubsystem`) und Windows-Relay-Server (`Tools/ws2_relay_server.py`,
  `Tools/WS2_Relay_Server.cmd`, Anleitung `Docs/Relay-Server-Windows.md`);
  Diagnose, Meisterschaft/Bedrohungsstufen, Backups/Export/Import mit
  Threat-Sync, Shop-Hilfe, Lobby-Kick, Touch-Komfort, Arena-Ereignisse,
  Layout-Screenshot-Test und CI.
- **Gebaut:** Shipping, Editor und BuildCookRun `PASS`; Windows-Paket
  `--verify` bestanden (`33` Dateien im Staged-Manifest); Android
  `Android package verified`; Delta 1.1.43 → 1.1.44 (8 geändert, 0 entfernt,
  97,2 MiB); Update-Simulation 1.1.43 → 1.1.44 bestanden;
  `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.44 (not published)`
  (`Build/release_all_1.1.44_local.log`).
- **Windows-Paket:** `Dist/WiesbadenSurvivors2-1.1.44.zip` (479.329.333 Bytes,
  SHA-256 `913D2671F360B9BC44DAB3D43C4C642CA334F201165B9AA813C0815E7274EAAA`),
  Debug-Symbole (75.445.491 Bytes, SHA-256
  `ED5A0EBBF1A86882E937472854A1D61E66A783D8A75D89EBF9C005094633A9F6`),
  Engine-Extras (21.828.121 Bytes, SHA-256
  `EC82CD6BB4D97D949B8B752C9FE360F1BEC175884202E9E21DBBEC71B6511815`),
  Outer-Sidecar 319 Bytes (SHA-256
  `502B73EC7E54A126F28FBEF7A985EE54AF6627FCB681EB173B506427C33412B4`).
- **Android-ARM64-APK:** `WiesbadenSurvivors2-1.1.44-Android-arm64.apk`
  (323.127.535 Bytes, SHA-256
  `2197ECE29D47E9CCF99C3AF5AE36BB718A3438217BE37C277C70894BA960D665`,
  Versionscode 61, Paket `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36);
  Quelle `C:/WS2-Android-1.1.44/WiesbadenSurvivors2-Android-arm64.apk`, Spiegel
  `Dist/Android-1.1.44/` und `Dist/WiesbadenSurvivors2-1.1.44-Android-arm64.apk`.
  Startet im x86_64-Emulator bis `GameActivity` (Logcat: `libUnreal.so`,
  `SupportsVulkan=true`; Android-Vollbildhinweis als Screenshot). Der headless
  Emulator lieferte wegen eines GPU-/Screenshot-Hängers kein Gameplay-PNG;
  kein Test auf einem realen ARM64-Telefon.
- **Tests:** Automation `Automation RunTests WS2` → **156/156 `Success`**,
  0 `Fail`, Exit 0 (`Build/automation_1.1.44.log`); Python `Ran 280 tests ...
  OK (skipped=1)`; `weapon_balance.py --check` → `PASS 48 weapons, 240
  tiers`; `package_windows_release.py --version 1.1.44 --check-docs` →
  `DOC_ARTIFACTS_OK`; `check_android_release.py --version 1.1.44` →
  `ANDROID_ARTIFACT_OK`; `git diff --check` Exit 0 (nur CRLF-Hinweise).
- **Shipping-Proofs 1.1.44 (1280×720):** Titel `Version 1.1.44`, `TITLE PROOF
  DONE fails=0`; „Was ist neu“ `WHATSNEW PROOF DONE fails=0`
  (`elapsed=19.5 solo=1 result=PASS`); Boss-HUD/Schild ACTIVE/PULSE/END `PASS`,
  `BOSS ABILITY PROOF RESULT result=PASS fails=0`; Aufnahmen und Traces unter
  `Docs/Release/v1.1.44/evidence/shipping/` und `traces/shipping_*.txt`.
  Weitere gerenderte Belege und Messungen: Boss-HUD/Schild, Optionskarte
  Desktop/Touch, Shop, LAN-Kick (`before=2 after=1 result=PASS`), Gerätewechsel
  (`threat=1 appliedThreat=1`, `ThreatTier=1`), Hardware-Benchmark RTX 5070
  (alle Stufen `meetsTarget=1`, Empfehlung `EPISCH`), Audio (106 Trigger),
  QR `2ZR0-000H-WRAP`, Layout-Test; Links in
  [Docs/Release/v1.1.44/evidence/INDEX.md](Docs/Release/v1.1.44/evidence/INDEX.md).
- **Veröffentlicht:** Am 18. Dezember 2026 über `Tools/release_all.py`
  veröffentlicht (`publishedAt` 2026-12-18T20:14:56Z = 21:14:56 MEZ,
  `isDraft=false`, `isPrerelease=false`, GitHub „Latest“, acht Assets) und mit
  `--verify-only` bestätigt (`RELEASE_ALL_OK verified published release
  v1.1.44`); Logs `Build/release_all_1.1.44_publish_retry.log` und
  `Build/release_all_1.1.44_verify.log`. Der erste Upload-Versuch scheiterte
  bei der Android-APK an einem DNS-Fehler (`uploads.github.com`); die
  Wiederaufnahme mit `--skip-build --skip-package --skip-sim` lud die
  fehlenden Assets nach und veröffentlichte den Draft. Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.44.
  Tag `v1.1.44` zeigt auf Commit `81d6469ec641475a9cbd4d2dbec7b6d2586f039b`
  (Release-Doku, Evidence-Index und Traces); dieser Nachtrag verschiebt den
  Tag nicht.
- **Grenzen:** Internet-Koop live über temporären Tunnel/öffentlichen
  UDP-Endpunkt belegt, kein dauerhaft gehosteter Relay; Firewall/UPnP des
  Windows-Servers per Mocks/Unit-Tests belegt; WARP-Proofs ohne physischen
  Touch-/Geräte-Fingertest.

## Abschluss: Restliche Verbesserungspunkte geschlossen (18. Dezember 2026)

Alle Punkte 1–11 aus `Docs/Remaining-Points-20261218.md` sind umgesetzt und
geprüft; die Liste enthält keine offenen Punkte mehr. Keine Änderung an Tag
`v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen; keine neuen
Binär-Assets. Belege: [Docs/evidence/remaining-points-closure-20261218/INDEX.md](Docs/evidence/remaining-points-closure-20261218/INDEX.md).

- **Boss-HUD und Schildfeedback (Punkt 4):** `BossAbilityName`,
  `BossAbilityEffect` und `BossShieldPct` werden repliziert; die Bosskarte
  zeigt dauerhaft `FÄHIGKEIT · <Name>` mit Schild-Prozent und Wirkungszeile,
  bei Phasenstart/Auslösung erscheint ein einzeiliger Toast (`NEUE PHASE ·
  SCHILDWALL — Schild absorbiert · Puls +6 %` bzw. `SCHILDWALL — Schild
  absorbiert · Puls +6 %`; `AutoWrapText(false)` + `WrapTextAt`, weil
  Auto-Wrap im WARP-Proof das letzte `%` in eine zweite Zeile schob). Der
  neue Zustandsautomat `WS2BossShieldVisual.h` zeichnet den Schild mit den
  vorhandenen Instanced-Cube/Sphere-Effektstilen als Ring (Füllung nach
  Prozent, Puls bei Auslösung, Bruch-Sparks); `ShieldPct`,
  `ShieldPulseSerial`, `ShieldBreakSerial` laufen über `FWS2NetEnemy` an Host
  und Client. Proof `-ws2proof=bossability` (WARP 1280×720): ACTIVE/PULSE/END
  `PASS`, `fails=0`; Automation `WS2.Combat.Boss.AbilityPresentation` grün.
- **Optionskarte, Shop, Touch (Punkte 5, 7, 8):** Desktop- und Touch-Proof
  `OPTIONS PROOF DONE mode=desktop|touch fails=0`; `BEDROHUNGSSTUFE`,
  `SPIELSTAND` und die neuen Touch-Zeilen (`Touch-Profil`, `Vibration`,
  `Steuerkreuz verschieben`, `Tastenfeld verschieben`) sind mit `inside=1`
  gesichtet, Klick auf `Linkshänder` wechselt das Ein-Hand-Profil. Shop-Shot
  `shop/shop_merchant.png` zeigt Händlerladen, `DEIN BUILD`, `BUILD-TIPP`,
  Fusionsübersicht. Android-1.1.43-APK (`de.wiesbadensurvivors.ws2`) startet
  im Emulator bis `GameActivity` (Logcat: `libUnreal.so` geladen,
  `SupportsVulkan=true`; Screenshot des Android-Vollbildhinweises). Der
  headless Emulator lieferte wegen eines GPU-/Screenshot-Hängers kein
  Gameplay-PNG; Touch-Bedienung ist über den Touch-UI-Proof belegt.
- **Gerätewechsel (Punkt 9):** Zwei isolierte `-UserDir` (`deviceA`/`deviceB`)
  mit echtem Sieg-Proof, Export und Import: `bestWave=20 bestKills=7 runs=1
  totalKills=7 arena=kurpark masteryXp=157 medals=2 threat=1 appliedThreat=1`,
  `[WS2.Game] ThreatTier=1` auf `deviceB`. Dafür schreibt `CommitProfile`
  `SelectedThreatTier` ins Profil und der Import übernimmt die Stufe in
  `GameUserSettings.ini`; der bestehende BackupAndTransfer-Test deckt
  Mastery/Medaillen/Threat zusätzlich ab.
- **LAN-Kick (Punkt 10):** Zwei-Prozess-Loopback (WARP-Host 1280×720,
  NullRHI-Gast): `LAN PROOF TWO PLAYERS players=2 result=PASS`, Klick
  `ENTFERNEN`, `LAN LOBBY kick slot=1 ok=1`, `LAN KICK PROOF before=2 after=1
  result=PASS`, Gast `Connection failed; returning to Entry`; Screenshots
  zeigen Wartelobby mit 2/4 Spielern, QR (`2ZR0-000H-WRAP`, per `zxingcpp`
  dekodiert), Einstellungsblock und danach 1/4 Spieler.
- **Hardware, Audio (Punkt 1):** Benchmark auf `NVIDIA GeForce RTX 5070
  Laptop GPU` (1920×1080, 220 Gegner, 4 Stufen × 8 s): 195,69 / 184,18 /
  137,33 / 111,89 avg FPS, p95 6,33 / 6,77 / 13,21 / 15,42 ms, alle
  `meetsTarget=1`, Empfehlung `EPISCH`, GPU 45,91 → 50,94 °C;
  `benchmark.json` nennt die RTX 5070. Audio-Lauf mit realem Gerät (MG248,
  4 Ausgabegeräte): 106 `AUDIO TRIGGER`, alle `channelOpen=1`,
  `audioDevice=1`, `soundEnabled=1`.
- **Layoutprüfung/CI (Punkt 11):** `Tools/test_layout_screenshots.py` (6 Tests)
  prüft 1280×720-Screenshots auf Format/Nicht-Leere, pixelweise
  Schildring-Änderungen ACTIVE/PULSE/END, `inside=1`/`textInside=1` in den
  UI-Logs und die Grenzen in `layout/hud_layout.txt`. Workflow
  `.github/workflows/python-tests.yml` installiert Pillow, läuft auch auf
  `ws2/**` und führt das Modul aus.
- **Abschlussprüfungen:** Editor-Build `PASS editor`, `RELEASE_BUILD_OK`,
  Exit 0; Automation `Automation RunTests WS2` → **156/156 `Success`**, 0
  `Fail`, Exit 0; Python `Ran 280 tests ... OK (skipped=1)`;
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `package_windows_release.py --version 1.1.43 --check-docs` →
  `DOC_ARTIFACTS_OK`; `git diff --check` Exit 0 (nur CRLF-Hinweise).

## Bossphasen-Fähigkeiten für mehr Gegner-Vielfalt (18. Dezember 2026)

Punkt 4 (`Docs/Remaining-Points-20261218.md`) ist über Ereignisse, Wellenmuster
und Elite-Affixe hinaus um datengetriebene Bossphasen-Fähigkeiten erweitert.
Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43`, veröffentlichten
Paketen oder bestehenden Gegnerwerten; keine neuen Binär-Assets.

- **Daten:** `Content/Data/bosses.json` hat für alle 24 Phasen das Feld
  `ability`; je Boss 3 unterschiedliche Fähigkeiten, alle 4 Mechaniken
  vertreten: `bulwark` (Startschild 16/18/20 % LP, Puls +6 % bis Cap
  28/32/36 %, Absorption vor LP), `mend` (Radius 340, 1,8/2,2/2,6 % der
  Boss-LP, min. 16, max. 160, mit Heil-Cue), `blink` (Flanke des nächsten
  Spielers in 280/310/340 Einheiten, Arena-Auflösung, 0,55 s Angriffsdelay)
  und `rally` (Radius 580, 3,5/4,0/4,5 s Tempo ×1,22/1,26/1,30 für
  Nicht-Boss-Gegner).
- **Code:** Neuer Helper `Source/WS2Core/Public/WS2BossAbilities.h`
  (Parsing, Schlüssel, Anzeigename, Cooldown/Tuning); `FBossPhase::Ability`
  und Parser in `WS2Data`; `FEnemy`-Felder `BossAbilityTimer`, `HasteTime`,
  `HasteMul`; `FBossRuntime::PhaseAbilities`/`AbilityCasts`; Phasenstart und
  Fähigkeitsauslösung in `WS2Crowd.cpp`/`WS2BossAttacks.cpp` (nur im
  Boss-Leerlauf, Pause bei Betäubung); HUD-Aufgabe hängt den Fähigkeitsnamen
  an; Traces `BOSS PHASE ... ability=...` und `BOSS ABILITY ...`;
  Boss-Ergebnis-JSON additiv um `abilities` und `abilityCasts`.
- **Tests/Proof:** Neue Automation `WS2.Combat.Boss.PhaseAbilities`
  (Datenvertrag, 24 Phasen/8 Bosse/4 Mechaniken, Runtime-Log und HUD-Aufgabe,
  Schildabsorption und Puls-Cap, Mend für Boss und Add mit Cue,
  Blink-Flanke/Arena/Fire-Delay, Rally-Haste nahe/ferne Adds samt
  Bewegungstempo, Stun-Pause). Editor-Build `PASS editor`,
  `RELEASE_BUILD_OK`, Exit 0; fokussiert
  `WS2.Combat.Boss+WS2.Wave.ArenaEvents` → 7/7 `Success`, 0 `Fail`;
  Gesamtlauf `Automation RunTests WS2` → **155/155 `Success`**, 0 `Fail`,
  Exit 0; Python 274 Tests OK (`skipped=1`), `weapon_balance` PASS,
  `--check-docs` `DOC_ARTIFACTS_OK`, `git diff --check` Exit 0 (nur
  CRLF-Hinweise).
- **Grenze:** keine neuen 3D-Modelle; Schildwall/HUD nutzen vorhandenes
  Schadensfeedback und die Aufgabenzeile statt eigener Schild-VFX, keine
  Sichtprüfung der HUD-/Toast-Anzeige; Fähigkeiten laufen nur auf der
  Autorität ohne neue Replikationsfelder.
- **Doku/Belege:** `Docs/Remaining-Points-20261218.md` Punkt 4,
  [Docs/evidence/boss-phase-abilities-20261218/INDEX.md](Docs/evidence/boss-phase-abilities-20261218/INDEX.md).

## Kleiner Windows-Relay-Server für Multiplayer (18. Dezember 2026)

Ein eigenständiger UDP-Relay-Server für Windows läuft auf einem Rechner mit
Internetverbindung, konfiguriert sich selbst und verwaltet Hosts/Gäste. Keine
Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43`, veröffentlichten Paketen oder
Spielcode; keine Binärdatei im Repo.

- **Server:** `Tools/ws2_relay_server.py` (Standardbibliothek) bindet UDP 7780
  (konfigurierbar), legt die Windows-Firewallregel `WS2 Relay Server UDP
  <port>` direkt oder per UAC an, sucht per SSDP/UPnP ein Gateway und mappt
  den UDP-Port (Lease 3600 s, Refresh 1800 s, Cleanup beim Beenden), ermittelt
  die öffentliche IPv4 per UPnP oder HTTPS-Echo, aktualisiert lokale
  `GameUserSettings.ini`-Dateien (`[WS2.Network] RelayServer=127.0.0.1:<port>`,
  `RelayPublicServer=<öffentlich>:<port>`; einmaliges Backup
  `.ws2-relay-backup`), zeigt Host-Code/Link und kopiert den Link optional in
  die Zwischenablage. `--status-file` schreibt Räume, Clients und Zähler als
  JSON, `--run-seconds` beendet automatisch.
- **Relay-Kern:** `Tools/ws2_relay.py` verwaltet Räume (Code → Host),
  Gäste mit eigenem Upstream-Socket, getrennte Host-/Gast-Leases,
  Gast-Entfernung mit `WS2ERR host` bei Host-Ersetzen/Beenden, Events und
  Statistiken. Protokoll `WS2REG`/`WS2JOIN`/`WS2REG-OK`/`WS2JOIN-OK`/`WS2ERR`
  bleibt unverändert; `RelayHostProxy`/`RelayClientProxy` bleiben kompatibel.
- **Start/Build:** `Tools/WS2_Relay_Server.cmd` startet die EXE oder Python;
  `Tools/build_relay_server_windows.py` baut
  `Dist/WS2-Relay-Server/WS2-Relay-Server.exe` (PyInstaller 6.22.2, 10.206.674
  Bytes, nicht eingecheckt).
- **Tests/Proof:** `python Tools/test_ws2_relay_server.py` → 28 Tests OK,
  `python Tools/test_ws2_relay.py` → 4 Tests OK, Gesamtsuite
  `python -m unittest discover -s Tools -p "test_*.py"` → **274 Tests OK
  (skipped=1)**; `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`,
  `package_windows_release.py --version 1.1.43 --check-docs` →
  `DOC_ARTIFACTS_OK`. Gepackte EXE: Smoke Exit 0; Host/Gast-Proof mit
  `RelayHostProxy`/`RelayClientProxy` (Code `ABC234`, je 17 Bytes in beide
  Richtungen, `room_count=1 guest_count=1`, Exit 0); Auto-INI-Proof mit
  Backup in isoliertem Temp-Pfad.
- **Grenze:** Firewall/UAC und UPnP/Router nur per Mocks/Unit-Tests geprüft,
  nicht live freigeschaltet. Der Build-Rechner lieferte per HTTPS nur IPv6,
  daher keine öffentliche IPv4 erkannt; im Proof wurde `--public-host
  203.0.113.50` gesetzt. Echter Router-/IPv4-Test mit externem Gast steht aus.
- **Doku/Belege:** `Docs/Relay-Server-Windows.md`,
  [Docs/evidence/relay-server-20261218/INDEX.md](Docs/evidence/relay-server-20261218/INDEX.md).

## P5: Medaillenvergabe im Headless-Sieg-Proof belegt (18. Dezember 2026)

Der offene P5-Punkt ist geschlossen: Die Arena-Medaille wird nicht mehr nur
über Formeltests, sondern bei einem echten Sieg im Headless-Proof geprüft.
Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten
Paketen; keine neuen Binär-Assets.

- **Code:** `WS2RunOutcomeProof` prüft im Victory-Zweig (`victory`/
  `victory_quick`) in der `HELD`-Prüfung `ArenaMedals[ArenaId]` im laufenden
  Profil und im neu geladenen Slot `WS2Profile` gegen
  `WS2Mastery::MedalForClear(ThreatTier)` und schreibt `medal`, `expectedMedal`,
  `savedMedal`, `medals` in `FINISHED`/`HELD`/`RESULT`; Abweichung → FAIL
  `victory_medal_not_awarded_or_persisted`. Ein latenter Unity-Namenskonflikt
  (`Labels` in `WS2StatusGlyphs.cpp`) wurde für den Editor-Build minimal in
  `StatusGlyphLabels` umbenannt.
- **Lauf:** frisches `-UserDir`, `L_Arena?autostart=1?arena=kurpark?hero=leonidas
  -game -NullRHI ... -ws2arena=kurpark -ws2hero=leonidas -ws2noboss=1
  -ws2wavecap=1 -ws2wavequeue=16 -ws2fast=40 -ws2noevents -ws2threat=1
  -ws2runoutcomeproof=victory_quick`; Prozess nach `PASS` per Timeout beendet
  (Exit 124, wie bei früheren Proofs).
- **Ergebnis:** `RUN THREAT tier=1 name=SCHWER ...`, `RUN OUTCOME run=1
  outcome=victory wave=20 kills=7 level=2 players=1 materials=93`, `ARENA
  COMPLETE arena=kurpark after wave 20`, `PROFILE saved: ... bestWave=20 runs=1
  ... backup=WS2ProfileBackup-20261218-161449 threat=1 mastery=Leonidas
  masteryXp=157 medals=2`, `FINISHED ... cleared=1 medal=2`, `HELD ... arena=
  kurpark threat=1 medal=2 expectedMedal=2 savedMedal=2 medals=2 storedBest=20`,
  `VICTORY_REPORTS ... complete=1`, `RESULT mode=victory_quick result=PASS
  reason=terminal_held_and_clean_run_restarted ... medal=2` (Silber für
  Stufe 1).
- **Build/Tests:** Editor-Build `release_build.py --version 1.1.43 --step
  editor` → `PASS editor`, `RELEASE_BUILD_OK`, Exit 0; Belege und Teststand in
  [Docs/evidence/remaining-points-20261218/p5-victory-medal/](Docs/evidence/remaining-points-20261218/p5-victory-medal/).
- **Grenze:** `-NullRHI` hat keinen Viewport; deshalb nutzt der Proof die
  vorhandenen Mess-Schalter `-ws2noevents` und `-ws2wavequeue=16`, damit Welle
  20 bis zum Zeitablauf überlebt wird. Der Sieg läuft durch den echten Pfad
  `FinishRun(Victory)` → `CommitProfile` → Save/Backup; die Sichtprüfung der
  Optionskarte bleibt offen.

## Abschlussnachweis 905307e: End-to-End über 172.104.241.168:26950 (18. Dezember 2026)

Der Stand `905307e` wurde über den öffentlichen UDP-Endpunkt
`172.104.241.168:26950` (temporärer Pinggy-Free-Tunnel, lokales
Logging-Relay auf `127.0.0.1:7780`) vollständig Ende-zu-Ende geprüft. Keine
Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten
Paketen; keine neuen Binär-Assets.

- **Tunnel:** Der Pinggy-Daemon hatte nach dem vorherigen Aufräumen keinen
  aktiven Tunnel (`tunnels: []`). Pinggy wurde neu gestartet; der Free-Tunnel
  `etvxq-2a0d-3344-520e-4610-4450-be95-ae62-ccbf.run.pinggy-free.link:26950`
  löst per DNS auf dieselbe numerische Adresse `172.104.241.168:26950` auf
  (Beleg `final-e2e-r9/endpoint.txt`, `pinggy_keylines.log`).
- **Host/Gast (Code `DWQKF4`):** Editor-Host mit `-ws2relay=127.0.0.1:7780
  -ws2relaypublic=172.104.241.168:26950 -ws2evadetrace=1`:
  `RELAY HOST start code=DWQKF4 relay=127.0.0.1:7780
  public=172.104.241.168:26950 proxyPort=7776`, `RELAY HOST registered
  code=DWQKF4 link=ws2-relay://DWQKF4@172.104.241.168:26950` (16:33:06
  lokal), Wartelobby mit öffentlichem Link und Status. Android-QA-Gast im
  Mobilfunk (`10.33.2.46`, WLAN aus) trat über genau diesen Link bei:
  `POSTLOGIN WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ...
  players=2` (16:34:53), Wartelobby 2/4 (`Verbindung: schlecht (244 ms)`),
  beide `BEREIT`; `RUN START players=2 full=1 arena=kurpark hero=Leonidas
  ... serial=1` (16:36:18).
- **Gaststeuerung und Ergebnis:** 16:36:19–21 `REMOTE INPUT ... forward=0.00
  right=0.02`, `REMOTE MOVE ... distance=61 pos=V(X=-77.78, Y=138.94,
  Z=42.00)`, `REMOTE ACTION fire ... weapon=loeschwasser`, `REMOTE ACTION
  ability ... accepted=1`, `EVADE START/END role=AUTH ... owner=remote ...
  distance=125.00 reason=complete`; `RUN OUTCOME run=1 outcome=defeat wave=1
  kills=4 level=1 players=2 materials=50` (16:36:28); `Runde verloren` auf
  beiden Geräten (Host `Erneut spielen`/`Zum Hauptmenü`, Telefon `Warte auf
  den Gastgeber`). Optionskarte `INTERNET-COOP` auf beiden Geräten
  gesichtet (Host-Status `Relay: 172.104.241.168:26950 · Host verbindet über
  127.0.0.1:7780 · lokal/LAN aktiv`).
- **Relay/Belege:** Relay-Log 44× `WS2JOIN-OK`, 59× `WS2REG-OK`, 1× `WS2ERR`
  (eigener ungültiger Probe); Pinggy 2 Verbindungen, >383 KB. Tests auf
  `905307e`: Automation fokussiert 4/4 `Success` (`RelayLoopback`,
  `RelayCode`, `LanComfort`, `BufferedEvadeAndLanInput`), Python 246 Tests OK
  (`skipped=1`), `weapon_balance.py --check` PASS, `--check-docs`
  `DOC_ARTIFACTS_OK`, `git diff --check` Exit 0. Belege:
  [Docs/evidence/remaining-points-20261218/final-e2e-r9/](Docs/evidence/remaining-points-20261218/final-e2e-r9/).
- **Aufräumen:** Editor-Host beendet, QA-App deinstalliert, APK-/Probe-Dateien
  vom Telefon gelöscht, WLAN wieder aktiviert, stabile App
  `de.wiesbadensurvivors.ws2` unangetastet. Pinggy-Tunnel und Logging-Relay
  bleiben für Nachprüfungen aktiv (Tunnel läuft bis ca. 17:32 lokal).

## Nach 1.1.43: Öffentlicher Relay-Link, Optionskarte und Gaststeuerung live geprüft (18. Dezember 2026)

Der offene Kernpunkt der Internet-Koop ist geschlossen: Der Host zeigt im
Wartelobby-Link und Status eine öffentlich erreichbare Relay-Adresse, und ein
Gast in einem anderen Netz trat über genau diesen angezeigten Link bei.
Zusätzlich wurden die Optionskarte `INTERNET-COOP` und die Gaststeuerung in
einer laufenden Runde gesichtet und live bestätigt. Keine Änderung an Tag
`v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen; keine neuen
Binär-Assets.

- **Öffentliche Relay-Adresse getrennt von lokaler Verbindung:** Lobby-Feld
  `RELAY ÖFFENTLICH` (Konfig `[WS2.Network] RelayPublicServer`,
  `-ws2relaypublic=host:port`) für Link und Status; `RELAY-SERVER`
  (`RelayServer`, `-ws2relay=host:port`) bleibt die Verbindung des Hosts. Leer
  = Fallback auf die lokale Adresse; `udp://` wird akzeptiert und gestrippt,
  Standardport 7780; ungültige öffentliche Adresse bricht den Host-Start mit
  klarer Meldung ab. `GetHostLink()` nutzt die öffentliche Adresse,
  `GetStatusText` zeigt öffentliche Adresse plus lokale Verbindung, wenn
  abweichend, und warnt bei Loopback-Link. Link-/Endpoint-Validierung in
  `WS2NetRelay.h`, Code-Join über `ConfiguredRelayConnectionServer()`
  (`RELAY-SERVER`, sonst `RELAY ÖFFENTLICH`), Tests in `WS2NetRelayTest.cpp`.
- **Gaststeuerung:** Diagnose-Marker am Host (`REMOTE INPUT`, `REMOTE MOVE`,
  `REMOTE ACTION fire`, `REMOTE ACTION ability`, `EVADE START/END` mit
  `-ws2evadetrace=1`) ergänzt; eine funktionale Korrektur war nicht nötig.
- **Live-Nachweis (Code `B3ZASU`):** Alter Build reproduzierte den Fehler
  (`RELAY HOST start code=ATKK6D relay=127.0.0.1:7780`,
  `link=ws2-relay://ATKK6D@127.0.0.1:7780`). Neuer Editor-Host mit
  `-ws2relay=127.0.0.1:7780 -ws2relaypublic=172.104.241.168:26950
  -ws2evadetrace=1` (Relay lokal, temporärer Pinggy-Free-Tunnel):
  `RELAY HOST start code=B3ZASU relay=127.0.0.1:7780
  public=172.104.241.168:26950 proxyPort=7776`, `RELAY HOST registered
  code=B3ZASU link=ws2-relay://B3ZASU@172.104.241.168:26950`; Wartelobby
  zeigte `ws2-relay://B3ZASU@172.104.241.168:26950` und Status `Relay:
  172.104.241.168:26950 · Host bereit (lokal verbunden: 127.0.0.1:7780) ·
  Code B3ZASU · Link ...`. Android-QA-Gast (Mobilfunk `10.33.2.46`, WLAN
  aus) gab diesen Link im VERBINDEN-Feld ein: `POSTLOGIN
  WS2PlayerController_1 local=0`, `PLAYER JOIN slot=1 ... players=2`
  (16:17:39 lokal), Wartelobby 2/4; beide `BEREIT`, Host startete
  `RUN START players=2 full=1 arena=kurpark hero=Leonidas ... serial=1`
  (16:19:19). Drei Läufe: `RUN OUTCOME run=1/2/3 outcome=defeat wave=1
  kills=4/4/6 level=1 players=2 materials=50/50/52`; `Runde verloren` auf
  beiden Geräten. In Lauf 3 Touch-Joystick, `A Feuern`, `X Fähigkeit`,
  `L Ausweichen`; Host-Log/Trace: `REMOTE INPUT ... forward=0.00 right=0.03`,
  `REMOTE MOVE ... distance=61 pos=V(X=-77.78, Y=139.18, Z=42.00)`,
  `REMOTE ACTION fire ... weapon=loeschwasser`, `REMOTE ACTION ability ...
  accepted=1`, `EVADE START role=AUTH ... owner=remote planned=125.00
  headingX=0.000 headingY=1.000`, `EVADE END ... distance=125.00
  reason=complete`. Telefon-Screenshot im Lauf bei 102/110 LP.
- **Optionskarte `INTERNET-COOP` gesichtet:** Host-Editor `Relay:
  172.104.241.168:26950 · Host verbindet über 127.0.0.1:7780 · lokal/LAN
  aktiv`, Telefon-QA `Relay: nicht eingerichtet (lokal/LAN möglich) ·
  lokal/LAN aktiv`; Text zu beiden Feldern, Startparametern, `udp://` und
  Link/Code vollständig lesbar.
- **Geprüft:** Editor-Build `PASS editor`/`RELEASE_BUILD_OK`, Exit 0;
  Android-QA-Build (`de.wiesbadensurvivors.ws2.qa`) `PASS Android
  BuildCookRun`/`BUILD SUCCESSFUL`, Exit 0, `AndroidEngine.ini` danach
  zurückgesetzt; Automation `WS2.Network.RelayLoopback+
  WS2.Network.RelayCode+WS2.Network.LanComfort+
  WS2.Movement.BufferedEvadeAndLanInput` → 4/4 `Success`, Exit 0; Python
  246 Tests OK (`skipped=1`), `weapon_balance.py --check` → `PASS 48
  weapons, 240 tiers`, `package_windows_release.py --check-docs` →
  `DOC_ARTIFACTS_OK`, `git diff --check` Exit 0 (nur CRLF-Hinweise).
- **Grenzen (externe Abnahme):** weiterhin temporärer Pinggy-Free-Tunnel und
  lokales Logging-Relay, kein dauerhaft gehosteter Relay; Pinggy kollabiert
  Antworten und rotiert den Hostnamen, daher Host lokal an `127.0.0.1:7780`
  und Gast an numerischer IP `172.104.241.168:26950`. Keine längere
  Spielzeit (Läufe endeten nach ca. 10–13 s), kein zweiter PC. Aufgeräumt:
  Host/Relay/Tunnel beendet, QA-App deinstalliert, APK-Dateien gelöscht,
  WLAN wieder an, stabile App unangetastet. Belege:
  [Docs/evidence/remaining-points-20261218/public-relay-link-r8/](Docs/evidence/remaining-points-20261218/public-relay-link-r8/)
  und [Docs/Remaining-Points-20261218.md](Docs/Remaining-Points-20261218.md).

## Nach 1.1.43: Internet-Koop (P2) live über zwei Netze geprüft (18. Dezember 2026)

Die Internet-Koop wurde erstmals über zwei getrennte Netze live geprüft:
Host = Windows-PC im Starlink-WLAN (`192.168.1.100`), Gast = Android-Telefon
`f030379a` im Mobilfunknetz (`10.33.2.46`, WLAN aus), Relay =
`Tools/ws2_relay.py`-Logik lokal auf `127.0.0.1:7780`, öffentlich über einen
temporären Pinggy-Free-UDP-Tunnel (`172.104.241.168:26950`). Keine Änderung an
Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen; keine
neuen Binär-Assets.

- **Gefundene und korrigierte Fehler:** (1) `AWS2PlayerController::BeginPlay`
  rief bei `bNetworkLobbyArrival` `ShowMenu()` statt `ShowTitleMenu()` auf;
  zuvor stoppte `ShowTitleMenu()` nach Level-Travel sofort Relay-Host/Join.
  (2) `FWS2RelayClientProxy` wurde nur aus `AWS2PlayerController::Tick`/
  `TickRelaySession` getickt; während des Kartelladens nach `NMT_Welcome`
  existiert kein PlayerController, sodass das wartende `NMT_Join` liegen blieb
  und der Host nach 60 s `Connection TIMED OUT` meldete. Fix: Core-Ticker
  (`FTSTicker`) in `UWS2RelaySubsystem::Initialize`/`Deinitialize` mit
  `TickCore` → `Tick`; `Relay->Tick` aus `TickRelaySession` entfernt.
  (3) Android-Clang-Warnung (`TActorIterator<AWS2Crowd>`-Lambda-Schleife) in
  `WS2PlayerController.cpp` ersetzt.
- **Live bestätigt (Code `FCXFQJ`):** Host startete über die Lobby
  (`RELAY HOST start/registered`, Status „Host bereit“, `WS2REG` alle 4 s);
  Gast trat per Code bei (`WS2JOIN`/`WS2JOIN-OK`, Login 15:37:26,
  `Join succeeded` 15:37:27, `PLAYER JOIN slot=1 ... players=2`); Wartelobby
  `Spieler: 2/4 · 0/2 bereit` auf dem Host, Telefon `Spieler 2/4`,
  `Verbindung: schlecht (333 ms)` (später 292 ms); nach beidseitig `BEREIT`
  `RUN START players=2 full=1 arena=kurpark hero=Leonidas ... serial=1`
  15:42:00, Wellenstart/HUD auf beiden Geräten; 15:42:10 `RUN OUTCOME
  outcome=defeat wave=1 kills=3 level=1 players=2 materials=49`, Ergebnis
  `Runde verloren` auf beiden Geräten (Telefon `Warte auf den Gastgeber`,
  Host `Erneut spielen`/`Zum Hauptmenü`). Relay-Log 15:37:25–15:43:20:
  90× `WS2JOIN-OK`, 89× `WS2REG-OK`, 7448 Spielpakete des Gasts.
- **Status-/Fehleranzeigen live:** unbekannter Code `ZZZZZZ` →
  `WS2ERR unknown` und UI „Kein Host mit diesem Code im Relay gefunden“
  (früherer QA-Build); finaler QA-Build: „Relay-Adresse nicht auflösbar …“
  und „Relay antwortet nicht …“.
- **Geprüft:** Editor-Build `RELEASE_BUILD_OK`, Exit 0; Android-QA-Build
  (`de.wiesbadensurvivors.ws2.qa`) `PASS`, Exit 0, `AndroidEngine.ini` danach
  zurückgesetzt; Automation `WS2.Network.RelayLoopback+WS2.Network.RelayCode+
  WS2.Network.LanComfort` → 3/3 `Success`; Python 246 Tests OK (`skipped=1`).
- **Grenzen (externe Abnahme):** temporärer Pinggy-Free-Tunnel statt
  dauerhaftem Relay; Pinggy kollabiert Antworten und rotiert den Hostnamen,
  daher Host lokal und Gast per numerischer IP; Link `ws2-relay://FCXFQJ@
  127.0.0.1:7780` im Testaufbau nicht öffentlich, Live-Join per Link nicht
  getestet; Optionskarte `INTERNET-COOP` nicht separat gesichtet; keine
  längere Spielzeit, keine Gaststeuerung. Belege:
  [Docs/evidence/remaining-points-20261218/two-network-relay/](Docs/evidence/remaining-points-20261218/two-network-relay/)
  und [Docs/Remaining-Points-20261218.md](Docs/Remaining-Points-20261218.md).

## Nach 1.1.43: Internet-Koop (P2) in Spiel-UI verdrahtet (18. Dezember 2026)

Punkt 2 ist nicht mehr Prototyp: Der Relay-Weg ist im Spiel verdrahtet und
per Automation belegt. Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43`
oder veröffentlichten Paketen; keine neuen Binär-Assets.

- **Umgesetzt:** `FWS2RelayHostProxy`/`FWS2RelayClientProxy` (`WS2RelayTransport`)
  und `UWS2RelaySubsystem` als In-Process-UDP-Proxys für Host/Gast;
  `WS2PlayerController` verdrahtet Lobby-Schaltfläche `INTERNET-PARTIE ÜBER
  RELAY`, Feld `RELAY-SERVER` (Konfig `[WS2.Network] RelayServer` oder
  `-ws2relay=host:port`), Statuszeile, Join per 6-stelligem Code oder
  `ws2-relay://CODE@host:port` im VERBINDEN-Feld, Relay-Code/Link/Status in
  der Wartelobby, Optionskarte `INTERNET-COOP`; Fehler/Timeout/`WS2ERR` und
  Relay-Verlust mit Hinweis und LAN/Offline-Rückfall; `Tools/ws2_relay.py`
  bleibt eigenständiger Relay-Server. Doku und Belege aktualisiert
  ([Docs/Remaining-Points-20261218.md](Docs/Remaining-Points-20261218.md),
  [Docs/evidence/remaining-points-20261218/INDEX.md](Docs/evidence/remaining-points-20261218/INDEX.md)).
- **Prüfungen:** Editor-Build `release_build.py` → `RELEASE_BUILD_OK`, Exit 0;
  Automation `RunTests WS2` → **154/154 `Success`**, 0 `Fail`, Exit 0;
  fokussiert `WS2.Network.RelayLoopback+WS2.Network.RelayCode+WS2.Network.LanComfort`
  → 3/3 `Success`; Python **246 Tests OK** (`skipped=1`), `weapon_balance.py
  --check` → `PASS 48 weapons, 240 tiers`, `--check-docs` → `DOC_ARTIFACTS_OK`;
  `git diff --check` sauber (nur CRLF-Hinweise).
- **Offene Grenzen (externe Abnahme):** kein gehosteter Relay, kein echtes
  Zwei-Netz-Internet, kein zweiter PC; Sichtprüfung der neuen Lobby-/Options-
  zeilen steht aus.

## Nach 1.1.43: Restliche Verbesserungspunkte 1, 2, 4, 5, 7, 8, 9, 10, 11 (18. Dezember 2026)

Die restlichen Punkte der Liste vom 18.12.2026 sind umgesetzt, soweit sie ohne
Geräte oder gehosteten Dienst umsetzbar sind; Punkte 3 und 6 waren bereits
erledigt. Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder
veröffentlichten Paketen; keine neuen Binär-Assets. Details:
[Docs/Remaining-Points-20261218.md](Docs/Remaining-Points-20261218.md), Belege:
[Docs/evidence/remaining-points-20261218/INDEX.md](Docs/evidence/remaining-points-20261218/INDEX.md).

- **Umgesetzt:** Diagnosekarte + Sitzungs-/Absturzmarker (P1);
  Backup-Slots/Export/Import `ws2-profile-1` + Optionskarte `SPIELSTAND` (P9);
  Shop-Build-Hilfe/Fusionsübersicht (P7); Touch-Ein-Hand/Vibration/Cluster-
  Verschiebung/Haptik (P8); Lobby-Qualität, Bereit-Zusammenfassung,
  Einstellungsblock und Host-Kick (P10); Layoutlogik + Viewport-Test (P11);
  Meisterschaft pro Held, Arena-Medaillen und Bedrohungsstufen NORMAL/SCHWER/
  ALBTRAUM/MEISTER inkl. Optionskarte und `StartSolo`-Parameter (P5);
  Arena-Ereignisse ELITEALARM/GOLDRAUSCH/STURM/BLUTMOND, Wellenmuster und
  Elite-Fähigkeiten (P4, ohne neue Modelle; Bossphasen waren bereits
  dreistufig vorhanden); Relay-Weg inzwischen im Spiel verdrahtet (siehe
  Eintrag oben; `Tools/ws2_relay.py` plus Code-/Link-Helfer `WS2NetRelay`, P2).
- **Prüfungen:** Editor-Build `release_build.py` → `RELEASE_BUILD_OK`, Exit 0;
  Automation `RunTests WS2` → **153/153 `Success`**, 0 `Fail`, Exit 0 (Stand
  dieses Eintrags; mit RelayLoopback inzwischen 154/154, siehe oben); Python
  **246 Tests OK** (`skipped=1`), `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`, `--check-docs` → `DOC_ARTIFACTS_OK`;
  `git diff --check` sauber (nur CRLF-Hinweise). Headless: `-ws2threat=1` →
  `RUN THREAT tier=1 name=SCHWER ...`, `PROFILE saved ... backup=
  WS2ProfileBackup-20261218-123252 threat=1 mastery=Leonidas masteryXp=1`,
  `RUN OUTCOME PROOF RESULT ... PASS`; `-ws2arenaevents=1` → `ARENA EVENT
  wave=2 event=sturm pattern=SCHWARM elitePack=0`, 61 Gegner in Welle 2.
- **Offene Grenzen:** echte Geräte-/Hardware-/Zwei-PC-Abnahme und
  Hörabnahme fehlen weiterhin; Punkt 2 inzwischen mit In-Game-Relay
  verdrahtet und per Loopback-Automation belegt (kein gehosteter Relay, kein
  echtes Zwei-Netz-Internet); keine neuen Screenshots von Optionskarten, Shop,
  Lobby oder Event-Toast.

## Punkt 3: Lokaler Bestwert für Endlos und Täglich (18. Dezember 2026)

Der lokale Bestwert für Endlosmodus und tägliche Herausforderung ist jetzt
zentral in `WS2RunModes::UpdateBestResult`/`UpdateDailyBestResult` geregelt
(höhere Welle gewinnt, gleiche Welle mit mehr Kills gewinnt, Daily startet an
einem neuen UTC-Tag neu), von `CommitProfile` genutzt und mit
`WS2.Gameplay.RunModes.LocalBest` getestet. `PROFILE loaded/saved` schreibt
zusätzlich `endlessBestWave`, `dailyDate` und `dailyBestWave`. Keine Änderung
an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen.

- **Prüfungen:** Editor-Build `RELEASE_BUILD_OK` (Exit 0); Automation
  `WS2.Gameplay.RunModes` **2/2 `Success`** (`DailySeed`, `LocalBest`), Exit 0.
  Headless-Proof `-ws2runoutcomeproof=solo`: Daily speichert
  `dailyBestWave=1` (`dailyDate=2026-12-18`, Seed `1323782819`), `HELD ...
  storedBest=1 ... dailyBest=1`, `RESULT ... PASS`; Neustart mit demselben
  `-UserDir` lädt `dailyDate=2026-12-18 dailyBestWave=1`. Endlos speichert
  `endlessBestWave=1`, `HELD ... storedBest=1 endlessBest=1`, `RESULT ... PASS`.
  Die Proof-Prozesse enden ohne Screenshot-Schalter nicht selbst und wurden
  nach `PASS` gestoppt. `git diff --check` sauber (nur CRLF-Hinweise).
- **Belege:** [Docs/evidence/runmodes-localbest-20261218/INDEX.md](Docs/evidence/runmodes-localbest-20261218/INDEX.md),
  Details in [Docs/RunModes-Telegraphs-20261218.md](Docs/RunModes-Telegraphs-20261218.md).
- **Offene Grenze:** Bestwert-Prüfung headless (`-NullRHI`), kein neuer
  Screenshot; die Anzeige im HUD/Ergebnisbild ist über den Daily-WARP-Beleg und
  den Automationstest abgedeckt.

## Nach 1.1.43: Endlosmodus, tägliche Herausforderung und Boss-Telegramme (18. Dezember 2026)

Endlosmodus und tägliche Herausforderung mit festem UTC-Tages-Seed sowie klare
Boss-Telegramme, gebündelte Schadenszahlen und Offscreen-Pfeile sind umgesetzt
und belegt. Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder
veröffentlichten Paketen; keine neuen Binär-Assets. Details:
[Docs/RunModes-Telegraphs-20261218.md](Docs/RunModes-Telegraphs-20261218.md),
Belege: [Docs/evidence/runmodes-telegraphs-20261218/INDEX.md](Docs/evidence/runmodes-telegraphs-20261218/INDEX.md).

- **Laufmodi:** Titelbuttons `ENDLOSMODUS` und `TÄGLICH`; Endlos mit frischem
  31-Bit-Seed, 999 Wellen, Boss alle 5 Wellen, Skalierung nach Welle 20 weiter,
  kein Victory und ohne Solo-Checkpoints; Daily mit Arena `kurpark`, Held
  `Leonidas`, Seed aus UTC-Datum (`2026-12-18` → `1323782819`) und getrennten
  Profil-Bestwerten. Standardläufe bleiben unverändert. HUD zeigt
  `WELLE n · ENDLOS`/`· TÄGLICH` und Modus/Seed/Datum.
- **Telegramme und Zahlen:** Boss-Callout unter der Bossleiste mit Musterlabel
  (`VORSTOSS`, `STEINREGEN`, `GEYSIRE`, `KREUZSTRAHLEN`, `LASERRASTER`,
  `ORBITMINEN`, `SCHOCKWELLE`, `SCHROTSALVE`, `SPIRALE`, `SCHALLRINGE` u. a.),
  Restzeit und Konterhinweis; Schadenszahlen bündeln gleiche Kritart im
  Radius 72/0,35 s und zeigen `Summe ×N`; Offscreen-Pfeile für Bosse/Elites
  immer und reguläre Gegner bei ≤6 lebenden (max. 8 Pfeile, Label `BOSS`/
  `ELITE`). Die Sichtprüfung fand einen aus der Karte laufenden zweizeiligen
  Konterhinweis; `WrapTextAt_Lambda` behebt das.
- **Prüfungen:** Editor-Build `RELEASE_BUILD_OK` (Exit 0); Automation
  **144/144 `Success`**, 0 `Fail` inklusive `WS2.Gameplay.RunModes.DailySeed`,
  `WS2.Combat.DamageNumbers.Bundle`, `WS2.Hud.OffscreenIndicators`; Python
  **242 Tests OK** (`skipped=1`), `weapon_balance.py --check` → `PASS 48
  weapons, 240 tiers`, `--check-docs` → `DOC_ARTIFACTS_OK`; `git diff --check`
  sauber (nur CRLF-Hinweise). Headless: Endlos erreichte Welle 21 ohne
  Victory/Outcome; Daily zweimal identischer Seed/Run-ID/Shop-Angebote. WARP:
  Titelbuttons, `WELLE 1 · TÄGLICH` mit Meta-Zeile, `GEYSIRE · 0,3 s` mit
  `Nicht stehen bleiben`, Offscreen-Chevrons gesichtet und `OFFSCREEN ARROWS`
  im Trace belegt.
- **Offene Grenzen:** WARP-Software-Rendering statt Hardware-GPU; kein
  physisches Touch-/Android-Gerät, keine Hörabnahme; nur `GEYSIRE` visuell als
  Boss-Label geprüft, übrige Labels per Automationstest.

## Nach 1.1.43: Gerenderte Sichtprüfung der Verbesserungsliste (18. Dezember 2026)

Die offenen gerenderten Sichtprüfungen aus den Punkten 3, 6, 7 und 8 sind mit
WARP-Screenshots (Software-D3D12, 1280×720, getrennte `-UserDir`) erledigt und
gesichtet; Punkte 1–10 der Liste sind damit umgesetzt und belegt. Offen bleiben
nur echte Geräte-, Hardware-GPU-, WLAN-/Zwei-Geräte-, Kamera- und Hörabnahmen.
Belege: [Docs/evidence/visual-checks-20261218/INDEX.md](Docs/evidence/visual-checks-20261218/INDEX.md).

- **Sichtgeprüft:** Optionen Desktop (`Weniger Blitzen`, Statusformen-Hilfe,
  `KAMERAEFFEKTE`, `Auto-Qualität · AN · ZIEL 60 FPS`) und Touch
  (`TOUCH-LAYOUT`, `Touch-Hand` von `Rechtshänder` auf `Linkshänder` geklickt,
  `OPTIONS PROOF TOUCH HAND before=0 after=1 result=PASS`, Config
  `[WS2.Touch] LeftHanded=True`); Statusglyphen (fünf Panzer: Gift drei Punkte,
  Brand Dreieck, Verlangsamung Quadrat, Markierung Kreuz, Betäubung zwei
  Balken; `STATUS PROOF SETUP result=PASS spawned=5`); Erste-Schritte-Karte in
  Welle 1 ohne Überlappung; erster Laden-Hinweis in
  `Docs/evidence/hero_weapons-20261218/hud_shots/david_shop.png`; Touch-HUD
  rechts- und linkshändig (`touch_hud_right.png`, `touch_hud_left.png`);
  Ergebnisbilder Niederlage und Sieg auf Desktop und Touch (Logs
  `RUN OUTCOME SHOT`, `RUN OUTCOME PROOF RESULT mode=solo|victory_quick
  result=PASS`); LAN-Wartelobby mit Code `2ZR0-000H-WRAP`, Adresse
  `127.0.0.1:7777` und sichtbarem QR-Code (Loopback-Testhost,
  `LAN PROOF DONE code=2ZR0-000H-WRAP`).
- **Zwei Produktfehler durch die Sichtprüfung gefunden und behoben:**
  `WS2TouchControls.cpp` richtete linkshändig beide Knopfgruppen zur
  Bildmitte aus (Überdeckung der Erste-Schritte-Karte); jetzt bleiben die
  Gruppen an den äußeren Rändern und nur ihre Seiten tauschen.
  `WS2Hud.cpp` ließ umgebrochene Ziel-/Beste-Waffe-Zeilen im Ergebnisbild auf
  die Knöpfe laufen; feste Breite 680 px plus `WrapTextAt(680)` lässt beide
  Zeilen auf Desktop einzeilig und im Touch-Layout zweizeilig mit Abstand
  umbrechen.
- **Proof-Harnisse:** `-ws2proof=options` (Desktop/Touch inkl. Handklick),
  `-ws2proof=status` (fünf Statusfixture auf festen Bildschirmpositionen),
  `-ws2lanshotproof` (Wartelobby-Screenshot ohne Qt-Beacon) und
  `-ws2runoutcomeshot`/`-ws2runoutcomeproof=victory_quick`; `ws2runoutcomeproof`
  braucht für `victory_quick` einen frischen Lauf/`-UserDir`. Keine Änderung
  an Tag `v1.1.43`, `Dist/Release-1.1.43` oder veröffentlichten Paketen.
- **Prüfungen final:** Editor-Build `RELEASE_BUILD_OK` (Exit 0); Automation
  **141/141 `Success`**, 0 `Fail`/`Error` (Exit 0, `Build/automation_visual_final.log`);
  Python **242 Tests OK** (`skipped=1`); `weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`; `--check-docs` → `DOC_ARTIFACTS_OK`;
  `git diff --check` Exit 0 (nur CRLF-Hinweise).
- **Offene Grenzen:** WARP-Software-Rendering statt Hardware-GPU; kein
  physisches Touch-/Android-Gerät, kein hörbarer Audio-Beleg, kein echtes
  Zwei-Geräte-WLAN, QR nicht mit Kamera gescannt, Serverliste nicht gerendert/
  angeklickt, keine Graustufen-/Farbsehschwäche-Simulation und kein
  Blitzvergleich im laufenden Gefecht.

## Nach 1.1.43: Drei weitere heldengebundene Zweitwaffen (18. Dezember 2026)

Punkt 5 der Verbesserungsliste ist jetzt auch um drei weitere heldengebundene
Zweitwaffen erweitert und belegt: Leonidas' Schaumfächer (Kegel/Verlangsamung),
Davids Goliathschleuder (schwerer Durchschlag) und Petras Rüstungsbrecher
(Nahkampf/Rüstungsbrecher). Der Katalog steht damit bei **48 Waffen/240 Tiers**,
der Mündungs-Proof bei **48 Waffen/65 Aufnahmen**. Es gab keine neuen
Binär-Assets; die Waffen nutzen vorhandene Starter-Meshes/-Texturen und eigene
synthetische Audio-Cues/HUD-Fallbacks. Details und Belege:
[Docs/HeroWeapons-20261218.md](Docs/HeroWeapons-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  inklusive drei weiterer heldengebundener Zweitwaffen für Leonidas, David und
  Petra; gerenderte Laden-/HUD-Sichtprüfung der neuen Waffen per WARP-Screenshots erledigt; 6
  (Statusanzeigen barrierefrei) umgesetzt und belegt, gerenderte
  Sichtprüfung/Gerätetest offen; 7 (Leistung/Qualitätsstufen) umgesetzt und
  belegt, echte Laptop-/Telefonmessungen offen; 8 (Einstieg/Wiedereinstieg)
  umgesetzt und belegt, gerenderte Sichtprüfung offen; 9 (Brandmauer-Mod)
  umgesetzt und belegt, HUD-Fallback-Sichtprüfung per Screenshot erledigt,
  Geräte-/LAN-Abnahme offen; 10 (Audio-Feinschliff) umgesetzt und belegt,
  echte Geräte-/Hörabnahme offen.
- **Daten und Balance:** `leonidas_schaumfaecher`, `david_goliathschleuder` und
  `petra_ruestungsbrecher` stehen mit je fünf Tiers (24/48/96/200/400) in
  `weapons.json`, `weapons.csv` hat 240 Datenzeilen. Preis-Mitten 14/26/69
  bleiben erhalten; T4/T3-DPS-Verhältnis 1,27/1,269/1,274; TTK-Median-Ratio
  0,783. `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `check_wave_balance.py` und `check_cpp_balance.py` grün.
- **Darstellung, Audio, Laden/HUD:** Style/Modell/Cue-Zuordnung in
  `WS2WeaponVisualProfile.cpp` (vorhandene Meshes `loeschwasser`, `sniper`,
  `hammer`), HUD-Fallbacks in `WS2Hud.cpp`, drei neue Cues in
  `WS2Audio.h/.cpp`, Palette und Mixer. Heldengating blockiert fremde Helden
  (`InvalidOffer`), Eröffnungsangebot enthält die eigene Waffe als
  `ZWEITWAFFE · STUFE 1`, Ausbau T1→T5 bleibt im selben Slot.
- **Tests:** Editor-Build `RELEASE_BUILD_OK`; Automation **141/141 `Success`**, 0 `Fail` inkl. neuem `WS2.Gameplay.HeroWeapons`; Python **242 Tests OK** (`skipped=1`), `test_muzzle_proof.py` + `test_melee_balance_data.py` 21/21, `test_release_flow.py` 75/75; Mündungs-Proof-Erwartungen auf 48/65 aktualisiert. Laden-/HUD-Sichtprüfung per WARP-Screenshots (1280×720, Exit 0, getrenntes `-UserDir`): erster Laden zeigt je Held die eigene Waffe (`SHOP pick=[0] ... cost=14`), Karten zeigen vollständigen Header und volle Effektzeile, HUD zeigt `ZWEITWAFFE · <Name> · Bereit` mit grünem Balken; Layoutfix für Header-Einpassung, volle Effektzeile, `AutoHeight`-Slot mit Spacer, konservative Umbruchbreite und lange Waffentexte in `WS2Hud.cpp`. Beweise: `Docs/evidence/hero_weapons-20261218/` inkl. `hud_shots/`.
- **Mündungs-Proof:** `MUZZLE_PROOF_OK weapons=48/48 chains=3/3 fused=5/5 shots=65/65 stream_counts=3x2 live_samples=10 live_max_streams=2 live_max_start_delta=2.408 live_max_tip_delta=0.000`; neue Zeilen `idx=45/46/47 fired=1`, 65 PNG-Aufnahmen. Wegen dauerhafter fremder GPU-Last (100 %) und eines hängenden Hardware-D3D12-Laufs lief der Proof offscreen mit Software-D3D12 (`-dx12 -sm6 -WARP -AllowSoftwareRendering -RenderOffscreen`, 640×360) auf dem finalen Build, `warp_exit=0`, `real=49.794`; `check_muzzle_proof.py --log` prüfte das Log mit unveränderten Schwellen. Der Proof-Guard steht auf `-ws2quit=3000`. Die drei neuen Waffenaufnahmen wurden gesichtet (Belege: `muzzle_check.txt`, `muzzle_proof.log`, `muzzle_run_summary.txt`, `muzzle_shots/`).
- **Offene Grenzen:** Keine neuen Binär-Assets (bewusste Wiederverwendung vorhandener Meshes/Texturen und HUD-Fallbacks); kein LAN-/Android-Gerätelauf speziell mit den drei neuen Waffen; die Laden-/HUD-Sichtprüfung lief offscreen per WARP (kein Hardware-GPU- oder Geräte-Screenshot); kein hörbarer Audio-Beleg. Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete blieben unberührt.

## Nach 1.1.43: Brandmauer-Mod vollständig angebunden (18. Dezember 2026)

Punkt 9 der Verbesserungsliste ist umgesetzt und belegt. Beide
Brandmauer-Startwaffen haben fünf Stufen, eigene Audio-Cues, vorhandene
Meshes/Texturen mit klarer Farbkennzeichnung (ohne neue Binär-Assets), sind im
Laden/HUD angebunden und mit Automation, Headless-Proof, Mündungs-Proof,
HUD-Screenshot-Proof und Android-ARM64-Paket geprüft. Details und Belege:
[Docs/Brandmauer-20261218.md](Docs/Brandmauer-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  gerenderte Sichtprüfung und 2–3 weitere Zweitwaffen offen; 6 (Statusanzeigen
  barrierefrei) umgesetzt und belegt, gerenderte Sichtprüfung/Gerätetest offen;
  7 (Leistung/Qualitätsstufen) umgesetzt und belegt, echte Laptop-/Telefon-
  messungen offen; 8 (Einstieg/Wiedereinstieg) umgesetzt und belegt,
  gerenderte Sichtprüfung offen; 9 (Brandmauer-Mod) umgesetzt und belegt,
  HUD-Fallback-Sichtprüfung per Screenshot erledigt, Geräte-/LAN-Abnahme offen;
  10 (Audio-Feinschliff) umgesetzt und belegt, echte Geräte-/Hörabnahme offen.
  Damit ist die Liste fachlich abgeschlossen; offen bleiben nur die unten
  genannten Geräte-/LAN-Grenzen.
- **Daten und Balance:** `weapons.json` hat für `brandmauer_schildstoss` und
  `brandmauer_ordnungsgewehr` fünf Tiers (0..4, bereits seit 1.1.36)
  einschließlich Preis-, Schadens-, `arc/stun/knock`- bzw.
  `pierce`/Geschwindigkeitsfortschritt. `weapon_balance.py --check` →
  `PASS 45 weapons, 225 tiers`; `validate_brandmauer_mod.py` (auf fünf Tiers
  und vorhandene Assets/Cues/Tests erweitert) und `test_melee_balance_data.py`
  sind grün.
- **Darstellung und Audio:** `brandmauer_ordnungsgewehr` nutzt sein eigenes
  Mesh `SM_WS2Starter_brandmauer_ordnungsgewehr`, `brandmauer_schildstoss`
  bewusst das vorhandene `SM_WS2Starter_wrench`; beide haben eigene Cues und
  synthetische PCM-Varianten. HUD-Fallback (`WS2HudStyle::WeaponFallbackIconId`/
  `WeaponFallbackIconTint`, `SWS2Hud::WeaponPortrait`) nutzt vorhandene
  `T_WS2Starter_wrench`/`T_WS2Starter_sniper` mit 70-%-Katalogfarben-Tint und
  Trace `WEAPON HUD SPRITE ... fallback=1 tint=...`; normale Waffen bleiben
  weiß. Keine neuen PNG-/`.uasset`-Dateien.
- **HUD-Screenshot-Proof (18. Dezember 2026):** Gerenderte Editor-Läufe
  (D3D12 SM6, 1920×1080, NVIDIA GeForce RTX 5070 Laptop GPU, isoliertes
  `-UserDir`) mit `-ws2brandmauer=2`, `-ws2brandmauerhero=brandmauer_cdu`
  bzw. `brandmauer_afd`, `-ws2hudshot=<Pfad>` und `-ws2weaponvisualtrace`.
  Beide enden in `innenstadt`, Welle 1, Exit 0, `HUD CAPTURE` 1920×1080 und
  `WEAPON HUD SPRITE ... fallback=1`: CDU zeigt `Ordnungsgewehr` mit dunkelrot
  getöntem Sniper-Symbol (`tint=0.92,0.30,0.34`), AfD zeigt `Schildstoß` mit
  blau getöntem Wrench-Symbol (`tint=0.31,0.68,0.90`). Sichtprüfung an beiden
  Vollbildern und HUD-Ausschnitten erledigt; `ALL_CHECKS_PASS`. Belege:
  `Docs/evidence/brandmauer-20261218/hud_screenshots/`.
- **Laden/Aufstieg/Effekte:** Heldengating, Shop-Labels `Schildstoß`/
  `Ordnungsgewehr`, echte Aufstiege T1..T5, Händler-T5 erst ab Welle 16 (nicht
  Welle 15), Schildstoß-Feuern mit Arc/Treffer/Stun/Knockback und
  Gewehr-Projektil mit Zielschaden sind in `WS2.Brandmauer.Weapons` geprüft.
- **Mündungs-Proof repariert:** Seit 1.1.35 verlangt `FireProofOnce()` ein
  gültiges Auto-Ziel; der Proof setzt nach `ClearAll()` jetzt ein harmloses,
  stationäres `walker`-Testziel (`WS2WeaponMuzzleProof.cpp`,
  `Docs/WEAPON-MUZZLE-PROOF.md`). Frischer Lauf: `MUZZLE_PROOF_OK weapons=45/45
  chains=3/3 fused=5/5 shots=62/62 stream_counts=3x2 live_samples=11` mit
  Brandmauer-Zeilen `idx=43`/`idx=44 fired=1`.
- **Automatisiert und geprüft:** Editor-Build `RELEASE_BUILD_OK`; Automation
  140/140 `Success`, 0 `Fail` inkl. neu `WS2.Brandmauer.Weapons` und
  `WS2.Brandmauer.ClientPresentation` (Slot-/Fusions-Cache, gehaltenes Modell,
  späte Fusion `dart_glut` auf Slot 2 lässt Mod-Slots intakt); Python 242 Tests
  OK (`skipped=1`) plus `validate_brandmauer_mod.py`, `weapon_balance.py`,
  `test_lan_invite.py`, `check_cpp_balance.py`,
  `check_brandmauer_logo_contrast.py` und `check_wave_balance.py` (dort nur
  das veraltete Quelltextmuster an die 1.1.38-Pulsquelle angepasst) grün;
  Headless-Läufe für `brandmauer_cdu` und
  `brandmauer_afd` in `innenstadt` mit `WEAPON MATRIX fired=225/225` und je
  10/10 gefeuerten Brandmauer-Stufen; Android-ARM64-APK über
  `Tools/package_android.py` gebaut und verifiziert (Exit 0, 323.003.963 Bytes,
  Version 1.1.43/Versionscode 60, `arm64-v8a`, v2-Signatur; `gradlew.bat`-Fix
  greift); `git diff --check` grün;
  `package_windows_release.py --version 1.1.43 --check-docs` →
  `DOC_ARTIFACTS_OK`. Belege:
  `Docs/evidence/brandmauer-20261218/`.
- **Offene Grenzen:** Kein echter Zwei-Geräte-LAN-/WLAN-Lauf für die
  Client-Darstellung (nur Automation `WS2.Brandmauer.ClientPresentation` in
  `WS2BrandmauerModelTest.cpp`; Loopback-Proof deckt Brandmauer nicht ab).
  Android-APK nicht auf echtem ARM64-Gerät/Emulator installiert oder gespielt.
  HUD-Fallback-Icons/Tints sind für beide Mod-Helden per Screenshot im
  gerenderten Editor-Spiel gesichtet; ein LAN-Client- oder Android-Screenshot
  sowie ein Normalwaffen-Screenshot bleiben offen. Kein hörbarer Audio-Beleg
  und kein Headless-Hörbeleg (`-nosound`). Schildstoß nutzt absichtlich
  vorhandenes Wrench-Mesh und Fallback statt neuer Binär-Assets. Tag `v1.1.43`,
  `Dist/Release-1.1.43`
  und veröffentlichte Pakete blieben unberührt.

## Nach 1.1.43: Audio-Feinschliff (18. Dezember 2026)

Die angezeigte Zweitwaffe bekommt ein eigenes Bereit-Signal: ein kurzer
zweistufiger Glockenton spielt lokal einmalig, wenn sie im aktiven Wellenkampf
von „lädt“ auf „bereit“ wechselt. Die Regler Gesamt, Musik und Effekte sowie
Musik AN/AUS waren bereits vorhanden; die Geräteabstimmung bleibt offen.
Details und Belege: [Docs/Audio-20261218.md](Docs/Audio-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  gerenderte Sichtprüfung und 2–3 weitere Zweitwaffen offen; 6 (Statusanzeigen
  barrierefrei) umgesetzt und belegt, gerenderte Sichtprüfung/Gerätetest offen;
  7 (Leistung/Qualitätsstufen) umgesetzt und belegt, echte Laptop-/Telefon-
  messungen offen; 8 (Einstieg/Wiedereinstieg) umgesetzt und belegt,
  gerenderte Sichtprüfung offen; 9 (Brandmauer-Mod) bleibt offen; 10
  (Audio-Feinschliff) umgesetzt und belegt, echte Geräte-/Hörabnahme offen.
- `WS2Audio::ESfx::SecondaryReady` (`Public/WS2Audio.h`, Trace-Name
  `secondary_ready`) am Ende der Aufzählung, kein Waffenschuss; synthetische
  Palette mit drei Varianten, 0,230 s, zwei Glockentöne (783,99/1174,66 Hz).
  Mixer: Feedback-Bus, −7 dB, 0,35 s Mindestabstand, Priorität 38, nutzt
  `EffectsGain()`.
- `WS2Audio::FSecondaryReadyCueTracker` (`Public/WS2Audio.h/Private/WS2Audio.cpp`):
  reiner Flankendetektor, Signal nur beim Wechsel von nicht bereit auf bereit
  für eine ausgerüstete Zweitwaffe; Kauf im sofort bereiten Zustand,
  Dauerbereitschaft und erneutes Ausrüsten bleiben still.
- `AWS2PlayerController::RefreshHudState`: fragt den Zustand nur lokal im
  aktiven Wellenkampf ab (Welle aktiv, Laden zu, Spieler nicht unten), setzt
  den Detektor bei Wellenpausen und beim Run-Wechsel zurück und spielt das
  Signal mit Stärke 0,5. Auf LAN-Clients kommt der HUD-Zustand aus den
  replizierten Werten; dort wird das Signal ebenfalls lokal ausgelöst.
- Vorhandene Regler geprüft: Im Optionsbereich AUDIO stehen `Gesamt`, `Musik`,
  `Effekte` und `Musik AN/AUS` (`ShowOptionsMenu`, `WS2Settings`); Musik nutzt
  `MusicGain()`, Effekte und das Bereit-Signal nutzen `EffectsGain()`.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Automation 138/138 `Success`, 0
  `Fail` inkl. neu `WS2.Audio.SecondaryReadyCue`; Python 208 Tests OK;
  `git diff --check` grün; `package_windows_release.py --check-docs` →
  `DOC_ARTIFACTS_OK`. Belege: `Docs/evidence/audio-20261218/`.
- Grenzen: keine hörbare Abnahme auf Laptop, Telefon oder im LAN; keine
  Geräteabstimmung der Lautstärkeverhältnisse; kein Headless-Hörbeleg.
  Punkt 9 (Brandmauer-Mod) bleibt offen: zwei Brandmauer-Waffen ohne T4-Tiers
  brauchen eigene Modelle/Icons/Audio, fünf Stufen und Balance-/Muzzle-Proof-
  Abgleich; dazu fehlen die Zwei-Geräte-LAN-Abnahme für Fusion/Slot/Cache auf
  Clients und die Android-/LAN-Abnahme. Tag `v1.1.43`, `Dist/Release-1.1.43`
  und veröffentlichte Pakete unberührt.

## Nach 1.1.43: Leistung und automatische Qualität (18. Dezember 2026)

Eine automatische Qualitätsstufe hält ein Ziel von 60 FPS und passt Qualität
und Effektdichte in vier Stufen an; ein Benchmark-Lauf mit dichten Horden
liefert Messwerte und eine Empfehlung als JSON. Details und Belege:
[Docs/AutoQuality-20261218.md](Docs/AutoQuality-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  gerenderte Sichtprüfung und 2–3 weitere Zweitwaffen offen; 6 (Statusanzeigen
  barrierefrei) umgesetzt und belegt, gerenderte Sichtprüfung/Gerätetest offen;
  7 (Leistung/Qualitätsstufen) umgesetzt und belegt, echte Laptop-/Telefon-
  messungen offen; 8 (Einstieg/Wiedereinstieg) umgesetzt und belegt,
  gerenderte Sichtprüfung offen; 9 (Brandmauer-Mod) und 10 (Audio-Feinschliff)
  bleiben offen.
- `WS2AutoQuality` (`Public/WS2AutoQuality.h`, `Private/WS2AutoQuality.cpp`):
  Ziel 60 FPS / 16,667 ms, 2 s Aufwärmzeit, 1 s Messfenster, 3 s Abkühlzeit,
  Absenken über 18,67 ms, Anheben unter 12 ms; Stufen 0..3 = NIEDRIG/MINIMAL,
  MITTEL/REDUZIERT, HOCH/VOLL, EPISCH/VOLL. Gespeichert unter
  `[WS2.Graphics] AutoQuality` (Standard AN), `-ws2autoquality=0/1` als
  Laufzeit-Override, `ResetAll` setzt AN.
- `WS2EffectDensity::SetLevel` und `WS2VideoOptions::ApplyAutoQualityTier` setzen
  Dichte bzw. Qualität+Dichte, erhalten die Render-Skalierung und speichern.
  `AWS2PlayerController::TickAutoQuality` läuft nur im lokalen aktiven Gameplay,
  übernimmt manuelle Qualitätswechsel und loggt `AUTOQUALITY tier=… reason=…
  avgMs=… quality=… density=…`; Benchmark-Läufe sind von der Fokus-Pause
  ausgenommen. Option unter BILD UND BEWEGUNG: `Auto-Qualität · AN · ZIEL 60 FPS`
  bzw. `AUS` mit Erklärtext.
- `WS2Benchmark` (`Public/WS2Benchmark.h`, `Private/WS2Benchmark.cpp`): reine
  Statistik (Frames, Ø-FPS, Ø-Ms, p95-Ms, Min-FPS), Zielprüfung, Empfehlung der
  höchsten bestandenen Stufe (sonst 0) und JSON-Formatierung.
- `AWS2GameMode::TickBenchmark` (`-ws2benchmark`, `-ws2benchmarkseconds=1..20`
  Standard 4, `-ws2benchmarkenemies=20..1200` Standard 300): friert den
  Wellendirektor ein, spawnt pro Stufe 0,5 s Beruhigung + Messdauer dieselbe
  dichte Horde neu, sammelt echte Frame-Zeiten, schreibt
  `Saved/WS2/benchmark.json`, loggt Stufen und `WS2 BENCHMARK COMPLETE`, stellt
  Qualitätsgruppen/Render-Skalierung/Dichte/Auto-Schalter wieder her und beendet
  sich.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Automation 137/137 `Success`, 0
  `Fail` inkl. neu `WS2.Options.AutoQuality`, `WS2.Benchmark.Policy` und
  erweitertem `WS2.Options.ResetAllDefaults`; Headless-Proof mit 100 Gegnern und
  1 s/Stufe Exit 0, alle vier Stufen bestanden, `recommendedTier=3`; Python 208
  Tests OK; `git diff --check` grün; `package_windows_release.py --check-docs` →
  `DOC_ARTIFACTS_OK`. Belege: `Docs/evidence/autoquality-20261218/`.
- Grenzen: keine echten Laptop-/Telefon-Messungen; der `-nullrhi`-Proof misst
  keine GPU (nur CPU/Game-Thread); keine gerenderte Sichtprüfung des neuen
  Optionsknopfs; eigene Schatten-/Partikelbudgets jenseits der vorhandenen
  Qualitätsgruppen und Effektdichte wurden nicht eingeführt; Tag `v1.1.43`,
  `Dist/Release-1.1.43` und veröffentlichte Pakete unberührt.

## Nach 1.1.43: Einstieg und Wiedereinstieg (18. Dezember 2026)

Welle 1 zeigt eine kompakte Karte „ERSTE SCHRITTE“ zu Bewegung, Laden,
Schutzbereich und Zweitwaffe; der erste Laden erhält einen kurzen Hinweis.
Das Ergebnisbild zeigt Ziel und Fortschritt (nächste Arena/Level, Profil-Level,
Bestwelle) und die beste Waffe der Runde aus laufweit erfasstem Schaden.
Details und Belege: [Docs/Onboarding-20261218.md](Docs/Onboarding-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  gerenderte Sichtprüfung und 2–3 weitere Zweitwaffen offen; 6 (Statusanzeigen
  barrierefrei) umgesetzt und belegt, gerenderte Sichtprüfung/Gerätetest offen;
  7 (Leistung/Qualitätsstufen) bleibt offen; 8 (Einstieg/Wiedereinstieg)
  umgesetzt und belegt, gerenderte Sichtprüfung offen; 9 (Brandmauer-Mod) und
  10 (Audio-Feinschliff) bleiben offen.
- `WS2HudStyle::OnboardingHint`/`FirstShopHint` (`WS2Hud.h/.cpp`): Karte
  `ERSTE SCHRITTE` in Welle 1 mit Bewegung (Tastenbelegung/Stick), Laden,
  Schutzbereich (Zwischenwellen sicher) und Zweitwaffe (Kauf im Laden; danach
  `aktiv: <Name>`); im ersten Laden ohne Zweitwaffe der Hinweis
  `ERSTER LADEN · …`.
- `WS2Crowd`: laufweite Schadenssumme pro Waffe (`RunWeaponDamageByWeaponId`),
  Wellenreset lässt sie stehen, `GetRunBestWeapon` wählt die beste Waffe samt
  Name; `ResetForRun` leert sie.
- `WS2GameState`/`WS2GameMode`: neue replizierte `FWS2CoopPlayer`-Felder
  `RunBestWeaponName`/`RunBestWeaponDamage`; `FWS2RunState` erhält Profil-Level,
  Bestwelle, nächste Arena samt Level, Brandmauer-Kennung und beste Waffe.
- Ergebnisbild (`WS2Hud.cpp`): zwei neue Zeilen `Ziel · …` (nächste Arena ab
  Level n bzw. alle Arenen freigeschaltet bzw. Brandmauer-Arena) und
  `Beste Waffe: …`; Formatierung in `WS2HudStyle::DefeatGoalSummary` und
  `BestWeaponSummary`.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Automation 135/135 `Success`, 0
  `Fail` inkl. neu `WS2.UI.Onboarding.Hints`, `WS2.UI.Result.Summary` und
  erweitertem `WS2.Combat.WaveReport.Capture` (laufweite beste Waffe über
  Wellenreset); Python 208 Tests OK; `git diff --check` grün;
  `package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`. Belege:
  `Docs/evidence/onboarding-20261218/`.
- Grenzen: keine gerenderte Sichtprüfung von Hinweiskarte, erstem Laden und
  Ergebniszeilen; kein echter Durchlauf mit neuem Spielstand; Tag `v1.1.43`,
  `Dist/Release-1.1.43` und veröffentlichte Pakete unberührt.

## Nach 1.1.43: Statusanzeigen und Barrierefreiheit (18. Dezember 2026)

Statusanzeigen am Bodenring tragen jetzt feste Formen zusätzlich zu Farbe und
Partikeln (Gift drei Punkte, Brand Dreieck, Verlangsamung Quadrat, Markierung
Kreuz, Betäubung zwei Balken). Die neue Option „Weniger Blitzen“ dämpft
Vollbild-Blitze; die bestehende Kameraeffekt-Option deckt Kamerawackeln ab, die
linkshändige Touch-Anordnung war bereits vorhanden und ist geprüft. Details und
Belege: [Docs/Accessibility-20261218.md](Docs/Accessibility-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  gerenderte Sichtprüfung und 2–3 weitere Zweitwaffen offen; 6 (Statusanzeigen
  barrierefrei) umgesetzt und belegt, gerenderte Sichtprüfung/Gerätetest offen;
  7 (Leistung/Qualitätsstufen), 8 (Einstieg/Wiedereinstieg),
  9 (Brandmauer-Mod) und 10 (Audio-Feinschliff) bleiben offen.
- `WS2StatusGlyphs.h/.cpp`: reine zeitunabhängige Formgeometrie und feste
  Signaturen `pips:3`, `triangle:3`, `square:4`, `cross:2`, `equals:2` für
  Gift, Brand, Verlangsamung, Markierung, Betäubung.
- `WS2Crowd.cpp/.h`: fünfte Instanced-Layer-Gruppe `EnemyStatusGlyphLayers`
  (helle Farbe, Cube); `DrawEnemyStatus` zeichnet die Form jedes aktiven Status
  an festem Winkel des Rings, aufrecht in Bildkoordinaten, ohne Zeitterm und
  ohne die bestehenden Ringbalken/Partikel zu ersetzen.
- `WS2InterfaceStyle`: `ReduceFlashEnabled`/`SetReduceFlashEnabled`,
  `FlashScale()` (0,2 bei AN, sonst 1) und `FlashAlpha()`; gespeichert unter
  `[WS2.Interface] ReduceFlash`; `WS2VideoOptions::ResetAll` setzt zurück.
- HUD: Treffer-Vollbild (Tint + Herzschlag-Rahmen) und Laden-Schelle-Blitz
  nutzen `FlashAlpha`. Optionen: neuer Knopf `Weniger Blitzen · AN/AUS` mit
  Erklärung zu Blitzen, `KAMERAEFFEKTE REDUZIERT/AUS` (Kamerawackeln) und den
  fünf Bodenformen; Kameraeffekt-Skala unverändert 1/0,40/0.
- Linkshänder-Touch war bereits vorhanden (`bLeftHanded`, `[WS2.Touch]
  LeftHanded`, D-Pad/Gesichtsknöpfe getauscht, Optionsknopf `Touch-Hand`); nur
  geprüft, nicht geändert.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Automation 133/133 `Success`, 0
  `Fail` inkl. neu `WS2.Combat.StatusGlyphs.Shapes`,
  `WS2.Options.ReduceFlash`, `WS2.Options.CameraEffectsScale` und erweitertem
  `WS2.Options.ResetAllDefaults`; Python 208 Tests OK; `git diff --check` grün;
  `package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`. Belege:
  `Docs/evidence/accessibility-20261218/`.
- Grenzen: keine gerenderte Sichtprüfung der Bodenformen, von „Weniger
  Blitzen“ und der linkshändigen Touch-Anordnung; kein echter Gerätetest in
  diesem Lauf; Tag `v1.1.43`, `Dist/Release-1.1.43` und veröffentlichte Pakete
  unberührt.

## Nach 1.1.43: Zweitwaffen im Laden und HUD (18. Dezember 2026)

Der Laden zeigt Schaden, Abklingzeit und Wirkung von Zweitwaffen jetzt
vollständig und mit Ausbauvergleich. Das HUD hat eine eigene Zeile für den
Zweitwaffen-Slot mit Name, „Bereit“ bzw. Restsekunden und Abklingzeitbalken.
Details und Belege: [Docs/SecondaryWeapons-20261218.md](Docs/SecondaryWeapons-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen offen; 2 (Laserzirkel-Bögen) erledigt; 3 (Koop-Zugang)
  umgesetzt und belegt, echte Zwei-Geräte-Abnahme offen; 4 (kleinere/Delta-
  Updates) umgesetzt und belegt, echte Android-In-App-Abnahme und echter
  Delta-Upload offen; 5 (Zweitwaffen im Laden/HUD) umgesetzt und belegt,
  gerenderte Sichtprüfung und der Ausbau um 2–3 weitere Zweitwaffen offen;
  6 (Statusanzeigen barrierefrei), 7 (Leistung/Qualitätsstufen),
  8 (Einstieg/Wiedereinstieg), 9 (Brandmauer-Mod) und 10 (Audio-Feinschliff)
  bleiben offen.
- `WS2HudStyle::WeaponOfferKind`/`WeaponOfferEffect` (`WS2Hud.h/.cpp`):
  heldengebundene neue Waffe = `ZWEITWAFFE · STUFE n`, Ausbau mit
  `Schaden alt → neu · Takt alt → neu s`, neue Waffe mit Schaden/Takt und
  `Wirkung: <Art> · ...` aus den Waffendaten (Giftblick z. B. `Gift 14/s für
  3 s`). `GetShopCard` nutzt die Helfer generisch; keine Giftblick-Sonderzeile
  mehr im HUD-Code.
- `FWS2SecondaryWeaponHud` + `AWS2PlayerPawn::GetSecondaryWeaponHud`: erster
  belegter Slot ab Index 1, Name/Id/Stufe, Restabklingzeit
  (`GetCheckpointCooldown`), Balkenlänge (`GetAttackInterval`), bereit bei 0 s;
  leerer Dart-Slot mit leerem Magazin meldet nicht bereit.
- Koop: `FWS2CoopPlayer` und `FWS2RunState` tragen die Zweitwaffen-Felder;
  `UpdateNetState` füllt sie, `BuildHudState` kopiert sie, `RefreshHudState`
  übernimmt lokale Live-Werte nur bei gültigem Zweitwaffen-Slot, sonst
  bleiben die replizierten Serverwerte.
- HUD (`WS2Hud.cpp`): Zeile `ZWEITWAFFE · <Name> · Bereit` grün oder
  `... · <x,y> s` orange plus 4-px-Balken (grün bereit, orange ladend,
  Füllung `1 - Rest/Laenge`), ohne Zweitwaffe ausgeblendet; mobil 20-px-Text
  mit Umbruch; Layout-Trace zusätzlich `secondaryRow=`.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Automation 130/130 `Success`, 0
  `Fail` inkl. neu `WS2.Gameplay.SecondaryWeapon.HudState` und
  `WS2.Gameplay.SecondaryWeapon.HudSnapshot` sowie erweitertem
  `WS2.UI.Shop.RankFive`; Python 208 Tests OK; `git diff --check` grün;
  `package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`. Belege:
  `Docs/evidence/secondaryweapons-20261218/`.
- Grenzen: keine gerenderte HUD-Sichtprüfung und kein Zwei-Geräte-LAN-Lauf
  mit sichtbarem HUD in diesem Lauf; 2–3 weitere heldengebundene Zweitwaffen
  bleiben offen (eigenes Modell/Icon/Audio, fünf Stufen, Balance- und
  Muzzle-Proof-Abgleich nötig, siehe Doku); Tag `v1.1.43`,
  `Dist/Release-1.1.43` und veröffentlichte Pakete unberührt.

## Nach 1.1.43: Kleinere und zuverlässigere Updates (18. Dezember 2026)

Windows-Updates können jetzt als kleineres Delta-Paket geladen werden,
abgebrochene Downloads setzen mit der vorhandenen Teil-Datei per HTTP-Range
fort, und der Update-Dienst versucht unterbrochene Downloads im Hintergrund
automatisch weiter (3/6/12/24/30 s, höchstens fünf Versuche). Android bleibt
beim vollständigen signierten APK. Details und Belege:
[Docs/UpdateAccess-20261218.md](Docs/UpdateAccess-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen (FPS/Wärme/Adreno) offen; 2 (Laserzirkel-Bögen)
  erledigt; 3 (Koop-Zugang) umgesetzt und belegt, echte Zwei-Geräte-Abnahme
  offen; 4 (kleinere/zuverlässigere Updates) umgesetzt und belegt, echte
  Android-In-App-Update-Abnahme und ein echter Delta-Upload offen;
  5 (Zweitwaffen im Laden/HUD), 6 (Statusanzeigen barrierefrei),
  7 (Leistung/Qualitätsstufen), 8 (Einstieg/Wiedereinstieg),
  9 (Brandmauer-Mod) und 10 (Audio-Feinschliff) bleiben offen.
- `WS2UpdateCheck.h/.cpp`: optionales Delta-Asset
  `WiesbadenSurvivors2-<basis>-to-<ziel>-Windows-x64-delta.zip` im Feed
  (gleicher fester Download-Root, Digest/Größe geprüft);
  `SelectWindowsDelta` liefert es nur bei exakt passender installierter
  Basisversion und wenn es kleiner als das vollständige ZIP ist. Das Paar aus
  Windows-ZIP + Android-APK bleibt Pflicht.
- `Tools/package_windows_delta.py`: deterministisches Delta-ZIP mit nur
  geänderten/neuen Laufzeitdateien, entfernten Dateien und
  `WS2_DELTA.json` (`ws2-delta-1`, Basis-/Zielversion, Hashes, Größen);
  `Tools/release_all.py` baut das Delta aus dem vorherigen gestagten
  Release-Ordner und nimmt höchstens ein Delta-Asset in Upload/Prüfung auf
  (`SHA256SUMS.txt` bleibt unverändert).
- `WS2UpdateApplyScript.h` + `Apply-WS2Update.ps1/.cmd`: Das geprüfte Delta
  legt den PowerShell-Helfer (per Python-Test aus dem Header extrahiert und
  ausgeführt) samt vorbelegtem
  `.cmd` im Update-Ordner ab. Er prüft Manifest, Pfade (kein `..`/absolut),
  Basis- und Ziel-Hashes, rollt bei Fehler zurück, ist idempotent und startet
  optional die App neu. Keine automatische Installation.
- `WS2UpdateResume.h` + `FWS2UpdateArchive`: stabile `<paket>.part`-Datei,
  Append bei vorhandener Teil-Datei, `Range: bytes=N-`, Prüfung von Status
  206/`Content-Range`, Fallback ohne Range bei 200/416/falscher Range,
  Löschen korrupter Teil-Dateien, SHA-256-Prüfung im ThreadPool vor dem
  Verschieben; Teil-Datei bleibt bei Abbruch und beim App-Ende erhalten.
- Hintergrund: `FTSTicker` (1 s) startet nach Abbruch automatisch den
  nächsten Versuch mit Backoff; Statuszeile meldet Unterbrechung, Knopf
  `WIRD GELADEN …`, danach `ERNEUT VERSUCHEN`; manueller Lauf setzt den
  Zähler zurück. Android bleibt beim vollen APK/Installer-Vertrag.
- Geprüft: Editor-Build `RELEASE_BUILD_OK` (Exit 0); Automation 128/128
  `Success` inkl. neuem `WS2.Update.ResumeAndRetry` und erweitertem
  `WS2.Update.PairedRelease`/`VerifiedArchive`; Python 208 Tests OK
  (`test_update_delta.py` 9 Tests OK, `test_android_update_install.py` 13 OK);
  Headless-Loopback-Proof `Tools/run_update_resume_proof.py` →
  `UPDATE_RESUME_PROOF_OK`: Delta gewählt (nicht Voll-ZIP/APK), Abbruch nach
  333.843 Bytes, automatischer Retry mit `Range: bytes=333843-` und 206,
  Größe/Hash verifiziert, keine `.part` mehr, Apply-Skript ändert Test-Basis
  korrekt; zweites Szenario „Server ignoriert Range“ → Fallback frisch ohne
  Range → verifiziert. `git diff --check` und `--check-docs` grün. Belege:
  `Docs/evidence/updateaccess-20261218/`.
- Grenzen: kein neues Release/Tag gebaut, Tag `v1.1.43`,
  `Dist/Release-1.1.43` und veröffentlichte Pakete unberührt; kein echtes
  Delta-Asset auf GitHub; keine echte Android-Geräte-Abnahme; `.cmd`-Wrapper
  nicht per Doppelklick in gepackter Installation geprüft; kein echter
  GitHub-Abbruch und kein Resume nach vollständigem App-Neustart live,
  nur Loopback (Abbruch + Retry in derselben Sitzung) und Automation.

## Nach 1.1.43: Koop-Zugang mit Einladungscode, QR und Serverliste (18. Dezember 2026)

LAN-Koop ist leichter zugänglich: Der Gastgeber sieht in der Wartelobby einen
kurzen Einladungscode, die Adresse und einen QR-Code; Gäste können den Code
oder die IP bei `VERBINDEN` eingeben. `LAN SUCHEN` sammelt jetzt alle
gefundenen LAN-Runden in einer auswählbaren Liste. Der bestehende automatische
Wiederverbindungsversuch inklusive Host-Wechsel bleibt erhalten. Details und
Belege: [Docs/LanAccess-20261218.md](Docs/LanAccess-20261218.md).

- **Fortschritt der Verbesserungsliste:** 1 (Android-Fokus-Pause) umgesetzt,
  echte Gerätemessungen (FPS/Wärme/Adreno) offen; 2 (Laserzirkel-Bögen)
  erledigt; 3 (Koop-Zugang) umgesetzt und belegt, echte Zwei-Geräte-Abnahme
  offen; 4 (kleinere/Delta-Updates), 5 (Zweitwaffen im Laden/HUD),
  6 (Statusanzeigen barrierefrei), 7 (Leistung/Qualitätsstufen),
  8 (Einstieg/Wiedereinstieg), 9 (Brandmauer-Mod) und 10 (Audio-Feinschliff)
  bleiben offen.
- `WS2LanInviteCode.h/.cpp`: 14-stelliger Code `XXXX-XXXX-XXXX` aus IPv4,
  Port und CRC-8 (Crockford-Base32, 60 Bit); Decode akzeptiert Kleinbuchstaben,
  Leerzeichen, fehlende Bindestriche, optionales `WS2-` sowie `O`/`I`/`L`;
  falsche Prüfsumme/Version/Port werden abgelehnt.
- `WS2LanQr.h/.cpp` + `SWS2LanInviteQr`: eigener QR-Encoder (Version 1-L,
  Byte-Modus, 21x21, Maske 0, bis 17 Byte) für den Code; Wartelobby zeigt
  Code, Adresse und QR mit vier Modulen Ruhezone, Lobby-Text nennt Code und
  Adresse. Referenzmatrix gegen Python `qrcode` geprüft.
- `WS2LanLobbyRules.h`: `ParseDiscoveryReply` (nur routbares IPv4+Port,
  Loopback abgelehnt), `AddDiscoveredHost` (Dedupe, Sortierung, max. 6).
  `LAN SUCHEN` sammelt 5 s (`-ws2listwindow=`), zeigt `BEITRETEN IP · Arena`;
  `-ws2discover=` bleibt mit Auto-Join und bisherigen Trace-Zeilen unverändert.
- `JoinLan`/`DirectLanJoinAddress`: Code wird zu `IP:Port` aufgelöst
  (`LAN INVITE decoded`); ungültige Codes werden mit Lobby-Hinweis abgelehnt.
  Reconnect-Hinweise nennen zusätzlich den Einladungscode.
- Geprüft: Editor-Build `RELEASE_BUILD_OK` (Exit 0); Automation 127/127
  `Success` (neu `WS2.Network.LanAccess.InviteCode` und
  `WS2.Network.LanAccess.ServerListAndQr`); `Tools.test_lan_tools` 84 Tests OK;
  `python Tools/test_lan_invite.py` → `LAN_INVITE_ACCESS_OK`; Headless-
  Loopback-Proof `Tools/run_lan_lobby_proof.py --invite-code` → `pass: true`,
  `invite_code_decoded: true` mit Code `2ZR0-000P-SEER` (Host und Gast
  bestehen Wartelobby/Start). Belege:
  `Docs/evidence/lanaccess-20261218/`.
- Grenzen: kein echtes WLAN/zwei echte Geräte; Serverliste und neue Lobby-
  Elemente nicht visuell/geklickt geprüft; QR nicht mit Kamera gescannt;
  Reconnect/Host-Wechsel nicht neu auf echtem LAN durchgespielt.
  Veröffentlichte Pakete, Tag `v1.1.43` und `Dist/Release-1.1.43` unberührt.

## Nach 1.1.43: Laserzirkel-Bögen fair (18. Dezember 2026)

Der Laserzirkel zeigt zwei rotierende Schnittbögen (je 43°, 180° versetzt,
480°/s) und trifft nur noch Gegner auf diesen sichtbaren Bögen. Darstellung
und serverautoritative Trefferprüfung nutzen dieselbe Geometrie. Details und
Belege: [Docs/LaserOrbit-20261218.md](Docs/LaserOrbit-20261218.md).

- `WS2WeaponVisualProfile.h`: gemeinsame Bogen-Geometrie (`IsOnLaserOrbitArc`,
  `LaserOrbitSweepFraction`, `LaserOrbitArcSweepFraction`).
- `WS2WeaponComponent.cpp`: nur `laserzirkel` nutzt `SustainLaserOrbit`;
  Schaden je Prüfung `Damage * CheckInterval / AttackInterval`,
  `CheckInterval = max(0,04 s, AttackInterval / 16)`. Andere Auren und Kisten
  bleiben unverändert.
- `WS2Crowd.h/.cpp`: `FLaserOrbitState` je Besitzer (max. 8), Tick-Sweep über
  das Zeitfenster (gekappt auf `max(0,4 s, 10 * Intervall)`), Lifesteal auf
  Folgeschnitte, getrennte Schützen-/Waffenherkunft, Aufräumen bei
  `RemovePlayer`/`ClearAll`/totem Besitzer; Proof `-ws2laserproof`.
- `WS2WeaponEffects.cpp`, `WS2WeaponVisualProfile.cpp`,
  `WS2WeaponVisualTypes.h`: zwei Bögen aus derselben Geometrie, ein eigener
  replizierter Orbit-Effekt je Pawn (`LaserOrbitOwner`) mit Zentrierung auf
  die lebende Besitzerposition, Lebensdauer aus dem Auffrischfenster und
  bevorzugte Aufnahme in den Netz-Snapshot.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Automation 125/125 `Success`
  inkl. neuem `WS2.Combat.LaserOrbit.ArcDamage` und angepasstem
  `WS2.Combat.WaveReport.FirePaths`; Headless-Proof (Editor `-game -nullrhi`,
  Kampagnen-Proof, `laserzirkel` Tier 1, `-ws2laserproof`) Exit 0:
  `laser_checks=380 laser_arc_hits=203 laser_ring_enemy_checks=505
  laser_ring_noarc_checks=302 laser_damage_dealt=56.6`,
  `CAMPAIGN PROOF COMPLETE wave=1`.
- Grenzen: kein Android-Gerät/Emulator und kein echter LAN-Koop-Lauf mit zwei
  Laserzirkel-Besitzern für diese Änderung; die zwei Bögen wurden nicht per
  Screenshot geprüft (Headless-Proof). Veröffentlichte 1.1.43-Pakete, Tag
  `v1.1.43` und `Dist/Release-1.1.43` bleiben unverändert.

## Nach 1.1.43: Android-Fokus-Pause (18. Dezember 2026)

Solo-Läufe pausieren auf Android bei App-Pause/Fokusverlust und laufen beim
Zurückkehren ohne Zeitsprung weiter; die Figur stirbt im Hintergrund nicht.
Details und Belege: [Docs/FocusPause-20261218.md](Docs/FocusPause-20261218.md).

- `WS2FocusPause.cpp`/`WS2FocusPause.h`: `IsApplicationForeground()` (Desktop
  `FApp::HasFocus()`, Android `FAppEventManager::IsGameInFocus() &&
  !IsGamePaused()`).
- `WS2PlayerController`: Android-Hintergrund-/Vordergrund-Callbacks pausieren
  vor der Suspension und setzen danach fort; Desktop pollt weiter; Koop
  (`NM_Standalone`-Prüfung) ruft nie `SetPause`. Proof `-ws2focuspauseproof`.
- Geprüft: Editor-Build `RELEASE_BUILD_OK`; Android-arm64-Shipping-C++/Link
  erfolgreich (Gradle-APK-Schritt lokal nicht ausgeführt); Automation 124/124
  `Success` inkl. `WS2.Menu.FocusLossPause`; Headless-Proof `FOCUSPAUSE RESULT
  PASS hold=PASS resume=PASS poll=PASS` (4 s Pause: Welt/Welle/Spieler/Gegner/HP
  unverändert, danach 1,319 s Weltzeit in 1,400 s Wandzeit); LAN-Loopback-Proof
  Host+Client `pass: true`.
- Grenzen: kein Android-Gerät/Emulator-Lauf für diese Änderung; veröffentlichte
  1.1.43-Pakete, Tag `v1.1.43` und `Dist/Release-1.1.43` bleiben unverändert.

## Release 1.1.43 (17. Dezember 2026)

Version 1.1.43 macht Effekte, Statusanzeigen, Untergründe und Kamera deutlich
lesbarer: Giftblick („böser Blick“) feuert einen kräftigen, länger sichtbaren
Gelb-Limetten-Doppelstrahl mit Augenfunkeln, heller Mitte und Einschlagfunken;
Gift, Brand, Verlangsamung, Markierung und Betäubung zeigen sich als Bodenring
und Partikel am Gegner (auch bei Mitspielern über den Net-Snapshot); der helle
Boden-Wash ist durch einen dunklen Ton ersetzt (rund 17 % Deckkraft,
Fallback-Helligkeit 1,85 → 1,60); das Topdown-Framing ist mit Faktor 0,90
10 % näher. Details: [Docs/Release-1.1.43.md](Docs/Release-1.1.43.md),
[Docs/Release/v1.1.43/NOTIZEN.md](Docs/Release/v1.1.43/NOTIZEN.md),
[Docs/Release/v1.1.43/evidence/INDEX.md](Docs/Release/v1.1.43/evidence/INDEX.md).

**Code:** `WS2WeaponEffects.cpp` (Toxin-Strahl breiter/heller, Augenfunkeln,
Einschlagstern, `bOwnerBeam` für eigene Strahlen, `Lifetime(Fx)`),
`WS2WeaponVisualProfile.cpp` (0,36 s Giftblick-Lebensdauer),
`WS2Crowd.h`/`WS2Crowd.cpp`/`WS2EnemyMotionRender.cpp` (`StatusFlags` im
Net-Snapshot, `EnsureEnemyStatusMeshes`, `DrawEnemyStatus`),
`WS2Arena.cpp` (Wash `{28, 24, 20, 44}`, `BrightnessMul` 1,60),
`WS2CombatCameraFraming.h` (`CameraDistanceScale = 0.90`). Version:
`Config/DefaultGame.ini` `ProjectVersion=1.1.43` / `Tag=v1.1.43`,
`Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.43` /
`StoreVersion=60`, `WS2WhatsNew.cpp` Eintrag 1.1.43.

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.43.zip` (SHA-256
`57C1C41C7FB5285FAFED390A76F5FABF51B1959F14A140D7935924B41A391619`,
479.187.535 Bytes), Debug-Symbole (75.429.134 Bytes, SHA-256
`DAFF5C3CBEE4488F847E920DE1186B9B5C7009D5B2A68376896E1205E451699D`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`706867A03037E1D3C5C8215774A049EC04BE91C95D85B932D92D7C1F12C5B2CB`);
Android-ARM64-APK `C:/WS2-Android-1.1.43/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `41BFF1C69BDD5FBD95375BE8134F5025C35C159A7298FA773FFFF42BF4C1F83B`,
322.948.091 Bytes, Versionscode 60, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36; Spiegel `Dist/Android-1.1.43` und
`Dist/WiesbadenSurvivors2-1.1.43-Android-arm64.apk`). Release-Build
`PASS shipping`, `PASS editor`, `PASS buildcookrun`, `Android package
verified`, Update-Simulation 1.1.42 → 1.1.43 bestanden,
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.43 (not published)`
(`Build/release_all_1.1.43_local.log`).

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.43.log`), Exit 0. Proof-Läufe gegen die
finale Shipping-EXE (`Build/run_batch15.sh`, `Build/proof_1143_final/`):
`WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540 und 800×450 mit
`closeInside=1 heading=1`, Auto-Schließen `elapsed=19.9 solo=1 result=PASS`;
Titel 16:9, 21:9 und 1280×720 Touch `fails=0` mit „Version 1.1.43“; Kamera
(`camera`, `camera_persist`, `camera_alley`), Telegraph (Welle 1 4/4 `serial=5`,
Welle 9 Schlussblock 2/2 `serial=191`, Beschwörer 4/4), Bosse (8/24) und HUD
(8 Aufnahmen) bestanden. David-Läufe mit `-ws2hero=david` (16:9 `warmerdamm`,
21:9 `kurpark`) zeigen dunkleren Boden und nähere Kamera. Giftblick-Proof:
45 Waffen gefeuert, `proj_giftblick.png` zeigt Doppelstrahl und Gift-Ring mit
Bläschen; `proj_frost.png` zeigt Brand-/Betäubungsring. Giftblick als Zweitwaffe ist separat belegt (Lauf 21 gegen die finale Shipping-EXE, Exit 0): Kauf im ersten Laden (`SHOP pick=[0] kind=weapon id=giftblick`, `WEAPON CARRY ... slot=1 id=giftblick`), Hauptwaffe Dartpfeile; 7 `GIFTBLICK`-Feuerungen, 4× Strahl `slot=1`, 0× `SIGNAL PROTECT kind=beam` und 0× `SIGNAL PROTECT ... family=toxin slot=1`; `giftblick_secondary.png` zeigt Doppelstrahl durch den eigenen Schutzring mit Gift-Ring am Ziel (`traces/giftblick_secondary_proof.txt`). Android-Ersatzprüfung (kein physisches ADB-Gerät, AVD/Images nur x86_64): Im AVD `ws2-qa-116` (Android 16/API 36) APK installiert (`Success`, 1.1.43, Versionscode 60, `primaryCpuAbi=arm64-v8a`). Mit Software-GPU (`swiftshader_indirect`) gestartet (`pid=3280`, `GameActivity`), aber ohne Darstellung („No Vulkan driver found!“; `android/android_emulator_launch.png`). Mit `-gpu host` (Vulkan über NVIDIA GeForce RTX 5070 Laptop GPU) sichtbar gestartet: `pid=2996`, `GameActivity`, `VkInstance` und GPU-Decompression-Pipeline im Emulator-Log, Titelbildschirm mit „Version 1.1.43“ (`android/android_emulator_menu.png`). Beim Laden der Arena hing der Host-GPU-Emulator (Gast per `adb` nicht mehr erreichbar, Prozess nicht beendbar). Mit `-gpu lavapipe` (llvmpipe LLVM 21.1.2, Vulkan 1.4.318), 1280×720 und `-AllowSoftwareRendering` in `UECommandLine.txt` lief eine gespielte Runde auf der AVD-Kopie `ws2-qa-116b` (`pid=5093`, `GameActivity`): Einzelspieler → Leonidas → Kurpark, Welle 1; `android_emulator_gameplay_1.png` (16 s, 110/110 LP, 9 Gegner) und `android_emulator_gameplay_2.png` (10 s, 36/110 LP, 23 Gegner, 2 besiegt), Bewegung per `input swipe`; Logcat 0 Fatals (`traces/android_device_check.txt`). Evidence 88 Aufnahmen
und 11 Trace-Dateien + `INDEX.md`. Python-Gates: `package_windows_release.py
--version 1.1.43 --verify/--check-docs/--check-reproducible`,
`check_android_release.py --version 1.1.43`, `git diff --check`;
`check_release_workflow.py` → `RELEASE_WORKFLOW_PREFLIGHT_OK`.

**Veröffentlicht:** Am 17. Dezember 2026 über `Tools/release_all.py`
veröffentlicht (`publishedAt` 22:48:42 UTC = 23:48:42 MEZ, `isDraft=false`,
`isPrerelease=false`, sieben Assets) und mit `--verify-only` bestätigt
(`RELEASE_ALL_OK verified published release v1.1.43`); Logs
`Build/release_all_1.1.43_publish.log` und
`Build/release_all_1.1.43_verify.log`. Tag `v1.1.43` zeigt auf Commit
`6d98dbd` (Evidence/Doku in Teil-Commits gepusht, weil ein einzelner Push mit
175 MB Evidence mit „Connection was reset“ abbrach); dieser Nachtrag verschiebt
den Tag nicht. Release-URL:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.43

**Android-Gerätetest:** Umgebungsbedingt nicht möglich – kein physisches ADB-Gerät angeschlossen, vorhandene Emulator-Images nur x86_64. Die Ersatzprüfung im x86_64-Emulator belegt Installation und Start der arm64-APK (1.1.43, Versionscode 60), den Titelbildschirm mit „Version 1.1.43“ (`-gpu host`) und eine gespielte Runde in Kurpark, Welle 1 (`-gpu lavapipe` + `-AllowSoftwareRendering`, 1280×720; `pid=5093`): Timer, Gegner, LP, Material und Bewegung per `input swipe`, Logcat 0 Fatals. Der Host-GPU-Weg blieb beim Laden der Arena hängen. Nur ein Test auf einem realen ARM64-Telefon bleibt offen. Nachweis: `Docs/Release/v1.1.43/evidence/traces/android_device_check.txt`, `Docs/Release/v1.1.43/evidence/android/android_emulator_gameplay_1.png`, `android_emulator_gameplay_2.png`, `android_emulator_menu.png` und `android_emulator_launch.png`.

**Aufräumzustand:** Emulator, ADB-Daemon sowie die Hilfsprozesse `netsimd` und `crashpad_handler` sind beendet. Zwei QEMU-Prozesse aus den gescheiterten `-gpu host`-Versuchen bleiben hängen: `qemu-system-x86_64-headless` PID 27092 (ca. 5,3 GB Arbeitsspeicher) und PID 31260. `taskkill /F /T` (auch als Administrator) meldet „Von dieser Aufgabe wird momentan keine Instanz ausgeführt“, WMI/CIM-`Terminate` liefert `ReturnValue=2`, .NET `Process.Kill()` meldet „Zugriff verweigert“, PowerShell `Stop-Process -Force` lässt beide bestehen. Sie hängen mit dem Host-GPU-Treiberhänger beim Laden der Arena zusammen; ein Neustart von Windows beseitigt sie.

## Release 1.1.42 (17. Dezember 2026)

Version 1.1.42 ersetzt Kiosk-Manni durch den neuen Charakter **David**.
David trägt eine graue College-Jacke, dunkle Jeans und weiße Sneaker, steht
als statische 3D-Figur in der Arena und behält Mannis Spielwerte, die
Dienstpistole als Startwaffe und die Fähigkeitenmechanik; die Fähigkeit heißt
jetzt **Power-Paket** (Material, Heilung und Angriffstempo für nahe
Teammitglieder). Details:
[Docs/Release-1.1.42.md](Docs/Release-1.1.42.md),
[Docs/Release/v1.1.42/NOTIZEN.md](Docs/Release/v1.1.42/NOTIZEN.md),
[Docs/Release/v1.1.42/evidence/INDEX.md](Docs/Release/v1.1.42/evidence/INDEX.md).

**Figur:** `Art/scripts/prepare_david.py` erzeugt aus `model (17).glb`
(63.038.672 Bytes, SHA-256
`1FD9E2178F59FDF4D1EE24F6611ACE99CB35E2DD84A8DB9965AED9D987BAA741`) die
Dateien `Art/Export/Invasion/Meshy/David/SM_David.fbx` (11.800 Dreiecke,
170 uu, Arme um 74° abgesenkt) und `T_Base.png` (2048²); der Import läuft mit
`Tools/import_invasion.py -ws2david` nach
`Content/Art/Invasion/Meshy/David/SM_David.uasset` (+ `T_Base.uasset`,
`M_CharacterPBR.uasset`). Im Spiel laden `WS2PlayerPawn.cpp` (`BuildVisual`,
126 uu, Scale 0,741) und `WS2HeroPreview.cpp` (`StaticCharacter`) das statische
Mesh; `WS2PlayerController.cpp` nutzt `david` als Standardheld in den
Direkt-/Testwegen. Charakterdaten stehen in `Content/Data/characters.json` und
`Data/characters.csv` (interne Fähigkeits-ID `kiosk` bleibt).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.42.zip` (SHA-256
`30FF9CD82DFFCA5AA6BA6A283A6F7D541BC910A5F8C1A720AA975F9AC631AEED`,
479.186.998 Bytes), Debug-Symbole (74.910.165 Bytes, SHA-256
`548F61CF4B23BC7F517CE66801600A861720166F81C3B96B13250ACAC9B6BB73`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`FF7D694826E4AE15E8EE9209E109D9DC3DE1AA988469E0511AFA2B18F7D9B4D0`);
Android-ARM64-APK `C:/WS2-Android-1.1.42/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `1620F72306BC6958CCBB1E0C917573EC7ADCD26DB9AA116DDEE1961FE9515C2F`,
322.943.387 Bytes, Versionscode 59, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36; Spiegel `Dist/Android-1.1.42` und
`Dist/WiesbadenSurvivors2-1.1.42-Android-arm64.apk`). Release-Build
`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s` /
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.42 (not published)`
(`Build/release_all_1.1.42_local.log`), Android `Android package verified`
(`C:/WS2-Android-1.1.42/android-package.json`), Update-Simulation
1.1.41 → 1.1.42 bestanden (Update-ZIP 580.981.096 Bytes, 30 Einträge).

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.42.log`), Exit 0. Proof-Läufe gegen die
finale Shipping-EXE (`Build/run_batch14.sh`, `Build/proof_1142_final/`):
`WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540 und 800×450 mit
`closeInside=1 heading=1`, Auto-Schließen `elapsed=19.9 solo=1 result=PASS`;
Titel 16:9, 21:9 und 1280×720 Touch `fails=0`; Kamera (`camera`,
`camera_persist`, `camera_alley`), Telegraph (Welle 1 4/4 `serial=5`,
Welle 9 Schlussblock 2/2 `serial=207`, Beschwörer 4/4), Bosse (8/24) und HUD
(8 Aufnahmen) bestanden. Titel 16:9 und Kamera beendeten ihren Parallel-Lauf
nach bestandener Prüfung nicht im Zeitrahmen und wurden einzeln mit frischem
Profil und Exit 0 wiederholt. David-Läufe mit `-ws2hero=david` (16:9
`warmerdamm`, 21:9 `kurpark`, Exit 0) zeigen `HERO VISUAL hero=david
mesh=SM_David static=1 height=126.0 scale=0.741 material=M_CharacterPBR`,
`PLAYER JOIN ... hero=david` und `RUN START ... hero=David`; Aufnahmen
`david/david_hero.png` und `david/david_hero_wide.png` zeigen David mit HUD
„David“ und Fähigkeit „Power-Paket“. Evidence 81 Aufnahmen + 8 Trace-Auszüge
+ `INDEX.md`. Python-Gates grün: `package_windows_release.py
--verify/--check-docs/--check-reproducible`, `check_character_evidence.py`,
`check_progression.py`, `check_lobby_ui.py`, `check_doves_and_darts.py`,
`check_android_release.py --version 1.1.42`, `git diff --check`;
`check_release_workflow.py` mit `GITHUB_TOKEN` →
`RELEASE_WORKFLOW_PREFLIGHT_OK`.

**Veröffentlicht:** Am 17. Dezember 2026 über `Tools/release_all.py`
veröffentlicht und mit `--verify-only` bestätigt:
`RELEASE_ALL_OK v1.1.42 published and verified (7 assets)` und
`RELEASE_ALL_OK verified published release v1.1.42`
(`Build/release_all_1.1.42_publish.log`,
`Build/release_all_1.1.42_verify.log`). Release öffentlich mit sieben Assets
(Windows-ZIP 479.186.998 Bytes, Android-APK 322.943.387 Bytes, Debug-Symbole,
Engine-Extras, `WiesbadenSurvivors2-1.1.42-Windows-x64.sha256` 109 Bytes,
`WiesbadenSurvivors2-1.1.42-Android-arm64.sha256` 111 Bytes,
`SHA256SUMS.txt` 220 Bytes), alle mit Größe und SHA-256 geprüft. URL:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.42

## Release 1.1.41 (17. Dezember 2026)

Version 1.1.41 bringt ein neues Titelbild und ein neu angeordnetes
Titelmenü: Das Gruppenbild mit dem Wiesbadener Team füllt den Hintergrund,
das Menü liegt kompakt in drei Reihen am unteren Rand, Logo und Studio
stehen oben links, der QR-Hinweis sitzt oben rechts; die Figuren bleiben
frei sichtbar. Details:
[Docs/Release-1.1.41.md](Docs/Release-1.1.41.md),
[Docs/Release/v1.1.41/NOTIZEN.md](Docs/Release/v1.1.41/NOTIZEN.md),
[Docs/Release/v1.1.41/evidence/INDEX.md](Docs/Release/v1.1.41/evidence/INDEX.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.41.zip` (SHA-256
`9EAC91CD88A6DBA04657769F15A4D00556614626444C2F7FB732B19FBA885F37`,
476.874.915 Bytes), Debug-Symbole (74.848.675 Bytes, SHA-256
`8EA90E0D285617895281FC09FC67492CC086A38CA96D0F90569B32D78AD04DEA`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`CE5ED3E18CD3AB66F12A48AC07A11997F22B7F695B1E48DE91D40141292AA3DD`);
Android-ARM64-APK `C:/WS2-Android-1.1.41/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `DBACA4F4493CE3E21E19F3E4DF4E7153E57976C6BD2DACBC263B245719CB3F23`,
320.427.131 Bytes, Versionscode 58, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36; Spiegel `Dist/Android-1.1.41` und
`Dist/WiesbadenSurvivors2-1.1.41-Android-arm64.apk`). Release-Build
`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s` /
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.41 (not published)`
(`Build/release_all_1.1.41_local.log`), Android `Android package verified`
(`C:/WS2-Android-1.1.41/android-package.json`), Update-Simulation
1.1.40 → 1.1.41 bestanden. Für Platz auf D: wurden alte Build-Ordner
(`WS2-Update-Sim-1.1.30` bis `-33`, `WS2-Android-1.1.31` bis `-33`) nach
`C:/WS2-Archive-Build` verschoben, nichts gelöscht.

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.41.log`), Exit 0, darunter
`WS2.Movement.EnemyPassThrough`. Proof-Läufe gegen die finale Shipping-EXE
(`Build/run_batch13.sh`, `Build/proof_1141_final/`): `WHATSNEW PROOF DONE
fails=0` bei 1920×1080, 960×540 und 800×450 mit `closeInside=1`,
Auto-Schließen `elapsed=19.9 solo=1 result=PASS`; Titel 16:9, 21:9 und
1280×720 Touch `fails=0` (Dock-Buttons 50 px bzw. 50,6 px hoch); Kamera
(`camera`, `camera_persist`, `camera_alley`), Telegraph (Welle 1 4/4,
Welle 9 Schlussblock 2/2 `serial=193`, Beschwörer 4/4), Bosse (8/24) und
HUD (8 Aufnahmen) bestanden. Wellen-, Kamera- und Boss-Lane liefen nach
Timing-Schwankungen im Parallel-Lauf einzeln mit frischem Profil; alle
Ergebnisse stammen von derselben finalen EXE. Evidence 79 Aufnahmen +
7 Trace-Auszüge + `INDEX.md`. Python-Gates grün:
`package_windows_release.py --verify/--check-docs/--check-reproducible`,
`check_character_evidence.py`, `check_progression.py`, `check_lobby_ui.py`,
`check_doves_and_darts.py`, `check_android_release.py --version 1.1.41`,
`git diff --check`; `check_release_workflow.py` mit `GITHUB_TOKEN` →
`RELEASE_WORKFLOW_PREFLIGHT_OK`.

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.41 published and verified (7 assets)`
(`Build/release_all_1.1.41_publish.log`, Exit 0; `--verify-only` →
`RELEASE_ALL_OK verified published release v1.1.41`,
`Build/release_all_1.1.41_verify.log`; Windows-ZIP, Android-APK,
Debug-Symbole, Engine-Extras, zwei Sidecars und `SHA256SUMS.txt`). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.41

## Release 1.1.40 (17. Dezember 2026)

Version 1.1.40 behebt die blockierte Bewegung: Spielfiguren bleiben nicht mehr
an Gegnern hängen und laufen wieder durch lebende Gegner hindurch. Gegner
werden dabei nicht verschoben; Arena-Wände, Gegner-Trennung und
Kontaktschaden bleiben erhalten. Details:
[Docs/Release-1.1.40.md](Docs/Release-1.1.40.md),
[Docs/Release/v1.1.40/NOTIZEN.md](Docs/Release/v1.1.40/NOTIZEN.md),
[Docs/Release/v1.1.40/evidence/INDEX.md](Docs/Release/v1.1.40/evidence/INDEX.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.40.zip` (SHA-256
`5153AD08D28F9B4AC573508C9E9CFCCE7274D469984989864E995D8AE74C67A5`,
476.896.377 Bytes), Debug-Symbole (75.459.475 Bytes, SHA-256
`9FB7B36DEB2C68B1EC7F311D381568EB55942053092F390494453D9B7C48ACBD`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`032EE92546591DDB911FD4552FB6F113FA12D21AF0019C7DEDE3AC7DE7860975`);
Android-ARM64-APK `C:/WS2-Android-1.1.40/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `CB19605EB72FBEEBAA620C4696A0FB7B0B238C9B2CA0A80847D551E195C17FAB`,
320.443.663 Bytes, Versionscode 57, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36; Spiegel `Dist/Android-1.1.40` und
`Dist/WiesbadenSurvivors2-1.1.40-Android-arm64.apk`). Release-Build
`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s` /
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.40 (not published)`
(`Build/release_all_1.1.40_local.log`), Android `Android package verified`
(`C:/WS2-Android-1.1.40/android-package.json`), Update-Simulation
1.1.39 → 1.1.40 bestanden. Der erste lokale Android-Versuch scheiterte an
vollem Laufwerk D: (nur 1,2 GB frei); nach Auslagern alter Build-Ordner nach
`C:/WS2-Archive-Build` lief der Paketbau durch.

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.40.log`), Exit 0, darunter
`WS2.Movement.EnemyPassThrough` und `WS2.Movement.HitchSafety`. Proof-Läufe
gegen die finale Shipping-EXE (`Build/run_batch12.sh`,
`Build/proof_1140_final/`): `WHATSNEW PROOF DONE fails=0` bei 1920×1080,
960×540 und 800×450 mit `closeInside=1`, Auto-Schließen
`elapsed=19.8/19.9/19.8 solo=1 result=PASS`, Schließen per Klick und außerhalb;
Titel 16:9, 21:9 und 1280×720 Touch `fails=0`; Kamera, Telegraph, Bosse (8/24)
und HUD (8 Aufnahmen) bestanden. Evidence 75 Aufnahmen + 7 Trace-Auszüge +
`INDEX.md`. Python-Gates grün: `package_windows_release.py
--verify/--check-docs/--check-reproducible`, `check_character_evidence.py`,
`check_progression.py`, `check_lobby_ui.py`, `check_doves_and_darts.py`,
`check_android_release.py --version 1.1.40`, `git diff --check`;
`check_release_workflow.py` mit `GITHUB_TOKEN` →
`RELEASE_WORKFLOW_PREFLIGHT_OK`.

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.40 published and verified (7 assets)`
(`Build/release_all_1.1.40_publish.log`, Exit 0; `--verify-only` →
`RELEASE_ALL_OK verified published release v1.1.40`,
`Build/release_all_1.1.40_verify.log`; Windows-ZIP, Android-APK,
Debug-Symbole, Engine-Extras, zwei Sidecars und `SHA256SUMS.txt`). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.40

## Release 1.1.39 (17. Dezember 2026)

Version 1.1.39 behebt den blockierenden „Was ist neu“-Dialog auf Android:
Der Schließen-Knopf bleibt auch auf kleinen Bildschirmen sichtbar, die
Hinweisliste scrollt. Das Fenster schließt per Schaltfläche **Schließen**,
Android-Zurück/ESC, Tippen außerhalb und beim Start nach 20 Sekunden von
selbst; ein erneut geöffnetes Fenster bleibt offen. Details:
[Docs/Release-1.1.39.md](Docs/Release-1.1.39.md),
[Docs/Release/v1.1.39/NOTIZEN.md](Docs/Release/v1.1.39/NOTIZEN.md),
[Docs/Release/v1.1.39/evidence/INDEX.md](Docs/Release/v1.1.39/evidence/INDEX.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.39.zip` (SHA-256
`F3142F7741B173FC26A266759AC4EF568215E4A3B3B6159458A2C1A7FA90C0F1`,
476.892.566 Bytes), Debug-Symbole (74.882.116 Bytes, SHA-256
`4152267467B45D237D87E30F4B8EA3D325ED0684B4DB556A775FE0617A5D1C07`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`4E7F1F574AD6102EF6605A16EAC37AB9F9455BC3CDE97405CD617505352962BC`);
Android-ARM64-APK `C:/WS2-Android-1.1.39/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `C08FCD38B153D99526B5D2212806DF1C161F76EC8723CABF7DBBA6E2956C76E3`,
320.440.243 Bytes, Versionscode 56, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36; Spiegel `Dist/Android-1.1.39` und
`Dist/WiesbadenSurvivors2-1.1.39-Android-arm64.apk`). Release-Build
`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s` /
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.39 (not published)`
(`Build/release_all_1.1.39_local.log`), Android `Android package verified`
(`C:/WS2-Android-1.1.39/android-package.json`), Update-Simulation
1.1.38 → 1.1.39 bestanden.

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.39.log`), Exit 0. Proof-Läufe gegen die
finale Shipping-EXE (`Build/run_batch11.sh`, `Build/proof_1139_final/`):
`WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540 und 800×450 mit
`closeInside=1`, Auto-Schließen `elapsed=19.8/19.9/19.8 solo=1 result=PASS`,
Schließen per Klick und außerhalb; Titel 16:9, 21:9 und 1280×720 Touch
`fails=0`; Kamera, Telegraph, Bosse (8/24) und HUD (8 Aufnahmen) bestanden.
Evidence 75 Aufnahmen + 6 Trace-Auszüge + `INDEX.md` aus genau diesem finalen
Build. Python-Gates grün: `package_windows_release.py
--verify/--check-docs/--check-reproducible`, `check_character_evidence.py`,
`check_progression.py`, `check_lobby_ui.py`, `check_doves_and_darts.py`,
`check_android_release.py --version 1.1.39`, `git diff --check`;
`check_release_workflow.py` mit `GITHUB_TOKEN` →
`RELEASE_WORKFLOW_PREFLIGHT_OK`.

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.39 published and verified (7 assets)`
(`Build/release_all_1.1.39_publish.log`, Exit 0; `--verify-only` →
`RELEASE_ALL_OK verified published release v1.1.39`,
`Build/release_all_1.1.39_verify.log`; Windows-ZIP, Android-APK,
Debug-Symbole, Engine-Extras, zwei Sidecars und `SHA256SUMS.txt`). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.39

## Release 1.1.38 (17. Dezember 2026)

Version 1.1.38 behebt die im laufenden Spiel gefundenen Punkte aus 1.1.37:
Normale Wellen zeigen ihre Spawn-Vorwarnung wieder als Wellen-Spawn, der
Schlussblock bleibt dem Roster-Rest vorbehalten; HUD-Zeilen und Boss-Leiste
überlagern sich nicht mehr und lange Zahlen passen in den Rahmen; die
3rd-Person-Kamera weicht Wänden, Häusern, dem Arena-Rand und engen Gassen aus
und bleibt über Neustarts erhalten; alle acht Bosse sind texturiert und
animiert. Details:
[Docs/Release-1.1.38.md](Docs/Release-1.1.38.md),
[Docs/Release/v1.1.38/NOTIZEN.md](Docs/Release/v1.1.38/NOTIZEN.md),
[Docs/Release/v1.1.38/evidence/INDEX.md](Docs/Release/v1.1.38/evidence/INDEX.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.38.zip` (SHA-256
`4779CEEB63F3678EBD5B0ADA0DEB3271DFF2A361FDF7156907230ACA98FFA65F`,
476.891.686 Bytes), Debug-Symbole (75.581.648 Bytes, SHA-256
`44F48C5A105247C49A6978A33D58D8323DEA428B47238ECC0B19131771207A06`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`3425FC5F0186E1669777DB8963538BE25D1E3FC3EAC833CD7C8AC56044C2CBDF`);
Android-ARM64-APK `C:/WS2-Android-1.1.38/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `6EF496F784B8313E27E1CA9EB73238F0CF068D106C42819D18CDF16C907E6F8E`,
320.434.343 Bytes, Versionscode 55, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36; Spiegel `Dist/Android-1.1.38` und
`Dist/WiesbadenSurvivors2-1.1.38-Android-arm64.apk`). Release-Build
`RELEASE_BUILD_OK steps=3 attempts=3 waited=0s` /
`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.38 (not published)`
(`Build/release_all_1.1.38_local.log`), Android `Android package verified`
(`C:/WS2-Android-1.1.38/android-package.json`), Update-Simulation
1.1.37 → 1.1.38 bestanden. Drei Android-Clang-Fehler
(`-Werror,-Wunreachable-code-loop-increment` in `WS2PlayerController.cpp`,
`WS2ReleaseUiProof.cpp`, `WS2ArenaCamera.cpp`) wurden an der Ursache behoben
und danach neu gebaut.

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.38.log`), Exit 0. Proof-Lauf gegen die
finale Shipping-EXE (`Build/run_batch10.sh`, `Build/proof_1138_final/`):
Kamera, Kamera-Persistenz und Innenstadt-Gasse `result=PASS fails=0`; Welle 1
`frames=4 of=4`, Welle 9 Schlussblock `frames=2 of=2`, Beschwörer
`frames=4 of=4`; `BOSS PROOF DONE bosses=8 frames=24`; 8 HUD-Stressaufnahmen
(16:9/21:9); Titel 16:9 und 21:9 `fails=0`. Evidence 69 Dateien + `INDEX.md`
aus genau diesem finalen Build. Python-Gates grün:
`package_windows_release.py --verify/--check-docs/--check-reproducible`,
`check_character_evidence.py`, `check_progression.py`, `check_lobby_ui.py`,
`check_doves_and_darts.py`, `git diff --check`; `check_release_workflow.py`
(mit `GITHUB_TOKEN`) → `RELEASE_WORKFLOW_PREFLIGHT_OK` inklusive Android-Gate
für `Dist/Android-1.1.38`.

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.38 published and verified (7 assets)`
(`Build/release_all_1.1.38_publish.log`, Exit 0; `--verify-only` →
`RELEASE_ALL_OK verified published release v1.1.38`,
`Build/release_all_1.1.38_verify.log`; Windows-ZIP, Android-APK,
Debug-Symbole, Engine-Extras, zwei Sidecars und `SHA256SUMS.txt`). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.38

## Release 1.1.37 (17. Dezember 2026)

Version 1.1.37 bringt Brotato-artige Vorab-Spawnhinweise (Warnfläche mit
wachsendem Kern, 0,64 s Wellen-Beats, 0,24 s Schlussblock, 0,64 s Beschwörer),
die HUD-Zeile „VORWARNUNG · N GEGNER · X.Y s“, korrigierte Infotexte
(„SCHLUSSBLOCK · LETZTE GEGNER“, „Alive / max Peak“, „FPS Ø“), Texturen und
Animationen für die Bosse, die persistierte 3rd-Person-Kamera in den Optionen
und den Button „Nach Update suchen“ im Titelmenü. Details:
[Docs/Release-1.1.37.md](Docs/Release-1.1.37.md),
[Docs/Release/v1.1.37/NOTIZEN.md](Docs/Release/v1.1.37/NOTIZEN.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.37.zip` (SHA-256
`78519BD1E6A8E923F6CC15D4B6B07AC3054E60053F888CFEFC33B4CA4B68927E`,
476.857.344 Bytes), Debug-Symbole (75.322.724 Bytes, SHA-256
`55670DA100BADCFDC6608EA20EE6E4084355457A0836E648473D321F08E55581`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`C4666525047504017D0DB12EFD2E7830A287539B68A365854D12ADC13772A503`);
Android-ARM64-APK `D:/WS2-Android-1.1.37/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `CBB1A58BC488CF406D90A715939C00FD21A3C9C2626E9E772EA25B714994C387`,
320.406.723 Bytes, Versionscode 54, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3`
/ `BUILD SUCCESSFUL` (`Build/release_all_1.1.37_local.log`), Android `Android
package verified` (`D:/WS2-Android-1.1.37/android-package.json`),
Update-Simulation 1.1.36 → 1.1.37 bestanden (`RELEASE_ALL_LOCAL_OK ... not
published`, `Build/release_all_1.1.37_local.log`).

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.37.log`), darunter
`WS2.HUD.CatchUpTelegraph.Feedback` und `WS2.HUD.WaveClock.Modes` mit den neuen
Vorwarnzeit-, Kern- und HUD-Text-Prüfungen. Boss-Texturen:
`Art/scripts/gen_boss_textures.py` (16 PNG,
`Art/Export/Bosses/boss_texture_manifest.json`), Import
`[import_boss_textures] BOSS TEXTURE IMPORT OK textures=16`
(`Build/boss_texture_import.log`). Python-Gates grün:
`check_character_evidence.py`, `check_progression.py`, `check_lobby_ui.py`,
`check_doves_and_darts.py`, `git diff --check`; `check_release_workflow.py`
(mit `GITHUB_TOKEN`) → `RELEASE_WORKFLOW_PREFLIGHT_OK` inklusive Android-Gate
für `Dist/Android-1.1.37` (Spiegel von `D:/WS2-Android-1.1.37`),
`Build/check_release_workflow.out`.

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.37 published and verified (7 assets)`
(`Build/release_all_1.1.37_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.37

## Release 1.1.36 (17. Dezember 2026)

Version 1.1.36 ergänzt für alle 45 Waffen eine fünfte Stufe (T4, insgesamt
225 Stufen). T4 erscheint ab Welle 16 im Shop und als Meilenstein-Upgrade der
Startwaffe, macht 1,25× T3-Schaden (2 Dezimalen), kostet 2,0× T3 und erstattet
22 Material. HUD-Rang 5, Solo-Checkpoint und Content-Proof sind abgedeckt.
Das historische TTK-Ziel ≤ 4,0 s wurde auf den aktuellen Datenstand (904,8
Elite-HP, 45 Waffen) fortgeschrieben: T4-Median 17,15 s vs. T3 21,67 s
(Faktor 0,79); Gate 0,70–0,85× T3. Details:
[Docs/Release-1.1.36.md](Docs/Release-1.1.36.md),
[Docs/Waffen-Weiterentwicklung.md](Docs/Waffen-Weiterentwicklung.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.36.zip` (SHA-256
`C78912D58EEBEAA313490E628FC4393011B93CF7C2E5DA21B91A211D65A1E59E`,
454.764.521 Bytes), Debug-Symbole (74.711.152 Bytes, SHA-256
`4AE063380F9C151C25B6A6F6BD4BA3AF2B53589AFA76FC72F549107ECEBA3E48`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`ABF83B6C29CA922A7C88B7B671462CCD17F1129CD04E4807EAFDBB9770373C17`);
Android-ARM64-APK `D:/WS2-Android-1.1.36/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `852CA5AE878F9B79A4D17C49572F3664565E8BEAFA6F516149248643DCD32612`,
297.856.787 Bytes, Versionscode 53, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3`
/ `BUILD SUCCESSFUL` (`Build/release_all_1.1.36_local.log`), Android `Android
package verified` (`D:/WS2-Android-1.1.36/android-package.json`), Update-Simulation
1.1.35 → 1.1.36 bestanden (`RELEASE_ALL_LOCAL_OK ... not published`).

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 124/124 Success,
0 Fail (`Build/automation_full_1.1.36.log`, Zeile 5220), darunter
`WS2.Balance.TtkWindows` (2552), `WS2.Gameplay.Merchant.HeroWeapons` (3281),
`WS2.Gameplay.Merchant.TierFive` (3323),
`WS2.Gameplay.Merchant.WeaponPriceBands` (3329),
`WS2.Solo.Checkpoint.TierFive` (5126) und `WS2.UI.Shop.RankFive` (5162).
Waffen-Content-Proof `-ws2arms=1`: 225/225 Stufen gefeuert, davon 45 T4
(`Build/t4_proof/weapon_matrix.json`). Python-Gates grün:
`weapon_balance.py --check` (`PASS 45 weapons, 225 tiers`), 7
`WeaponBalanceGateTests`, `check_cpp_balance.py`, `check_wave_balance.py`.
Auf den Stand 1.1.36 nachgezogen (17.12.2026, nur Werkzeuge/Doku/lokaler
`Dist`-Spiegel, kein neuer Release): `Tools/check_progression.py` → PASS
(`Build/progression-check.md`), `Tools/check_doves_and_darts.py` → `RESULT PASS`
(`Build/doves-darts-check.md`), `Tools/check_release_workflow.py` →
`RELEASE_WORKFLOW_PREFLIGHT_OK` inklusive Android-Gate für
`Dist/Android-1.1.36` (Spiegel von `D:/WS2-Android-1.1.36`).
Nachkontrolle 17.12.2026: Automationstests erneut 124/124 Success, 0 Fail
(`Build/automation_full_1.1.36_verify.log`, Zeile 5231).

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.36 published and verified (7 assets)`
(`Build/release_all_1.1.36_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.36

## Release 1.1.35 (17. Dezember 2026)

Version 1.1.35 ist ein Hotfix auf 1.1.34. Behoben: Gegner werden nicht mehr
durch Spielerbewegung verschoben oder seitlich um den Spieler verteilt.
Dazu kommen die neue Auto-Zielsuche mit Sichtlinie, Hysterese und
Salvenbindung sowie gestaffelte Shop-Reroll-Preise (Basis 5 + 2 × Welle,
+50 % je Reroll, Deckel 500, getrennt pro Spieler und Shop).
Details: [Docs/Release-1.1.35.md](Docs/Release-1.1.35.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.35.zip` (SHA-256
`D3A6449FBEE89AAFBA56D5E9E3FBB969CB75EF04BE9741C69982A6F6C4922AC0`,
454.761.237 Bytes), Debug-Symbole (75.483.947 Bytes, SHA-256
`66AD426B93DFED7821A7D64CE5812368EA107249A5F13D958FE87A0589EDBE1E`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`FDB9B98779749C649E4072CA673DFBDA84DC1FA32D12BD5D2EB58519BA991C1E`);
Android-ARM64-APK `D:/WS2-Android-1.1.35/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `44B500EC609FBEAD817EB748FBDE634EB1936BD3AD3390DB92BAE804E438F89`,
297.852.871 Bytes, Versionscode 52, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3`
/ `BUILD SUCCESSFUL` (`Build/release_all_1.1.35_local.log`), Android `Android
package verified` (`D:/WS2-Android-1.1.35/android-package.json`), Update-Simulation
1.1.34 → 1.1.35 bestanden (`RELEASE_ALL_LOCAL_OK ... not published`).

**Tests:** Editor-Build `Result: Succeeded`; Automationstests 120/120 Success,
0 Fail (`Build/automation_full_1.1.35.log`, Zeilen 2408 und 5197), darunter
`WS2.Movement.EnemyBlock` mit der Ring-Regression (3420),
`WS2.Combat.AutoAim` (3210), `WS2.Combat.Melee.RangeAndImpact` (2933),
`WS2.Combat.Boss.ArenaStates` (2679) und
`WS2.Network.Intermission.IndividualRewardsAndShop` (3774).

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.35 published and verified (7 assets)`
(`Build/release_all_1.1.35_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.35

## Release 1.1.34 (17. Dezember 2026)

Version 1.1.34 baut auf 1.1.33 auf. Neu: neuer Titelbildschirm mit
Wiesbadener Skyline unten und Wolkenhimmel über dem Horizont, neue
Gegner-Kollision (Spielfiguren werden an Gegnern gebremst und gleiten an
ihnen entlang, statt sie zu verschieben), einheitliches UI-Design mit
Texturen und zentrierten Menüs sowie die Jasmin-und-Henry-Seite.
Details: [Docs/Release-1.1.34.md](Docs/Release-1.1.34.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.34.zip` (SHA-256
`534884FD6CBD028CB016DCE8EE6F85EDCE0D5F5F81A349A43338B03E1D3AEA76`,
454.763.240 Bytes), Debug-Symbole (75.401.182 Bytes, SHA-256
`3E08252198C5067F8A2A477801768AD639438420E4DB6822135FA64511F2B6A7`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`6E49F4CB49024B121C24049DC94D289589D2499792B09EF519DA6DBB34D94E45`);
Android-ARM64-APK `D:/WS2-Android-1.1.34/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `5540C288AD55B1AA47A718F8B4A82DDDA8B25D6B06C4AF9E96C7352A58B3EAC4`,
297.856.015 Bytes, Versionscode 51, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3`
/ `BUILD SUCCESSFUL` (`Build/release_all_1.1.34_local.log`), Android `Android
package verified` (`D:/WS2-Android-1.1.34/android-build.log`), Update-Simulation
1.1.33 → 1.1.34 bestanden (`RELEASE_ALL_LOCAL_OK ... not published`).

**Tests:** Editor-Build `Result: Succeeded`
(`Build/edit_build_1134_final.log`); Automationstests
`WS2.Movement.EnemyBlock`, `WS2.Movement.HitchSafety` und
`WS2.Combat.Crowd.KesselGaps` bestanden (`Build/automation_movement_1134.log`);
Titel-UI-Test 1280 × 720 und 1024 × 768: 62 PASS, 0 FAIL
(`Build/uitest_load_1280.log`, `Build/uitest_load_1024.log`); Menütest
`pass=1 fails=0` (`Build/menu_test_1134.log`); Shop-Klicktest `pass=1`
(`Build/shop_test_1134.log`).

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.34 published and verified (7 assets)`
(`Build/release_all_1.1.34_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen). Release:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.34

## Release 1.1.33 (17. Dezember 2026)

Version 1.1.33 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.33
Tag `v1.1.33` zeigt auf den Release-Commit im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein.
Neu: Buttonmapping mit Geräte-Auswahl für Tastatur, Gamepad und Touch,
Gamepad-Layout, Touch-Layout-Vorschau und Schließen der Auswahl mit
Android-Zurück/ESC; dunkle Projektil-Konturen, größere Touch-/Shop-Bedienung,
Jasmin mit Henry in der Vorschau und später Horden-Schub ab Welle 16.
Details: [Docs/Release-1.1.33.md](Docs/Release-1.1.33.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.33.zip` (SHA-256
`7C1142725CFCA5AB950ACC1AB4398F591E5051D111CF187554F36A24EB7F07FE`,
454.252.841 Bytes), Debug-Symbole (74.929.567 Bytes, SHA-256
`4778AFE635BDAD5BAEF9C45F0068AE9C577CCA855726568CC730C1C16F6081A7`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`A9B2FC58E1AA842690BA74E539364AC974B3993FE4AB645B74EEF0D2A6F1FA5D`);
Android-ARM64-APK `D:/WS2-Android-1.1.33/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `C1B61184234BEED87C5445D4793FB4CB2E7DF585B28958E5EFD7B0B9D58C518B`,
297.341.943 Bytes, Versionscode 50, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3` /
`BUILD SUCCESSFUL` (`Build/release_all_1.1.33_local.log`), Android `Android
package verified` (`D:/WS2-Android-1.1.33/android-build.log`), Update-Simulation
1.1.32 → 1.1.33 bestanden (`RELEASE_ALL_LOCAL_OK ... not published`).

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.33 published and verified (7 assets)`
(`Build/release_all_1.1.33_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen).

**Android-Gerätetest (17.12.2026 nachgetragen):** Poco F7 Pro (`f030379a`,
Modell `24117RK2CG`, Android 17, 3200 × 1440) mit der 1.1.33-APK (Code 50)
aktualisiert; keine FATAL-/ANR-Einträge. Buttonmapping-Tabs, Auswahl-Overlay,
Schließen per Android-Zurück und Touch-Größe 100/115/130 % funktionieren.
Befunde: Tab „Tastatur & Maus“ rechts abgeschnitten; Gamepad-Layout überlappt
stark (Schulter-links-Button unter L-Stick/Back/Start, „Gamepad Y“ unter X/B,
„B Zurück“ läuft aus dem Chip); Touch-Vorschau und In-Game-Touch-Labels
überlappen (Schelle/Ausweichen/Fähigkeit/Schießen/Neuwerfen,
Vorwärts/Rückwärts). Belege: `Build/android_1.1.33_device/`.

**Proof-Bot 1.1.33 (17.12.2026):** Frische Läufe in
`Build/playtest_horde_20261217/final_v1133/` (Bollwerk ranged Seed 81201,
Petra melee Seed 2026, 60 Hz, 20 Wellen): beide Sieg W20. Ranged identisch zum
1.1.32-Late-Surge-Lauf (3363 Kills, HP 373,38, 1094,03 s); Melee mit neuem
Headless-Kiting 4331 Kills, HP 339,00, 973,67 s, Schaden 1526,67 (vorher
8261,84). Roster-HP-Pool 1.146.515,5 → 1.187.993,3 (+3,62 %); W16–W20
+2,16 % bis +10,84 % (W20-Min-HP 157,2 → 176,4). Audit:
`Build/playtest_horde_20261217/audit_final_v1133.txt`.

## Release 1.1.32 (16. Dezember 2026)

Version 1.1.32 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.32
Tag `v1.1.32` zeigt auf den Release-Commit im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein.
Neu: Späte Nahkampf-Horden ab Welle 13 (+5 % HP je Welle, Welle 20: +40 %),
Splitterlinge skalieren ab Welle 13 mit; Waffen, Basis-HP und Wellen 1–12
bleiben wie in 1.1.31. Details: [Docs/Release-1.1.32.md](Docs/Release-1.1.32.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.32.zip` (SHA-256
`3945873FCEE41D882582345C294742057559169DF393D177A87A603B8E4859D9`,
454.222.809 Bytes), Debug-Symbole (75.175.975 Bytes, SHA-256
`908625D14557762BFE2FFD592D26C7FF1F60D788CAD08E3529D3529F6126AFD3`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`DC446AA3B341B8D96EBC652F586C4E40ABAA23E8FAA6E21912A1D809E5046955`);
Android-ARM64-APK `D:/WS2-Android-1.1.32/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `29DADDDD9A8805A9AC57796D58EFBD0A0B6FA05C79010FC12C226918F718C5CF`,
297.284.411 Bytes, Versionscode 49, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3` /
`BUILD SUCCESSFUL` (`Build/release_all_1.1.32_local.log`), Paket `--verify`
bestanden (`Build/package_verify_1.1.32.log`), Android `Android package
verified` (`D:/WS2-Android-1.1.32/android-build.log`), Update-Simulation
1.1.31 → 1.1.32 bestanden (`RELEASE_ALL_LOCAL_OK ... not published`).

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.32 published and verified (7 assets)`
(`Build/release_all_1.1.32_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen).

**Messbeleg:** Proof-Läufe `Build/playtest_horde_20261216/final_v1132_20261216/`
(Ranged Bollwerk Seed 81201 und Melee Petra Seed 2026 gewinnen Welle 20),
Auswertung `audit_final_v1132.txt`, Bericht
[Docs/Combat-Balancing-2026-12-16.md](Docs/Combat-Balancing-2026-12-16.md).

## Release 1.1.31 (16. Dezember 2026)

Version 1.1.31 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.31
Tag `v1.1.31` zeigt auf den Release-Commit `51a19b3` im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein. Der Stand enthält Schadenszahlen über Gegnern (normal weiß, Krit gelb, schwarze
Kontur), die Horden-Balance, das bereinigte Titelmenü ohne Tanzmodus und die
helleren Arena-Böden. Details: [Docs/Release-1.1.31.md](Docs/Release-1.1.31.md).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.31.zip` (SHA-256
`479917E3EEAC5FF2A1B739119A1A33B9552E1080B794A8968B22C042D6643A20`,
454.222.692 Bytes), Debug-Symbole (75.664.123 Bytes, SHA-256
`97F5152331E92105E7BEA0741F23BF2EFEF1516EE2D7F77C807985900F777C68`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`6EB3D9678B2B44E072D7455E002B0EE3FB625CBFBEE68941ADE3CA0FFFC48C5C`);
Android-ARM64-APK `D:/WS2-Android-1.1.31/WiesbadenSurvivors2-Android-arm64.apk`
(SHA-256 `B22394927078926076E85717BDD547989D6661A5E0CD810461A1E7F95FC03E09`,
297.284.911 Bytes, Versionscode 48, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36). Release-Build `RELEASE_BUILD_OK steps=3 attempts=3` /
`BUILD SUCCESSFUL` (`Build/release_all_1.1.31_local.log`), Paket `--verify`
bestanden (`Build/package_verify_1.1.31.log`), Android `Android package
verified` (`D:/WS2-Android-1.1.31/android-build.log`), Update-Simulation
1.1.30 → 1.1.31 bestanden (`RELEASE_ALL_LOCAL_OK ... not published`).

**Veröffentlicht:** `RELEASE_ALL_OK v1.1.31 published and verified (7 assets)`
(`Build/release_all_1.1.31_publish.log`, Exit 0; Windows, Android, Debug-Symbole,
Engine-Extras und Prüfsummen).

**Sichtbeleg Schadenszahlen:** `Build/damage_numbers_proof_20261216/damage_numbers.png`
(Editor-Spiel: weiße „5“ und gelbe „8“ mit schwarzer Kontur über dem Gegner)
und `shipping_damage_numbers.png` (gepackter Shipping-Build: weiße „5“-Zahlen
und gelbe „8“ mit schwarzer Kontur).

## Release 1.1.30 (16. Dezember 2026)

Version 1.1.30 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.30
Tag `v1.1.30` zeigt auf den Release-Commit im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein; das Release steht unter „Latest“.
Version 1.1.30, Android-Versionscode 47. Details:
[Docs/Release-1.1.30.md](Docs/Release-1.1.30.md).

**Neu (veröffentlichtes 1.1.30-Paket):** Waffen auf ×0,78 im letzten Schritt
(gegenüber 1.1.28 im Schnitt rund 58 %), Gegner-HP gegenüber 1.1.28 bei 27 von
28 Typen auf etwa das 2,12- bis 2,25-Fache (Brut ×3,6), deutlich weniger
Fernkampfgewichte und größere
Läufer-/Brut-/Schlurfer-Gruppen für Hordenkiten; Titelmenü mit
Fokus-Highlight, Laden-Button und Meshy-Titelgrafiken (Logo, Button, Panel,
Wolke, Sonne; Beschriftungen in Atkinson Hyperlegible Bold), hellere
Arena-Böden; farbige, kleinere Waffenmodelle und waffenindividuelle
FX/Projektile; sichtbare Schraffur für Summons und Boss-Adds; Ein-Schirm-Shop;
Guardian-Aura auch für Bosse. Kein Tanzmodus.

**Behobener Android-Defekt:** `TickFocusPause` rief
`FPlatformApplicationMisc::IsThisApplicationForeground()` auf; die Funktion ist
auf Android nicht implementiert und beendete 1.1.28/1.1.30 nach etwa zwei
Sekunden per Fatal Error. Jetzt nutzt die Fokus-Pause `FApp::HasFocus()`
(Desktop unverändert, Android sicherer Standard).

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.30.zip` (SHA-256
`DD4D50391D820799491679C5C9C554D7D42F71B517CD43C4A0078CB2EC92B061`, 456.402.994
Bytes), Debug-Symbole (74.645.613 Bytes, SHA-256
`DC919714858B82EDD483AB56731306C1AC23284543A5D35EA7AC63DB92F1CA88`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`D35948A2A3255A81A660D934C2942223DED6F53DBEC105864A47C7A54903003B`);
Android-ARM64-APK `WiesbadenSurvivors2-1.1.30-Android-arm64.apk` (SHA-256
`0C0662868FFA178B8B33A8F59F2867537E46C07E2770965D168EA8D898360B62`,
299.822.135 Bytes, Versionscode 47, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36). Windows-BuildCookRun `RELEASE_BUILD_OK steps=3 attempts=3` /
`BUILD SUCCESSFUL` (`Build/release_build_1.1.30_final.log`), Paket `--verify`
bestanden (`Build/package_verify_1.1.30_final.log`), Android
`Android package verified` (`Build/android_1.1.30_fix.log`).

**Android-Gerätetest:** Poco `f030379a` (Modell `24117RK2CG`, Android 17/API 37,
arm64-v8a), `ANDROID_ARM64_ACCEPTANCE_OK` (`Build/android_device_1.1.30.json`).
Die finale APK wurde als Update installiert (`versionName=1.1.30`,
`versionCode=47`, `minSdk 26`, `targetSdk 36`); Titelmenü, Solo-Start per Touch,
Welle 1 und Händler nach Welle 1 liefen ohne Fatal Error und ohne Exit der App
(Belege `Build/android_1.1.30_device/title_fixed.png`,
`gameplay_fixed.png`, `logcat_fixed_run.txt`). Die Originaldaten auf dem Poco
(`Saved`, `UECommandLine.txt`) wurden wiederhergestellt und 1.1.30 startet mit
dem alten Profil (`title_fixed_restored_saved.png`).

**Grenzen:** Android nur auf diesem einen Gerät geprüft; kein vollständiger
Wellenlauf, kein Android-LAN/Online über zwei Geräte, keine Leistungsmessung
auf dem Telefon. Die Fokus-Pause unterbricht Solo-Läufe auf Android nicht (Stand 1.1.30; mit dem Quellstand nach 1.1.43 behoben, siehe [Docs/FocusPause-20261218.md](Docs/FocusPause-20261218.md)).
Adreno-Vulkan meldet vorhandene Shader-/Pipeline-Warnungen, die das Spiel nicht
mehr beenden. Windows-Automation (116 Tests) und Sichtbelege stammen vom
Guardian-Fix vor dem Android-Startfix; der Fix selbst ändert nur die
Plattformabfrage in `TickFocusPause`.

**Review-Nachtrag:** Der Tanzmodus (Code, Assets, Musik, Options-Karte und
15 Einmal-Skripte) wurde aus dem Quellstand entfernt; Guardian-Fix und die
Boss-Arena-Tests bleiben. Die alten Titel-Platzhalter samt Font-/PIL-Generatoren
wurden durch Meshy-Grafiken ersetzt. **TTK-Nachtrag (nur Quellstand):** Die
Grenzen im Balance-Check sinken von 45 s/60 s auf 30 s (Welle 20 mit Pistole
T3) bzw. 40 s (wellengerechte Pistole); Elite-Wache (205 → 145), Kolosswache
(208 → 140) und Panzer (126 → 120) haben entsprechend weniger Basis-HP. Damit
sinkt die langsamste wellengerechte Pistolen-TTK von 58,18 s (Kolosswache,
Welle 12, T2) auf 39,37 s (Panzer, Welle 7, T1; Kolosswache Welle 12: 39,16 s)
und die Welle-20-TTK der Kolosswache von 41,84 s auf 28,16 s.
`python Tools/check_wave_balance.py` besteht mit dem neuen Stand; Details im
Nachtrag von [Docs/Combat-Balancing-2026-12-16.md](Docs/Combat-Balancing-2026-12-16.md).
Die veröffentlichten 1.1.30-Pakete bleiben unverändert (205/208/126 HP,
Tanzmodus, alte Titel-Grafiken); ein neuer Build/Release für den bereinigten
Stand steht aus. Editor-Build und Titel-Sichtbeleg sind neu erstellt
(`Build/editor_build_1.1.30_review.log`, `Build/TitleReview2_small.jpg`),
`WS2.Combat.Boss.GuardianAura` läuft weiter auf `Result={Success}`
(`Build/automation_guardian_review.log`). Nach dem TTK-Nachtrag erneut:
Editor-Build `RELEASE_BUILD_OK` (`Build/editor_build_1.1.30_ttk.log`),
Guardian-Test `Result={Success}` (`Build/automation_guardian_ttk.log`),
Balance-Check Exit 0, Doku-Check `DOC_ARTIFACTS_OK` (`Build/docs_check_ttk.log`),
`git diff --check` Exit 0.

**Horden-Nachtrag (nur Quellstand):** Zusätzlich zum TTK-Nachtrag erhöht der
Quellstand die Wellen-Picks (`StandardRosterPicks` 50 + 8·Welle,
`BossAccompanimentPicks` 28/42/56/75) und `MaxAliveCap` auf 1024 (vorher 896).
Die Range-Gewichte sinken auf 0,1–0,3 (vorher 0,2–0,6); die Packs von
`charger`, `ghost`, `leech`, `spliter` und `vampire` wachsen von 2 auf 3,
`charger`/`spliter` steigen auf 30/24, die Kern-Horden `runner`/`swarm`/`walker`
auf 130/120/100. Waffen- und Gegner-Schaden bleiben unverändert. Im
deterministischen 20-Wellen-Check (Seed 1984) steigen die Spawns von 5.313 auf
6.624 (+24,7 %), jede Welle hat mehr Spawns, Mehrfach-Pack-Horden und
Kern-Horde (Faktor 1,14–1,32, Grenze 1,35); der Fernkampf-Anteil sinkt von
21 (0,40 %) auf 8 (0,12 %) Spawns (höchster Wellenanteil 1,4 % → 0,4 %),
die Kern-Horden von 3.814 auf 4.832 (+26,7 %) und die Mehrfach-Pack-Spawns von
4.680 auf 5.963 (90,0 %). Ohne Bosse steigt die Welle-20-Queue von 793 auf 992
(Alive-Cap 1.012 < 1.024); normale Kampagne maximale Queue 614, Alive-Cap
634. TTK-Grenzen 30 s/40 s bleiben grün (W20 Kolosswache 28,16 s; langsamster
Kill Panzer W7/T1 39,37 s). Nach dem Horden-Pass: Balance-Check Exit 0
(`Build/balance_check_horde.log`, Report `Build/gameplay-balance-check.md`),
Editor-Build `RELEASE_BUILD_OK` (`Build/editor_build_1.1.30_horde.log`),
`WS2.Combat.WaveEntry.RimBeats` und `WS2.Combat.Boss.GuardianAura` je
`Result={Success}` (`Build/automation_waveentry_horde.log`,
`Build/automation_guardian_horde.log`), 221 Python-Tests grün (1 übersprungen;
`Build/pytest_all_horde.log`, 73 relevante in `Build/pytest_horde.log`, inkl.
nachgezogener Test-Pins/Guard-Untergrenzen für den Waffenstand), Doku-Check
`DOC_ARTIFACTS_OK` (`Build/docs_check_horde.log`),
`git diff --check` Exit 0. Die veröffentlichten 1.1.30-Pakete bleiben unverändert
(alte Gewichte, Packs, Picks, `MaxAliveCap` 896, HP 205/208/126). Details und
Tabelle pro Welle in [Docs/Combat-Balancing-2026-12-16.md](Docs/Combat-Balancing-2026-12-16.md).

## Release 1.1.28 (15. Dezember 2026)

Version 1.1.28 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.28
Tag `v1.1.28` zeigt auf `6325529` im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein; das Release steht unter „Latest“.
Version 1.1.28, Android-Versionscode 45. Details:
[Docs/Release-1.1.28.md](Docs/Release-1.1.28.md).

**Neu:** Trefferbogen 0,55 s mit Ausblenden ab 35 %; alle 24 Boss-Phasen mit
Aufgabe, Gegenmittel und Musterregel (Ringlücke, schmale/breite Fächer,
Kreuzlücke, Steinlücke, seitlicher Charge); Fusionsrezepte im Shop mit
Fortschritt, Ziel, Shop-Markierung und Vorschau `Wird: …`/`Wird: Experiment`;
Online-Koop per öffentlicher IP und UDP-7777-Portfreigabe neben LAN;
`LAN_README.txt` beschreibt den Online-Weg.

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.28.zip` (SHA-256
`1B2C5D5A45A6F61FAE73F45FE96F0B6AB3BB93E2E634443F050E164D13359B9B`, 449.603.720
Bytes); Android-ARM64-APK `WiesbadenSurvivors2-1.1.28-Android-arm64.apk`
(SHA-256 `13BDF975A7B0E8952B91A1EA8D08EA357971859C65BE92E89087C14DC8AF7DC1`,
292.575.751 Bytes, Versionscode 45, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36). Windows-BuildCookRun `BUILD SUCCESSFUL`, Paket `--verify` und
`--check-docs` bestanden, 112 Automationstests `Success`, 0 `Fail`
(`Build/automation_full_1.1.28.log`), Android `Android package verified`
(`Build/android_1.1.28.log`).

**Grenzen:** Online braucht eine erreichbare öffentliche IPv4-Adresse mit
Portfreigabe UDP 7777; kein Matchmaking, kein Relay, kein Test über zwei echte
Netze und kein Android-Gerätetest. Die Boss-Aufgaben sind Hinweise und
Musterregeln, keine vollständigen neuen Arenazustände oder Gegner-KI.

## Veröffentlichtes Release 1.1.27 (15. Dezember 2026, 11:49)

Version 1.1.27 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.27
Tag `v1.1.27` zeigt auf `b34d4ef` im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein; das Release steht unter „Latest“.
Version 1.1.27, Android-Versionscode 44. Basis ist das veröffentlichte Release
1.1.26. Details: [Docs/Release-1.1.27.md](Docs/Release-1.1.27.md).

**Neu:** FPS-Zeile mit Zwei-Sekunden-Mittel in den Optionen; Effektdichte
VOLL/REDUZIERT/MINIMAL nur für sichtbare Effekte; kurze Android-Haptik für
Schaden, perfektes Ausweichen, Fähigkeit und Stufenaufstieg mit Schalter und
120-ms-Abstand; einmaliges „Was ist neu in 1.1.27“ im Titelmenü;
`Tools/check_muzzle_proof.py` mit Parser-Test und Doku; Railgun-Mündungsfeuer
ergänzt, Mündungssprite am Rohr verankert (`-Length*0.22+Motion*3.0` statt
`Length*0.32+Motion*7.0`), Proof im Shipping nutzbar mit 2,20-s-Vorlauf und
12-ms-Aufnahmezeitpunkt. Der Titel-Knopf „Was ist neu“ öffnet jetzt erneut
den 1.1.27-Dialog statt alter Hinweise zu 1.1.26 (`TitleButtonOpensDialog`,
Rückfall auf die Release-Notes-Seite bleibt).

**Geprüft:** Editor-Build und Windows-Shipping/BuildCookRun `PASS` /
`RELEASE_BUILD_OK steps=3`; 109 Unreal-Automationstests der früheren Suite
alle `Success`, nach den letzten Waffenänderungen
`WS2.Combat.Muzzle.ResolvedMovement` `Success`
(`Build/automation_muzzle_focus.log`), nach dem Render-Skalierungs-Fix
`WS2.Options.ResolutionScaleCycle` (inkl. Frischprofil-Fall) und
`WS2.Options.ResetAllDefaults` `Success` (`Build/automation_ui_fix.log`); nach dem Titel-Knopf-Fix
`WS2.WhatsNew.OncePerVersion` (inkl. `TitleButtonOpensDialog`),
`WS2.Options.EffectDensity`, `WS2.Options.ResolutionScaleCycle` und
`WS2.Options.ResetAllDefaults` alle `Success`
(`Build/automation_title_whatsnew.log`);
Paket-Proof aus dem entpackten Windows-ZIP mit sichtbarem Fenster: Exit 0,
29,2 s, 60/60 Aufnahmen, 0 schwarze Bilder, `MUZZLE_PROOF_OK weapons=45/45
chains=3/3 fused=5/5 shots=60/60 stream_counts=3x2 live_samples=12
live_max_streams=2 live_max_start_delta=0.712 live_max_tip_delta=0.000`;
Sichtbelege unter `Build/smoke-1.1.27/visual/index.md` (45 Waffen-Shots,
3 Ketten, 5 Fusionen, zwei getrennte Löschwasserströme in beiden Impulsen,
Spielkamera und Live-Phase, kompakter Ring mit Radius 56 / Höhe 60 / Scale 0,72,
20 Live-Frames bei Normalgeschwindigkeit ohne Unverwundbarkeit);
Paket-Smoke-Test Solo bis Welle 2, Exit 0, 10,2 s, Manifest 24/24 OK
(`Build/smoke-1.1.27/report.json`); Sichtprüfung der Oberflächen im finalen
Paket mit zwei Läufen und demselben frischen Profil („Was ist neu in 1.1.27“
beim ersten Start, erneutes Öffnen/Schließen über den Titel-Knopf, voller
Effektdichte-Zyklus VOLL→REDUZIERT→MINIMAL→VOLL mit Profilwerten, FPS-Zeile
live, zweiter Start ohne automatischen Dialog), beide Läufe regulär über
„Beenden“ geschlossen, Belege `Build/smoke-1.1.27/ui/index.md`; 25
Python-Tests bestanden; Windows-Paket
`--verify` und `--check-docs` bestanden; Android ARM64 Shipping aus demselben
Stand neu gebaut, `Android package verified`, `Tools/check_android_release.py`
bestanden.

**Gebaut:** Windows-Paket `Dist/WiesbadenSurvivors2-1.1.27.zip` (SHA-256
`7D3524041780BD5A9AB32DA20A970D0D3EE71A51DC215B2C2DE0749768D476CE`, 449.582.278
Bytes), Debug-Symbole (74.538.347 Bytes, SHA-256
`651D19D9ECE3563C673DAB2731ED055500252E2A837A690735FE0D72F4D207A2`) und
Engine-Extras (21.828.121 Bytes, SHA-256
`45D2E8CA77E0DF1FA21ED47EB08FD73B687509C7448019C65573B9238DE99DA4`);
Android-ARM64-APK `WiesbadenSurvivors2-1.1.27-Android-arm64.apk` (SHA-256
`2A70C0DCB1AA98A628650D7CB8DE032FBA8D3F2FB943FA077BCFE242F0E4111B`, 292.552.075
Bytes, Versionscode 44, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36).

**Nachgeholt:** Update-Simulation von 1.1.26 auf 1.1.27 gegen einen lokalen
Feed: alle sieben Schritte bestanden, kein zweiter Download. Beleg:
`Build/update-sim-1.1.26-to-1.1.27.json`. Upload mit Größe und Prüfsumme
gegengeprüft (`RELEASE_ALL_OK`, 7 Assets).

**Nicht geprüft:** Android-Gerätetest (Haptik, Installation, LAN), zwei echte
Rechner, Leistungsmessung der Effektdichte. Die Oberflächen
wurden auf Windows im sichtbaren 1280×720-Fenster vollständig gesichtet:
voller Effektdichte-Zyklus, erneutes Öffnen/Schließen von „Was ist neu“ über
den Titel-Knopf und zweiter Start mit demselben Profil (kein automatischer
Dialog, Titel-Knopf erreichbar), jeweils regulär über „Beenden“ geschlossen;
der Render-Skalierungs-Anzeigefehler (0 % auf frischem Profil) ist behoben. Der normale Live-Lauf zeigt nur den Start-Schlauch in
Welle 1; die Zwei-Schlauch-Bilder stammen aus dem Proof-Lauf mit sichtbarem
Fenster (Wellen pausiert, Held unverwundbar) und dessen Live-Phase.

## Veröffentlichtes Release 1.1.26 (15. Dezember 2026, 02:05)

Version 1.1.26 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.26
Tag `v1.1.26` zeigt auf `cb1755c` im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein. Der Branch enthält zwei Commits:
`ed8058f` (Mündung, Löschwasser, Ring, Kettenwaffen, Prüfwerkzeug) und
`cb1755c` (Shipping-Linkfix, Release-Dokumente, Paket-Hashes). Version 1.1.26,
Android-Versionscode 43. Basis ist das veröffentlichte Release 1.1.25.

**Neu:** Mündungsfeuer, Projektile, Kettenblitze und Löschwasserstrahlen starten
am vorderen Ende des gezeichneten Waffenmodells. Zwei Löschwasserwaffen halten
zwei Ströme; Wasser spritzt am getroffenen Gegner. Der Ring ist kompakter
(Radius 56, Höhe 60, Größe 0,72) und die gehaltene Waffe bleibt im Ring.
Kettenwaffen haben eigene Mündungsfunken und Blitzfarben. Details:
[Docs/Release-1.1.26.md](Docs/Release-1.1.26.md).

**Geprüft:** Editor-Build `PASS`; 107 Unreal-Automationstests alle `Success`
(neu: `WS2.Combat.WeaponRing.GripMount`); Laufzeitbeweis 60/60 Aufnahmen bei
1280×720 und 1024×768 mit Mündung = Modellvorderende 0,0000; zwei getrennte
Ströme im laufenden Wellenbetrieb; LAN-Client zeichnet beide Ströme aus beiden
Ringdüsen (`tip_delta=0.000`). Belege unter `Saved/WS2/MuzzleProof/`.

**Gebaut:** Windows-Shipping-Build und BuildCookRun `PASS`
(`BUILD SUCCESSFUL`); Android-ARM64-APK `Android package verified`
(Versionscode 43, SHA-256
`35001E5633C745BCBC3437B4AFE68D5403727F847DB31649255A40279B0EA772`); Windows-ZIP
`--verify` und `--check-docs` bestanden.

**Nachgeholt:** Paket-Smoke-Test aus dem Windows-ZIP: Manifest 24/24, Solo-Lauf
`kurpark` bis Welle 20 mit Sieg (`outcome=victory`, 571 Kills). Beleg:
`Build/smoke-1.1.26/report.json`. Update-Simulation 1.1.25 auf 1.1.26 gegen
einen lokalen Feed: alle sieben Schritte bestanden, kein zweiter Download.
Beleg: `Build/update-sim-1.1.25-to-1.1.26.json`. Upload mit Größe und
Prüfsumme gegengeprüft (`RELEASE_ALL_OK`, 7 Assets).

**Nicht geprüft:** Test mit zwei echten Rechnern, Android-Gerätetest,
Bildzeitmessung.

## Veröffentlichtes Release 1.1.25 (14. Dezember 2026, 23:00)

Version 1.1.25 ist öffentlich:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.25
Tag `v1.1.25` zeigt auf `c23f1af` im Branch
`ws2/gamefeel-1.1.25-20261214`. Das Release ist regulär, kein Entwurf und kein
Vorab-Release. Sieben Assets sind über die API geprüft: Größe und SHA-256
stimmen mit den lokalen Dateien überein. Zusätzlich liegt die feste APK
`WiesbadenSurvivors2-Android-arm64.apk` für den QR-Code im Release.

**Neu:** gepuffertes Ausweichen, sofortige Richtungswechsel im LAN, gruppierte
Instanz-Übergabe an Unreal, Waffentakt ohne Nachholschuss, Bewegung in
50-ms-Scheiben gegen Wanddurchstoß bei Rucken, Pause bei Fensterwechsel im
Solo-Lauf. Einordnung: [Studio-Review](Docs/AAA-Review-20261214.md),
Details: [Release-Notizen](Docs/Release/v1.1.25/NOTIZEN.md).

**Geprüft:** Umgebungscheck `UE59_BUILD_ENV_OK`; Shipping-, Editor- und
BuildCookRun-Stufe `PASS` mit `Result: Succeeded` und `BUILD SUCCESSFUL`;
15 Unreal-Automationstests alle `Success`; Windows-Paket `--verify` und
`--check-docs` bestanden; Android-ARM64-APK gebaut und paketgeprüft; Upload
über die GitHub-API mit Größe und Prüfsumme gegengeprüft (`RELEASE_ALL_OK`).

**Nachgeholt am 14. Dezember, 23:20:** Paket-Smoke-Test aus dem veröffentlichten
Windows-ZIP (Solo, `kurpark`, Start bis Welle 2): Welle 1 und Welle 2 als
Kampfbericht im Trace, Paket-Hash und 24/24 Manifestzeilen geprüft. Beleg:
`Build/smoke-1.1.25/report.json`. Update-Simulation 1.1.24 auf 1.1.25 gegen
einen lokalen Feed: alle sieben Schritte bestanden, kein zweiter Download.
Beleg: `Build/update-sim-1.1.24-to-1.1.25.json`.

**Nicht geprüft:** Sichtprüfung im laufenden Spiel, Bildzeitmessung, Test mit
zwei Rechnern, Android-Gerätetest.

## Kandidat 1.1.25: Spielgefühl aus der Codex-Sitzung (14. Dezember 2026, 22:10)

Der Branch `ws2/gamefeel-1.1.25-20261214` liegt im Worktree
`D:/WS2-FamilyFriendsBeta-1.1.23`. Commit `700c9e1` sichert den Stand aus
der Codex-Sitzung, Commit `a1d625a` behebt einen Buildfehler. Basis ist der
veröffentlichte Stand 1.1.24 (`b56a7b8`). Details:
[Release-Doku 1.1.25](Docs/Release-1.1.25.md).

**Neu:** gepuffertes Ausweichen bis 120 ms vor Ende der Abklingzeit mit
Auslösung beim Freiwerden, sofortige Richtungswechsel und Stopp im LAN mit
höchstens 20 Auffrischungen pro Sekunde, gruppierte Übergabe von Gegner-,
Projektil- und Effektinstanzen an Unreal, neuer Waffentakt ohne
Nachholschuss nach einem verspäteten Bild. Version 1.1.25, Android-Code 42.

**Geprüft:** Umgebungscheck `UE59_BUILD_ENV_OK`; Editor-Build `PASS editor`
mit `Result: Succeeded` (`Build/release_editor.log`); 13 Automationstests
alle `Success`, darunter `WS2.Movement.BufferedEvadeAndLanInput` und
`WS2.Combat.WeaponCadence` (`Build/automation-1.1.25.log`).

**Offen:** kein Shipping-Build, kein BuildCookRun, kein Paket, kein
Gerätetest, kein Zweigeräte-LAN, keine Sichtprüfung im laufenden Spiel, keine
Messung der Bilder pro Sekunde. Nicht veröffentlicht.

**Nächster Schritt:** Sichtprüfung im Editor, dann Paketpaar über
`Tools/package_lan_pair.py`, danach Tag und Release.

## Veröffentlichtes Release 1.1.24 (14. Dezember 2026)

Die [Geburtstagsedition 1.1.24](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.24)
ist seit 21:28:57 Uhr MEZ öffentlich und steht auf GitHub unter „Latest“.
Tag `v1.1.24` zeigt auf `f36932c068be2b0fe4afc3938f893ba588745731` auf
`ws2/integration-1.1.24-20261214`. GitHub meldet für alle acht Dateien die
lokal erwarteten Größen und SHA-256-Prüfsummen. Der feste QR-Download leitet
auf die APK von 1.1.24 und enthält dieselben signierten Bytes wie der
versionierte Download für den Updater.
Windows-ZIP und Android-APK wurden anschließend über ihre öffentlichen Links
vollständig heruntergeladen. Die Dateigrößen und die SHA-256-Werte beider
Downloads stimmen mit `SHA256SUMS.txt` und den lokalen Paketen überein.

**Online-Spiel:** Nicht implementiert. Die Multiplayer-Menüs und Discovery
arbeiten weiterhin über LAN (UDP 7779, Spielverbindung 7777). Die Internet-
Updateprüfung ist ein anderer Dienst und belegt kein Internet-Matchmaking.
Im Projekt sind keine EOS-/Online-Subsystem-Plugins, EOS-Produktdaten,
Anmeldung, Internet-Lobby oder Online-Sitzungssuche eingerichtet. Das lässt
sich grundsätzlich mit EOS-gestütztem P2P-Host plus Lobby/Session-Suche ohne
eigenen Dedicated Server umsetzen; benötigt aber EOS-Produktkonfiguration,
Login, Online-Lobby-/Sitzungssuche, einen P2P-NetDriver und Tests über
unterschiedliche Netze. Es gehört nicht zum 1.1.24-Kandidaten.

**Integriert:** Waffenfusion-Mutator samt fünf Rezeptmodellen und
Netzwerk-/Speicherzustand, stabilere Schussrichtung pro Waffenplatz,
Sylvia-Dart-Ziel/Flugdistanz, bewegungsgebundene Löschwasser-Mündung und eine
begrenzte animierte 3D-Invasionsvorschau im Titelmenü. Das Wiesbaden-Titelmotiv
wurde am 14.12. mit Meshy neu erzeugt (1536 × 864): Neroberg, Marktkirche,
Kurhaus und Team bleiben sichtbar; der freie Himmel enthält keine eingebrannten
UFOs oder Laser. Drei echte 3D-UFO-Meshes und ein einzelner Angriffslaser liegen
darüber. Das große UFO wurde nach der ersten Windows-Sichtprüfung abgesenkt, bis
es vollständig im Bild stand und der Laser an seiner Unterseite ansetzt. Das
alte rechteckige Himmels-Inset ist entfernt. Die Menüfläche links bleibt frei.
Die älteren
Charakterauswahl-, Spielhilfe-, Lobby-, Teil- und Markierungsänderungen sind
bereits im Stand 1.1.23.

**Prüfungen:** UE-5.9-Umgebungscheck, Editor- und Shipping-Build, Windows
BuildCookRun, Android-ARM64-Shipping-Paket, gezielte Unreal-Automation und
Werkzeugtests bestanden. Der Update-Ablauf Windows wurde mit lokalem Feed
simuliert. Der erste Durchlauf legte sein Testpaket im Benutzer-Updatecache ab;
das durch Hash identifizierte Testpaket wurde entfernt. `Tools/update_cycle_sim.py`
nutzt nun `-UserDir`, und die wiederholte Simulation bestand vollständig
inklusive Download, SHA-256, Paketpaar, Installation und Neustart ohne erneuten
Download. Der gepackte Zweiprozess-LAN-Proof bestand nach Verlängerung des
Prüffensters ebenfalls: Discovery, Join, Bewegung, Level, Wellenfortschritt,
Passmarker und sauberer Abbruch waren erfolgreich. Bericht:
`Saved/WS2/packaged_mp_proof.json`; Trace-Dateien in `Build/packaged_mp_*.log`.
Die neue Titelgrafik wurde mit UE 5.9 als Windows-Vorschau gebaut
(`F:\WS2-TitleScreen-Preview-20261214`); sichtbare Aufnahmen zeigten die Stadt,
drei animierte 3D-UFOs und den passend angesetzten Einzelstrahl. Der
abschließende UE-5.9-Cook baute die Grafik in beide Plattformpakete ein; der
Paarabgleich bestätigte die identischen 77 Spieldatendateien. Android wurde
nicht auf einem Gerät visuell abgenommen. Das Windows-Paket liegt in
`F:\WS2-Release-1.1.24-Final-20261214`, die Android-APK in
`F:\WS2-Android-1.1.24-Final-20261214`; Prüfsummen und Details stehen in
`Docs/Release/v1.1.24/NOTIZEN.md`.

**Abnahmegrenzen der Family-&-Friends-Beta:** Es gab keinen echten LAN-Lauf über
zwei PCs, keinen Android-LAN-Test auf einem physischen Gerät, keinen menschlichen
Mehrspieler-/Balance-Playtest und keine Android-Sichtabnahme. Der gepackte
LAN-Proof nutzte zwei Windows-Prozesse auf demselben PC. Der Poco-Test wurde auf
Wunsch vorerst ausgelassen. Der [Actions-Lauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/49374188378)
wartet auf einen selbstgehosteten `unreal-5.8`-Runner. Die Vorabprüfung des
Workflows bestand lokal. Die veröffentlichten Pakete stammen aus dem lokalen
Unreal-5.9-Build und wurden mit `Tools/release_all.py` hochgeladen und geprüft.

---

Historischer Stand: Family-&-Friends-Beta 1.1.23, veröffentlicht als reguläres
GitHub-Latest-Release `v1.1.23` (kein Pre-Release): Windows SHA-256
`257C93D12E7DC2497B27044D991643F80FE8C3F5285EDA9B14FC72177CC1F065`, Android
SHA-256 `CCE139FA248B15455BB03B695C80359C499129B77D081158C9C93706D078225E`.
Siehe Docs/Release-1.1.23.md.

# Historische Folgearbeit – 11. Dezember 2026, 17:57 Uhr

**Release-Status 19:08 Uhr:** 1.1.19 ist öffentlich unter `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.19`; beide Pakete wurden von GitHub vollständig gegengeladen und entsprechen den öffentlich geladenen SHA-256-Prüfsummen. 1.1.20 ist öffentlich und Latest unter `https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.20`. Auch die beiden 1.1.20-Pakete wurden vollständig öffentlich gegengeladen und stimmen mit `SHA256SUMS.txt` überein; Windows- und Android-URL sowie Latest-APK-Alias lieferten HTTP 200. Der Build stammt aus `360bc47df0c712d92a85258a8c13de73ef5ce404`, Windows und signiertes Android enthalten 74 identische Datendateien; ein gepackter Lobbytest mit zwei Prozessen über Loopback und die gesamte Unreal-Suite 87/87 bestanden, kein Geräte-LAN-Test. Log: `Build/automation-1120-final-20261211.log`. Pakete und Nachweis: `D:/WS2-Paket-1.1.20-20261211`; öffentlicher Gegencheck: `D:/WS2-Public-Download-Check-1.1.20-20261211-185933`. Vier echte Figurenbilder und zwei Arena-Aufnahmen sind auf der Release-Seite eingebunden.

**Android 18:47 Uhr:** Ein angeschlossenes Android-Gerät war per ADB erreichbar, aber gesperrt. Die lokal mit GitHub-Digest identische 1.1.19-APK wurde mit `adb install -r` erfolgreich über die vorhandene Version 1.1.17 installiert; das Gerät meldet danach `versionName=1.1.19`, `versionCode=36`. Keine sichtbare Bedienung, kein Spiel- oder LAN-Test im gesperrten Zustand.

**Screenshots:** Der echte 1.1.20-Testlauf nutzte zunächst die vorhandene Windows-Benutzerumgebung und endete in Niederlage. Da das Spiel beim Spielende das Profil speichert, kann dieser Lauf das lokale Spielprofil verändert haben; es wurde nichts zurückgesetzt. Weitere Testläufe nur mit zuverlässig isoliertem UserDir.

Neu hinzugekommen: Der Nahkampf-Kandidat `c17ffc3` ersetzt die frühere pauschale Reichweite 210 durch waffenabhängige 120–165 und reduziert Nahkampfschaden um 20 %, bei der schnellen Kettensäge um 30 %. Fernkampf bleibt unverändert. Editor-Build und komplette Suite 87/87 bestanden; ein automatisierter Windows-Lauf mit einfachem Messer, Start in Welle 3, maximal 40 Gegnern und ohne Einkäufe/Ausweichen erreichte 23 gleichzeitige Gegner und endete nach 16,8 Sekunden mit Tod. Das ist ein einzelner Prüfstand, keine vollständige Balance-Abnahme. Logs: `Build/automation-melee-followup-20261211.log` und `Build/melee-wave3-20261211.trace`.

Freebuffs statische Prüfung liegt in `D:/WS2-Freebuff-Codex/KOERPER-WAFFEN-AUSRICHTUNG-PRUEFUNG-20261211.md`. Sie nennt u. a. mögliche Abweichung der lokalen Körperausrichtung bei Serverkorrektur und einen vermuteten Rig-Nullfall auf Dedicated Server; letzterer ist nicht reproduziert, `HeroRig` wird regulär als Default-Subobject angelegt. Der zuvor gemeldete Replikations-Testharness wurde korrigiert und getestet. Armhaltung bei rückwärtigem Zielen, Android und echte LAN-Korrekturen bleiben Sicht-/Geräteprüfungen.

Der optische Wasser-Kandidat `b2fcb13` bindet Düse und Endpunkt fest an und lässt den Strahlkörper weich nachziehen. Editor-Build und drei gezielte Wasser-/Nahkampf-/Bewegungstests bestanden; eine Sichtprüfung läuft noch. Der serverseitige Startversatz bleibt gesondert offen und ist nicht durch die optische Änderung behoben. Beide Folgeänderungen gehören nicht zu den eingefrorenen 1.1.19-Paketen.

Release 1.1.19 wurde aus `63adbfb48389591f67e2c4fb95ddd5abab553f17` für Windows und Android gebaut. Der lokale Paketordner ist `D:/WS2-Paket-1.1.19-Final-20261211`.

Die Folgearbeit liegt auf `ws2/movement-facing-20261211`: Körperrichtung folgt der Bewegung, Waffenvisier ist getrennt. Editor-Build erfolgreich, sieben gezielte Bewegungs-, Dart-, Animations- und Netzwerktests erfolgreich. Ein sichtbarer Windows-Autolauf bis Welle 3 lief 90 Sekunden und endete regulär; er war unverwundbar und kein Balancing- oder Android-/Zweigerätetest. Log: `Build/visual-movement-smoke-20261211.log`. In 619 Paaren lag der Abstand zwischen sichtbarem Strahlstart und Düse im Median bei 0 und maximal bei 2,415 Unreal-Einheiten; Log `D:/WS2-Hose-Proof-20261211/events-3.log`. Eine weitere Zuordnung frischer Impulse zeigte jedoch 40–66 Unreal-Einheiten XY-Abstand zwischen serverseitigem und sichtbarem Start; `D:/WS2-Hose-Proof-20261211/events-4.log`. Schaden und Deckung verwenden denselben Server-Start, die Optik den Düsenpunkt und eigene Deckungsprüfung. Ein falscher Treffer wurde noch nicht nachgewiesen; Deckungskanten und der gemeinsame Emitterpfad anderer Waffen werden separat geprüft. Der Nutzer wünscht außerdem einen weicheren, bewegungsabhängigen Wasserstrahl und abgestimmte Bewegungen/Effekte für alle Waffen und Figuren.

Der optionale Waffenfusionsmutator für alle Modi gehört noch nicht zum Release. Sein Teilstand `eca705b` wurde auf `ws2/weapon-fusion-mutator-20261211` gepusht; Arbeitsbaum `C:/Users/HP/.codex/worktrees/ws2-weapon-fusion-mutator-20261211/WiesbadenSurvivors2`, Übergabe dort unter `Docs/Waffenfusion-Mutator-20261211.md`. Fünf Spezialrezepte sind angelegt; die reale Android-/LAN-Abnahme und der Modellimport fehlen. Der Nutzerauftrag zur vollständigen Weiterarbeit einschließlich Meshy wurde im Freebuff-Chat „Potato-Spielstil beobachten und kopieren“ übergeben. Der Nutzerauftrag für natürlichere Animationen und Effekte sämtlicher Waffen und Figuren wird dort weiterbearbeitet. Auch die 3D-Titelszene und die Korrektur des Laserzirkels sind noch nicht integrationsreif. Die Codex-Automation `902853a2-b976-4eea-a77b-16b6c58c8d0f` soll die koordinierte Folgearbeit bis 20:00 Uhr Europe/Berlin fortsetzen und sich dann deaktivieren.

**Freebuff-Nachtrag 19:05 Uhr:** Der separate Fusions-Arbeitsbaum wurde inzwischen mit UE 5.9 erfolgreich gebaut; `WS2.Mutator.WeaponFusion.ActualStatus` und `.Contract` stehen im Log `Saved/Logs/WiesbadenSurvivors2.log` auf Success. Fünf Meshy-GLBs liegen unter `D:/WS2-Freebuff-Codex/Assets/Meshy/FusedWeapons/`, laut Freebuff 75 Credits. Sie sind noch nicht importiert, optimiert oder im Spiel geprüft. Die uncommitteten Freebuff-Dokumente und der Test-Diff wurden zusätzlich nach `D:/WS2-Fusion-Handoff-Sicherung-20261211` kopiert, der Arbeitsbaum selbst unverändert belassen. Freebuff bearbeitet nun Projektil-VFX auf Basis 1.1.20; die anschließende Modellintegration ist dort eingereiht.

# Übergabe – Integrationsstand 1.1.19 (11. Dezember 2026)

Arbeitszweig `ws2/brandmauer-lobby-1.1.19-20261211`, auf 1.1.18 aufgebaut: Brandmauer-Figuren und Gegnerabzeichen, serverseitig kontrollierte Mod-Auswahl, Lobby-Bereitschaft und Chat-Replay, Controller-Navigation mit Goldfokus, Sehhilfe, Update-Fortschritt und QR-Direktlink sowie „Wie spiele ich?“ und korrigierte Sylviadarts sind integriert. Der QR-Link benötigt ein öffentliches reguläres GitHub-Release mit zusätzlichem festem APK-Asset `WiesbadenSurvivors2-Android-arm64.apk`; `/releases/latest` ignoriert Prereleases. Die versionierte APK bleibt für den bestehenden Update-Parser erforderlich.

Unreal-5.9-Editor-Build erfolgreich; alle 85 `WS2.`-Automationstests bestanden (Log `Build/automation-1119-full-20261211.log`), darunter Dart-Flug/Treffer, Mod-Hero-Gate, Controller-Raster, Sehhilfe und Update-Fortschritt. 104 Python-Werkzeugtests und der QR-Matrixtest bestanden. Ein echter Controller-, QR-Bildschirm-Scan-, Android-Geräte-, Update- und Zweigeräte-LAN-Test ist nicht belegt; die Abzeichen auf den Gegnern und der Sehhilfe-Modus brauchen besonders eine Sicht-/Leistungsprüfung. Die 3D-Titelarbeiten und fehlerhafte/ungetestete Laserzirkel-Arbeit sind separat und nicht Teil dieses Stands. Die letzten Wahrzeichen-Rohentwürfe stehen unter `D:/WS2-Titelszene-Assets-20261211` und sind nicht integrationsreif.

# Übergabe – veröffentlichtes Beta-Release 1.1.18 (11. Dezember 2026)

1.1.18 ist auf Nutzerwunsch als öffentliches Beta-Release veröffentlicht: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.18. Die drei hochgeladenen Dateien stimmen laut GitHub-SHA-256 mit den lokalen Final-Paketen überein; ihre öffentlichen Download-Adressen lieferten HTTP 200 auf HEAD-Anfragen. Der vom Spiel verwendete Release-Feed enthält die Beta; ein echter Update-Download aus dem Spiel ist damit nicht belegt. Zielcommit: `e13691b651e0fd869213d71d97b5b417795f3295`. Die Nachfolgeversion mit Brandmauer- und Lobby-Arbeit wird auf `ws2/brandmauer-lobby-1.1.19-20261211` vorbereitet; sie ist noch nicht fertig.

Der Release-Kandidat 1.1.18 enthält besser sichtbare Dartflugspuren und einen kurz am Trefferpunkt sichtbaren Pfeil, Versionshinweise im Laufband und unter „Was ist neu“ sowie eine erweiterte, speicherbare Tastenbelegung mit Konflikttausch. Die neu belegte Pausentaste wird vor fokussierten Buttons behandelt; ein praktischer Controller-/Touchtest steht noch aus. Die Geburtstagswidmung bleibt erhalten.

Windows und Android ARM64 wurden mit UE 5.9 aus demselben Stand gebaut. Das Paketpaar liegt unter `D:/WS2-Paket-1.1.18-Final-20261211`; `paired-package-verification.json` meldet `LAN_PAIR_VERIFIED`, 73 gemeinsame Datendateien stimmen überein. Windows-ZIP SHA-256 `bc8be701996e56249742cf5e676b7e94c6022bbf3e69b17d96a0ec9b5e980fc1`, Android-APK SHA-256 `440b2d885b4ee4da96e1f440a90ee8d2202895255e6776b36cead3eef2acdeee`; Paketname `de.wiesbadensurvivors.ws2`, VersionCode 35, gleicher Signatur-Fingerprint wie die veröffentlichte 1.1.17. 79 Unreal-Automationstests und 97 Android-Installer-/LAN-Werkzeugtests bestanden. Ein isolierter kopfloser Windows-Paketstart lief bis zum regulären Exit 0; `D:/WS2-Smoke-1118-20261211/arena.log` belegt Kampf, aber keine visuelle Dartabnahme. Android-Gerät, reale Controller-Bedienung, Dart-Sichtprüfung, In-App-Update und Zweigeräte-LAN sind nicht getestet. Stand und Paketstatus vor Veröffentlichung stets frisch prüfen.

Der ursprüngliche Testabsturz schrieb vor der Testisolation Test-Tasten in `Saved/Config/WindowsEditor/GameUserSettings.ini` dieses Checkouts; der ursprüngliche Inhalt ist nicht belegt. Installierte Spielprofile wurden dabei nicht beobachtet. Der Test verwendet inzwischen eine temporäre INI. Das erste Paket unter `D:/WS2-Paket-1.1.18-20261211` ist ein Zwischenstand ohne die abschließende Pausenkorrektur; nur das oben genannte Final-Verzeichnis verwenden.

Neue Freebuff-Arbeiten zu Lobby und Brandmauer sind separat in Bearbeitung und nicht im Kandidaten enthalten. Der neue Brandmauer-Auftrag betrifft zwei Mod-Figuren und parteifarbene Gegner; der Nutzer bestätigt Logo-Freigaben. Der Laserzirkel-Arbeitsbaum ist aufgrund mehrerer konkreter Reviewbefunde weiterhin nicht freigegeben. Die Freebuff-Chat-Übergabe unter `D:/WS2-Freebuff-Codex/CHAT-KOORDINATION-UEBERGABE-20261211-1537.md` basiert teilweise auf einer alten Datenbanksicherung und enthält Fehler; Korrekturen stehen in `D:/WS2-Freebuff-Codex/CHAT-KOORDINATION-KORREKTUR-20261211-1540.md`.

# Übergabe – veröffentlichtes Release 1.1.17 (11. Dezember 2026)

**Öffentlich:** [Geburtstagsedition 1.1.17](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.17) wurde am 11. Dezember 2026 um 14:09:25 Uhr (Europe/Berlin) veröffentlicht. Tag `v1.1.17` zeigt auf `ffa34aa25bb2421c28ec5ec64480532a11ba8faa`. Alle sieben Release-Dateien wurden vor und nach Veröffentlichung anhand Größe und GitHub-SHA-256 geprüft (`RELEASE_ALL_OK`). Windows-ZIP SHA-256 `4683cab8e23b092bc2625f4424e165f075650d27a3dad87e2e440fd6b4c9a52f`, Android-APK `f4b840c4c5a5d2fe55a426bde9a7dfff4365fb396cc7cc7f111e640727bc8cda`.

Windows-Shipping und Android-ARM64 wurden mit UE 5.9 gebaut; die Android-APK (Paket `de.wiesbadensurvivors.ws2`, VersionCode 34) wurde auf dem angeschlossenen Gerät per ADB als Update installiert. 77 Unreal-Automationstests, 13 Android-Installer- und 84 LAN-/Release-Werkzeugtests bestanden. Der lokale Windows-Update-Probelauf prüfte Feed, Download, Hash, Entpacken und Neustart ohne erneuten Download (`D:/WS2-Update-Sim-1.1.17-release-20261211/update-report.json`). Echtes In-App-Update auf Android, aktueller Spiel- und Zweigeräte-LAN-Test bleiben offen; das Gerät war gesperrt.

**Fortsetzung in Freebuff:** Der Laserzirkel-Arbeitsbaum `D:/WS2-LaserOrbit2Arc-20261211` wurde noch nicht übernommen; bei der Prüfung fanden sich fehlerhafte Testannahmen und eine Abweichung zwischen Effekt- und Schadenszeit/-position, deren Korrektur dort läuft. Henrys Geschirr-Kandidat liegt separat unter `D:/WS2-Henry-Rig-20261209/07-Kandidat-Geschirr/`, neue Titelmusik ebenfalls in separater Vorbereitung. Keine dieser Arbeiten ist im 1.1.17-Release enthalten. Ein natives Fire-TV-Paket ist nicht vorhanden und die vorhandene APK enthält ausschließlich arm64-v8a; Fire-TV-Modell, ABI, TV-Start und Fernbedienung sind ungeprüft.

# Übergabe – ehemaliger Release-Kandidat 1.1.17

Ausgehend vom veröffentlichten Commit `dcb807e` / Release 1.1.16 wurden Freebuffs Getränkekisten-Effekte und der Koop-Shooterfilter selektiv zusammengeführt. Kisten behalten Flächenschaden und Rückstoß, zeigen aber maximal vier detaillierte Kontaktfunken und einen kleineren Bruch. Für normale Flächenwaffen bleibt die direkte Trefferprüfung erhalten. Der Shooterfilter leitet die Spieler-ID für zuordenbare Waffentreffer zum lokalen Kamerafeedback weiter; Quellen ohne ID bleiben gemeinsam. Gleichzeitige Impacts können weiterhin im gemeinsamen Prioritätsslot zusammenfallen. Spiel- und LAN-Abnahme dieses Kandidaten stehen aus.

Freebuff arbeitet separat an der serverautoritativen Anpassung des Laserzirkels an seine zwei sichtbaren Bögen und an Henrys Pullovertextur. Nicht fertige Nebenarbeiten nicht durch blindes Cherry-Picking übernehmen. Der gesicherte ursprüngliche Kisten-Diff liegt unter `D:/WS2-Freebuff-Codex/RELEASE-UNCOMMITTED-20261211.patch`; der isolierte Zusammenführungskandidat unter `C:/Users/HP/.codex/worktrees/ws2-coop-impact-20261211/WiesbadenSurvivors2`.

Die zuvor entfernte Einstiegserleichterung ist als neuer Playtest-Vorschlag wieder abgestuft: Welle 1 erhält Faktor 0,60, Welle 2 Faktor 0,85, danach gilt die volle Kampagnenkurve. Im Solospiel ergibt das 0,708 / 1,0285 / 1,24 gegenüber zuvor 1,18 / 1,21 / 1,24; ein echter Balancing-Lauf dazu steht aus. Die alten Testwerte 0,236 / 0,605 stammten aus einem älteren Versuch und wurden nicht als aktuelle Messung ausgegeben.

13 Android-Installer-Werkzeugtests und 84 LAN-/Release-Werkzeugtests bestanden am 11. Dezember; sie belegen keinen Geräte- oder LAN-Lauf. GitHub Actions wartet auf einen nicht registrierten selbstgehosteten `unreal-5.8`-Runner. Den aktuellen Build- und Veröffentlichungsstand anhand der Logs und GitHub prüfen, nicht aus diesem Kandidatentext ableiten.

# Übergabe – Stand 1.1.16

Stand 10. Dezember 2026: 1.1.16 ist als nächster Release-Kandidat vorbereitet. Gegenüber 1.1.15: Laserzirkel und weitere Flächenwaffen abgeschwächt; Kamera näher und Spawn-Abstand angepasst; Titelmusik auf das bereitgestellte Steel and Nerve umgestellt; texturierte Böden per dezenter transparenter Bodenfläche aufgehellt. Die Bodenfläche verursacht einen zusätzlichen transparenten Drawcall.

Die Werte und die Aufhellung sind noch nicht im Spiel, auf Android oder im LAN abgenommen. Der Laserzirkel zeigt zwei Bögen, beschädigt aber weiterhin eine volle Kreisfläche; eine serverautoritative, mit der Darstellung synchronisierte Trefferlogik ist offen. Der frühere Materialgraph-Ansatz liegt unverändert im separaten Codex-Worktree. Der Kandidat wurde auf Nutzerwunsch ohne zusätzliche Geräte-, Spiel-, LAN- und Update-Tests vorbereitet. Den tatsächlichen Veröffentlichungsstatus auf GitHub ablesen; dieser Text behauptet keinen erfolgreichen Release.
# Übergabe — WiesbadenSurvivors2

## Kandidat: Figuren-Assets importiert (10. Dezember 2026, laufend)

Dieser Abschnitt ist der **aktuelle** Stand für Jasmin, Ulrike und Henry.
Ältere Aussagen unten, die noch „kein Rig“, „Platzhalter“ oder „nicht
importiert“ behaupten, sind ausdrücklich **historisch** und durch diesen
Abschnitt überholt.

- Kandidat: Projektwurzel `WiesbadenSurvivors2`, Branch
  `ws2/characters-candidate-20261210` von `1b93111`, mit dem unveränderten
  Arbeitsstand des Figuren-Worktrees (Source/Content) als Ausgangsbasis.
- Quellen: externe Fix-/Rig-Arbeitskopien für Jasmin/Ulrike und Henry; sie
  sind nicht Importquelle. Die kombinierten Import-FBX liegen repo-lokal unter
  `Art/Export/Invasion/Meshy/`; SHA-256 und Importpfade in
  `Docs/Charakter-Import-20261210.md`.
- Maßstab: **1.700 m** für die Erwachsenen; Henry 0,586 m. Begründung gegen
  Kapsel (Radius 34), Gates (90–94 uu), Kamera und die bestehenden
  Figurenziele (Jasmin 126, Ulrike 120) im selben Dokument.
- Ergebnis: `/Game/Art/Invasion/Meshy/{Jasmin,Ulrike,Henry}` mit
  `SK_<Name>` und separaten Idle/Walk/Run-Takes; Henry zusätzlich Growl und
  Lunge. Die 1.800-m-Kopien liegen vollständig im externen, nicht
  versionierten Archiv `06-1.800-Alternativen/` (zehn GLBs, Hashes, README);
  Audio Welle 2, Porträts/Titelbild und 1.1.13 werden nicht angefasst.
- Der Kandidat bindet die Meshes in `WS2PlayerPawn`/`WS2HeroPreview` und
  Henrys 66-Knochen-Rig samt fünf Clipzuständen in `AWS2Henry`.
- Import v2: `import_uniform_scale=0.01`, echte Körper-Meshes statt der
  Meshy-Hilfskugel, **29 Knochen** bei Jasmin/Ulrike, **66** bei Henry,
  Asset-Höhen 170/170/58,6 uu. Drei LODs pro Mesh wurden in UE erzeugt.
- **Idle-Take:** Die Stand-GLBs haben keine Animationsspur. Ein gebackener
  Walk-Frame liegt im Repo unter
  `Art/Export/Invasion/Meshy/Jasmin_Idle_v3.fbx` und
  `Art/Export/Invasion/Meshy/Ulrike_Idle_v3.fbx`;
  `Tools/import_character_idle.py` importiert ihn als
  `SK_Jasmin_Idle`/`SK_Ulrike_Idle` (0,0417 s). Die Bake-Quellen
  (`*_Candidate_v2.fbx`) und `Tools/bake_character_idle.py` liegen ebenfalls
  im Repo. Der Take ist nicht die
  Ruhepose – der Test vergleicht `upperarm_r` gegen die Referenzpose. Im Stand
  läuft er mit Rate 0,8; der Walk-Fallback greift nur bei fehlendem oder
  höchstens 0,01 s langem Take. Kein Künstler-Idle.
- **Automatisiert:** `WS2.Characters.CandidateAssets` Result `{Success}`,
  Exit 0, inklusive exakter Knochen (29/29/66), Höhen (170/170/58,6 uu), drei
  LODs (Vertexzahlen) und Idle-gegen-Ruhepose. Log
  `Evidence/character_asset_test_final.log`; Report
  `Evidence/AutomationFinal/index.html`; Importbericht
  `Saved/WS2/character_import.json` mit `lods`. Unabhängige Prüfung:
  `python Tools/check_character_evidence.py`; die 16 Engine-Smoke-Zeilen
  vor `Initializing Engine`/`Test Started` sind in der Import-Doku belegt.
- **Laufzeitbelege:** `Evidence/jasmin_front_Final.png`,
  `Evidence/jasmin_quarter_Final.png`, `Evidence/ulrike_front_Final.png`,
  `Evidence/ulrike_quarter_Final.png`; Henrys fünf Clips unter
  `Evidence/Henry_Idle.png`, `Evidence/Henry_Walk.png`,
  `Evidence/Henry_Run.png`, `Evidence/Henry_Growl.png`,
  `Evidence/Henry_Lunge.png` (auch in `Saved/Screenshots/Characters/`).
  Traces: `Evidence/jasmin_front_trace.log`,
  `Evidence/jasmin_quarter_trace.log`, `Evidence/ulrike_front_trace.log`,
  `Evidence/ulrike_quarter_trace.log` (`HERO RIG … source=meshy`),
  `Evidence/Henry_close_trace.log` (`HENRY RIG … bones=66`, genau fünf
  `HENRY PROOF clip=… rig=1`, dazu fünf `HENRY SHOT screenshot=…`).
- **Build:** `Result: Succeeded`, Exit 0; `Evidence/build_final.log`,
  Kamera-Zwischenstände `Evidence/build_front2.log` und
  `Evidence/build_quarter2.log`.
- **Grenzen:** Der Idle-Take ist aus Walk gebacken, kein Künstler-Idle; die
  LODs sind aus LOD0 generiert, nicht die separaten Quell-LOD-GLBs. Kein
  Android-/Paketlauf in diesem Durchgang. Porträts, Titelbild, Audio Welle 2
  und 1.1.13 blieben unberührt.

## Release-Koordination 1.1.13 (10. Dezember 2026, 07:48)

- **Öffentlich:** **1.1.13** ist seit 07:39:44 Europe/Berlin öffentlich; alle
  sieben Assets sind `uploaded`, kein Pre-Release. 1.1.12 und 1.1.11 waren die
  vorherigen öffentlichen Stände.
- **Nicht von uns verändert:** Der Release-Agent hat den Entwurf während dieses
  Laufs veröffentlicht. Dieser Arbeitsbaum hat Entwurf, Assets und Tags nicht
  angefasst und keinen Build oder Upload gestartet.
- **APK-Nachweis:** Die lokale 1.1.12-APK
  (`D:/WS2-Android-1.1.12/WiesbadenSurvivors2-Android-arm64.apk`,
  `6cb3e207…5757`, 266.801.661 Byte) und die lokale 1.1.13-APK
  (`F:/WS2-Android-1.1.13/WiesbadenSurvivors2-Android-arm64.apk`,
  `315621e4…45ca`, 266.827.241 Byte) stimmen exakt mit den GitHub-Digests und
  Größen überein. Beide melden Paket
  `de.wiesbadensurvivors.ws2`, `versionCode` **29 → 30**, dasselbe
  Debug-Zertifikat `34ee8756…a1c9` und gültige v2-Signaturen. Die drei
  Installationsbedingungen blockieren den Wechsel nicht; ein echter
  Geräte-Update-Test fehlt. Das Debug-Zertifikat bleibt eine Upgradegrenze:
  eine anders signierte 1.1.12-Installation akzeptiert das Update nicht.
- **Echte Downloads:** 1.1.12 wurde im GitHub-Workflow 48487492994 wirklich
  heruntergeladen und geprüft (`success`). Bei 1.1.13 sind die APK-Hashes gegen
  die öffentlichen GitHub-Digests geprüft; ein vollständiger Download aller
  Assets ist offen.
- **6-Stunden-Zyklus:** isoliert vorbereitet, **nicht aktiviert**. Details,
  Sperren und Testgrenzen in
  `Docs/Release-Koordination-20261210.md`.

## Asset-Ergebnisse abgeholt, keine Doppelarbeit (10. Dezember 2026, 07:52)

Grundlage ist die aktualisierte `D:/WS2-Freebuff-Codex/KOORDINATION.md`:
Freebuff übernimmt Entwicklung, Integration, Tests und autorisierte Releases;
die getrennten Chats für Titelbild, Porträts, Audio und Modell-/Rig-Prüfung
bleiben die Eigentümer dieser Aufgaben. In diesem Arbeitsbaum wurde keine
dieser Aufgaben neu gestartet. Dieser Abschnitt ist der aktuelle Abrufstand und
erklärt ältere Aussagen zu fehlenden Figuren-Assets oder einem fehlenden
Henry-Rig für überholt.

| Ergebnis | Stand und Pfad | Grenze |
|---|---|---|
| Ausgewähltes Henry-Titelbild | `BirthdaySkyline_Marleen.png`, 1670 × 941, 3.266.762 Byte, SHA-256 `3b0242b4…556f`, Commit `eef3f13`. Der Commit ist Ancestor des aktuellen Zweigs; die Datei ist vorhanden. | Darstellung nach dem Merge und auf Android in diesem Lauf nicht neu geprüft; keine visuelle Abnahme der Henry-Darstellung. |
| Charakterporträts | In den geprüften Pfaden und Zweigen **keine** Charakterporträt-Assets gefunden. Vorhandene Bilder sind QA-Renders, keine Menü-Porträts. | Ergebnis des separaten Porträt-Chats fehlt noch; nicht neu beginnen. |
| Audio Welle 2 | `C:/Users/HP/.codex/worktrees/ws2-menu-audio-welle2/WiesbadenSurvivors2`, Branch `ws2/menu-audio-welle2` @ `76f9016`, sauber. Zehn Menü-`.uasset` und `Tools/import_menu_audio.py`; Änderung nur an Audio und Importskript. | `76f9016` ist **nicht** Ancestor des Figurenzweigs. Der Figurenzweig hat nur die älteren zehn Menü-Assets, die vor `76f9016` im gemeinsamen Zweig lagen. Keine Hörprobe/Android-Mischung. |
| Henry-Rig | `D:/WS2-Henry-Rig-20261209`: Bericht meldet 65 Knochen, fünf Clips (Idle, Walk, Run, Growl, Lunge), GLB/FBX, LOD1/LOD2. Walk-Fuß-Lock 0,696 m/s; vordere linke Pfote bleibt 9,4–23 mm über dem Boden. | **Historisch (Stand 07:52, vor Import):** Kein UE-Import. Der Kandidat importiert Rig und Clips jetzt; Details im Abschnitt „Kandidat …“ oben und in `Docs/Charakter-Import-20261210.md`. |
| Jasmin/Ulrike | `D:/WS2-Charakter-Fix-20261209`: gelieferte Fix-GLBs + LODs; laut Bericht exakt 1,700 m, Füße bei z = 0, Ulrike-Hals p99 1,56–1,71, Maximum 2,11–2,25, keine Durchsicht. | **Historisch (Stand 07:52, vor Import):** Kein Import in den Spielstand und Maßstab offen. Jetzt entschieden: 1.700 m; die 1,800-m-Kopien bleiben Alternativen. |

Integrität: Die SHA-256-Liste für Henry-Rig und die QA-Liste bestehen vollständig.
In der Fix-Liste bestehen alle Asset-Einträge; nur `04-Berichte/FIXBERICHT.md`
wurde nach dem Schreiben der Liste noch geändert. Das ist ein Bericht, kein
Modellfehler.

**Historischer Snapshot 07:52 (vor dem Kandidaten-Import):** `Content` enthielt
keine Jasmin-/Ulrike-/Henry-Assets; `WS2Henry.cpp` baute Henry aus
Engine-Primitiven. `characters.json` enthält Einträge für Jasmin und Ulrike.
Ein fremder `UnrealEditor.exe` (PID 20920) und `LiveCodingConsole.exe`
(PID 37180) waren aktiv; deshalb startete dieser Stand keinen Import. Diese
Zeile beschreibt den Zustand **vor** dem Import und ist nicht mehr aktuell.

**Überholter Integrationsplan:** Maßstab entscheiden, GLBs/LODs und Rig
importieren, Retarget/Clipnamen prüfen. Der Kandidat hat den Import und die
Maßstabsentscheidung inzwischen ausgeführt; Audio und Porträts bleiben
unangetastet.

## Charakterbewegung: Ursprünge und Client-Gait belegt (10. Dezember 2026, 07:20)

**UE-Zeitfenster:** Letzter eigener UE-Lauf 10. Dezember 2026, 07:19. Builds,
Renderlauf und Tests liefen im freigegebenen Fenster; fremde UE-Prozesse wurden
nicht beendet. Ein neuer Editor-/Cook-/Build-/Testlauf braucht wieder eine
Freigabe der Release-Koordination (Zen-Port/Store). Der Development-Game-Exe
endete früher mit Exit 46; die Ursache wurde nicht untersucht. Der echte
Renderpfad lief über `UnrealEditor.exe -game` mit Exit 0.

- **Schussursprung entkoppelt:** `HeroRigGrip(..., bCosmetic)` und eine separate
  `StableHeroRigTransform` liefern eine Pose ohne Bob, Sway und Lean.
  `GetWeaponEmitterWorld` und `GetEyeBeamOrigin` nutzen diese stabile Pose;
  der VAT-/Body-Fallback ist im Code gleich behandelt, aber **nicht** durch
  einen Test oder Renderlauf belegt. Das sichtbare Rig und die gehaltene Waffe
  bleiben kosmetisch. `RunDuringAttack` prüft die Gleichheit bei gleicher
  Animation und unterschiedlichem Lean am Meshy-Rig.
- **Client-Bewegung:** Echte Renderzeit statt Frame-Delta, 120-ms-Schutz gegen
  Sprünge, Spawn-Alter über `FirstSeenAt` in Weltzeit, Gait-Map folgt den
  Snapshot-Leben. Der Host nutzt `Vel`, wenn vorhanden, sonst dieselbe
  Positionsmessung. Der Client rendert nach Blend-Ende weiter, solange ein
  Körper noch in den ersten 0,25 s seines Spawn-Rise ist. Beide Fixes sind
  gebaut und im Netverify-Lauf belegt.
- **Solo-Renderbeleg:** `Build/char-motion-final.log`, Exit 0, 1280×720;
  Screenshot `Saved/Screenshots/WindowsEditor/char-motion-final.png`; Trace mit
  1474 Zeilen. 154 `HERO MOTION`-Zeilen mit `moving=1`, Tempo 107,9–460,8 cm/s,
  Bob bis 0,99 cm, Rollen ±5,46°. 77 `HERO ORIGIN`-Zeilen; maximale Abweichung
  stabil/visuell 9,437 cm (Eye) und 7,719 cm (Griff);
  `WEAPON EMITTER error=0.000`. 1.075 `ENEMY GAIT`-Zeilen; Spawn 0,880→1,000 und
  −9,00→0,00 cm; Bob 0,60–1,20 cm. Lean/Roll waren dort 0°, weil der Host keine
  Velocity lieferte; der neue Positions-Fallback behebt das.
- **Host-plus-Client, sauberer PASS-Lauf:**
  `Build/char-motion-client2-host.log` und `-peer.log`, beide Exit 0; Host
  `NETVERIFY HOST RESULT PASS players=2 wave=2`, Client `NETVERIFY CLIENT RESULT
  PASS players=2 wave=2`. Host-Fenster 28 s, Client-Fenster 20 s.
  - Client: 193 `ENEMY GAIT role=client`-Zeilen, 153 mit Tempo 0–208,6 cm/s;
    Lean 0 bis −5,00°, Roll −1,79° bis +1,75°; Spawn 0,880→1,000,
    Rise −9,00→0,00 cm; 155 Zeilen mit vollständigem Spawn.
  - Host: 308 `role=host`-Zeilen, 244 mit Tempo 0–190,0 cm/s; Lean 0 bis
    −5,00°, Roll −1,77° bis +1,80°; Spawn 0,880→1,000, Rise −9,00→0,00 cm;
    248 Zeilen mit vollständigem Spawn.
  - Ursprünge: Host 144, Client 78 `HERO ORIGIN`-Zeilen. Maximale Abweichung
    stabil/visuell: Host Eye 8,739 cm / Griff 8,169 cm bei Lean-Roll −5,69°;
    Client Eye 7,854 cm / Griff 6,009 cm bei Lean-Roll −5,10°.
  - Sicht: `char-motion-client2-host.png` (Host) und
    `char-motion-client-peer.png` (Client aus dem ersten Zwei-Prozess-Lauf;
    Client verbunden, Welle 2, Endurteil FAIL weil der Host zuerst beendet
    wurde). Der saubere zweite Lauf hat keinen frischen Client-Screenshot, weil
    der Screenshot-Hook serverseitig läuft.
- **Vorschau:** `Build/char-motion-preview-final.log`, Exit 0, Screenshot
  `char-motion-preview-final.png`; 96 `HERO PREVIEW MOTION`-Zeilen: 58 idle,
  22 run, 16 weapon, `anchorError=0.0000`.
- **Builds:** Development `Result: Succeeded` (`Build/char-motion-game-build9.log`,
  63,6 s, Exit 0); Editor `Result: Succeeded`
  (`Build/char-motion-editor-build11.log`, 34,4 s, Exit 0,
  `-NoHotReloadFromIDE`). Beide enthalten Host-Fallback und Spawn-Abschluss.
- **Tests:** 5 Tests, alle `Result={Success}`, Exit 0
  (`Build/test-charactermotion5.console.log`): CharacterMotion.Feel,
  HeroAnimation.RunDuringAttack (stabile Eye-/Emitter-Ursprünge),
  EnemyMotion.PoseContinuity, FootstepCadence, Evade.PerfectWindow. Lauf nach
  den letzten Codeänderungen. `git diff --check` sauber (Exit 0).
- **Offen:** VAT-/Body-Origin-Test; menschlicher Playtest bei Tempo-Buffs,
  Stopp → Idle und Evade-Landung; Android-Messung; frischer Client-Screenshot
  aus einem sauberen PASS-Lauf. Gegner-VAT bleibt im Materialtakt. Kein Commit,
  kein Push, kein Release.

## Freebuff-Übergabe: 10. Dezember 2026, 02:55

**Übergabe bereit.**

- **Arbeitspfad:** `C:/Users/HP/.codex/worktrees/ws2-figures-20261209/WiesbadenSurvivors2`
- **Quelle:** Branch `ws2/figures-20261209`, HEAD `1b93111`, zuletzt geprüftes
  Release `1.1.11`; kein Push.
- **Balance-Arbeitsbranch:** `ws2/balance-20261209`, von `1b93111` abgezweigt.
  **Uncommittet:** 23 geänderte und 6 neue Dateien. Balance-spezifisch sind
  `WS2CampaignProof.cpp`, `WS2GameMode.h`, `WS2PlayerPawn.h/.cpp`,
  `WS2WaveCadence.cpp`, `WS2WaveEntryTest.cpp`, `HANDOFF.md`,
  `Tools/wave_balance_report.py` (neu) und `Docs/Balance-Wellen-1-3.md` (neu);
  der übrige Stand ist Figuren/Spawn, inklusive `WS2Henry.cpp/.h` (neu).
  Kein Commit, kein Push, kein neues Release.
- **Unreal:** 5.9.0 (`Build.version`: Major 5, Minor 9, Patch 0).
- **Build:** `Build/gate_weapons14.log`, `Result: Succeeded`, Exit 0.
- **Balance-Beleg (Festlast, kein Shop, keine Level-Heilung):**
  `Build/base_early.trace` (rechtzeitig, 1/60 s), `Build/base_late1.trace`
  und `Build/base_late2.trace` (0,4 s spät, Wiederholung). Welle 1:
  18,6 (16,9 %) Schaden (91,4/128) gegen 36,9 (33,5 %) (73,1/122) und
  36,7 (33,4 %) (73,3/122); spät bleiben 59,9–60,1 % Max-HP. Welle 2:
  71,9 Schaden (19,5/134) gegen Niederlage in beiden späten Läufen
  (40,4 s / 44,8 s). Welle 3: der rechtzeitige Lauf startet mit 19,5/134,
  also exakt dem W2-Endstand ohne Heilung, und stirbt nach 60,1 s. Details:
  `Docs/Balance-Wellen-1-3.md` und `Build/balance-waves-1-3.md`.
- **Waffen-Trials:** `Build/weapon-runs/`, 43 Waffen × 4 Tiers × früh/spät
  = 344 Läufe (172 Tier-Paare) bei 20 Hz, kein Shop, keine Heilung. Treffer/Schuss,
  Fehlschuss-Anteil, Fläche (Gegner je Schuss, Ø/max) und Überlebenszeit
  stehen pro Zeile in `Build/balance-waves-1-3.md`; alle 344 Traces sind
  vorhanden. Ein Startlauf (`flamer T1 early`) starb in der RHI-Init
  (Exit 3); die Wiederholung lief mit Exit 0 durch.
- **Gemessene Ausreißer:** stark — Blitzableiter T2/T3, Wirbelkanone T1,
  NEROBERG-STURM T1, Teslaspule T3 (spät W3 voll); schwach — Dart T0,
  Frost T1/T3, Spore T0, Schraubenschlüssel T0 (spät Tod W2). Messwerte
  in `Docs/Balance-Wellen-1-3.md`.
- **Tests:** `WS2.Combat.WaveEntry.RimBeats` → `Result={Success}`, Exit 0
  (`Build/test-waveentry12.console.log`); `Tools/wave_balance_report.py --check`
  → `PASS`, Exit 0 über 344 Traces; `Tools/weapon_balance.py --check`
  → `PASS 43 weapons, 172 tiers`. Der W1-Test pinnt 0,236 ± 0,01,
  W2 0,605 ± 0,01; W3 bleibt voll.
- **Was läuft:** nichts; Waffen-Matrix und Report sind abgeschlossen.
- **Offen:** der späte Lauf stirbt reproduzierbar in Welle 2; Welle 3 ist
  über den rechtzeitigen No-Heal-Lauf gemessen, nicht über einen zweiten
  späten Lauf. HP/Todessekunde streuen durch die Engine-Uhr, der
  Wellenausgang ist gleich. Menschlicher Playtest der Waffen-Ausreißer fehlt;
  T3 räumt teils ohne Schaden auf, deshalb zählt dort Fläche/Zeit. Die
  übrigen offenen Punkte (Maus-/Controller-/Touch-Auswahl, Henry-Cleanup/-
  Renderfarbe, O(n²)-Durchschuss) stehen im Abschnitt „Offen“.
- **Codex:** Boss-, VFX- und Release-Implementierung sowie Windows-/Android-
  Paket und LAN bleiben in Codex' Checkout; Freebuff hat sie nicht angefasst.

## Figuren und Auswahl: integriert und gebaut (9. Dezember 2026)

> **Historisch (9. Dezember 2026):** Dieser Abschnitt beschreibt den Stand
> **vor** dem Asset-Import. Die Aussagen „Henry ist ein Platzhalter“, „kein
> Henry-Rig“ und „Assets noch nicht integriert“ sind überholt. Der aktuelle
> Kandidat steht im Abschnitt „Kandidat …“ oben.

Der Zweig `ws2/figures-20261209` im Arbeitsbaum
`C:/Users/HP/.codex/worktrees/ws2-figures-20261209/WiesbadenSurvivors2`
führt den gesicherten Spielstand `72ad9e8` mit `ws2/menu-audio` (`eef3f13`)
zusammen. Der UE-5.9-Editor-Build ist grün
(`Build/gate_editor_figures3.log`, `Result: Succeeded`).

- `Content/Data/characters.json`: Jasmin und Ulrike sind spielbar angelegt
  (`startWeapon: ratschlaege`; Fähigkeiten `schimpftirade`/`weisheit`, je mit
  Cooldown 12/14 s). Alle bisherigen Figuren bleiben; Sebastian/Sebbo bleibt
  blau.
- Auswahl: Reihenfolge Leonidas, Sylvia, Ulrike, Jasmin, Sebbo (danach die
  weiteren Figuren); Karten mit Rolle, Startwaffe, Nah-/Fernkampf und
  Schwierigkeitsstufe 1–5; die gewählte Karte ist markiert; der getrennte
  Schritt `FIGUR BESTÄTIGEN` bleibt. Screenshot: `ws2_selection.png`
  (Freebuff-Arbeitsordner). Das Titelbild aus `eef3f13` ist im Spiel geladen;
  der Titel-Screenshot ist `ws2_title.png`.
- Fähigkeiten: Jasmins `Schimpftirade` ist ein serverautoritativer
  Argument-Ausbruch mit Slow/Stun und Comic-Sprechblase; Ulrikes `Weisheit`
  ist ein Team-Buff mit Gegner-Slow. Die Sprechblase wird im HUD gezeichnet.
- **Historisch (9. Dezember 2026):** Henry war ein replizierter `AWS2Henry`
  mit Platzhalter-Mesh; der Kandidat nutzt jetzt `SK_Henry` und fünf Clips.
- Tests: UE-5.9-Editor-Build grün; Windows-Spiel startet, Auswahl und Karten
  sind sichtbar. Die 3D-Vorschau zeigte damals den farbigen Fallback; der
  Kandidat bindet die importierten Meshes. Controller/Touch und Android bleiben
  in diesem Durchgang ungeprüft.

**Historisch (9. Dezember 2026):** Die Meshy-/Blender-Assets waren noch nicht
integriert. Die damalige Prüfung ergab: Jasmin/Ulrike hatten ein
28-Knochen-Rig ohne `grip_r`/`RightHand`-Carry und getrennte Walk-/Run-Clips;
Henry hatte kein Rig. Der Kandidat importiert inzwischen 29 Knochen bei den
Menschen, 66 Knochen bei Henry, `hand_r` als Grip-Fallback und alle fünf
Henry-Clips; diese Zeile beschreibt den Stand **vor** dem Import.
Vor dem Import nötige Retarget-/Material-/LOD-Prüfungen sind im Kandidaten
adressiert; Einzelheiten in `Docs/Charakter-Import-20261210.md`. Die
Fotovorlagen bleiben außerhalb des öffentlichen Repositorys. Aus diesem
Figurenstand wurde kein neues Release erstellt.

## Spielnachweise im laufenden Match (9. Dezember 2026) — historisch

> **Historisch (9. Dezember 2026, vor dem Asset-Import):** Die hier genannten
> fehlenden `SK_Jasmin`/`SK_Ulrike`-Meshes und die „Vorschau folgt“-Anzeige
> sind überholt. Der aktuelle Kandidat bindet die importierten Meshes; siehe
> „Kandidat …“ oben.

Zwei lokal gestartete Windows-Matches aus dem Arbeitsbaum
`C:/Users/HP/.codex/worktrees/ws2-figures-20261209/WiesbadenSurvivors2`
(Branch `ws2/figures-20261209`, UE 5.9, `-game`) liefen mit automatischer
Waffe und Fähigkeits-Testmodus durch; beide endeten mit Exit 0. Der Editor-Build
nach der Henry-Materialänderung ist grün (`Build/gate_editor_proof6.log`,
`Result: Succeeded`).

**Jasmin** (`L_Arena?hero=jasmin`, `Build/figures_jasmin.trace`,
`Saved/Logs/figures_jasmin.log`):
- `PLAYER JOIN ... hero=jasmin`, `RUN START ... hero=Jasmin`.
- Genau ein `HENRY SPAWN owner=WS2PlayerPawn_0 hero=jasmin`.
- `ABILITY SPEECH PROOF frontLoss=36.00 rearLoss=36.00 text=Nervt! cueSeconds=2.20`;
  `ABILITY CAST id=schimpftirade ... effect=3`, danach der Auto-Cast bei 6 s.
- `HENRY BITE owner=WS2PlayerPawn_0 target=4 hits=1 damage=6.0`; im zweiten
  Lauf drei Bisse (`target=2`, `7`, `8`, je 6,0 LP), also serverseitiger Schaden.
- Screenshot `Saved/Screenshots/Windows/figures_jasmin.png`: Sprechblase
  „Nervt!“ lesbar am Spieler, Hund sichtbar; `figures_jasmin_bite.png` zeigt
  den Hund am Spieler. Der Hund bleibt trotz Wechsel auf das
  Engine-BasicShape-Material hell — die Farbe ist offen.

**Ulrike** (`L_Arena?hero=ulrike`, `Build/figures_ulrike.trace`,
`Saved/Logs/figures_ulrike.log`):
- `PLAYER JOIN ... hero=ulrike`, `RUN START ... hero=Ulrike`.
- `ABILITY WISDOM PROOF heal=22.00 armor=18.00 attack=26.00 frontLoss=14.00`;
  `ABILITY CAST id=weisheit ... effect=4`.
- Screenshot `Saved/Screenshots/Windows/figures_ulrike.png`: grüner Buff-Ring
  am Spieler.

**Messwerte** (`WS2 PERF`/`WS2 SEPARATION` aus denselben Läufen):
- Jasmin: t=3,0 s avg 196,7 fps / min 150,0, 4 Gegner; t=8,0 s avg 184,9 /
  min 2,2, 8 Gegner; `fires=33 hits=46 kills=8`.
- Ulrike: t=3,0 s avg 112,7 / min 11,6, 5 Gegner; t=8,7 s avg 75,0 / min 0,6,
  7/8 Gegner; `fires=31 hits=46 kills=7`.
- Die einzelnen min-Werte sind Ruckler (vermutlich erster Level-up/Shader),
  die Durchschnittswerte bleiben spielbar; die Ursache ist nicht abschließend
  belegt. Für belastbare FPS gilt die saubere Messung im Gunplay-Abschnitt
  (avg 144,1 fps, p99 75,7 fps, keine Screenshot-Anfragen).

**Gefundene Punkte:**
- **Historisch (9. Dezember 2026):** `SK_Jasmin`/`SK_Ulrike`-Meshes fehlten
  damals; die Figurenvorschau zeigte „Vorschau folgt“. Der Kandidat importiert
  die Meshes und bindet sie in der Vorschau. Die separaten `_Anim`-Assets
  werden für den Einzel-Take-Pfad nicht mehr benötigt.
- Henry-Material: `ApplyColors` bindet pro Teil ein MID auf
  `/Engine/BasicShapes/BasicShapeMaterial` und protokolliert Base, gebundenes
  Material und Farbe, z. B. `HENRY MATERIAL part=Body base=BasicShapeMaterial
  bound=MID_BasicShapeMaterial_0 color=(0.420,0.200,0.100)`. Im Screenshot
  (`Saved/Screenshots/Windows/gunplayB30.png`, Ausschnitt
  `Saved/Screenshots/Windows/henry_crop.jpg`)
  bleibt der Hund trotzdem ein heller grau-weißer Blob. Die Behauptung
  „Materialwechsel färbt Henry“ ist damit **nicht belegt**; die tatsächliche
  Renderfarbe ist offen.
- Die Kartenauswahl wurde über Testmodus/Hero-Parameter genutzt; Maus-Klick,
  Controller-/Touch-Fokus und der getrennte `FIGUR BESTÄTIGEN`-Schritt wurden
  nicht interaktiv durchgeklickt — offen.
- Kein Boss in Welle 1; Boss-only-Bodenwarnungen wurden in diesen Läufen nicht
  beobachtet (bestehende Tests decken sie ab).
- **Release-Lage:** Auf `origin` existiert ein öffentliches Release `v1.1.12`
  (annotierter Tag `33f9218`, Commit `4eda188`), das **nicht** aus diesem
  Arbeitszweig stammt; dieser Zweig (HEAD `1b93111`) ist nicht darin enthalten.
  Dieses Release wurde von diesem Lauf weder erzeugt noch verändert und bleibt
  unangetastet. Das zuletzt von diesem Zweig geprüfte Release bleibt 1.1.11;
  aus dem Figurenstand wurde kein neues Release erstellt. Keine Foto-Vorlagen
  committet.

## Kern-Gunplay: Durchschuss-Zielwahl und saubere FPS-Messung (9. Dezember 2026, Abend)

**Gefundener Fehler aus den Läufen:** `Gute Ratschläge` (Startwaffe von Jasmin
und Ulrike, `pierce` 1–4) feuerte immer auf den nächsten Körper. In den
Match-Läufen kamen 25 Schüsse auf 25 Treffer (1,00 Treffer/Schuss); im dichten
Lauf (Welle 2/3) 45 Schüsse auf 26 Treffer (57,8 %) bei 17 echten
Fehlschüssen (Wand ohne Gegnertreffer). Die Waffe soll laut Beschreibung
mehrere Gegner durchschlagen; die Zielwahl nutzte das aber fast nie.

**Änderung (Waffenhandling):** `AWS2Crowd::FindBestPierceTarget` bewertet für
jede lebende, sichtbare Zielkandidatin die Schusslinie und zählt die Körper,
die auf derselben Linie dahinter liegen (max. 4, Radius- und Deckungsprüfung).
Bei Gleichstand gewinnt der kürzere Weg; ohne Kandidatin greift die alte
Nächster-Körper-Wahl. Zusätzlich zielt das Projektil auf die vorhergesagte
Position bewegter Ziele (Flugzeit, max. 1 s / 180 u, Deckungs- und
Arena-Prüfung). `-ws2nolead` und `-ws2nopierceaim` stellen für A/B-Läufe exakt
das alte Verhalten her. Neue Telemetrie mit jedem `WS2 PERF`-Intervall:
`WS2 GUNPLAY lead=… pierceAim=… shots=… hits=… kills=… wallHits=…
misses=… expired=… hitsPerFire=… missRate=…`. `hitsPerFire` darf wegen
Durchschuss über 1,0 liegen.

**A/B, sauber und wiederholt (gleicher Seed, Held, Map, 20 s, `-ws2invuln=1`,
keine Screenshot-/Ability-Hooks, je drei Läufe):**
- Vorher (`Build/cleanA1..3.log`, `-ws2nolead -ws2nopierceaim`):
  35/48/25, 36/48/25, 35/47/25 (Schüsse/Treffer/Kills); `hitsPerFire`
  1,37/1,33/1,34; Wandtreffer 24/29/26; `pierceAim=0` steht im Log.
- Nachher (`Build/cleanB1..3.log`, Standard): 30/44/25, 31/46/25, 30/46/25;
  `hitsPerFire` 1,47/1,48/1,53; Wandtreffer 19/18/17; `lead=1 pierceAim=1`.
- Ergebnis in allen drei Paaren: **25 Kills**, aber **30,3 statt 35,3
  Schüsse** (Mittel, −14 %; in jedem Paar genau 5 weniger),
  **1,49 statt 1,35 Treffer je Schuss** (+10 %) und
  **18 statt 26 Wandtreffer** (−32 %). Der Gewinn ist Schusseffizienz bei
  gleichem Ergebnis, nicht eine höhere Kill-Zahl.
- Zusätzlicher Bildlauf mit Hooks (28 s): vorher 37 Schüsse / 34 Treffer /
  21 Kills (`Build/gunplayA30.log`), nachher 34/34/21 (`Build/gunplayB30.log`).
- Dichter Lauf (`-ws2fast=3`, 32 s; `Build/denseA.log`/`denseB.log`):
  t=23 s vorher 45 Schüsse / 26 Treffer, nachher 32/26; nachher endet mit
  16 statt 17 Kills (t=28 s) — auch dort Schusseffizienz, kein Kill-Vorteil.
- Screenshots: `Saved/Screenshots/Windows/gunplayA30.png` und
  `gunplayB30.png` (laufendes Match mit HUD, `BESIEGT` und FPS),
  `gunplayB30_ordinary.png` zeigt den roten Abschussmarker und den dunklen
  Bodenspritzer am Kill. Henry steht in beiden Bildern neben Jasmin.
  `Saved/Screenshots/Windows/gunplay_ab_card.png` stellt beide Bilder und die
  sauberen Zahlen gegenüber.

**FPS ohne Beweis-Hooks (finaler Build):** `Build/perf_final2.log` und
`Build/frame_proof_final_2.csv`, 24 s, `-ws2shot=-1` (kein
`FScreenshotRequest`), `-ws2frameproof` als Messinstrument, ohne
`-ws2abilityproof`/`-ws2abilityautocast`;
Spalte `screenshot_requests` durchgehend 0. Nach 2 s Warmup (3171 Frames):
avg 144,1 fps, p50 152,3, p95 101,5, p99 75,7, max 84,9 ms; 11 von 3171
Frames über 16,67 ms. Start-Maximum 72,4 ms. Der Gunplay-Lauf endet mit
26 Kills (35 Schüsse, 50 Treffer). Die Messung stammt vom Gunplay-Build; die
Spawn-Änderungen sind Telemetrie und werden nur mit `-ws2wavecadencetrace`
aktiv, das FPS-Kommando setzt diesen Schalter nicht.
Hinweis zur Streuung: Ein erster Lauf desselben Builds
(`Build/perf_final.log`, `frame_proof_final_1.csv`) erreichte nur avg 93,8
fps, weil parallel eine fremde Unreal-Game-Instanz aus dem Arbeitsbaum
`ws2-menu-audio-welle2` (`UnrealEditor-Cmd.exe`, PID 39780, gestartet 22:08)
auf derselben GPU rendert. Diese Instanz wurde nicht angefasst; die FPS-Zahl
ist maschinenlastabhängig. Ein früherer 32-s-Lauf ohne diese Instanz
(`Build/perf_clean.log`) erreichte avg 184,3 fps; die zugehörige CSV ist
inzwischen überschrieben.

**Build:** `Build/gate_editor_gunplay3.log`, `Result: Succeeded`, Exit 0
(nach der letzten Codeänderung).

**Offen:** Im Spawn-Paket wurde keine Balance geändert; das separate
Balance-Paket senkt nur den eingehenden Welle-1-Schaden
(`OpeningDamageRelief`). Ein weiterer Ausreißer ist aus diesen Läufen nicht
belegt. Trefferfeedback und Bodenspritzer sind vorhanden:
`ENEMY DEFEAT CUE` (21 Zeilen je A/B-Lauf) und `WS2 RENDER …
feedbackHits=0/26/1`; eigene `IMPACT`-Zeilen gibt es in diesen Läufen nicht.
Spawn-Verteilung: belegt im Spawn-Abschnitt unten (Welle 1–2, zwei Läufe,
plus Legacy). Alle vier Lanes tragen Spawns, keine über 36 %, und 288/288
Releases sind mit der echten Kamera als off-screen gemessen (0 on-screen,
0 behind); Legacy 6/7/2/6. Die Kamera-Messung prüft Frustum/Screen, keine
Verdeckung; spätere Wellen als 1–2 sind nicht gemessen. Die
Durchschuss-Suche prüft alle
lebenden Gegner im Reichweitenradius (O(n²)); gemessen bis peak 12 Gegner,
späte 100+-Wellen nicht. Maus-/Controller-/Touch-Auswahl und Henry-Cleanup
nach Run-Ende/Logout bleiben offen. Henrys Renderfarbe bleibt trotz
geloggtem MID hell (siehe Figurenabschnitt).

## Spawn-Verteilung: Logfehler behoben, Kamera gemessen, Lanes ausgeglichen (10. Dezember 2026, Nacht)

**Gefundene Fehler:**

1. `WAVE SPAWN APPROACH` stand in `TryPlanSpawnBeat` hinter
   `ContactWindow.IsActive()`. Dieses Fenster gilt nur für langsame
   Bodenkontakte bei höchstens 10 wartenden Gegnern. Normale Wellen füllten es
   nie, obwohl Spawns liefen.
2. Der Testtreiber `-ws2auto` setzt `UsesAutomatedPacing()`; `StartWave` wählt
   dann den Legacy-Spawn (`SpawnWhenReady`), der den Planer gar nicht aufruft.
   Der frühere `-ws2fast=2`-Lauf (PaceScale < 1) war ebenfalls Legacy, deshalb
   dort doppelt leer.
3. Der Legacy-Pfad verteilte 12 von 21 Spawns auf Lane 3 (geneigte
   Zufallspunkte). Der Standard-Beleg nutzte außerdem nur die Schätzung
   `OutsideEstimatedView`, nicht die echte Kamera.

**Änderung (nur Platzierung und Telemetrie, keine Waffen-/Schadenswerte):**

- `WAVE SPAWN APPROACH` wird bei der **tatsächlichen Freigabe** geschrieben
  (`serial`/`slot`, `side`, `distance`, `band`, `x`/`y`, `camera`, `screen`,
  `window=release`).
- Neue Abschlusszeile pro Welle:
  `WAVE SPAWN DISTRIBUTION wave=… queue_spawned=… near=… mid=… far=…
  sides=0/1/2/3 … camera_off=… camera_onscreen=… camera_behind=…
  camera_unavailable=… camera_candidates=…/…/…/… camera_deferred=…
  unsafe_drops=… … alive=… kills_wave=…`.
  `queue_spawned` zählt die Gegner aus der Wellen-Queue; Beschwörer-Minions
  sind nicht enthalten. Bänder: near < 500, mid ≤ 800, far > 800.
- **Echte Kamera-Messung:** `MeasureSpawnCamera` projiziert den Arena-Punkt
  mit `APlayerController::ProjectWorldLocationToScreen` in die laufende
  Ansicht und prüft die Blickachse per `GetPlayerViewPoint`. Ein Punkt in der
  Ansicht oder hinter der Kamera wird verworfen; die Freigabe prüft erneut.
  Die Schätzung `OutsideEstimatedView` bleibt nur Fallback, wenn keine lokale
  Kamera existiert (`camera_unavailable`). Die Messung ist Frustum/Screen,
  keine Verdeckungsprüfung.
- **Lane-Ausgleich:** Der Standard-Score bestraft jede bereits benutzte Lane
  mit 30 Punkten; der Legacy-Pfad wählt einen Ring um den Spieler
  (`PlacementRng`, 620–920 Abstand) und nimmt immer die am seltensten
  freigegebene Lane. Beides ändert nur die Platzierung.

**Beleg, zwei gleiche Standard-Läufe** (`Build/spawnE20.log`,
`spawnE21.log`; gleicher Seed/Held/Map, `-ws2auto=1 -ws2invuln=1
-ws2shot=-1 -ws2wavecadence=standard -ws2wavecadencetrace=1`, keine
Screenshot-/Ability-Proof-Hooks):

| Lauf | Welle | Queue | freigegeben | near/mid/far | sides 0/1/2/3 | Kamera off/on/behind/n/a | Kamera-Deferrals | unsicher | alive | Kills Welle | Kills gesamt |
| --- | ---: | ---: | ---: | --- | --- | --- | ---: | ---: | ---: | ---: | ---: |
| E20 | 1 | 67 | 67 | 16/51/0 | 14/23/9/21 | 67/0/0/0 | 5 | 0 | 19 | 48 | 48 |
| E20 | 2 | 77 | 77 | 11/66/0 | 15/24/11/27 | 77/0/0/0 | 14 | 0 | 11 | 66 | 114 |
| E21 | 1 | 67 | 67 | 18/49/0 | 13/22/10/22 | 67/0/0/0 | 6 | 2 | 19 | 48 | 48 |
| E21 | 2 | 77 | 77 | 14/63/0 | 15/26/9/27 | 77/0/0/0 | 16 | 1 | 14 | 63 | 111 |

- In jeder Zeile gilt `freigegeben = kills_wave + alive`
  (67 = 48+19, 77 = 66+11; 67 = 48+19, 77 = 63+14). Die `WS2 GUNPLAY`-Zeile
  am Wellenende nennt dieselbe Kill-Zahl (48/48 in Welle 1).
- **Lanes:** alle vier Lanes tragen Spawns; die stärkste hat 23/67 (34 %),
  27/77 (35 %), 22/67 (33 %) und 27/77 (35 %) — keine Lane hat die Mehrheit.
  Vorher (E8/E9): `0/34/0/33` und `0/36/1/40`; die beiden mittleren Lanes
  trugen über 50 %. Der Ausgleich kam nur über den Platzierungs-Score.
- **Kamera:** In allen 288 Releases `camera_off`, `camera_onscreen=0`,
  `camera_behind=0`, `camera_unavailable=0`. Beispiel E20:
  `WAVE SPAWN APPROACH mode=cadence wave=1 beat=0 serial=2 id=runner side=1
  slot=1 distance=500.8 band=mid x=573.8 y=146.7 camera=off screen=(706,-51)
  window=release`; die Bildschirmkoordinaten liegen außerhalb von 1280×720.
  `camera_candidates` zählt verworfene **Kandidaten** pro Lane (keine Gegner);
  `camera_deferred` zählt Releases, die die Freigabeprüfung wegen der Kamera
  verschoben hat (5+14 und 6+16, alle neu platziert). `unsafe_drops` zählt
  3 Sicherheitsverwürfe (E21), ebenfalls ersetzt. Die Prüfung läuft bei der
  Freigabe; eine Kamerabewegung danach ist nicht erfasst.
- Ein 120-px-Planungsrand wurde in E17/E18 getestet; er leerte die Seiten-Lanes
  (`0/34/1/32`, Mehrheit) und wurde verworfen. Es bleibt beim Rand 0.
- Die Bänder bleiben mid-lastig (Zielabstand 510); near/far kommen vor.
  Gemessen sind Welle 1–2 (Queue 67/77); spätere Wellen nicht.

**Legacy-Pfad** (`Build/spawnE22.log`, `-ws2auto` ohne Cadence-Schalter,
35 s): Welle 1 `queue_spawned=21`, `near/mid/far=0/15/6`,
`sides=6/7/2/6`, `camera_off=21`, `onscreen=0`, `behind=0`, `alive=0`,
`kills_wave=21`, `camera_deferred=0`, `unsafe_drops=0`. Vorher waren es
`1/6/2/12` (12/21 auf Lane 3); jetzt trägt keine Lane mehr als 7/21 (33 %).
Beispiel: `mode=legacy wave=1 id=runner side=0 slot=0 distance=640.6
band=mid x=-282.3 y=-452.0 camera=off screen=(90,753) window=release`. Der
Ring nutzt `PlacementRng`, nicht die Roster-Zufallszahl.

**Build:** `Build/gate_editor_spawn7.log`, `Result: Succeeded`, Exit 0.

**Nicht geändert:** Der Spawn-Beleg selbst änderte keine Waffen- oder
Schadenswerte; das spätere Balance-Paket senkt ausschließlich den eingehenden
Welle-1-Schaden (`OpeningDamageRelief`). Die Hook-freie FPS-Messung bleibt
unverändert. Die Gunplay-A/B-Bedingungen ändern sich nur in der Platzierung.
Kein Commit/Push/Release.

## Figuren und Auswahl: Vorbereitung (9. Dezember 2026) — historisch

> **Historisch (9. Dezember 2026, vor dem Asset-Import):** Die Aussagen
> „Jasmin/Ulrike sind noch nicht spielbar“ und „kein Henry-Rig“ sind überholt.
> Der aktuelle Stand steht im Abschnitt „Kandidat …“ oben.

Im separaten Zweig wird eine rasterförmige Figurenauswahl vorbereitet: Die
Wahl der Figur und die Bestätigung vor Arena, Einzelspiel und LAN sind zwei
getrennte Schritte. Die bestehende Figurenvorschau lässt sich im Quellcode
mit Maus und Berührung drehen. Das Raster zeigt bisher Namen statt Porträts;
Controller-Drehung und Kleidungsmasken fehlen. Für den neuen Code liegen
noch kein Unreal-Build und keine Windows-/Android-Bedienprüfung vor.
Das Hintergrundbild `Content/Data/BirthdaySkyline_Marleen.png` wurde im
Arbeitszweig um Jasmin, Henry und Ulrike erweitert und an die bereitgestellten
Vorlagen angepasst. Die tatsächliche Darstellung hinter dem Menü und auf
Android ist noch zu prüfen; der ursprüngliche Hintergrund bleibt in Git.

**Historisch:** Die gewünschten neuen Figuren Jasmin mit Hund Henry und
Ulrike waren zu diesem Zeitpunkt noch nicht spielbar. Separate
Meshy-/Blender-Arbeiten liegen unter
`D:/WS2-Meshy-Jasmin-Henry-20261209`,
`D:/WS2-Ulrike-Fotoreferenz-20261209` und
`D:/WS2-Sebbo-Meshy-20261209`. Die Fotoentwürfe und Animationen müssen vor
Integration auf Proportionen, Deformation, Performance, Material und
Lizenz-/Herkunftsnachweise geprüft werden. Gameplay, Henrys serverseitige
Zielwahl, LAN-Replikation und plattformübergreifendes Balancing fehlen.
Foto-Vorlagen bleiben außerhalb des öffentlichen Repositorys.

Freebuff arbeitet weiterhin in einem separaten Checkout; seine Änderungen
erst nach bestätigter Übergabe prüfen und gezielt übernehmen. Ein neues
Release mit diesen Änderungen ist nicht veröffentlicht.

Die isolierte UE-5.9-Probe für vier Niagara-Sprites hat den Importlauf mit
Ergebnis PASS beendet (`D:/WS2-UE59-Assetprobe-20261209/Evidence/niagara-import.json`).
Es gab im Shaderprotokoll zwei Diagnosen zu Engine-Debugmaterialien. Ein
sichtbarer Spieltest, Laufzeit- und Android-Nachweis stehen aus; die Effekte
wurden nicht in das Spiel übernommen.

## Release 1.1.11 und öffentlicher Update-Test (9. Dezember 2026)

GitHub hat [1.1.11](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.11)
um 18:05 Uhr veröffentlicht. Windows x64 und Android ARM64 wurden mit Unreal
5.9 aus Commit `da6123c` gebaut. GitHub meldet für beide Plattformpakete
dieselben SHA-256-Werte wie der lokale Build. Der erste Windows-Upload wurde
nach HTTP 404 wiederholt.

Die unveränderte Windows-Ausgabe 1.1.10 hat über ihren eingebauten Updater
den öffentlichen Download für 1.1.11 gefunden und das ZIP mit korrekter
SHA-256 in einem isolierten Profil gespeichert. Aus diesem ZIP wurde
1.1.11 separat gestartet. Die Android-APK wurde öffentlich heruntergeladen
und geprüft. Paketkennung und Signatur entsprechen 1.1.10, der Versionscode
ist 28. Ein Test auf dem Poco und die Kopie auf H: bleiben wegen fehlender
Geräteverbindung offen.

Im separaten Audiozweig hat der UE-5.9-Lauf zusätzlich die Signale für
einen bestätigten Kauf und eine Stufenbelohnung ausgelöst. Die GitHub-Version
1.1.11 ist die Update-Testfassung. Die neue Musik und die Menüsignale sind
für die nachfolgende Ausgabe vorbereitet.

## Menüregler und Zerlegen (9. Dezember 2026)

Die Lautstärkeschieber geben bei Änderung ein kurzes Auswahlsignal, höchstens
einmal alle 150 ms. Die Signalstärke folgt dem Effekt- und Gesamtregler.
Das Absenden der Zerlegen-Aktion im Shop löst ebenfalls ein Auswahlsignal aus.
Die erste Stufe des Zerlegen-Dialogs hat weiterhin keinen eigenen Ton.
Der Quellstand ist mit `git diff --check` geprüft. Ein UE-Build und ein
Spieltest dieser Ergänzung stehen noch aus.

## Platzvorbereitung für einen weiteren Build (9. Dezember 2026)

Auf E: wurden rund 3,5 GiB freigegeben, indem neun einzelne Zwischenprodukte
aus dem alten Pax-Aeterna-0.6.9-r4-Prüfstand per NTFS komprimiert wurden.
Betroffen sind zwei PCH-Dateien, ein Gradle-Zwischenbundle und vier Gradle-
Zwischenkopien von `libUnreal.so` und zwei Gradle-Symboltabellen. Vorher wurde geprüft, dass jede Datei nur
einen Hardlink hat und der alte Prüfstand nicht aktiv ist. Nach der
Komprimierung war die SHA-256 jeder Datei unverändert. E: hatte danach rund
20,5 GiB frei. Für eine neue Quellkopie und einen vollständigen Paketbau ist
mehr Reserve nötig; vor dem Bau erneut messen. Die Komprimierung ist mit
`compact /u <Datei>` umkehrbar.

## Spieler-Schrittklänge (9. Dezember 2026)

Vier SoundWave-Assets unter `Content/Art/Audio/Footsteps` stammen aus Kenney
RPG Audio 1.0, CC0 1.0. Die Original-OGGs wurden gegen die SHA-256-Angaben
des [Spiegels](https://github.com/euuuuuuan/moonshard-warden-public/blob/897d26af64aab4003b057b3910a7118279b927d8/CREDITS.md)
geprüft. [Originalquelle](https://kenney.nl/assets/rpg-audio).
Die Quellen und Filterung sind in `D:/WS2-Schritte-20261209/HERKUNFT.md`
festgehalten, der Import ist mit `Tools/import_footsteps.py` reproduzierbar.

Der lokal gesteuerte Pawn spielt bei jeweils 140 cm akzeptierter Bewegung eine
der vier Varianten. Stillstand, Blockade, Pause, Shop, Ausweichen und Down
setzen den Zähler zurück. Die Signale nutzen den Effektlautstärkeregler. Der
UE-5.9-Editor-Build und `WS2.Audio.FootstepCadence` bestanden. Im UE-5.9-
Spieltest wurden alle vier Varianten bei laufender Bewegung ausgelöst; Beleg
`outputs/ws2-audio/unreal59-footsteps-trace.log`. Dieser Lauf belegt die
Auslösung auf dem lokalen Windows-Prüfstand. Ein Hörtest der Mischung, die
Oberflächenzuordnung, der verpackte Android-Build und ein LAN-Gegenlauf stehen
noch aus. Freebuffs Änderungen sind noch nicht in diesem Zweig.

## Effektserie und Schrittklänge (9. Dezember 2026)

Im separaten Prüfprojekt `D:/WS2-UE59-Assetprobe-20261209` wurden vier Niagara-
Lightweight-Systeme für Funken, Mündungsfeuer, Staub und Abschuss-Splash
angelegt, gespeichert und in einem zweiten UE-5.9-Lauf erneut geladen. Der
Strukturbericht `Evidence/niagara-structure-reload.json` belegt zwölf Bilder
im 4×3-Atlas, ein Drittel Sekunde Lebensdauer, einen Burst und die Ausrichtung
des Spritzers parallel zum Boden. UE 5.9 verwendet am Sprite-Renderer
`sub_image_blend`. Der Strukturtest läuft mit NullRHI und prüft keine Shader,
keine sichtbare Wiedergabe und keinen Kampf. Der Bild- und Laufzeittest auf
Windows und Android sowie die Integration in den gemeinsamen Stand stehen aus.
Den Abschuss-Splash beim bestehenden replizierten Kill-Ereignis auslösen und
dessen Begrenzung für dichte Wellen erhalten.

Vier vorbereitete Schrittklänge stehen in `D:/WS2-Schritte-20261209`. Die
Originale stammen aus Kenney RPG Audio 1.0 unter CC0, Herkunft und SHA-256
sind in `HERKUNFT.md` dokumentiert. Die mono-WAVs haben 32 kHz und −9 dBFS
Peak. Der Audiozweig enthält sie für die Bewegung des lokalen Spielers. Die
Mischung, die Oberflächenzuordnung, der gepackte Android-Lauf und der
LAN-Gegenlauf stehen noch aus.

## Menü-Audio Nachprüfung (9. Dezember 2026)

Lobby-Auswahl, Shop-Neuwürfeln, Reservieren, Weiter und weitere Optionen nutzen
jetzt die Auswahl- oder Bestätigungsklänge über ihre gemeinsamen Aktionen für
Maus, Touch und Controller. Der autoritativ ausgelöste Shop-Kaufklang wird
zuverlässig an den jeweiligen Client übertragen.

Die eigens für Shop und Pause gemischten Stücke erhalten keine zusätzliche
Absenkung um 5 bzw. 9 dB. Bei Arenamusik als Ersatz bleiben die Absenkungen
erhalten. Säge- und Warnungs-Ducking gelten weiterhin. Die finale Lautstärke auf
Windows-Lautsprechern und dem Poco ist noch anzuhören.

UE 5.9 hat die geänderten Editorquellen kompiliert. Der Automationstest
`WS2.Audio.MenuMusicContexts` bestand mit zusätzlichen Pegelprüfungen. In
separaten UE-5.9-Läufen wechselte das Studiologo ins Titelstück, die Pause
spielte ihre eigene Musik und nach dem Schließen lief das Spiel weiter. Der
Shop startete sein eigenes Stück. Beide neuen Tracks protokollierten 0 dB
zusätzliche Kontextabsenkung.

Der Niagara-Effektprüfstand wurde während des ersten Shaderdurchlaufs
beendet, um Ressourcen für Freebuff und die Audioabnahme freizugeben. Ein
fertiger Effekt- und Android-Spieltest steht aus.

## Menü-Audio in Unreal 5.9 (9. Dezember 2026)

Die Audio-Änderungen liegen im Arbeitszweig `ws2/menu-audio` auf der Basis von
`da6123c`. Das 3,5-Sekunden-Studiologo, Hauptmenü, Shop und Pause verwenden ein
eigenes D-Moll-Motiv bei 112 BPM. Intro und Titel wechseln beim Schließen des
Studio-Overlays. Pausenmusik läuft auch beim lokalen LAN-Menü, wo die Welt
weiterspielt. Beim Verlassen von Shop oder Pause setzt der Arenatrack nahe am
vorherigen Abspielpunkt fort.

Die sechs kurzen Signale decken Auswahl, Bestätigung, Zurück, abgelehnte Aktion,
Kauf und Stufenbelohnung ab. Der Kauf- bzw. Belohnungston hängt am Ergebnis des
autoritativen Shop-Aufrufs und geht nur an den betreffenden Spieler. Die
Lautstärke folgt den vorhandenen Reglern für Musik und Effekte.

Die zehn 32-kHz-Quellen lassen sich mit
`python Art/scripts/build_menu_audio.py <WAV-Zielordner>` reproduzieren.
`Tools/import_menu_audio.py` liest den Ordner aus `WS2_MENU_AUDIO_WAV_DIR` und
liegt unter UE 5.9 für einen erneuten Import bereit. Die Assets unter
`Content/Art/Audio/Menu` wurden mit UE 5.9 importiert. Die PCM-Schleifengrenzen
sind samplegleich. Die 26-Sekunden-Hörprobe misst −18,4 LUFS und −5,0 dBTP.

Computer Use scheiterte beim Start der lokalen Laufzeit. Musik und Menüklänge
wurden deshalb lokal komponiert. Der eigenständig gebaute Update-Kandidat
`v1.1.11` basiert auf `da6123c`. Das Menü-Audio gehört zu einem Folgepaket. Der UE-5.9-Editor-Build hat die
Audio- und Menüdateien kompiliert. Der Automationstest
`WS2.Audio.MenuMusicContexts` sowie die Laufzeitproben für Studiologo → Titel,
Pause → Arena und den geöffneten Shop bestanden. Der Auswahlsound hat während der
Pause ausgelöst. Die Intro-Uhr liegt am PlayerController, damit der Übergang
unabhängig vom Slate-Zeichentakt erfolgt. Audio in einem gepackten Android-Build
und die Abstimmung auf den Lautsprechern des Poco bleiben offen.

## Wächter-Silhouette (8. Dezember 2026, nach 1.1.5)

Der Wächter (`sentinel`, KI `sentinel`, Form `eye`) trug im Gefecht denselben
runden Körper wie die übrige Menge. Aus der Arenakamera war er nur als weitere
lachsfarbene Kugel zu erkennen; in der dichten Testwelle mit 252 Wächtern gab es
keinen Anhaltspunkt, wo die langsamen Strahlschützen stehen.

Der Wächter hat jetzt eine eigene Hülle: vier getrennte Panzerplatten um ein
achteckiges Linsengehäuse mit heller Linse, 272 Dreiecke, drei Materialplätze
(Rumpf, Zierrat, Linse), die zur Laufzeit einzeln eingefärbt werden. Rumpf tief
rot, Zierrat fast schwarz, Linse bernsteinfarben – der Kontrast trägt bis zur
kleinsten Darstellung, in der die Hülle nur rund dreißig Pixel breit ist. Im
Brandmauer-Stand wird der Rumpf messingfarben, damit die Maschine zur dortigen
Besetzung passt. Die vier Platten drehen sich langsam (22 Grad je Sekunde), damit
die Hülle im Stand nicht wie ein Aufkleber wirkt; die Drehung ist reine
Darstellung und ändert keine Zielrichtung.

Die Farbwahl ist bewusst getroffen: Die Abschussmarker leuchten mit
HDR-Werten um `(1.85, 0.16, 0.10)`, der Spielerring ist weiß. Eine weiße Linse
hätte mit dem Spieler konkurriert, eine gesättigte rote Hülle mit den Markern.
Deshalb trägt die Hülle ein dunkles Rot und die Linse Bernstein; im dichten Lauf
bleibt der Spieler der hellste Punkt.

Geändert wird ausschließlich die Darstellung. Trefferradius, Rüstung 6,
Tempo 30 und der Strahlangriff bleiben unverändert; fehlt das Asset, fällt der
Wächter auf den bisherigen Körper zurück. Die übrigen Gegner nutzen weiterhin
ihren bisherigen Pfad.

Belege: [vorher](D:/WS2-Sentinel-20261208/vorher/sentinel-vorher.png) stammt aus
dem ausgelieferten `1.1.5`-Paket, [nachher](D:/WS2-Sentinel-20261208/nachher3/sentinel-nachher3.png)
aus dem Editor-Build dieses Stands; beide mit denselben Abnahmeflags
(`-ws2perf=250 -ws2perfarchetype=sentinel -ws2shooterdenseshot`), 252 Wächter,
1440 × 810. Der Lauf vom 8. Dezember 2026, 18:55 Uhr, meldet im Trace
`SENTINEL SHELL mesh=/Game/Art/Enemies/SM_SentinelShell slots=3 scale=0.576
visualR=26.86`.

Im gemischten Lauf (`-ws2perf=250`, 229 von 251 Gegnern gleichzeitig) steht der
Wächter als rotes Plattenkreuz zwischen den grauen Soldaten und den gelben
Schwärmlingen und ist auf den ersten Blick zu finden; der Spielerring bleibt der
hellste Punkt. Bei 255 Wächtern gleichzeitig dominieren die roten Platten das
Bild - eine Lastprobe, keine normale Welle; dort stehen wenige Wächter neben
Soldaten und Schwärmlingen.
[Gemischte Welle](D:/WS2-Sentinel-20261208/gemischt-250/user/Saved/Screenshots/WindowsEditor/WS2_kurpark.png)

## Updateprüfung im Spiel (8. Dezember 2026)

Der Dienst prüft beim Aufbau des Titelmenüs einmal, lädt bei einem Treffer das
passende Paket (`bDownloadPairedUpdates=True`), prüft die SHA-256 und bietet es
im Banner an. Belegt am gepackten Windows-Paket:

- Lokaler Feed über `-ws2updateapi=http://127.0.0.1:<port>/releases` mit Tag
  `v1.1.7`: Banner `UPDATE  Version 1.1.7 …`, Knopf und `AUSBLENDEN`, Version
  `1.1.6` unten links (`D:/WS2-Update-20261208/v1.1.7/title.png`).
- Feed mit `v1.1.5`: kein Banner (`…/v1.1.5/title.png`).
- Echter Endpunkt ohne Override: `WS2 UPDATE check local=1.1.6
  endpoint=https://api.github.com/repos/chaotiKKK/Wiesbaden-Survivors-2/releases?per_page=20`
  → `status=current` (Editor-Lauf, `C:/Users/HP/AppData/Local/Temp/ws2-update-editor.log`).
- Seitenverhältnis des Pocos (2712 × 1220), gerendert mit 1356 × 610 über
  `-ws2mobiletitleproof`: Touch-Layout, Banner und Knöpfe passen ohne
  Abschneiden (`D:/WS2-Mobile-20261208/title-touch.png`,
  `D:/WS2-Update-20261208/v1.1.8-mobile/title.png`). Das ist eine Layoutprobe im
  Editor, kein Lauf der APK.
- Automationsfamilie `WS2.Update` (6 Tests) besteht.

Der Bannerknopf hieß immer `UPDATE ÖFFNEN`, auch wenn er nach einem
fehlgeschlagenen Download erneut lädt. `UWS2UpdateService::GetActionLabel()`
liefert jetzt `WIRD GELADEN …`, `ERNEUT VERSUCHEN` oder `UPDATE ÖFFNEN`, und der
Fehlertext wiederholt den Hinweis nicht mehr.

Für Android liegt die Gegenstelle in `Source/WS2Gameplay/Android/WS2StudioSplash_UPL.xml`:
`AndroidThunkJava_WS2ExportUpdate` startet den Systemdialog „Dokument erstellen“
und kopiert die geprüfte APK dorthin. Die Methode steckt in der gebauten APK
(`classes14.dex`).

## APK-Installation aus dem Spiel (9. Dezember 2026)

Worktree `D:/WS2-Android-Installer-20261209/WiesbadenSurvivors2`, Branch
`ws2/android-installer-20261209` aus Tag `v1.1.12`. Nach der SHA-256-Prüfung
öffnet `AndroidThunkJava_WS2InstallUpdate` die APK über eine private
FileProvider-URI (`${applicationId}.ws2update`) mit temporärem Lesegrant im
System-Paketinstaller. Vorher prüft Java Paket-ID, höheren `versionCode`, den
vollständigen Signatursatz und dass die Datei unter `Updates/` liegt. Fehlt die
Freigabe für unbekannte Apps, öffnet das
Spiel die passende Systemeinstellung und versucht es nach der Rückkehr erneut;
Abbruch und Activity-Neustart setzen über `SharedPreferences` und
`onSaveInstanceState` wieder auf. Ohne Installer bleibt der Speichern-Dialog als
Rückweg. Windows öffnet weiter den Downloadordner.

Details und Testplan: `Docs/Android-Update-Installation.md`. Statische Prüfung:
`python -m unittest Tools.test_android_update_install -v` (13 Tests bestanden).
Die Installer-Schranke in `Tools/check_android_release.py` gilt ohne Flag erst ab
1.1.13, damit 1.1.12 weiter prüfbar bleibt. `--require-installer` erzwingt sie,
`--no-require-installer` überspringt sie; der Lauf meldet
`ANDROID_INSTALLER_GATE on|off`.
Gegenprobe am veröffentlichten 1.1.12-APK: ohne Schranke `PASS`, mit
`--require-installer` `FAIL` wegen fehlendem `REQUEST_INSTALL_PACKAGES`.

Das signierte ARM64-APK aus diesem Worktree wurde am 10. Dezember gebaut:
`D:/WS2-Android-Installer-20261209/apk-proof-final/WiesbadenSurvivors2-Android-arm64.apk`
(266.804.867 Bytes, SHA-256 `e341d988…f59c`, `BUILD SUCCESSFUL`, Exit 0). Im
gebauten Manifest stehen `REQUEST_INSTALL_PACKAGES`, der private
`androidx.core.content.FileProvider` mit Authority
`de.wiesbadensurvivors.ws2.ws2update`, `exported=false` und
`grantUriPermissions=true`; `res/xml/ws2_update_paths.xml` ist vorhanden. Die
Signatur ist unverändert (Debug-Zertifikat `34ee8756…a1c9`, wie 1.1.12). Das
Paket ist noch 1.1.12/Code 29 und wurde **vor** der Signatursatz-, Pfad- und
Re-Check-Härtung gebaut. Es ist daher nur ein Manifest-Beleg, kein
Upgrade-Paket und kein Beleg für den neuen Java-Code. Der Quellstand steht jetzt
auf 1.1.13/30. Ein echter Upgrade-Test von 1.1.12 auf ein neu gebautes,
signiertes APK mit `StoreVersion=30` steht aus: Am 9. Dezember war kein
ARM64-Gerät per `adb` verbunden, das AVD `ws2-qa-116` ist x86_64.

## Buildfenster und Lock-Gates (10. Dezember 2026)

Bis zum exklusiven Fenster des Hauptchats wird kein weiterer Unreal-Build
gestartet. Die Vorversuche des letzten Laufs scheiterten zuerst an
`ConflictingInstance` (fremder UBT-Mutex) und dann an
`Unable to build while Live Coding is active` (fremder `UnrealEditor.exe`).
Es wurde kein fremder Prozess beendet; ein Wächter wartete auf eine freie
Lücke, danach lief der Build durch. Der Manifest-Beleg ist mit dem vorhandenen
APK bereits erbracht; das nächste Fenster ist nur für 1.1.13/30 und den
Upgrade-Test nötig.

Vor dem nächsten Start prüfen:

- kein `UnrealEditor.exe` (Live Coding),
- kein laufender `UnrealBuildTool`/`AutomationTool`/`dotnet`-Build,
- D: frei genug (zuletzt 20 GiB; der Hauptchat nennt 17 GiB).

Keine wiederholten oder parallelen Builds. Befehl und Ausgabe stehen in
`Docs/Android-Update-Installation.md`.

## Poco-Prüfung (8. Dezember 2026)

Das Poco hing zu Beginn der Sitzung an USB (`adb`-Serie `f030379a`, Modell
`24117RK2CG`), fiel aber vor der Installation ab und meldete sich auch nach
`adb kill-server` nicht zurück. Ein Lauf auf dem Gerät ist deshalb **nicht**
belegt.

Ersatzweise ein Emulator: eigenes AVD `ws2-qa-116` (Android 36, x86_64,
1080 × 2340, 8 GB Daten). Die x64-APK installiert dort (`Success`), die
`GameActivity` startet und bleibt im Fokus, aber es kam kein Bild: `screencap`
lief mit Host-GPU in einen Timeout und mit `swiftshader_indirect` antwortete die
Shell nicht mehr. Ein Android-Lauf bleibt damit offen. Geprüft wurde am Paket selbst: `aapt dump badging`
(`de.wiesbadensurvivors.ws2`, `1.1.6`, Code 23, minSdk 26, targetSdk 36),
APK-Signatur v2, nur `arm64-v8a`, Update-Methode im Dex, `SM_SentinelShell` im
eingebetteten OBB.

## Paketstand `1.1.6` (Windows)

`py -3 Tools/release_build.py --version 1.1.6 --step buildcookrun --dist
D:/WS2-1.1.6-Build` hat ein Windows-Paket gebaut (`RELEASE_BUILD_OK`, Exit 0) und
im Paket selbst geprüft:
`SENTINEL SHELL mesh=/Game/Art/Enemies/SM_SentinelShell slots=3 scale=0.576
visualR=26.86` aus einer Shipping-Ausführung mit 255 Wächtern, dazu eine
Aufnahme, auf der die Plattenkreuze mit bernsteinfarbener Linse gezeichnet sind
([gepackter Lauf](D:/WS2-Sentinel-20261208/gepackt2/user/Saved/Screenshots/Windows/WS2_kurpark.png)).
Der Cook läuft über `+DirectoriesToAlwaysCook=(Path="Art")` in
`Config/DefaultGame.ini`.

Für Android baut `py -3 Tools/package_android.py --out D:/WS2-Android-1.1.6
--architecture arm64 --configuration Shipping` ein signiertes APK
(`de.wiesbadensurvivors.ws2`, 1.1.6, Versionscode 23, v2-Signatur, 267 MB,
SHA-256 `4b4104b2…3ef1`, rund 14 min). `assets/main.obb.png` im APK enthält
`SM_SentinelShell` - der Wächter ist also auch dort mitgekocht.

| Paket | Datei |
| --- | --- |
| Windows | `D:/WS2-1.1.6-Build/Dist/WiesbadenSurvivors2-1.1.6.zip` (423 MB, SHA-256 `B0B4EEDC…585CD`) |
| Windows Symbole | `…-debug-symbols.zip`, `…-engine-extras.zip` |
| Android | `D:/WS2-Android-1.1.6/WiesbadenSurvivors2-Android-arm64.apk` (SHA-256 `4b4104b2…3ef1`) |

Beide Pakete sind **lokal und nicht veröffentlicht**. Solange kein Release mit
Tag `1.1.6` existiert, vergleicht die Updateprüfung weiter gegen `1.1.5` und
bietet dieses Paket niemandem an.

Werkzeuge: `Tools/build_sentinel_shell.py` (Blender, schreibt
`Art/Export/Enemies/SM_SentinelShell.fbx`) und `Tools/import_sentinel_shell.py`
(Unreal, kopflos, drei Materialplätze, Bericht in `Saved/WS2/sentinel_hull.json`).

Welche Gegnertypen die Hülle tragen, merkt sich `SentinelHullDefs` (ein Set statt
eines einzelnen Index): bekäme ein zweiter Typ `ai=sentinel`, dreht sich seine
Hülle ebenfalls. Ein vierter Materialplatz erbt die Zierrat-Farbe statt der
Körperfarbe, damit kein Teil lachsfarben wird.

Der Massenimport `Tools/import_assets.py` verwarf FBX-Materialien und hätte die
drei Plätze bei einem gewöhnlichen Lauf still auf einen reduziert. Deshalb kennt
`Tools/ue_import.py` jetzt `import_materials`, und `MULTI_SLOT_MESHES` in
`import_assets.py` nennt die Meshes, deren Plätze erhalten bleiben müssen. Der Automationstest `WS2.Enemies.SentinelHull` prüft drei Plätze, eine LOD-Stufe,
die flache Form und 150 bis 600 Dreiecke, damit ein solcher Rückfall auffällt
statt nur anders auszusehen; die Dreieckszahl ist bewusst ein Bereich, damit ein
Artdurchlauf den Platzvertrag nicht bricht.

Der Quellstand trägt jetzt `1.1.6` (Android `StoreVersion` 23) mit
[Release-Notizen](Docs/Release/v1.1.6/NOTIZEN.md). Die veröffentlichten
`1.1.5`-Pakete für Windows und Android bleiben unverändert; das Windows-Paket
`1.1.6` oben ist ein lokaler Prüfbau, kein Release.

## Gemeinsame Testversion 1.1.5

Windows x64 und Android ARM64 wurden mit Unreal Engine 5.9.0 Preview 2 gebaut.
Die Paketprüfung bestätigte 73 identische Spieldateien und die Windows-ZIP-
Übereinstimmung mit dem Staging. Android verwendet dieselbe Paket-ID und
Signatur wie 1.1.4 mit erhöhtem APK-Code 22. Für diesen Lauf wurde kein
physisches Android-Gerät eingesetzt.

Im Windows-Paket lösten alle 172 Stufen von 43 Waffen im Waffentest aus.
Der Kurpark-Lastlauf zeigte Bodenwarnungen für Rundumsalven und bestätigte
32 Warnungen vor potenziellen Salven sowie 30 abgefeuerte Salven. Der
Treffertest bestätigte 9 LP für einen Spuckertreffer und 15 LP für einen
Mörsertreffer. Ausweichen und vollständige Deckung verhinderten den Schaden.
Der neue Wasserverlauf beginnt an der Düse und berücksichtigt die Flugzeit.
Der native Test bestätigt das Nachziehen nach einer seitlichen Bewegung.
Die manuelle Updatesuche löste im Paket eine zweite Abfrage aus und zeigte
bei einer gültigen Antwort ohne neuere Version den aktuellen Stand an.

[Release-Notizen](Docs/Release/v1.1.5/NOTIZEN.md) ·
[GitHub-Vorabversion](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.5) ·
[Paketprüfung](D:/WS2-1.1.5-Release-20261208/paired-package-verification.json) ·
[Updatesuche](D:/WS2-1.1.5-Abnahme/Hauptmenue/update-suche.png) ·
[Zielordner auf H: (GTA)](H:/Release-1.1.5)

## Lokaler Entwicklungsstand nach 1.1.4

Bei einem eigenen Kettensägenangriff senkt der Audiomix die Arenamusik kurz
um 5,5 dB ab. Die Musik läuft weiter und kehrt nach dem Hieb weich zur
eingestellten Lautstärke zurück. Bosswarnungen und die niedrigere
Pausenlautstärke behalten Vorrang. Der Test im Kurpark startete mit 300
Gegnern und bestätigte bei drei Sägehieben die Absenkung, die Rückkehr zur
Ausgangslautstärke und einen lückenlosen Tonmitschnitt mit Arenamusik.
Drei native Audiotests bestanden. In Brandmauer sind zwei Namenskonflikte
behoben. Der Unreal-5.9-Editor-Build bestand mit zusammengefassten
Quelldateien und deaktivierter adaptiver Unity-Ausnahme für geänderte Dateien.
Die Änderungen liegen im lokalen Entwicklungsstand. Windows- und
Android-Pakete der Geburtstagsedition bleiben auf dem geprüften Stand 1.1.4.
[Hörprobe](D:/WS2-Saege-Musik-20261208/Tonabnahme/Saegenprobe.wav) ·
[Messbericht](D:/WS2-Saege-Musik-20261208/Tonabnahme/bericht.json) ·
[Editor-Build](D:/WS2-Saege-Musik-20261208/Unity-Build-Endstand.log)

## Fire TV Stick

Amazon führt den Fire TV Stick 4K Max von 2023 und den 4K Plus von 2025 mit
Fire OS 8 und 32-Bit-App-Schnittstelle. Der installierte Unreal-5.9-Android-
Build kennt ARM64 und x64. Die signierte Spiel-APK enthält `arm64-v8a`.
Der Fire TV Stick 4K Select von 2025 sowie Fire TV Stick HD und 4K der dritten
Generation von 2026 verwenden Vega OS. Für dessen native Apps stellt Amazon
ein eigenes SDK bereit.
[4K Max](https://www.developer.amazon.com/docs/device-specs/device-specifications-fire-tv-streaming-media-player?v=ftvstick4kmax_gen2_16) ·
[4K Plus](https://www.developer.amazon.com/docs/device-specs/device-specifications-fire-tv-streaming-media-player?v=ftvstick4kplus) ·
[4K Select](https://www.developer.amazon.com/docs/device-specs/device-specifications-fire-tv-streaming-media-player?v=ftvstick4kselect) ·
[Amazon-Geräteübersicht](https://www.developer.amazon.com/docs/device-specs/identify-fire-tv-devices) ·
[Epic zu 32 Bit](https://dev.epicgames.com/documentation/en-us/unreal-engine/hardware-and-software-specifications-for-unreal-engine) ·
[Vega SDK](https://www.developer.amazon.com/docs/vega-native/2.0/vega-overview)

Der gemeldete Fire TV Stick mit Fire OS 7.7.1.8 lässt sich über den Präfix
`G071EL` der 3. Generation von 2020 zuordnen. Amazon dokumentiert für dieses
Modell Fire OS 7 und eine 32-Bit-App-Schnittstelle. Die aktuelle ARM64-APK
ist mit dieser Schnittstelle inkompatibel. Für dieses Modell kommt lokales
Streaming vom Windows-PC über Steam Link oder Moonlight infrage. Das Gerät
war bei der Prüfung per ADB nicht erreichbar. App-Verfügbarkeit, Controller
und die Übertragung müssen am Stick geprüft werden.
[Kennungszuordnung](https://gist.github.com/rw-r-r-0644/ac0a80c858130ac67210bf1306bc13ca) ·
[Amazon zur 3. Generation](https://developer.amazon.com/docs/device-specs/device-specifications-fire-tv-streaming-media-player?v=ftvstickgen3) ·
[Valve zu Fire TV](https://store.steampowered.com/remoteplay) ·
[Moonlight für Fire OS](https://github.com/moonlight-stream/moonlight-android)

## Gemeinsame Testversion 1.1.4

Das Abschussfeedback kann bis zu 28 Orte gleichzeitig markieren. In einer
dichten Salve teilen sich nahe Abschüsse derselben Gegner- und Trefferart
einen roten Marker und einen stärkeren Bodenspritzer. Der Effekt bleibt am
ersten Abschussort und behält seinen Zeitablauf. Maximal zwölf Abschussorte
gleichzeitig erhalten zusätzlich Bruchstücke, Staub und Funken. Davon sind
neun für gewöhnliche Gegner verfügbar. Der Abschussklang wird weiterhin am
Audio-Ausgabegerät abgespielt.

Im Kurpark auf dem Poco F7 Pro traf Blindgängers Sprengsatz im Ausgangslauf
295 Gegner. 1.1.3 zeichnete 14 einzelne Marker samt Spritzern. Im Lauf mit
1.1.4 traf der Sprengsatz 293 Gegner. Die 28 sichtbaren Marker standen für
250 Abschüsse. Der Extremtest lud jeweils 300 Schwarmgegner als Lastfall.
Der WLAN-Lauf mit dem Poco als Gastgeber traf 257 Gegner. Am Windows-Gast
erschienen kompakte Bodenspritzer und Gruppenmarker mit bis zu 13 Abschüssen
pro Marker. Die Einzeleffekte können bei einem engen Massenabschuss weiterhin
auf der Bildschirmfläche überlappen.
[Vorher auf dem Poco](D:/WS2-Abschussfeedback-20261208/Marker-Poco-1.1.3/salve.png) ·
[Nachher auf dem Poco](D:/WS2-Abschussfeedback-20261208/Marker-Poco-1.1.4/salve.png) ·
[Ausgangsmessung](D:/WS2-Abschussfeedback-20261208/Marker-Poco-1.1.3/marker-messung.json) ·
[Vergleichsmessung](D:/WS2-Abschussfeedback-20261208/Marker-Poco-1.1.4/marker-messung.json) ·
[WLAN-Gastmessung](D:/WS2-Abschussfeedback-20261208/Marker-Poco-1.1.4-LAN/gast-messung.json)

Windows x64 und Android ARM64 wurden mit Unreal Engine 5.9.0 Preview 2 gebaut.
Die Paketprüfung bestätigte 73 identische Spieldateien und beide Prüfsummen.
Das Poco installierte APK-Code 21 bei unveränderter Paket-ID und
Erstinstallationszeit. Fünf gezielte Unreal-Tests bestanden. Die Python-Suite
meldete 148 Tests mit einem Skip. Im Gegenlauf lauschte Windows am bereits
freigegebenen WLAN-Pfad auf UDP 7777. Das Poco trat per Direktverbindung als
Leonidas bei und der Windows-Host meldete zwei Spieler im Kurpark. Die
Firewallprüfung bestätigte die bestehenden drei lokalen Regeln. Die 30
Dateien der neuen Windows-Installation stimmen mit dem Staging überein. Die
vorherige Installation wurde unter `D:/WS2-1.1.4-WLAN-Gegenlauf/Windows-vor-1.1.4`
gesichert und per SHA-256 abgeglichen.
[Windows-Spielordner](C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Spielen/Windows) ·
[WLAN-Gegenlauf](D:/WS2-1.1.4-WLAN-Gegenlauf/bericht.json) ·
[Firewallprüfung](D:/WS2-1.1.4-WLAN-Gegenlauf/firewall-check.log)
[Windows-ZIP](D:/WS2-1.1.4-Pakete-20261208/WiesbadenSurvivors2-1.1.4-Windows-x64.zip) ·
[Android-APK](D:/WS2-1.1.4-Pakete-20261208/WiesbadenSurvivors2-1.1.4-Android-arm64.apk) ·
[Prüfsummen](D:/WS2-1.1.4-Pakete-20261208/SHA256SUMS.txt) ·
[Unreal-Tests](D:/WS2-Abschussfeedback-20261208/Marker-Regression-nachher/game.log)

Im paketierten Windows-Spiel bestanden alle sechs Messer- und
Kettensägenangriffe. Der Test erfasste bis zu 300 gleichzeitig aktive Gegner
beim Messer und 284 bei der Säge. Für beide Waffen wurden je drei
Tonwiedergaben bei geöffnetem Effektkanal ausgelöst. Die Musik war während
dieser Messung ausgeschaltet.
[Angriffsprotokoll](D:/WS2-1.1.4-Messer-und-Saege/Abnahme/bericht.json)

Die Family-&-Friends-Vorabversion wurde am 8. Dezember 2026 um 16:56 Uhr MEZ
mit beiden Paketen, der SHA-256-Datei und drei Screenshots veröffentlicht.
Der Tag `v1.1.4` verweist auf den getesteten Commit `864bb53` im Release-Zweig
`ws2/unified-playtest-20261208`. Die Python-Tests und die vollständige
Downloadprüfung bestanden auf GitHub. Der bestehende Windows-Workflow
verwendet einen selbstgehosteten Unreal-5.8-Runner und wurde für diesen Tag
abgebrochen. Die Pakete stammen aus dem lokalen Unreal-5.9-Build.
Auf H: (GTA) liegen beide Pakete mit Prüfsummen unter `H:/Release-1.1.4`.
Die Kopien stimmen per SHA-256 mit den geprüften Paketen überein.
[Release-Notizen](Docs/Release/v1.1.4/NOTIZEN.md) ·
[GitHub-Release](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.4) ·
[Python-Tests](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/48093818979) ·
[Downloadprüfung](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/48099777041) ·
[Windows-Workflow](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/48093788851)

## Gemeinsame Testversion 1.1.3

Leonidas' Fähigkeit Löschstrahl nutzt dieselbe durchgehende Schlauchgeometrie
wie seine Startwaffe. Der Strahl setzt an der animierten Düse an und endet an
der ersten Deckung. Die Fähigkeit verteilt ihre Wirkung auf drei Drucktakte
mit abnehmender Stärke hinter dem ersten Ziel. Bis zu vier Gegner je Takt
werden getroffen. Die normalen Waffenangriffe warten, bis der Druck nachlässt.
Der bestehende Neun-Sekunden-Cooldown bleibt erhalten.

Der direkte Vorher-nachher-Test zeigt am vorderen Ziel 36,00 LP Verlust in einem
Treffer in 1.1.2 und dreimal 12,00 LP in 1.1.3. Das Ziel hinter der Spielfigur
blieb ungetroffen. Zeitmessungen mit den fertigen Windows- und Android-Paketen
erfassten je drei Drucktakte mit rund 0,15 s Abstand und null Wasserprojektile.
Die getrennten Bildläufe zeigen den Strahl bei 286 aktiven Gegnern unter
Windows und bei 285 auf dem Poco F7 Pro. Beim Android-Bildlauf verzögerte die
interne Bildschirmaufnahme die Ausführung. In der Zeitmessung ohne Aufnahme
liefen alle drei Takte. Das Poco aktualisierte das Basisspiel auf APK-Code 20
bei gleichem Paketnamen und unveränderter Erstinstallationszeit.
[Windows-ZIP](D:/WS2-1.1.3-Pakete-20261208/WiesbadenSurvivors2-1.1.3-Windows-x64.zip) ·
[Android-APK](D:/WS2-1.1.3-Pakete-20261208/WiesbadenSurvivors2-1.1.3-Android-arm64.apk) ·
[Prüfsummen](D:/WS2-1.1.3-Pakete-20261208/SHA256SUMS.txt) ·
[Windows-Kampfbild](D:/WS2-Abschussfeedback-20261208/Windows-1.1.3/kraftstrahl.png) ·
[Android-Kampfbild](D:/WS2-Abschussfeedback-20261208/Poco-1.1.3/kraftstrahl.png) ·
[Windows-Zeitmessung](D:/WS2-Abschussfeedback-20261208/Windows-1.1.3/bericht.json) ·
[Android-Zeitmessung](D:/WS2-Abschussfeedback-20261208/Poco-1.1.3/bericht.json)

Vier gezielte Unreal-Tests bestanden. Die Python-Suite meldete 148 Tests mit
einem Skip. Beim Abschussfeedback zeigte der reproduzierte 1.1.2-Lastfall
51 Abschussereignisse im selben Takt, davon wurden 14 gezeichnet. Dieser
Lastfall führte zur Überarbeitung des Effektbudgets in 1.1.4.
[Unreal-Tests](D:/WS2-Abschussfeedback-20261208/Unreal-Tests/game.log) ·
[Messung des Abschussbudgets](D:/WS2-Abschussfeedback-20261208/Ausgang/burst-baseline.json)

Im WLAN lud das Poco als Gastgeber zu Brandmauer ein. Der Windows-Gast trat
bei, zeigte den replizierten Wasserstrahl und spielte mit Leonidas und
Kiosk-Manni Welle 1. In der Android-Aufnahme befindet sich die von Leonidas
manuell ausgelöste Fähigkeit in der Abklingzeit. Für diese Version stehen der
WLAN-Gegenlauf mit Windows als Host und die GitHub-Veröffentlichung aus.
[WLAN-Kampf](D:/WS2-Abschussfeedback-20261208/WLAN-1.1.3/kampf.png) ·
[Windows-Gastprotokoll](D:/WS2-Abschussfeedback-20261208/WLAN-1.1.3/guest.trace)

## Gemeinsame Testversion 1.1.2

Windows x64 und Android ARM64 wurden mit Unreal Engine 5.9.0 Preview 2 gebaut.
Beide SHA-256-Prüfsummen wurden gegen die fertigen Pakete bestätigt. Der
Paketprüfer bestätigte 73 identische Spieldateien. Das Poco F7 Pro aktualisierte
das Basisspiel von APK-Code 18 auf 19. Paket-ID und Zeitpunkt der
Erstinstallation blieben gleich.
[Windows-ZIP](D:/WS2-1.1.2-Pakete-20261208/WiesbadenSurvivors2-1.1.2-Windows-x64.zip) ·
[Android-APK](D:/WS2-1.1.2-Pakete-20261208/WiesbadenSurvivors2-1.1.2-Android-arm64.apk) ·
[Prüfsummen](D:/WS2-1.1.2-Pakete-20261208/SHA256SUMS.txt) ·
[Paketprüfung](D:/WS2-1.1.2-Pakete-20261208/paired-package-verification.json)

Die beiden Paketfassungen spielten zusammen per WLAN. Das Poco richtete die
Brandmauer-Lobby mit Sylvia ein und Windows trat mit Leonidas bei. Die Partie
endete in Welle 1 mit bis zu 45 gleichzeitig aktiven Gegnern und 33 Abschüssen.
Die Windows-Aufzeichnung erfasste bei 12 Dartpfeilen Zwischenpositionen auf
der Höhenachse. In 1.213 auswertbaren gegnerischen Bewegungsintervallen lag
die größte Pause nach Ende der Überblendung bei 6,34 ms.
[LAN-Lobby](D:/WS2-Kampf-20261208/WLAN-Paket-1.1.2/lobby-zwei-spieler.png) ·
[Dartflug](D:/WS2-Kampf-20261208/WLAN-Paket-1.1.2/dart-motion.json) ·
[Gegnerbewegung](D:/WS2-Kampf-20261208/WLAN-Paket-1.1.2/guest-holds.json)

Die Python-Suite meldete 148 Tests mit einem Skip. Offen sind der Gegenlauf
mit Windows als WLAN-Host, längere Koop-Partien mit beiden Paketfassungen und
die Veröffentlichung auf GitHub.

## Messung der LAN-Gastansicht

Im Brandmauer-Einsatz „Innenstadt“ war das unveränderte Poco mit 1.1.1 der
WLAN-Gastgeber. Windows lief als Gast mit 1280 × 720 im Offscreen-Modus.
Beide Läufe spielten die erste Welle mit derselben Figur und Eingabefolge.
Die Spitzenlast lag bei 38 beziehungsweise 31 Gegnern. Die Auswertung zählt
nur aufeinanderfolgende Positionsupdates mit Bewegung in ähnlicher Richtung.

| Windows-Gast | Updates | Überblendung mindestens 8 ms vor dem nächsten Update beendet | Median zwischen empfangenen Gegnerupdates |
| --- | ---: | ---: | ---: |
| 1.1.1 aus dem unveränderten Paket | 1.961 | 580 (29,58 %) | 61,63 ms |
| Vergleichsbuild mit korrigierter Überblendung | 2.098 | 33 (1,57 %) | 60,97 ms |

Gegner und Spielergeschosse behalten zwischen Positionsupdates einen
Zeitpuffer von einem 60-Hz-Bild. Die Überblendung endet spätestens nach
100 ms an der bestätigten Position. Höhe und Flugneigung der Geschosse
laufen ebenfalls über diesen Zeitraum. Der Regressionstest für beobachtete
WLAN-Abstände schlug vor der Korrektur fehl. Danach bestanden die drei Tests
für Gegnerbewegung, Projektilbewegung und Löschwasser.
[Ausgangsmessung](D:/WS2-Kampf-20261208/WLAN-Gast-1.1.1/pose-holds-before.json) ·
[Vergleichsmessung](D:/WS2-Kampf-20261208/WLAN-Gast-Vergleich/pose-holds-after.json) ·
[Regressionstests](D:/WS2-Kampf-20261208/WLAN-Gast-1.1.1/Regression-nachher/game.log)

## Gemeinsame Testversion 1.1.1

Figuren erhalten ihren eingetragenen Startbonus in Lebenspunkten. Leonidas
beginnt mit 110 LP, Bollwerk mit 125 LP. Der Wasserstrahl bleibt durchgehend
sichtbar, verteilt seine Wirkung aber nur auf die vier vordersten Ziele.
Schaden, Rückstoß und Verlangsamung nehmen hinter dem ersten Treffer ab.
In Welle 1 erhält der Zweier-Koop 80 statt 72 Gegnerauswahlen vor Packmitgliedern.
Der zusätzliche Druck läuft bis Welle 5 aus. Die Vorwarnung für den Einlauf
bleibt bei 0,64 Sekunden.

Windows und Android wurden mit UE 5.9.0 Preview 2 gebaut. Der Paketprüfer
bestätigte 73 identische Spieldateien und die Windows-ZIP-Mitglieder gegen
das Staging-Verzeichnis. Das Poco F7 Pro aktualisierte 1.1.0 auf 1.1.1
(Code 18) mit unveränderter Paket-ID und Erstinstallationszeit. Im dichten
Kurpark-Lasttest hielten der sichtbare Strahl und die Aufprallspritzer bei
bis zu 300 Gegnern zusammen. 47 protokollierte Drucktakte lösten höchstens
vier Treffer pro Takt und null Wasserprojektile aus.
[Windows-ZIP](D:/WS2-1.1.1-Pakete-20261208/WiesbadenSurvivors2-1.1.1-Windows-x64.zip) ·
[Android-APK](D:/WS2-1.1.1-Pakete-20261208/WiesbadenSurvivors2-1.1.1-Android-arm64.apk) ·
[Prüfsummen](D:/WS2-1.1.1-Pakete-20261208/SHA256SUMS.txt) ·
[Poco-Gefecht](D:/WS2-Kampf-20261208/Poco-1.1.1/dichte-welle.png)

Am Warmen Damm erreichte der automatisierte Windows-Bewegungs- und
Ausweichtest ohne Unverwundbarkeit in beiden Versionen Welle 2. In beiden
Läufen erschienen in der ersten Welle alle 67 geplanten Gegner. Bei Ablauf
waren in 1.1.0 noch 18 Gegner aktiv, in 1.1.1 noch 31. Zwei Windows-Prozesse
bestätigten die getrennte Belohnung und persönliche Händlerkasse der 1.1.1.
Sechs gezielte Unreal-Tests bestanden. Die Python-Suite lief mit 148 Tests
und einem Skip durch.
[Unreal-Tests](D:/WS2-Kampf-20261208/Regression-Nachher/results.json) ·
[Windows-Gefecht](D:/WS2-Kampf-20261208/Bewegte-Startwelle-1.1.1/welle1.png) ·
[Koop-Test](D:/WS2-Kampf-20261208/Koop-1.1.1/report.json)

Abnahmegrenzen dieser Fassung sind ein längerer realer Windows–Android-Koop
und der manuelle Eindruck von Kamerabewegung, Stößen und Audio im Kampf.
Die Arbeitskopie bindet ihre erzeugten Verzeichnisse `Intermediate`,
`Saved/StagedBuilds` und `Binaries` über Verknüpfungen nach
`D:/WS2-Unreal-Ausgaben-20261208` ein. Die verschobenen Dateien wurden per
SHA-256 geprüft. Der Projekt-Vorabcheck bestand danach mit 20,8 GiB frei auf C:.

## Gemeinsame Testversion 1.1.0

Unreal Engine **5.9.0 Preview 2**, Changelist 60738873, wurde am 8. Dezember
2026 auf `D:/Epic-Unreal/UE_5.9` eingerichtet. Epic bestätigte die Installation
mit Windows x64 und Android. Der Download von Red Dead Redemption 2 lief
anschließend weiter. Die Vorabchecks für Engine, Android-Toolchain und beide
Spielpakete bestanden. Der Editor-Build bestand nach Korrektur eines
gleichnamigen Parameters. Zehn native Unreal-Tests bestanden,
darunter Wahlchronik, Strahlverlauf und Deckung, Waffenhaltung, LAN-Flugneigung
und gespeicherte bzw. unvollständige Update-Dateien. Android ARM64 wurde mit
ETC2 gebaut. Beide Pakete sind lokal verfügbar. Die Prüfung des korrigierten
Paars bestätigt 73 identische Spieldateien und gleicht jedes Windows-ZIP-Mitglied
mit dem Staging-Verzeichnis ab. Die Python-Suite lief mit 148 Tests und einem
Skip durch. Der korrigierte Stand bestand anschließend erneut alle zehn
gezielten Unreal-Tests.
[Windows-ZIP](D:/WS2-1.1.0-Pakete-Korrigiert-20261208/WiesbadenSurvivors2-1.1.0-Windows-x64.zip) ·
[Android-APK](D:/WS2-1.1.0-Pakete-Korrigiert-20261208/WiesbadenSurvivors2-1.1.0-Android-arm64.apk) ·
[Prüfsummen](D:/WS2-1.1.0-Pakete-Korrigiert-20261208/SHA256SUMS.txt) ·
[Paketprüfung](D:/WS2-1.1.0-Pakete-Korrigiert-20261208/paired-package-verification.json) ·
[Unreal-Testliste](D:/WS2-1.1.0-Pruefung-20261208/Automation-Endstand/results.json)

Die Arbeitskopie `ws2/unified-playtest-20261208` führt Basisspiel und
Brandmauer zusammen. Die Wahlchronik zeigt die beiden Wahlgänge vom
8. Dezember 2026 mit **41** und **44** Stimmen für Ulrich Siegmund.
Im fiktiven Einsatz markieren Auszählung und Lichtbruch die ersten beiden
Wellen. Die vorhandenen Meshy-Kulissen sind eingebunden.

Windows und Android verwenden dieselbe Projektversion. Die signierte APK
aktualisierte das Basisspiel `0.6.0-Beta1` (Versionscode 15) auf dem Poco F7 Pro
per `adb install -r` auf 1.1.0 (Code 17). Paket-ID und Zeitpunkt der
Erstinstallation blieben gleich. Beide APKs verwenden `bUseExternalFilesDir=true`.
Titel, Brandmauer und das Spielmenü im laufenden Einsatz ließen sich per Touch öffnen.
[Android-Hauptmenü](D:/WS2-1.1.0-Pruefung-20261208/Poco-Final/title.png) ·
[Spielmenü im Koop](D:/WS2-1.1.0-Pruefung-20261208/WLAN-Windows-Poco/poco-spielmenue.png) ·
[Wahlchronik auf Windows](D:/WS2-1.1.0-Pruefung-20261208/Wahlchronik-Final/wahlchronik.jpg)

Der Update-Dienst sucht ein vollständiges Paketpaar und prüft das heruntergeladene
Plattformpaket mit dem GitHub-SHA-256. Eine Windows-Entwicklungsinstanz mit
simulierter Installationsversion 0.5.4 lud das echte Windows-ZIP 0.5.5 mit
387.802.105 Bytes automatisch von GitHub und bestätigte die Prüfsumme.
[Download-Testbericht](D:/WS2-1.1.0-Pruefung-20261208/Update-Download-GitHub/bericht.json) ·
[Mod-Beschreibung](Mods/Brandmauer/README.md)

Über WLAN fand Windows das Poco als Gastgeber. Beide warteten in der Lobby,
spielten Brandmauer bis Welle 2 und wählten jeweils fünf eigene Belohnungen.
Windows erwarb einen Schraubenschlüssel für 10 Material, das Poco eine
Kettensäge für 14. Beide Käufe wurden dem jeweiligen Spieler berechnet.
Nach der Rückkehr des Poco ins Titelmenü setzte Windows die Runde solo in Welle 3 fort.
[WLAN-Testbericht](D:/WS2-1.1.0-Pruefung-20261208/WLAN-Windows-Poco/bericht.json) ·
[Windows-Loopback](D:/WS2-1.1.0-Pruefung-20261208/Windows-LAN-Final/report.json)

In der Gegenrichtung fand das Poco die Windows-Runde über die LAN-Suche.
Die Windows-Firewall blockierte den Beitritt beim neuen EXE-Pfad im als
öffentlich eingestuften WLAN. Der paketierte Assistent `LAN_Setup.ps1`
unterstützt eine einmalige Freigabe am festen Installationspfad mit
Subnetz- und Portbegrenzung. Für die Abnahme fehlen der Gegenlauf nach dieser
Einrichtung und der APK-Download aus 1.1.0 mit einem veröffentlichten Nachfolgepaket.

Der GitHub-Windows-Lauf der vorherigen Version wartet auf einen
Self-hosted Runner. Bei der Abfrage am 8. Dezember war für das Repository
kein Runner registriert. Der Release-Workflow fordert weiter `unreal-5.8`.
Der vorhandene Preview-Workflow benötigt `windows`, `x64`, `unreal-5.9`,
`gpu` und die Repositoryvariable `UE59_ROOT`. Ein gemeinsamer automatisierter
Paketlauf braucht zusätzlich die Android-Toolchain und die Release-Signatur
auf dem Runner.
[GitHub Actions](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47988624703)

### Run-and-Gun im Entwicklungsstand

Leonidas' reguläre Schlauchwaffe hält einen sichtbaren Wasserstrahl an der
gerenderten Düse. Der Host berechnet die Treffertakte, bremst getroffene Gegner
und schneidet Wasser an der ersten Deckung ab. Der LAN-Gast bekommt die
anhaltende Strahlgeometrie und übernimmt die Neigung ballistischer Geschosse
aus denselben Flugzuständen wie der Host. Die Wasserprobe prüft auch
Aufprall-Spritzer und zusammenhängende Darstellung zwischen den Treffertakten.
Im Kurpark mit bis zu 300 Gegnern lief der Strahl zwischen den Treffertakten
auf Windows und dem Poco weiter. Windows zeichnete 67 Drucktakte und 818
Trefferereignisse auf, das Poco 62 Drucktakte und 794 Trefferereignisse im
aufgezeichneten Abschnitt. Beide Läufe hatten null Wasserprojektile. In beiden
Aufnahmen sind Abschussmarkierungen und der Strahl sichtbar. Die Mixer-Traces
bestätigen Wasser-, Aufprall- und Abschussklang. Am Poco bestätigte der
Koop-Mitschnitt auch die Kettensäge bei aktivem Audiogerät. Die subjektive
Hörabnahme im Gefecht steht aus.
[Windows-Kampfaufnahme](D:/WS2-1.1.0-Pruefung-20261208/Wasser-Windows-Final/kampf.png) ·
[Poco-Kampfaufnahme](D:/WS2-1.1.0-Pruefung-20261208/Poco-Final/dichte-welle-b.png) ·
[Windows-Testbericht](D:/WS2-1.1.0-Pruefung-20261208/Wasser-Windows-Final/results.json) ·
[Poco-Testbericht](D:/WS2-1.1.0-Pruefung-20261208/Poco-Final/dichte-welle.json)

Stand 8. Dezember 2026. **Das Basisspiel 0.6.0-Beta1 ist seit dem 7. Dezember um 15:04 Uhr MEZ als GitHub-Vorabversion für Windows x64 und Android ARM64 veröffentlicht.** Beide Dateien in `Dist` stimmen mit den veröffentlichten SHA-256-Prüfsummen überein. Testanleitung, Änderungen und Einschränkungen stehen in den [Release-Notizen](Docs/Release-0.6.0-Beta1.md). [GitHub-Release 0.6.0-Beta1](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.6.0-Beta1)

**Abgleich mit Freebuff `hggtgzu` am 8. Dezember.** Der Chat „Potato-Spielstil beobachten und kopieren“ dokumentiert die Paketierung der eigenständigen Mod-Ausgabe, standardmäßig sichtbare Maschinen-Skins und die Reparatur von drei fehlenden Materialreferenzen. Die beiden Quelldateien im Freebuff-Projektordner stammen noch aus dem frühen Abstimmungsprototyp. Der Hauptcheckout, `origin/master` und der Release-Tag `v1.0.0-Brandmauer` zeigen nach dem abgeschlossenen Upload auf denselben aktuellen Release-Commit; die Prüfung erfolgte am 8. Dezember mit `git rev-parse HEAD` und `git ls-remote`. Dort startet die aktuelle Konfiguration direkt in `1.0.0-Brandmauer` mit Maschinen-Skins.

**Mod-Pakete.** Die korrigierten Dateien liegen lokal als Windows-ZIP `-r2` und Android-APK `-r4`. Beide lokalen SHA-256-Werte stimmen mit dem dokumentierten Kandidaten überein. Der GitHub-Release wurde am 8. Dezember nach dem Upload geprüft: Er listet genau die korrigierte `-r2`, die `r4`-APK und die neue `SHA256SUMS.txt`; die alte APK und die alte Summendatei sind entfernt. Beide Pakete wurden heruntergeladen und mit `sha256sum -c SHA256SUMS.txt` als `OK` bestätigt. Die `-r3`-Zwischenfassung ist überholt. Die Abnahme des Mods auf einem physischen Android-Gerät und im LAN ist offen. [Paketstatus und Prüfsummen](Mods/Brandmauer/Release/status.md) · [GitHub-Release 1.0.0-Brandmauer](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.0.0-Brandmauer)

Die Geburtstagsedition 0.5.2 erschien am 5. Dezember 2026 um 14:33 Uhr MEZ für Windows x64 und Android ARM64. Der Git-Tag verweist auf den getesteten Commit 92a21d024c5238d40508e5b67d3e512c1c44816d. Die Android-Paket-ID lautet de.wiesbadensurvivors.ws2 und der Versionscode ist 10. Das Release verwendet Unreal Engine 5.8.3. [Deutsche Release-Notizen und Screenshots](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.2) · [Windows-ZIP](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Windows-x64.zip) · [Android-APK](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/WiesbadenSurvivors2-0.5.2-Android-arm64.apk)

## Testversion 0.6.0-Beta1 (Windows x64 und Android ARM64)

Der Build entstand mit **Unreal Engine 5.9.0** aus `F:\Epic-Unreal\UE_5.9`; die Projektzuordnung in `WiesbadenSurvivors2.uproject` steht deshalb auf `5.9`. Der vorherige Versuch mit der vollständigen 5.8.3-Installation konnte 214 mit 5.9 gespeicherte Assets nicht laden (`Package is unloadable`, u. a. alle 44 Händlerbilder, Marleen und elf Starter-Waffen) und hätte nur ein unvollständiges Paket ergeben.

- **Build.** `python Tools/release_build.py --version 0.6.0-Beta1 --ue-root F:/Epic-Unreal/UE_5.9 --zen-cache-dir C:/Users/HP/.config/freebuff-desktop/local-projects/8bca0768-4b09-46b6-a759-12c2f59f0cf8/Build/ue-cache/zen --dist C:/Users/HP/.config/freebuff-desktop/local-projects/8bca0768-4b09-46b6-a759-12c2f59f0cf8/Dist` meldet `RELEASE_BUILD_OK`. Shipping, Editor und BuildCookRun bestanden; der Cook endet mit `Success - 0 error(s), 0 warning(s)`, ohne `Unable to find package for cooking` und ohne `Package is unloadable`. Der Windows-Testbuild vom 7. Dezember 2026 entstand aus dem aktuellen Arbeitsstand unter derselben Version; der Cook meldet 1260 Pakete (1253 gekocht, 7 plattformbedingt übersprungen), das Archiv liegt in `Dist/Release-0.6.0-Beta1`. Der erste volle Lauf brach beim Archivieren ab, weil `--dist Dist` relativ war und UAT ihn gegen das Engine-Verzeichnis auflöste; `--step buildcookrun` mit absolutem Ziel wiederholte den Lauf, und `archive_dir_for` löst relative Pfade inzwischen selbst auf.
- **Inhalt.** Der `.pak` listet 2012 Einträge; der `.utoc` enthält 44 Händlertexturen `T_WS2Shop_*` und 18 Starter-Waffen-Meshes `SM_WS2Starter_*`.
- **Pakete.** `Dist/WiesbadenSurvivors2-0.6.0-Beta1.zip` (321.644.842 Bytes), `-debug-symbols.zip` (73.645.974), `-engine-extras.zip` (21.828.451) und `.sha256` (334); die aktuellen SHA-256-Werte stehen in [Docs/Release-0.6.0-Beta1.md](Docs/Release-0.6.0-Beta1.md). `--verify`, `--check-reproducible` und `--check-docs` bestehen.
- **Laufzeit.** Aus dem neu gepackten ZIP gestartet (`-ws2auto=1 -ws2arena=rheinufer -ws2quit=70 -ws2trace=Build/beta_060_rebuild_trace.log`): `RUN START players=1 full=0 arena=rheinufer hero=Leonidas`, Wellenuhr 20 s in Welle 1 und 25 s in Welle 2, drei Händlerangebote (67 → 54 Material), keine Fatal-/Assert-Zeilen, Exit 0. Titelmenü und Figurenauswahl wurden in diesem Lauf nicht angeklickt (Belege der vorherigen Paketierung siehe Release-Notizen).
- **Tests.** Der native Test `WS2.Combat.WaveEntry.RimBeats` meldet `Result={Success}` unter 5.9 (`Build/beta_060_native_test.log`).
- **Bilder.** `Docs/Release/Beta-0.6.0-Titelmenu.png` (Titelmenü, `Version 0.6.0-Beta1` unten links, Marleens Kiste) und `Docs/Release/Beta-0.6.0-Welle1.png` (Kurpark, Welle 1, HUD mit Leonidas, 15 s Restzeit, 606 FPS) stammen aus dem entpackten ZIP.
- **Doku-Gate.** `python Tools/package_windows_release.py --check-docs` meldet `DOC_ARTIFACTS_OK` für README, AGENTS, Runbook **und** die Release-Notizen. Die Version wird ohne `--version` aus dem neuesten vollständigen Paket in `Dist` abgeleitet; zuvor prüfte `Tools/check_release_workflow.py` unbemerkt die alten 0.2.0-Dateien. `RELEASE_WORKFLOW_PREFLIGHT_OK`, 43 Release-Flow-Tests OK.
- **Verworfen.** Der 5.8.3-Versuch (214 nicht ladbare 5.9-Assets, per `-IgnoreCookErrors` gestagt) liegt umbenannt als `F:\WS2-Beta-0.6.0\VERWORFEN-5.8-COOK-FEHLER-Release-0.6.0-Beta1` und ist nicht zum Testen gedacht.
- **Figurenauswahl und Händler belegt.** Die Figurenauswahl wurde im laufenden Paket mit echten Mausklicks durchblättert (ZURÜCK rückwärts: Leonidas → Marleen → Kobra; WEITER vorwärts: Leonidas → Sylvia), Belege in `Docs/Release/Beta-0.6.0-Figurenauswahl-*.png`. Alle 44 Händlergegenstände sind in Händleraufnahmen aus sieben Arenen mit sichtbarem Artwork belegt; Deckungstabelle und vier Katalogblätter stehen in den Release-Notizen.
- **Offen.** Koop-Abnahme auf zwei Geräten; die Release-Notizen und die Bilder sind noch nicht committet.

## Testversion 0.6.0-Beta1 (Android ARM64)

Die APK entstand aus demselben Quellstand wie das Windows-Paket, mit Unreal Engine 5.9.0, `arm64`, Shipping und ETC2. Der Cook meldet 1260 Pakete (1229 gekocht, 31 plattformbedingt übersprungen) und `Success - 0 error(s), 0 warning(s)`. Der anschließende `BuildCookRun` lief mit Stage, Gradle-Paketierung, AFS-Teil-APK und Archivierung auf Exit 0 (`BUILD SUCCESSFUL`, 151 s). Der volle Aufruf für einen frischen Bau war:

`python Tools/package_android.py --out Dist/Android-0.6.0-Beta1 --ue-root F:/Epic-Unreal/UE_5.9 --architecture arm64 --configuration Shipping --texture-format ETC2 --zen-cache Build/ue-cache/zen-android-060`

Für einen Wiederholungslauf nach bestandenem Build und Cook, der `Binaries/Android` und `Saved/Cooked/Android_ETC2` weiterverwendet, kommen `--skip-build --skip-cook` hinzu. Die Flags prüfen, dass die vorhandenen Binärdateien und der Cook zum gewählten Ziel passen; der Fingerprint lehnt einen Stand ab, dessen Quell-, Content- oder Binärdateien sich seither geändert haben.

- **Paket.** `Dist/Android-0.6.0-Beta1/WiesbadenSurvivors2-Android-arm64.apk` (240.951.077 Bytes, SHA-256 `2A8E57A4E4BD1009A4857E6364523AD04C49A4E640A68D56B1BA6E0EB412D88E`), zusätzlich versioniert als `Dist/WiesbadenSurvivors2-0.6.0-Beta1-Android-arm64.apk` mit `.sha256`. `android-package.json` hält Engine, SDK/NDK/JDK, Prüfsumme und APK-Metadaten fest; `android-build-fingerprint.json` hält Quell-, Content- und Binärstand für Retry-Läufe fest.
- **Identität.** `de.wiesbadensurvivors.ws2`, VersionCode 15, VersionName `0.6.0-Beta1`, arm64-v8a, minSdk 26, targetSdk 36; Gradle-Debug-APK (`android:debuggable=true`) mit Shipping-Nativcode; `lib/arm64-v8a/libUnreal.so` und eingebettete Cook-Daten; v2-signiert mit dem Testzertifikat; INTERNET und CHANGE_WIFI_MULTICAST_STATE vorhanden.
- **Inhalt.** `.pak`, `.ucas` und `.utoc` in `assets/main.obb.png` sind bytegleich mit `Saved/StagedBuilds/Android_ETC2`. Der Android-Cook ersetzt den alten 5.8-Cook; der neue Zen-Store liegt in `Build/ue-cache/zen-android-060`.
- **Gerätetest.** POCO F7 Pro (24117RK2CG), Android 16, arm64: `adb install -r` erfolgreich; Titelmenü zeigt `Version 0.6.0-Beta1`; Partie-Einrichten und Solo-Start im Kurpark, Welle 1 mit HUD und Gegnern; keine Fatal Exception. Belege: `Build/android_060_device_title2.png`, `Build/android_060_device_select2.png`, `Build/android_060_device_game.png`.
- **Werkzeug.** `Tools/package_android.py` legt ein vorhandenes `--out` an, statt zu scheitern, kennt `--skip-build`/`--skip-cook`, entfernt für UAT das Windows-Flag `NoDefaultCurrentDirectoryInExePath` (sonst findet die AFS-Gradle-Aufgabe `gradlew.bat` nicht) und ersetzt eine vorhandene Ziel-APK. `verify_apk` prüft zusätzlich Version und VersionCode aus der Projektkonfiguration, die v2-Signatur und alle drei eingebetteten Container gegen den Staging-Cook.
- **Android-Gate.** `python Tools/check_android_release.py` meldet `ANDROID_ARTIFACT_OK` und gleicht APK, Sidecar, `android-package.json`, den Build-Fingerprint und die Android-Tabelle mit README, HANDOFF und Release-Notizen ab.
- **Offen.** Kompletter Wellenlauf, LAN-Koop und weitere Android-Geräte; die APK ist test-signiert und debuggable.

## Koop-Boss-Schaden (7. Dezember 2026)

Boss-Schaden im Koop nutzt jetzt dieselbe Party-Rampe wie die Boss-LP. Der gemeinsame Owner ist `WS2::WaveCadence::BossDamageScale`: 1 Spieler 1,00, 2 Spieler 1,09, 4 Spieler 1,27. `PartyHealthScale` und `BossHealthScale` liefern dieselben Werte. Der Director übergibt die Rampe an `SpawnBoss`; Boss-Phasengeschosse lesen `FEnemy::DamageScale`; die Ladung nutzt den bereits mit derselben Rampe skalierten `Enemy.Damage`, und ihr Mindestwert skaliert mit. `SummonForBoss` bekommt die Rampe aus dem Boss-Request, damit Beschwörungen auch nach einem Spielerwechsel nicht auf Solo-Schaden zurückfallen. Reguläre Gegner behalten ihre separate Damage-Rampe (1,06 pro zusätzlichem Spieler).

Geprüft:
- Native `WS2.Combat.Boss.PartyDamage`: Kurhaus 1/2/4, Boss-Basisschaden (`Enemy.Damage`, Grundlage für die Ladung) 22,00/23,98/27,94; Phase-1-Geschoss 11,00/11,99/13,97; Ladung 22,00/23,98/27,94; Beschwörung 6,00/6,54/7,62 (Runner). `WS2.Combat.WaveEntry.RimBeats` bleibt grün. Der Beschwörungsteil läuft über `BeginBossWarning` → `ResolveBossWarning` → `BossSummons` → `Tick` und damit über den Produktionspfad; ein Wechsel von vier auf einen Spieler nach dem Boss-Spawn lässt die gespeicherte 1,27-Rampe unverändert.
- Echter Innenstadt-Bosslauf, Solo, Welle 20: Marktturm mit 27.000 LP, Phase 1 mit 18,00 Schaden und `shielded`-Beschwörung; 90 s, keine Fatal-/Assert-Meldung. Beleg: `Build/boss_real_audit_final.log`, `.trace`.
- Echter beschleunigter Bosslauf mit 600 Prüf-LP: Kurhaus alle drei Phasen (11, 22, 18 Schaden, Runner-Beschwörung) und Marktturm alle drei Phasen (18, 25,20, 24 Schaden; `shielded`-, `sentinel`- und `juggernaut`-Beschwörungen), danach Exit 0. Beleg: `Build/boss_real_phases_audit_final2.log`, `.trace`.
- Echte Zwei- und Vier-Prozess-Läufe über Loopback mit je 600 Prüf-LP: Kurhaus in Welle 5. 2P meldet `players=2 damageScale=1.090` mit 11,99/23,98/19,62 Schaden und Runner-Beschwörung 1,090; 4P meldet `players=4 damageScale=1.270` mit 13,97/27,94/22,86 Schaden und Runner- sowie Marktturm-Beschwörungen 1,270. Alle beteiligten Prozesse endeten mit Exit 0. Belege: `Build/boss_coop2c_host.log`, `Build/boss_coop2c_client.log`, `Build/boss_coop4_host.log`, `Build/boss_coop4_client1.log` bis `client3.log`.
- Nicht abgedeckt: zwei getrennte physische Rechner bzw. ein echtes LAN; die Mehrspieler-Abnahme lief als Loopback mit einem Host- und drei Client-Editorprozessen auf diesem Rechner.

## Update-Hinweis im Titelmenü

Der Entwicklungsstand meldet im Titelmenü, sobald auf GitHub eine Fassung neuer als das laufende Paket veröffentlicht ist. **Im neu gebauten Windows-Testpaket vom 7. Dezember 2026 enthalten; das ursprüngliche Beta1-Paket vom 6. Dezember enthielt ihn noch nicht.**

- **Quelle und Takt.** Beim Start der Sitzung fragt `UWS2UpdateService` einmal pro Sitzung die öffentliche Release-Liste `https://api.github.com/repos/chaotiKKK/Wiesbaden-Survivors-2/releases?per_page=20` ab: ein Versuch, 10 s Zeitlimit, höchstens 2 Mio. Bytes Antwort. Entwürfe bleiben außen vor, Vorabfassungen zählen mit. Fehler (offline, HTTP-Fehler, unbrauchbares JSON) landen nur im Log; das Spiel bleibt unverändert spielbar.
- **Vergleich.** `WS2Update` (WS2Core) liest die lokale Fassung aus `ProjectVersion` (`0.6.0-Beta1`) und vergleicht numerisch, danach die Vorabkennung: `0.6.0-Beta1 < 0.6.0-Beta2 < 0.6.0 < 0.6.1 < 0.6.10`. Nur Seiten unter `https://github.com/…` werden angenommen.
- **Produktlinie.** Basis- und Brandmauer-Releases liegen im selben GitHub-Feed. `SelectNewest` nimmt nur Tags derselben Linie: Der Mod-Titel (`1.0.0-Brandmauer`) sieht keine Basis-Releases, der Basistitel keine Brandmauer-Releases. Der gemischte Feed-Test ist am 8. Dezember ergänzt worden; ohne UE 5.9 konnte er noch nicht ausgeführt werden.
- **Anzeige.** Ein Banner sitzt zwischen Menü und Versions-/Tickerleiste: `UPDATE  Version 0.6.1 ist verfügbar`, dazu **RELEASE ÖFFNEN** (Browser) und **AUSBLENDEN**. AUSBLENDEN merkt den Tag dauerhaft in `[WS2.Update] DismissedTag` in `GameUserSettings.ini`, damit dieselbe Fassung nicht wiederholt stört; die nächste Fassung erscheint wieder. Der Startknopf behält den Fokus, ohne Treffer klappt das Banner vollständig ein. Der Hinweis sitzt im Titelmenü: Wer direkt einen Spielstand lädt, sieht ihn beim nächsten Titelbesuch.
- **Schalter.** `-ws2noupdate` schaltet die Prüfung ab; `-ws2updateapi=<url>` ersetzt die Quelle für Tests (HTTPS oder lokales HTTP). `WS2CheckForUpdates` prüft erneut, `WS2OpenUpdatePage` öffnet die Release-Seite. Für Abnahmeläufe rufen `-ws2dismissat=<s>`, `-ws2openat=<s>` und `-ws2recheckat=<s>` (nur Nicht-Shipping) zeitgesteuert exakt `DismissUpdate`, `OpenUpdateRelease` bzw. eine erneute Prüfung auf; ohne diese Schalter ändert sich nichts.
- **Geprüft (Stand vor dem 8. Dezember).** Editor-Build unter Unreal 5.9; die Automation-Tests `WS2.Update.VersionComparison`, `WS2.Update.ReleaseSelection`, `WS2.Update.NoticeState` und `WS2.Update.EndpointPolicy` bestehen (Versionsordnung inklusive `Beta2 < Beta10`, Entwürfe, fehlende Release-Seiten, mehrere neuere Releases, kaputtes und Nicht-Array-JSON, leere lokale Fassung, Hinweisregel mit gemerktem Tag). Der am 8. Dezember ergänzte Produktlinien-Test war in diesem Lauf noch nicht enthalten. Laufzeitproben im Spiel (960×540, Ersatz-Feed):
  - **AUSBLENDEN**, über den dev-Schalter ausgelöst: Log `WS2 UPDATE dismiss tag=0.7.0-Beta1`; danach steht `[WS2.Update] DismissedTag=0.7.0-Beta1` in `GameUserSettings.ini`, und das Banner ist im laufenden Menü eingeklappt (`SeamDismissed.png`). Ein Neustart mit demselben Feed zeigt trotz `status=update` kein Banner (`SeamRestartHidden2.png`); ein Feed mit `v0.7.1-Beta1` bringt es zurück (`SeamNewerTag.png`). Die Einstellungsdatei wurde am Ende auf den Ausgangsstand zurückgesetzt. Logzeilen und der beobachtete INI-Stand liegen neben den Screenshots in `Saved/Screenshots/WindowsEditor/UpdateSeamProof.txt`.
  - **Erneute Prüfung.** Ein gültiger Feed ohne neueren Stand – auch ein leerer oder nur gefilterter Feed – entfernt den Hinweis jetzt sofort. Lauf mit `-ws2recheckat=8`: erster Abruf `status=update tag=v0.7.0-Beta1` (Banner in `StaleBefore.png` bei 8 s), zweiter Abruf `status=current` (kein Banner in `StaleReset.png` bei 14 s). Der neue Lauf belegt das Entfernen; ein Lauf mit dem alten Code wurde nicht wiederholt. Ein weiterer Lauf gegen den finalen Build lieferte beim zweiten Abruf `[]`; Log `status=current` und `EmptyReset.png` ohne Banner belegen auch den leeren Feed end-to-end. Die Zustandsregel liegt als reine Funktion `WS2Update::ApplyCheckResult` vor und ist mit `WS2.Update.NoticeState` (neuer Tag, älterer Tag, leerer Feed, erneuter neuer Tag) gepinnt.
  - **URL-Policy.** `WS2Update::IsAllowedEndpoint` lässt HTTPS überall und HTTP nur für `127.0.0.1`, `localhost` oder `[::1]` zu; Userinfo, Lookalike-Hosts, leere oder ungültige Bracket-Hosts, fehlende Hosts und andere Schemata werden abgewiesen. Der Test `WS2.Update.EndpointPolicy` deckt unter anderem `http://192.168.1.10`, `http://127.0.0.1.example`, `http://[::1]example.com`, `https://[]`, `https://[x]`, `https://[:::]`, `https://[1::2::3]` sowie Ports außerhalb 1–65535 ab.
  - **RELEASE ÖFFNEN**, über den dev-Schalter ausgelöst: Log `WS2 UPDATE open tag=v0.7.0-Beta1 url=https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases` gefolgt von `open handed off url=…` ohne Fehler, also die `html_url` des angezeigten Releases. Der Browserinhalt wurde nicht visuell kontrolliert; belegt ist die fehlerfreie Übergabe an den Plattform-Start.
  - Der echte GitHub-Abruf meldet `status=current`; das Titelmenü bleibt dabei ohne Banner (`UpdateCurrent.png`).
  - Weitere Belege im selben Ordner: `UpdateLateFeed.png`, `UpdateAfterRefactor.png` und `UpdateCacheCheck.png` (Banner bei sofortiger und bei 8 s verzögerter Antwort), `UpdateDismissed2.png` (vorab gesetzter Tag hält das Banner aus).
  - Zwei Laufzeitfehler fielen dabei auf und sind behoben: `DisplayVersion` wird nun auch auf den gemerkten Tag angewendet (ein `v`-Präfix verhinderte das Ausblenden), und `CheckNow` respektiert `-ws2noupdate`.
  - **Brandmauer-Mod-Titel (Quellstand).** Er bindet denselben Dienst seit dem 8. Dezember an; die Produktlinienfilterung verhindert, dass Basis- und Mod-Releases sich gegenseitig angeboten werden. Ein Paket-/Laufzeitnachweis dafür fehlt ohne UE 5.9.

## 3fach AAA: Treffergewicht, Spieler-Treffer und Bildschirm-Feedback

Drei Game-Feel-Pässe im Entwicklungsstand, alle über gemeinsam genutzte, testbare Kurven in `WS2CombatFeel` (WS2Core):

- **Treffergewicht.** Gewöhnliche Kontakte stoppen die Zeit nicht mehr; Krits (0,035 s), Kills (0,045 s), Elite-Kills (0,12 s) und Bosse (0,22 s) tragen das Gewicht. Ein Budget in `WS2CombatFeel::AcceptHitStop` lässt immer nur einen Stop zu, danach folgt eine Abklingzeit von mindestens 0,16 s – ohne das hätte ein Kill pro Frame die Welt dauerhaft auf 15 % Tempo gehalten, und mit zu kurzem Takt wäre selbst die Kill-Serie zäh. Ein schwererer Treffer (Kill, Elite, Boss) löst einen laufenden leichteren Stop vorzeitig ab, damit ein Crit das Kill-Gewicht nicht frisst.
- **Kamera.** Jeder lokale Treffer am Spieler stößt die Kamera kurz seitlich an; die Kurve (`WS2CombatFeel::HurtShakeStrength`, 0,34 s) ist dieselbe, die HUD und Test prüfen, und folgt dem Impact-Motion-Regler. Gift rüttelt nicht, Kontakt nur gedämpft – sonst wackelt das Bild während einer Vergiftung durchgehend.
- **HUD.** Eingehender Schaden legt einen Wash in der Farbe der Schadensquelle über das Bild (Gift grün, Geschoss bernstein, Bossladung magentarot) und lässt unter 32 % LP einen fest dunkelroten Herzschlag-Rahmen pulsieren, damit Gefahr nicht die Farbe des letzten Treffers erbt. Die K.O.-Anzeige bleibt allein beim Revive-Panel, statt von einer zweiten dunklen Ebene überdeckt zu werden. Die Trefferrichtung bleibt beim vorhandenen projizierten Trefferbogen – der Wash fügt Gewicht hinzu, statt die Anzeige zu verdoppeln.

Geprüft: Editor-Build unter Unreal 5.8 bestand; `WS2.Combat.Feel.HurtAndImpact` (Success, inklusive Simulation von 120 Frames mit je einem Kill: die Einfrierzeit bleibt unter 30 % der Wandzeit, der nächste Treffer wird danach wieder angenommen, und ein Kill löst einen laufenden Crit-Stop ab) und `WS2.Combat.WaveEntry.RimBeats` (Success) bestanden. Offen: Sichtprüfung im laufenden Spiel, Koop-Abnahme (nur der lokale Treffer darf blitzen) und ein Spieltest über mehrere Wellen.

## Brotato-Wellenrhythmus im Entwicklungsstand

Der Entwicklungsstand übernimmt den Wellenrhythmus und die Zähigkeit von Brotato. Der Takt kommt aus `WS2::WaveCadence::WaveDurationSeconds`: 20 Sekunden in Welle 1, je 5 Sekunden mehr pro Welle, ab Welle 9 ein Deckel von 60 Sekunden und 90 Sekunden in der letzten Welle. Fünf-Wellen-Prüfläufe behalten ihren kürzeren Takt, damit die Beobachtungsfenster unverändert passen; `-ws2fast` skaliert weiterhin.

Gegner halten länger: Vor dem Balance-Pass wuchsen die Lebenspunkte linear mit der Welle (Welle 20 rund das 10,5-Fache der Basis statt des bisherigen 1,39-Fachen); seit dem gemessenen Pass sind es 4,64-mal. Der eingehende Schaden steigt weiterhin langsamer auf rund das 1,75-Fache. Die Tuning-Werte liegen gesammelt im anonymen Namensraum von `WS2WaveCadence.cpp`.

**Gegnerdichte folgt der Uhr.** `StandardRosterPicks(Wave, DurationSeconds, PlayerCount)` bezieht die Picks (Packs legen je einen Gegner drauf) auf die tatsächliche Wellenlänge und das 40-Sekunden-Fenster, für das die Formel getunt war: 60-Sekunden-Wellen führen solo 159 statt 106 Picks, die 90-Sekunden-Schlusswelle 412 statt 183; im Koop sind es 593 bei 2, 774 bei 3 und 955 bei 4 Spielern. Ein willkürlicher Deckel existiert nicht mehr, weil die auf die Schlusswelle geklemmte Dauer die Formel selbst begrenzt – ein Deckel hätte die Koop-Dichte in der Schlusswelle um 16–33 % gesenkt. Eröffnungswellen und Fünf-Wellen-Prüfläufe bleiben unverändert. Die 90-Sekunden-Uhr der Schlusswelle ist nur nominell: Eine Boss-Endwelle endet mit dem Boss-Tod (`WS2::WaveCadence::IsTimedWave(bBossWave, bBossSpawned)` besitzt die Bedingung und ist im Wave-Test mit allen vier Fällen gepinnt), und als Uhr gilt sie nur bosslos (keine Bosse, `-ws2noboss=1`, oder wenn der Boss nicht erscheint) bzw. im bosslosen Run-Outcome-Proof als echtes Fenster. Das HUD zeigt Restsekunden der laufenden Welle nur, solange `FWS2WaveClock::bTimedWave` gilt (der Vorwellen-Countdown ist ein eigener Modus): Der Direktor liefert die Antwort über `IsTimedWave()`, ein lebender Boss setzt sie im aufgelösten Uhr-Zustand auf false, und der Boss-Modus nullt die Sekunden, statt einen 90-s-Countdown auf 0 s auslaufen zu lassen. Die exakte Formatierung ist im Automation-Test `WS2.HUD.WaveClock.Modes` gepinnt (`BOSSKAMPF · PHASE n`, Countdown, Timed, Händler, Mobil, Hidden, keine Sekunden im Boss-Modus); die gerenderte Anzeige wurde nicht visuell geprüft. Weil die Beat-Zeiten weiterhin aus Queue-Position und Dauer kommen, bleibt der durchschnittliche Abstand zwischen zwei Beats trotz längerer Welle gleich – die zusätzlichen Gegner erscheinen als zusätzliche Beats, nicht als dichtere Bursts. Die ersten fünf Wellen behalten den gewollten Eröffnungs-Dip (2,5 → 1,95 Gegner/s): der ist älter als die Uhr-Umstellung, und die Rampe ab Welle 5 sinkt nie unter die alte Dichte. Der einzige Takt zwischen zwei Beats liegt bei 80 ms, deshalb erreichen auch die 10,2–10,6 Picks/s einer 4-Spieler-Schlusswelle die Arena. 320 gleichzeitig lebende Gegner (`MaxAliveEnemies`) bleiben der reale Engpass, und Boss-Wellen bauen keine Queue mehr auf, weil sie sie nie lesen.

Geprüft: Der Editor-Build unter Unreal 5.8 bestand, `git diff --check` ist sauber, und der native Test `WS2.Combat.WaveEntry.RimBeats` bestand mit den neuen Takt-, Dichte- und Zähigkeitsprüfungen (u. a. 159 Picks in der 60-s-Welle, 412 in der 90-s-Welle, monotone Dichte ab Welle 5 für 1–4 Spieler, gleicher Beat-Abstand und zusätzlich gleicher Beat-Takt im 40-s-Referenzfenster: 37 statt 25 Beats über 60 statt 40 s, also ±10 %); Standard/Legacy/Boss kommen jetzt aus einer testbaren `QueuePicks` (159/73/0); `IsTimedWave` ist mit allen vier Flag-Kombinationen gepinnt. Die 40-s-Referenz ist die vor der Uhr-Umstellung ausgelieferte Kappe (aus dem gemeldeten 183-vs-60/40-Fall), im Repo liegt kein älterer committeter Stand. Ein Headless-Playtest über alle 20 Wellen und die HealthPerWave/DamagePerWave-Marker stehen in `Docs/Playtest-Wellen-1-20.md` (Standard-Cadence Welle 1–17 komplett, Welle 19/20 über das Fixture, Welle 20 373/437; TTK/Schaden aus dem echten Code, Lauf D ist Build 0.2.0 und nur eine Größenordnung). `Tools/playtest_waves.py` liest Traces, CSV und `WS2WaveCadence.cpp` und gibt dieselben Tabellen/Marker aus, damit die Doku nicht driftet. Offen: menschlicher Spieltest (Sicht/Gefühl) und die Paket-/LAN-Abnahme; der Waffenbalance-Punkt ist im gemessenen Pass unten adressiert.

## Waffenbalance-Pass (gemessen, 6. Dezember 2026)

Ausgangsmessung und Nachher-Messung liefen mit demselben Fixture
(`python Tools/playtest_waves.py`, Default-Trace, Default-Damage-Trace,
Startwaffe `loeschwasser`). Die vollständige Vorher-/Nachher-Tabelle pro Welle
steht in `Docs/Playtest-Wellen-1-20.md`; die Rohläufe liegen in
`Build/balance_before.txt` und `Build/balance_after.txt`.

**Zwei gemessene Ursachen.** `HealthPerWave = 0,49` trieb die HP-Kurve in
Welle 20 auf das 10,53-Fache und Elite T3 auf 11,2 s (T2 22,6 s), Panzer T3
auf 6,5 s und Koloss T3 auf 7,1 s. Unabhängig davon machte
`0,5 · Rüstung` die Startwaffe (6 Schaden) gegen die 12 Rüstung des Koloss
exakt wirkungslos: 0 Schaden pro Treffer, nie killbar. Die HP-Kurve ist die
primäre Balance-Ursache; die Rüstung ist die separate, ebenso gemessene Ursache
des ausdrücklich genannten 0-Schaden-Symptoms und keine zusätzliche
Experimentieroption.

**Änderung und Begründung.** In `Source/WS2Gameplay/Private/WS2WaveCadence.cpp`
steht `HealthPerWave` jetzt auf **0,18** (Welle 20: 4,64-mal). Das ist die
dokumentierte Zielmarke für Elite T3 ≤5 s; die Alternativen 0,22–0,26 und ein
Cap wurden verworfen, weil sie nach derselben Rechnung die 5-s-Marke nicht
erreichen (0,22 ergäbe 5,3 s, ein Cap bei 5,6× etwa 6,0 s).
In `Source/WS2Gameplay/Private/WS2Crowd.cpp` steht die benannte Konstante
`ArmorMitigationPerPoint` jetzt auf **0,30** statt 0,5; damit macht die
Startwaffe am Koloss 2,4 statt 0 Schaden pro Treffer. Waffenwerte,
`DamagePerWave` und eingehende Gegner-Schäden blieben unverändert.

| Metrik | vorher | nachher |
|---|---|---|
| Elite T3, Welle 20 | 11,2 s | **4,5 s** |
| Elite T2, Welle 20 | 22,6 s | 8,6 s |
| Panzer T3, Welle 20 | 6,5 s | **2,7 s** |
| Koloss T3, Welle 20 | 7,1 s | **4,8 s** |
| Startwaffe vs. Koloss, Schaden/Treffer | **0** | **2,4** |
| Startwaffe vs. Koloss, TTK W11 / W20 | nie killbar | 36,2 s / 55,7 s |
| T3-Marker über 5 s (Walker/Panzer/Elite/Koloss) | mehrere | **keine** |

**Ergebnis der Nachher-Messung.** Alle 80 Tabellenvergleiche (20 Wellen ×
Panzer/Elite × T2/T3) sind gleich oder besser, keine Welle verschlechtert sich; zusätzlich sind alle
60 T0-Vergleiche (20 Wellen × Elite/Panzer/Koloss) gleich oder besser. Alle
T3-Marker der vier verfolgten Typen liegen nach dem Pass unter 5 s. Die T2-Marker für Elite/Koloss
ab W11 und Panzer ab W20 bleiben (deutlich gesenkt) bestehen, sind aber keine
neue Ausreißerwelle. Die Startwaffe bleibt gegen die späte Kolosswache mit
36–56 s langsam; das ist eine Verbesserung von „nie“ auf „killbar“, keine
T0-Zielmarke.

**Geprüft.** Editor-Build `Result: Succeeded` (`build_balance4.log`), native Suite 44/44
`Success`, Python-Release-Flow-Tests und `git diff --check` grün. Der Wave-Test
prüft die neue Endkurve (`EnemyHealthScale(20,1)` zwischen 4,6 und 4,7) statt
der alten 9er-Schwelle; die Dichte- und Taktprüfungen blieben unverändert. Der
neue `WS2.Combat.Armor.Mitigation`-Test prüft 6 Schaden gegen 12 Rüstung
(2,4), ungepanzert (6), halben Durchschlag (4,2) und den 90-%-Deckel (5,64).
**Nicht geprüft:** menschliches Spielgefühl, Sichtprüfung und eine echte
Kampagne mit der neuen Kurve; die TTK ist aus HP, Rüstung und Referenz-DPS
berechnet, nicht im Spiel gestoppt.


## Family-&-Friends-Beta 0.5.4

Die Beta ist seit dem 5. Dezember 2026 um 20:57 Uhr MEZ als öffentliche Vorabversion verfügbar. Der Git-Tag verweist auf den aktualisierten 0.5.3-Beta-Stand mit exakt 910 eingefrorenen Paketeingaben. Windows und Android wurden mit Unreal Engine 5.9.0 gebaut. Der Update-Commit lautet 4a1fa46b607e4483aa1a8cf09db77fa276a12293. [Release-Seite](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.4) · [Windows-ZIP](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.4/WiesbadenSurvivors2-0.5.4-Windows-x64.zip) · [Android-APK](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.4/WiesbadenSurvivors2-0.5.4-Android-arm64.apk)

Beim ersten Dichtelauf waren beim erfassten Abschuss 296 Gegner aktiv. Der Marker und der deutlichere Bodenspritzer sind auf dem Bild gleichzeitig zu sehen. Acht der neuen Abschussklänge wurden im echten Spielmitschnitt identifiziert. Ein weiterer Lauf aus dem fertigen Windows-ZIP zeigte Marker und Spritzer bei 229 aktiven Gegnern. Die Inhaltsprüfung bestätigte je Plattform 34 Grafikpakete. Die APK hat Code 12 und dasselbe Testzertifikat wie 0.5.3. [Dichtelauf](/F:/WS2-Public-Beta-054-Nachweise-20261205/Dichte-Welle/dense-image-and-route.json) · [Windows-Pakettest](/F:/WS2-Public-Beta-054-Nachweise-20261205/Windows-Paket-Dichtelauf/report.json)

- **Android-Abnahme.** Das Poco F7 Pro mit Android 16 führte die veröffentlichte APK aus. Die SHA-256-Prüfsumme auf dem Gerät stimmte. Im Warmen Damm zeigt das Bild bei 296 aktiven Gegnern die vier Striche der Abschussmarkierung und den Bodenspritzer. Im aufgenommenen Android-Spielton stimmen 18 Abschussgeräusche mit den drei Varianten des neuen Matschklangs überein. [Abschussbild](/F:/WS2-Public-Beta-054-Poco-20261205/Poco-Abschuss.png) · [Spielton](/F:/WS2-Public-Beta-054-Poco-20261205/Poco-Matschklang-Spielmitschnitt.wav) · [Audioabgleich](/F:/WS2-Public-Beta-054-Poco-20261205/Android-Abschuss-Audio.json)
- **WLAN-Abnahme.** Das Poco eröffnete als Leonidas über das normale Menü die Lobby im Kurpark. Mit einem Spieler blieb der Start gesperrt. Der geprüfte Windows-Client trat als Sylvia per direkter WLAN-Adresse bei. Nach Start durch das Poco liefen beide Figuren in Welle 1. Windows empfing den Kurpark-Spielstand, die Host-Figur und Projektile und bewegte seine eigene Figur. Der Test lief in dieser Hostrichtung bis zum Ende des kurzen Prüffensters. [Lobby](/F:/WS2-Public-Beta-054-Poco-20261205/Lobby-Zwei.png) · [Welle 1](/F:/WS2-Public-Beta-054-Poco-20261205/LAN-Welle1.png) · [Abnahmebericht](/F:/WS2-Public-Beta-054-Poco-20261205/Poco-0.5.4-Abnahme.json)

126 GitHub-Werkzeugtests am Update-Tag bestanden. Der offizielle Downloadworkflow lud beide öffentlichen Archive herunter und prüfte die SHA-256-Prüfsummen und Archivstrukturen. [Werkzeugtests](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47558751371) · [Download-Prüfung](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47562541086)

## Händler im Entwicklungsstand

Die Kaufpause bietet pro Spieler bis zu vier Karten mit Preisen und sichtbaren Effekten. Persönliche Vormerkungen halten den Preis bei einer Neuziehung und bis in die nächste Kaufpause der laufenden Partie. Freie Stufenbelohnungen behalten ihre eigene Auswahl. 44 Gegenstände haben jeweils ein eigenes Meshy-T2.5-Modell, eine Meshy-7-Textur und ein in Blender freigestelltes Bild. Für die Serie wurden zusammen 660 Meshy-Credits verwendet. Die 3D-Quelldateien liegen lokal. [Katalogvorschau](/F:/WS2-Haendler-Meshy-20261205/Shop-Kontaktbogen.png) · [GLB-Quellen](/F:/WS2-Haendler-Meshy-20261205/Meshy-GLB) · [Assetnachweis](/F:/WS2-Haendler-Meshy-20261205/Shop-Assetnachweis.json)

Die 44 Texturen sind unter `Content/Art/Shop` importiert. Der Unreal-5.9-Editor-Build, alle 35 nativen Unreal-Tests und 132 isolierte Python-Werkzeugtests bestanden. Die nativen Tests bestätigen vier unterschiedliche Angebote im Händler, den festen Preis vorgemerkter Karten und die unabhängigen Koop-Angebote. Der nachfolgende HUD-Build mit größeren Vorschaubildern und an die Kartenbreite angepassten Namen bestand ebenfalls. Die Windows-Aufnahme zeigt vier Angebote mit Preisen, Vormerkknöpfen und geladenen Gegenstandsbildern. Der Händler gehört zum Entwicklungsstand nach 0.5.4. [Importprotokoll](/F:/WS2-Haendler-Meshy-20261205/Portrait-Pakete/import.log) · [HUD-Build](/F:/WS2-Haendler-Meshy-20261205/Merchant-HUD-Namen-Korrigiert/console.log) · [Native Tests](/F:/WS2-Haendler-Meshy-20261205/Shop-Native.json) · [Windows-Aufnahme](/F:/WS2-Haendler-Meshy-20261205/Shop-Windows-Endbild/Kartenbilder.png)

Die Kartennamen brechen an Wortgrenzen und passen sich der verfügbaren Kartenbreite an. Im gerenderten Unreal-5.9-Folgelauf mit 1200 × 540 Pixeln und 135 Prozent Schriftgröße blieb „Sanitätskoffer“ in einer Zeile und „Fluch der Stille“ brach an einem Leerzeichen um. Alle vier Angebote, Preise, Vormerkknöpfe und drei Gegenstandsbilder waren sichtbar. Die Prüfung dieses Händlers auf dem Poco setzt das nächste Android-Paket voraus. [Mobile Aufnahme](/F:/WS2-Figurenaktion-20261205/Haendler-Schrift-135/Kartenbilder_boss.png) · [Editor-Build](/F:/WS2-Figurenaktion-20261205/Haendler-Schrift-135/UBT.log)

Der Vergleich mit dem aktuellen Händleralgorithmus und Katalog prüft die Wellen 1 bis 6 mit 2.048 Startwerten pro Figur und Budget. Mit 30 Material stieg die Häufigkeit von mindestens zwei bezahlbaren Angeboten in Welle 1 von 41,41 auf 55,57 Prozent. Mit 80 Material stieg die Häufigkeit eines bezahlbaren seltenen oder legendären Gegenstands dort von 52,09 auf 67,94 Prozent. Die gemessene Waffenverfügbarkeit und die modellierten Heldenbonus-Fortschritte blieben für dieselben Startwerte gleich. Der Vergleich variiert die Zahl der Karten und verwendet ein festes Budget pro Welle. [Ergebnis und Stichprobengrößen](/F:/WS2-Figurenaktion-20261205/Balancing-Vier-Angebote/Vergleich.json)

## Waffenaktion in der Figurenauswahl

Die 3D-Vorschau spielt die Startwaffenaktion für den ganzen Kader ab. Die Drehung stammt aus demselben Waffenprofil wie im Gefecht. Die Waffen folgen beim Anheben und Absenken dem Griff des animierten Modells. Die Unreal-5.9-Prüfung bestätigte Modell, Animation und Startwaffe im Projekt für alle 16 Figuren. Zwei gerenderte Windows-Läufe jeweils mit 96 Messpunkten erfassten bei Sylvia 46,88 Grad und bei Greta 56,83 Grad Waffendrehung. Der gemessene Abstand zum Handgriff lag in beiden Läufen bei 0,00 Zentimetern. Das Entwicklungsmenü verwendet die Versionsanzeige aus der lokalen Projektkonfiguration. [Sylvia](/F:/WS2-Figurenaktion-20261205/Vorschau/sylvia/Figur.png) · [Greta](/F:/WS2-Figurenaktion-20261205/Vorschau/greta/Figur_boss.png) · [Prüfbericht](/F:/WS2-Figurenaktion-20261205/Vorschau-Bericht.json)

Alle 136 Python-Tests und die lokale Release-Workflow-Vorprüfung bestanden. Die vier realen LAN-Tests der Python-Suite verwenden das ältere Windows-Referenzpaket `0.2.0-LevelUpProof`. Die für den Adresswechsel angelegte zusätzliche WLAN-IP wurde nach dem Test entfernt. Der nächste Paketstand braucht einen eigenen Windows–Poco-Abgleich und den LAN-Test auf zwei physischen PCs. [LAN-Adresswechsel](/C:/Users/HP/.config/freebuff-desktop/local-projects/8bca0768-4b09-46b6-a759-12c2f59f0cf8/Saved/WS2/lan_host_address_change.json)

## Kampagnenprüfung mit Sylvia am Warmen Damm

Der Unreal-5.9-Entwicklungsstand mit vier Händlerkarten gewann bei regulären Zeiten und ohne Unverwundbarkeit in Welle 20 gegen die Thermalquelle. Der Spieltest legte 570 Sekunden in den 19 Zeitwellen zurück, kaufte in jeder Pause eine Waffe oder Waffenaufwertung für zusammen 761 Material und bestätigte jede Pause über „Fertig“. Er erreichte Stufe 51 mit 1.724 Abschüssen. Drei Bossphasen und 13 sichtbare Bossbruchstücke sind protokolliert. Der Spieltest bewegt Sylvia automatisch, kauft höchstens einmal pro Pause und wählte in diesem Lauf keine Gegenstände und keine Neuziehung. [Siegbild](/F:/WS2-Kampagne-Sylvia-20261205/Rundenende.png) · [Kampagnenbericht](/F:/WS2-Kampagne-Sylvia-20261205/Kampagnenbericht.json)

In den Zeitwellen 10 sowie 16 bis 19 wurden in dieser früheren Fassung zusammen 28 vorgesehene Gegner bis zum Horn nicht freigegeben. Die Protokolle zeigen, dass ein einzelner blockierter Ankunftspunkt zur Absage seiner ganzen bereits angekündigten Gruppe führte. Der Hauptcheckout prüft jetzt jeden Punkt bei Ankunft einzeln. Unveränderte sichere Punkte werden freigegeben, blockierte Einträge bleiben in der Warteschlange und behalten ihre Reihenfolge. Der isolierte C++-Test mit der tatsächlichen Freigabefunktion reproduzierte den Fehler im alten Code, der neue Code bestand sechs Fälle einschließlich überfüllter Spawns, gescheiterter Erzeugung und wiederholter Gegnertypen. Der Kampagnenlauf vom 6. Dezember erfasst das Verhalten mit der neuen Freigabe und geänderten Gegnerzahlen. [Vorher-Protokoll](/F:/WS2-Kampagne-Sylvia-20261205/Spawn-Freigabe/vorher.log) · [Nachher-Protokoll](/F:/WS2-Kampagne-Sylvia-20261205/Spawn-Freigabe/aktuell.log)

## Family-&-Friends-Beta 0.5.5

Die Geburtstagsedition 0.5.5 ist seit dem 6. Dezember 2026 um 00:12 Uhr MEZ als öffentliche Family-&-Friends-Vorabversion verfügbar. Der Git-Tag verweist im Zweig `release/0.5.5` auf Commit `eb887f9e5aeb12e2314ad080ea834f83a278f1b7` mit 962 geprüften Paketeingaben. Beide Pakete verwenden Unreal 5.9.0. Die Android-Testpaket-ID lautet `de.wiesbadensurvivors.ws2.qa`, der Versionscode ist 13, das Testzertifikat entspricht 0.5.4. [Release mit deutschen Notizen und Bildern](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.5) · [Windows-ZIP](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.5/WiesbadenSurvivors2-0.5.5-Windows-x64.zip) · [Android-APK](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.5/WiesbadenSurvivors2-0.5.5-Android-arm64.apk) · [Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.5/SHA256SUMS.txt)

- **Windows.** Das frisch entpackte ZIP startete im Kurpark und zeigte am Warmen Damm bei 296 aktiven Gegnern alle vier Striche der Abschussmarkierung und sechs Karten des Bodenspritzers. Die Aufnahme bestätigt die neue Splittergeometrie. Ein weiterer Lauf zeichnete die Panzerplatten bei einem gepanzerten Abschuss in einer kleineren Gruppe. Beide Paketindizes enthielten alle 44 Händlerbilder und alle 86 gezielt geprüften Grafikpakete. [Art-Nachweis](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Release/Paketgrafik.json) · [Dichte Welle](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Release/Windows-Dichtelauf/Dichte-Welle-Normal.json)
- **Koop auf einem Windows-PC.** Zwei Prozesse aus dem entpackten ZIP bestätigten über die Schleifenadresse die Wartelobby, den Start ausschließlich durch den Host, je zwei getrennte Stufenbelohnungen und zwei Käufe aus persönlichen Kassen. [Kauf- und Lobbybeleg](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Release/Windows-Koop-Lokal/report.json) · [Paarprüfung](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Release/Paarpruefung/paired-package-verification.json)
- **Poco als Host.** Das Poco F7 Pro mit Android 16 startete die veröffentlichte APK mit identischer SHA-256-Prüfsumme. Die Wartelobby im Kurpark ließ den Start erst nach dem WLAN-Beitritt von Windows zu. Leonidas und Sylvia erreichten gemeinsam Stufe 4 in Welle 1. Windows empfing replizierte Gegner und Projektile und bewegte seine Figur. Der Prüfclient beendete sein Zeitfenster während der Stufenwahl und meldete den vollständigen Ablauf als unvollständig. Anschließend kaufte Leonidas auf dem Poco ein Zielfernrohr für 24 Material und spielte bis zum Ende von Welle 2 weiter. Das Spielmenü war auf Android erreichbar und „Spiel beenden“ funktionierte. [Gerätebericht](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Poco-0.5.5-Abnahme.json) · [Wartelobby](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Wartelobby-zwei.png) · [Händler](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Nach-Kauf.png) · [Spielmenü in Welle 2](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Spielmenue.png)
- **Windows als Host.** Das geprüfte Windows-Paket wurde im schon freigegebenen festen Spielordner installiert. Alle drei auf das lokale Subnetz begrenzten Regeln für das öffentliche WLAN-Profil passten. Das Poco fand Windows mit „LAN suchen“ und trat über „Verbinden“ bei. Der automatisierte Gastgeber startete vor dem Beitritt. Der gemeinsame Lauf erreichte Welle 4 und wurde vom Host-Prüflauf bestätigt. Eine weitere Windows-Sicherheitsfreigabe war dabei nicht nötig. [Firewallprüfung](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Firewall-Stabiler-Pfad.log) · [WLAN-Gefecht mit Windows als Host](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Windows-Host-Spiel.png)
- **Android-Dichtelauf.** Die wiederholte Aufnahme auf dem entsperrten Poco zeigt die vier Abschussstriche und den Bodenspritzer bei 296 aktiven Gegnern am Warmen Damm. Das Protokoll erfasst beim Abschuss sechs Spritzkarten und sechs Trümmer. Die Spielaufnahme bestätigt 20 Abschussgeräusche aus allen drei Klangvarianten. Die Test-Startdatei wurde vom Gerät entfernt. [Abschussbild](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Dichte-Welle/Poco-Abschuss.png) · [Ton](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Dichte-Welle/Poco-Matschklang-Spielmitschnitt.wav) · [Tonabgleich](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Poco-20261206/Dichte-Welle/Android-Abschuss-Audio.json)
- **Windows-Paketlauf auf GitHub.** Die Action wartet ohne registrierten Runner auf das Label `unreal-5.8`. Die veröffentlichten Downloads und die Python-Tests wurden in separaten Actions geprüft. [GitHub-Paketlauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47581193318)
- **Quellprüfung.** Die 35 nativen Tests bestätigten die Waffenhalterungen im Windows-Entwicklungsstand. Der GitHub-Lauf der Python-Tests bestand mit dem Paketquellstand. Die Downloadprüfung bestätigte beide veröffentlichten Archive anhand ihrer SHA-256-Prüfsummen. Kettensäge und Taschenmesser teilen sich noch ein Tragemodell. Für die laufenden Builds wurden 2,66 GiB erzeugte Debug- und Compilerdateien einer abgeschlossenen Editorprüfung nach C: archiviert. [GitHub-Quelltests](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47579536383) · [GitHub-Downloadprüfung](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47581211738) · [Archivbeleg](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-0.5.5-Release/Archiv-Editor-Builddateien/Verschoben.json)

## Entwicklungsstand vom 6. Dezember nach 0.5.5

- Beim Einsammeln fliegen Materialsplitter vom Fundstück zum tatsächlichen Materialzähler. Der Zähler leuchtet beim Eintreffen kurz auf. Das HUD erhält im Koop eine persönliche Abholung mit Ursprung. Normale Abschüsse zeichnen einen ausbrechenden Kern, einen kurzen Ring und acht größere Trümmer. Drei kurze Plopp-Varianten laufen über den Kampf-Mix.
- Schussrichtung und Trefferweg starten an der Mündung, soweit Ziel und Deckung das zulassen. Schnelle Kugeln sind kompakter. Darts haben eine ballistische Höhenkurve. Rückstoß und Rücklauf unterscheiden sich zwischen Pistole, MP, Schrot, Kettenkanone, Präzisionswaffe und Railgun.
- In regulären Wellen liegen mehr Gegner in der Warteschlange. Solo startet Welle 1 mit 36 Grundziehungen und Koop zu zweit mit 50, jeweils vor zusätzlichen Packmitgliedern. Reguläre Gegner starten in dieser Welle mit dem Faktor 1,22 auf ihre Lebenspunkte. Im Duo kommt der Faktor 1,09 dazu. Der Startvorrat beträgt 46 Material.
- Im Händler bewegt das Steuerkreuz den Fokus zu Käufen, Vormerkungen, Waffenplätzen, Neuwürfeln und Fertig. B schließt die Waffenplätze. Wer mit dem Einkauf fertig ist und auf den anderen wartet, kann ihm in 145 cm Reichweite mit Y eine Schelle geben. Nur der Empfänger bekommt den roten Blitz, das kurze Wackeln und den Ton. Die Abklingzeit beträgt 0,82 s.
- Beim regulären Host-Austritt in einer Zweierpartie erhält der Gast einen Stand im Arbeitsspeicher. Er setzt solo mit seiner Figur, seinem Material und seiner Ausrüstung fort. Die laufende Welle beginnt neu. Nach einer abgeschlossenen Welle geht es zur nächsten. Der normale Einzelspieler-Spielstand bleibt separat. Ein Verbindungsabbruch des Hosts ist von dieser Übergabe nicht abgedeckt.
- Die erste Bossbegegnung liegt in Welle 5, einschließlich des Kurhaus-Kolosses im Kurpark. Die späteren Arenabosse bleiben Teil des Finales. Der Balken benennt die aktuelle Phase, und ein starker Treffer endet an der nächsten Phasenschwelle.
- Die 50 neuen Meshy-Motive und vorhandenen Sprites decken alle 24 Charakterwerte und den Waffenkatalog ab. Mit Marleens Kistenmotiv liegen 51 neue Symbole unter `Content/Data/Icons`. Das öffentliche Release bleibt 0.5.5.

Der erste zusammengeführte Editor-Build unter Unreal 5.9.0 bestand. Die 136 Python-Werkzeugtests und der lokale Workflow-Vorcheck waren erfolgreich. Die physischen Netztests in dieser Python-Suite verwenden eine ältere Paketfassung. Im neuen Windows-Dichtelauf am Warmen Damm zeichnete der normale Abschuss bei 297 aktiven Gegnern vier Markerstriche und sechs Bodenspritzer. Das Protokoll enthält 19 sichtbare Flüge mit 19 Ankünften am Zähler. Der Abgleich mit dem Prozessmitschnitt bestätigte alle 19 Plopps aus den drei Klangvarianten. [Dichtelauf-Bericht](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Windows-Dicht/Dichtelauf-Bericht.json) · [Spielton](</C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Windows-Dicht/Plopp-Spielton.wav>) · [Meshy-Vorschau](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Meshy/Atlas-Vorschau.jpg)

Am Warmen Damm plante der reguläre Einzelspielstart 47 Gegner einschließlich der Packmitglieder. Vor Ende des 29-Sekunden-Prüffensters waren 35 erschienen. Eine native Zweispieler-Prüfung sah 67 vorgesehene Gegner. Im Kurpark-Beleg startete der Kurhaus-Koloss in Welle 5, führte in allen drei Phasen Angriffe aus und fiel in Phase 3 nach 30 Angriffen. Der Boss-Beleg verwendet 600 LP und eine unverwundbare Spielfigur. Der erste native Durchlauf bestand 35 von 36 Prüfungen, einschließlich der LAN-Schnappschussprüfung. Der Händler-Test verwendete noch die früheren 80 Startmaterialien und einen 70er-Kauf. Die Prüfdaten verwenden jetzt einen kaufbaren Gegenstand, dessen Preis weiterhin mehr als die Hälfte eines persönlichen Startbudgets ausmacht. [Normaler Wellenstart](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Standardwelle/Bericht.json) · [Boss-Beleg](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Boss-Kurpark/Bericht.json)

Der Folgeprüfbau vor Marleen bestand alle 36 nativen Unreal-Tests. Der zweite Windows-Dichtelauf belegte bei 296 aktiven Gegnern je 17 Materialflüge, Ankünfte und Abschuss-Ausbrüche. Im Tonmitschnitt ließen sich 16 der 17 protokollierten Plopps aus allen drei Varianten einzeln zuordnen. In zwei lokalen Windows-Prozessen bestätigte der Gast die Übergabe, übernahm nach dem Host-Austritt seinen Stand und startete die unterbrochene Welle neu. In einem zweiten Zweiprozess-Test erhielten beide Spieler zwei eigene Stufenbelohnungen. Die Käufe belasteten jeweils nur die persönliche Kasse. Der Gast bestätigte außerdem den Empfang der Schelle. [Native Tests](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Native-Endstand/Bericht.json) · [Dichte Welle](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Windows-Dicht-Endstand/Bericht.json) · [Host-Austritt](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Koop-Host-Austritt/Bericht.json) · [Käufe und Schelle](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Koop-Schelle/Bericht.json)

Der zweite Bosslauf startete den Kurhaus-Koloss im Kurpark mit regulären 1.200 LP in Welle 5. Cyborg ging mit der Startausrüstung und ohne Unverwundbarkeit in Phase 1 zu Boden. Dieser Lauf belegt die Begegnung und den Rundumangriff bei regulären Lebenspunkten. Die vollständige Abfolge der drei Phasen stammt aus dem separaten Ablaufcheck mit 600 Boss-LP. [Regulärer Bosslauf](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Boss-Kurpark-Regulaer/Bericht.json)

## Marleen und ihre Getränkekisten

Marleen ist als 17. Figur angelegt. Ihre Getränkekisten sind die 42. Waffe im Katalog und haben vier Kauf- und Aufwertungsstufen. Der Wurf startet an der Hand und folgt einem Bogen. Die Kiste zerbricht am Boden oder an einer Wand, stößt Gegner im Umkreis zurück und hat einen eigenen Klang aus dumpfem Stoß und Flaschensplittern. Deckung schützt Gegner vor dem Einschlag. Mit der „Kistenstaffel“ wirft Marleen drei Kisten im Fächer.

Meshy lieferte Marleens Figur, das Modell der Getränkekiste und die beiden Bildvorlagen. Blender bereitete Marleens 24 Knochen und die 93 Bilder für Stand, Lauf, Angriff und Ausweichen auf. Das Modell hat 11.042 Dreiecke und eine 2K-Farbtextur. Die Kiste hat 3.700 Dreiecke, einen Griff als Drehpunkt und drei 1K-Materialtexturen. Zusammen kosteten die beiden Bildvorlagen, beide Modelle und das Rig 68 Meshy-Credits. [Entwürfe](/F:/WS2-Figurenaktion-20261205/QA/Marleen/preview.jpg) · [Figurenquelle](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Blender.log) · [Kistenquelle](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Kiste-Blender.log)

Der Unreal-5.9-Editor-Build, der Import beider Modelle und alle 36 nativen Unreal-Tests bestanden. Die gezielt erneut ausgeführten 44 Werkzeugtests für Release-Ablauf und LAN-Lobby bestanden ebenfalls. In der gerenderten Figurenauswahl hatte die Kiste bei 96 Messpunkten höchstens 0,00 cm Abweichung vom Handgriff. Die Neigung schwenkte über 34,49 Grad. Die Vorschau zeigt die historische Kennung 0.5.2 aus der Entwicklungs-Konfiguration. Der veröffentlichte Family-&-Friends-Stand steht bei 0.5.5. [Unreal-Import](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Import/Bericht.json) · [Native Tests](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Native-Marleen/Bericht.json) · [Figurenauswahl](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Figurenauswahl/Figur.png) · [Griffmessung](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Figurenauswahl/Bericht.json)

Der gerenderte Windows-Lauf am Warmen Damm mit zusätzlichen Testgegnern und Unverwundbarkeit erfasste 21 Kistenwürfe und 21 Bodenaufpralle am vorgesehenen Punkt. Eine Kiste erfasste bis zu 19 Gegner in der dichtesten Gruppe. Die Kistenstaffel warf drei Kisten. Das Spiel protokollierte 19 Klangwiedergaben. Der Vergleich mit den aus dem Produktionscode erzeugten Vorlagen bestätigte 13 Wiedergaben im Spielmitschnitt, darunter alle drei Varianten. Der Lauf hatte keinen Wandaufprall. Das Poco F7 erschien bei der USB-Abfrage nicht auf der Geräteliste. [Gefecht](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Gefecht/Bericht.json) · [Aufprall und Waffen-Icon](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Gefecht/Aufprall_crateburst.png) · [Spielton](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Gefecht/Kisten-Spielton.wav) · [Tonabgleich](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Marleen-Gefecht/Spielton-Bericht.json)

## Vollständiger Kampagnenlauf und eigene Modelle für Messer und Säge

Sylvia gewann am Warmen Damm mit regulären Wellenzeiten, ohne Unverwundbarkeit und mit automatisierter Bewegung, Ausweichen und Kartenauswahl. Sie erreichte in 20 Wellen Stufe 55 und 1.983 Abschüsse. Der Lauf löste 51 freie Belohnungen ein, gab in 19 Händlerpausen 819 Material für 19 Käufe aus und bestätigte jede Pause über „Fertig“. Er verwendete höchstens einen Kauf pro Pause. Beide Kämpfe gegen die Thermalquelle hatten reguläre Lebenspunkte und sichtbare Angriffe in allen drei Phasen. Der erste Boss hatte 1.200 LP in Welle 5, der finale Boss 9.500 LP in Welle 20. [Kampagnenbericht](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Kampagne-Sylvia-Endstand/Kampagnenbericht.json) · [Siegbild](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Kampagne-Sylvia-Endstand/Rundenende.png)

In 545 Sekunden Zeitwellen wurden 2.017 Gegner aus 2.018 Einträgen freigegeben. In Welle 8 blieben zwei zuletzt angekündigte Ankunftspunkte für denselben verbleibenden Gegner beim Eintreffen gesperrt. Der Gegner stand beim Horn noch in der Warteschlange. Die Ergebnisprüfung erfasst diese Abweichung. [Wellenprotokoll](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Kampagne-Sylvia-Endstand/spiel.trace)

Taschenmesser und Kettensäge haben im lokalen Stand eigene Meshy-Modelle, gerenderte Händler-Icons und getrennte Bewegungs- und Klangprofile. Blender setzte den Griffursprung und richtete beide Modelle nach vorn aus. Unreal bestätigte 28 cm und 1.466 Dreiecke für das Messer sowie 66 cm und 3.465 Dreiecke für die Säge. Im gerenderten Stresstest zeigte Greta beide Modelle bei sechs Angriffen. Der Griffabstand betrug bei 147 Messer- und 93 Sägemessungen höchstens 0,00 cm. Der Editor-Build mit Unreal 5.9 und alle 36 nativen Tests bestanden. Beide Bilder und Modelle zusammen verbrauchten 48 Meshy-Credits. [Meshy-Modelle aus vier Blickwinkeln](/F:/WS2-Figurenaktion-20261205/QA/Waffen-Meshy-20261206/geometrie.jpg) · [Unreal-Meshmaße](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Messer-und-Saege/Unreal-Import/Grenzen.json) · [Gefecht und Griff](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Messer-und-Saege/Waffenlauf/Bericht.json) · [Native Tests](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Messer-und-Saege/Native/Bericht.json)

Der Prozessmitschnitt bestätigte im zweiten Lauf ohne Gegner zwei der drei Messerwiedergaben und alle drei Sägevarianten. Im ersten Lauf mit 36 Testgegnern war eine Messerwiedergabe eindeutig zuordenbar. Die Säge wurde im dichten Mitschnitt protokolliert und ließ sich unter den übrigen Geräuschen nicht eindeutig zuordnen. In den Bildern ohne Gegner verdeckt die Draufsicht bei der gewählten Schlagrichtung einen Teil beider Modelle hinter der Figur. [Tonabgleich ohne Gegner](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Messer-und-Saege/Waffenlauf-Isoliert/Spielton-Bericht.json) · [Tonabgleich im Gedränge](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Messer-und-Saege/Waffenlauf/Spielton-Bericht.json)

## Taschenmesser und Kettensäge in der dichten Welle

Der eigene Sägenmotor liegt im Gefecht 8 dB höher und hat im Audiobudget Vorrang vor gewöhnlichen Abschüssen. Normale Treffer, Deckungsgeräusche und Abschüsse werden beim Sägen kurz um bis zu 6,5 dB abgesenkt. Block- und Warnsignale behalten ihre Priorität. Die Absenkung klingt nach dem Sägeschnitt in 100 ms aus.

Beim Zuschlagen drehen Taschenmesser und Kettensäge die Schneide in der Draufsicht aus der Silhouette der Figur. Das Modell wird während des Schlags näher zur Kamera gerendert und behält seinen Griffpunkt im Bild. Über den Treffereffekten und der Spielermarkierung liegt eine eisblaue Messerschneide beziehungsweise eine bernsteinfarbene Sägeschiene. Die Kontur folgt den Enden des 3D-Modells und blendet zum Ende der Bewegung aus.

Der Windows-Stresstest mit Unreal 5.9 setzte am Warmen Damm 240 Testgegner ein. Die Schlagbilder zeigen die Konturen mit 212 aktiven Gegnern beim Messer und 205 bei der Säge. In 240 Messungen blieb der Griff an der animierten Hand. Im Spieltonvergleich mit ausgeschalteter Musik waren alle drei Sägevarianten eindeutig zuzuordnen. Vor der Änderung waren es zwei von drei. Der aufgenommene Ausschnitt hatte keine Übersteuerung. Die Änderungen liegen im lokalen Entwicklungsstand. [Messer](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Klingenebene/Klinge_knife.png) · [Säge](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Klingenebene/Klinge_kettensaege.png) · [Bildnachweis](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Klingenebene/Bildnachweis.json) · [Ton vorher](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Vorher/Saege-im-Gefecht.wav) · [Ton nachher](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Klingenebene/Saege-im-Gefecht.wav) · [Vergleich](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Vergleich.json)

Der Editor-Build und alle 36 automatisierten Unreal-Tests bestanden mit diesem Quellstand. Die Geräteabnahme auf Android und der LAN-Test dieser Änderungen stehen aus. [Unreal-Tests](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Material-und-Plopp-20261206/Saege-und-Messer-Gedrang/Native-Klingenebene/Bericht.json)

## Titelscreen, Betatester und Sylvias Giftblick

Im lokalen Entwicklungsstand ist Marleen mit ihrer Getränkekiste Teil des Wiesbadener Titelmotivs. Unter „Mitwirkende“ führt das Titelmenü Marleen auf Platz 1 und S.A.M. auf Platz 2 der Betatester. Der Eintrag verwendet auf Android die größere Touch-Oberfläche.

Sylvia kann „Giftblick“ beim ersten Händlerbesuch als Zweitwaffe für 16 Material kaufen. Zwei grüne Strahlen gehen von ihren Augen aus, stoppen an Deckung und vergiften getroffene Aliens drei Sekunden lang. Wenn der Giftblick einen passenden Gegner erledigt, zerfällt er in grüne Partikel. Die Darts bleiben Sylvias Primärwaffe und das Ulti wirft weiterhin zwölf Darts auf einmal.

## Lokaler Family-&-Friends-Teststand 0.5.6

Der Unreal-5.9.0-Build umfasst 1.030 eingefrorene Paketeingaben aus dem aktuellen Entwicklungsstand. Das Windows-ZIP enthält 24 Laufzeitdateien. Seine Spieldaten stimmen mit dem Quellstand überein. Mit der regulären Grafikkonfiguration öffnet das Paket den Titelscreen mit Marleen und dem Versionshinweis. Die laufende Marleen-Partie schaffte im Kurpark Welle 1. Die Aufnahme belegt die Getränkekiste und die neuen Symbole für Reichweite und Rüstung im Stufenaufstieg. Der erste Diagnoseaufruf mit erzwungenem SM6 endete vor dem Titel. [Windows-ZIP](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/Pakete/WiesbadenSurvivors2-0.5.6-Windows-x64.zip) · [Testhinweise](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/Testhinweise-0.5.6.md) · [Titelscreen](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/windows-playtest/Titelbild.png) · [Marleen und Stufenaufstieg](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/windows-playtest/Fensterstand.png)

Die signierte Android-APK trägt Versionscode 14 und die Paket-ID `de.wiesbadensurvivors.ws2.qa`. Windows und Android enthalten dieselben geprüften Spieldaten. Die Installation auf dem Poco F7 Pro bestätigt die SHA-256-Prüfsumme der APK. Der gemeinsame WLAN-Start mit genau 0.5.6 steht zur Abnahme am Gerät an. [Android-APK](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/Pakete/WiesbadenSurvivors2-0.5.6-Android-arm64.apk) · [Paketpaar-Prüfung](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/Pakete/Paketnachweis.json) · [Poco-Installation](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Titel-und-Giftblick-20261206/Pakete/Poco-Installation.json)

Die verifizierte Windows-Shipping-EXE 0.5.6 bestand isolierte Zweiprozess-Tests auf demselben Rechner. Der Host wartete auf den Gast und startete die Partie selbst. Beide Spieler wählten je mindestens zwei Stufenbelohnungen. Die Händlerkäufe belasteten jeweils nur die persönliche Kasse, sowohl mit dem Host als auch mit dem Gast als erstem Käufer. Nach dem regulären Host-Austritt startete der Gast solo wieder in Welle 1 mit 46 Material. Im Offscreen-Lauf bestätigte der Gast außerdem den Empfang der Schelle. Ein voriger Lauf ohne diesen Startparameter erreichte den Händler und bestätigte die Käufe, lieferte aber keine Empfangsmarke für die Schelle. Die Prüfungen liefen über Loopback mit getrennten Spielständen und lokalen Ports. Für den realen Windows–Android-WLAN-Lauf mit 0.5.6 bleibt die Geräteabnahme offen. [Host kauft zuerst](/F:/WS2-Paket-Koop-056-20261206/Host-zuerst/report.json) · [Gast kauft zuerst](/F:/WS2-Paket-Koop-056-20261206/Gast-zuerst/report.json) · [Host-Austritt](/F:/WS2-Paket-Koop-056-20261206/Host-verlaesst-Partie/report.json) · [Schelle](/F:/WS2-Paket-Koop-056-20261206/Schelle-Offscreen/report.json) · [Erster Schellenlauf](/F:/WS2-Paket-Koop-056-20261206/Schelle-im-Shop/report.json)

## Akanusak in Beta 2

Im separaten Prüfstand 0.5.7 schalten fünf Tipps oder Klicks auf die Versionsanzeige im Titelmenü innerhalb von vier Sekunden die Beta-2-Variante ein. Dieselbe Folge schaltet sie wieder aus. Die Einstellung wird pro Profil gespeichert. Bei aktiver Variante nimmt Akanusak den Feuerwehr-Platz in der Figurenauswahl ein. Seine Startwaffe, Werte und Feuerwehr-Animationen stammen aus Leonidas' Definition. Die normalen Builds verwenden `Available=False`; die Akanusak-Modelle liegen im eigenen Cook-Verzeichnis `Content/Beta2`.

Die Blender-Variante hat 11.800 Dreiecke, 24 Knochen und die vorhandene Folge mit 93 Animationsbildern. Unreal lud das neue Skeletal Mesh, seine Animation mit 3,83 s und das separate dunkle Haarmaterial. Der Editor-Build unter Unreal 5.9 bestand. Im gerenderten Prüflauf trat Akanusak in Welle 1 im Kurpark mit dem Löschwasserstrahl an. Die Tippfolge bestand den Einzeltest. Während der laufenden Windows-Partie fand die Gefechtsprüfung ohne sichtbares Fenster statt. Das manuelle Durchklicken des Beta-2-Menüs und die getrennten Beta-2-Pakete stehen aus. [Modellansicht](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Beta2-Akanusak-20261206/Akanusak-Vorne.png) · [Unreal-Import](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Beta2-Akanusak-20261206/Assetimport.json) · [Editor-Build](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Beta2-Akanusak-20261206/Editor-Build.log) · [Kurpark-Prüflauf](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Beta2-Akanusak-20261206/Gefechtsprobe/Bericht.json)

Der native Durchlauf bestand 36 von 37 Tests, darunter Sylvias Händlerzugang. Beim Preisbandtest fehlte der Figurenkontext für Giftblick. Der Test übergibt jetzt jeweils die erforderliche Figur und bestand die Syntaxprüfung mit MSVC. Der Abgleich über alle 43 Waffen bestätigte die Mediane 14 und 26 sowie Giftblick für 16 Material. Für den korrigierten Test steht der erneute native Durchlauf aus. [Preisabgleich](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Beta2-Akanusak-20261206/Preisabgleich.json) · [Nativer Prüflauf](/C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/WS2-Beta2-Akanusak-20261206/Native-Tests/Unreal.log)

## Family-&-Friends-Beta 0.5.3

Seit dem 5. Dezember 2026 um 19:28 Uhr MEZ ist die Geburtstagsedition 0.5.3 als öffentliche GitHub-Vorabversion verfügbar. Der Tag hält alle 907 eingefrorenen Paketeingaben im Commit 953d5c47aa39fe4221142d5276591f4ef0886232 fest. Die Pakete verwenden Unreal Engine 5.9.0. GitHub bestätigte die identischen SHA-256-Prüfsummen für das Windows-ZIP mit 385.749.150 Byte und die signierte Android-APK mit 228.922.105 Byte. [Deutsche Release-Seite mit Bildern und Anleitung](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.3) · [Windows-ZIP](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.3/WiesbadenSurvivors2-0.5.3-Windows-x64.zip) · [Android-APK](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.3/WiesbadenSurvivors2-0.5.3-Android-arm64.apk)

- **Windows-Abnahme.** Das frisch entpackte ZIP zeigte das Titelmenü, startete Leonidas am Warmen Damm, zeichnete ein Löschwasserprojektil und endete regulär. Zwei separate Shipping-Spielprozesse auf demselben Windows-PC bestätigten anschließend die wartende Lobby, den Start ausschließlich durch den Host und je zwei getrennte Belohnungen sowie getrennte Einkäufe. Diese Beta verwendet im Händler eine gemeinsame Materialkasse. [Windows-Kurztest](/F:/WS2-Poco-LAN-QA-20261205-Pakete/Windows-Smoke-Independent-20261205T181436Z/smoke-report.json) · [Windows-Koop-Test](/F:/WS2-Poco-LAN-QA-20261205-Pakete/Windows-Loopback-Independent-20261205T181955Z/loopback-report.json)
- **Android und LAN.** Die APK nutzt Kennung de.wiesbadensurvivors.ws2.qa, ARM64 und Versionscode 11. Die eigene Paketkennung erlaubt die parallele Installation neben 0.5.2. Die gültige v2-Signatur verwendet ein Android-Testzertifikat. Die Pakete enthalten 20 bytegleiche Spieldateien. Für dieses Paketpaar stehen die Abnahme Windows–Poco und der Test mit zwei physischen PCs aus. [Paketpaar](/F:/WS2-Poco-LAN-QA-20261205-Pakete/paired-package-verification.json)
- **GitHub Actions.** 126 Werkzeugtests bestanden am Versions-Tag. Der unabhängige Downloadlauf lud die veröffentlichten Archive und bestätigte beide SHA-256-Prüfsummen und Archivstrukturen. [Werkzeugtests](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47552684183) · [Download-Prüfung](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47553922458)

## Abnahme von Version 0.5.2

- **Paketbau.** Die saubere Quellkopie lag unter F:/WS2-052-release-source. Zwischendaten, Ausgabe und Zen-Cache lagen auf F:. Das 4-GiB-Gate misst das tatsächliche Cache-Volume. Der Paarprüfer bestätigte 24 Windows-Dateien, die gültig signierte APK, beide Versionskennungen und 20 inhaltlich identische Spieldateien. Der Beleg liegt unter F:/WS2-0.5.2-Kandidat-20261205/paired-package-verification.json. GitHubs SHA-256-Angaben stimmen mit den lokalen Paketdateien überein. Das Windows-ZIP hat 302.299.594 Byte, die APK 220.685.889 Byte. [SHA-256-Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v0.5.2/SHA256SUMS.txt)
- **WLAN auf physischen Geräten.** Das Poco F7 Pro mit der signierten Release-APK eröffnete die Wartelobby. Ein Windows-PC trat aus dem entpackten Release-ZIP per Direktbeitritt bei. Der Host startete mit zwei Spielern und beide erreichten Welle 1 im Kurpark. Der Host wählte einen kostenlosen Charakterwert und wartete. Nach dem Timeout des Windows-Gasts folgten weitere Charakterwerte, der getrennte Händler, ein Kauf für 38 Material und „Fertig“ bis Welle 2. Die beiden gespeicherten Einzelspielstände blieben bytegleich. Bei 135 % Schriftgröße war der Menüknopf frei und „Spiel beenden“ funktionierte. Lange Kartenwörter brechen teilweise mitten im Wort um. Die Karten werden nach der Wahl deaktiviert. Ein ausdrücklicher Wartehinweis fehlt im Paket. Belege liegen unter F:/WS2-Poco-052-Abnahme-20261205 und F:/WS2-0.5.2-Kandidat-20261205/WLAN-Poco-Host-Direkt.
- **Unabhängige Koop-Auswahl.** Ein isolierter Windows-Zweiprozess-Test mit echten Netzaufrufen prüfte den gesperrten Start für den alleinigen Host und für den Gast, den Start durch den Host in der Zwei-Spieler-Lobby sowie getrennte Stufenbelohnungen, Einkäufe und Fertigmeldungen. Der Bericht liegt unter F:/WS2-KoopLobby-NetProof-20261205/report.json. Für die WLAN-Abnahme mit Windows als Host und mit zwei physischen Windows-PCs siehe den [LAN-Testablauf](Docs/LAN_VALIDATION_RUNBOOK.md).
- **Bilder und Kampf.** Die fünf veröffentlichten Aufnahmen stammen aus dem entpackten Windows-ZIP. Sie zeigen Titelmenü, Leonidas im Kurpark, Sylvia am Warmen Damm, Sebastian in der Innenstadt und Ranger am Rheinufer. Im separaten Dichtelauf warf Sylvia zwölf Darts gleichzeitig. Bei 302 aktiven Gegnern erschien der Bullseye-Effekt. Für Leonidas sind normale, kritische und geblockte Treffer protokolliert. Beide Kampfläufe endeten regulär. Die Bilder und Traces liegen unter F:/WS2-0.5.2-Kandidat-20261205/Validierung. Eine Messung auf Android in derselben dichten Welle steht aus.
- **Automatisierung.** Der GitHub-Actions-Lauf auf dem getaggten Commit bestand mit 118 Python-Tests. Der native Editor-Test des vorangegangenen, inhaltlich gleichen Gameplay-Quellstands bestand mit 22 Tests. Die lokalen Paketprüfungen deckten die Windows- und Android-Version ab. [GitHub-Actions-Lauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47521220047) Der eigenständige Windows-Paketlauf wartet auf einen selbst gehosteten Windows-x64-Runner mit dem Label unreal-5.8. Die GitHub-API meldete bei erneuter Prüfung um 17:43 Uhr null registrierte Runner. Die Prüfung der veröffentlichten Archive läuft separat auf einem GitHub-Runner. [Windows-Paketlauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47525662380) · [Bestandene Download-Prüfung für 0.5.2](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47526076987)

## Weiterentwicklung nach dem Tag

### Entstehung des Abschussfeedbacks in Beta 0.5.4

Die veröffentlichte Beta 0.5.4 geht auf eine eigene Kopie des 0.5.3-Quellstands zurück. Sie enthält gezielt die sichtbarere Abschussmarkierung, den verstärkten Bodenspritzer und den neuen nassen Aufprallklang. Vier Striche zeichnen den Abschuss, darunter erscheinen breitere helle Spritzflächen und radial verteilte Tropfen. Eliteabschüsse sind goldfarben. Bei ausgeschalteten Kameraeffekten bleiben Markierung und Bodenfläche sichtbar. [Gezielte Bild- und Audioänderungen](/F:/WS2-Public-Beta-054-Nachweise-20261205/Visual-Port-Inputs-V71.json) · [Audiowellenform](/F:/WS2-Public-Beta-054-Nachweise-20261205/Audio-Port-Inputs.json)

Beim kombinierten Windows-Lauf am Warmen Damm waren beim erfassten Abschuss 296 Gegner aktiv. Die Aufnahme zeigte vier Markerstriche und sechs Spritzelemente. Der Mixer nahm 23 Abschussklänge an. Acht neue Klangimpulse ließen sich in der Spielaufnahme von den gleichzeitig hörbaren Schüssen und Treffern unterscheiden. Editor-Build und Dichtelauf verwendeten dieselben 910 eingefrorenen Eingaben. [Dichtelauf und Bildprüfung](/F:/WS2-Public-Beta-054-Nachweise-20261205/Dichte-Welle/dense-image-and-route.json) · [PCM-Prüfung](/F:/WS2-Public-Beta-054-Nachweise-20261205/Dichte-Welle/splash-in-game-pcm.json) · [Bild](/F:/WS2-Public-Beta-054-Nachweise-20261205/Dichte-Welle/defeat_ordinary.png)

Das entpackte Windows-Shipping-Paket bestätigte die Markierung und den Bodenspritzer in einer weiteren Aufnahme mit 229 aktiven Gegnern. Die Auswertung verwarf den früheren Screenshot, auf dem die Welt noch dunkel blieb. Beide Plattformarchive entsprechen den 910 getesteten Eingaben. Die Cook-Prüfung bestätigte je 34 Grafikpakete, darunter die Abschuss-Assets. Die Android-Version behält Paket-ID und Testzertifikat von 0.5.3 und erhöht den Versionscode auf 12. Der anschließende Gerätetest steht im Abschnitt zur veröffentlichten Beta. [Windows-Pakettest](/F:/WS2-Public-Beta-054-Nachweise-20261205/Windows-Paket-Dichtelauf/report.json) · [Cook-Inhaltsprüfung](/F:/WS2-Paketabnahme-Entwurf-20261205/Beta-054-Release-Cook/cooked-art-receipt.json) · [Android-Signatur](/F:/WS2-Public-Beta-054-Nachweise-20261205/Android-Signatur-und-Paket.json)


Die neue Abschussanzeige zeichnet vier dunkel umrandete, weiß-türkise Markierungsstriche und einen flachen Spritzer am Boden. Eliteabschüsse sind goldfarben. Bei ausgeschalteten Kameraeffekten bleiben Markierung und Bodenfläche sichtbar. Die zusätzlichen Bodenfunken entfallen dann. Der bestehende Deckel von 14 gleichzeitigen Abschusseffekten bleibt bestehen. Der portable C++-Test bestätigte die Effektzeiten, drei Bewegungseinstellungen und den Instanzdeckel. Die Vergleichsaufnahme vor der Änderung zeigte 39 Abschüsse bei bis zu 328 Gegnern am Warmen Damm. Der isolierte Unreal-5.9-Kandidatenbuild bestand mit 120 Aktionen. Der anschließende Lauf zeigte die Markierung im Bild bei 327 aktiven Gegnern. Der damalige Spritzer ging bei dieser Dichte noch zu leicht unter. [Editor-Build](/F:/WS2-Abschussfeedback-UE59-20261205/Kandidat-Aufnahme/build-console.log) · [Aufnahme-Warteschlange](/F:/WS2-Abschussfeedback-UE59-20261205/Aufnahme-Warteschlange.log) [Test der Effektzeiten](/F:/WS2-Gegnerbruch-20261205/Kill-Feedback-green.log) · [Vorher-Aufnahme](/F:/WS2-Abschussfeedback-UE59-20261205/Baseline/defeat_ordinary.png)

Die separate lokale QA-Kopie 0.5.4 unter F: hat die kombinierte Windows- und Android-Vorprüfung mit Unreal 5.9 bestanden. Die Android-Version verwendet Kennung `de.wiesbadensurvivors.ws2.qa` und Versionscode 12. Der Paketbau wartet auf die geprüften neuen Grafikpakete. Der vorbereitete Prüfer liest pro Plattform sowohl den Pak- als auch den IoStore-Index und verlangt 34 Grafikpakete für Effekte und die vier animierten Meshy-Figuren. Acht UFO-Pakete können zusätzlich verlangt werden. 17 Werkzeugtests und der Nur-Lese-Test der Hashes und Container des älteren QA-Paars 0.5.3 bestanden. [QA-Kandidat](/F:/WS2-Paketabnahme-Entwurf-20261205/QA-054-Kandidat.json) · [Prüfung der Paketgrafik](/F:/WS2-Paketabnahme-Entwurf-20261205/Cook-Inhaltsnachweis.md)

### Figurenauswahl, Gefechtskamera und Händler

Die aktuelle Auswahl stellt das echte Modell und die Startwaffe neben die Einstellungen. Schmale Layouts stapeln die Vorschau und die scrollbaren Bedienelemente. Der Windows-Test unter Unreal 5.8.3 hat Sylvia mit PBR-Texturen, Dart in der rechten Hand und regulärem Prozessende bestätigt. Beleg F:/WS2-Kamera-Figuren-20261205/figurenauswahl/frame.png. Die physische Touch-Abnahme ist offen.

Die Gefechtskamera rückt in ruhigen Wellen näher an die Figuren. Im dichten Gefecht erreicht sie wieder den bisherigen Weitwinkel. Der Server bewertet geplante Gegnerpositionen anhand eines breiten geschätzten Sichtfelds für alle Mitspieler. In gemischten Gruppen kann neben sichtbaren Markierungen ein Richtungspfeil zum nächsten Zugang außerhalb des Bildes angezeigt werden. Im ersten Editorlauf bei 1.600 × 720 bestanden neun Bewegungsfälle, die Bossprüfung scheiterte am zu kleinen Kameraschwenk (13,83 cm bei geforderten 18 cm). Für den neuen Stand richtet sich die Kamera im Bossübergang etwas steiler aus. Die Prüfung misst weiterhin dieselbe Sichtbarkeit und Mindestbewegung. Die Wiederholung unter Unreal 5.9.0 bei 1.600 × 720 bestand alle neun Bewegungsfälle sowie die Bossprüfung. Spieler und Boss blieben sichtbar. Der gemessene Schwenk lag bei 125,43 cm. [Kamerabeleg](/F:/WS2-Gefechtsausbau-UE59-20261205-Wiederholung/kamera-neu/events.trace)

Die Waffenwirkung setzt für Projektile am Kollisionsrand und entlang des Auftreffwinkels an. Gepanzerte Trümmer folgen dem letzten Treffer und setzen sich nach dem Landen. Der Händler sieht in Welle 4, 8 und 13 eine sinnvolle Startwaffen-Aufwertung vor, wenn die jeweilige höchste verfügbare Stufe noch fehlt. Die Karten zeigen den Wechsel der Stufe, Basisschaden und Feuertakt. Ein isolierter C++-Test mit echten Daten deckte 40.960 Händlerziehungen und 6.144 Meilensteinziehungen ab. Alle 118 Python-Tests für Asset-, Release- und LAN-Werkzeuge bestanden.

Die integrierte 5.9.0-Kopie mit AVBOIT für Windows liegt unter F:/WS2-Gefechtsausbau-UE59-20261205. Die 23 geänderten Quelldateien wurden für diesen Build unter F:/WS2-Gefechtsausbau-UE59-20261205-Quellen.json abgeglichen. Danach wurden im Hauptcheckout kurze deutsche Tastenhinweise und mehr Platz für Fähigkeitsnamen im Desktop-HUD ergänzt. Diese zwei späteren HUD-Dateistände sind nicht enthalten. Der Android-Vorcheck für SDK 36, NDK r27c, JDK 21 und ARM64-Development bestand. Der Editor-Build unter Unreal 5.9.0 kompilierte und linkte alle drei Module (116 Schritte, Result: Succeeded); Build-Log F:/WS2-Gefechtsausbau-UE59-20261205/Build/release_editor.log. Die vollständige Laufzeit- und Geräteabnahme dieses Entwicklungsstands bleibt erforderlich. In der Wiederholung bestanden alle 26 nativen WS2-Tests dieses eingefrorenen Stands. Sie umfassen Kamerasteuerung, Einschlagposition, Händlerfortschritt und unabhängige Koop-Auswahl. [Native Automation](/F:/WS2-Gefechtsausbau-UE59-20261205-Wiederholung/automation/game.log)

Der gerenderte Stresstest mit Kiosk-Manni am Warmen Damm endete regulär. Bei 306 aktiven Gegnern erschien der normale Trefferhinweis. Außerdem sind Mündungsfeuer, Einschläge, Deckungsfunken, die Handkorrektur und der gerenderte Zerfall eines Läufers mit sechs Trümmern belegt. Im getrennten Standardlauf setzte der frühere Prüfstart die Figur von Sylvia auf Kiosk-Manni zurück. Mit Manni wurden alle 33 geplanten Gegner freigegeben, erstmals nach 1,041 s. Zehn Warnungen am Bildrand sind protokolliert. Der korrigierte Belegmodus verlangt genau einen Start mit der angeforderten Figur und zählt Randpfeile und Bodenmarkierungen getrennt. Die gleichzeitige Sichtprüfung von world- und edge-Markierungen, der Vergleich weiterer Waffen und die Lesbarkeit im dichten Gedränge bleiben offen. [Trefferbild](/F:/WS2-Gefechtsausbau-UE59-20261205-Wiederholung/kampf-dicht/hit_normal.png) · [Kampfprotokoll](/F:/WS2-Gefechtsausbau-UE59-20261205-Wiederholung/kampf-dicht/events.trace) · [Wellenprotokoll](/F:/WS2-Gefechtsausbau-UE59-20261205-Wiederholung/kampf-welle/events.trace)

Im aktuellen Checkout zeigt der Händler sechs echte Waffenplätze. Zweitwaffen lassen sich nach einer Bestätigung für 6, 10, 14 oder 18 Material verwerten. Der Server prüft eigene Spielfigur, Händlerphase und Angebotsrevision. Die Primärwaffe ist geschützt. Der lokale Mix hält zusätzlich eine Stimme für die eigene Waffe frei, damit der Schuss in dichter Umgebung weniger oft von Treffern verdrängt wird. Die neuen Änderungen brauchen noch die native Folgeprüfung und die Abnahme als Gast und Gastgeber.

Die neue Löschlanze wurde in Blender modelliert und in die isolierte Unreal-5.8.3-Kopie importiert. Das geprüfte Modell hat 572 Dreiecke, einen Materialslot und acht Farbwerte. Ein Bild belegt die Ausrichtung an Leonidas' Hand. Die Vorschau zeigt sehr helle Reflexe am Metall, die weitere Materialarbeit brauchen. Für Windows und Android ist eine getrennte LAN-Testkopie mit Version 0.5.3 und der Android-ID de.wiesbadensurvivors.ws2.qa vorbereitet. Ihr Vorcheck bestand. Der erste Editorlauf meldete einen Unreal-5.9-Fehler im Format der Händler-Schaltfläche. Die Formatstelle ist im Checkout und in der QA-Kopie korrigiert. Die Wiederholung unter Unreal 5.9.0 kompilierte und linkte den Editor. Alle 27 nativen Tests dieser eingefrorenen Kopie bestanden, darunter WS2.Combat.Audio.LocalWeaponVoice und WS2.Network.Intermission.IndividualRewardsAndShop. Das Android-Paket 0.5.3 (Code 11) wurde als signiertes ARM64-Shipping-APK erstellt und geprüft. Die APK enthält die Spieldaten und verwendet die separate Paket-ID de.wiesbadensurvivors.ws2.qa. Windows und Android wurden auf derselben Unreal-5.9.0-Stufe fertig gebaut. Der gemeinsame Prüfbericht bestätigt übereinstimmende Prüfsummen für 20 Spieldateien und 24 Einträge im Windows-ZIP. Eine unabhängige Nachprüfung hat die beiden Archiv-Prüfsummen erneut bestätigt. [APK-Prüfung](/F:/WS2-Poco-LAN-QA-20261205-Pakete/Android/android-package.json) Diese Kopie liegt zeitlich vor dem persönlichen Materialguthaben, dem neuen Trefferwinkel und den neuen Animationsänderungen. Der Pair-Prüfer hat beide Archive überprüft und kann nach Erkennung des Poco die installierten Paket-Prüfsummen abgleichen. Installation und geräteübergreifende Abnahme stehen aus. Die QA-APK hat eine eigene Paket-ID für eine getrennte Installation. [Gemeinsamer Paketbeleg](/F:/WS2-Poco-LAN-QA-20261205-Pakete/paired-package-verification.json) [Editor-Build](/F:/WS2-Loeschlanze-Blender-20261205/Unreal-5.8/QA-0.5.3-Wiederholung/editor.log) [Importbericht](/F:/WS2-Loeschlanze-Blender-20261205/Unreal-5.8/import-report.json) · [Vorschau](/F:/WS2-Loeschlanze-Blender-20261205/Unreal-5.8/vorschau/frame.png)


Im aktuellen Checkout hat jeder Spieler im Koop eine persönliche Materialkasse. Startteilnehmer bekommen je 80 Material, und jeder eingelöste Teamfund wird allen aktiven Spielfiguren gutgeschrieben, auch im K. o. Käufe, Neuziehungen und Recycling verändern das eigene Konto. Neue Mitspieler in einer laufenden Partie beginnen mit null und erhalten künftige Teamfunde. Beim nachfolgend beschriebenen Wiederbeitritt in denselben Run wird der bisherige Stand wiederhergestellt. Der bestehende Solo-Spielstand behält sein Schema. Der HUD-Nachweis zeigt „Dein Material“, und das Zwei-Prozess-Protokoll verlangt eine korrekte Abbuchung und konstantes Guthaben des Mitspielers je Kauf. Der isolierte C++-Test der Kontoregeln und die Werkzeugtests bestanden. Für neue native und echte LAN-Prüfung braucht es den nächsten Build. [Prüfszenarien](/F:/WS2-Koop-Material-20261205/Umsetzung.md)

Vor der Umstellung waren die Stufenbelohnungen kostenlos und die bezahlten Karten je Spieler sichtbar. Händlerkäufe griffen auf die gemeinsame Materialkasse zu. Beispielsweise lässt ein Kauf für 72 vom Startguthaben 80 nur 8 Material für den Mitspieler, während eine frühe Waffe 14 kostet. Die vorhandenen LAN-Belege nutzen dagegen hohe Guthaben. Eine Simulation mit 4.096 echten Händlerziehungen pro Besetzung ergab bei gemeinsam 80 Material rund 16,8 Prozent für zwei Spieler, die sich jeweils eine Waffe und die günstigere ihrer zwei Gegenstandskarten leisten können. Die Kaufreihenfolge und die persönliche Bezahlbarkeit mit niedrigen Guthaben müssen separat geprüft werden. Der Händler berücksichtigt jetzt die Katalogpreise. In Welle 1 kosten Dienstpistole und Nagelpistole 10 und 16 Material, in Welle 4 kosten ihre Stufe-II-Angebote 22 und 28. Der Median der frühen Preise bleibt bei 14 beziehungsweise 26. Der separate Prüflauf kontrollierte alle 164 Waffenstufen. Auch der kleinste Kaufpreis liegt mindestens vier Material über dem möglichen Recycling-Erlös. Die Kampfdaten der Waffen bleiben identisch. Abstand, Projektilgeschwindigkeit, Durchschlag und tatsächliche Trefferquote gehören in die Spielabnahme.

Für den neuen Entwicklungsstand sind 305 Quelldateien und ausgewählte visuelle Assets per SHA-256 erfasst. Die Projektkopie auf F: ist anhand aller 305 Prüfsummen eingefroren. Nach dem nativen Test folgen zwei vergleichbare Aufnahmen des Trefferzeichens am Warmen Damm und ein Sylvia-Lauf im Kurpark. Danach prüft der Ablauf beide Händler-Kaufreihenfolgen mit einem lokalen Clientprozess. Der Bildvergleich verwendet nur Quellen aus diesem Prüfstand. Das Unreal-5.9-Editor-Target wurde aus genau dieser Projektkopie gebaut und erfolgreich gelinkt. Die native Automation dieses Stands bestand mit 29 Tests. Beide Trefferformen wurden danach gerendert. Die Sylvia-Einzelaufnahme im Kurpark hat nach Ergänzung des Modell-Traces den Bildprüfer bestanden. Sie weist das exakte Dart-Modell an Sylvias Spielfigur, zwölf Treffer und die sichtbare Bullseye-Anzeige nach. Die beiden früheren Trefferaufnahmen wurden aus demselben unveränderten Build übernommen. [Bild- und Trace-Bericht](/F:/WS2-Visible-Effect-Proof-20261205/material-guthaben-59-sylvia/readback/report.json) · [Bullseye im Kurpark](/F:/WS2-Visible-Effect-Proof-20261205/material-guthaben-59-sylvia/sylvia-kurpark/dart_bullseye.png) Die erste Händlerprüfung mit zwei lokalen Unreal-Prozessen ist bestanden. Beide Spieler wählten je zwei Stufenbelohnungen. Der Host gab 22 von 108 Material aus, während der Gast bei 108 blieb. Danach gab der Gast 76 aus, während der Host bei 86 blieb. Die Gegenprobe mit Gast zuerst ist ebenfalls bestanden. Der Gast kaufte für 24 Material und der Host blieb bei 108. Danach kaufte der Host für 20 Material und der Gast blieb bei 84. [Gegenprobe im lokalen Koop](/F:/WS2-Koop-Material-20261205/Unreal-59/guest-first/report.json) [Lokaler Koop-Bericht](/F:/WS2-Koop-Material-20261205/Unreal-59/host-first/report.json) [Native Ergebnisse](/F:/WS2-Koop-Material-20261205/Unreal-59/native-result.json) · [Trefferaufnahmen](/F:/WS2-Visible-Effect-Proof-20261205/material-guthaben-59-trefferbeleg.json) [Prüfstand](/F:/WS2-Koop-Material-20261205/Pruefstand-Quellen.json)

Der neuere Hauptcheckout enthält den Wiederbeitritt in dieselbe aktive LAN-Partie. Nach einem Verbindungsverlust hält der Host den bisherigen Pawn 60 Sekunden vor. Bei erfolgreicher Rückkehr übernimmt der Client seine Spielfigur, Waffenstufen, Nachladezustand, Gesundheit und Material. Während der Trennung ist die Figur inaktiv und erhält keine neuen Funde. Ein kurzlebiger vom Host ausgestellter Schlüssel bleibt im Arbeitsspeicher. Er wird über den vorhandenen unverschlüsselten LAN-Kanal übertragen und steht weder in der Reiseadresse noch im Save oder im neuen Prüfprotokoll. Bewusstes Verlassen widerruft den Schlüssel. Die Vergleichsprüfungen für abgelaufene, fremde, bereits verwendete und noch besetzte Plätze sowie die Client-Ticketprüfung bestanden portabel. Der Unreal-Build dieser Erweiterung sowie der Wiederbeitritt Windows–Poco stehen noch aus. Der ältere 5.9-Prüfstand für die Materialkasse wurde vorher als Projektkopie festgeschrieben. [Integrationsbeleg](/F:/WS2-Reconnect-Pruefung-20261205/Integration/integration.json)

Der Löschwasserstrahl hatte bei 0,30 s Standardfeuertakt eine gemessene Lücke von 0,06 s an der Düse. Die neue Darstellung speist den Strahl 0,32 s, verbindet die Segmente innerhalb des berechneten Wasserbereichs und setzt einen kühlen, weniger stark aufgehellten Kern ein. Das bestehende Flugtempo bestimmt den vorderen Rand. Der isolierte Test der aktuellen Produktionsformel zeigte vor der Änderung 0,06 s und danach 0,00 s Lücke. Die Abschnittsberechnung bestand 31.185 Einzelprüfungen innerhalb der Grenzen des sichtbaren Wasserpulses. Die neue Unreal-Aufnahme steht aus. [Prüfung des Wassertakts](/F:/WS2-Water-Jet-Design-20261205/check_water_cadence.py)

Die Thermalquelle am Warmen Damm verwendet im aktuellen Quellstand beleuchtete Oberflächen für Körper, Verkleidung, Metallbeschläge und Krone. Die alte Aufnahme zeigte im untersuchten Boss-Innenbereich nur fünf unterschiedliche RGB-Werte. Die Materialprüfung hat die Rollen an den geladenen Slot-Namen samt LOD-Zusätzen erkannt. Die Warngeometrie läuft über ihren bestehenden eigenen Pfad. Der Bildvergleich mit dem beleuchteten Boss und der Android-Renderlauf stehen aus.

Der Wiederbeitritt prüft jetzt, ob die Spielfigur tatsächlich dem anfragenden Controller zugeordnet wurde. Zuschauer können keinen Platz verbrauchen. Scheitert die Übernahme, bleibt die Figur geparkt. Der vorbereitete Loopback-Lauf verlangt dieselbe Host- und Gastinstanz, denselben Endpunkt und unveränderte Materialien, Lebenspunkte und Waffen. Die acht portablen Prüfungen des Beleglesers bestanden. [Wiederbeitritt prüfen](/F:/WS2-Reconnect-Pruefung-20261205/run_same_process_reconnect.py)

Die fünf importierten und bearbeitbaren Dateien der Löschlanze stehen im Hauptcheckout. Der Vergleich der FBX-Geometriedaten hat bestätigt, dass die bestehenden sechs übrigen Modelle dieselben Geometrie-, Farb- und UV-Daten behalten. In der Figurenauswahl sind Lichtstärke und Belichtung für einen separaten Vier-Figuren-Vergleich reduziert. Die Vorschauen von Leonidas, Sylvia, Sebastian und Ranger spielen nach zwei kurzen Leerlaufschleifen den jeweiligen vorhandenen Waffenaktionsabschnitt. Die 24 Knochen jeder exportierten Figur wurden auf stetige Übergänge geprüft. Ein separater Unreal-5.8.3-Editorlauf renderte alle vier Modelle mit Startwaffe in der rechten Hand. Bei Leonidas sank im festgelegten Ausschnitt der Löschlanze die Zahl der fast weißen Pixel von 450 auf 91 und im Ausschnitt von Helm und Gesicht von 221 auf 13. Rangers Scharfschützengewehr bleibt visuell zu hell und hat wenig Oberflächendetail. Die Aufnahmen prüfen die statische Darstellung. Ein getrennter Unreal-5.9-Entwicklungslauf erfasste bei Leonidas, Sylvia, Sebastian und Ranger jeweils 96 Messpunkte zu Ruhe und Waffenaktion. Alle vier benutzen das jeweilige Meshy-Modell mit PBR-Material und die passende Startwaffe. Der gemessene Versatz des Waffenursprungs zum rechten Handanker betrug in Ruhe und Aktion 0,0000 cm. Bei Sebastian und Ranger zeigt die Zeitaufnahme ähnliche Posen, ihre Aktion ist durch den Bewegungstrace belegt. [Acht Aufnahmen und Bewegungstraces](/F:/WS2-Gefechtsausbau-UE59-20261205-Nachweise/figurenbewegung-20261205T163238828507Z/report.json) Die mobile Darstellung steht noch zur Geräteprüfung an. [Vier Aufnahmen und Messwerte](/F:/WS2-Loeschlanze-Blender-20261205/Lichtvergleich/report.json) Der neue Trefferwinkel verwendet eine dunkle Kontur und richtet sich nach dem vom Host ermittelten Treffer. Block und kritischer Treffer behalten ihre Formen. Der geometrische Kontrolllauf bestand 1.441 Winkelprüfungen. Der gerenderte Vergleich bei vergleichbarer Gegnerdichte folgt. Die zusammengefassten Asset-, Release- und LAN-Werkzeugtests bestanden mit 132 Tests. [Prüfsummen der Projektdateien](/F:/WS2-Loeschlanze-Blender-20261205/Projektdateien.json)

Rangers neuer Startwaffen-Kandidat enthält ein abgestuftes Gehäuse in Graphit und Petrol, eine separate Optik und eine nach innen abgesetzte Stirnfläche. Der Blender-Export besteht aus 580 Dreiecken, acht Farbwerten und einem transparenten 256×256-Symbol. Die Geometrieprüfung bestätigte den bisherigen Handgriff und den zum Effekt passenden Endpunkt. Bei den sechs übrigen Waffen aus derselben Blender-Datei bleiben Dreiecke, Farben, Normalen und UVs gleich. Auch ihre Symbole sind pixelidentisch. Der Generator und der auf ein Mesh und ein Symbol begrenzte Import liegen im Checkout. Der Import unter Unreal 5.8.3 speicherte das Gewehr und sein Symbol. Die Figurenauswahl und eine Welle am Warmen Damm zeigten das neue Gewehr. Der Laufzeittrace bestätigte die Handbindung und den korrekten Mündungsursprung. Im Menübild bleibt das Gewehr hell, der untersuchte Ausschnitt enthält mehr Petroltöne. Die validierten fünf Dateien wurden in den Checkout übernommen. Der neuere Quellstand verwendet für die Vorschauwaffe einen eigenen Lichtkanal. Das isoliert sie vom Sonnenlicht der Arena. Android verwendet unter Mobile Forward bei deaktivierten lokalen Lichtern den Standardkanal. Die Abnahme dieses zusätzlichen Lichtwechsels läuft in 5.9. [Importbericht](/F:/WS2-Ranger-Waffenmodell-20261205/Unreal-5.8/import-report.json) · [Integration](/F:/WS2-Ranger-Waffenmodell-20261205/Integration/integration.json) · [Ranger im Warmen Damm](/F:/WS2-Ranger-Waffenmodell-20261205/Unreal-5.8/warmerdamm/frame.png) Die drei Python-Suiten für Asset-Pipeline, Release-Ablauf und LAN-Lobby haben 70 Tests bestanden. [Kandidatenbild](/F:/WS2-Ranger-Waffenmodell-20261205/Gesamte-Quelldatei/T_WS2Starter_sniper.png) · [Blender-Bericht](/F:/WS2-Ranger-Waffenmodell-20261205/Gesamte-Quelldatei/verification.json) · [Vergleich der sechs übrigen Waffen](/F:/WS2-Ranger-Waffenmodell-20261205/Unveraenderte-Waffen-FBX-PNG-Nachweis.json)

Die native Unreal-5.9-Kampagne verwendet eine separate Kopie mit 310 erfassten Quelldateien und Assets. Sie enthält Wiederbeitritt, den durchgehenden Löschwasserstrahl und die beleuchtete Thermalquelle sowie die neuen Heldenboni, Trefferklänge und die späte Spawnplatzwahl. Sie enthält außerdem das importierte Ranger-Gewehr, den separaten Vorschaulichtkanal und den korrigierten mobilen Händler. Nach Korrektur der JSON-Schlüsselkonvertierung und des OpenSSL-Namenskonflikts bestand der Editor-Build um 18:04 Uhr. Der erfolgreiche Versuch verwendete lokalen Compilerbetrieb ohne UBA-Umleitung und las den rund 2,45 GiB großen C++-Header-Cache auf F: vorab sequenziell. Beide korrigierten Dateien kompilierten, alle drei Module linkten. Die 132 Python-Tests für Assets, Release und LAN-Werkzeuge bestanden erneut. Alle 35 nativen Tests bestanden, darunter Händlerauswahl, Heldenbonus, budgetabhängiges Glück, Löschwasser-Timing, Einschlagklänge und spätes Spawnverhalten. [Korrigierter Quellstand](/F:/WS2-Gefechtsausbau-V4-Nachweise-20261205/Kompilierkorrektur/Pruefstand-Quellen.json) · [Bestandener Editor-Build](/F:/WS2-Gefechtsausbau-V4-Nachweise-20261205/Kompilierkorrektur/Lokaler-Compiler/Unreal-59/editor.log) · [35 native Tests](/F:/WS2-Gefechtsausbau-V4-Nachweise-20261205/Kompilierkorrektur/Lokaler-Compiler/Unreal-59/native-result.json)

Die neuen Händleraufnahmen verwenden die mobile Ansicht im Windows-Editor bei nachgewiesenen 135 % Schriftgröße. Bei 640 × 360 erscheint „Explosionsgröße“ als vollständiger Titel. Bei 1200 × 540 passen alle drei Angebotsnamen und eine Preiszeile mit 140 Material. Die Schaltflächen für neue Angebote, Waffenplätze und Fertig sind sichtbar. Das Poco F7 Pro war bei der ADB-Abfrage nicht verbunden. [Stufenaufstieg bei 640 × 360](/F:/WS2-Mobiler-Haendler-135-20261205/Unreal-59/klein-stufenaufstieg/frame.png) · [Händler bei 1200 × 540](/F:/WS2-Mobiler-Haendler-135-20261205/Unreal-59/querformat-haendler/frame.png) · [Bildprüfsummen](/F:/WS2-Mobiler-Haendler-135-20261205/Unreal-59/report.json)

Im Ranger-Lauf unter UE 5.9 wirkten Modell, Hand und Waffe in zwei gesichteten Aufnahmen synchron. Der Waffenursprung blieb in 96 Messpunkten bei 0,0000 cm Abstand zum Handanker. Das Gewehr nutzt Lichtkanal 1. Es wirkt in einzelnen Flächen weiterhin sehr hell und verdeckt beim Anlegen kurz einen Teil des Gesichts. Der erste Wiederbeitrittsversuch endete vor dem Spielstart, weil der Prüfaufruf 1.200 statt der erlaubten höchstens 300 Sekunden vorgab. Die korrigierte Wiederholung erreichte mit zwei Windows-Prozessen die Partie. Um 18:43 Uhr bestätigten Host und Gast je drei kostenlose Belohnungen und je einen Kauf für 20 Material. Beim Host sank das Guthaben von 109 auf 89, beim Gast von 105 auf 85. Das Guthaben des jeweils anderen behielt beim Kauf seinen Wert. Nach dem kontrollierten Abbruch reservierte der Host den Gastplatz in Welle 2 mit 122 Material, 130 Lebenspunkten und einer Waffe. Der Relay verwarf 7.314 Datagramme. Die Wiederherstellung erreichte ihr Zeitlimit. Im Gast-Trace fehlt der Start des automatisierten Beitritts. Der Prüfer übergibt den Nutzerordner jetzt mit demselben abschließenden Schrägstrich, den Unreal selbst protokolliert. Der erneute Versuch mit denselben zwei Spielprozessen ist eingereiht. [Ergebnis des Netzabbruchs](/F:/WS2-Gefechtsausbau-V4-Nachweise-20261205/Kompilierkorrektur/Lokaler-Compiler/Unreal-59/wiederbeitritt-korrigiert/report.json) · [Ranger-Prüfbericht](/F:/WS2-Gefechtsausbau-UE59-20261205-Nachweise/figurenbewegung-20261205T171519401051Z/report.json) · [Host-Trace](/F:/WS2-Gefechtsausbau-V4-Nachweise-20261205/Kompilierkorrektur/Lokaler-Compiler/Unreal-59/wiederbeitritt-korrigiert/host.trace) · [Gast-Trace](/F:/WS2-Gefechtsausbau-V4-Nachweise-20261205/Kompilierkorrektur/Lokaler-Compiler/Unreal-59/wiederbeitritt-korrigiert/client.trace)

Auf dem Poco-Releasestand 0.5.2 zerlegte der Händler bei 135 Prozent „Nahkampfschaden“ und „Explosionsgröße“ mitten im Wort. Die Kaufmeldung lag teilweise über „Neue Angebote“. Der aktuelle Quellstand gibt den mobilen Karten mehr Platz. Die Titel und Effekte umbrechen an Wortgrenzen. Nur sehr lange einzelne Beschriftungen passen sich an die Kartenbreite an. Die Kaufmeldung steht im Händler oberhalb der Karten. Tastenkürzel an den Kaufkarten und am Neuziehen erscheinen in der Desktopansicht. Die Schriftenmessung mit dem mitgelieferten Atkinson bestätigte die verfügbaren Breiten. In der laufenden Unreal-Kampagne sind zwei eigene Aufnahmen für Stufenaufstieg bei 640 × 360 und Händler bei 1.200 × 540 eingetragen. Die physische Abnahme dieses neueren Stands steht aus. [Poco-Baseline](/F:/WS2-Poco-052-Abnahme-20261205/10-erste-zwischenphase.png) · [Schriftenmessung](/F:/WS2-Mobiler-Haendler-135-20261205/Typography-Readback-green.json) · [Aufnahmeprogramm](/F:/WS2-Visible-Effect-Proof-20261205/capture_mobile_shop.py)

Die Ausrüstung aktiviert jetzt die 16 in den Charakterdaten hinterlegten Heldenboni. Eine Aufwertung zählt weiterhin als derselbe Ausrüstungsplatz. Unterhalb der Anforderung fällt der Bonus wieder weg, ohne dauerhafte Werte aus Gegenständen oder Stufenbelohnungen zu entfernen. Einzelspieler-Spielstände speichern die dauerhaften Werte und stellen die Boni aus der Ausrüstung wieder her. Der Händler zeigt den eigenen Fortschritt und markiert passende Waffen. Er bietet etwas häufiger neue passende Waffen an, solange der Bonus fehlt. Glück erhöht die Chance auf seltenere bezahlbare Gegenstände. Ernte zahlt persönliches Material beim Wellenabschluss. Der portable Test hat die Ausrüstungsänderungen und alle 16 erreichbaren Anforderungen geprüft. Die Simulation mit 8.192 Startwerten pro Figur ergab bei 30 Material und höchstens einem passenden Kauf pro Welle bis Welle 6 für Leonidas 18,32 auf 42,69 Prozent und für Sylvia 41,17 auf 70,39 Prozent. Die Anzahl unterschiedlicher bezahlbarer klassenfremder Waffen über alle Stichproben blieb gleich. Der native Test für Kauf, Recycling und Wiederherstellung sowie die laufzeitnahe Anzeigeprüfung stehen für diesen Stand aus. [Ausrüstungsprüfung](/F:/WS2-Shop-Strategie-W1-W6-20261205/Verify-Equipped-Synergy.py) · [Vergleich der Händlerziehungen](/F:/WS2-Shop-Strategie-W1-W6-20261205/vergleich-budget/live.csv)

Normale Einschläge haben eigene Klangprofile für schwere Geschosse, Stahl-Nahkampf und Energie. Sie teilen sich das vorhandene Limit für normale Einschläge. Der portable Test prüfte zwölf unterschiedliche, reproduzierbare Varianten einschließlich der Standardvariante. Die Hörabnahme folgt mit dem neuen Unreal-Stand. In den letzten Gruppen bevorzugen langsame Bodengegner sichere Spawnpunkte mit kurzem, freiem Anlauf. Gruppengröße, Vorwarnzeit und Sicherheitsabstand gelten weiterhin. Die portable Platzwahlprüfung bestand 15 Assertions. Der vorbereitete Standardlauf am Warmen Damm wartet auf den Editor-Build. Er prüft Welle 1 bis 6, Händler und reguläre Wellenzeiten. Der Bericht weist berechnete Anlaufzeiten, gemessene Freigabeabstände und beobachtete Treffer einzeln aus. [Klangprüfung](/F:/WS2-Visible-Effect-Proof-20261205/verify_impact_audio.py) · [Prüfskript für Welle 1 bis 6](/F:/WS2-Visible-Effect-Proof-20261205/verify_normal_waves_1_6.py)

Der neuere Quellstand enthält eine zerrissene Panzerplatte mit 54 und einen schmaleren Splitter mit 30 Dreiecken. Beide Blender-Modelle sind aus der Draufsicht geprüft und reproduzierbar. Die Unreal-Darstellung nutzt gerichtete Stöße, eine kurze Landebewegung und ein beleuchtetes Material für die Bruchflächen. Die Zahl der Teile und das Maximum von 14 gleichzeitigen Abschüssen bleiben erhalten. Die editierbare Blender-Datei, der Generator und die beiden FBX-Dateien liegen im Hauptcheckout. Der 313-Dateien-Prüfstand bestand den Unreal-5.9-Editor-Build. Der erste Import endete vor dem Speichern am `NullRHI`-Aufruf, da das neue Material Shader kompilieren muss. Die korrigierte Wiederholung verwendet den vorhandenen Build und startet den Import mit Hardware-Rendering im Hintergrund. [Blender-Vorschau](/F:/WS2-Gegnerbruch-20261205/Draufsicht.png) · [Geometrieprüfung](/F:/WS2-Gegnerbruch-20261205/verification.json) · [Bestandener Editor-Build](/F:/WS2-Gegnerbruch-20261205/Unreal-59-Pruefbelege/build-console.log) · [Korrigierte Prüfwarteschlange](/F:/WS2-Gegnerbruch-20261205/Unreal-Warteschlange-Korrigiert.log)

Die optionale Laufzeitmessung verknüpft die Warnnummer später Bodengegner mit der eigenen Gegnerinstanz. Sie protokolliert die erste freie Kampfentfernung, den Tod davor oder das Wellenhorn davor. Der erste Solo-Lauf startete mit Ranger bei regulären 21 Sekunden Wellenzeit und 33 vorgesehenen Gegnern. Der Prüfer stoppte während Welle 1, als Windows den gerade geschriebenen Trace vorübergehend sperrte. Der Leser wartet jetzt auf den nächsten lesbaren Stand. Eine echte Windows-Dateisperre reproduzierte den Fehler und bestätigte die Wiederaufnahme nach Freigabe. Die neue W1–W6-Messung ist mit korrigiertem F:-Ausgabepfad eingereiht. Die Zeit bis zum Horn beschreibt den geometrischen Eintritt und sagt allein nichts über die danach verbleibende Lebenszeit des Gegners aus. [Dateisperren-Prüfung](/F:/WS2-Visible-Effect-Proof-20261205/Wellen-Trace-Dateisperre/report.json) · [Positionsauswertung](/F:/WS2-Visible-Effect-Proof-20261205/verify_late_spawn_approach.py)

Der Windows-Audiorekorder erfasst ausschließlich den ausgewählten Spielprozess und seine Kindprozesse. Eine unabhängige Probe zeichnete zwei leise Signale des Zielprozesses auf. Ein gleichzeitig abgespielter Ton aus einem eigenen zweiten Testprozess erschien im Mitschnitt des stillen Zielprozesses nicht. Im Mitschnitt des V4-Editors bei 25 % Hintergrundlautstärke überquerten sechs Waffen das erste, starre Messfenster. Eine zweite Auswertung ordnete allen 15 Schüssen und fünf Deckungsgeräuschen je einen eigenen PCM-Ausschlag zu. Die Schusssignale begannen ungefähr 133 bis 198 ms nach dem Unreal-Ereignis, im Median nach 167 ms. In diesem Abschnitt gab es keine Aufnahmelücke. Der Anteil von Unreal, Windows-Audioausgabe und Rekorder an dieser Verzögerung ist offen. Die vier zusätzlichen Gefechtsaufnahmen enthalten überlagerte Geräusche und werden getrennt ausgewertet. [Waffenmitschnitt](/F:/WS2-Visible-Effect-Proof-20261205/Audible-Impact-Readback/V4-Hoerprobe/waffen/capture.wav) · [Zuordnung der 20 Signale](/F:/WS2-Visible-Effect-Proof-20261205/Audible-Impact-Readback/v4-weapon-latency-analysis.json) · [Rekordertest](/F:/WS2-Visible-Effect-Proof-20261205/Audible-Impact-Readback/recorder-smoke-20261205T172644557359Z/report.json) · [Sound-Prüfwarteschlange](/F:/WS2-Visible-Effect-Proof-20261205/Audible-Impact-Readback/V4-Hoerprobe-Warteschlange.log)

Die V4-Wasseraufnahme zeigt Leonidas’ durchgehenden Strahl von der Lanze zum Gegner. Vier gerenderte Animationsphasen belegen die simulierte Laufzeit von 0,179 Sekunden. Der gleichmäßig helle cyanfarbene Kern wirkt in dieser Ansicht noch wie ein Laser. Der neuere Hauptcheckout zeichnet die Wasserfront mit einem gedeckten Kern, abschnittsweise wandernden Lichtreflexen, mehr seitlichen Tropfen und zwei weichen Sprühkarten. Die aus dem Quellcode abgeleitete Obergrenze sinkt von 25 auf 23 Instanzen pro Standardstrahl. Der neue Look kommt in einen separaten Rendervergleich. [Erste Wasseraufnahme](/F:/WS2-Visible-Effect-Proof-20261205/wasser-thermal-v4/wasser-primaer/fx_waterjet.png) · [Geometrie- und Materialbeleg](/F:/WS2-Visible-Effect-Proof-20261205/Loeschwasser-Strahlprofil-20261205.json)

Der Vergleich des jüngsten Wasserstands ist in einer eigenen 310-Dateien-Kopie auf F: vorbereitet. Beide Ansichten laufen mit Leonidas, derselben Arena, 300 Panzertanks und identischen Auflösungsvorgaben. Der Prüfbericht verlangt mindestens 280 Gegner zum Zeitpunkt der Aufnahme und prüft tatsächliche Treffer. Die Zielkopie enthält außerdem einen auf fünf Oberflächen begrenzten UFO-Materiallauf. Er setzt Titan, Graphit, Kanzel, Pilot und Augen auf definierte beleuchtete Farben und prüft die separaten violetten Leuchtflächen. Ein portabler Aufruf erfasste genau die fünf gewünschten Oberflächen. Der gerenderte Nachweis ist eingereiht. [Wasservergleich](/F:/WS2-Visible-Effect-Proof-20261205/compare_primary_water.py) · [UFO-Materialprobe](/F:/WS2-Paketabnahme-Entwurf-20261205/UFO-Materialprobe.json) · [Warteschlange](/F:/WS2-Loeschwasser-UE59-Vergleich-20261205/Unreal-Warteschlange.log)

Der Vergleich am Warmen Damm unter Unreal 5.9 zeigt an der Thermalquelle unterscheidbare Gehäuseflächen, dunkle Spitzen und eine messingfarbene Leitung. Beide Durchläufe erfassten den ersten Angriff mit fünf Geysiren und 0,62 Sekunden Vorwarnung. Die gerenderten Warnbilder wurden gesichtet. Die Körperausschnitte und die koordinatengenauen Angriffstraces stehen im Prüfbericht. [Frühere Darstellung](/F:/WS2-Visible-Effect-Proof-20261205/wasser-thermal-v4/readback/legacy-warnung.png) · [Beleuchtete Thermalquelle](/F:/WS2-Visible-Effect-Proof-20261205/wasser-thermal-v4/readback/lit_slots-warnung.png) · [Prüfbericht](/F:/WS2-Visible-Effect-Proof-20261205/wasser-thermal-v4/readback/report.json)

Für die Atmosphäre sind die veröffentlichten Titelaufnahmen mit erkennbaren Wiesbadener Landmarken sowie einer sichtbaren Veränderung im Himmel und bei den Laserfunken belegt. Die Arena-Konfiguration setzt in allen sieben Arenen bewegliche Wände auf null. Der Kurpark verwendet zwei animierte Bäume und zwei Fontänen. Die Außenarenen verwenden drei schmale Wolkenbänder mit Wolkenschatten am Rand. Die Geometrieprüfung deckte 20.160 Positionen auf allen sieben Arenaabmessungen ab. Zwei gesichtete UE-5.9-Aufnahmen zeigen im Kurpark bei gleicher Kameraposition nach fünf und sieben Spielsekunden Veränderungen an den Brunnenbögen, an der Baumkrone und an der Wolkenschicht. Der Laufzeittrace meldet zwei Baumkronen, zwei Fontänen und drei Wolkenbänder. Das Poco war bei der letzten ADB-Abfrage nicht gelistet. [Kurpark-Prüfbericht mit Bildausschnitten](/F:/WS2-Visible-Effect-Proof-20261205/kurpark-atmosphaere-v4/readback/report.json)

Die lokale Windows-Firewall wurde mit der mitgelieferten Nur-Lese-Prüfung erneut abgeglichen. Der WLAN-Adapter verwendet das Profil „Öffentlich“. Für die Shipping-EXE unter C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Spielen/Windows sind UDP/TCP 7777 und UDP 7779 bereits passend freigegeben. Die vorhandene EXE dort ist ein anderer Binärstand als das veröffentlichte 0.5.2-Paket. Für den separaten entpackten 0.5.2-Pfad auf F: fehlen die drei erwarteten pfadgebundenen Regeln. Firewall, Netzwerkprofil und die vorhandene lokale Installation wurden beim Abgleich unverändert gelassen.

Die drei GitHub-Actions-Läufe der Geburtstagsedition wurden erneut abgefragt. Windows-Python-Tests und die Prüfung der veröffentlichten Archive stehen auf Erfolg. Der zusätzliche Windows-Paketlauf wartet weiter. Für das Repository ist kein eigener Runner registriert.

Die getrennte Entwicklungsprüfung umfasst eine lokale 3D-Vorschau mit Modell und Startwaffe, eine Waffengriff-Korrektur nach der Skelettauswertung, eine Wasserfront entlang der Mittelachse der Projektile und individuell gezogene Händlerangebote. Höhere Waffenstufen beginnen in Welle 4, 8 und 13. Ein voller Waffenbestand lässt Aufwertungen vorhandener Waffen zu. Im Händler gibt es Ausrüstung für Fähigkeitsrang und Abklingzeit. In der Wellenpause zeigt das HUD einen Wartehinweis, wenn die anderen Spieler noch wählen. In der separaten Entwicklungskopie bestanden 24 native Tests und ein erneuter Netzwerk-Zweiprozess-Test des Händler- und Lobbyablaufs. Die sichtbare Wasserwirkung in dichter Welle und die neue Darstellung auf dem Poco stehen zur Abnahme an.

Der jüngste Editor-Build ergänzte die explizite Zuordnung der vorhandenen Meshy-PBR-Materialien in der Auswahl und im Spiel. Das texturierte Leonidas-Modell und die Startwaffe an der rechten Hand sind im Windows-Lauf sichtbar (F:/WS2-nextcheck-preview-pbr-20261205/leonidas/frame.png). Einzelne helle Stellen an Helm und Waffe verlieren noch Zeichnung. Zwei Sylvia-Läufe erreichten ihre Zeitgrenze vor dem ersten gerenderten Bild. Für Sylvia, Sebastian und Ranger sowie für Android fehlen dadurch Sichtprüfungen der neuen Materialzuordnung.

Vor der letzten Materialänderung bestanden im gleichen F:-Entwicklungscheckout erneut alle 24 nativen Tests. Ein separater, gerenderter Lauf dokumentiert Leonidas’ Waffe nach der Skelettrig-Auswertung in 240 Frames am Handanker. Normaler Löschwassereffekt mit von null verschiedener Laufzeit und Deckungsspritzer wurden in diesem Lauf protokolliert. Eine Laufaufnahme mit gleichzeitigem Schuss und ein neuer Geräte-/Koop-Test der Waffengriff- und Wasseränderungen stehen aus. Belege liegen unter F:/WS2-nextcheck-automation-lights-items-20261205 und F:/WS2-nextcheck-grip-water-20261205.

Die optionale Kameravorschau mit -ws2camerapitch=82 lief bei 1.600 × 720 Pixeln. Die Figur wirkt auf dieser Aufnahme noch zu klein. Die veröffentlichte Ansicht verwendet weiter ihre etablierte Einstellung. Für Build und Asset-Import gilt AGENTS.md.

## Historischer Entwicklungsstand zwischen 0.5.0 und 0.5.2

- **Version.** Für die nächste Freigabe wurde Version 0.5.2 mit Android-Versionscode 10 vorbereitet. Das damalige lokale 0.5.1-Paketpaar unter `F:/WS2-0.5.1-Kandidat-20261205` wurde mit Unreal 5.8.3 gebaut und technisch abgeglichen. Der Beleg `paired-package-verification.json` bestätigt 20 gemeinsame Spieldateien und die APK-Signatur; das Signaturzertifikat entspricht 0.5.0. Ein physischer Android-Teiltest ist erfolgt; eine vollständige, gesteuerte LAN-Abnahme steht aus. Das ältere Paket enthält die inzwischen gemeldeten Koop- und Lobbyprobleme und nicht die nachfolgend beschriebenen Änderungen.
  Das Windows-ZIP hat SHA-256 `525e36978434993f22154c1b2834ad41b77dacf3623dd20a7abbb96abd2523d2`, die Android-APK `ad0638f44393e8c1e5814233511d81af4b379e9a97fe138f51cb9dc343ff5d7d`. Das aus dem ZIP entpackte Windows-Spiel zeigte das Titelmenü unter `Abnahme/titel/frame.png`; seine ausführbare Datei ist bytegleich mit dem gebauten Shipping-Stand.
  Die beiden für eine spätere Veröffentlichung benannten Dateien, ihre geprüften Prüfsummen und der deutsche Notizenentwurf liegen gesammelt unter `F:/WS2-0.5.1-Kandidat-20261205/Freigabevorbereitung`. Die Dateien sind noch nicht als 0.5.1-Release veröffentlicht.
- **Material am Wellenende.** Beim erfolgreichen Abschluss einer normalen Welle oder Bosswelle werden noch vorhandene Material-Pickups der gemeinsamen Materialkasse gutgeschrieben und dem nächsten verfügbaren Spieler zugeordnet. Bereits verfallene Pickups sind nicht mehr vorhanden. Wiederholtes Aufräumen vergibt weder Material noch Erfahrungspunkte oder Abschüsse ein zweites Mal. Ein normaler Reset verwendet weiterhin den allgemeinen Aufräumpfad.
  **Lokaler Entwurf nach dem Paketbau:** In `WS2Crowd.cpp`, `WS2Crowd.h` und `WS2WavePickupTest.cpp` wird zusätzlich eine begrenzte Vormerkung für während der Welle verfallenes Material vorbereitet. Dieser Stand wurde nach dem Neustart mit Unreal 5.8.3 für den Windows-Editor kompiliert; `WS2.Combat.WavePickup.Completion` und `WS2.Combat.WavePickup.Expiry` bestanden. Der Beleg liegt unter `F:/WS2-Pickup-Expiry-20261205/game.log`. Eine vollständige Spiel- und Paketprüfung steht aus; die Änderung ist nicht im vorhandenen 0.5.1-Paket enthalten.
- **Boden am Warmen Damm.** Eine CC0-Grastextur aus einer 4K-Quelle wurde für den Arenaboden verarbeitet und in Unreal importiert. Die Quelle und Lizenz stehen in `Art/Textures/Arena/Warmerdamm/Sources/QUELLE.md`.
  **Lokaler Neroberg-Kandidat:** Eine fugenfreie CC0-Natursteinquelle ergänzt den vorhandenen Plattenboden. Quelle, Lizenz und Hash stehen in `Art/Textures/Arena/OpenGround/Sources/QUELLE.md`; Generator und PNG sind reproduzierbar, die übrigen drei generierten Arenen unverändert. Der Kandidat wurde noch nicht in Unreal importiert oder im Spiel auf Kontrast und Performance geprüft und ist nicht Teil der 0.5.1-Pakete.
- **Mobiles HUD.** Die Statistikzeilen verwenden größere Schrift, eine breitere Karte und die eingestellte Schriftgröße. Die Gruppenliste erscheint erst ab zwei Spielern. In Windows-Vorschauen des mobilen Layouts bei nachgewiesenen 135 % Schriftgröße sind die Karten bei 1200 × 540 und 640 × 360 Pixeln lesbar und die Titel vollständig; Bilder und Logs liegen unter `F:/WS2-HUD-135-Final-20261205` und `F:/WS2-HUD-135-Schmal-20261205`. In der älteren 0.5.1-Aufnahme auf dem Poco überlagert der Android-Menüknopf bei 135 % noch die Statistikkarte und teilweise die Materialzeile (`F:/WS2-Poco-051-Abnahme-20261205/arena-135.png`). Im physischen 0.5.2-Test blieben Menüknopf und Statistik bei 135 % getrennt. „Spiel beenden“ funktionierte. [Menü auf dem Poco](/F:/WS2-Poco-052-Abnahme-20261205/19-spielmenue.png)
- **Titelknöpfe (historisch).** In 0.5.x trugen die vier Titelaktionen einen petrolblauen Meshy-Rahmen mit türkiser Kante; Slate setzte die Beschriftung unabhängig davon. Die damaligen Windows-Vorschauen des mobilen Layouts mit 135 % liegen für 1200 × 540 unter `F:/WS2-Meshy-Titel-Neu-20261205` und für 640 × 360 unter `F:/WS2-Meshy-Titel-Schmal-20261205`. Das reproduzierbare Quellmodell wurde beim Review am 16. Dezember 2026 zusammen mit den alten Titel-Platzhaltern entfernt; der aktuelle Stand nutzt die neuen Meshy-Titelgrafiken (siehe Review-Nachtrag zu 1.1.30).
- **Sprache.** Sichtbare Bezeichnungen für Statistik, Händler, LAN-Lobby und Waffen wurden weiter eingedeutscht. Technische Kennungen und Waffenwerte bleiben unverändert. Die Windows-Vorschau des mobilen HUDs mit „Schienenkanone“ bei 640 × 360 und 135 % liegt unter `F:/WS2-051-HUD-Schmal-20261205`. Die Darstellung längerer Namen auf Android muss noch geprüft werden. Der vollständige Windows-Titel bei 135 % ist unter `F:/WS2-051-Titel-Windows-20261205` festgehalten.
- **Prüfstand.** Der aktuelle Windows-Development-Editor wurde mit Unreal 5.8 gebaut. 16 native `WS2.`-Automationstests und 112 Python-Tests bestanden. Die veröffentlichten 0.5.0-Pakete enthalten die nachträglichen Änderungen noch nicht.

Die Windows-Shipping-Sonden unter `F:/WS2-UE59-Vergleich/Shipping-Pruefbelege` bestanden mit Unreal 5.9 für Löschwasser und Trefferzeichen, Spawnverhalten, UFO-Laser und Sylvias Darts. Dieses Paket wurde vor den oben genannten Änderungen gebaut. Das Poco wird nach dem Neustart wieder per ADB erkannt. Die Tests mit zwei physischen Windows-PCs, eine gesteuerte Android-Gastprüfung bei Windows-Host und die Android-Geräteprüfung der 5.9-Vorschau bleiben offen.

Die 0.5.1-APK ließ sich in einem isolierten Android-16-x86-Emulator mit ARM64-Übersetzung installieren und zeigte das Titelmenü mit Widmung und neuen Knöpfen (`F:/WS2-0.5.1-Android-Test/titel.png`). Beim folgenden Touch-Test reagierte der Emulator nicht mehr; sein QEMU-Prozess befand sich trotz Beendigungsversuchen noch im Beenden. Ein erfolgreicher Optionen-, Spiel- oder LAN-Test ist daraus nicht abzuleiten. Dabei fiel der freie Platz auf C: unter 4 GiB; vor weiteren Unreal-Builds die Laufwerke und den Prozess erneut prüfen.

Ein anschließend gestarteter 0.5.1-Windows-Shipping-Dichtelauf für Sylvias Darts erreichte vor seiner Zeitgrenze keine protokollierte Spielsitzung; sein Prozess befand sich beim Abbruch ebenfalls noch im Beenden. Der frühere 0.5.0-Dichtelauf und die 5.9-Sonden gelten weiterhin nur für ihre jeweiligen älteren Pakete. Ursache und Zusammenhang der hängenden Prozesse sind nicht nachgewiesen. Vor einer weiteren Laufzeitprüfung Ressourcenlage und Prozesszustand klären; ein geordneter Windows-Neustart kommt erst nach Sicherung laufender Arbeit in Betracht.

**Aktualisierung nach 13 Uhr:** Windows wurde um 12:47 Uhr neu gestartet; die beiden zuvor hängenden Prozesse sind nicht mehr vorhanden. Eine separat geöffnete Windows-Spielinstanz aus der 0.5.1-Freigabevorbereitung läuft und darf nicht beendet oder übernommen werden. Das Poco-Update auf die signierte 0.5.1-APK und die installierte Datei wurden geprüft; Titel, Optionen mit 135 % und Farbkorrektur waren sichtbar. Nach einem Tipp auf „Allein starten“ zeigte das Poco unerwartet die laufende Windows-LAN-Partie; die App wurde sofort beendet, ohne Händlerauswahl. Ursache und exakter Beitrittszeitpunkt sind ungeklärt, die gesicherten Einzelspielstände blieben bytegleich. Die Nutzerin bzw. der Nutzer wurde über den Vorfall informiert. Die Geräteprüfung pausiert; auf dem Poco ist die Schriftgröße noch 135 %, der Farbmodus Standard. Vor jedem Unreal-Test Prozesse, Projekt-Gate und freien Speicher erneut prüfen.

**Aktuelle Aufgaben und Quellstand:** Das vorhandene 0.5.1-Paket schließt eine globale Levelauswahl nach dem ersten Klick für alle, fasst mehrere erreichte Level zusammen und startet LAN-Runden sofort. Im neueren lokalen Quellstand sind kostenlose individuelle Charakterwert-Wahlen für jeden erreichten Level, ein anschließender persönlicher Händler mit gemeinsamer Kasse und eine Wartelobby mit bewusstem Host-Start ab zwei Spielern implementiert. Auch Nachzügler während des Händlers bekommen eigene Angebote. Animationsmischung, 4–5er-Wellengruppen, Zwölfer-Trefferbudget, facettierte Gegnerbruchstücke und ein weiter unten platzierter Android-Menüknopf sind ebenfalls vorbereitet. Keine dieser Änderungen ist Bestandteil des vorhandenen Paketpaars.

Der neuere Quellstand wurde nach Korrektur von Compilerfehlern mit Unreal 5.8.3 als Windows-Editor erfolgreich gebaut. Alle 22 `WS2.`-Automationstests bestanden, darunter `WS2.Network.Intermission.IndividualRewardsAndShop`, `WS2.Network.Lobby.StartEligibility`, `WS2.Combat.HeroAnimation.RunDuringAttack`, `WS2.Combat.Impact.TwelveDartVolley`, `WS2.Combat.Spawn.EstimatedView` und `WS2.Combat.WaveEntry.RimBeats`; frisches Log `F:/WS2-FinalSource-Automation-20261205/game.log`. Lokal bestanden außerdem 118 Python-Werkzeugtests. Visuelle Prüfung der Animation und Effekte, Leistungsprüfung und Cook-Nachweis des Cone-Meshes auf Windows und Poco sowie eine Windows–Android-LAN-Abnahme bleiben offen. Frühere Shop-Proofs verwenden teilweise noch die alte globale Angebotsstruktur; `-ws2statproof` ist ausdrücklich als inkompatibel gekennzeichnet und muss neu belegt werden.

**Isolierter Zweiprozess-Test:** Nach einem weiteren Editor-Build bestanden Lobby und Händler auf demselben Rechner über `127.0.0.1:27777`, mit deaktivierter LAN-Suche und getrennten Benutzerverzeichnissen. Der Test wies den Start des Hosts ohne Mitspieler und den Startversuch des Gastes ab. Danach startete der Host bei zwei Spielern; beide wählten über echte Controller-/Netzwerkaufrufe je zwei Stufenbelohnungen, kauften einzeln und meldeten sich getrennt fertig. Der Runner prüfte, dass der Testport ausschließlich dem eigenen Hostprozess gehört, bevor er den Gast verband. Bericht und Traces: `F:/WS2-KoopLobby-NetProof-20261205/report.json`. Die separat laufende Nutzerpartie blieb auf ihren Ports. Der Test verwendet NullRHI und Loopback, kein physisches LAN oder Android.

Nach Erweiterung um den tatsächlichen Kauf eines während des Händlers beigetretenen Spielers wurde der Editor erneut gebaut und der Integrationstest erneut bestanden (`F:/WS2-LateJoin-Automation-20261205/game.log`). Die vier gleichzeitig gemischten Vollkörper-Animationsspuren und zusätzlichen Staubkarten können die Android-Framerate belasten; eine Messung mit mehreren Spielern und dichter Welle ist notwendig. Die jüngste Spawnänderung ist ebenfalls kompiliert: Sie bevorzugt Kandidaten außerhalb geschätzter Sichtbereiche aller Spieler und behält einen sicheren Fallback; echte Gast-Kamerafrusten sind dem Server nicht bekannt, sichtbare Spawns bleiben möglich. Der Warnpfeil für eine gemischte Gruppe aus sichtbaren und außerhalb liegenden Gegnern ist noch zu prüfen.

## Geburtstagsedition 0.5.0

- **Oberfläche.** Titelmenü, Lobby, Optionen, Pause, Händler und Touch-Aktionen teilen die Blau-, Petrol- und Türkistöne. Die größere Schrift stammt aus Atkinson Hyperlegible Next. Die Optionen bieten vier Schriftgrößen bis 135 %, drei Lautstärken, Farbkorrektur, Kameraeffekte und neu belegbare Tastatur- und Gamepad-Aktionen.
- **Titelbild.** Über Wiesbaden fliegen UFOs. Links bleiben Neroberg, Russische Kapelle und Nerobergbahn zu sehen. Leonidas, Sylvia und Sebastian stehen im Vordergrund. Unten links steht Version 0.5.0 über dem animierten Geburtstagslaufband.
- **Figuren.** Leonidas, Sylvia, Sebastian und Ranger verwenden Meshy-Modelle mit 2K-PBR-Texturen. Blender reduzierte jedes Modell von 110.000 auf 11.800 Dreiecke und kombinierte Meshy-Laufanimationen mit eigenen Posen für Leerlauf, Angriff und Ausweichen. Die vier Modelle und Rigs nutzten 140 Credits. Mit dem früheren Wegweiser wurden für 0.5.0 insgesamt 164 Credits verbraucht. Der nachträglich erstellte Titelknopf benötigte weitere 15 Credits; damit sind 179 von 2.000 Projektcredits dokumentiert.
- **Arenen und Kampf.** Die ersten beiden Wellen enthalten je einen UFO-Aufklärer. Gegner kommen mit Vorwarnung von mehreren Flanken. Der Löschwasserstrahl ist durchgehend gestaltet, Sylvias zwölf Darts haben 1,5 s Nachladezeit und treffen bei der Ultimativfähigkeit gemeinsam als Bullseye. Draußen ziehen Wolken durch, im Kurpark bewegen sich ausgewählte Kronen und die Brunnenfontänen.
- **Texturauswahl.** Auflösung, Materialkarten und Lizenzangaben für Boden, Gelände und Mauerwerk stehen in [Docs/Arena-Texturauswahl.md](Docs/Arena-Texturauswahl.md). Das Rechercheergebnis ist für die nächste Arenaüberarbeitung dokumentiert.

Die Geburtstagsedition wurde am 5. Dezember 2026 um 09:23 Uhr MEZ auf GitHub veröffentlicht. Die deutschen Release-Notizen enthalten direkte Downloads und Screenshots von Titelmenü und vier Arenen. Die Blender-Ansicht zeigt die vier Meshy-Figuren aus der Nähe. [Öffentlicher Release v0.5.0](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.5.0)

### Paketnachweis und Geräteprüfung

Die signierte Android-APK und das Windows-ZIP wurden aus demselben Stand mit Unreal Engine 5.8.3 gebaut. Das Prüfskript hat die 24 Einträge des Windows-Laufzeitpakets und 19 gemeinsame Spieldateien geprüft. Für die Dateien und Prüfbelege gilt lokal `F:/WiesbadenSurvivors2-Geburtstagsedition-0.5.0-Release`.

| Paket | SHA-256 |
| --- | --- |
| Windows x64 | `b4085ad021fa1a37bb323a80ba586c4273109c36d6d89f3523966f7efb9a5d23` |
| Android ARM64 | `d142fde36b0e54b228de04cacf8463317aea0452ba32d27ca4bde71e4c119959` |

Die APK auf dem physischen Poco F7 Pro hat denselben SHA-256-Wert wie die Release-Datei. Geprüft wurden der Start, die Titel- und Lobbyansicht, 135 % Schriftgröße und die Auswahl der Grün-Sehschwäche-Korrektur. Alle drei Lautstärke-Prozentwerte blieben vollständig sichtbar.

Der Windows-Gast fand den Poco-Host automatisch im WLAN. Beide spielten im Kurpark bis Welle 4 und Level 7. Der Gast empfing replizierte Gegner und Projektile und beendete sich regulär. Auf dem Poco blieb die Runde bei geöffnetem Spielmenü aktiv. Der Spieler gelangte durch drei Händlerpausen und konnte das Spiel über das Menü beenden. Belege liegen unter `LAN/suche/` und `Poco-F7-Pro/`. Dazu bestanden im veröffentlichten Stand 112 Python- und 15 Unreal-Tests.

Der Dichtelauf des Windows-Shipping-Builds dokumentiert normale Treffer bei 297, Blocks bei 294 und kritische Treffer bei 289 aktiven Gegnern. Leonidas' Waffengriff sitzt am Handknochen. Sylvias Ultimativfähigkeit zeigte zwölf fliegende Darts und zwölf Bullseye-Treffer bei 304 Gegnern. Der reguläre Spawn-Test erfasste 56 vorangekündigte Eintritte aus vier Richtungen. Der UFO-Test protokollierte 42 Warnungen und 38 abgefeuerte Laser. Die Läufe endeten mit Rückgabecode 0. Die Bilder und Ereignisse liegen unter `I:/WS2-0.5.0-Shipping-Pruefbelege`.

Für den Zwei-PC-Test fehlt ein zweiter physischer Windows-PC. Beim Hosting unter Windows kann `LAN_Setup.ps1` die Regeln einmal pro festem Spielpfad für das lokale Subnetz einrichten. Im Testnetz ist das Windows-Profil „Öffentlich“ aktiv. Der mitgelieferte Parameter `-PublicLan` begrenzt die Freigabe auf den gewählten Adapter und die lokale Adresse.

Zwei Instanzen aus dem veröffentlichten Windows-ZIP bestanden den Test auf demselben PC über dessen WLAN-Adresse. Der Host lauschte auf den Spiel- und Suchports. Der Gast trat per IP bei. Bewegung in beide Richtungen, gemeinsame Wellen und Level-Ups sowie beide regulären Exits wurden erfasst. Der Bericht liegt unter `LAN/Windows-zwei-Prozesse.json`.

Der auf GitHub gehostete Workflow hat die öffentliche Windows-ZIP und Android-APK heruntergeladen und beide SHA-256-Prüfsummen und Archivstrukturen bestätigt. [Bestandener Actions-Lauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47498883820)

Am Entwicklungscommit `64448ca` wurde derselbe Downloadprüfworkflow erneut für den veröffentlichten Tag v0.5.0 gestartet und bestand. Er prüft die veröffentlichten 0.5.0-Dateien, nicht die 0.5.1-Pakete. [Actions-Lauf auf dem neuen Commit](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47512567991)

Für Pushes auf `master`, Pull Requests und manuelle Starts führt `.github/workflows/python-tests.yml` die Werkzeugtests auf einem GitHub-gehosteten Windows-Rechner aus. Der erste Lauf deckte versteckte Abhängigkeiten von einem lokalen Spielpaket und einem Windows-Kurzpfad auf. Nach deren Korrektur bestand der [Lauf für Commit `7b1b5d1`](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47515260827) mit 112 Tests. Dieser Workflow benötigt keinen Unreal-Runner und prüft keinen Engine-Build.

Der Windows-Buildjob steht in der Warteschlange. Er braucht einen registrierten Windows-Runner mit dem Label `unreal-5.8`. Zum Prüftermin hatte dieses Repository keinen selbstgehosteten Runner. [Unreal-Windows-Buildjob](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47498338436)

## Frühere Geburtstagsfassung 0.4.0

Die Fassung für Windows x64 und Android ARM64 wird wie freigegeben mit Unreal Engine 5.8.3 gebaut. Das Android-Paket behält die Paket-ID `de.wiesbadensurvivors.ws2` und verwendet Versionscode 7. Das Titelmenü zeigt die Widmung „gewidmet Sylvia Majewski aka SAM84, zum Geburtstag 05.Dezember 2026“ als Laufband. Der vollständige Satz ist für Bildschirmleseprogramme hinterlegt. In der kleinen Darstellung bleibt der untere Rand für das Laufband reserviert.

Der Titelhintergrund `Content/Data/BirthdaySkyline.jpg` zeigt Wiesbaden als Comic-Panorama vom Rhein aus. Links stehen Neroberg, Russische Kapelle mit fünf goldenen Kuppeln und Nerobergbahn. Rechts davon folgen Marktkirche, Kurhaus und die Spiegelungen im Rhein. Laser mit Funkenimpulsen laufen hinter der Navigation. Auf Android sind die Titel-Schaltflächen 74 statt 52 Slate-Einheiten hoch. Das Menü passt sich der verfügbaren Fläche an.

Die deutschen Release-Notizen mit beiden direkten Downloads und der Bildergalerie liegen in `Docs/Release/v0.4.0/NOTIZEN.md`. `.github/workflows/release-downloads.yml` lädt beide veröffentlichten Dateien von GitHub herunter und prüft SHA-256 und Archivstruktur. Der Windows-Build in GitHub Actions verwendet weiterhin den Unreal-Runner mit dem Label `unreal-5.8`. Am 5. Dezember war für das Repository kein selbstgehosteter Runner registriert.

Der vorangegangene 0.4.0-Kandidat mit gezeichneter Silhouette bestätigte die automatische LAN-Suche vom Windows-Gast zum Poco F7 Pro im WLAN. Beide Figuren erreichten in Welle 1 Level 3, mit replizierten Gegnern und Projektilen. Die Verbindung zwischen zwei physischen Windows-PCs bleibt offen. Der finale Comic-Kandidat ergänzt die Hintergrundgrafik und verwendet dieselbe Spiel- und LAN-Logik.

## Lokales Testpaketpaar 0.3.4

Die Pakete liegen in `C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-0.3.4-LAN-Test`. Windows ist als `WiesbadenSurvivors2-0.3.4-Windows-x64.zip` mit 24 geprüften Laufzeitdateien vorhanden. Android liegt als `Android/WiesbadenSurvivors2-Android-arm64.apk` mit Versionscode 6 vor. Die neue Fassung enthält den Boden am Warmen Damm, die beiden Boss-Zerfälle mit abgestuften Staub- und Funkenfarben, die Kameraänderung beim Bossabschuss und das zuletzt geprüfte mobile HUD.

Beide Shipping-Builds stammen aus demselben Stand aus 550 Konfigurations-, Content- und Quelldateien. Alle 14 aus den Paketen extrahierten Spieldateien stimmen bytegenau mit der Quelle überein. Das Android-APK behält seine Paket-ID und das Signaturzertifikat der Version 0.3.3. Der Windows-Pakettest zeigte Studio-Logo, Titelmenü und Optionen und endete über Beenden regulär. Die dichte Solo-Probe bestätigte Sylvias zwölf Einzelwürfe, 1,5 s Nachladen und den Bullseye mit zwölf Darts bei 301 aktiven Gegnern. Belege liegen neben den Paketen unter `paired-package-verification.json` und `Pruefbelege/`.

Im lokalen Windows-Koop bestanden der normale Lauf und der verlängerte Dichtelauf mit zwei Spielprozessen und einem Loopback-Proxy. Der Proxy simulierte 40 ms Verzögerung je Richtung bei 2 % eingestelltem Paketverlust. Der Gast sah im Dichtelauf mindestens 250 gleichzeitig replizierte Gegner. Elf zuvor verfolgte Gegner wurden entfernt und erschienen anschließend in keinem weiteren Frame. Im kurzen Dichtelauf war bis zum Gast-Exit kein Ende eines beobachteten Gegners erfasst worden. Die Abnahme verwendet daher den 32-s-Gastlauf. Beide positiv geprüften Rollen beendeten sich regulär.

Die erneute Solo-Trefferprobe mit Leonidas verwendete den Shipping-Stand 0.3.4. Alle 21 Dateien des Windows-Spielordners waren bytegleich mit ihren ZIP-Einträgen. Im synthetischen Dichtelauf erreichten beide Auflösungen 300 Gegner. Die Aufnahmen in 1280 × 720 zeigen den normalen Treffer bei 298, den kritischen bei 274 und den Block bei 287 aktiven Gegnern. In 960 × 540 waren es 298, 250 und 292. Die drei Formen sind in beiden Auflösungen im Bild und im Trace belegt. Beide Läufe endeten regulär. Die Tonspur war für diese Grafikprüfung deaktiviert. Beleg `Build/ws2-034-dense-hits-20261205/hit-feedback-verification.json`.

Der Windows-ZIP enthält die vorhandenen LAN-Hilfsskripte. Die Freigabe auf einem Windows-PC ist an den festen Pfad der tatsächlichen Spiel-EXE gebunden. Die Abnahme zwischen zwei physischen Windows-PCs steht weiter aus.

Der Direktbeitritt über WLAN bestand mit dem physischen Poco F7 Pro unter Android 16 als Host und dem Windows-Shipping-Build als Gast. Das signierte APK 0.3.4 mit Versionscode 6 stimmt bytegenau mit dem auf dem Poco installierten APK überein. Studio-Intro, Titel, Optionen und Lobby waren sichtbar. Beide Figuren spielten im Kurpark gemeinsam von Welle 1, Level 3 bis Welle 2, Level 5. Windows empfing replizierte Gegner und bis zu 22 Projektile. Auf dem Poco wurden Bewegung per Touch und die Auslösung des Löschstrahls beobachtet. Nach dem Verlassen trat Windows der weiterlaufenden Partie in Welle 3, Level 6 wieder bei. Der lange Waffenname bricht auf dem Gerät mitten im Wort um. Die LAN-Suche und Windows als Host mit dem Poco als Gast sind auf diesem Paketpaar noch offen. Belege im Codex-Arbeitsordner unter `work/ws2_poco_034_20261205/physical-lan-verification.json`.

## Trefferzeichen auf kleinen Bildflächen

Im aktuellen Entwicklungsstand wächst der normale Trefferstrich unterhalb von 720 Pixeln Bildhöhe. Die Darstellung verwendet die vergrößerte Fläche schon bei der Abstandsprüfung zu anderen Zeichen und zur Angriffswarnung. Der Skalierungsfaktor ist auf 1,45 begrenzt.

Der Vergleich am Warmen Damm verwendete je 300 Panzer und dieselben Gegnerpositionen bei Tick 30 und 180. In 960 × 540 stieg die sichtbare helle Fläche des Strichs von 21 auf 39 und von 24 auf 49 Pixel. Strich, Blockbalken, Krit-Kreuz und gegnerische Warnung waren in beiden Aufnahmen getrennt. In 1280 × 720 ergab der Vergleich für alle drei Zeichen dieselben protokollierten Positionen und Abmessungen sowie unverändert 43 und 48 helle Pixel für den Strich. Die Aufnahmen und `candidate-comparison.json` liegen unter `Build/compact-hit-feedback-20261205/`.

Der Code wurde mit Unreal Engine 5.8.3 als Windows-Development-Editor kompiliert und liegt in beiden 5.9-Profilen. Die Paketprüfung oben beschreibt den Stand des vorhandenen 0.3.4-Paketpaars.

Das mobile HUD zeigt den Waffennamen jetzt einzeilig neben dem Symbol. Der Balken für Ausweichen steht unter Name und Status. Die Windows-Vorschau des mobilen Layouts zeigt Leonidas' „Löschwasserstrahl“ in 1280 × 576, Sylvias „Dartpfeile“ in 960 × 432 und das „Scharfschützengewehr“ in 640 × 360 jeweils vollständig. Die Arenavorschau erreichte dabei rund 300 Gegner. Die Aufnahmen liegen unter `Build/mobile-hud-fit-20261205/`. Eine erneute Prüfung mit einem aus diesem Stand gebauten APK auf dem Poco steht aus.

## Titel- und Spielmusik

„Steel and Nerve“ läuft ab dem Studio-Intro und im Titelmenü in Schleife. Im Arenarun beginnt „Laser Like Tie Fighter“. Nach Ende des Stücks folgt die längere Fassung aus `Laser Like Tie Fighter (1).mp3`. Die Fassungen wechseln sich bis zum Ende des Runs ab.

Die drei Quellen wurden als Stereo mit 48 kHz auf rund −16 LUFS eingepegelt und als streambare Unreal-SoundWaves unter `Content/Art/Audio/Music/` importiert. Die Arena-Musik liegt im Shop 5 dB und in der Pause 9 dB leiser. Während einer Bosswarnung senkt der Spielmix die Musik um mindestens 7,5 dB ab. Der vorhandene Musikschalter gilt für Titel und Arena.

`Tools/import_user_music.py` importiert die vorbereiteten WAV-Dateien aus `WS2_MUSIC_WAV_DIR`. Für den Export aus den MP3s wurde nur die Tonspur übernommen. Die Pegelkorrektur beträgt in Wiedergabereihenfolge +0,33 dB, −1,32 dB und −1,17 dB. Die Ein- und Ausblendungen im WAV dauern 40 und 200 ms. Die Assets liegen im für Windows und Android vorgesehenen Cook-Verzeichnis `Art`. Beide lokalen 5.9-Profile enthalten bytegleiche Kopien des Musik- und HUD-Stands. Das vorhandene Testpaketpaar 0.3.4 wurde vor dieser Änderung gebaut.

Im WASAPI-Mitschnitt des Windows-Development-Builds wurden alle drei Aufnahmen wiedererkannt. Der Spielmix wechselte nach 240,495 s in die zweite Arena-Fassung. Die mittlere Absenkung im Bosswarnungsfenster betrug 7,47 dB. Die stummgeschaltete Probe blieb unter −90 dBFS. Beleg `Build/user-music-mix-20261205/verification.json`.

## Unreal Engine 5.9 Preview

- Der Quellstand der Geburtstagsedition liegt als isoliertes Paar unter `F:/WS2-UE59-Vergleich/AVBOIT` und `F:/WS2-UE59-Vergleich/Standard`. Der Dateivergleich prüfte je 881 Dateien, bevor die Editor- und Laufzeitprüfung begann. Die Installation unter `F:/Epic-Unreal/UE_5.9` enthält die Epic-Komponenten für Windows x64 und Android ARM64 aus Build 60738873. Alle 253.706 Installationsdateien wurden mit dem lokalen Epic-Manifest abgeglichen. Der Android-Werkzeugcheck bestand mit NDK r27c, Android SDK 36 und JDK 21. [Epic-Installationsdokumentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine)
- Beide Profile verwenden DirectX 12 mit SM6. Der einzige Konfigurationsunterschied ist `r.OIT.Method` in `Config/Windows/WindowsEngine.ini`. Die älteren Projektkopien unter `work/ws2_ue59_20261205/` dokumentieren den früheren Vergleichsstand. [Epic-Ankündigung zu Preview 2](https://forums.unrealengine.com/t/preview-2-unreal-engine-5-9-preview/2852840)
- AVBOIT zielt auf überlappende halbtransparente Bodenzonen, Staub und Abschusspartikel. Betroffen sind unter anderem die Materialien aus `Tools/import_arena_zone_overlays.py`, `Tools/import_enemy_defeat_fx.py` und `Tools/build_boss_collapse_dust.py`. Android behält die mobile Transparenzsortierung. [Epic-Dokumentation zu AVBOIT](https://dev.epicgames.com/documentation/unreal-engine/adaptive-voxelbased-order-independent-transparency-in-unreal-engine)
- Die frühere Launcher-Installation auf C: war unvollständig und hätte in der gewählten Konfiguration 126.086.454.155 Byte benötigt. Für die schlankere Installation auf F: sind die Windows-x64- und Android-ARM64-Komponenten aus dem Epic-Manifest gewählt.
- Windows- und Android-Buildskripte prüfen bei numerischer `EngineAssociation` die tatsächliche Haupt- und Nebenversion in `Engine/Build/Build.version`. Eine unvollständige Installation und ein explizit angegebener 5.8-Pfad wurden aus der 5.9-Kopie jeweils abgewiesen. Beleg für die Dateiprüfung `Build/enemy-motion-20261205/ue59-staging-verification.json`.

### Geprüfter Platzbedarf

Der Epic BuildPatchTool-Abgleich für den Build `5.9.0-60738873` ergibt für den Kerneditor mit Windows x64 33,91 GiB und mit Android ARM64 44,02 GiB an Dateiinhalt. Der direkte Download für beide Ziele umfasst 14,97 GiB. Bei einer schrittweisen Installation kann Android laut Manifest mit einem Download von 2,16 GiB zum Kerneditor ergänzt werden. Der Kerneditor enthält die Windows-Buildwerkzeuge und Unreal Insights. Die Android-Komponente liefert die nativen Android-Binärdateien.

Der USB-Datenbereich `I:` hat 58,59 GiB frei und verteilt Dateien in 128-KiB-Einheiten. Damit würden der Kerneditor rund 59,75 GiB und beide Zielplattformen rund 72,05 GiB belegen. Auf einem NTFS-Ziel mit 4-KiB-Einheiten liegt die Dateibelegung für Windows und Android bei rund 44,59 GiB vor Dateisystemmetadaten, Installationszwischenständen und Build-Caches. Die optionale Einbindung einer virtuellen Festplatte erfordert Windows-Administratorrechte. Auf C: sind nach der transparenten NTFS-Komprimierung von zwölf erzeugten Dateien rund 4,20 GiB frei. Ihre SHA-256-Prüfsummen stimmen vor und nach der Komprimierung überein. Ein separates NTFS-Ziel mit rund 60 GiB freiem Platz bietet Raum für die schlanke Installation und ihre Build-Daten. Belege `Build/ue59-install-20261205/engine-install-capacity.json` und `Build/ue59-install-20261205/preview-workspace-compression.json`. [Epic-Installationsoptionen](https://dev.epicgames.com/documentation/unreal-engine/install-unreal-engine) · [Microsoft zu virtuellen Festplatten](https://learn.microsoft.com/en-us/windows/win32/api/virtdisk/nf-virtdisk-attachvirtualdisk)

Die Profile lassen sich aus einem aktuellen Checkout neu erzeugen. Das Ziel muss ein neuer Ordner außerhalb des Checkouts sein.

```powershell
python -B Tools/stage_ue59_preview.py --out ../WS2-UE59-AVBOIT --renderer avboit
python -B Tools/stage_ue59_preview.py --out ../WS2-UE59-Standard --renderer standard
```

### Reproduzierbarer Transparenzvergleich

Der manuelle Workflow `.github/workflows/ue59-transparency-preview.yml` baut einen Development-Editor und prüft beide Transparenzmodi mit demselben Build und Grafikadapter. Er führt die native `WS2.`-Suite aus, liest D3D12 mit SM6 und die tatsächlichen Rendererwerte aus dem Laufzeitprotokoll und nimmt beide Szenen in 1280 × 720 auf. Am Warmen Damm muss Sylvias Bullseye mit zwölf Darts bei mindestens 300 Gegnern erscheinen. In der Innenstadt müssen Kurhaus und Marktturm mit ihren Trümmern im Bild erscheinen. Die Aufnahmen, GPU-Traces, CSV-Exporte und `comparison.json` landen im Actions-Artefakt.

Für jeden Szenenlauf verknüpft der Auswerter die Ereignisse aus Unreal Insights mit den GPU-Warteschlangen und den als GPU markierten Timern. Er zählt Ereignisse mit positiver Dauer und meldet Anzahl, Median und Maximum je Pass und Warteschlange in `gpu-pass-evidence.json`. Das Standardprofil braucht einen gemessenen Transluzenzpass und darf keinen gemessenen AVBOIT-Pass enthalten. Das AVBOIT-Profil braucht einen gemessenen AVBOIT-Pass. Die Bildpaare dienen anschließend der Sichtprüfung. [Unreal Insights CSV-Export](https://dev.epicgames.com/community/learning/knowledge-base/lwx6/unreal-engine-unreal-insights-automated-trace-analysis-and-csv-export)

Für den lokalen Lauf nach vollständiger 5.9-Installation aus dem Quellprojekt zuerst die AVBOIT-Kopie wie oben erzeugen. Das Skript wechselt `r.OIT.Method` für die beiden Starts über `-dpcvars` und protokolliert den effektiven Wert.

```powershell
python -B "F:/WS2-UE59-Vergleich/AVBOIT/Tools/release_build.py" --version UE59Preview --step editor --ue-root "F:/Epic-Unreal/UE_5.9"
python -B Tools/run_ue59_comparison.py --project "F:/WS2-UE59-Vergleich/AVBOIT/WiesbadenSurvivors2.uproject" --out "F:/WS2-UE59-Vergleich/Abnahme-Neu" --ue-root "F:/Epic-Unreal/UE_5.9"
```

Der Workflow braucht einen registrierten Windows-x64-Runner mit den Labels `unreal-5.9` und `gpu`, Zugriff auf eine D3D12-SM6-GPU und Unreal Insights. Bei abweichendem Installationspfad setzt die Repository-Variable `UE59_ROOT` den Enginepfad. GitHub zeigt den manuellen Start an, sobald die Workflowdatei im Standardbranch liegt. Die bisherige Windows-Veröffentlichung bleibt ein eigener Job. [Manueller Start in GitHub Actions](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow)

Die lokale Referenz unter 5.8.3/D3D12 SM6 lieferte 15 bestandene Unreal-Tests, Bullseye bei 304 Gegnern und beide Bossaufnahmen. Die erneute Auswertung der Originaltraces zählte 1.739 Standard-Transluzenzereignisse am Warmen Damm und 3.974 in der Innenstadt auf `GPU0-Graphics0`. Belege `Build/ue59-runner-20261205/local-verification.json` und `Build/ue59-gpu-pass-20261205/reference-verification.json`.

Der Vergleich unter 5.9 Preview 2 bestand auf der NVIDIA GeForce RTX 5070 Laptop GPU. Der Development-Editor kompilierte nach der Typkorrektur im Projektil-Trace und die 15 Unreal-Tests bestanden. Beide Renderprofile zeichneten den Bullseye, den Zerfall des Kurhauses und den Zerfall des Marktturms auf. Auf `GPU0-Graphics0` lagen 4.656 AVBOIT-Ereignisse am Warmen Damm und 9.082 in der Innenstadt vor. Der Median lag auf dieser Warteschlange in beiden Szenen bei 0,023 ms. Auf `GPU0-Compute0` lagen die AVBOIT-Mediane bei 0,713 ms und 0,608 ms. Auf der Grafik-Warteschlange lag der Median der gesamten Transluzenz am Warmen Damm bei 0,084 ms mit AVBOIT und 0,030 ms im Standardprofil. In der Innenstadt waren es 0,092 ms und 0,030 ms. Bilder, Timer und Einstellungen stehen unter `F:/WS2-UE59-Vergleich/Abnahme`.

### Windows- und Android-Testpakete

Im manuellen 5.9-Workflow baut die Option `build_test_packages` nach dem Grafikvergleich ein Windows-x64-ZIP und ein signiertes Android-ARM64-APK aus derselben Vorschaukopie. Der zusätzliche Lauf benötigt die 5.9-Android-Komponente, das Android-SDK und -NDK in den von Unreal erwarteten Versionen sowie JDK 21. Das Actions-Artefakt enthält beide Pakete, die Prüfsummen, den Stand der Baueingaben und den Prüfbericht.

```powershell
python -B "F:/WS2-UE59-Vergleich/AVBOIT/Tools/package_lan_pair.py" --check --out "F:/WS2-UE59-Vergleich/Paket-Preflight" --ue-root "F:/Epic-Unreal/UE_5.9"
python -B "F:/WS2-UE59-Vergleich/AVBOIT/Tools/package_lan_pair.py" --out "F:/WS2-UE59-Vergleich/Pakete" --ue-root "F:/Epic-Unreal/UE_5.9"
```

Der Paketprüfer verifiziert die Laufzeitdateien im ZIP, beide Versionsangaben, die APK-Signatur, ARM64 und die Android-LAN-Berechtigungen. Er extrahiert die Spieldaten aus den gekochten Paketen und vergleicht sie bytegenau mit `Content/Data`. Der Modus `--verify-windows-zip` mit `--verify-android-apk` prüfte das vorhandene Paar 0.3.4 unter 5.8.3 erfolgreich mit 24 Windows-Laufzeitdateien und 14 gemeinsamen Spieldateien. Der Bericht liegt im Codex-Arbeitsordner unter `work/ws2_ue59_pair_20261205/verify-034/paired-package-verification.json`. Der lokale 5.9-Paketvorlauf hat die Build-Werkzeuge erfolgreich geprüft.

Das 5.9-Testpaar unter `F:/WS2-UE59-Vergleich/Windows-Android-Pakete` besteht aus dem Windows-x64-ZIP und einer signierten ARM64-APK. Der Paketprüfer bestätigte 24 Windows-Laufzeitdateien und 19 gemeinsame Spieldateien. Der Windows-Shipping-Build zeigte zwölf Bullseye-Treffer bei 302 Gegnern und endete regulär. Der Beleg liegt unter `F:/WS2-UE59-Vergleich/Shipping-Pruefbelege/darts`. Für die Android-Geräteprüfung der Vorschau und den Zwei-PC-Test fehlen die Geräte.

## Entwicklungsvorschau 0.3.3 unter Unreal Engine 5.8.3

- Der Gast rendert Gegner zwischen bestätigten Serverpositionen und interpoliert ihre Ausrichtung. Im lokalen Windows-Koop wurden 18 Gegner über ihre Lebens-ID verfolgt. Zwölf endeten im geprüften Ausschnitt und keiner davon erschien erneut. Das 95. Perzentil der Bewegung pro Bild lag bei 0,97 cm gegenüber 7,32 cm für dieselben Bilder mit gehaltenen Serverpositionen.
- Im dichten lokalen Koop mit simulierten 40 ms Verzögerung je Richtung und 2 % eingestelltem Paketverlust bestätigte der Gast bis zu 300 Gegner. Die größten gemessenen Positionsschritte lagen bei 18,02 cm gegenüber 48,93 cm für dieselben Bilder mit gehaltenen Serverpositionen. Host und Gast beendeten beide LAN-Läufe regulär.
- Rheinufer, Forschungslabor, Neroberg und Schlachthof verwenden eigene Stein-, Metall- und Lampenvarianten. Der Materialvergleich bestätigte in allen vier Arenen dieselbe freie Mitte, dieselbe erste Gegnerzusammensetzung und dieselben ersten Spawnpositionen. Die Varianten greifen auch bei importierten LOD-Materialslots.
- Sylvias Bullseye zeigte bei beiden Auflösungen einen Einschlag mit zwölf Darts. Der Schriftzug blieb frei von Spielermarkierung und Trefferring. Die Aufnahmen entstanden bei 303 Gegnern in 1280 × 720 und bei 302 Gegnern in 640 × 360. Beleg `Build/enemy-motion-20261205/bullseye.json`.
- Der Windows-Shipping-Build bestand 15 native Unreal-Tests. Das ZIP mit 24 Laufzeitdateien ist gegen die getestete Staging-Fassung geprüft. Die Berichte und Prüfsummen liegen unter `Build/enemy-motion-20261205/`.
- Das Android-Shipping-Paket für ARM64 hat Version 0.3.3 und Versionscode 5. Signatur, eingebettete Spieldaten und die Android-Berechtigungen für LAN und Multicast wurden geprüft. 14 Dateien unter `Content/Data` stimmen zwischen dem Android-APK, dem Windows-PAK und der Quelle bytegenau überein. Belege `Build/enemy-motion-20261205/android-package.json` und `Build/enemy-motion-20261205/paired-data-verification.json`.
- Das exakte ARM64-APK ließ sich im Android-36-Emulator mit ARM64-Übersetzung installieren. Beim Start mit Lavapipe konnte Unreal kein Vulkan-Gerät auswählen. Beim zweiten Lauf mit der NVIDIA-GPU des Hosts beendete sich die App während der Initialisierung mit `EXIT_SELF`. Beide Läufe endeten vor dem Titelmenü. Belege `Build/enemy-motion-20261205/android-emulator-vulkan-dialog.png` und `Build/enemy-motion-20261205/android-emulator-hostgpu-exit.txt`.
- Das neuere 0.3.3-APK im Ordner `WiesbadenSurvivors2-Android-0.3.3-StudioLogo` zeigt Sebbo’s chaotiKKK Gamestudio bereits im nativen Android-Ladebildschirm. Der Unreal-Android-Build übernimmt das vorhandene Studiobild und blendet den Überspringen-Hinweis bis zum Spielintro aus. Der native Start wurde im Emulator mit 2400 × 1080 und 1280 × 720 aufgenommen. Die fünf gekochten Spielcontainer und die ARM64-Spielbibliothek stimmen bytegenau mit der ersten 0.3.3-APK überein. Nach dem Ladebild trat im Emulator erneut der Vulkan-Fehler auf. Prüfsumme, Ressourcenprüfung und Aufnahmen liegen als `android-studio-logo-*` unter `Build/enemy-motion-20261205/`.
- Der native x86-64-Diagnosebuild reproduzierte den Android-Abbruch nach dem Laden von `L_Arena` und dem lokalen Login. `AWS2PlayerController::BeginPlay` rief für eine Diagnosezeile `FPlatformProcess::ExecutablePath` auf, das auf Android mit einem fatalen Fehler endet. Der Controller berechnet die Zeile nur bei aktivierter Paketspur und verwendet auf Android den implementierten Programmnamen. Die Korrektur wurde für Windows Editor, Android ARM64 Shipping und Android x86-64 Development kompiliert. Das signierte Ersatz-APK liegt im Ordner `WiesbadenSurvivors2-Android-0.3.3-StartupFix`. Die fünf gekochten Spielcontainer sind identisch zur Logo-Fassung. Im korrigierten ARM64-Lauf reagierte der Emulator nach dem Ladebild auch auf einfache ADB-Befehle nicht mehr. Die Verifikation bis zum Titel und der Windows–Android-Beitritt stehen aus. Belege `Build/enemy-motion-20261205/android-startup-before-fix.log`, `android-startup-fix-package.json` und `android-startup-fix-content.json`.
- Die Gegenprobe mit dem korrigierten **nativen x86-64-Development-Build** lud `L_Arena`, erzeugte den lokalen Spieler und schloss `FEngineLoop::Init` ab. Der Lauf protokollierte anschließend 116 Spielbilder. Der Host wurde danach neu gestartet, bevor ein Bild des Titelmenüs und der LAN-Beitritt erfasst werden konnten. Belege `Build/enemy-motion-20261205/android-startup-after-fix-x64.log` und `android-startup-x64-development-package.json`.
- Die Gegenprobe mit Software-Vulkan und `-AllowSoftwareRendering` verband den Android-x86-64-Gast mit dem Windows-Shipping-Host über `10.0.2.2:7777` im Emulator. Windows protokollierte Sylvia im zweiten Slot. Android empfing zwei Spieler, Gegner, Projektile und den gemeinsamen Fortschritt von Welle 3, Level 6 bis Welle 5, Level 9. Die aktivierte Android-Paketspur schrieb den Startheader mit dem Programmnamen. Die erste Aufnahme zeigte einen Darstellungsfehler im Android-Ladebildschirm. Der alte Hintergrund meldete durch seine untere Abdeckung internen Abstand, sodass Android das Spiel auf 1280 × 88 Pixel begrenzte. Belege `Build/enemy-motion-20261205/android-crossplay-client-x64.log`, `android-crossplay-windows-host.log` und `android-crossplay-package-trace.log`.
- Die Korrektur des Ladebildschirms zeichnet die Abdeckung als Ebene ohne Innenabstand. Der neue x86-64-Diagnosebuild protokollierte und zeigte Titelmenü, Optionen und das Koop-Spiel in 1280 × 720. Der Windows-Host nahm Sylvia erneut als zweiten Spieler auf. Auf dem Android-Gast stieg der gemeinsame Stand von Welle 4, Level 7 bis Welle 5, Level 9. Projektile und der Windows-Spieler waren auf Android sichtbar. Der Test lief auf einem PC mit einem Android-Emulator. Bericht und Aufnahmen liegen als `android-full-viewport-*` unter `Build/enemy-motion-20261205/`.
- Die ARM64-Vorstufe 0.3.3 mit korrigiertem Ladebildschirm liegt in `C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Android-0.3.3-FullViewport`. AAPT bestätigte den Ladebildschirm ohne Innenabstand. Die korrigierte native Bibliothek und die fünf Spielcontainer entsprechen bytegenau dem ARM64-Startfix. Belege `Build/enemy-motion-20261205/android-full-viewport-arm64-package.json` und `android-full-viewport-arm64-apk.json`.
- Das Android-HUD gibt der Waffenzeile einen kleineren Sprite und Platz für den vollständigen Namen. Rechts stehen aktive Gegner und Höchststand in getrennten Zeilen. Der mittlere Wellenblock zeigt während der Welle die Zeit und während des Einkaufs den Händlerstatus. Die Aufnahmen am Warmen Damm zeigen Sylvias `Dartpfeile` und beide Gegnerzahlen bei 304 aktiven Gegnern in 1280 × 720 und bei 302 in 960 × 540. Der kompakte Lauf erreichte laut Engine-Protokoll 306 aktive Gegner. Belege `Build/enemy-motion-20261205/android-mobile-hud-visual.json` und `android-mobile-hud-dense-*`. Die Laufzeitaufnahmen stammen aus dem x86-64-Diagnosebuild mit Software-Vulkan.
- Das aktuelle signierte ARM64-APK für den Geräteversuch liegt in `C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Android-0.3.3-LesbaresHUD`. Es enthält das angepasste HUD sowie die bisherigen Start- und Bildschirmkorrekturen. Die fünf Spielcontainer entsprechen bytegenau der FullViewport-Fassung. Belege `Build/enemy-motion-20261205/android-mobile-hud-arm64-package.json` und `android-mobile-hud-arm64-apk.json`.

### Boden am Warmen Damm

Die neue Textur trennt Rasen, Kies und Sandstein mit eigenen Strukturen. Der Kies ist in den Laufspuren verdichtet, die Wegränder gehen unregelmäßig in den Rasen über, und die Terrassen haben einzeln getönte Platten mit abgesetzten Fugen. Das bestehende Material liest weiterhin eine 2048 × 1024 große Farbtextur. Die Form der Wege und der freie Innenraum folgen dem bestehenden Arenalayout.

Der direkte Vorher-Nachher-Vergleich im Windows-Entwicklungsmodus unter UE 5.8.3 bestätigt denselben Arena-Digest `2963a409`, vier freie Einläufe und dieselben ersten fünf Spawnpositionen. Die dichte Probe zeigt Sylvias Bullseye mit zwölf Darts bei 303 aktiven Gegnern in 1280 × 720. Die Belege liegen unter `Build/warmerdamm-ground-20261205/` als `park-before.png`, `park-after.png`, `park-bullseye.png` und `verification.json`. Beide 5.9-Profile enthalten dieselbe neue Texturdatei. Die bestehenden 0.3.3-Pakete enthalten den vorherigen Bodenstand.

Die nächste Fassung ergänzt die Kieswege um segmentierte Sandsteinkanten mit schmalem Kontaktschatten. Sie backt warmes Streulicht unter den sieben vorhandenen Randlaternen in dieselbe Farbtextur. Die Oberflächenmitte lag im Bildvergleich im Mittel bei einer Abweichung von weniger als einem halben RGB-Tonwert pro Kanal. Beide Läufe nutzten die Standardwelle und protokollierten denselben Arena-Digest, vier freie Einläufe und dieselben fünf ersten Spawnpositionen. In der dichten Szene sind Sylvias Bullseye und seine zwölf Darts bei 302 aktiven Gegnern belegt. Der Unreal-Import aktualisierte die Farbtextur. Die SHA-256 des Materials ist vor und nach dem Import identisch. Belege `Build/warmerdamm-lantern-light-20261205/verification.json` und die dortigen Aufnahmen. Beide 5.9-Profile enthalten die Fassung. Der Windows-Test verwendete den Entwicklungs-Editor 5.8.3.

### Boss-Zerfälle in der Innenstadt

Der Kurhaus-Koloss wirft sandfarbenen Staub und helle kurze Funken. Beim Marktturm breitet sich eine kühlere Staubwolke aus, begleitet von längeren orangefarbenen Funken und stahlfarbenen Splittern. Beide verwenden das vorhandene transparente Staubmaterial und bringen die Wolke während des Zerfalls sichtbar über die Silhouette hinaus. Bei der Aufnahme zeichneten beide Bosse je 13 Trümmerstücke, 16 Funken und neun Staubwolken.

Der Windows-Entwicklungsbuild mit Unreal 5.8.3 und DX12 SM6 bestand 15 native Tests. Die Solo-Aufnahmen wurden bei jeweils rund 0,13 s nach dem Treffer verglichen. Im lokalen Koop bestätigten Host und Gast für beide Bosse denselben Effektursprung, dieselbe Ereignis-ID und jeweils eine Sound-Auslösung. In der Host-Aufnahme liegt der Kurhaus-Zerfall am oberen Bildschirmrand und wird teilweise vom Wellen-HUD verdeckt. Die 5.9-Vorschaukopien enthalten die Änderungen. Der Transparenz-Prüflauf verlangt jetzt auch sichtbare Trümmer-, Funken- und Staubinstanzen in den Bossaufnahmen. Die aktuellen Prüfungen stammen aus dem Entwicklungsbuild. Belege liegen unter `Build/boss-presentation-20261205/` als `boss-vergleich.png`, `solo-verification.json` und `coop-verification.json`.

### Kamera am Ende eines Bosskampfs

Die Kamera berücksichtigt beim Verfolgen eines Bosses die Position der eigenen Figur und die obere HUD-Zone. Sie verfolgt den gemeldeten Abschussort bis zum Ende des Zerfalls weiter und geht fließend in die Spielerführung über. Passt das Paar auf einer Achse außerhalb der vorgesehenen Kameragrenzen, greift dort die normale Spielerführung. Die Einstellung für Kameraeffekte steuert weiterhin die Trefferimpulse.

Im wiederholten lokalen Koop mit zwei Windows-Prozessen lag der Kurhaus-Zerfall beim Host in 1280 × 720 bei Y = 224,6 Pixeln. Die Referenzaufnahme lag bei Y = 97,3 Pixeln und überlappte das Wellen-HUD. In 960 × 540 lag der Zerfall bei Y = 165,8 Pixeln. Host und Gast zeigten in beiden Auflösungen die eigene Figur und je beide Boss-Zerfälle im Bild. Beim 720p-Lauf waren die Kameraeffekte ausgeschaltet, beim 540p-Lauf reduziert. Die Belege liegen unter `Build/boss-framing-20261205/` als `kurhaus-kamera-vergleich.png` und `framing-verification.json`. Beide lokalen UE-5.9-Kopien enthalten die Kameraänderung. Der Laufzeitnachweis stammt aus dem Windows-Entwicklungsbuild mit UE 5.8.3.

### LAN-Test mit physischen Geräten

Zwei getrennte Windows-PCs mit demselben Paket verbinden und Host sowie Gast im selben privaten LAN starten. Für die Abnahme von Windows und Android gilt das oben dokumentierte Paar 0.3.4. Der physische Direktbeitritt mit Android als Host ist geprüft. Offen sind die Gegenrichtung und die LAN-Suche. Die breite lokale LAN-Testsuite erreichte ihre Socket-Tests in diesem Lauf wegen fehlender Administratorrechte für die Wiederherstellung eines Netzwerkadapters nicht.

### GitHub Actions

`Tools/check_release_workflow.py` meldete `RELEASE_WORKFLOW_PREFLIGHT_OK`. Der Release-Job für `v0.3.0` ist weiterhin in der Warteschlange. Die Runner-API meldete null registrierte Runner. Der bestehende Job braucht `self-hosted, windows, x64, unreal-5.8`. Für einen 5.9-Lauf braucht es eine vollständige 5.9-Installation auf dem Runner und eine dazu passende Workflow-Konfiguration. [GitHub-Actions-Lauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47450824947)

## Entwicklungsvorschau 0.3.2

- Alle sieben Arenen haben eine offene Kampfmitte und vier je 320 cm breite Einlaufachsen. Gebäude, Deckung, Gift und Tempofelder liegen am Rand. Die bisher beweglichen Pflanztröge am Warmen Damm stehen jetzt fest. Der Wegweiser und der Musikpavillon bleiben Teil der Arena.
- Rheinufer, Forschungslabor, Neroberg und Schlachthof verwenden neue, eigene Bodentexturen. Die Quellbilder lassen sich mit `python -B Art/scripts/gen_open_arena_ground.py` reproduzieren. `Tools/import_open_arena_ground.py` importiert und prüft die vier Materialien und Texturen im Unreal-Editor.
- In regulären Zeitwellen rücken Gegner in Gruppen über wechselnde Einlaufachsen an. Markierungen zeigen die geplanten Positionen 0,64 s vor dem Eintreffen. Liegt die ganze Gruppe außerhalb der Kamera, erscheint ein Richtungspfeil. Der Host prüft den Abstand zu den Spielern unmittelbar vor dem Spawn und setzt unsichere Ankünfte neu an.
- Im entpackten Windows-Paket starteten die ersten Gruppen in **7 von 7** Arenen. In jeder Arena bestätigte die Messung die freie Mitte, alle vier Einlaufachsen, eine geladene Bodenoberfläche und null bewegliche Sperren. Beleg `Build/open-arena-20261205/arena-report.json`.
- Am Warmen Damm erreichte Welle 1 solo und im lokalen Koop **21 von 21** geplante Spawns. Host und Gast zeichneten neun Warnungen mit denselben IDs und Serverzeiten. In 17 Fällen fand der Spawn mit zwei stehenden Spielern statt. Beide Prozesse beendeten sich regulär und meldeten denselben Arena-Digest `2963a409`. Beleg `Build/open-arena-20261205/wave-report.json`.
- Die isolierte reguläre Welle 8 setzte im Forschungslabor und am Rheinufer jeweils **71 von 71** geplanten Gegnern ein. Sieben blockierte Warnpositionen im Labor und drei am Rheinufer wurden vor dem Eintreffen verworfen und die zugehörigen Gegner neu eingeplant. Beleg `Build/open-arena-20261205/late-wave-report.json`.
- Der Bullseye-Schriftzug weicht bei Platzmangel neben den Trefferring aus. Im entpackten Windows-Paket blieb er bei 1280 × 720 und 640 × 360 vollständig sichtbar und frei von Spielermarkierung und Trefferring. Beide Aufnahmen entstanden bei 301 gleichzeitig aktiven Gegnern. Beleg `Build/open-arena-20261205/bullseye-report.json`.
- Der LAN-Gast interpoliert die sichtbare Flugbahn eigener und verbündeter Projektile zwischen bestätigten Serverständen. Die Trefferwertung liegt beim Host. Im lokalen Windows-Koop bewegten sich Darts in 4.667 gemessenen Bildpaaren weiter, während sich ihre zuletzt empfangene Position zwischen den beiden Bildern nicht änderte. Der Host bestätigte den Bullseye-Einschlag mit zwölf Darts einmalig und beide Prozesse beendeten sich regulär. Beleg `Build/open-arena-20261205/dart-lan-report.json`.
- Das Windows-ZIP enthält 24 Laufzeitdateien. Das passende APK für ARM64 meldet Version 0.3.2 und Versionscode 4. Signatur und eingebettete Spieldaten sind geprüft. Die Abnahme mit zwei physischen Windows-PCs sowie mit Windows und einem Android-Gerät steht aus. Belege `Build/open-arena-20261205/WiesbadenSurvivors2-0.3.2-OpenArenaPreview.sha256` und `android-package.json`.
- Die native Suite besteht 13 von 13 Unreal-Tests. Die Python-Suiten für LAN, Assets und Release bestehen 100 von 100 Tests. Beleg `Build/open-arena-20261205/unreal-native-suite.log`.
- Der lokale GitHub-Actions-Preflight meldet `RELEASE_WORKFLOW_PREFLIGHT_OK`. Das Repository hatte am 5. Dezember 2026 null registrierte Runner. Der Build für den veröffentlichten Tag `v0.3.0` wartet auf einen Runner mit `self-hosted, windows, x64, unreal-5.8`. [GitHub-Actions-Lauf](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/47450824947)

## Kurzfassung

- Die feste Windows-Installation zeigt beim Start das vorhandene Logo von Sebbo’s chaotiKKK Gamestudio und öffnet anschließend das Titelmenü. Ein echter Solo-Spielstand wurde im Händler gespeichert und nach einem Neustart ab Welle 2 geladen.
- Der Kurpark hat einen neu modellierten Sandsteinplatz mit Kieswegen, Pflanztrögen, Brunnen, Pavillons und Zaun. Der Windows-Vergleich wurde bei gleicher Gegnerzahl und unverändertem Kollisionslayout aufgenommen. Waffenpartikel und Abschüsse verwenden neue Atlanten und zusätzliche räumliche Trümmer.
- Der Release enthält den Wegweiser, das Trefferfeedback, die lokale Spielermarkierung, die Client-Kamera, die Gegner- und Geschossdarstellung, den animierten Panzer, den Warmen Damm mit Musikpavillon und Bodensignalen, das Beute- und Level-up-Feedback, die 16 Heldenfähigkeiten, Bosswarnungen, den Shop als Wellenpause, das Rundenergebnis mit Koop-Neustart, den Spawnrhythmus, den priorisierten Gefechtsmix sowie die Hindernisnavigation und angekündigten Nahkampfangriffe von Läufer und Schlurfer.
- Der Ausweichschritt auf Shift oder der linken Schultertaste hat einen eigenen HUD-Countdown und berücksichtigt Deckung.
- Die Brut trägt ein eigenes animiertes Blender-Modell mit niedriger Silhouette und gegabelten Zangen.
- Der Schütze hat ein eigenes animiertes Modell, eine feste Vorwarnbahn und Bolzen, die an Deckung stoppen.
- Trefferformen werden mit dunkler Kontur oberhalb der Gegnermenge gezeichnet. Ihre Bildschirmanker folgen der Perspektive der Arenakamera.
- Alle 15 unterschiedlichen Startwaffen haben ein eigenes in Unreal importiertes Modell und ein aus demselben Modell gerendertes HUD-Sprite. Jede Startwaffe hat einen eigenen Bewegungsverlauf. Projektilform, Flugspur und Effekte folgen der Waffenfamilie.
- Elf Startwaffen mit Fernangriffen haben modellbezogene Austrittspunkte. Die drei Nahkampfwaffen haben eigene Nachschwünge. Geblockte Waffentreffer zeigen kurze Abpraller.
- Hammer, Schraubenschlüssel, Nunchaku und Tesla lösen erst aus, wenn ein Gegner erreichbar ist. In der Reichweiten-Prüffassung hatten alle 84 beobachteten automatischen Startangriffe Kontakt.
- Dienstpistole, MP und Kettenkanone haben unterscheidbare Projektilformen im Flug. Die MP hat zwei getrennte blau-graue Teile, die Kettenkanone einen breiteren Kopf mit durchgehendem bernsteinfarbenem Schweif.
- Im Koop erreichen schwere Gefechtsimpulse beide lokalen Kameras. Ein Bossabschuss bekommt vor Shop oder Ergebnis einen kurzen Moment im Spielbild. Die Effektstärke lässt sich pro Rechner einstellen.
- Der Shop zeigt größere Angebotskarten mit getrennten Preisen und Fehlbeträgen. Nach dem Schließen sehen beide Koop-Spieler einen Countdown zur nächsten Welle mit derselben Server-Startzeit.
- Der Tag `v0.2.0` bleibt auf `60f0e43`. Windows und die Android-Vorschau für ARM64 und x86-64 verwenden den gemeinsamen Versionsstand `0.3.0`. [GitHub-Release v0.3.0](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v0.3.0)
- Die Abnahmen mit zwei physischen Windows-PCs sowie mit Windows und einem Android-Gerät stehen aus. Der GitHub-Workflow ist auf `master` aktiv und benötigt einen registrierten Windows-Runner.
- Die Innenstadt hat drei sichtbare Dachfamilien, einen dunklen Pflasterplatz und gezeichnete Bodensignale für Gift, Tempo und bewegliche Sperren.
- In der Innenstadt senken sich sichtbehindernde Dächer aus der jeweiligen Spielkamera ab und kehren danach zur ursprünglichen Höhe zurück. Der Gebäudegrundriss bleibt als Deckung sichtbar und wirksam.
- Die Innenstadt-Bosse haben eigene farbige Modelle, eine auf Host und Client gleiche Ausrichtung und einen sichtbaren Ladepuls.
- Bosse knicken beim Abschuss ein und sinken. Bruchstücke und ein unterbrochener Bodenring bleiben bis kurz vor Händler oder Ergebnis sichtbar.
- Bossabschüsse haben einen eigenen Stein- oder Bronzeklang. Der Einschlag startet mit der Animation und erhält Vorrang im Gefechtsmix.
- Bossabschüsse zahlen das im Katalog vorgesehene Material direkt in die gemeinsame Kasse. Der Solo-Prüflauf hat die regulären Wellen, Händlereinkäufe und den Endboss am Warmen Damm durchgehend gespielt.
- Erlittener Schaden erhält eine kurze lokale Richtungsanzeige. Bodengeschosse von Spuckern, Kreiseln und älteren Schützen werden durch Deckung aufgehalten.
- Der Spucker kündigt seine feste Bodenbahn an. Der Mörser zeigt den Einschlagkreis bereits vor dem Start der Granate. Host und Gast rendern beide Vorwarnungen aus gemeinsamen Serverkoordinaten und Zeiten.
- Spucker und Mörser tragen eigene Blender-Modelle mit Laufanimation. Der Spucker senkt vor dem Schuss den Kopf, der Mörser duckt sich vor dem Start. Beide federn beim Abschuss zurück.
- Das vollständige Windows-Paket heißt `0.2.0-CombatReadabilityPreview`. Das frisch gekochte und entpackt geprüfte ZIP enthält 24 Runtime-Dateien und hat 230.445.929 Byte. Die Datei `WiesbadenSurvivors2-0.2.0-CombatReadabilityPreview.zip.sha256` weist SHA-256 `f2aec93404b6211e81e5cf437ee7dbc5ea2f1c7da7feebfee1338cd2dc3c8f22` aus. Das Paket enthält die neuen Nahkampfkonturen, die Panzerausrichtung und den Direktbeitritt über die angegebene IPv4.
- Die Prüffassung für die Waffeneffekte verwendet eine gemeinsame Kameraprojektion. In der dichten Welle sinkt das 95. Perzentil der CPU-Zeit für diesen Abschnitt auf rund 0,022 ms. Alle drei Trefferzeichen und der lokale Koop bis Welle 3 wurden erneut bestätigt. Siehe CPU-Zeit für Waffeneffekte bei 300 Gegnern.
- Die Panzer tragen matte Stahlplatten, dunkle Kufen und kleine Kupferakzente. Ihre Wannen folgen mit eigener Drehgeschwindigkeit der Fahrtrichtung. Die Laufanimation dreht mit dem Modell.
- Am Warmen Damm stehen fünf Schutzdächer mit Steinsockeln und elf bernsteinfarbene Promenadenlaternen.
- Am Warmen Damm tragen beide beweglichen Sperren modellierte Pflanztröge mit einer Sandsteinkante entlang der Deckungsfläche.
- Fliegende Spielerprojektile stoppen an Deckung. Das automatische Zielen berücksichtigt die freie Trefferbahn. Funken und Wasserspritzer zeichnen den Deckungskontakt.
- Blaue Klammern und Verbindungen zeigen gegnerische Sanitäter und die geheilten Ziele. Solo, Host und Client wurden mit 300 Gegnern geprüft.
- Sanitäter haben ein eigenes Blender-Modell mit markantem Rückenkasten, Laufanimation und einer kurz sichtbaren Körperbewegung bei wirksamer Heilung.
- Das feinere Boss-Navigationsraster erfasst den engen Durchgang der beweglichen Innenstadt-Sperren. Der Marktturm hat ihn in einem lokalen Koop-Prüflauf mit regulären Boss-LP benutzt.
- In der früheren `0.2.0-WeaponAudioPreview` wurden alle 42 Startwaffen-Klangvarianten, acht Bosswarnungen im Gefecht mit 300 Gegnern und beide Startwaffen im lokalen Koop bestätigt. Die reguläre erste Welle endete mit 21/21 Spawns.

## Entwicklungsvorschau 0.3.1

- Sylvia startet mit Dartpfeilen. Ihre Primärwaffe wirft zwölf einzelne Pfeile und lädt danach 1,5 s nach. Das HUD zeigt Restbestand und Nachladefortschritt. Das Blender-Modell ist im Griff und als Flugprojektil sichtbar. Bei der Freigabe wählt Unreal eine von drei kurzen Wurfklangvarianten.
- Bullseye wirft unabhängig vom normalen Magazin zwölf Pfeile gleichzeitig auf ein Ziel. Die Fähigkeit hat 15 s Abklingzeit. Der Host erfasst die zwölf Treffer als einen gemeinsamen Schadensvorgang. Am Einschlag erscheinen Zielringe und `BULLSEYE`. Wenn ein Verbündeter das ursprüngliche Ziel vor dem Einschlag besiegt, kann die Salve beim nächsten erreichbaren Ziel landen.
- Der Solo-Lauf am Warmen Damm erreichte 306 Gegner in der Spitze. Er bestätigte 48 Einzelwürfe in vier vollständigen Magazinen, drei Nachladezyklen von rund 1,50 s und den Bullseye-Einschlag nach 0,28 s. Beim Einschlag waren 302 Gegner aktiv. Der lokale Koop-Lauf verwendete zwei Windows-Prozesse auf demselben Rechner. Gast-Sylvia löste die Fähigkeit aus, der Host wertete einmal zwölf Treffer und beide Ansichten zeichneten den Flug und den Einschlag. Belege `Build/sylvia-darts-20261205/solo-report.json` und `lan-report.json`.
- Neue Sylvia-Spielstände speichern Magazinstand und Nachladezeit. Ältere Sylvia-Spielstände mit Nunchaku als Startwaffe erhalten im ersten Slot den Dart auf derselben Waffenstufe. Greta und die übrigen Waffenslots behalten ihre Katalogzuordnung. Alle elf nativen WS2-Automationstests sind bestanden.
- Die Windows-Vorschau enthält ein geprüftes ZIP mit 24 Laufzeitdateien. Die passende Android-Vorschau für ARM64 meldet Version 0.3.1 und Versionscode 3. Signatur und eingebettete Spieldaten sind geprüft. Windows und Android zur Geräteabnahme mit demselben Stand verwenden. Belege `Build/sylvia-darts-20261205/WiesbadenSurvivors2-0.3.1-SylviaDartsPreview.sha256` und `android-package.json`.
- Gift und Tempo zeichnen strukturierte, transparente Bodenflächen. Rand und Symbol unterscheiden die beiden Bereiche. Der Windows-A/B-Vergleich erreichte am Warmen Damm, in der Innenstadt und im Kurpark je 300 Gegner. Die jeweiligen Geometrie-Digests stimmten zwischen den Darstellungen überein. Beleg `Build/sylvia-darts-20261205/zone-ab.json`.
- Ring- und Streuschusswarnungen zeigen bis zu drei Pfeile für aus dem Bildrand eintretende Bahnen. Die Randpfeile liegen oberhalb der HUD-Karten. Im Windows-Paket zeigte der Kurhaus-Koloss drei Randpfeile, danach lösten alle zwölf Schüsse bei unverändertem Ursprung und Winkel aus. Die Kontrollaufnahme mit sichtbarem Boss zeigte die regulären zwölf Warnstriche. Belege `Build/sylvia-darts-20261205/boss-ingress.json` und `boss-normal.json`.

## Relevante Commits

| Commit | Inhalt |
| --- | --- |
| `5726939` | Asset-Import für FBX, GLB und glTF, Maßeinheiten und LOD-Prüfungen |
| `7932e9c` | LAN-Reconnect, Host-Verlust und Adresswechsel |
| `b3bc155` | Release-Workflow, Build-Singletons und Zen-Cache-Planung |
| `9859205` | Dokumentation und ursprüngliche Übergabe |
| `ed53b65` | Spielstand, Grafik und Release-Vorbereitung für v0.3.0 |
| `63a04f2` | Eindeutige private C++-Symbole für den regulären Unity-Release-Build aus einem sauberen Git-Checkout |

## Verifizierte Belege

| Prüfung | Ergebnis | Beleg |
| --- | --- | --- |
| Release-Archive und Dokumentation, erneut geprüft | Staging 33 Dateien, Runtime-ZIP 24, Debug 3, Engine Extras 6. Manifeste und Hashes stimmen; Inline-Angaben gibt es derzeit keine. | `python Tools/package_windows_release.py --verify`, `--check-docs` |
| Release-CI-Preflight, erneut geprüft | `RELEASE_WORKFLOW_PREFLIGHT_OK` mit Action-Referenzen, PowerShell-Packagingprobe und Doku-Hashes | `python Tools/check_release_workflow.py` |
| Unit-Suiten, erneut geprüft | 100 Tests grün, einschließlich LAN-Tools, Asset-Pipeline und Release-Ablauf | `python -m unittest Tools.test_lan_tools Tools.test_asset_pipeline Tools.test_release_flow` |
| Lokale LAN-Session mit Late Join, 100-s-Soak, Prozessabbruch und Reconnect | `LAN SESSION PASS`, zwei Prozesse auf demselben PC, 190,8 s über die echte LAN-IPv4 | `Build/lan_final_normal.log` |
| Lokaler Host-Wechsel auf zweite IPv4 | `LAN HOST ADDRESS CHANGE PASS`, 165,0 s, 5/5 Wellen | `Build/lan_final_address.log` |
| Alias-, Lease-, Prozess- und Listener-Cleanup | Frühere Abbruch- und Phasen-Proofs bestanden | `Build/abort_proof.json`, `Build/phase_proofs.json`, `Build/chain_runs.log` |
| Früherer Cook für `0.2.0-LevelUpProof` | `RELEASE_BUILD_OK`, 210 s Singleton-Wartezeit, Zen-Override auf `Build/ue-cache/zen` | `Build/release_cook_verify.log` |
| Früheres Shipping-Paket `0.2.0-BossWarningsPreview` | Alle 24 Bossphasen und drei Abbruchfälle aus dem entpackten ZIP bestanden. | `Build/ws2_boss_warnings_shipping_matrix.trace` |
| Fortschrittsregression am Warmen Damm aus demselben Shipping-ZIP | 20/20 Wellen und 11/11 Prüfungen für Stufenaufstieg, Shops und Kataloge bestanden. Der beschleunigte Prüfmodus lief unverwundbar und ohne Bosse. | `Build/ws2_boss_warnings_progression_shipping_warmerdamm.json` |
| Früheres Shipping-Paket `0.2.0-ShopIntermissionPreview` | Regulärer Kauf und Überspringen im Solo. Im lokalen Koop ein Kauf mit korrekter Käuferzuordnung. | `Build/ws2_shop_shipping_buy.trace`, `Build/ws2_shop_shipping_skip.trace`, `Build/ws2_shop_shipping_lan_client.trace` |
| Fortschrittsregression im selben Shop-Paket | 20/20 Wellen und 11/11 Fortschritts- und Katalogprüfungen. Beschleunigter Prüfbetrieb mit Unverwundbarkeit und ohne Bosse. | `Build/ws2_shop_intermission_progression_shipping_warmerdamm.json` |
| Früheres Shipping-Paket `0.2.0-RunOutcomePreview` | Sechs Szenarien zur Wiederbelebung, zum Ergebnis und zum Neustart bestanden. | `Build/run-outcome/` |
| Fortschritt und Endgegner im selben Windows-Paket | 20/20 Wellen, 12/12 Prüfungen. Die Thermalquelle durchlief alle drei Phasen und wurde besiegt. Der beschleunigte Lauf verwendete Prüfunverwundbarkeit und 600 Boss-LP. | `Build/ws2_run_outcome_boss_long_shipping_warmerdamm.json` |
| Früheres Shipping-Paket `0.2.0-WaveCadencePreview` | Wellen 1, 8, 12 und 19 mit identischen Gegnerlisten je A/B-Paar. Im lokalen Koop passierten alle 71 Spawns der Welle 8 die Abstandskontrolle. | `Build/wave-cadence/windows-report.json`, `Build/wave-cadence/coop-report.json` |
| Beschleunigter Fortschritt im selben Windows-Paket | 20/20 Wellen und 11/11 Fortschritts- und Shopprüfungen. Prüfunverwundbarkeit aktiv, Boss aus. | `Build/ws2_wave_cadence_progression_shipping_warmerdamm.json` |
| Früheres Shipping-Paket `0.2.0-CombatMixPreview` | Prozessgebundener A/B-Mitschnitt, acht priorisierte Warnungen und drei Trefferklänge im dichten Gefecht. | `Build/combat-mix/windows-report.json` |
| Cook, Archiv und entpacktes Shipping-Paket `0.2.0-EnemyNavigationPreview` | Navigationsvergleich an Pavillon und beweglicher Hecke, drei Trefferformen bei 293 bis 299 Gegnern, Trefferklänge bei aktivem Audiogerät und lokaler Koop bis Welle 3. | `Build/enemy-navigation/`, `Build/ws2_enemy_nav_lan_host.trace`, `Build/ws2_enemy_nav_lan_client.trace` |
| Cook, Archiv und entpacktes Shipping-Paket `0.2.0-InfantryPreview` | Animationsphasen bei identischen Positionen, Trefferformen bei 296 bis 299 Gegnern und replizierte Blickrichtungen im lokalen Koop. | `Build/infantry/`, `Build/ws2_infantry_lan_host.trace`, `Build/ws2_infantry_lan_client.trace` |
| Früheres Shipping-Paket `0.2.0-MeleePreview` | Angriffszeiten, Treffer und Ausweichen, Betäubungsabbruch, Kollisionskorrektur, Warnungen bei 300 Gegnern, reguläre Welle 1 und lokaler Koop bis Welle 3. | `Build/melee/` |
| Früheres Shipping-Paket `0.2.0-EvadePreview2` | Sechs Fälle für Ausweichen, Deckung und Schaden. Normale und kritische Treffer sowie Blocks bei 289 bis 298 aktiven Gegnern. Reguläre Welle 1 mit 21/21 Spawns und verwundbarem Spieler. Client-Ausweichen und gemeinsamer Fortschritt bis Welle 3. | `Build/evade/` |
| Früheres Shipping-Paket `0.2.0-SwarmPreview` | Brut-Mesh und zwei Laufphasen bei identischen 300 Gegnerpositionen. Drei Trefferformen bei 291 bis 298 aktiven Gegnern. Reguläre Welle 1 mit 21/21 Spawns und neuem Brut-Modell. Lokal bis Welle 3 mit demselben Mesh auf Host und Client. | `Build/swarm/` |
| Früheres Shipping-Paket `0.2.0-ShooterPreview` | Fünf Schützenproben, sichtbare Schussbahn bei 297 Gegnern, drei Trefferformen sowie 36/36 Spawns in Welle 3. Replizierte Schussbahn auf Host und Client, beide bis Welle 3. | `Build/shooter/` |
| Cook, Archiv und entpacktes Shipping-Paket `0.2.0-ImpactPreview` | 97 bis 100 Prozent der neuen Markerfarbe hinter dem Testkörper sichtbar, ohne messbaren Versatz. Drei Trefferformen bei 288 bis 298 Gegnern, reguläre Welle 1 mit 21/21 Spawns und Koop bis Welle 3. | `Build/impact/` |
| Editor, Asset-Reload, Cook und entpacktes Shipping-Paket `0.2.0-ArmoryPreview` | 14/14 Startwaffen, 7 Projektilformen, 160/160 Waffenstufen, Trefferfeedback bei bis zu 298 aktiven Gegnern und Koop bis Welle 3. | `Build/armory/` |
| Editor und entpacktes Shipping-Paket `0.2.0-CombatFramePreview` | Waffenressourcen werden beim Arenaaufbau aufgelöst. Frame-CSV mit korrigierter Uhr, fünf Waffenfamilien, drei Trefferformen im dichten Gefecht, 21/21 W1-Spawns und lokaler Koop bis Welle 3. | `Build/frame-times/` |
| Editor und entpacktes Shipping-Paket `0.2.0-WeaponAudioPreview` | 42/42 aktuelle Varianten und 14/14 Legacy-Kontrollen im WASAPI-Mitschnitt. Bei 300 Gegnern acht hörbare Bosswarnungen mit 9 dB Absenkung der Gefechtsgruppe. Host und Client hörten beide Startwaffen bis Welle 3. Reguläre Welle 1 mit 21/21 Spawns. | `Build/weapon-audio/` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-StarterArsenalPreview` | 14/14 Startmodelle, elf Effektursprünge, sieben Projektilformen, 160/160 Waffenstufen, sichtbarer Nachschwung, Rückstoß und Blockabpraller. Die dichte Welle erreichte 300 Gegner. Der lokale Koop erreichte auf beiden Seiten Welle 3. | `Build/arsenal-feel/starter-arsenal-roster.json`, `starter-arsenal-emitter.json`, `starter-arsenal-weapon-matrix.json`, `starter-arsenal-buildcookrun.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-CameraControlsPreview` | Neun Eingabefälle je Bildformat in 1280 × 720, 1280 × 960 und 1260 × 540 bestanden. In allen drei Fällen lagen Spielfigur und Thermalquelle im sicheren Bildbereich. Die Trefferbildprüfung mit bis zu 300 Gegnern bestand. Der Host bestätigte im Kurpark einen vollständigen Ausweichschritt des Clients um 125 cm nach rechts. | `Build/camera-controls/native-input.json`, `dense.trace`, `coop-kurpark.json`, `buildcookrun.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-CoopImpactPreview` | Drei Kameraeinstellungen im lokalen Koop bis Welle 3, 300 Gegner im dichten Solo-Gefechtslauf und 21/21 Spawns in der regulären ersten Welle. | `Build/coop-impact/coop-camera.json`, `dense-check.json`, `standard-wave1.json`, `buildcookrun.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-ShopFlowPreview` | Nach dem Kurhaus-Koloss hatten Host und Client je drei übereinstimmende Karten, auch beim Lauf ohne Aufnahme-Flag. Die Bilder in 1280 × 720 und 1260 × 540 zeigen pro Auflösung dieselben Karten in beiden Ansichten. | `Build/shop-flow/boss-shop-720.json`, `boss-shop-wide.json`, `buildcookrun.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-InnenstadtPreview` | Im regulären A/B bei 1280 × 720 jeweils 3 aktive Gegner und 0,85 cm Abweichung der Kameraposition. Im dichten Lauf Peak 300 und drei bestätigte Trefferformen. Host und Client bauten dieselbe Innenstadt auf und zeichneten Welle 8 mit je 13 Gegnern. | `Build/innenstadt/visual-comparison.json`, `dense-hit-markers.json`, `coop-wave8.json`, `final-buildcookrun.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-BossEngagementPreview` | Welle 19 mit zwei lokalen Rollen zweimal bis zum Händler. Der durchgehende Koop-Prüflauf endete mit dem Marktturm-Sieg. Der isolierte Sprung in Welle 20 endete vor dem Sieg. Trefferfeedback bei bis zu 300 Gegnern. | `Build/boss-engagement/release-checks.json`, `release-buildcookrun.log`, `release-package-verify.log` |
| Cook und entpacktes Shipping-Paket `0.2.0-BossArtPreview` | A/B bei 1280 × 720, gleiche Boss-Ausrichtung auf beiden Koop-Rollen, Warnungen mit 12 und 20 Schüssen bis zur tatsächlichen Auslösung. Durchgehender Koop-Sieg in Welle 20 und dichte Trefferprobe bei Peak 300. | `Build/city-boss-art/visual/report.json`, `sequence/report.json`, `dense/report.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-HealerPreview` | Jeweils 300 aktive Gegner. Acht Gegner gewinnen zusammen 89 LP, maximal vier Verbindungen. Host und Client melden dieselben Weltpositionen. Trefferformen sind bei 299 Gegnern für normal und kritisch sowie bei 286 für geblockt sichtbar. | `Build/healer/solo/report.json`, `coop/report.json`, `hit-feedback/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-MarktturmPreview` | Die Automation reproduziert den alten Stillstand. Alle drei Fälle der Bossnavigation bestehen mit der Korrektur. Die Shipping-Prüfung misst 61,072 cm in 2,617 s in der Engstelle. Der lokale Koop endet mit dem Sieg in Welle 20. Die Trefferprüfung erreicht einen Höchststand von 300 Gegnern. | `Build/marktturm-routing/editor-red.log`, `editor-green.log`, `corridor/marktturm_corridor_report.json`, `sequence/report.json`, `hit-feedback/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-MedicArtPreview` | 300 Sanitäter an identischen Simulationspositionen im A/B-Vergleich. Zwei feste Laufphasen sind im Bild verschieden. Solo, Host und Client zeigen die Heilbewegung in einer gemischten Szene mit 300 Gegnern. Normal- und Krit-Treffer erscheinen bei 299 Gegnern, der Block bei 292. | `Build/medic-art/model/report.json`, `solo/report.json`, `coop/report.json`, `hit-feedback/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-CoverImpactPreview` | Fünf kontrollierte Schussfälle mit 300 Gegnern. Der durchschlagende Schuss trifft zwei Gegner und endet an Deckung. Solo, Host und Client zeigen gerichtete Funken und Wasserspritzer. Normal-, Krit- und Blockmarker bleiben in der dichten Welle sichtbar. Der beschleunigte lokale Koop-Lauf erreicht den Sieg in Welle 20. | `Build/cover-impact/editor-geometry.log`, `solo/report.json`, `coop/report.json`, `hit-feedback/report.json`, `sequence/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-BossDefeatPreview` | Beide Innenstadt-Bosse vor Händler bzw. Sieg in je zwei Koop-Ansichten aufgenommen. Solo-Probe mit ausgeschalteten Kameraeffekten. Dichte Trefferprobe am Warmen Damm bei Peak 300. | `Build/boss-defeat/final-coop/report.json`, `final-solo/report.json`, `final-hit-feedback/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-BossSoundPreview` | Zwei Bossklänge aus getrennten Windows-Audioaufnahmen von Host und Client erkannt. Händler nach Welle 19 und Sieg in Welle 20 bestätigt. Warmer Damm bei 300 Gegnern im Peak geprüft. | `Build/boss-sound/coop-audio/report.json`, `hit-feedback/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-CitySightlinePreview` | Zwei Koop-Läufe mit voller Dachhöhe und mit Dachabsenkung zeigen Marktturm aus beiden Kameras. Die Prüfsumme der Blockgeometrie stimmt überein. Bossklänge mit adaptivem Score und Peak 300 Gegner am Warmen Damm erneut geprüft. | `Build/city-sightlines/coop/report.json`, `coop-audio/report.json`, `hit-feedback/report.json`, `package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-BossRewardsPreview` | Kurhaus +60 und Marktturm +200 einmalig und auf beiden Koop-Seiten bestätigt. Vollständiger Solo-Lauf am Warmen Damm mit 19 regulären Händlerentscheidungen und Thermalquelle mit 9.500 LP. Dichte Trefferprobe mit bis zu 300 Gegnern. | `Build/boss-reward/final/coop-rerun/report.json`, `Build/boss-reward/final/campaign/report.json`, `Build/boss-reward/final/hit-feedback/report.json`, `Build/boss-reward/package-verify.log` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-IncomingDamagePreview` | Spucker-Schuss an Deckung und auf freier Bahn geprüft. Beide verwundbaren Ranger-Läufe erreichten Welle 11. Die Richtungsanzeige war beim tatsächlichen Treffer sichtbar. Die dichte Gefechtsprobe erreichte 300 Gegner. | `Build/incoming-damage/cover/report.json`, `control/verified-report.json`, `adaptive/verified-report.json`, `dense-rerun/report.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-RangedWarningsPreview` | 9 geprüfte Treffer- und Deckungsfälle. Host und Gast zeigen 14 gleiche Spuckerbahnen und 7 gleiche Mörserziele. Der verwundbare Ranger erreichte den Prüfpunkt zu Beginn von Welle 11. | `Build/ranged-warnings/verified/native/report.json`, `spitter/report.json`, `mortar/report.json`, `campaign/report.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-RangedEnemyArtPreview` | Neue Modelle und Schrittphasen in je einer 300er-Gegnergruppe geprüft. 9 Treffer- und Deckungsfälle bestanden. Beide lokalen Koop-Rollen zeichnen Ausholen und Rückstoß. | `Build/ranged-enemy-art/verified/visual/ranged_art_report.json`, `native/report.json`, `spitter/report.json`, `mortar/report.json`, `dense/report.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-ParkCoverPreview` | Beide fahrenden Pflanztröge in zwei Bewegungsphasen geprüft. Schüsse durch die Mitte treffen die Deckung, Schüsse neben der Kante kommen vorbei. Dichter Trefferfeedback-Test und lokaler Koop-Spätbeitritt bestanden. | `Build/park-moving-planter/verified/visual-retry/park_cover_inspection.json`, `dense/report.json`, `coop-report.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-ParkPromenadePreview` | Fünf neue Schutzdächer und elf Laternen. 17 identische Kollisionsblöcke und gleiche Ausstattung bei Host und Gast. Drei unterscheidbare Trefferformen im Gefecht mit bis zu 300 Gegnern. | `Build/park-promenade/verified/visual/promenade-report.json`, `promenade-online-art.json`, `dense/report.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-TankFieldArmorPreview` | Matte Panzerlackierung mit identischer Geometrie, geprüften Animationsphasen, dichtem Trefferfeedback und übereinstimmender Materialbindung im lokalen Koop. | `Build/tank-field-armor/verified/visual/tank-paint-report.json`, `dense/report.json`, `coop-tank-paint.json` |
| Editor, Cook und entpacktes Shipping-Paket `0.2.0-TankSteeringPreview` | 285 sichtbar projizierte Panzer in 16 Fahrtrichtungssektoren, weiterhin animierte Kufen und drei geprüfte Trefferformen in der gemischten 300er-Welle. 482 bestätigte Panzer-Snapshots im lokalen Koop. | `Build/tank-heading/verified/visual/tank-heading-report.json`, `dense/report.json`, `coop-tank-heading.json` |
| Frischer Editor-, Shipping- und Cook-Lauf `0.2.0-CombatReadabilityPreview` | 14 Startwaffen mit HUD-Bildern, sieben Projektilformen, dichter Trefferbildtest, Nahkampfvergleich und zwei lokale Koop-Prüfungen. | `Build/combat-readability-release/extracted-package.json` und die Prüfberichte im selben Ordner |

Die vorhandenen Logs belegen frühere Cook- und LAN-Läufe. Paketprüfung, Unit-Suiten und Workflow-Preflight wurden für diese Übergabe erneut ausgeführt.

## Zwei-PC-LAN-Abnahme

Der Host-Kandidat hat `192.168.1.100/24` per DHCP und Python 3.14.7. Zum Prüfzeitpunkt lauschte nichts auf TCP/UDP 7777 oder UDP 7779. Ein zweiter physischer Windows-PC für diese Abnahme ist noch nicht bestätigt. Die vorhandenen `Saved/WS2/two_*`-Berichte vom 27. November stammen aus einem Ein-PC-Lauf.

Die BossArtPreview lief in zwei lokalen Prozessen per Loopback. Beide Rollen bestätigten dieselben Modelle und Warnursprünge. Der durchgehende Lauf zeigte nach Welle 19 den Händler und endete mit dem Marktturm-Sieg. Belege `Build/city-boss-art/visual/report.json` und `sequence/sequence_inspection_report.json`.

Die frühere BossEngagementPreview wurde per Loopback auf einem Rechner getestet. Beide Welle-19-Läufe sahen dieselbe Radialwarnung und je drei Händlerkarten nach dem Abschuss. Ein durchgehender Prüflauf erreichte nach dem Händler auch den Marktturm-Sieg mit zwei Spielern und dem gleichen Abschussimpuls auf beiden Kameras. Beim isolierten Start in Welle 20 blieb der Marktturm während der Prüfdauer am Leben. Belege `Build/boss-engagement/coop/report.json`, `sequence/report.json` und `marktturm/report.json`.

Die frühere InnenstadtPreview zeichnete Welle 8 im lokalen Loopback-Koop auf beiden Seiten mit zwei Spielern und 13 aktiven Gegnern. Host und Client luden alle zwölf neuen Dächer und meldeten den Geometrie-Digest `726509ab`. Im separaten Welle-19-Koop-Lauf blieb der Kurhaus-Koloss während der Prüfdauer in Phase 1. Dieser Lauf belegt die Begegnung und Warnungen. Der Übergang in den Händler bleibt in dieser Paketfassung offen. Belege `Build/innenstadt/coop-wave8.json` und `boss-shop-retry.json`.

Die ShopFlowPreview zeigte nach dem Kurhaus-Koloss auf Host und Client dieselben drei Angebote. Der Test lief in zwei lokalen Prozessen und bestätigte die Karten auch beim normalen HUD-Lauf ohne Screenshot-Neuaufbau. Belege `Build/shop-flow/boss-shop-720.json` und `boss-shop-wide.json`.

Die CoopImpactPreview durchlief drei Loopback-Szenarien mit voller, reduzierter und ausgeschalteter Kamerabewegung auf dem Client. Beide Rollen erreichten darin jeweils Welle 3. Der Host und die Teilnehmer mit aktivierter Bewegung wendeten die Impulse anhand derselben Ereignis-ID und Weltposition an. Bei ausgeschalteten Kameraeffekten blieb die Clientkamera für beide Prüfereignisse ruhig. Die Spielgeschwindigkeit lag während der Kameraimpulse auf Host und Client bei `1.00`. Beleg `Build/coop-impact/coop-camera.json`.

Die CameraControlsPreview erreichte mit beiden Rollen im Kurpark und am Warmen Damm Welle 3 über Loopback. Im Kurpark schloss der Host den vom Client ausgelösten Ausweichschritt um 125 cm nach Bildschirmrechts ab. Am Warmen Damm erreichte dieselbe Eingabe den Host und wurde bei 0 cm freiem Weg abgelehnt. Belege `Build/camera-controls/coop-kurpark.json` und `coop-warmerdamm-blocked.json`.

Die StarterArsenalPreview erreichte im lokalen Loopback-Koop auf beiden Seiten Welle 3 und Level 5. Für Dienstpistole und Löschwasserstrahl zeichneten beide Prozesse alle vier Mündungsframes und ihr Projektil. Der Abgleich über die Serverzeit fand 45 gemeinsame Pistolenereignisse und 77 gemeinsame Wasserereignisse mit identischen gemeldeten 3D-Ursprüngen. Belege `Build/arsenal-feel/starter-arsenal-coop.json` und der ergänzende Auswertungsbericht im selben Verzeichnis.

In der früheren WeaponAudioPreview erreichten zwei Prozesse per Loopback Welle 3. Beide Mitschnitte enthalten Dienstpistole und Löschwasserstrahl, den beiden Startfiguren eindeutig zugeordnet. Belege `Build/weapon-audio/`. In der CombatFramePreview waren zusätzlich die Projektilformen und alle vier Frames beider Mündungseffekte auf beiden Seiten geprüft. In der früheren ImpactPreview bestätigten beide Rollen die Trefferprojektion und dieselbe Schussbahn. Dort durchliefen auch die Läuferwarnung und der Client-Ausweichschritt die Prüfpfade. Die UDP-Suche und der Direktbeitritt zwischen zwei physischen Geräten stehen vor Ort aus.

Die TankSteeringPreview bestand den Direktbeitritt mit zwei lokalen Windows-Prozessen über `127.0.0.1:28544`. Der vorbereitete Welle-5-Abschnitt protokollierte bis zu drei Panzer gleichzeitig und je sechs tatsächlich gezeichnete Richtungssektoren pro Rolle. Für 482 unterschiedliche Panzer-Snapshots stimmten die Signaturen aus quantisierten Positionen und übertragenen Winkelbytes überein. Die separat protokollierte Netzabnahme meldete auf beiden Rollen zwei Spieler, Welle 3, Level 5 und Exit 0. Belege `Build/tank-heading/verified/coop-tank-heading.json` und `coop-report.json`.

Aus der entpackten CombatReadabilityPreview verband sich der normale Client ohne automatische Suche zu `192.168.1.100:7777`. Der Host sah den Gast auf Slot 1 und der Client zeichnete die lokal gesteuerte Figur. Im getrennten Loopback-Prüflauf stimmten 456 unterschiedliche Panzer-Snapshots überein. Beide Pflanztröge lagen im gemeinsamen Windows-Zeitabgleich innerhalb der Toleranz. Belege `Build/combat-readability-release/direct-startup-retry/report.json`, `coop-report.json` und `coop/coop-tank-heading.json`.

### Netzwerk und Firewall

- Der feste Windows-Spielordner ist `C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Spielen`. Für weitere lokale Updates den tatsächlichen Shipping-EXE-Pfad unter seinem `Windows/WiesbadenSurvivors2/Binaries/Win64/` beibehalten, damit Windows die Freigabe weiter zuordnet. Solo und die Startansicht öffnen keine automatische LAN-Suche. **LAN SUCHEN** und der ausdrückliche Startschalter `-ws2discover=1` starten die Suche bei Bedarf.
- Am 4. Dezember um 23:27 Uhr wurde die einmalige Freigabe für diesen Shipping-Pfad mit `LAN_Setup.ps1 -PublicLan -LanIp 192.168.1.100` eingerichtet und durch `-CheckOnly` und `ActiveStore` bestätigt. Sie gilt für UDP 7777, TCP 7777 und UDP 7779, das Profil `Public`, die lokale IPv4 `192.168.1.100`, den Adapter `WLAN` und `LocalSubnet`. Die normale eingehende Standardaktion ist `Block` und `NotifyOnListen` ist weiterhin aktiv. Belege `Build/weapon-cover-audio-verified/firewall-check.log` und `firewall-active.json`.
- Der danach gestartete Zwei-Prozess-Lauf auf diesem PC meldete die Listener `192.168.1.100:7777` und `192.168.1.100:7779`. Der Client fand den Host per UDP-Suche und trat über seine WLAN-IP bei. Beide erreichten gemeinsam Welle 4 und Level 6. Nach dem Lauf waren weiterhin genau die drei eingerichteten Regeln für den Spielpfad aktiv. Der Solo-Audiovergleich hatte in der älteren EXE noch zwei automatische LAN-Suchen. Die neue EXE startete die Solo-Runde ohne LAN-Suche. Belege `Build/weapon-cover-audio-verified/wifi-discovery-coop.json`, `firewall-after-network.json` und die nativen Audio-Traces.
- Beide PCs benötigen Windows 10/11 mit DX12, dieselbe entpackte Runtime und erreichbare IPv4-Adressen im selben LAN/WLAN. Für den aktuellen Spielstand ist das `WiesbadenSurvivors2-0.2.0-CombatReadabilityPreview.zip`. Die ZIP-Prüfsumme identifiziert die Fassung, die Menüanzeige lautet `0.2.0`. Für die automatischen Rollen reichen Python und `Tools/run_packaged_mp_proof.py` zusätzlich zur Runtime.
- Das WLAN des Host-Kandidaten verwendet das Profil `Public`. Die drei benannten LAN-Regeln für TCP und UDP 7777 sowie UDP 7779 sind an die Shipping-EXE von `LevelUpProof` gebunden und gelten für `Private,Domain` und `LocalSubnet`. Die beiden zusätzlichen Regeln für `Private,Public` betreffen nur TCP und UDP 7777 am älteren Pfad `Acceptance-AudioFinal` und erlauben jede Quelladresse. Die Regeln am 28. November anhand der tatsächlich hinterlegten Programmpfade geprüft. Am 4. Dezember hatte die tatsächlich getestete Shipping-EXE unter `F:/WS2-build-8bca0768/WeaponAudioPreview-extracted` zwei aktive eingehende Freigaben im Profil `Public`, je eine für TCP und UDP. Beide erlauben sämtliche Ports und Quelladressen. Die Freigaben einer anderen Entpackung und die Erreichbarkeit vom zweiten PC sind separat zu prüfen.
- Beim Shipping-Pfad unter `F:/WS2-build-8bca0768/StarterArsenalPreview-extracted` meldete der aktive Firewallspeicher am 4. Dezember zwei eingeschaltete eingehende Blockregeln im Profil `Public`. Sie decken TCP und UDP für alle Ports und Quelladressen ab. Vor der Abnahme im vertrauenswürdigen LAN müssen die Regeln für den tatsächlich eingesetzten Pfad und das aktive Profil passen. Beleg `Build/arsenal-feel/firewall-local.json`.
- Für den geprüften Shipping-Pfad der CameraControlsPreview meldet der aktive Firewallspeicher beim WLAN-Host `192.168.1.100` das Profil `Public` mit eingehender Standardaktion `Block`. Für diesen Programmpfad lieferte die Abfrage keine eigenen Eingangsregeln. Beleg `Build/camera-controls/firewall-local.json`.
- Für den tatsächlich geprüften Shipping-Pfad der CoopImpactPreview meldete der aktive Firewallspeicher zwei eingehende Freigaben im Profil `Public`, je eine für TCP und UDP. Beide erlauben alle Ports und Quelladressen. Bei einer erneuten Entpackung ist der dann verwendete Programmpfad separat zu prüfen. Der Direktbeitritt und die UDP-Suche zwischen zwei PCs stehen aus. Beleg `Build/coop-impact/firewall-local.json`.
- Für den finalen Shipping-Pfad der ShopFlowPreview meldete der aktive Firewallspeicher im Profil `Public` zwei eingehende Blockregeln, je eine für TCP und UDP. Beide gelten für sämtliche Ports und Quelladressen. Vor dem Zwei-PC-Lauf die Regeln für den eingesetzten Programmpfad prüfen und im vertrauten LAN auf Spiel-EXE, Testports und lokales Subnetz ausrichten. Beleg `Build/shop-flow/firewall-local.json`.
- Für den geprüften Shipping-Pfad der InnenstadtPreview hat der aktive Firewallspeicher im Profil `Public` zwei eingehende Blockregeln für sämtliche Ports und Quelladressen, je eine für TCP und UDP. Beleg `Build/innenstadt/firewall-local.json`.
- Für den geprüften Shipping-Pfad der BossEngagementPreview meldet ActiveStore im Profil `Public` je eine eingehende Freigabe für TCP und UDP. Beide erlauben alle Ports und Quelladressen. Beleg `Build/boss-engagement/release-firewall-local.json`.
- Der geprüfte Shipping-Pfad der BossArtPreview meldet im Profil `Public` zwei eingehende Freigaben für alle Ports und Quelladressen, je eine für TCP und UDP. Beleg `Build/city-boss-art/firewall-final.json`.
- Für den geprüften Shipping-Pfad der HealerPreview meldet ActiveStore im WLAN-Profil `Public` zwei eingehende Blockregeln für sämtliche Ports und Quelladressen, je eine für TCP und UDP. Beleg `Build/healer/firewall-local.json`. Vor dem Zwei-PC-Lauf die Regeln für den eingesetzten Programmpfad und das aktive Profil korrigieren.
- Auch am geprüften Shipping-Pfad der MarktturmPreview findet ActiveStore im WLAN-Profil `Public` zwei aktive Blockregeln für sämtliche TCP- und UDP-Ports. Beleg `Build/marktturm-routing/firewall-local.json`.
- Am geprüften Shipping-Pfad der MedicArtPreview sind im WLAN-Profil `Public` zwei eingehende Blockregeln für TCP und UDP aktiv. Beleg `Build/medic-art/firewall-local.json`.
- Am geprüften Shipping-Pfad der CoverImpactPreview meldet ActiveStore im WLAN-Profil `Public` zwei eingehende Blockregeln für TCP und UDP, jeweils für alle Ports und Quelladressen. Beleg `Build/cover-impact/firewall-local.json`.
- Am finalen Shipping-Pfad der BossDefeatPreview meldet ActiveStore im WLAN-Profil `Public` zwei aktive eingehende Blockregeln, je eine für TCP und UDP. Die eingehende Standardaktion lautet `Block`. Beleg `Build/boss-defeat/firewall-final.json`.
- Am finalen Shipping-Pfad der BossSoundPreview meldet ActiveStore im WLAN-Profil `Public` zwei aktive eingehende Blockregeln, je eine für TCP und UDP. Die eingehende Standardaktion lautet `Block`. Beleg `Build/boss-sound/firewall-local.json`.
- Am finalen Shipping-Pfad der CitySightlinePreview meldet ActiveStore im WLAN-Profil `Public` keine aktiven individuellen Eingangsregeln. Die eingehende Standardaktion lautet `Block`. Beleg `Build/city-sightlines/firewall-local.json`.
- Am finalen Shipping-Pfad der BossRewardsPreview meldet ActiveStore im WLAN-Profil `Public` zwei aktive eingehende Blockregeln, je eine für TCP und UDP. Die eingehende Standardaktion lautet `Block`. Beleg `Build/boss-reward/final/firewall-local.json`.
- Am Shipping-Pfad der IncomingDamagePreview meldet ActiveStore im WLAN-Profil Public keine aktive eingehende Programmregel für die Spiel-EXE. Die eingehende Standardaktion lautet Block. Beleg Build/incoming-damage/firewall-local.json.
- Am Shipping-Pfad der RangedWarningsPreview meldet ActiveStore im WLAN-Profil `Public` zwei aktive eingehende Blockregeln für diese EXE, je eine für TCP und UDP. Die eingehende Standardaktion lautet `Block`. Beleg `Build/ranged-warnings/verified/firewall-local.json`.
- Am Shipping-Pfad der RangedEnemyArtPreview hat ActiveStore im WLAN-Profil `Public` ebenfalls zwei aktive eingehende Blockregeln, je eine für TCP und UDP, beide für beliebige Ports. Die eingehende Standardaktion lautet `Block`. Beleg `Build/ranged-enemy-art/verified/firewall-local.json`.
- Beim Shipping-Pfad der ParkCoverPreview meldete ActiveStore nach dem lokalen Koop-Test im WLAN-Profil `Public` zwei aktive eingehende Blockregeln für beliebige Ports, je eine für TCP und UDP. Die Host-Adresse war `192.168.1.100` und die eingehende Standardaktion lautete `Block`. Beleg `Build/park-moving-planter/verified/firewall-after-coop.json`.
- Für die ParkPromenadePreview meldete ActiveStore nach dem lokalen Koop-Test ebenfalls je eine aktive TCP- und UDP-Blockregel für diesen Shipping-Pfad im WLAN-Profil `Public`. Host-IP `192.168.1.100`. Beleg `Build/park-promenade/verified/firewall-after-coop.json`.
- Für die frühere TankFieldArmorPreview waren nach dem lokalen Koop im WLAN-Profil `Public` wieder eine eingehende TCP- und eine UDP-Blockregel für den Shipping-Pfad aktiv. Die Host-IP lautete `192.168.1.100`. Beleg `Build/tank-field-armor/verified/firewall-after-coop.json`.
- Für die TankSteeringPreview bestätigt `ActiveStore` dieselben eingehenden TCP- und UDP-Blockregeln für den frisch entpackten Shipping-Pfad im WLAN-Profil `Public`. Die Host-IP lautet `192.168.1.100`. Beleg `Build/tank-heading/verified/firewall-after-coop.json`.
- In der CombatReadabilityPreview übergibt `LAN_Play.ps1 -Join <Host-IPv4> -LanIp <Client-IPv4>` den konkreten Host auf UDP 7777. Die gewöhnliche Suche bleibt unter **LAN SUCHEN** erreichbar. `LAN_Setup.ps1 -CheckOnly -LanIp <lokale IPv4>` prüft die aktive Schnittstelle und die erwarteten Regeln für den tatsächlichen Shipping-Pfad, die Ports und `LocalSubnet`. Es meldet konkurrierende anwendungsbezogene Blockregeln. Am lokalen WLAN meldete die Prüfung für die neue Entpackung `FIREWALL_CHECK_INACTIVE_PROFILE` und Exit 1. Die mitgelieferten Freigaben gelten für `Private` und `Domain`. Beleg `Build/combat-readability-release/firewall-check.log`.
- Für die lokale Waffenbewegungs-Prüffassung unter `F:/WS2-HitSpacing-8bca0768/Runtime-weapon-motion` meldete ActiveStore auf `192.168.1.100` das WLAN-Profil `Public`, die eingehende Standardaktion `Block` und keine aktive eingehende Programmregel für den Shipping-Pfad. Beleg `Build/weapon-motion-verified/final/firewall-local.json`.
- Für die finale Waffenpartikel-Prüffassung unter `F:/WS2-HitSpacing-8bca0768/Runtime-impact-contact` meldete ActiveStore um 22:21 Uhr im Profil `Public` zwei eingeschaltete eingehende Programmblockregeln für TCP und UDP. Beide gelten für sämtliche Ports und Quelladressen. Die eingehende Standardaktion lautet `Block`. Beleg `Build/weapon-impact-readability-verified/firewall-local.json`.
- Für die Abnahme den Pfad zur entpackten Shipping-EXE, das aktive Profil und alle drei Portregeln prüfen. Im vertrauten LAN die Freigaben auf die Spiel-EXE und `LocalSubnet` begrenzen. Beim optionalen Negativtest sämtliche wirksamen Freigaben für diese EXE prüfen und anschließend den Ausgangszustand wiederherstellen.

- Für die Waffeneffekt-Prüffassung auf E: meldete ActiveStore um 22:33 Uhr zwei eingehende Programmblockregeln für TCP und UDP im aktiven WLAN-Profil `Public`. Beide gelten für sämtliche Ports und Quelladressen. Der lokale Loopback-Koop ist bestanden. Für die Abnahme von einem zweiten PC fehlen passende Regeln für die tatsächlich eingesetzte Spiel-EXE im vertrauenswürdigen LAN und der Test von UDP-Suche und Direktbeitritt auf den beiden Geräten. Belege `Build/weapon-effect-performance-verified/firewall-local.json` und `coop/report.json`.
- Für die Prüffassung zur Waffenreichweite meldete ActiveStore um 22:54 Uhr auf `192.168.1.100` ebenfalls zwei eingehende Programmblockregeln für alle TCP- und UDP-Ports im aktiven WLAN-Profil `Public`. In zwei lokalen Koop-Läufen erreichten beide Rollen Welle 3, Level 6 und Exit 0. Beleg `Build/weapon-target-reach-verified/firewall-local.json`.
- Für die jüngste Flugspur-Prüffassung meldete ActiveStore um 23:09 Uhr auf `192.168.1.100` zwei eingehende Programmblockregeln für TCP und UDP im aktiven WLAN-Profil `Public`. Die Abnahme zwischen zwei physischen Geräten steht aus. Im lokalen Loopback erreichten Host und Client in beiden Läufen Welle 3. Beleg `Build/weapon-projectile-signatures-verified/firewall-local.json`.

### Abfolge auf beiden Geräten

1. Frisch entpacktes Spiel starten, auf PC 1 **LAN HOSTEN**, auf PC 2 **LAN SUCHEN**. Im Client-Trace `LAN DISCOVER selected=<Host-IP>:7777` und danach gemeinsames Gameplay bestätigen. Das prüft die UDP-Discovery separat.
2. Für den maschinenlesbaren Direktbeitritt auf beiden PCs `--exe` auf den jeweiligen entpackten Launcher setzen und die Rollen kurz nacheinander starten. Die Host-IP vorab verifizieren. `--peer` prüft den Direktbeitritt.

   ```powershell
   python Tools/run_packaged_mp_proof.py --role host --exe "<Host-Laufwerk>/Release-0.2.0-CombatReadabilityPreview/Windows/WiesbadenSurvivors2.exe" --bind-ip 192.168.1.100 --port 7777 --window 120 --report Saved/WS2/pc_host.json
   python Tools/run_packaged_mp_proof.py --role client --exe "<Client-Laufwerk>/Release-0.2.0-CombatReadabilityPreview/Windows/WiesbadenSurvivors2.exe" --peer 192.168.1.100 --port 7777 --window 115 --report Saved/WS2/pc_client.json
   ```

3. Client-JSON und Trace zum Host kopieren, dort den Merge ausführen. Beide Rollen, Rechnerzuordnung und Traces archivieren. Der Merge prüft den gemeinsamen LAN-Endpunkt, zwei Spieler, Fortschritt und Exit 0/0. Die Rechnerzuordnung belegt den Ursprung der beiden Reports.

   ```powershell
   python Tools/run_packaged_mp_proof.py --merge Saved/WS2/pc_host.json Saved/WS2/pc_client.json --report Saved/WS2/pc_merge.json
   ```

4. Falls die Firewall-Wirkung zur Abnahme gehört, den Direktbeitritt mit zeitweise deaktivierten einschlägigen Freigaben von PC 2 wiederholen. Erwartet wird `TIMEOUT reason=no_peer` mit Exit 3. Nach Wiederherstellung muss derselbe Versuch gelingen. Details und Wiederherstellung in `Docs/LAN_VALIDATION_RUNBOOK.md`.

## Studio-Intro, Titelmenü und Solo-Spielstand

- `Content/Data/StudioLogo.png` enthält die vorhandene Studio-Vorlage im Originalformat. Der frisch gekochte Windows-Pak-Container enthält die PNG. Unreal zeigte sie im Startbild. Tasten, Gamepad, Klick und Touch überspringen das Intro. Es läuft pro Programmstart einmal und wechselt nach 3,5 Sekunden zum Titelmenü.
- **Spiel starten** öffnet die Auswahl für Held, Arena, Solo und LAN. Über **Optionen** lassen sich Musik und Kameraeffekte einstellen. Windows bietet dort zusätzlich die Wahl zwischen Fenster und randlosem Vollbild. **Beenden** beendet das Spiel. In Optionen und Partienauswahl führt Zurück auch per Escape, Android-Zurück und Gamepad B zum Titel.
- **Laden** setzt einen Solo-Lauf an einer Wellengrenze fort. Nach der Entscheidung beim Händler speichert das Spiel HP, Ausrüstung, permanente Werte, Material und EP. Die nächste Welle baut die Welt neu auf. Zwei abwechselnde Dateien, `WS2SoloRun.sav` und `WS2SoloRunBackup.sav`, halten den zuletzt lesbaren Stand verfügbar. Ein neuer Solo-Lauf ersetzt den bisherigen Stand beim ersten Speichern. LAN-Partien nutzen ihren laufenden Host-Zustand.
- Die Windows-Abnahme startete im frischen Profil mit deaktiviertem Laden. Nach Welle 1 kaufte Leonidas den Sanitätskoffer für 42 Material und verließ den Lauf über die Pause. Ein frischer Prozess lud danach Kurpark und startete Welle 2 nach dem Vorlauf mit 237 LP, Level 3, 46 Material, 20 Kills und 4 EP. Die protokollierten Statwerte und Waffen-Slots stimmten überein. Das Titelmenü beendete beide Prüfläufe.
- Die Titelmenü-Fassung wurde zuerst als v0.2.0 installiert und beim Wechsel auf v0.3.0 gesichert. Der feste Startpfad für das aktuelle Spiel lautet `C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Spielen/Windows/WiesbadenSurvivors2.exe`. Die Prüfbelege der Titelfassung stehen unter `Build/start-menu-20261205/`.

## Android mit Windows im LAN

Der Android-Build verwendet dasselbe Unreal-Projekt und denselben LAN-Beitritt wie Windows. Das Android-Menü bietet **LAN SUCHEN** und den Direktbeitritt über die im Host-Menü angezeigte IPv4. Spielverkehr läuft über UDP 7777, die Suche über UDP 7779. Zwei lokale Windows-Prozesse der Titelfassung haben per WLAN-IP gemeinsam Welle 4 und Level 6 erreicht. Zur Geräteabnahme beide Plattformen mit v0.3.0 verwenden.

Die Android-Konfiguration liegt in `Config/Android/AndroidEngine.ini`. Pro Gerätearchitektur gibt es eine APK mit eingebetteten Spieldaten im Querformat. Der linke Touch-Stick bewegt die Figur. Rechts liegen Ausweichen und Heldenfähigkeit. Der Solo-Modus hat eine Pause-Taste. In Menüs, Shop und Ergebnisansicht gibt die Spielsteuerung die Touch-Eingabe frei.

Unreal Turnkey meldete SDK 36, NDK r27c und JDK 21 für UE 5.8.3 als gültig. Der native Shipping-Build lief am 4. Dezember nach Korrektur von zwei Clang-Inkompatibilitäten durch. `llvm-readelf` meldete ein AArch64-ELF. Gradle erzeugte und signierte ein technisches Android-Prüfpaket. Das APK-Manifest enthält die Startaktivität und die Berechtigungen für Internet und WLAN-Multicast. Die Paketprüfung wies diese Datei wegen fehlender gekochter Spieldaten ab. Belege liegen unter `Build/android-lan-20261204/`.

Nach dem Platzgewinn am 5. Dezember startete der vollständige ARM64-Paketbau mit über 35 GiB auf C:. Der erste Cook meldete beim Laden eines globalen Vulkan-Shaders aus dem bisherigen gemeinsamen DDC eine Leserate von 0,00 MiB/s. Der Wiederholungslauf verwendet über die Prozessvariable `UE-LocalDataCachePath` einen neuen lokalen DDC und behält den separaten Zen-Cache bei.

```powershell
python -B Tools/package_android.py --check --out C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Android
python -B Tools/package_android.py --out C:/Users/HP/Documents/Codex/WiesbadenSurvivors2-Android
```

Das ARM64-Paket der Titelmenü-Fassung wurde mit eingebetteten Spieldaten und gültiger Signatur erzeugt. Android Deploy sucht die OBB im Standard-Staging des Projekts. `Tools/package_android.py` belässt sie dort. Mit `--architecture both` erzeugt und prüft der Wrapper je eine APK für ARM64 und x86-64.

Die beschriebenen Emulatorergebnisse gehören zu älteren Vorabpaketen. Der Gerätestart und der gemeinsame WLAN-Lauf des signierten ARM64-Pakets 0.3.4 stehen im Abschnitt `Lokales Testpaketpaar 0.3.4`. Für die Gegenrichtung mit Windows als Host sind der Direktbeitritt über die Host-IPv4 und die LAN-Suche getrennt zu prüfen.

## Grafiküberarbeitung v0.3.0

- Die neue Kurpark-Textur liegt in `Art/Textures/Arena/Kurpark/`. Sieben in Blender erstellte Modelle liefern Pavillon, Brunnen, Bäume, Bänke, Laternen, Pflanztröge und Zaun. Gefahren und Tempozonen haben abgesetzte Bodenmarkierungen. Beide Windows-Läufe erreichten 300 aktive Gegner. Die 20 Kollisionsblöcke behielten in beiden Fassungen den Digest `28c6d610`.
- Das Waffen-VFX verwendet dieselben Projektildaten mit helleren Kernen, weich auslaufenden Flugspuren und einem feineren 16-Felder-Atlas. Gunfire, Energie und Wasser haben eigene Funken, Splitter oder Tropfen. Die dichten Aufnahmen bestätigen die Wasserfontäne bei 300 Gegnern und den Deckungstreffer bei 298.
- Reguläre Gegner, Exploder und Eliten haben eigene Abschussabläufe mit Lichtimpuls, Druckwelle, Trümmern und Staub. Sichtprüfungen im entpackten Build zeigten einen normalen Abschuss bei 299 Gegnern, den Exploder bei 289 und die Elite bei 298. Alle drei Läufe erreichten 300. Die Darstellung blieb auf maximal 14 gleichzeitige Abschüsse begrenzt.
- Beim Kurhaus-Abschuss zeichnet der Boss 13 Bruchstücke, Staub und den unterbrochenen Bodenring. Die geprüfte Szene vergab einmalig 60 Material und 40 EP und öffnete nach Welle 19 den Händler. Die Art-Sichtprüfungen und Prüfbilder liegen unter `Build/visual-pass-20261205/`.

## GitHub Actions

GitHub meldete am 5. Dezember den Windows-Release-Workflow auf `master` als aktiv und null registrierte Runner. Der Workflow startet bei Push eines `v*`-Tags. Die auf dem Entwicklungsrechner geprüften Pakete können unabhängig davon am Tag veröffentlicht werden. Der manuelle Windows-Download trägt das Suffix `-Windows.zip`.

Der Job benötigt einen erreichbaren Windows-x64-Runner mit den Labels `self-hosted`, `windows`, `x64`, `unreal-5.8`. Die eingesetzten Node-24-Actions benötigen Runner-Version 2.327.1 oder neuer. Das Runner-Dienstkonto braucht UE 5.8, MSVC, Windows SDK, Python ≥3.9 im PATH, Schreibrechte im Workspace, ausreichend Build- und Cache-Platz sowie Zugriff auf GitHub. `UE_ROOT` ist bei Installation in `C:/Program Files/Epic Games/UE_5.8` optional. Für das öffentliche Repository ist ein isolierter, dedizierter Rechner vorgesehen. [GitHub zur Härtung von Self-hosted Runnern](https://docs.github.com/en/actions/reference/security/secure-use#hardening-for-self-hosted-runners)

Auf diesem Rechner sind UE 5.8.3, Python 3.14.7, Visual Studio 17.14 und Windows SDK 10.0.26100.0 installiert. Es lief kein Runner-Dienst. Die Werte gelten für die lokale Sitzung. Ausführung und Pfade im tatsächlichen Runner-Dienstkonto bleiben zu prüfen.

## Plattenplatz

Vor der TankFieldArmorPreview waren auf C: rund 2,45 GB frei. In den drei lokalen Prüfarchiven ParkPromenade, ParkCover und RangedEnemyArt teilen sich jetzt 79 bytegleiche Archivdateien ihre Daten per NTFS-Hardlink. Das gab rund 1,06 GiB frei. Alle 90 Archivdateien stimmten danach weiter mit den Staging-Prüfsummen überein. Alle 63 Dateien in den geprüften Entpackungen behielten ihre Datei-IDs. Beleg `Build/tank-field-armor/verified/archive-dedup.jsonl`.

Nach der TankFieldArmorPreview waren auf C: noch rund 1,91 GB frei. Für die TankSteeringPreview gaben bytegleiche Hardlinks im TankFieldArmor-Archiv 341.712.896 Byte frei. NTFS-Komprimierung von sieben älteren Archiv-PDBs gab weitere 726.904.832 Byte frei. Pfade, Datei-IDs und SHA-256 blieben gültig. Die Protokolle mit Rückweg stehen in `Build/tank-heading/verified/archive-dedup.jsonl` und `archive-pdb-ntfs.jsonl`. Vor dem nächsten Cook den verfügbaren Cache-Platz erneut prüfen.

Die RangedEnemyArtPreview nutzte für den Cook einen separaten Zen-Cache auf C: unter `work/EnemyArtZen`. Der reguläre Cache lag auf E: mit 0,3 GiB freiem Speicher. Der Wrapper setzte `UE-ZenDataPath` für den Cook.

Für den Cook der RangedWarningsPreview wurden byteidentische Binärdateien und Cook-Container älterer Vorschauen verknüpft. Die Prüfsummen und betroffenen Pfade stehen in `Build/ranged-warnings/archive-space.json`.

Vor dem Cook der BossArtPreview meldete der Cache-Plan rund 1,2 GiB auf E: und 4,1 GiB auf F:. Der Build nutzt `F:/WS2-build-8bca0768/zen` über `UE-ZenDataPath`. Das geprüfte Archiv der BossArtPreview liegt im Chat-Ausgabeordner. Die lokale Prüfausgabe liegt zusätzlich unter `F:/WS2-BossArt-Preview-8bca0768`. Drei frühere BossEngagement-Zwischenarchive wurden mit Prüfsummen nach `E:/WS2-BossEngagement-Scratch-8bca0768` verschoben. Beim Archivieren der BossArtPreview meldete Unreal Platzmangel. Vor dem Verpacken stimmten alle 30 Windows-Dateien des Archivs und des Stagings bytegenau per SHA-256 überein. Belege `Build/city-boss-art/staged-archive-comparison.json` und `package-verify.log`. Vor einem neuen Cook `python Tools/ue_cache_plan.py --zen-cache-dir F:/WS2-build-8bca0768/zen` wiederholen.

Der BossSoundPreview-Cook nutzte den vorhandenen Zen-Cache auf F:. Nach einer Verbindungswiederholung hat IoStore alle Container erstellt. Staging, Archiv und Laufzeit-ZIP wurden per SHA-256 abgeglichen. Die lokalen Archivkopien, die sich identische Dateidaten teilen, stehen mit Pfaden und Prüfsummen in `work/ws2_boss_sound_archive_dedup.json`.

Für den Nahkampf-Teststand wurden 40 bytegleiche Datei-Kopien der lokalen TankSteering-Artefakte per NTFS-Hardlink zusammengeführt. Der SHA-256-Abgleich von Archiv und Laufzeit bestand. Das machte auf C: 349.175.808 Byte frei. Die Laufzeitprobe kam mit dem bereits geprüften Cook aus. Beleg `Build/melee-outline/archive-dedup.jsonl`.

Für den frischen Cook wurden auf F: durch NTFS-Komprimierung dreier archivierter Debug-Dateien und 120 bytegleiche Hardlinks zu geprüften gleichversionierten Archivdaten 341.659.648 Byte freigegeben. Der Cook verwendete den projektbezogenen Zen-Cache auf F: mit vorab gemessenen 2,28 GiB freiem Platz und archivierte getrennt auf D:. Die Protokolle stehen in `Build/combat-readability-release/ws2_archive_pdb_ntfs_F_20261204.jsonl` und `ws2_archive_static_dedup_F_20261204.jsonl`.

Für die getrennte Trefferanzeige sparte die NTFS-Komprimierung einer älteren TankSteering-Archiv-PDB 103.858.176 Byte auf C:. Pfad, Datei-ID und SHA-256 blieben gültig. Von 572 Dateien des inaktiven Projekt-Zen-Caches liegt eine nach Pfad, Größe und SHA-256 geprüfte Kopie auf F:. C: enthält weiterhin die Quelle. Belege `Build/hit-spacing/ws2_tank_steering_archive_pdb_ntfs_20261204.jsonl` und `Build/hit-spacing/ws2_cold_project_zen_cache_offload_20261204.jsonl`.

Vier ältere, inaktive Shipping-EXEs in den Build-Archiven wurden auf C: verlustfrei NTFS-komprimiert. Das sparte 237.412.352 Byte belegten Speicher. Pfad, Datei-ID, logische Größe, Linkanzahl und SHA-256 blieben gültig. Beleg `Build/weapon-motion-verified/archive-exes-ntfs.jsonl`.

Acht bytegleiche Kopien in älteren C:-Build-Archiven teilen sich jetzt per NTFS-Hardlink ihre Dateidaten. Das gab 270.286.848 Byte frei. Der erneute SHA-256-Abgleich von 120 Dateien aus vier Archiven und allen betroffenen Staging-Prüfsummen bestand. Der Rückweg steht in `Build/weapon-effect-performance-verified/archive-hardlinks.jsonl`.

Die frühere Shipping-EXE und PDB in `Dist/Package-0.2.0` teilen sich jetzt ihre bytegleichen Daten mit `Dist/Acceptance-AudioFinal`. Das gab 230.629.376 Byte frei. Alle vier Pfade wurden erneut gegen das ursprüngliche 0.2.0-ZIP verifiziert. Die Datei-IDs der Abnahmekopien sind im Rückwegprotokoll dokumentiert. Die frisch gebauten Binär- und Debugdateien wurden zusätzlich verlustfrei NTFS-komprimiert und erneut per SHA-256 abgeglichen. Der erste Laufzeit-Kopiervorgang brach bei vollem Laufwerk ab. Der bereits geschriebene Präfix wurde gegen die neue Shipping-EXE geprüft, die Kopie bytegenau fortgesetzt und das komplette Laufzeitmanifest verifiziert. Belege `Build/weapon-projectile-signatures-verified/archive-hardlinks.jsonl`, `build-compression.json`, `debug-compression.json` und `runtime-files.json`.

## Spielgefühl und Art

### Grundwaffen, Projektile und Effekte

- Die 16 Figuren starten mit insgesamt 14 verschiedenen Waffen. Die beiden Blender-Dateien `Art/Source/starter_hardware.blend` und `Art/Source/starter_tools.blend` enthalten die 14 Originalmodelle. Die Generatoren `Art/scripts/build_starter_hardware.py` und `Art/scripts/build_starter_tools.py` erzeugen die FBX-Dateien unter `Art/Export/Weapons/Starter` und die 256 × 256 großen transparenten Sprites unter `Art/Textures/Weapons/Starter`. Weitere Katalogwaffen greifen auf ein Modell ihrer Familie zurück. Eigene HUD-Sprites sind für die 14 Startwaffen verfügbar.
- `Tools/import_starter_weapons.py` bindet ein gemeinsames Vertexfarbenmaterial unter `/Game/Art/Weapons` und speichert 14 Meshes und 14 Texturen. Der getrennte Commandlet-Prüflauf lädt die Pakete erneut, prüft Modellmaße, LOD0, Materialslot und Texturwerte und liest den LOD0-Farbpuffer über den Unreal-FBX-Exporter. Die Meshes haben je 256 bis 644 Dreiecke und 6 bis 11 Farbtöne im importierten Puffer.
- `Art/scripts/build_weapon_fx_atlas.py` und `Tools/import_weapon_fx.py` erzeugen und importieren 16 Spritezellen. Vier Frames je Mündungsblitz, Trefferfunken, Spritzer und Druckwelle. Wurf- und Schusskörper werden entlang der tatsächlichen Flugrichtung gezeichnet. Nahkampfbögen, Railstrahl, Tesla-Verbindungen und Flächenringe werden aus den Angriffspositionen erzeugt. Normale und kritische Treffer ergänzen die Marker um kurze Funken oder Spritzer. Die serverseitige Menge gleichzeitiger Effekte ist begrenzt.
- Die Waffenbewegung nutzt die Angriffsrichtung und -zeit. Schnelle und schwere Schusswaffen haben verschiedene Rückläufe. Schall und Tesla schwingen kürzer nach. Hammer, Schraubenschlüssel und Nunchaku ziehen in einem Nahkampfbogen. Host und Clients verwenden dieselben serverseitigen Waffen- und Projektilzustände.
- Der Datenimport rechnet Nahkampfbögen aus Bogenmaß in Grad um. Für Waffen mit `extras.cone` verwendet die Schussverteilung die Hälfte des vollen Kegels als Auslenkung nach links und rechts. `-ws2weaponvisualtrace` protokolliert Modelle, Projektilgeometrie und gezeichnete Animationsframes. `-ws2weaponfxshot=<absoluter Pfadstamm>` erfasst den ersten eingerahmten Effekt pro Typ.
- Die Shipping-Matrix löste 160 von 160 Stufen aus sieben Angriffstypen aus. Die 28 Nahkampfstufen lagen gerundet bei 26 bis 160 Grad. Die 16 Kegelstufen verwendeten Halbbögen von 0,15 bis 1,57 rad. Das Aurasignal wurde ebenfalls gezeichnet. Im Einzeltest der 14 Startwaffen wurden sieben Projektilsilhouetten und bei jedem geprüften primären und Treffer-Effekt alle vier Frames protokolliert.
- Der dichtere Gefechtstest lief bei 1280 × 720 offscreen, mit Prüfunverwundbarkeit und bis zu 300 Gegnern. Normaler Treffer, Block und Krit erschienen bei 298, 295 und 291 aktiven Gegnern. Die Aufnahmen und Traces liegen in `Build/armory/`. Die Performanceproben dort sind Messwerte für diese Konfiguration. Der niedrigste gemeldete Momentanwert lag bei 9,24 FPS. Ein separater Framezeit-Grenzwert wurde für diesen Lauf nicht angesetzt.
- Das Runtime-ZIP enthält 24 Dateien und hat 219.782.327 Byte. SHA-256 `563e30c336ac6fdd542ab2d55b6f6cea9028397d789e12f892fcf0d3f0f5ecc1`. Staging-Manifest, die drei ZIP-Manifeste und die Prüfsumme des ausgegebenen Runtime-ZIPs wurden verifiziert. Die Waffenarbeit lief mit Blender und Unreal ohne weitere Meshy-Ausgaben.
- Das Cook-Manifest der RangedEnemyArtPreview bestätigt alle 14 Paare aus Startmodell und HUD-Sprite, den Effektatlas, die beiden neuen Gegner mit ihren Animationsatlanten und den Wegweiser am Warmen Damm mit seinen drei Texturen. Beleg `Build/ranged-enemy-art/verified/cook-assets.json`.
- In der entpackten RangedEnemyArtPreview liefen alle 14 Startwaffen einzeln mit ihrer regulären Startfigur am Warmen Damm. Unreal protokollierte alle 14 gehaltenen Modelle, sieben Projektilformen und die vier Frames jedes geprüften Angriffs- und Treffereffekts. Bildproben belegen Mündungsfeuer und Einschlag, Nahkampfbogen, Tesla-Verbindung und Railstrahl. Beleg `Build/ranged-enemy-art/verified/armory/report.json`.

- In der entpackten TankSteeringPreview bestanden 14 von 14 Startwaffen mit ihren regulären Startfiguren. Die Laufzeitprüfung bestätigt die gehaltenen Modellpakete, sieben Projektilformen und die vier Frames aller geprüften Angriffs- und Treffereffekte. Beleg `Build/tank-heading/verified/armory/report.json`.

### Flugspuren von Dienstpistole, MP und Kettenkanone

- Die Dienstpistole zeichnet einen schmalen gelben Kern mit feinem Schweif. Die MP zeichnet zwei blau-graue Teile mit 7,5 cm Lücke in der lokalen Geometrie. Bei der Kettenkanone überlappen der breitere bernsteinfarbene Kern und der längere Schweif um 2 cm. Alle drei Varianten verwenden pro Projektil zwei Mesh-Instanzen. Der Host überträgt die Flugform im vorhandenen Projektil-Snapshot. Flugbahn, Treffer und Deckung verwenden die bisherigen Simulationsdaten der Waffenfamilie.
- Der Vergleich aus derselben Shipping-EXE erfasste die reguläre erste Welle mit Manni, Blindgänger und Nova am Warmen Damm bei 1280 × 720 offscreen. Die Flugstrecken der neuen Aufnahmen lagen bei 98, 102 und 106,67 cm. Im Kontrolllauf `-ws2legacyprojectilelooks` zeichneten alle drei gelbe Dart-Spuren. Das Vergleichsblatt zeigt die nativen Ausschnitte bei identischer Vergrößerung. Im aktuellen MP-Bild trennen vier leere Pixelzeilen die beiden blauen Komponenten. Bei der Kettenkanone verbindet eine durchgehende warme Spur die beiden protokollierten Teile. Belege `Build/weapon-projectile-signatures-verified/native/projectile-shape-report.json`, `native/projectile-gap-connectivity.json`, `legacy/projectile-shape-report.json` und `projectile-before-after.png`.
- In zwei lokalen Koop-Läufen spielte Manni mit der Dienstpistole auf dem Host. Blindgänger mit MP und Nova mit Kettenkanone spielten je einmal als Gast. Beide Prozesse zeichneten je zwei Mesh-Instanzen für die Dienstpistole und die jeweilige neue Flugform. In jedem Lauf stimmten 127 protokollierte Mündungsereignisse beider Ansichten überein. Beide Rollen erreichten Welle 3, Level 5 und Exit 0. Die fünf Unreal-Tests unter `WS2.Combat` bestanden. Belege `Build/weapon-projectile-signatures-verified/coop-projectile-shape-report.json` und `combat-automation.log`.
- Die wiederholte Shipping-Prüfung bestätigte alle 14 gehaltenen Startwaffenmodelle und neun Projektilformen vor dem ersten Händlerkauf. Die Protokolle enthalten außerdem die gezeichneten Frames für Mündung und Treffer, Nahkampfbogen, Tesla-Verbindung und Railstrahl. Beleg `Build/weapon-projectile-signatures-verified/armory-report.json`.
- Die Kettenkanone erreichte in der gemischten dichten Welle 301 Gegner. Normal und Krit erschienen bei 300 lebenden Gegnern, der Block bei 298. Die MP zeigte Normal und Krit bei 300 Gegnern im gemischten Lauf mit Peak 303. Bei gleicher MP zeigte der gezielte Schildberzerker-Lauf den Block bei 300 und den normalen Treffer bei 302 lebenden Gegnern. Sein Peak lag bei 322. Die MP-Abnahme verteilt die drei Trefferarten auf zwei getrennte Gefechte. Beide zeigen die blau-graue Flugform im nativen Trace. Die zusätzliche Löschwasser-Kontrolle erreichte Peak 300 und bestätigte Normal, Block und Krit bei 298, 293 und 290 Gegnern. Belege `Build/weapon-projectile-signatures-verified/dense-chaingun/report.json`, `dense-smg-marker-evidence.json` und `dense/report.json`.
- Die neue lokale Prüffassung startet über `C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/work/ws2_projectile_signatures_20261204/Runtime/Windows/WiesbadenSurvivors2.exe`. Die Shipping-EXE hat SHA-256 `432a14841ff58c7ac9ea90a68620e08926ff1a2c54ee6ad84fec78aa2d02c615`. Alle 24 Nutzdateien sind verifiziert. Das Spiel verwendet die bestehenden Cook-Daten der CombatReadabilityPreview. Beleg `Build/weapon-projectile-signatures-verified/runtime-files.json`.

### Automatische Zielwahl nach Waffenreichweite

- Nahkampfschläge, Auren und Kettenangriffe warten automatisch auf ein Ziel in Trefferreichweite. Nahkampfwaffen und Auren berücksichtigen die Außenkante des Gegnerkörpers. Der erste Teslasprung orientiert sich am Mittelpunkt des Ziels und an der tatsächlichen Sprungdistanz der Waffenstufe. Aurenradius und Sprungdistanz verwenden für Zielsuche und Schaden dieselbe Berechnung.
- Frühere Shipping-Fassung am Warmen Damm mit vier regulären Startfiguren bis zum ersten Händlerkauf. Der Vorschlaghammer hatte 2 leere Angriffe bei 11 Auslösungen, der Schraubenschlüssel 3 bei 29, das Nunchaku 6 bei 32 und die Tesla-Spule 37 bei 59. Die Prüfung wertet serverseitige automatische Angriffe aus.
- In der neuen Fassung hatten Vorschlaghammer, Schraubenschlüssel, Nunchaku und Tesla bei 10, 26, 26 und 22 Auslösungen jeweils null leere Angriffe. Geblockte Treffer zählen als Kontakt. Beide Fassungen liefen unter denselben Prüfoptionen, mit regulären Startwaffen, gemessenen Serverangriffen, automatischer Bewegung der Prüffigur und Prüfunverwundbarkeit. Für Auren wurde die gemeinsame Radiusberechnung im Code geprüft. Der Shipping-Lauf prüfte die vier genannten Startwaffen. Belege `Build/weapon-target-reach-verified/baseline-roster/report.json` und `candidate-roster/report.json`.
- Die separate Welle erreichte 300 Gegner. Normaler Treffer, Block und Krit blieben bei 298, 283 und 276 lebenden Gegnern erkennbar. Die native Solo-Deckungsprobe bestätigte freie Bahnen, blockierte Bahnen und sichtbare Aufpralleffekte. Acht native Aufnahmen von Hammer und Tesla belegen Kontakt, Nachbewegung, Rückführung und Grundhaltung. Der ältere Bewegungsvergleich setzte bei beiden Waffen eine feste Montagehöhe voraus und meldete eine Abweichung. Die aktuelle Handmontage folgt dem animierten Helden. Der separate Bildabgleich prüfte die vier Phasen anhand der gleichzeitig protokollierten Posen und Bildschirmkoordinaten. Belege `Build/weapon-target-reach-verified/dense/report.json`, `cover/cover_report.json` und `attack-motion/reach-motion-captures.json`.
- In zwei lokalen Koop-Läufen spielte Manni auf dem Host. Als Gast spielten einmal Petra mit Hammer und einmal Sebbo mit Tesla. Vor dem ersten Einkauf registrierte der Host beim Hammer 18 und bei Tesla 36 automatische Angriffe mit jeweils Kontakt. Host und Client zeichneten jeweils alle vier Effektframes des Hammers beziehungsweise der Tesla-Verbindung. Beide Rollen erreichten Welle 3 und Level 6. Belege `Build/weapon-target-reach-verified/coop/report-hammer.json` und `coop/report-tesla.json`.
- Editor und Shipping wurden im Projekt gebaut. Alle fünf vorhandenen Unreal-Tests unter `WS2.Combat` bestanden. Die neue Prüffassung startet über `C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/work/ws2_weapon_reach_20261204/Runtime/Windows/WiesbadenSurvivors2.exe`. Die Shipping-EXE hat SHA-256 `5344fe25ba43c6168f2e97961ec633db6f1af5ea0cc420a4c52ca7ff1ea88f14`. Die 23 übrigen Laufzeitdateien stammen per geprüftem NTFS-Hardlink aus dem bestehenden Cook der CombatReadabilityPreview. Belege `Build/weapon-target-reach-verified/combat-automation.log` und `runtime-files.json`.

### Austrittspunkte, Nachschwung und Abpraller

- Die Austrittspunkte entsprechen den Maßen der importierten Blender-Modelle in lokalen Zentimetern. Das schließt die Mitte der Zwillingsläufe, die Spulenspitzen und den seitlich versetzten Schalltrichter des Noten-Sturms ein. Der Rückstoß verändert den Austrittspunkt zusammen mit dem gehaltenen Modell. Railstrahl und erster Tesla-Bogen beginnen dort ebenfalls.
- Die Projektildarstellung startet am Austrittspunkt. Ein nach zurückgelegter Strecke abklingender Versatz führt sie in die simulierte Flugbahn. Nahe Gegner können schon während des Übergangs getroffen werden. Der Server berechnet Treffer auf der simulierten Bahn ab dem Ursprung der Spielfigur. Der LAN-Snapshot trägt die gemeinsame 3D-Darstellungsposition in Zehntelzentimetern. Der Client übernimmt Projektiländerungen unabhängig vom Zustand der Gegnerliste. Beide LAN-Teilnehmer brauchen dieselbe Runtime.
- Hammer, Schraubenschlüssel und Nunchaku treffen aus der Angriffsrichtung und schwingen unterschiedlich weit und lang nach. Die Körperanimation liest dieselbe serverseitige Angriffszeit wie die gehaltene Waffe. Fernangriffe geben dem Oberkörper einen kurzen Rückstoß über Stand- oder Laufanimation. Ausweichen und Spielunterbrechungen beenden den Nachschwung.
- Normale und kritische Treffer setzen Funken beziehungsweise Spritzer auf die Einschlagseite. Blocks erhalten zwei kurze zurücklaufende Glanzstreifen zusätzlich zur Schildmarkierung. Die Effekte teilen sich das vorhandene Limit für Treffer pro Frame.
- `-ws2weaponvisualtrace` protokolliert Austrittspunkt, Projektilstart, frühen Kontakt oder Übergabe an die Flugbahn sowie den Effektursprung. `-ws2weaponposetrace` protokolliert Angriffssequenz, Phase, VAT-Zeile und Erholung.
- Blender 5.2 öffnete beide Quelldateien erneut und bestätigte 14 Meshes mit je einer Vertexfarbebene und einem Material. Das entpackte Windows-Paket zeichnete alle 14 Modelle. Der erste Leonidas-Einzellauf lieferte eine schwarze Arena unter dem HUD. Die Bildprüfung verwarf ihn. Die Wiederholung mit identischer Binärdatei und identischen Startoptionen bestand. Der Bericht hält beide Traces und ihre SHA-256-Werte fest.
- Im entpackten Shipping-Paket erreichte der dichte Offscreen-Lauf mit Prüfunverwundbarkeit 300 Gegner. Farb- und Bildprüfung bestätigten den normalen Treffer bei 298 aktiven Gegnern, den Block bei 280 und den kritischen Treffer bei 288. Der neue Abpraller zeichnete jeweils zwei Glanzstreifen in allen vier beobachteten Animationsphasen. Die Dateien `hit_normal.png`, `hit_blocked.png`, `hit_critical.png` und `weapon_deflect.png` liegen in `Build/arsenal-feel/`.

### Waffenbewegung nach Schuss und Kontakt

Alle 14 Startwaffen haben eigene Verläufe für Rücklauf, Seitversatz, Höhe und Drehung sowie die Bewegung des Oberkörpers. Die Pistole kommt nach 130 ms zur Ruhe. Die Kettenkanone pendelt kurz seitlich und ist nach 105 ms wieder in ihrer Ausgangspose. Die Schrotflinte kippt bei 52 ms seitlich aus. Die Railgun bleibt bei 153 ms noch 8 cm entlang der Achse zurück. Beim Vorschlaghammer hebt sich der Griff im Nachschwung, der Schraubenschlüssel schlägt schnell seitlich durch, und das Nunchaku federt in Gegenrichtung zurück. Oberkörper und Waffe verwenden dieselbe Schusszeit. In den letzten 35 Prozent der Pose folgt die Grundrichtung der Startwaffen weich dem neuen Ziel. Während derselben Rückführung bleibt die Drehrichtung beim Wechsel über die rückwärtige Achse kontinuierlich.

Die erste Pose und die lokale Mündung entsprechen der bisherigen Kontaktpose. Der Angriff löst weiter zum bisherigen Zeitpunkt aus. Die Bewegung läuft auf den vorhandenen Modellen und VAT-Zeilen. Die gehaltenen Modelle hängen weiterhin an der Spielfigur. Die anschließende Griffarbeit verwendet die rechte Hand aus der animierten Heldendarstellung. Ihre Quellen und Prüfungen stehen im folgenden Abschnitt.

Editor und Shipping wurden im Projekt gebaut. Der Test `WS2.Combat.WeaponMotion.StarterSignatures` prüft die Kontaktpose, das Ende der Bewegung aller 14 Startwaffen und repräsentative Zwischenposen. In der alten Bewegung erkannte er fünf fehlende Eigenschaften. Die neue Bewegung bestand. Nach der Korrektur des Zielwechsels prüfte ein zusätzlicher Testfall die Rückführung bei einem Live-Zielwechsel von +179° auf −179° und das unveränderte Verhalten der übrigen Katalogwaffen. Der Test bestand im finalen Editor-Build. Beleg `Build/weapon-motion-verified/final/automation.log`. Ein erster Wiederholungslauf endete während der Testerkennung. Die Wiederholung mit separatem Editor-Profil und deaktiviertem Asset-Registry-Cache führte den Test aus und beendete ihn mit Exit 0. Die Negativkontrolle und der erste positive Editor-Lauf liegen in `Build/weapon-motion-verified/automation-legacy.log` und `automation-candidate-retry.log`. Im finalen Shipping-Lauf am Warmen Damm mit 300 Startgegnern waren normaler Treffer, Block und Krit bei 298, 286 und 289 lebenden Gegnern sichtbar. Der erste Lauf wurde verworfen, weil in der Nahaufnahme des ersten weißen Trefferstrichs 85 cyanfarbene Effektpixel und 31 weiße Markerpixel lagen. Der Trace meldete den ersten Block erst fünf Sekunden später. Die Wiederholung bestand mit derselben EXE und denselben Prüfschwellen. Belege `Build/weapon-motion-verified/final/dense-retry-1/report.json` und `dense-rejected/events.trace`.

Der finale Shipping-Einzellauf prüfte 14 von 14 Startwaffen bei 84 vollständig erfassten Angriffssequenzen. In der gegnergestützten Grundkadenz erreichte die Kettenkanone in 64 von 64 protokollierten Abfolgen die Grundhaltung. Im archivierten alten Lauf war die Rückkehr bei 0 von 96 Abfolgen protokolliert. Die Prüfung deckt die normalen Startwerte ab. Gekaufte Angriffsgeschwindigkeit oder Novas temporärer Bonus können die Rückführung früher mit dem nächsten Angriff ablösen. Für vier Waffen sind je vier Spielszenen mit den tatsächlich gemessenen Zeitpunkten gespeichert. Ein zusätzlicher A/B-Lauf mit derselben Shipping-EXE verglich Nunchaku und Kettenkanone in insgesamt sieben Bildpaaren mit identischem Angriffszeitpunkt und Effektursprung. Bei 33,33 ms lag die Nunchaku-Spitze im Bild 15,53 Pixel von der alten Position entfernt. Beleg `Build/weapon-motion-verified/final/shipping-ab/ab-report.json`. Belege zum Einzellauf `Build/weapon-motion-verified/final/shipping/report.json` und `motion-comparison.png`.

`-ws2legacyweaponmotion` schaltet für A/B-Aufnahmen auf den alten Bewegungsverlauf. `-ws2weaponmotiontrace` protokolliert die tatsächlich gesetzten Waffentransforms. Der Schalter `-ws2weaponmotionshots=<absoluter Dateistamm>` erfasst die erste Schuss- oder Schlagsequenz und protokolliert die Bildschirmkoordinaten von Körper, Griff und Mündung beziehungsweise Spitze.

Der lokale Koop-Lauf mit zwei Shipping-Prozessen nutzte Manni mit Pistole auf dem Host und Leonidas mit Löschwasser auf dem Client. Beide Ansichten zeichneten beide Modelle, Projektilformen und die vier Frames der Mündungseffekte. Pro Ansicht wurden fünf vollständige Pistolen- und sechs vollständige Löschwasserbewegungen zugeordnet. Beide Rollen erreichten Welle 3 und endeten mit Exit 0. Die getrennten Laufzeitfenster protokollierten maximal Level 7 auf dem Host und Level 6 auf dem Client. Im ersten Versuch trugen beide Figuren Pistolen. Der Client beendete diesen Versuch vor Welle 3. Belege `Build/weapon-motion-verified/final/coop/report.json` und `coop-rejected/report.json`.

Die lokale Prüffassung startet über `F:/WS2-HitSpacing-8bca0768/Runtime-weapon-motion/Windows/WiesbadenSurvivors2.exe`. Sie nutzt die geprüften Cook-Daten der CombatReadabilityPreview. Alle 24 Nutzdateien sind abgeglichen. Die SHA-256 der neuen Shipping-EXE lautet `46786a4ea262a9785099dc32a87831d14466568661adc968585a17758ce37337`. Der komplette ZIP-Paketstand steht unter Artefakte und Hashes. Für die Waffenbewegung fielen keine weiteren Meshy-Credits an.

### Griffpunkt und Heldenanimation

Unreal exportierte den tatsächlich importierten Heldenatlas mit 3.094 × 44 Pixeln erneut. Alle 136.136 RGBA-Texel entsprechen der Quell-PNG. Der Bake speichert Frame 0 in der unteren Bildzeile. Das bisherige Material las den Atlas von oben. Für die logische Kontaktzeile 38 verwendet die neue Darstellung daher die physische Texturzeile 5. Stand, Lauf und Angriff setzen die Texturzeile aus derselben Pose, aus der auch der Griff berechnet wird.

Die beiden eindeutig identifizierten Punkte der rechten Hand liegen in den VAT-Spalten 0 und 1 des importierten LOD0. Der Waffenursprung sitzt auf ihrem Mittelpunkt. Die vorhandene Materialvariante rechnet den Helden-Versatz aus dem lokalen Raum in die Welt um. Die Körperausrichtung berücksichtigt die importierte Vorwärtsachse. Der sequenzgesteuerte Stoß bewegt die Figurendarstellung mit der Hand. Mündungsfeuer, Railstrahl und Tesla-Effekt starten an der Kontaktpose der Modellmündung. Die Reichweite und die Kollisionsbahn verwenden die bisherigen Simulationsdaten. Die Bindung führt die rechte Hand. Für beidhändige Modelle gibt es noch keine eigene linke Handbindung.

Die Unreal-Tests für den importierten Atlas, die Waffenbewegung, den räumlichen Index und den Kontakt an Deckung bestanden. Im entpackten Spiel lösten alle 14 Startwaffen aus. Der Lauf protokolliert 14 gehaltene Modelle, elf geprüfte Mündungs- und Effektursprünge und sieben Projektilformen. Die reguläre dichte Welle erreichte 300 Gegner. Die Wiederholung zeichnete normalen Treffer, Block und Krit bei 298, 278 und 290 lebenden Gegnern. In 640 protokollierten sichtbaren Einzelbildern des Löschwasserlaufs betrug der gemessene Abstand zwischen dem Handpunkt und dem Griff 0,0000 cm auf der ausgegebenen Messgenauigkeit. Die erste Normal-Trefferaufnahme war überwiegend schwarz und ging nicht in die Bildabnahme ein. Belege `Build/hero-grip-verified/source-vs-unreal-reference.json`, `combat-automation.log`, `arsenal-smoke/report.json`, `dense-retry-1/report.json` und `dense/events.trace`.

Der kontrollierte A/B-Test am Warmen Damm verwendete für Hammer und Dienstpistole je zwei feste Angriffsrichtungen und je zwei Läufe mit 300 Gegnern. Die Vergleiche paarten 16 Aufnahmen mit derselben logischen VAT-Zeile und demselben Angriffsalter. Im Trace lag die feste Halterung beim Hammer bis zu 50,881 Pixel und bei der Pistole bis zu 30,163 Pixel vom Handpunkt entfernt. Die gebundene Variante meldete in allen ausgewerteten Einzelbildern 0,000 Pixel. Bei beiden Pistolenrichtungen stimmten Modellmündung, sichtbarer Mündungseffekt und visueller Projektilstart überein. Simulationsursprung und Schussrichtung stimmten mit der festen Variante überein. Hammerbogen und sein Startzeitpunkt blieben in beiden Varianten gleich. Beleg `Build/hero-grip-verified/grip-ab/grip-ab-report.json`. Die Flags `-ws2legacygripmount`, `-ws2gripheading=0` beziehungsweise `90` und `-ws2griptrace` aktivieren die Vergleichsmessung. `-ws2legacyherovat` wählt den früheren Helden-VAT-Pfad.

Im lokalen Koop mit zwei getrennten Shipping-Prozessen erreichten Host und Client Welle 3, Level 6 und Exit 0. Beide zeigten Pistole und Löschwasser mit gebundenem Griff. Der Host protokollierte 896 und der Client 1.173 sichtbare Griffmesswerte. Der gemessene Höchstabstand betrug auf beiden Seiten 0,0000 cm. Beleg `Build/hero-grip-verified/coop/report.json`. Die Abnahme zwischen zwei physischen PCs steht aus.

Die lokale Prüffassung startet über `C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/work/GripRuntime/Windows/WiesbadenSurvivors2.exe`. Die Shipping-EXE hat SHA-256 `40246b9c7d5552827c3b07409a62e71172a613cf177b5d0c61894cee19aad6e1`. Die geprüften 24 Nutzdateien bauen auf dem vorhandenen Cook der CombatReadabilityPreview auf. Beleg `Build/hero-grip-verified/runtime-files.json`. Für die Griffarbeit sind keine weiteren Meshy-Credits angefallen.

### Einschläge an Deckung

- Für fliegende Spielerprojektile prüft der Server die gesamte Strecke des Simulationsschritts gegen die aktuellen Positionen der Arena-Hindernisse. Die direkten Gegnertreffer werden entlang dieser Strecke in ihrer tatsächlichen Reihenfolge verarbeitet. Ein Projektil mit Durchschlag kann mehrere Gegner vor dem ersten Deckungskontakt treffen.
- Automatische Projektilwaffen wählen unter den Zielen in Reichweite den nächsten Gegner, dessen Trefferfläche auf einer freien Bahn liegt. Der Einschlag hängt an der tatsächlichen Wandfläche. Ein kurzer bernsteinfarbener Fächer zeigt den Projektilkontakt. Der Löschstrahl erzeugt einen breiteren cyanfarbenen Spritzer. Beide Effekte werden mit der Richtung von der Wand weg über den bestehenden Netzwerkpfad übertragen.
- `-ws2covertrace` protokolliert serverseitigen Kontaktpunkt und Flächennormale. `-ws2coverproof=1` führt die kontrollierte Spielprüfung aus. `-ws2weaponfxshot=<absoluter Pfadstamm>` erfasst im Prüflauf Aufnahmen der neuen Effekte. Die Unreal-Automation `WS2.Combat.ProjectileCover.SweptContact` prüft unter anderem dünne und bewegliche Sperren, Streifkontakte und den nächsten von mehreren Treffern. Beleg `Build/cover-impact/editor-geometry.log`.
- Die fünf Fälle im entpackten Spiel nutzen 300 Gegner und eine echte Arenawand. Der schnelle Prüfschuss hat 340,525 cm Weg in einem Simulationsschritt mit einer 114,525 cm dicken Wand in der Bahn. Die freie Schussbahn und der Kontakt vor der Wand entziehen 8 LP. Beim Durchschlag verlieren beide vorderen Gegner je 8 LP, während der Gegner hinter der Wand volle LP behält. Die Koop-Rollen melden für beide Effekte dieselben Weltpositionen, Flächennormalen und Serverzeitstempel. Eine bewegliche Sperre traf beim ersten Versuchsaufbau früher auf die Schussbahn. Die wiederholbare Bildprobe hält die Geometrie für ihre fünf Vergleichsschüsse fest. Belege `Build/cover-impact/solo/report.json` und `coop/report.json`.
- Die separate dichte Trefferprobe erreichte 300 Gegner. Normal, kritisch und geblockt waren bei 298, 299 und 289 aktiven Gegnern sichtbar. Der beschleunigte lokale Koop-Lauf mit Prüfausrüstung endete nach dem Händler in Welle 19 mit dem Sieg über den Marktturm. Beide Rollen zeichneten den Abschussimpuls. Belege `Build/cover-impact/hit-feedback/report.json` und `sequence/report.json`.

### Klang beim Aufprall auf Deckung

- Spielerprojektile wählen am tatsächlichen Deckungskontakt zwischen trockenem Abpraller und Wasserspritzer. Der trockene Klang hat einen frühen Klick und 116 ms metallischen Ausklang. Der 190 ms lange Wasserspritzer beginnt mit einem breiten Wasserstoß und drei nachlaufenden Tropfen. Pro Klang gibt es drei deterministische Varianten. Der Gefechtsmix priorisiert Gegnertreffer und Warnungen. Kontakte einer Art werden für die Audioübertragung im Abstand von mindestens 90 ms für harte Treffer und 110 ms für Wasser gebündelt. Die visuellen Kontakte werden je Projektil erzeugt.
- Die Windows-Deckungsprobe bestätigte alle fünf Kollisionsfälle bei 300 Gegnern im Solo- und lokalen Koop-Lauf. Die prozessgebundenen WASAPI-Aufnahmen bestätigten den trockenen Kontakt, den Abpraller nach einem durchdringenden Gegnertreffer und den Wasserspritzer auf Host und Client. Die normierte Übereinstimmung mit den PCM-Vorlagen lag über alle drei Aufnahmen zwischen 0,728 und 0,978. Der Nachweis für den gleichzeitig hörbaren Gegnertreffer filtert nur in der Auswertung tiefe Frequenzen heraus. Die Hörprobe ist unverändert. Zwei Fälle ohne Deckungskontakt und die alte kontrollierte Shipping-Fassung blieben unter der Prüfschwelle. Belege `Build/weapon-cover-audio-verified/retry-solo/cover_audio_report.json`, `current-coop/cover_audio_report.json` und `baseline-solo/cover_audio_report.json`.
- Das separate 300-Gegner-Gefecht mit Löschwasser am Warmen Damm protokollierte zwölf Deckungskontakte. Acht lösten einen Klang aus, vier kurze Wiederholungen wurden gebündelt. Normaler Treffer, Block und Krit blieben bei 298, 278 und 290 Gegnern sichtbar. Alle fünf vorhandenen Unreal-Kampftests bestanden. Belege `Build/weapon-cover-audio-verified/dense/report.json`, `dense/events.trace` und `combat-automation.log`.
- Die geprüfte Windows-EXE im festen Spielordner hat SHA-256 `39f832975ff8d55deff42c2e11556fa6858334f01264abf82565e312e9b23142`. Die 24 abgeglichenen Nutzdateien verwenden den bestehenden Cook der CombatReadabilityPreview. Beleg `Build/weapon-cover-audio-verified/runtime-files.json`.

### Waffenklang der Startausrüstung

- 14 eigene prozedurale Klangprofile mit je drei deterministischen PCM16-Varianten bei 22.050 Hz. Die Takes dauern 68 bis 237 ms. Kurzes mechanisches Feedback begleitet die Pistole und MP. Die Schrotflinte hat einen breiteren Impuls, Tesla kurze Entladungen, der Löschwasserstrahl Ventil und Strömung, und der Vorschlaghammer einen tiefen Anschlag. Katalogwaffen ohne eigenes Profil verwenden den Klang ihrer Waffenfamilie. Die Klänge wurden lokal erzeugt.
- Der Server sendet den gewählten Klang aus dem regulären Angriff. Auf der Autorität wird die PCM-Auswahl bei der Ausrüstung vorbereitet, auf dem Client beim Wechsel der sichtbaren Waffen-ID. Pro Figur teilen sich Schüsse über ihre Waffen hinweg 50 ms Mindestabstand. Die Gefechtsgruppe behält höchstens sechs Stimmen und wird für Warnsignale um 9 dB abgesenkt.
- Im entpackten Paket lieferte `-ws2weaponaudioproof=3 -ws2quit=33 -ws2audiomixtrace=1` nacheinander alle 42 tatsächlichen Waffenangriffe. Jede aufgezeichnete Wellenform stimmt mit ihrer zugeordneten Quellvariante überein. Die normierte Korrelation lag zwischen 0,923 und 1,000. Der Kontrolllauf mit `-ws2audiomix=legacy` spielte bei allen 14 Waffen den bisherigen gemeinsamen Schussklang.
- Die Gefechtsprobe erreichte 300 Gegner. Die Trefferformen erschienen bei 298 aktiven Gegnern für normale Treffer, 294 für Blocks und 291 für Krits. Alle acht Bosswarnungen waren mit beiden Pulsen im Mitschnitt zu sehen und lösten je eine Absenkung um 9 dB aus. Die Aufnahme erreichte −17,74 dBFS Spitze ohne Clipping oder gemeldete Aufzeichnungslücken. Der Loopback-Koop bestätigte Pistole und Löschwasserstrahl in beiden prozessgebundenen Mitschnitten bis Welle 3. Die Prüfung bindet beide Klänge an die Startfiguren, weil der Host im späteren Shop selbst einen zusätzlichen Löschwasserstrahl kaufen kann. Ein frischer Wiederholungslauf bestätigte die Zuordnung und Welle 3 auf beiden Seiten erneut.
- Das Runtime-ZIP enthält 24 Dateien und hat 219.789.235 Byte. SHA-256 `b0fbbb8e0c82f92d4b55f528e4ba250dbecd8d2eed12ca069efde8fd6174ba26`. Staging-Manifest, die drei ZIP-Manifeste und die Prüfsumme der Runtime wurden geprüft. Die Hörprobe kombiniert je eine verifizierte Ausgabe aus dem Windows-Mitschnitt und hebt den Gesamtpegel einheitlich an.

### Adaptiver Score am Warmen Damm

- Ein eigenes 30-Sekunden-Stück bei 128 BPM liegt als vier synchrone Spuren in `Content/Data/Music/`. `Art/scripts/build_warmerdamm_music.py` reproduziert die PCM-Quellen. Der prozedurale Unreal-Stream hält alle Spuren auf einem gemeinsamen Abspielcursor.
- Gegnerdichte und Bossstatus blenden Stimmen auf dem nächsten Beat ein. Shop und Solo-Pause nehmen den Puls mit kurzen Blenden zurück. Bosswarnungen können die Musik um 7,5 dB absenken. Gefechtsklänge und UI haben eigene Signalwege.
- `MUSIK AN/AUS` ist im Hauptmenü und in der Solo-Pause verfügbar. Die Einstellung wird lokal gespeichert. `-ws2music=0` schaltet die Musik für einen Prüflauf ab. Die isolierte Waffen-Audio-Matrix bleibt ebenfalls ohne Musik, damit die Varianten vergleichbar bleiben.
- Die prozessgebundene WASAPI-Prüfung der StarterArsenalPreview bestätigte alle sechs Arrangements und das Weiterlaufen über den Loop-Übergang. Die kleinste Korrelation mit den erwarteten Spuren lag bei 0,9964. In der dichten Welle lösten acht Bosswarnungen die Musikabsenkung aus. Über sieben auswertbare Zyklen maß der Mitschnitt rund −7,63 dB. Der Standardlauf bestätigte 21/21 Spawns in Welle 1 und den hörbaren Shop-Wechsel. Bei ausgeschalteter Musik erkannte der Mitschnitt 13 getrennte Löschwasser-Angriffe. Die echte Solo-Pause hielt den Pausenmix über 1,5 s. Belege `Build/arsenal-feel/starter-arsenal-music-fixture-dense.json` und `starter-arsenal-music-normal.json`.

### Framezeiten beim Gefechtsstart

- Im selben entpackten Armory-Paket erreichte der 720p-Offscreen-Lauf mit 300 Gegnern ohne Bildaufnahmen und Detailtrace ein Maximum von rund 8,0 ms nach dem vom damaligen Spiel gemeldeten Warmlauf. Mit drei Treffermarkern, Waffeneffekt-Aufnahmen und Detailtrace waren es 101,2 ms. Ein früherer Einzeltrace weist 107,49 ms zwischen zwei aufeinanderfolgenden Frame-Ereignissen aus, mit der Block-Aufnahme dazwischen. Das sichtbare Trefferfeedback blieb in den Bildläufen vollständig. Beleg `Build/frame-times/shipping-capture-ab.json`.
- Ohne Screenshots fiel im Editor ein separater Frame mit 159,05 ms beim ersten regulären Wasserschuss auf. Der erstmals ausgeführte Aufbau der Effektkomponenten beanspruchte in diesem Frame 150,24 ms. Die gemeinsamen Waffenmaterialien und die drei Grundformen werden jetzt beim Arenaaufbau aufgelöst und als Unreal-Objektreferenzen gehalten. Individuelle Komponenten entstehen weiter erst beim Gebrauch. Im wiederholten Editorlauf lag der Effektaufbau maximal bei 0,253 ms und der gesamte zugehörige Frame bei 2,43 ms. Der Versuch mit 300 Gegnern lag beim Effektaufbau bei maximal 0,417 ms. Der Ladeabschnitt vor dem ersten Spieltick ist außerhalb dieser Zeitmessung. Belege `Build/frame-times/editor-before.json`, `editor-preloaded.json` und deren CSV-Dateien.
- Die Startzeit wird als `double` gespeichert. Die vorherige Konvertierung der absoluten Plattformzeit zu `float` verschob den Zeitnullpunkt um bis zu rund eine Sekunde. Die direkten Scope- und Frameintervall-Differenzen der früheren Messungen wurden bereits in doppelter Genauigkeit erfasst.
- Für kurze Solo- oder Host-Proben schreiben `-ws2frameproof -ws2quit=19` beim automatischen Beenden `Saved/WS2/frame_proof.csv`. Die CSV enthält Wandzeit pro Tick, aktive Gegner, bekannte Screenshot-Anforderungen und CPU-Zeiten für Navigation, Kollisionsauflösung, Projektilsimulation, Gegnerrendering, Komponentenaufbau und Trace-Schreibvorgänge. Verschachtelte Zeiten sind in den übergeordneten Spalten enthalten. Für reine Zeitmessungen `-ws2shot=-1` setzen und die separaten Screenshot- und Detailtrace-Optionen weglassen. Die kurze Messung erfasst den Einstieg der ersten Welle.

- `0.2.0-CombatFramePreview` wurde gebaut, gepackt und entpackt geprüft. Der Effektaufbau beanspruchte in der Shipping-Messung höchstens 0,216 ms in Welle 1 und 0,133 ms im dichten Lauf. Nach zwei Sekunden lag das 99. Perzentil der Wandzeit pro Frame bei 2,70 bzw. 3,44 ms. Ein einzelner W1-Start enthielt 933,67 ms vor dem ersten Gegner und ein späteres Intervall von 126,08 ms. Die gemessenen Waffen-, Gegner- und Trace-Abschnitte wiesen in beiden Intervallen zusammen nur Bruchteile einer Millisekunde aus. Separater Spieleffekt-Bildlauf, vollständige Welle 1 und Loopback-Koop bestanden. Die Wiederholung im selben Shipping-Paket erreichte 80,29 ms während der ersten beiden Sekunden und 7,90 ms danach. Der 934-ms-Ausreißer trat dabei nicht erneut auf. Die 720p-Offscreen-Werte beziehen sich auf diesen Rechner. Beleg `Build/frame-times/shipping-w1-repeat.json`.
- Das frühere Runtime-ZIP der CombatFramePreview enthält 24 Dateien und hat 219.785.812 Byte. SHA-256 `a2b2c1966ccb8706b26f3164acac24ab5940883b77eea8742dc3f09854afcdea`. Das Staging-Manifest, die drei ZIP-Manifeste und die Prüfsumme des ausgegebenen Runtime-ZIPs wurden verifiziert.

### Framezeiten in der dichten Gegnerwelle

- Das räumliche Gitter verwendet Zellpuffer bei jedem Neuaufbau erneut. Die Trennung und die abschließende Überlappungsmessung teilen sich ihren Abfragepuffer. Der neue Unreal-Test prüft die Reihenfolge über negative Zellkoordinaten, mehr als acht Gegner in einer Zelle und einen Reset mit erneut belegter Zelle. Er und die Deckungskollision `SweptContact` bestanden. Beleg `Build/combat-frame-pacing/pool-automation.log`.
- Je zwei abwechselnde Läufe pro Fassung nutzten Leonidas am Warmen Damm bei 1280 × 720 offscreen, mit bis zu 300 Gegnern, Prüfunverwundbarkeit, ohne Ton und ohne Bildaufnahmen. Für Frames ab Sekunde 2 mit 280 bis 295 aktiven Gegnern sank der Median der auf dem Game Thread gemessenen Gegnertrennung von 0,604 auf 0,594 ms. Der Median der gesamten Framezeit lag bei 1,671 und 1,696 ms, das 99. Perzentil bei 2,269 und 2,377 ms. Ein Gewinn bei der gesamten Framezeit ist damit offen. Beleg `Build/combat-frame-pacing/interleaved-pool/report.json`.
- Eine Variante mit Inline-Speicher pro Zelle wurde verworfen. Ein Lauf hatte eine Startspitze von rund 771 ms, der zweite lag beim Trennen in der Nähe der Kontrollläufe. Beleg `Build/combat-frame-pacing/interleaved/report.json`.
- Die separate Bildprobe erreichte 300 Gegner. Normaler Treffer, Block und Krit erschienen bei 298, 291 und 289 aktiven Gegnern. Im lokalen Loopback-Koop bestätigten Host und Gast 421 unterschiedliche übereinstimmende Panzer-Snapshots. Belege `Build/combat-frame-pacing/pool-dense/report.json`, `pool-coop/coop-tank-heading.json` und `pool-coop-report.json`.
- Editor und Shipping wurden im selben Checkout gebaut. Die Laufzeitprobe verwendet die neue Shipping-EXE mit SHA-256 `e7ee063c9c787e56722ada0f989882fc6c496bc891954d1fff5158c165e45445` und die bereits geprüften Daten der TankSteeringPreview. Die SHA-256-Liste bestätigt identische Bytes für alle 20 übrigen Dateien im Windows-Verzeichnis. Für einen frischen Cook fehlte der freie Cache-Platz. Beleg `Build/combat-frame-pacing/runtime-pool.json`.

### CPU-Zeit für Waffeneffekte bei 300 Gegnern

- Funken, Wasserspritzer und kurze Mündungsblitze verwenden pro Bild dieselbe Kameraprojektion für die Schutzflächen und Sprite-Eckpunkte. Die inverse Matrix entsteht bei Bedarf einmal je Bild. Der Renderer projiziert die Schutzflächen nur bei aktiven Einschlägen oder Mündungseffekten.
- Der A/B-Vergleich umfasste vier abwechselnde Läufe mit beiden Projektionspfaden in derselben Shipping-EXE. Alle erreichten 300 Gegner in der Spitze. Die vergleichbaren Stichproben lagen ab Sekunde 2 bei 280 bis 295 aktiven Gegnern. Am Warmen Damm lief Leonidas bei 1280 × 720 im Offscreen-Modus auf einem Ryzen AI 7 350 mit Radeon 860M, mit Prüfunverwundbarkeit, ohne Ton und ohne Bildaufnahmen. Die alte Projektion maß 0,3177 und 0,1631 ms im 95. Perzentil der CPU-Zeit für Waffeneffekte. Die neue maß 0,0226 und 0,0217 ms. Im zweiten Paar lag das 95. Perzentil der gesamten Framezeit bei 2,00 und 2,01 ms. Der erste alte Lauf hatte zusätzlich ein 41-ms-Intervall. Belege `Build/weapon-effect-performance-verified/initial-projection-ab-report.json` und `frame-times/`.
- Die Bildprobe meldete in beiden Szenen identische Positionen der Effekt-Sprites, Schutzflächen und Trefferzeichen. Im frühen Bild sind alle 18.984 Pixel im Wirkungsbereich einschließlich Rand gleich. Im dichten Bild sind fünf von sechs Sprite-Rechtecken pixelgleich. Im sechsten variierten 17 dunkle Pixel um bis zu zwei RGB-Kanalstufen. Alle drei Trefferzeichen und die Nahkampfwarnung waren pixelgleich. Der strenge Vollbildvergleich schlug in beiden Szenen fehl. Ein Kontrollpaar mit identischem Projektionspfad zeigte ebenfalls Unterschiede auf 2.050 und 3.387 Pixeln, vor allem im HUD und in der Arena. Belege `Build/weapon-effect-performance-verified/visual-pixel-localization.json`, `visual-aa-report.json` und `visual-without-taa-report.json`.
- Die separate Gefechtsprobe erreichte ebenfalls 300 Gegner. Normaler Treffer, Block und Krit waren bei 298, 288 und 289 aktiven Gegnern erkennbar. Im lokalen Loopback-Koop erreichten Host und Client Welle 3, Level 6 und Exit 0. Beide zeigten die Mündung von Dienstpistole und Löschwasserstrahl sowie Wasser-Einschläge und protokollierten Verschiebungen und kompakte Effekte. Belege `Build/weapon-effect-performance-verified/dense/report.json` und `coop/report.json`.
- Editor und Shipping wurden im Projekt gebaut. Alle fünf Unreal-Tests unter `WS2.Combat` bestanden. Die neue lokale Prüffassung startet über `E:/WS2-Performance-8bca0768/Runtime/Windows/WiesbadenSurvivors2.exe`. Die Shipping-EXE hat SHA-256 `96d301c688ec0c7c9877de79588b445a8d0ffeb029bbe3faf767504fb71d05cf`. Alle 24 Nutzdateien sind mit dem Manifest abgeglichen. Die EXE wurde auf E: verlustfrei NTFS-komprimiert, der logische Hash blieb gleich. Der Cook stammt aus der CombatReadabilityPreview. Belege `Build/weapon-effect-performance-verified/combat-automation.log`, `runtime-files.json` und `runtime-compression.json`. Es sind keine weiteren Meshy-Credits angefallen.

### Wegweiser am Warmen Damm

Der Wegweiser steht am Promenadenrand bei Weltkoordinaten `(-139,29; -615; 0) cm`. Er ersetzt dort eine Leuchte und hat keine Kollision. Die übrigen Arena-Objekte verwenden das Arena-Farbmaterial. Fehlt das Mesh, lädt der Aufstellcode die ursprüngliche Leuchte als Rückfall.

- Quelle `Art/Export/Arena/Warmerdamm/SM_Warmerdamm_Wayfinder.glb`. Nach der Aufbereitung in Blender 5.2.1 hat das Mesh 2.508 Dreiecke, einen mittigen Bodenpivot und drei eingebettete PBR-Texturen. Unreal misst `100 × 48,583 × 89,902 cm`. Der Asset-Pfad lautet `/Game/Art/Arena/Warmerdamm/SM_Warmerdamm_Wayfinder`.
- Meshy-Aufgaben `01a22250-d959-7776-835a-45ab52bf86a9` (`gpt-image-2`, 9 Credits) und `01a22251-d01d-765e-ab10-86a9383a809d` (`meshy-t2.5` mit `meshy-7`, 2K-PBR, 15 Credits). Verbrauch 24 von 2.000, verfügbar im Projektkontingent 1.976. Die Referenz wurde für das Projekt erzeugt.
- Gezielter Import mit einer Quelle, 0 Fehlern und 0 Warnungen. Ein separater Unreal-Prozess hat Mesh, Bodenpivot, Material und drei referenzierte Texturen erneut geladen. Belege `Build/wayfinder_import_report.json` und `Build/wayfinder_asset_verified.json`.

### Trefferfeedback unter Last

Zwei frische D3D12-Solo-Läufe mit Leonidas am Warmen Damm. Der Proof-Modus startete Welle 1 mit 300 lebenden Gegnern, darunter 28 Gegnertypen, und aktivierte Unverwundbarkeit. Beide Läufe meldeten `Wayfinder=1` und beendeten sich regulär nach 24 s.

| Lauf | Beobachtung |
| --- | --- |
| GPU-Aufnahme zur Welle, `Build/wayfinder_dense_wave.log` | Der Wegweiser und sein Kartenmotiv sind am linken Promenadenrand sichtbar. Der Frame bei 14 s zeigt 284 Gegner und Teile der Spielerfigur unter gegnerischen Meshes. Die Offscreen-Aufnahme ist 1280 × 720. |
| Lauf ohne Screenshot, `Build/wayfinder_dense_wave_audio.log` und `Build/wayfinder_dense_wave_audio_trace.log` | Bei 18 s 256 lebende Gegner und 177 registrierte Treffer. Im gesamten Lauf 21 Hitstop-Aktivierungen von 20 ms und 72 Auslösungen des Trefferklangs an ein aktives, nicht stummes Audiogerät. Bei 23 s in Welle 2 insgesamt 210 Treffer. |

Trefferklang und kritischer Hitstop sind technisch ausgelöst worden. In der dichten Gruppe bleibt die visuelle Reaktion schwer zu lesen. Im Ausgangsstand verwendete der Code denselben Skalierungsimpuls bei abgewehrten, normalen und kritischen Treffern. Die Zähler des Proof-Modus unterscheiden Block und HP-Schaden nicht. Dieser Ausgangsbefund führte zur Spielermarkierung und den getrennten Trefferformen im folgenden Abschnitt.

Reproduktion aus dem Projektordner mit dem aktuellen Editor-Build. Logs und Traces vor jeder Wiederholung unter neuen Namen ablegen.

```powershell
$ue = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe'
$project = (Resolve-Path 'WiesbadenSurvivors2.uproject').Path
$out = (Resolve-Path 'Build').Path
& $ue $project 'L_Arena?autostart=1?arena=warmerdamm?hero=leonidas' -game -RenderOffscreen -unattended -nosplash -NoLiveCoding -NoVSync -ForceRes -ResX=1920 -ResY=1080 -ws2arena=warmerdamm -ws2full=1 -ws2alltypes=1 -ws2perf=272 -ws2invuln=1 -ws2shot=-1 -ws2quit=24 "-abslog=$out/wayfinder_dense_wave_repeat.log" "-ws2trace=$out/wayfinder_dense_wave_repeat_audio.log"
```

Dieser ursprüngliche Wegweisertest lief aus dem Unreal-Checkout. Die späteren Shipping-Prüfungen stehen bei den jeweiligen Spielversionen.

### Spielermarkierung und Trefferformen

Das lokale Slate-HUD markiert den eigenen Pawn mit einem hellen Pfeil und einer dunkel eingefassten offenen Kontur. Die Markierung liegt über der Gegnermenge und den normalen Statuskarten. Im Shop, in der Pause und beim Wechsel aus dem laufenden Spiel setzt sie aus. Im Koop rendert jeder lokale Controller die Markierung über seiner eigenen Figur. Der Client stellt die Arena-Kamera nach Unreals Wechsel zur Pawn-Ansicht beim Besitzwechsel wieder her.

Die Trefferform folgt dem tatsächlichen Ergebnis nach Schild und Rüstung. Zwei erhöhte cyanfarbene Balken zeigen einen ganz abgewehrten Treffer. Ein heller diagonaler Strich zeigt normalen HP-Schaden. Ein bernsteinfarbenes Kreuz und der vorhandene kurze Hitstop kennzeichnen einen kritischen Treffer. Schadensberechnung, Trefferklang und das Netzwerkfeld für den Trefferimpuls bleiben strukturell erhalten. Mehr als acht Marker pro Trefferart werden in einem Bild nicht gezeichnet. Tödliche Treffer behalten die bisherigen Kill-Signale.

- Vergleich bei 14 s im selben 300-Gegner-Setup. Vorher bei 266 Gegnern kaum auszumachen, danach bei 265 Gegnern durch Pfeil und Kontur sofort lokalisierbar. Belege `Build/ws2_combat_before.log`, `Build/ws2_combat_final.log` und die Vorher-/Nachher-Bilder.
- Synchronisierte Einzelaufnahmen zeigen normalen Treffer bei 298 Gegnern, Block mit zwei sichtbaren Balken bei 296 und Krit bei 290. Unreal protokolliert die Bildschirmposition und den Treffer-Typ in `Build/ws2_combat_final.log`. Bei 18 s im selben Lauf 10 abgewehrte, 135 normale und 23 kritische Trefferereignisse.
- `-ws2hitfeedbacktrace` protokolliert die Rückmeldungen. `-ws2hitfeedbackshots=<absoluter Pfadstamm>` schreibt ein Bild je Trefferart. `-ws2locatorshot=<absoluter Pfadstamm>` fordert im Spiel eine HUD-Aufnahme an. Mit `-ws2netverify=1` wartet die HUD-Aufnahme auf zwei Spieler. Bilder am passenden Bildschirmort prüfen.

Lokaler Koop-Test nach dem Kamera-Fix: zwei unabhängige rendernde Prozesse auf einem PC, jeweils `RESULT PASS`, zwei Spieler und Welle 3. Host markiert Slot 0, Client Slot 1. In beiden PNGs liegt der Pfeil an der protokollierten Position der eigenen Spielfigur. Der Client hat alle drei Ereignisformen gezeichnet. Belege `Build/ws2_combat_lan_camera_host.log`, `Build/ws2_combat_lan_camera_client.log` und die HUD-Aufnahmen aus demselben Lauf. Die Client-Aufnahme entstand unmittelbar beim Einstieg, während das HUD noch seine Anfangswerte zeigte.

### Bildschirmsteuerung und Kameraführung

- Die Bewegungsachsen orientieren sich an der Arena-Ansicht. W und Pfeil hoch bewegen die Figur im Bild nach oben. D und Pfeil rechts bewegen sie nach rechts. Der linke Stick, die lokale Vorhersage im Koop und der Ausweichschritt verwenden dieselbe Zuordnung.
- Die Kamera folgt der eigenen Figur mit geglättetem Vorlauf aus Blick- und Laufrichtung. Ihre Bildgrenzen berücksichtigen das aktuelle Fensterformat. Der vertikale Maßstab bleibt beim Wechsel vom normalen zum breiten Fenster gleich. Unter Gegnerdruck kann die Kamera weiter aufziehen. Die Begrenzung für die Spielfigur berücksichtigt auch den aktuellen Zoomimpuls und die Erschütterung.
- Wenn ein Boss aktiv ist, verschiebt sich der Ausschnitt zum gemeinsamen Gefechtsbereich. Ein Boss am gegenüberliegenden Arenarand kann außerhalb des Bilds liegen. Die Kameras von Host und Client erhalten die Bossposition direkt aus den Weltkoordinaten der Gegnerverwaltung. Treffererschütterungen werden beim Übergang von der Arena zur Kamera auf Weltkoordinaten abgebildet.
- `-ws2camerainputproof=1` speist Tastatur- und Stick-Ereignisse über Unreals normalen Eingabepfad ein. Der Prüflauf misst Bewegungsrichtung und Bildausschnitt anhand der tatsächlichen Sichtmatrix und setzt danach die Thermalquelle als Bossziel. Beim ersten 720p-Lauf stimmten alle neun Eingabefälle. Die Bossprüfung fand eine doppelte Koordinatenumrechnung, die das Ziel außerhalb des Bilds versetzte.
- Die korrigierte Shipping-Fassung bestand alle 27 Eingabefälle in 16:9, 4:3 und 21:9. Der vertikale Maßstab wich zwischen den drei Formaten um weniger als 0,01 % ab. Die Thermalquelle lag in allen drei Läufen rund 320 cm von der Figur entfernt. Im 720p-Gefechtslauf waren normaler Treffer, Block und Krit bei 298, 294 und 278 aktiven Gegnern im Bild. Belege `Build/camera-controls/`. Die Stick-Ereignisse stammen aus dem Unreal-Prüflauf. Der Test mit physischem Controller steht aus.
- Welle 1 lief regulär mit 21/21 Spawns. Je sechs Ausweichprüfungen bei 30 und 60 FPS bestanden. Der prozessgebundene Audio-Mitschnitt des dichten Bosswarnungs-Tests maß die Musikabsenkung bei −7,38 dB.

### Kamerafeedback im Koop

- Der Host bündelt gleichzeitige Treffer und Abschüsse zum jeweils stärksten Kameraereignis. Stärke und Weltposition bleiben dabei verbunden. Elite- und Bossabschüsse haben einen eigenen Impuls mit kurzem Zoom. Die Wirkung nimmt mit dem Abstand zur eigenen Figur ab. Beide Rollen verwenden denselben Ereignisursprung.
- **KAMERAEFFEKTE VOLL**, **REDUZIERT** und **AUS** stehen neben der Musik im Hauptmenü und in der Solo-Pause. Die Stärke liegt bei 100, 40 beziehungsweise 0 Prozent und wird im lokalen Spielprofil gespeichert. `-ws2impactmotion=full|reduced|off` überschreibt die Einstellung nur für den laufenden Prüfprozess.
- Im Solo zählt eine Echtzeitfrist für den kritischen Hitstop. Beim Bossabschuss lässt die Wellenlogik dem kurzen Kameraimpuls rund 0,39 s vor Shop oder Ergebnis. Beim Neustart übernimmt die Kamera die neue Figur ohne die bisherige Bossausrichtung.
- Im Koop bleibt die Simulation während der Impulse bei normaler Geschwindigkeit. `-ws2cameraimpacttrace` protokolliert Versand, lokale Anwendung und erste sichtbare Kameraverschiebung. `-ws2cameraimpactproof=1` löst im Netzwerktest je einen Elite- und Bossabschuss aus. Dabei fällt im selben Frame jeweils ein gewöhnlicher Gegner an einer anderen Position.
- In der dichten Warmer-Damm-Prüfung erreichte der Gegnerbestand 300. Die drei Einzelaufnahmen zeigen den normalen Treffer bei 298, den Krit bei 291 und den Block bei 282 aktiven Gegnern. Zehn vollständig gemessene Zeitstopps für normale kritische Treffer dauerten 20,1 bis 21,8 ms und kehrten jeweils zur normalen Spielgeschwindigkeit zurück. Ein Lauf mit einem schwarzen 3D-Bild beim frühen Screenshot wurde verworfen. Belege `Build/coop-impact/dense-check.json` und `hit-feedback.png`.
- Im getrennten Audiolauf waren acht Bosswarnungen mit zugehöriger Musikabsenkung hörbar. Sieben auswertbare Zyklen ergaben −7,43 dB im prozessgebundenen WASAPI-Mitschnitt. Beleg `Build/coop-impact/dense-music.json`.
- In der Innenstadt bestätigte das entpackte Spiel zwei echte Bossabschüsse. Gegen den Kurhaus-Koloss in Welle 19 zeigt der Solo-Trace den Kameraimpuls, das Ende des Zeitstopps und danach den Level-up-Shop. In Welle 20 folgt auf den Abschuss des Marktkirchen-Turms das Siegbild. Die Prüfläufe sprangen in die jeweilige Welle, verwendeten Ranger mit Testgegenständen, Unverwundbarkeit und 600 Boss-LP. Die ersten Läufe mit der Startausrüstung von Leonidas erreichten die Abschüsse im Zeitfenster nicht. Belege `Build/coop-impact/boss-shop.json` und `boss-victory.json`.
- In der CoopImpactPreview zeigten beide Kameras gegen den Kurhaus-Koloss denselben Bossimpuls vor dem jeweiligen Auslösen des Shop-Tons. Der Client protokollierte Händlerkarten erst, wenn der Aufnahmepfad das HUD neu mit dem Spielzustand verband. Die ShopFlowPreview hält diese Bindung über `BeginPlay` hinweg. Im nativen Wiederholungslauf folgten bei beiden Rollen je drei Karten auf den Kameraimpuls. Belege `Build/shop-flow/before-native-hud.json` und `boss-shop-720.json`.

### Lesbares Trefferfeedback im Gedränge

Trefferformen liegen im normalen Blickwinkel entlang ihrer Kamerastrahlen oberhalb der dicht gestaffelten Gegner. Die obere Fläche liegt bei mindestens 215 cm. Wenn die Zielgeometrie höher ist, liegt die Markierung 5 cm über ihrem bisherigen Anker. Länge, Breite und Position werden gemeinsam entlang der Sichtstrahlen skaliert. Die helle Füllung und die dunkle Kontur liegen auf getrennten Ebenen. Für andere Kamerawinkel gibt es eine Platzierung an der Referenzhöhe.

Der helle Strich steht für normalen LP-Schaden, zwei cyanfarbene Balken für den Block und das bernsteinfarbene Kreuz für den Krit. Die drei Formen werden auf Host und Client aus der jeweiligen Trefferklassifizierung gezeichnet. Pro Typ sind bis zu acht Marker gleichzeitig sichtbar.

`-ws2impactproof=1 -ws2impactproofshots=<absoluter Dateistamm>` startet den kontrollierten Bildvergleich am Warmen Damm. `-ws2legacyhitfeedback` schaltet für den Vergleich auf die bisherige Darstellung. `-ws2hitfeedbacktrace` protokolliert im regulären Gefecht den Bildschirmanker und den Versatz.

Der Vergleich stellt pro Trefferform dieselbe Szene mit und ohne einen neutralen Vordergrundkörper von 190 cm Höhe dar. Kamera, Gegnerposition und Markierungsanker sind zwischen den beiden Renderpfaden gleich. Im Editor waren unter Verdeckung beim bisherigen Pfad keine farbigen Markerpixel messbar. Bei der neuen Darstellung blieben 129 von 130 Blockpixeln, 28 von 28 normalen Trefferpixeln und 79 von 83 Kritpixeln sichtbar. Der protokollierte Versatz betrug 0,0000 Pixel. Farbschwellen und Bildausschnitte stehen im Prüfreport. Beleg `Build/impact/editor-comparison.json`.

Im entpackten Windows-Paket blieben unter derselben Verdeckung 180 von 180 Blockpixeln, 34 von 35 normalen Trefferpixeln und 104 von 106 Kritpixeln sichtbar. Beim bisherigen Pfad zählte die Auswertung unter Verdeckung in allen drei Fällen 0 Pixel. Der Bildschirmanker blieb in beiden Windows-Aufnahmen auf 0,0000 Pixel Versatz. Ein erster bildloser Offscreen-Lauf und ein GPU-Startabbruch wurden verworfen. Die ausgewerteten Aufnahmen stammen vom selben geprüften ZIP. Belege `Build/impact/windows-comparison.json` und `windows-comparison.png`.

Im separaten gemischten Gefecht erreichte der Gegnerstand 300. Der Renderer zeichnet normalen Treffer, Block und Krit bei 298, 288 und 292 Gegnern auf. Im regulären Solo-Prüflauf erschienen alle 21 Gegner der ersten Welle bei verwundbarer Spielfigur. Der lokale Koop-Test erreichte Welle 3. Belege `Build/impact/windows-dense.json`, `windows-wave1.json` und `windows-coop.json`.

### Gleichzeitige Trefferzeichen und Nahkampfwarnungen

Die gelben Pixel in verworfenen früheren Normal-Trefferaufnahmen stammten von der Läuferwarnung. Der Trace setzte den ersten Krit später an. Bei benachbarten Trefferankern konnten sich die Zeichen zudem überlagern. Die Anzeige reserviert jetzt den lokalen Spielermarker, sichtbare Nahkampfwarnungen und bereits platzierte Trefferzeichen. Bei belegter Fläche prüft sie Versatzpositionen auf ihre tatsächlich projizierte Fläche. In 720p liegt die Obergrenze bei 32 Pixeln. Ein frei sichtbares Zeichen oder ein Zeichen ohne erreichbaren freien Platz bleibt an seinem Ziel. Form und Farbe entsprechen weiterhin dem Trefferergebnis.

- Der kontrollierte Shipping-A/B-Vergleich am Warmen Damm setzte in beiden Varianten 300 Panzer und dieselben Gegnerpositionen ein. Bei Tick 30 waren 279 Panzer sichtbar, bei Tick 180 waren es 285. An beiden Zeitpunkten überlagerten sich im alten Pfad alle drei Trefferzeichen und die Läuferwarnung. Mit der neuen Platzierung blieben Strich, Blockbalken, Krit-Kreuz und Warnung getrennt. Ihre Spielwelt-Anker lagen in beiden Varianten gleich. Der größte Anzeigeversatz betrug 32 Pixel. Der erste alte Offscreenlauf zeigte eine unvollständig gerenderte Arena und ging nicht in die Messung ein. Belege `Build/hit-spacing-refined/visual/report.json` und `comparison.png`. Für den Vergleich schalten `-ws2impactcluster` die kontrollierte Szene und `-ws2legacyhitstack` die alte Platzierung ein. `-ws2hitspacingtrace` protokolliert die Positionen auch im regulären Spiel.
- Der getrennte Shipping-Sololauf mit 300 Startgegnern zeigte einen normalen Treffer bei 298, einen Block bei 292 und einen Krit bei 289 lebenden Gegnern. Der Trace erfasste 1.621 verschobene Zeichen in Einzelbildern, maximal 28 Pixel, und in diesem Lauf keinen ungelösten Konflikt. Beim isolierten Verdeckungstest blieben 97,1 bis 100 Prozent der sichtbaren Markerpixel erhalten. Dessen maximale gemessene Ankerverschiebung lag bei 0,0001 Pixel. Belege `Build/hit-spacing-refined/dense/report.json` und `isolated/report.json`.

- Im lokalen Koop mit zwei getrennten Shipping-Prozessen erreichten Host und Client Welle 3, Level 5 und 464 abgeglichene Gegnersnapshots. Beide verschoben normale Trefferzeichen, der Host in 510 protokollierten Einzelbildern und der Client in 32. Die verbleibenden als Konflikt protokollierten Anker lagen außerhalb des jeweiligen 720p-Bildes. Block und Krit wurden in diesem Koop-Ablauf nicht ausgelöst. Die zwei beweglichen Deckungselemente lagen in der nach monotoner Zeit ausgerichteten Messung in je 376 Zeitpaaren innerhalb der Toleranz. Belege `Build/hit-spacing-refined/coop/coop-tank-heading.json`, `coop/hit-spacing.json` und `coop-report.json`.

Die lokale Prüffassung startet über `F:/WS2-HitSpacing-8bca0768/Runtime-refined/Windows/WiesbadenSurvivors2.exe`. Sie nutzt die geprüften Cook-Daten der CombatReadabilityPreview und eine neu gebaute Shipping-EXE mit SHA-256 `95f82f043042c53a4dabc21182a6d101d95f355a3f8549dfc77d526d21eedb82`. Die 24 Dateien der entpackten Prüffassung wurden abgeglichen. Der vollständige Paketstand steht unter Artefakte und Hashes. Für die Anzeigenarbeit fielen keine weiteren Meshy-Credits an.

### Spritzer, Funken und Mündungsfeuer am Trefferzeichen

Die ursprüngliche Normal-Trefferaufnahme enthielt einen erkennbaren weißen Strich. Im 17 × 17 Pixel großen Ausschnitt waren 31 weiße und 85 cyanfarbene Pixel messbar. Die damalige Zeile für den ersten Block lag später im Trace. Die kurze Wassermündung und der Wassereinschlag verwenden dieselbe Atlaszeile. Der frühere Trace erlaubte keine sichere Zuordnung des Cyanclusters zu einem der beiden Effekte. Belege `Build/weapon-motion-verified/final/dense-rejected/events.trace` und `hit_normal.png`.

Die Grafik schützt die projizierten Formen der Trefferzeichen und laufende Nahkampfwarnungen. Der Einschlagskern bleibt am Kontaktpunkt. Bei einer Überlagerung wird er kleiner und gedämpft. Die zwei seitlichen Spritzer oder Funken können sich bis zu 24 Pixel bei 720p versetzen. Die tatsächlich projizierte Position entscheidet über Abstand und Bildrand. Mündungsflammen werden in einer engen Situation zur Mündung hin kürzer und schmaler. Host und Client ermitteln die Schutzflächen mit ihrer jeweiligen Kamera und der aktuellen Warnzeit. Effektursprung, Atlasbild und Lebensdauer folgen dem ursprünglichen Ereignis.

Der kontrollierte Shipping-Vergleich am Warmen Damm nutzte dieselbe Binärdatei, Kamera und 300 Panzer in drei Aufnahmen je Zeitpunkt. In der dritten Aufnahme waren nur die beiden Effekt-Sprites ausgeblendet. In Tick 30 fielen die den Effekten zugeordneten Pixel über den Trefferzeichen von 15 auf 0. In Tick 180 fielen sie von 8 auf 4. Sowohl Wasser als auch Messingfunken blieben außerhalb der Schutzflächen sichtbar. Die Runner-Warnung behielt 708 beziehungsweise 604 Referenzpixel. Die Kontaktkerne bewegten sich auf höchstens 0,002 Pixel Messabweichung. Die größte Verschiebung eines Außenpartikels betrug 19,947 Pixel. Der erste alte Offscreenlauf zeigte eine unvollständig gerenderte Arena und ging nicht in die Messung ein. Prüfoptionen `-ws2impactcluster -ws2impactfxcluster`, Kontrolle `-ws2legacyimpactfx`, Bildreferenz `-ws2impactfxomit=all`. Belege `Build/weapon-impact-readability-verified/shipping/impact-fx-report.json` und `impact-fx-comparison.png`.

Editor und Shipping wurden im Projekt gebaut. Alle fünf Unreal-Kampftests bestanden. `WS2.Combat.ImpactSprite.Clearance` prüft freie Positionen, kollidierende Formen, die projizierte Rückprüfung, Sättigung und den Bildrand. Beleg `Build/weapon-impact-readability-verified/combat-automation.log`.

Im normalen Shipping-Gefecht mit 300 Startgegnern waren normaler Treffer, Block und Krit bei 298, 288 und 290 lebenden Gegnern erkennbar. Im Ausschnitt des Normalstrichs lagen 47 helle Markerpixel und keine cyanfarbenen Blockpixel. Der Trace erfasste in diesem Lauf alle drei Treffertypen ohne ungelösten Platzkonflikt zwischen Trefferzeichen. Die VFX-Auswertung erfasste 464 kollidierende Einschlag-Sprite- und 48 Mündungssprite-Proben. In engen Situationen blieben 185 kompakte, gedämpfte Einschlag-Sprites und 48 kompakte, gedämpfte Mündungs-Sprites in der Nähe ihrer ursprünglichen Form. Es handelt sich um Einzelbildproben und die Trace schreibt höchstens 512 kollidierende Sprite-Proben pro Prozess. Belege `Build/weapon-impact-readability-verified/dense/report.json` und `events.trace`.

Im lokalen Koop auf demselben Rechner erreichten beide Shipping-Prozesse Welle 3 und endeten mit Exit 0. Beide zeigten Pistolen- und Löschwasser-Mündungseffekte sowie Wasser-Einschläge. Beide Renderer protokollierten Verschiebungen und kompakte Effekte. Die getrennten Laufzeitfenster endeten bei maximal Level 7 auf dem Host und Level 6 auf dem Client. Belege `Build/weapon-impact-readability-verified/coop/report.json` und `impact-statistics.json`.

Die lokale Prüffassung startet über `F:/WS2-HitSpacing-8bca0768/Runtime-impact-contact/Windows/WiesbadenSurvivors2.exe`. SHA-256 der neuen Shipping-EXE ist `420890cb3c4b2a00ba8c1ef465e22bf82c5ecf4be0a24de5113637aa2785e6eb`. Der Stand nutzt den bereits geprüften Cook der CombatReadabilityPreview. Alle 24 Nutzdateien sind abgeglichen. Fünf vorhandene Cook-Container teilen sich die Dateidaten mit der geprüften älteren Laufzeit. Beleg `Build/weapon-impact-readability-verified/runtime-files.json`. Es sind keine weiteren Meshy-Credits angefallen.

### Gegnerumrisse und feindliche Geschosse

Normale Gegner werden gleichmäßig auf eine sichtbare Halbbreite von `max(1,25 × Kollisionsradius, 12 cm)` skaliert. Der Panzer geht von 42 auf 26,25 cm sichtbare Halbbreite bei einem Kollisionsradius von 21 cm. Die Brut geht von 30 auf 12 cm bei 8 cm Kollisionsradius. Bossdarstellung, Kollisionskreise, KI und Schadensberechnung verwenden ihre bestehenden Werte. `-ws2legacyenemyscale` schaltet für den Vergleich auf die alte Darstellung.

Feindliche Geschosse haben eine korallrote Raute mit dunkler Kontur. Die Raute sitzt optisch vor gewöhnlichen Gegnern. Die Projektion beider Schichten hält die sichtbare Mitte und ihre maximale Breite auf den Sichtstrahlen der ursprünglichen Geschossebene. Die Kollision bleibt rund. Flugbahn, Schaden und LAN-Daten verwenden weiter dieselbe Simulation. `-ws2legacyenemyshot` aktiviert für Vergleichsläufe die bisherige Kugel.

- A/B-Aufnahme mit demselben Editor-Build am Warmen Damm, beide PNGs bei 14,0 s, beide Läufe mit 300 Startgegnern. Die größte zusammenhängende Fläche der grauen Gegnerpalette im zentralen Messfenster fiel von 132.329 auf 24.183 Pixel, rund 81,7 %. Im ersten Bild waren 266 Gegner aktiv, im zweiten 272. Messfenster `x=390:965, y=124:600` bei 1280 × 720. Belege `Build/ws2_silhouette_legacy.log` und `Build/ws2_silhouette_candidate.log`.
- Reguläre Welle ohne injizierte Gegner, 8 aktive Gegner im Bild bei 8 s. Spieler und einzelne Gegnertypen sind lesbar. Beleg `Build/ws2_silhouette_normal_candidate.log`.
- Lokaler D3D12-Koop mit zwei Unreal-Prozessen und 276 aktiven Gegnern auf beiden Seiten. Host sieht Leonidas, Client Kiosk-Manni, jeweils mit eigener Markierung. Der Client meldete die drei Trefferformen und erreichte Welle 2. Der Screenshot zeigt den Warmen Damm und den replizierten Gegnerstand. Für diese Offscreen-Aufnahme baut der optionale Locator-Proof sein HUD aus dem aktuellen Modell neu auf. Belege `Build/ws2_silhouette_dense_release_host.log`, `Build/ws2_silhouette_dense_release_client.log` und beide Koop-PNGs.

### Animierter Panzer

Die erste Überarbeitung des Panzers führte `SM_TankArmored` mit vertieften Zwischenräumen, abgeschrägten Schultern und einer Gewichtsverlagerung nach vorn und hinten ein. Die Laufzeit bezieht Mesh, Atlas und Metadaten über denselben Schlüssel. Die sichtbare Halbbreite liegt bei 26,25 cm, der Kollisionsradius bei 21 cm. Der Panzer wird im regulären Wellenplan ab Welle 5 berücksichtigt.

- Quelle `Art/Source/enemy_tank_armored.blend`. `Art/scripts/bake_tank_armored.py` exportiert 356 Dreiecke und lineare Vertex-Animationsdaten mit 204 Spalten und 24 Frames bei 24 FPS. Der Laufzyklus dauert eine Sekunde. Die Kufen behalten Bodenkontakt. Gegenüber dem ursprünglichen Panzer belegt die Blender-Standpose bei gleicher Breite rund 19 % weniger helle Fläche.
- `Tools/import_armored_tank.py` ist der gezielte Import für das Paar. Mit `WS2_TANK_VERIFY_ONLY=1` und `WS2_TANK_IMPORT_REPORT` auf einen neuen absoluten JSON-Pfad prüft der Commandlet gespeicherte Assets. Import und anschließende Prüfung vom Datenträger bestätigten alle 1.068 gerenderten Dreiecksecken und 204 Atlas-Spalten, mit höchstens 0,049 Texel Abstand zur jeweiligen Spaltenmitte. Unreal importierte die Atlasdaten linear mit Nearest-Filter, ohne Mipmaps und mit Clamp. Eine FBX-Warnung zu Glättungsgruppen begleitete den erfolgreichen Import. Belege `Build/ws2_tank_import.log` und `Build/ws2_tank_persisted_verify.log`.
- `-ws2legacytank` wählt das frühere Mesh mit zugehörigem Atlas. `-ws2tankframe=6` und `-ws2tankframe=18` fixieren jeweils eine Animationsphase. Für Einzelgegner kann zum Beispiel `-ws2perf=4 -ws2perfarchetype=tank` gesetzt werden. So lassen sich Panzer in der normalen Arena-Kamera vergleichen. Bei kaltem Editorstart wird die gespeicherte Importgröße geprüft, damit der laufende Texturbau keinen falschen Rückfall auf das frühere Modell auslöst. Die gepackte Fassung prüft die tatsächlichen Laufzeitabmessungen.
- Derselbe Editor-Build rendert Phase 6 und 18 mit dem neuen Atlas sowie die frühere Form als Kontrolle. Beim 300-Gegner-Start sind nach 14 s 262 Gegner mit neuem Panzer und 267 mit früherem Panzer sichtbar. Im zentralen Ausschnitt `x=390:965, y=124:600` bei 1280 × 720 umfasst die größte zusammenhängende Fläche im untersuchten Grauton im neuen Bild 1.094 Pixel und im Kontrollbild 20.372 Pixel. Die Messung bezieht sich auf diese zwei Aufnahmen. Die neue Silhouette zeigt zwei sichtbare Zwischenräume. Belege `Build/ws2_tank_candidate_frame06.log`, `Build/ws2_tank_candidate_frame18.log`, `Build/ws2_tank_candidate_dense.log` und `Build/ws2_tank_control_dense.log`.
- Im dichten Lauf zeichnete Unreal einen normalen Treffer bei 298, Krit bei 287 und Block bei 288 aktiven Gegnern. Ein beschleunigter Standardlauf mit regulärer Gegnerauswahl erreichte Welle 6. Beleg `Build/ws2_tank_candidate_wave05.log`.

### Panzerlackierung und Kontrast in der Gegnerwelle

- Das einfarbige Panzermaterial behandelte die Katalogfarbe als lineare RGB-Werte. Die flachen, nach oben gerichteten Platten erschienen dadurch sehr hell. In der gemischten 300er-Prüfwelle starten gezielt 69 Panzer, davon 68 als Teil des Lasttests und einer aus der vollständigen Gegnertypenliste. Regulär gehört der Panzer ab Welle 5 zur Gegnerauswahl.
- `SM_TankFieldArmor` verwendet matte Schiefer- und Graphittöne, dunklere Kufen und kleine Kupfereinsätze. Die Blender-Quelle ist `Art/Source/enemy_tank_field_armor.blend`, der Generator `Art/scripts/bake_tank_field_armor.py`. Alle 204 Kontrollpunkte, Flächenecken und UV-Adressen entsprechen dem vorherigen Modell. Der 204 × 24 Pixel große Animationsatlas ist bytegleich. Die neue Palette hat 16 Farbtöne. Für die Arbeit fielen keine weiteren Meshy-Credits an.
- `Tools/import_enemy_vat_variants.py` mit `WS2_ENEMY_VARIANT_TARGET=tank_paint` importiert das Paar. Die getrennte Prüfung las alle 1.068 gerenderten Dreiecksecken und 16 Farbtöne aus den gespeicherten Paketen. Beim FBX-Import meldete Unreal eine Glättungsgruppenwarnung, der getrennte Prüflauf meldete 0 Fehler und 0 Warnungen. Belege `Build/tank-field-armor/verified/import.json` und `verify.json`.
- `-ws2legacytankpaint` schaltet auf die vorige einfarbige Variante mit derselben Geometrie und Laufanimation. `-ws2tankframe=0` und `-ws2tankframe=8` setzen feste Animationsphasen, `-ws2enemyvisualshots=<absoluter Pfadstamm>` protokolliert in der kontrollierten Welle auch die projizierten Panzermittelpunkte. Die neue Materialinstanz transformiert die lokalen Animationsversätze einmal mit der Modellgröße.
- Der Bildvergleich startete drei kontrollierte Läufe mit je 300 Panzern. Die dichte Aufnahme enthielt in allen drei Läufen 285 ins Bild projizierte Panzer. Positionen und Projektionen stimmten pro Aufnahmetakt überein. Im untersuchten Bereich sank die Zahl der Pixel mit kodierter Helligkeit ab 145 und Kanalspreizung bis 42 von 167.138 auf 169. Der Median der bisherigen hellen Flächen sank auf derselben Pixelmenge von 170,02 auf 78,89. Die benachbarte, unveränderte Umgebung lag bei 47,81. Die getrennte Prüfung der neuen Lackierung in den Animationsphasen 0 und 8 fand sichtbare Änderungen an 78 getrennten Gegnerbereichen der dichten Aufnahme. Die erste Offscreen-Aufnahme der einfarbigen Kontrollvariante enthielt keine gerenderte Arena und wurde mit identischer EXE wiederholt. Beleg `Build/tank-field-armor/verified/visual/tank-paint-report.json`.
- Die gemischte Prüfwelle am Warmen Damm erreichte 300 Gegner. Normaler Treffer, Block und kritischer Treffer wurden bei 298, 286 und 281 aktiven Gegnern im Bild bestätigt. Beleg `Build/tank-field-armor/verified/dense/report.json`.
- Die isolierte fünfte Welle am Warmen Damm nutzte den regulären Spawnrhythmus und spielte mit Prüfunverwundbarkeit. Sie setzte in 25 s alle 52 geplanten Gegner ein, darunter vier Panzer. Beleg `Build/tank-field-armor/verified/standard-wave5/report.json`.
- Im lokalen Koop nutzten Host und Gast nach dem Beitritt das neue Panzermesh mit Vertexfarbenmaterial. Der vorbereitete Welle-5-Abschnitt des Koop-Tests erzeugte einen Panzer im Host-Protokoll. Der separate Netzwerkstatus meldete auf beiden Rollen zwei Spieler und Exit 0. Belege `Build/tank-field-armor/verified/coop-tank-paint.json` und `coop-report.json`.

### Panzerausrichtung und Animation beim Fahren

- Die Wanne folgt der Bewegung, die nach der Arenakollision tatsächlich möglich ist, und dreht über den kürzesten Weg mit bis zu 240 Grad pro Sekunde. Die lokale Modellvorderseite zeigt entlang +Y. Die gemalte Panzerung und der Laufatlas bleiben in derselben Materialbindung und drehen gemeinsam mit dem Modell.
- Der Bildvergleich nutzt je Lauf 300 Panzer am Warmen Damm mit identischen Spawnpositionen und Simulationsdaten. In der dichten Szene sind 285 Panzer ins Bild projiziert. Der Kontrollmodus `-ws2legacytankheading` zeigt alle Wannen entlang einer einzigen Achse. Beide Prüfphasen mit der neuen Drehung zeigen alle 16 protokollierten Richtungssektoren und 285 an der Fahrtrichtung ausgerichtete Vorderseiten. Zwischen den fixierten Phasen 0 und 8 zeigen 76 getrennte Bildbereiche lokale Animationsänderungen. Die erste Offscreen-Aufnahme der Kontrollvariante enthielt keine gerenderte Arena und wurde mit derselben EXE wiederholt. Beleg `Build/tank-heading/verified/visual/tank-heading-report.json`.
- Die getrennte gemischte Prüfwelle erreichte 300 Gegner. Normaler Treffer, Block und kritischer Treffer wurden bei 298, 292 und 288 aktiven Gegnern im Bild bestätigt. Beleg `Build/tank-heading/verified/dense/report.json`.
- Das Shipping-Cook-Manifest bestätigt 42 gezielt geprüfte Pakete. Darin enthalten sind alle 14 Paare aus Startwaffenmodell und HUD-Sprite, der Waffeneffektatlas, die beiden Ferngegner, der Panzer mit Laufatlas und der Wegweiser am Warmen Damm mit seinen Texturen. Beleg `Build/tank-heading/verified/cook-retained-assets.json`. Das Meshy-Budget beträgt weiter 1.976 von 2.000 Credits.
- In der isolierten regulären Solo-Welle 5 mit Prüfunverwundbarkeit erschienen in 25 Sekunden alle 52 geplanten Gegner, darunter vier Panzer. Beleg `Build/tank-heading/verified/standard-wave5/report.json`.
- Host und Gast nutzen das vorhandene komprimierte Winkelbyte. Die Kopplung von gesendeter und gezeichneter Richtung wurde in zwei lokalen Prozessen gegen dieselbe entpackte Shipping-EXE geprüft. Beide beweglichen Pflanztröge lagen in je 376 über die gemeinsame Windows-Uhr abgeglichenen Stichproben innerhalb der Toleranz. Die getrennte optionale Auswertung über geschätzte Serverzeit markierte je 96 Stichproben außerhalb der Toleranz. `-ws2tankheadingtrace` schreibt jeden erstmals erreichten Sektor je Arena-Instanz. Für den Winkelbeleg einen frischen Prozess starten. Belege `Build/tank-heading/verified/coop-tank-heading.json` und `coop-report.json`.

### Lokaler Windows-Testbuild

`0.2.0-TankMotionPreview` ist die frühere Vorschau mit animiertem Panzer, Wegweiser und neuem Trefferfeedback. Das Runtime-ZIP und seine SHA-256-Sidecar liegen in `Dist/` und in den Chat-Ausgaben. Geprüft wurden die 24 Runtime-Dateien sowie die separaten Debug- und Engine-Archive. Der entpackte Launcher startete den Warmen Damm mit 300 Startgegnern, band den neuen Panzer samt Atlas und zeichnete alle drei Trefferformen. Die Shipping-Aufnahme bei 11 s zeigt 275 aktive Gegner. Beleg `Build/ws2_tank_shipping.trace`.

Direktbeitritt der entpackten Runtime über Loopback mit zwei lokalen Windows-Prozessen. Beide meldeten `RESULT PASS`, Welle 3 und Level 4. Die beiden HUD-Aufnahmen zeigen denselben Stand von 33 Gegnern und unterschiedliche lokale Spielerslots. Beide Prozesse banden den neuen Atlas. Belege `Build/ws2_tank_shipping_direct_host.trace` und `Build/ws2_tank_shipping_direct_client.trace`. Die Abnahme auf zwei physischen PCs und die Discovery zwischen den Geräten stehen noch aus.

`0.2.0-ReadabilityPreview` ist weiterhin als frühere lokale Vorschau verfügbar. Deren Shipping-Aufnahme zeigt 278 Gegner und den Wegweiser. Beleg `Build/ws2_readability_shipping.trace`. Die veröffentlichten Release-Artefakte gehören zu einem eigenen Stand.

### Frisch gekochter CombatReadability-Testbuild

- UE 5.8.3 hat den aktuellen Checkout als Editor- und Shipping-Ziel gebaut und frisch für Windows gekocht. Das Paket wurde anhand aller 30 Windows-Staging-Dateien mit dem Build-Archiv abgeglichen. Der Packager bestätigte 24 Runtime-Dateien, drei Debug-Dateien, sechs Engine-Zusätze und die Prüfsummen aller drei ZIPs. AutomationTool hat den Zen-Dienst in der Staging-Phase neu gestartet und den laufenden Auftrag erfolgreich beendet. Belege `Build/combat-readability-release/cook.log` und `package-verify.log`.
- Das Cook-Manifest bestätigte 42 gezielt geprüfte Pakete, darunter alle 14 Paare aus Startwaffenmodell und Sprite, den Effektatlas und die Wegweiserdateien. In der frisch entpackten Runtime waren alle 14 gehaltenen Waffenmodelle, sieben Projektilformen sowie sichtbare Startwaffen-Sprites im HUD zu sehen. Der Warme Damm meldete bei jedem dieser Läufe `wayfinder=1`. Die Ergänzungsprüfung bestätigte die Austrittspunkte, Waffenposen und Funken. Eine frühe Aufnahme mit nur gezeichnetem HUD wurde separat gespeichert und mit derselben EXE erfolgreich wiederholt. Belege `cook-assets.json`, `armory-accepted/report.json`, `armory-accepted/emitter-report.json` und `starter-hud-report.json` in `Build/combat-readability-release/`.
- Die reproduzierte Trefferbildprobe bestätigte den normalen Treffer bei 298, den Block bei 283 und den kritischen Treffer bei 290 aktiven Gegnern. In früheren Aufnahmen dominierten gelbe Pixel im Ausschnitt des normalen Treffers; die Prüfschwellen blieben erhalten. Der Nahkampf-Bildvergleich in 720p bestätigte die identische Kapselprojektion und den höheren sichtbaren Anteil der Läuferkontur. Belege `Build/combat-readability-release/dense/report.json` und `melee-outline-720p/report.json`.
- 98 Python-Tests und der lokale Workflow-Preflight bestanden. Die neue Paket-Firewall-Prüfung bestand je acht simulierte Fälle unter Windows PowerShell 5.1 und PowerShell 7, der Direktlauncher je 16. Der reale Direktbeitritt ist im LAN-Abschnitt verlinkt.

### Innenstadt mit Gründerzeitdächern

- Die Innenstadt verwendet drei in Blender gebaute Dächer mit Schiefer, Ziegeln und einem abgesenkten Innenhof. Sandsteinfassaden, Firste, Gauben und Schornsteine geben auch von der hohen Arenakamera Hinweise zur Orientierung. Der vorhandene Laufweg zwischen den Häuserblöcken bleibt auf derselben Kollisionsfläche.
- Die Pflastertextur setzt einen ruhigeren Basaltboden um eine Sandsteinintarsie auf dem Zentralplatz. Gestrichelte Ränder mit Kreuz markieren Gift. Geschlossene Ränder mit Doppelwinkel markieren Tempofelder. Kurze Striche im Boden markieren den Weg der vorhandenen beweglichen Sperren.
- Blender-Quelle `Art/Source/innenstadt_roofs.blend`, Exportgenerator `Art/scripts/build_innenstadt_roofs.py`, Bodengenerator `Art/scripts/gen_innenstadt_ground.py`. Der UE-Importer `Tools/import_innenstadt_dressing.py` lädt nur die drei FBX-Module und das 2048 × 2048 große Bodenbild. Ein separater Editor-Prozess hat Materialbindung, Bodenpivot und 12, 13 beziehungsweise 11 Vertexfarbtöne aus den gespeicherten Assets erneut geprüft. Die Helligkeit des Dachmaterials ist auf die hoch stehende Spielkamera abgestimmt. Import und kalter Wiederladevorgang liefen mit null Fehlern und null Warnungen. Belege `Build/innenstadt/calibrated-import.json` und `calibrated-reload.json`.
- `-ws2legacycity` schaltet die bisherige Darstellung für Vergleichsläufe ein. `-ws2citytrace` dokumentiert die geladenen Dächer, das Bodenmaterial, den Geometrie-Digest und die Position der Kamera bei einer mit `-ws2shot` angeforderten Aufnahme. Beide Fassungen meldeten 20 Kollisionsblöcke, drei bewegliche Sperren, ein Giftfeld, zwei Tempofelder und den Digest `726509ab`. In der regulären Aufnahme stimmten Spielerposition und Kamerahöhe überein. Im dichten Paar lagen die Kameras 36,2 cm auseinander. Das dichte Bild dient als eigenständige Gefechtsaufnahme.
- In der neuen dichten 720p-Prüfwelle erreichte der Gegnerbestand einen Peak von 300. Normale und kritische Treffer waren bei jeweils 299 aktiven Gegnern sichtbar, geblockte Treffer bei 289. Der Prüflauf verwendete Unverwundbarkeit. Belege `Build/innenstadt/dense-hit-markers.json` und `dense-hit-markers.trace`.

### Kamerasicht in der Innenstadt

- Die lokale Ansicht prüft fünf Sichtstrahlen pro Figur gegen die ursprünglichen Grenzen der gemalten Dächer. Die Prüfung umfasst die lokale Spielfigur, das dargestellte Bossmodell und den Zusammenbruch. Das sichtbare Dach senkt sich innerhalb von rund 0,08 s auf 18 cm ab, hält kurz und steigt wieder auf. Der farbige Grundriss bleibt sichtbar. Schüsse, Bewegung und Navigation verwenden die vollen Grundrisse.
- Zwei beschleunigte lokale Koop-Läufe mit näher beieinanderstehenden Figuren erreichten den Händler nach Welle 19 und den Sieg in Welle 20. Bei Marktturm zeichnen beide Ansichten ein abgesenktes Dach. Die Dächer kehrten beim Szenenwechsel zur vollen Höhe zurück. Der Kontrolllauf verwendet `-ws2legacycitysightlines`. Der Fingerabdruck der Blockgeometrie ist in beiden Läufen `726509ab`. Die Bilder zeigen echte Spielmomente aus zwei Durchläufen mit unterschiedlichen Kamerapositionen. Beleg `Build/city-sightlines/coop/report.json`.
- Die Windows-Audiomitschnitte bestätigten die Bossklänge und den adaptiven Score erneut. Am Warmen Damm waren bei Peak 300 der Normal-, Krit- und Blockmarker bei 298, 276 und 284 aktiven Gegnern im Bild. Belege `Build/city-sightlines/coop-audio/report.json` und `hit-feedback/report.json`.

### Bossverfolgung und Einstieg in der Innenstadt

- Der Kurhaus-Koloss mit 46 cm Körperradius und der Marktturm mit 60 cm verwenden beim normalen Verfolgen ein Navigationsfeld für den aktiven Bossradius. Wenn der Zielpunkt in einer zu engen Gasse liegt, sucht das Feld begehbare Stellen mit Sichtbezug auf mehreren Seiten. Dadurch kann der Boss die von seiner Position erreichbare Gassenmündung anlaufen. Seine angekündigten Angriffe und Anstürme verwenden weiterhin ihre beim Ansetzen gespeicherten Bahnen.
- Der Einstieg des Kurhaus-Kolosses berücksichtigt die Stellung des Teams. Stehende Figuren haben am gewählten Punkt mindestens 320 cm Abstand. Die nächste steht höchstens 740 cm entfernt. Körperpuffer und die Fahrwege beweglicher Sperren bleiben frei. Sicht, freie Annäherungsstrecke und Abstand zu weiter entfernten Koop-Spielern gehen in die Wertung ein. Der Marktturm eröffnet das Finale am Zentralplatz. `BOSS ENTRY` nennt den Einstieg des Kolosses und die gemessenen Abstände. `-ws2bossnavtrace=1` protokolliert die tatsächlich ausgeführte Verfolgung.
- Der Bossbalken zeigt den Namen und eine Phasenangabe. Die Unreal-Automation `WS2.Navigation.BossClearance` prüft die breite Route um Deckung, die Annäherung an eine Figur am Rand und die nahe Gassenmündung einer asymmetrischen Engstelle. Beide Fälle bestanden. Das alte Navigationsfeld scheiterte am Bossradius. Belege `Build/boss-engagement/editor-nav-red.log` und `editor-nav-release.log`.
- Die Welle-19-Fälle verwendeten 600 Boss-LP und Prüfunverwundbarkeit. Bei den Solo-Warnungsaufnahmen blieb die Startausrüstung aktiv. Die gesonderten Abschlussszenarien verwendeten Prüfgegenstände. Beide Solo-Warnungsaufnahmen und der getrennte Solo-Übergang zum Händler bestanden. In beiden Koop-Prüfungen stand der gewählte Einstieg 621,6 und 712,7 cm von den Rollen entfernt. Der Koloss fand auch bei blockierter Direktlinie einen Weg. Belege `Build/boss-engagement/coop/report.json`, `solo_open/report.json` und `solo/report.json`.
- Der durchgehende Koop-Prüflauf zeigte beiden Rollen die gleichen Händlerkarten in Welle 19 und beendete Welle 20 mit einem Sieg. Durch den beschleunigten Prüfmodus startete Welle 20 vor dem automatischen Kauf. Der Host kaufte vor dem Marktturm-Abschuss. Die beiden Auswertungen und Traces liegen in `Build/boss-engagement/sequence/`.
- Der dichte Gefechtslauf aus diesem Archiv erreichte 300 Gegner. Normale und kritische Treffer waren bei jeweils 299 aktiven Gegnern sichtbar, der Block bei 289. Beleg `Build/boss-engagement/dense/report.json`.
- Der Solo-Start zeigt die Wellenmeldung. Das Spiel hat die irreführende kurze Koop-Startmeldung entfernt.

### Marktturm zwischen den beweglichen Sperren

- Die beiden äußeren Sperren lassen im Überlappungsbereich 14 cm für die Position der Mitte eines 60-cm-Körpers frei. Die frühere 20-cm-Abtastung hatte dort keine Rasterzeile. In zwei älteren Koop-Protokollen blieb der Marktturm 4,21 beziehungsweise 4,71 s in der Engstelle stehen. Belege `Build/healer/boss-route-first/` und `boss-route-repeat/`.
- Die Bossnavigation hat in der Innenstadt jetzt 10 cm Rasterabstand und sucht weiterhin mindestens 40 cm weit nach erreichbaren Wegpunkten. Die Bewegung muss den vollen Bossradius gegen die aktuellen Positionen der Sperren freihalten. Gewöhnliche Gegner verwenden in den vorhandenen Arenen das 20-cm-Raster.
- Die gezielte Automation `WS2.Navigation.BossClearance.MovingWallGap` blieb vor der Korrektur außerhalb der geforderten 65 cm zum Spieler. Mit der Korrektur besteht auch die versetzte Variante. Die bisherigen Automationen für den breiten Weg um Deckung und für die Gassenmündung bestehen ebenfalls. Belege `Build/marktturm-routing/editor-red.log` und `editor-green.log`.
- In der separaten Probe aus dem entpackten ZIP stieg das Koop-Team direkt in Welle 20 ein. Der Marktturm startete mit 27.000 LP und lief 61,072 cm seitlich durch die Engstelle, während die Direktlinie blockiert war. Die Aufzeichnung verfolgte den weiteren Weg zum südwestlichen Spieler. Beleg `Build/marktturm-routing/corridor/marktturm_corridor_report.json`.
- Der beschleunigte lokale Koop-Prüflauf startete in Welle 19 mit Prüfausrüstung und endete nach dem Händler mit einem Sieg für zwei Spieler in Welle 20. Beide Kameras zeichneten das Abschussfeedback. Die getrennte dichte Trefferprobe mit Prüfunverwundbarkeit erreichte 300 Gegner. Normal- und Krit-Treffer waren bei 299 Gegnern sichtbar, der Block bei 286. Belege `Build/marktturm-routing/sequence/report.json` und `hit-feedback/report.json`.

### Modelle und Ladebewegung der Innenstadt-Bosse

- Der Kurhaus-Koloss hat einen vorgezogenen Bug, Sandsteinschultern und einen kleinen Bernsteinkern. Der Marktturm hat einen offenen Glockenstuhl, vier Basaltfüße und ein Zifferblatt. Die Blender-Quellen liegen unter `Art/Source/kurhaus_colossus.blend` und `Art/Source/marktturm_guardian.blend`. Die FBX-Dateien liegen unter `Art/Export/Bosses/Innenstadt/`.
- Unreal verwendet 2.036 Dreiecke für den Koloss und 2.384 für den Marktturm. Beide Meshes haben einen mittigen Bodenpivot und genau einen Materialslot. Im getrennten Wiederladevorgang wurden 15 beziehungsweise 16 RGB-Farbtöne im LOD0 ausgelesen. Die Vertex-Alpha-Maske beschränkt den Leuchtpuls auf kleine Akzente. Import und Wiederladen verwenden `Tools/import_city_boss_art.py`. Belege `Build/city-boss-art/import.json` und `reload.json`.
- Beide Modelle drehen sich zur Bewegung und richten sich beim Ansetzen auf die gespeicherte Angriffsrichtung aus. Host und Client lesen diese Ausrichtung aus demselben quantisierten Snapshot-Wert. Während der vorhandenen Warnzeit senkt sich das Modell leicht und sein Kern leuchtet stärker. `-ws2legacycitybosses` wählt die früheren Modelle. `-ws2bossvisualtrace` protokolliert Asset, Orientierung und Pose beim aufgenommenen Warnbild.
- Im 720p-Solovergleich wurden beide Modelle beim selben Angriffsmuster und mit höchstens 0,98 cm Abstand zwischen den Warnursprüngen aufgenommen. Im lokalen Koop hatten Host und Client pro Boss denselben Warnursprung, denselben quantisierten Winkel und dieselbe Grundskalierung. Die beiden Bilder zeigen unterschiedliche Zeitpunkte derselben Ladebewegung. Der durchgehende Koop-Lauf setzte den automatischen Prüfkauf erst in Welle 20 ab und endete mit dem Sieg. Die dichte Probe zeichnete normal und kritisch bei jeweils 299 aktiven Gegnern sowie den Block bei 284. Belege `Build/city-boss-art/visual/report.json`, `sequence/report.json` und `dense/report.json`.

### Zusammenbruch der Bosse

- Der Host legt den Weltursprung und die anfängliche Ausrichtung beim tödlichen Treffer fest. Das noch gezeichnete Modell kippt über seinen Fußpunkt, knickt ein und sinkt über rund 0,32 s. Bei den Innenstadt-Modellen leuchtet der Kern kurz auf. Neun glühende Bruchstücke und ein unterbrochener Ring zeichnen den Abschussort. Der Effekt hat keine Kollision und verwendet die vorhandenen Bossmodelle.
- Im beschleunigten lokalen Koop-Lauf mit Prüfausrüstung sehen Host und Client für Kurhaus und Marktturm jeweils denselben Ursprung und dieselbe Seriennummer. Nach Welle 19 öffnet sich der Händler, nach Welle 20 sehen beide den Sieg. Die Probe positioniert beide Figuren zu Beginn näher beieinander und nutzt die reguläre Spielkamera. Die beiden Innenstadt-Bosse wurden visuell geprüft. Beim Marktturm verdecken Dächer einen Teil des Modells. Ring und Bruchstücke bleiben in beiden Ansichten erkennbar. Beleg `Build/boss-defeat/final-coop/report.json`.
- Solo bleibt der Kurhaus-Zusammenbruch mit Einstellung «Kameraeffekte aus» sichtbar. Der bestehende 0,22-s-Hitstop läuft dabei, der sichtbare Zusammenbruch nutzt Echtzeit. Beleg `Build/boss-defeat/final-solo/report.json`.
- Die eigene dichte Probe am Warmen Damm erreicht 300 Gegner. Normaler Treffer, kritischer Treffer und Block waren bei 298, 275 und 284 aktiven Gegnern im Bild. Beleg `Build/boss-defeat/final-hit-feedback/report.json`.

### Klang beim Bossabschuss

- Kurhaus, Neroberg, Kochbrunnen und Thermalquelle nutzen einen kurzen Steinbruch mit tiefem Einschlag und auslaufendem Geröll. Marktturm, Bergbahn, Rogue-KI und Sirenenkollektiv verwenden den Bronzeklang mit einem ausklingenden Glockenkörper. Die zwei prozeduralen Quellen dauern 0,72 bzw. 0,86 s. Unreal wärmt beide Varianten vor dem Kampf vor.
- Der lokale Spieler hört genau einen Bossklang beim selben replizierten Ereignis, das den sichtbaren Zusammenbruch einleitet. Der Gefechtsmix liegt für etwa 0,42 s um 9 dB tiefer und kehrt in etwa 0,24 s auf den ursprünglichen Pegel zurück. Normale Abschüsse verwenden weiter ihren bisherigen Klang.
- In den getrennten WASAPI-Mitschnitten des lokalen Koop-Laufs wurden beide Klänge auf Host und Client erkannt. Die geringste normierte Vorlagenkorrelation war 0,660. Die Mitschnitte erreichten maximal -16,40 dBFS ohne Clipping. Die Musik war für die Klangmessung ausgeschaltet. Beleg `Build/boss-sound/coop-audio/report.json`.
- Die dichte Probe am Warmen Damm erreichte 300 Gegner. Normaler Treffer, kritischer Treffer und Block waren bei 298, 293 und 294 aktiven Gegnern im Bild. Beleg `Build/boss-sound/hit-feedback/report.json`.

- Der zweite Koop-Mitschnitt mit aktivem adaptivem Score bestätigte beide Bossklänge erneut. Die Musik wurde an beiden Abschusspunkten um 7,5 dB abgesenkt. Beleg `Build/boss-sound/coop-with-score/report.json`.

### Heilimpuls der gegnerischen Sanitäter

- Offene blaue Klammern markieren die Quelle. Unterbrochene, schmaler werdende Linien laufen zu den geheilten Gegnern und enden an einem Plus. Eine dunkelblaue Kontur hebt die Zeichnung von der Menge ab. Form und Farbe unterscheiden sie vom mintgrünen Heilkreis der Helden.
- Der Server zeichnet einen Impuls nur bei einem tatsächlichen LP-Gewinn und überträgt ihn mit Zeitstempel und Weltpositionen. Die Heilung beträgt weiterhin bis zu 12 LP je berechtigtem Gegner im Umkreis von 260 cm zuzüglich Zielradius, mit 2,8 s zwischen den Versuchen. Ein Impuls dauert 0,46 s. Gezeichnet werden höchstens vier Verbindungen pro Impuls, zuerst zu Bossen und dann zu den nächsten Empfängern. Die Heilung erfasst alle berechtigten Gegner.
- `-ws2healtrace` protokolliert Auslösung und Darstellung. `-ws2healproof=1` startet nach dem regulären Arena-Start eine kontrollierte Probe mit 300 Gegnern. `-ws2healshot=<absoluter PNG-Pfad>` erfasst eine dichte Szene mit sichtbarer Quelle und sichtbaren Zielen.
- Im entpackten Spiel gewann der Kurhaus-Koloss 12 LP, der fast volle Gegner 5 LP. Die übrigen sechs verletzten Gegner gewannen je 12 LP. Die drei Kontrollen mit vollen LP, ausgeschaltet oder außerhalb der Reichweite blieben unverändert. Der Heilversuch ohne fehlende LP erzeugte keinen zweiten Impuls. Auf beiden Koop-Rollen wichen die Weltpositionen von Quelle und vier Zielen um 0,0 cm vom Servertrace ab. In den vollständigen 720p-Bildern bestätigte die Pixelauswertung vier Linien solo und mindestens zwei je Koop-Sicht. Zwei frühe Offscreen-Aufnahmen mit fehlender Arenadarstellung wurden verworfen. Belege `Build/healer/solo/report.json` und `Build/healer/coop/report.json`.
- Der beschleunigte lokale Koop-Durchlauf erreichte in beiden Versuchen den Händler nach Welle 19 und den Marktturm in Welle 20. Im ersten Versuch blieb der Marktturm nach 55 s bei 498,8 LP hinter Deckung. Die Wiederholung endete mit dem Sieg für zwei Spieler, einschließlich des Kamerafeedbacks auf beiden Rollen. Belege `Build/healer/boss-route-first/report.json` und `Build/healer/boss-route-repeat/report.json`.

### Eigenes Modell und Animation des Sanitäters

- `SM_HealerMedic` hat einen elfenbeinfarbenen Rückenkasten mit einem indigofarbenen Kreuz, einen dunklen petrolfarbenen Körper und einen asymmetrisch getragenen Defibrillator. Das Kreuz liegt auf der Oberseite des Kastens, damit man die Rolle aus der Arenaperspektive vor dem Heilimpuls erkennt. Die Blender-Quelle liegt unter `Art/Source/enemy_healer_medic.blend`.
- Das Modell verwendet 778 Dreiecke, einen Materialslot und 16 Eckfarben. Der Bewegungsatlas enthält 444 Spalten und 20 Laufphasen bei 24 Bildern pro Sekunde. Nach erneutem Öffnen der Quelldatei lagen alle 8.880 geprüften Positionen innerhalb von 0,83 mm zum Atlas. Unreal prüfte die Animationstextur und die Adressierung an 2.334 Dreiecksecken im Import und in einem getrennten Wiederladevorgang. Belege `Build/medic-art/import.json` und `reload.json`.
- Die Laufdarstellung richtet sich nach der Bewegung im Spiel. Eine wirksame Heilung löst eine kurze Körperbewegung aus, deren Zustand vom Host an die Clients übertragen wird. `-ws2legacyhealerart` lädt das bisherige Modell für Vergleiche. `-ws2healerframe=N` hält einen Frame zur Sichtprüfung an, `-ws2healerarttrace` protokolliert Modell, Ausrichtung und Heilpose. Die Art-Arbeit lief in Blender und Unreal.
- Am Warmen Damm stimmen die Positionsprüfsummen aller 300 Sanitäter an beiden Aufnahmezeitpunkten zwischen altem Modell, neuem Modell und den fixierten Laufphasen 0 und 8 überein. Alle 16 Richtungssektoren kommen im Lauf vor. Die separate Innenstadt-Probe zeigt die tatsächlich ausgelöste Heilung und die Pose am gemeldeten Quellpunkt in der Solo-, Host- und Client-Sicht. Pro Heilimpuls gewinnen acht Gegner zusammen 89 LP. Der Prüflauf verwarf frühe Offscreen-Bilder ohne vollständige Arena und wiederholte sie aus demselben Paket. Belege `Build/medic-art/model/report.json`, `solo/report.json` und `coop/report.json`.

### Warmer Damm bei Abendlicht

Ein Kiesrundweg mit Mittelachse, Steinterrassen und ruhigen Rasenflächen bildet den neuen Boden. Am Rand steht ein in Blender gebauter Musikpavillon aus Sandstein und verwittertem Kupfer. Das Einzelmesh hat 1.492 Dreiecke, sechs PBR-Materialien und einen Bodenpivot. Es besetzt den bereits vorhandenen Gebäudeblock neben dem Wegweiser. Alle anderen Bauplätze lassen sich am bisherigen Layout wiedererkennen.

- Bodenkarte `Art/Textures/Arena/Warmerdamm/T_WS2WarmerdammGround.png`, 2048 × 1024. Regenerieren mit `Art/scripts/gen_warmerdamm_ground.py`, gezielt in Unreal importieren mit `Tools/import_warmerdamm_ground.py`. Das unbeleuchtete Material tastet die Karte aus Weltkoordinaten ab. Das setzt die aktuelle Arenagröße und den Weltursprung der Arena voraus.
- Pavillonquelle `Art/Source/warmerdamm_music_pavilion.blend`, Export `Art/Export/Arena/Warmerdamm/SM_Warmerdamm_MusicPavilion.glb`. Gezielter Import mit `Tools/import_assets.py -ws2import=MusicPavilion`. Unreal bestätigte die Originalmaße 190 × 160 × 143 cm. Das Platzierungsskript skaliert die sichtbare Grundfläche auf das bestehende Baugrundstück. Belege `Build/ws2_park_ground_import_final.log` und `Build/ws2_park_pavilion_import.log`.
- Gift ist durch einen unterbrochenen Rand mit Kreuz markiert. Beschleunigung hat einen geschlossenen Rand mit Doppelwinkel. Niedrige Hecken zeigen die beiden beweglichen Sperren, die Striche im Boden markieren ihre Bahn. Der Vergleichsschalter `-ws2legacypark` schaltet den Boden, die Kulissen und die Bodensignale zurück. Die beiden Varianten verwenden 17 Kollisionsblöcke, ein Giftfeld, sechs Tempofelder und zwei bewegliche Sperren. Logmarker `PARK DRESSING` und `PARK TELEGRAPHS`.
- A/B im gleichen Editor-Build bei 1280 × 720. Reguläre Welle bei 8 s mit 9 bzw. 8 sichtbaren Gegnern. Dichte Welle bei 14 s mit 300 Startgegnern und 264 sichtbaren Gegnern im neuen Bild. Im neuen Lauf wurden normaler Treffer bei 298, Krit bei 290 und Block bei 284 aktiven Gegnern gezeichnet. In der regulären Aufnahme fiel das 90. Perzentil der encodierten Helligkeit in den beiden seitlichen Bildbereichen von 0,652 auf 0,337. Die Werte beziehen sich auf dieses A/B-Bildpaar. Belege `Build/ws2_park_legacy_normal.log`, `Build/ws2_park_candidate_normal.log`, `Build/ws2_park_legacy_dense.log` und `Build/ws2_park_candidate_dense.log`.
- Eine zusätzliche Ansicht mit per Editor-Konsole erweitertem FOV zeigt das Giftfeld mit gestricheltem Rand und sämtliche sechs Tempofelder gleichzeitig. Beleg `Build/ws2_park_full_wide.log` und Übersichtsbild in den Chat-Ausgaben.

Shipping-Build `0.2.0-WarmerDammDuskPreview` mit geprüften Dateien und Archiven in `Dist/`. Der laufende entpackte Build hat Boden, Pavillon und alle 194 Markierungen gebunden. Im dichten Lauf meldete er den neuen Panzer und alle drei Trefferformen. Die Aufnahme bei 11 s zeigt 273 aktive Gegner. Beleg `Build/ws2_park_shipping.trace`.

Direktbeitritt mit zwei Prozessen aus dem entpackten Dusk-ZIP. Host und Client meldeten `RESULT PASS`, Welle 3 und Level 4. Beide luden Boden, Pavillon und Feldmarkierungen. Die beiden Aufnahmen zeigen 33 Gegner und getrennte Spielerslots. Belege `Build/ws2_park_shipping_direct_host.trace` und `Build/ws2_park_shipping_direct_client.trace`.

### Schutzdächer und Laternen an der Promenade

- Die fünf kleinen Schutzdächer bestehen aus einem sichtbaren Sandsteinsockel, einem eingerückten Schieferdach mit Stehfalzen, vier gusseisernen Stützen und einer Holzbank. Der Sockel wird auf die vorhandenen Deckungsrechtecke skaliert. Das Dach steht am 200 × 160 × 165 cm großen Blender-Modell auf jeder Seite mindestens 13,2 cm hinter der Sockelkante. Der Musikpavillon hat seinen eigenen Bauplatz.
- An den elf Leuchtenplätzen stehen Jugendstillaternen mit bernsteinfarbenen Scheiben. Ihr mittiger Bodenpivot und ihre Maße von 45 × 45 × 334 cm entsprechen dem bisherigen Modell. Die Position und die Dekoration am Wegweiser liegen im vorhandenen Promenadenlayout.
- Die editierbaren Quellen liegen in `Art/Source/warmerdamm_park_shelter.blend` und `Art/Source/warmerdamm_promenade_lamp.blend`. Schutzdach und Laterne haben 1.320 beziehungsweise 848 Dreiecke und je einen Materialslot. `Tools/import_warmerdamm_promenade.py` lädt die Exporte und bindet das bereits vorhandene Parkmaterial. Die getrennte Prüfung las die gespeicherten Meshes und die Vertexfarben erneut ein. Die anderen Parkpakete behielten ihre SHA-256-Werte. Belege `Build/park-promenade/verified/import.json` und `verify.json`. Es fielen keine weiteren Meshy-Credits an.
- `-ws2legacypromenade` wählt die früheren Schutzdächer und Leuchten im Abendlicht. `-ws2promenadetrace` protokolliert die gebundenen Modelle und den Digest der Arenageometrie. Zusammen mit `-ws2parkcovertrace=<absoluter Pfadstamm>` zeichnet der Solo-Lauf die projizierten Bildgrenzen der Ausstattung auf.
- Die Bildprobe bei 1280 × 720 hat nach rund 3 und 6 s jeweils ein vollständig sichtbares Schutzdach und zwei vollständig sichtbare Laternen verglichen. Eine frühe Offscreen-Aufnahme ohne gerenderte Arena wurde verworfen. Die Wiederholung verwendete dieselbe entpackte Shipping-EXE. In beiden Varianten stimmt der Digest `9af298b4` für die 17 Kollisionsblöcke, die Bewegungsbahnen und die Felder überein. Die Mesh-Grundrisse aller fünf Schutzdächer wurden an den zugehörigen Deckungsflächen gemessen. Alle elf dekorativen Lampen behielten ihre Position. Belege `Build/park-promenade/verified/visual/promenade-report.json` und die beiden Vergleichstafeln im selben Ordner.
- Der lokale Gast trat nach 12,75 s bei. Host und Gast meldeten fünf Schutzdächer, elf Laternen, einen Musikpavillon, einen Wegweiser und zwei Pflanztröge. Beide erreichten Welle 3 und Level 4. In je 376 Messungen über die gemeinsame Windows-Uhr wich die Position der fahrenden Tröge um maximal 0,64 und 0,98 cm ab. Der ergänzende Abgleich über geschätzte Serverzeit lag erneut außerhalb seiner Toleranz. Belege `Build/park-promenade/verified/promenade-online-art.json` und `coop-report.json`.
- Die dichte Welle erreichte 300 Gegner. Die Trefferformen wurden bei 298 aktiven Gegnern für den normalen Treffer, 293 für den Block und 290 für den kritischen Treffer bestätigt. Das Cook-Manifest enthält weiterhin alle 14 Paare aus Startwaffenmodell und HUD-Sprite und den Waffen-Effektatlas. Belege `Build/park-promenade/verified/dense/report.json` und `cook-retained-assets.json`.

### Bewegliche Pflanztröge am Warmen Damm

- Die zwei fahrenden Sperren im Abendlicht haben einen Sandsteintrog, eine geschnittene Eibenhecke und einen gusseisernen Unterbau. Die durchgehende Steinkante folgt dem vorhandenen Rechteck von 250 × 46 cm. Das Mesh reicht 58 cm über den Boden. Die übrigen Hecken verwenden ihr bisheriges Modell.
- Die editierbare Quelle liegt in `Art/Source/warmerdamm_moving_planter.blend`. Der Generator `Art/scripts/build_warmerdamm_moving_planter.py` exportiert ein GLB mit 1.246 Dreiecken, einem Materialslot und 15 Vertexfarben. `Tools/import_warmerdamm_moving_planter.py` importiert das Mesh und das Arenamaterial. Ein zweiter Unreal-Prozess prüfte beide gespeicherten Assets, den Bodenpivot und die Prüfsummen der vier früheren Heckenpakete. Belege `Build/park-moving-planter/verified/import.json` und `verify.json`. Für den Trog fielen keine weiteren Meshy-Credits an.
- `-ws2legacyparkplanters` wählt für die beiden Sperren die bisherige Hecke innerhalb desselben Parklayouts. `-ws2parkcovertrace=<absoluter Pfadstamm>` erfasst im Solo die sichtbaren Begrenzungen und die Kollision bei 3 und 6 s. Dabei prüft die Geschossgeometrie pro Sperre einen Kontakt durch die Mitte und eine freie Bahn knapp neben dem Ende.
- Die erste Offscreen-Aufnahme zeigte nur das HUD und wurde verworfen. Die Wiederholung nutzte dieselbe entpackte Shipping-EXE. Der Prüfer richtete die Bildausschnitte an den jeweils projizierten Sperren aus und glich die Kollisionskoordinaten über den gemeldeten Phasenversatz von 13 ms ab. Die größte Abweichung der errechneten Basisrechtecke betrug 0,0364 cm. Beide Schussproben bestanden für jede Sperre in beiden Varianten und Phasen. Der Prüfbericht und beide Vergleichstafeln liegen in `Build/park-moving-planter/verified/visual-retry`.
- Im Gefecht am Warmen Damm mit bis zu 300 Gegnern wurden normaler Treffer, Block und kritischer Treffer bei 298, 280 und 269 aktiven Gegnern im Bild bestätigt. Beleg `Build/park-moving-planter/verified/dense/report.json`.
- Im lokalen Koop trat der Gast 12,69 s nach Host-Bereitschaft bei. Beide Rollen erreichten Welle 3 und Level 4. In je 376 Messungen über die gemeinsame Windows-Uhr lag die maximale Abweichung zwischen Host und Gast bei 0,79 und 1,23 cm. Sichtmodell und logisches Rechteck hatten auf beiden Seiten denselben Mittelpunkt. Der ergänzende Abgleich über geschätzte Serverzeit wich stärker ab und bestand dessen Toleranzprüfung nicht. Beleg `Build/park-moving-planter/verified/coop-report.json`.

### Bewegliche Sperren bei spätem Koop-Beitritt

Die Arena repliziert eine vom Host gemessene Phasenzeit für sämtliche beweglichen Sperren. Der Host schreibt seine simulierte Tickzeit fort. Der Client verwendet die letzte empfangene Phase und extrapoliert höchstens 100 ms. Sichtmodell und Kollisionsrechteck erhalten gemeinsam die daraus berechnete Position. Die Arena strebt bei beweglichen Sperren 20 Replikationsupdates pro Sekunde an.

- Kontrollversuch und Wiederholung im Editor. Der Client wurde etwa 12 s nach Host-Freigabe gestartet und war einschließlich Startzeit nach etwa 25,5 s im Spiel. Im Ausgangslauf betrug die maximale Abweichung pro Sperre 181,44 und 262,70 cm. Nach der Korrektur lagen die Maxima bei 1,05 und 1,77 cm. Nachzeitraum 37,55 s mit 369 verglichenen Positionen pro Sperre. Sichtmodell und logisches Rechteck hatten auf beiden Seiten den gleichen Mittelpunkt auf Protokollgenauigkeit.
- `-ws2wallsyncproof=1` schreibt pro Sperre Phase, geschätzte Unreal-Serverzeit sowie logischen und gerenderten Mittelpunkt. Der Loopback-Vergleich richtet beide Prozesse an der gemeinsamen monotonen Windows-Uhr aus. Diese Zeitwerte eignen sich nur für Prozesse auf demselben PC. Belege `Build/ws2_wall_before_host.trace`, `Build/ws2_wall_before_client.trace`, `Build/ws2_wall_after_host.trace` und `Build/ws2_wall_after_client.trace`.
- Die Solopause ließ im früheren Dusk-Paket und im ersten Prüfbuild einen bereits eingeplanten Bewegungsschritt im Pausenframe durch. Figur und Sperren prüfen jetzt den aktiven Pausenzustand vor der Bewegung. Der erneute Solotest meldet `hold=PASS` mit Figurversatz und Weltzeitdifferenz jeweils 0,000 sowie `resume=PASS`. Die Sperren protokollierten während der 1,5 s Pause keine Aktualisierung. Beleg `Build/ws2_wall_solo_pause_fixed.trace`.
- Den Shipping-Build `0.2.0-WarmerDammWallSyncPreview` aus dem entpackten Runtime-ZIP gestartet. Dokumentation des bestehenden Releases und Manifeste der neuen Archive stimmen. Im Solo-Gefecht mit 300 Startgegnern wurden Parkboden, Pavillon, Panzer und alle drei Trefferformen bestätigt. Die Aufnahme bei 11 s zeigt 261 aktive Gegner. Beleg `Build/ws2_wall_shipping.trace`.
- Spätbeitritt aus demselben entpackten Shipping-Paket mit getrennten Benutzerverzeichnissen. Der Client trat 13,98 s nach Host-Freigabe bei. Host und Client meldeten `RESULT PASS` für zwei Spieler, Welle 3 und Level 5. In je 376 Messungen pro Sperre lagen die größten Abweichungen bei 1,11 und 1,51 cm. Die Sichtmodelle und Kollisionsrechtecke hatten in allen Messungen denselben Mittelpunkt. Belege `Build/ws2_wall_shipping_late_host.trace` und `Build/ws2_wall_shipping_late_client.trace`. Die physische Zwei-PC-Abnahme ist noch offen.

### Beute und Level-up

Material liegt als mintfarbene, sechseckige Marke im Gefecht. Funde ab vier Material werden um 22 % größer gezeichnet. Die Marke liegt optisch vor normalen Gegnern. Ihre Projektion folgt der bisherigen Beuteposition auf dem Bildschirm. `-ws2legacypickup` ruft die frühere grüne Scheibe für Vergleiche auf. Fehlt das Unreal-Mesh, verwendet die Darstellung ebenfalls die Scheibe.

- Blender-Quelle `Art/Source/material_salvage.blend`, Generator `Art/scripts/gen_material_salvage.py`, Export `Art/Export/Props/SM_MaterialSalvage.glb`. Die 72 Dreiecke ergeben eine ungefähr 29 × 25 × 2,5 cm große Marke mit drei Materialien. Gezielter Import mit `Tools/import_assets.py -ws2import=MaterialSalvage`. Beleg `Build/ws2_loot_import.log`.
- Material aus aufgesammelter Beute kommt in den gemeinsamen Vorrat. Neben dem Materialzähler sieht der einsammelnde Spieler eine Sekunde lang seinen persönlichen Zuwachs. Schnell aufeinanderfolgende Funde werden addiert. Der Client empfängt dafür seinen kumulierten Eigenanteil. Gegnerabschüsse liefern weiterhin die Erfahrung für den Levelaufstieg.
- Die Auswahl zeigt Karten mit Preis, Wirkung und eventuellem Fehlbetrag. Wählen mit 1, 2 oder 3, neu würfeln mit R. Die Spiellogik prüft Deckung und Anwendbarkeit auf dem Host. Bei Ablauf wählt sie das erste ausführbare Angebot mit ausreichendem Material. Ist keines verfügbar, schließt die Auswahl ohne Kauf.
- Im Paket `0.2.0-LootAndLevelupPreview` waren sechs der 24 direkten Statwerte spielwirksam. Die übrigen Karten waren gesperrt und konnten kein Material abbuchen. Der nächste Abschnitt dokumentiert die erweiterten Werte.
- Das A/B im selben Editor-Build startete mit jeweils 300 Gegnern. Die Aufnahmen bei 8 s zeigen 281 Gegner mit der Beutemarke und 282 mit der früheren Scheibe. Im neuen Lauf zeichnete Unreal normalen Schaden bei 298 Gegnern, Block bei 293 und Krit bei 287. Der Audiotrace belegt 66 Beute- und 6 Level-up-Signale bei offenem, nicht stummem Audiokanal. Belege `Build/ws2_loot_v3_dense.log`, `Build/ws2_loot_v3_dense.audio.log` und `Build/ws2_loot_v3_legacy_dense.log`.
- Die Level-up-Aufnahme zeigt zwei bezahlbare Angebote bei 168 Material. Die Waffe kostet 32, der Gegenstand 45. Die ausgegraute HP-Regeneration ist gesperrt. Die automatische Wahl kauft die Waffe für 32. `-ws2shopproof=1` protokolliert die Karten einschließlich ihrer Verfügbarkeit. Mit `-ws2shopshots=<absoluter Pfadstamm>` lässt sich das erste gefüllte Level-up-HUD aufnehmen.
- Der Test `-ws2shopfundsproof=1` versucht einen Kauf für 32 bei Guthaben 0. Anschließend versucht er denselben Waffenrang ein zweites Mal bei Guthaben 57. Beide Käufe werden abgelehnt. Das Guthaben bleibt jeweils gleich und der Shop bleibt für eine andere Wahl offen. Der Ablauf bei Guthaben 0 schließt den Shop ohne Kauf. Beleg `Build/ws2_loot_v3_funds.log`.
- `0.2.0-LootAndLevelupPreview` wurde für Windows Shipping gekocht und aus dem geprüften Runtime-ZIP gestartet. Die beiden 1280 × 720-Aufnahmen zeigen die dichte Welle mit 281 Gegnern und das gefüllte Level-up-HUD. Der Tracelauf bestätigt alle drei Trefferformen, den Park samt Pavillon, den animierten Panzer und die Beutemarken. Beleg `Build/ws2_loot_shipping.trace`.
- Beim Direktbeitritt aus demselben Paket auf `127.0.0.1:7777` erreichten zwei getrennte Prozesse Welle 3 und Level 4. Beide zeichneten normale und größere Beutemarken und meldeten `RESULT PASS`. Ein Prüffund durch den Client erhöhte den gemeinsamen Vorrat von 83 auf 90. Die persönliche Gutschrift erschien nur im Client-HUD. Belege `Build/ws2_loot_shipping_direct_host.trace` und `Build/ws2_loot_shipping_direct_client.trace`.
- Der beschleunigte Shipping-Regressionslauf am Warmen Damm erreichte 20 von 20 Wellen. Der Validator aus `Tools/run_packaged_proof.py` bestätigte alle elf Prüfungen. Der Bericht enthält vier Levelaufstiege und 19 Shop-Sitzungen. Die Katalogprüfung deckt 40 Waffen, 160 Waffenränge, 44 Gegenstände, 24 Statwerte und fünf Elemente ab. Sie prüft die Angebotsrotation. Die gesperrten Stat-Karten sind weiterhin im Katalog enthalten. Beleg `Build/ws2_loot_shipping_progression.json`.

### Wirksame Level-up-Werte

Spielwirkung und Beschreibung der direkten Stat-Karten verwenden die kanonischen IDs und Werte aus `Content/Data/stats.json`. Der Host stellt Materialpreis, Effekttext und Verfügbarkeit zusammen mit einer Angebotsrevision bereit. Eine Auswahl gilt für die angezeigte Revision und wirkt auf den Pawn des Käufers. Das Material bleibt ein gemeinsamer Vorrat.

- Elf zusätzliche direkte Werte sind kaufbar. Das sind +1,5 LP Regeneration pro Sekunde, +5 % Lebensraub, je +12 % Nah- und Fernkampfschaden, +20 Elementarwert, +20 % auf den Krit-Multiplikator, +2 Rüstung, +7 Prozentpunkte Ausweichen, +25 % Explosionsradius, ein weiteres Projektilziel und +15 % Rückstoß. Die bisherigen sechs Werte behalten ihre Beträge.
- Elementarwert verstärkt elementare Angriffe mit dem bisherigen Faktor 0,3. Lebensraub heilt den tatsächlichen Schützen anhand des nach Schild und Rüstung abgezogenen Gegnerlebens. Ein niedergeschlagener Schütze wird dadurch nicht wiederbelebt. Mehr Explosionsradius setzt einen vorhandenen Flächeneffekt voraus. Der zusätzliche Durchschlag wirkt bei gewöhnlichen Projektilen. Bewegungstempo wird dem Client für die Bewegungsvorhersage repliziert. Negative Rüstung erhöht erlittenen Schaden mit einer begrenzten Kurve.
- Im Paket `0.2.0-StatChoicesPreview` waren Technik, Glück, Ernte, EP-Gewinn, Abpraller, Fähigkeitsstufe und Fähigkeits-CD als direkte Angebote gesperrt. Alle 24 Einträge bleiben in der Rotation. Der folgende Abschnitt dokumentiert die beiden neuen Fähigkeitskäufe.
- Der Unreal-Prüflauf `-ws2statproof=1` hat an der ersten Level-up-Wahl 24 einzelne Käufe versucht. Bei 17 Angeboten änderte sich der richtige Pawn-Wert und der Vorrat fiel bei Preis 13 von 80 auf 67. Sieben Angebote ließen Wert und Vorrat gleich. Ein Aufruf mit alter Revision und einer ohne Käufer wurden ebenfalls abgewiesen. `-ws2statregenproof=1` kaufte danach HP-Regeneration und maß 3,001 wiederhergestellte LP in 2,001 Spielsekunden. Beleg `Build/ws2_stats_editor_final.audio.log`.
- `-ws2statcombatproof=1` prüft Projektile über die normale Trefferverarbeitung. Ein Treffer, den der Schild vollständig abfing, heilte 0 LP. Bei einem Ziel mit 3 verbleibenden LP gab der Prüffaktor von 50 % dem Schützen 1,5 LP. Der näher am Einschlag stehende Mitspieler erhielt 0 LP. Durchschlag traf mit +1 zusätzlich das zweite Ziel. Der Explosionsvergleich traf das Ziel in 93 cm Entfernung nur bei vergrößertem Prüfradius (90 statt 60 cm). Beleg `Build/ws2_stats_editor_final.audio.log`.
- Das entpackte Shipping-ZIP `0.2.0-StatChoicesPreview` hat den Katalog- und den Projektilprüflauf erneut bestanden. Beim Lauf mit 300 Startgegnern zeichnete es alle drei Trefferformen und nahm die echte Level-up-Wahl mit Angebotspreisen auf. Geprüft wurden auch die Dateimanifeste und der SHA-256 des separaten Runtime-ZIP. Beleg `Build/ws2_stats_shipping.trace`.
- `-ws2netstatproof=1` prüfte in zwei lokalen Shipping-Prozessen die erste Level-up-Wahl. Der Client löste über Taste 3 den Kauf von +10 maximalen LP aus. Beide HUDs zeigten dieselben drei Preise. Der Host buchte 16 Material vom gemeinsamen Guthaben ab (126 auf 110), erhöhte die maximalen LP des Käufers von 218 auf 228 und behielt als Host 218 LP. Der Client sah den replizierten Wert 228. Beide Rollen meldeten `RESULT PASS` in Welle 3 auf Level 5. Belege `Build/ws2_stats_shipping_direct_host.trace` und `Build/ws2_stats_shipping_direct_client.trace`.
- Der neue beschleunigte Shipping-Regressionslauf am Warmen Damm erreichte 20 von 20 Wellen mit vier Levelaufstiegen, 19 Shop-Sitzungen und elf bestandenen Prüfungen des bestehenden Validators. Der Katalogtest erfasst auch die sieben gesperrten Einträge als Karten in der Rotation. Beleg `Build/ws2_stats_progression_shipping_warmerdamm.json`. Die 98 Unit-Tests und der lokale Release-Preflight liefen erneut erfolgreich.

### Heldenfähigkeiten

`Q` oder die obere Aktionstaste auf dem Gamepad löst die Fähigkeit der gewählten Figur aus. Der Host entscheidet über Auslösung und Ziel. Während eines Shops, in der Pause, außerhalb einer aktiven Welle und im Down-Zustand ruht die aktive Eingabe. Ein HUD-Feld zeigt Name, Stufe und Abklingzeit. Farbige Kegel, Linien und Flächen zeigen am Boden, wo eine Fähigkeit wirkt. Koop synchronisiert den Effekt und die Zeitbasis über den Pawn und die Serverzeit.

| Figur | Fähigkeit im Gefecht |
| --- | --- |
| Leonidas | Wasserfächer mit Schaden, Schub und Verlangsamung. |
| Sylvia | Bullseye wirft zwölf Dartpfeile gleichzeitig auf ein Ziel und markiert den Einschlag. |
| Sebbo | Sprintet in Bewegungsrichtung, ist kurz geschützt und betäubt nahe Gegner am Ziel. |
| Ranger | Markiert Gegner im Fächer für fünf Sekunden erhöhten HP-Schaden. |
| T.Boehmer | Beschleunigt verbündete Figuren im Umkreis und verlangsamt Gegner. |
| Nova | Steigert für vier Sekunden eigenes Angriffstempo und Krit-Chance. |
| Kleeblatt | Lässt Material fallen und zieht einen Kurzbonus für Heilung, Tempo oder Angriffstempo. |
| Ingenieur | Platziert ein sechs Sekunden feuerndes Geschütz. Technik erhöht dessen Schaden. |
| Cyborg | Passiver Notstrom fängt einen tödlichen Treffer höchstens einmal pro Welle ab. Er stellt Basis 30 % der maximalen LP wieder her und löst eine Elektro-Nova aus. |
| Rockstar | Verursacht einen radialen Stoß und erhält kurz Bewegungstempo. |
| Greta | Zieht Gegner mit wiederholten Impulsen in eine Fläche, bremst und beschädigt sie. |
| David | Wirft ein Power-Paket mit Material, Heilung und Angriffstempo im Zielbereich. |
| Ö | Betäubt und verlangsamt Gegner im Umkreis und verbessert das Angriffstempo naher Verbündeter. |
| Blindgänger | Markiert eine Sprengfläche, die nach 0,82 s detoniert. |
| Baustellen-Petra | Zieht ein einzelnes Ziel heran und löst eine Druckwelle am tatsächlich erreichten Ort aus. |
| Kobra | Stürmt bis vor den Gegner. Der Aufprall betäubt und markiert Ziele. |

- Je zusätzlicher Stufe kommen 18 % des Basiswerts zu den skalierenden Fähigkeitseffekten hinzu. Eine Cooldown-Karte multipliziert die nächste Abklingzeit mit 0,88 bis zur Untergrenze von 1,5 s. 19 der 24 direkten Stat-Karten sind damit aktiv. Technik, Glück, Ernte, EP-Gewinn und Abpraller sind als direkte Karten weiter gesperrt.
- Der Heldenname wird beim Koop-Beitritt vor der Pawn-Erstellung auf dem Server aufgelöst. Die laufende Runde hat keinen Heldenwechsel, der Gesundheit, Fähigkeit oder Cooldown zurücksetzt. Nova, Cyborg und Blindgänger starteten zuvor wegen der Skalierung negativer LP-Modifikatoren mit negativem Maximalleben. Die negativen Autorenwerte werden jetzt als direkte LP-Abzüge berechnet, die positiven Boni behalten ihren früheren Betrag.
- Der Editor-Prüflauf `-ws2abilityproof=1` bestätigte 16 Fähigkeiten und wies sämtliche unmittelbar wiederholten Versuche ab. Der Löschstrahl verursachte 36 LP vorn und 0 LP hinten. Eine gleiche Probe mit und ohne Rangermarke verursachte 27 und 20 LP. Sebbo legte 310 cm zurück und nahm beim gleichen Prüftreffer 0 statt 18 LP Schaden. Sylvia heilte 30 LP und gab 4 Rüstung. Cyborg fing einen tödlichen Treffer bei 30 % LP ab und blieb nach Ablauf des Cooldowns in derselben Welle gesperrt. Novas Rang-2-Probe erhöhte den Angriffstempo-Bonus von 80 auf 94,4 Prozentpunkte und verkürzte den Cooldown von 14 auf 12,32 s. Beleg `Build/ws2_abilities_v2_matrix.audio.log`.
- Im dichten Editor-Lauf mit 300 Startgegnern erfasste der Löschstrahl 32 Ziele. Die ausgelöste Aufnahme zeigt den Wasserfächer bei 267 Gegnern und 9 s Abklingzeit. Der Fähigkeitsklang wurde bei offenem, nicht stummem Audiokanal ausgegeben. `-ws2abilityshots=<absoluter Pfadstamm>` erfasst den eigenen projizierten Fähigkeiteneffekt. Beleg `Build/ws2_abilities_v2_dense.audio.log`.
- Das entpackte Windows-Shipping-ZIP bestand den dichten Gefechtslauf mit den bisherigen Trefferformen und Beuteeffekten. In einer getrennten Runde bestätigte es alle 16 Fähigkeiten. Die Kaufprüfung bestätigte 19 aktive und fünf gesperrte Stat-Karten. Stufe und Cooldown-Karte kosteten jeweils 13 Material in Welle 1. Belege `Build/ws2_abilities_shipping.trace` und `Build/ws2_abilities_shipping_matrix.trace`.
- Der beschleunigte Regressionslauf aus der entpackten Fassung erreichte 20 von 20 Wellen. Der bisherige Validator meldete mit vier Levelaufstiegen und 19 Shop-Sitzungen elf bestandene Prüfungen. Die 98 Unit-Tests und der lokale Release-Preflight waren erneut erfolgreich. Beleg `Build/ws2_abilities_progression_shipping_warmerdamm.json`.
- In zwei lokalen Shipping-Prozessen löste Blindgänger als Client den Sprengsatz per Q aus. Der Host protokollierte den Cast für denselben Spieler, und der Client zeichnete zwei projizierte Warnringe und 9,965 s Rest-Cooldown. Beide Rollen erreichten Welle 3 und Level 5. Die LAN-Testautomatik ersetzt den Gegnerbestand 0,6 s nach dem Beitritt. Erster und späterer Versuch belegen deshalb die Eingabe, Replikation, Warnfläche und Detonation, und meldeten in diesem Ablauf jeweils null Treffer. Belege `Build/ws2_abilities_shipping_direct_host.trace` und `Build/ws2_abilities_shipping_direct_client.trace`.
- Den Sprengschaden getrennt in einer dichten Editor-Welle ohne LAN-Testautomatik geprüft. Die Warnfläche war bei 268 Gegnern sichtbar. Danach traf die tatsächliche Detonation 239 Ziele bei einem Radius von 299 cm. Beleg `Build/ws2_blast_dense_editor.audio.log`.

### Vorwarnung bei Bossangriffen

Der Host speichert Position, Richtungen und Zeitpunkt beim Ausholen. Derselbe Plan steuert die Bodenwarnung und den anschließenden Beschuss. Der Boss hält seine Position während der Vorwarnung. Wandert der Spieler aus einem gezielten Fächer, dreht die laufende Salve ihre Richtung nicht mit. Die Anzeige verwendet gestrichelte Bahnen in Bernstein und Rot und einen eigenen Warnklang.

| Warnbild | Was anschließend auslöst | Vorlauf |
| --- | --- | --- |
| Radiale Richtungsmarken | Ring oder langsame Minen aus den markierten Richtungen | 0,62 s |
| Fächer mit Randstrahlen | Gerichtete Salve im gespeicherten Fächer | 0,68 s |
| Vier Achsen | Vier schnelle Projektile entlang den Richtungen | 0,72 s |
| Gestaffelte Richtungsmarken | Streusalve entlang den vorab gewählten Richtungen | 0,74 s |
| Korridor mit Richtungspfeilen und abgerundeten Enden | Ansturm bis zum freien Ende des Korridors. Berührung kann einmal pro Spieler Schaden verursachen. | 0,82 s |

- Projektilzahlen, Geschwindigkeiten, Schaden und Beschwörungen folgen den bestehenden Mustern. Die historischen Namen `spiral` und `stoneRain` kündigen den tatsächlich implementierten schmalen Fächer beziehungsweise die Projektilstreuung an. `lasergrid`, `spireLasers` und `rails` feuern vier Projektile. Die Vorwarnung zeichnet deren Bahnen.
- Phasenwechsel, Betäubung, Tod oder ein Arena-Reset entfernen eine noch nicht aufgelöste Warnung. Der Ansturm hält vor Hindernissen. Der Schwung kann höchstens einmal pro Spieler Kontakt auslösen. Der Host repliziert aktive Warnungen samt Seriennummer und Serverzeit. Die Warnung bleibt beim geöffneten Shop über dem Spielfeld sichtbar.
- `-ws2bosswarningmatrix=1` prüfte die 24 Phasen aller acht Bosse. Zwischen Warnbeginn und Angriff vergingen 0,620 bis 0,821 Spielsekunden. Auf Protokollgenauigkeit stimmen Ursprung und Flugrichtung überein. Die Abbrüche durch Phasenwechsel, Betäubung und Tod erzeugten keinen Schuss derselben Warnung. Beleg `Build/ws2_boss_final_matrix.audio.log`.
- Bei 300 Startgegnern zeigt die Aufnahme den Dampffächer der Thermalquelle bei 283 aktiven Gegnern. Zum Aufnahmezeitpunkt blieben 0,522 Spielsekunden. Danach feuerte die Phase nach insgesamt 0,682 s ihre 22 Projektile. Der Warnklang lief über einen aktiven Audiokanal. Beleg `Build/ws2_boss_final_dense.audio.log`.
- `-ws2bosswarningchargeproof=1` platzierte Leonidas auf der angekündigten Bahn des Kurhaus-Kolosses. Der Ansturm zog ohne Prüfunverwundbarkeit genau einmal 22 LP ab. Die LP fielen von 80 auf 58. Beleg `Build/ws2_boss_charge_contact.audio.log`.
- Das entpackte Shipping-ZIP bestand dieselbe Bossmatrix mit 24 Phasen und drei Abbrüchen. Der dichte Shipping-Sololauf hat zudem die Trefferformen, Beute und Shop-Anzeige geprüft. Belege `Build/ws2_boss_warnings_shipping_matrix.trace` und `Build/ws2_boss_warnings_shipping.trace`.
- Im lokalen Shipping-Koop zeichneten Host und Client dieselbe Vorwarnung der Thermalquelle mit Seriennummer 1 und je neun Bildschirmbahnen. Beim Erstellen der Bilder blieben 0,525 s beim Host und 0,526 s beim Client. Der Host feuerte nach 0,683 s die 22 angekündigten Projektile. Beide Prozesse beendeten die Prüfung mit `NETVERIFY … RESULT PASS`. Belege `Build/ws2_boss_warnings_shipping_direct_retry_host.trace` und `Build/ws2_boss_warnings_shipping_direct_retry_client.trace`.

### Shop zwischen regulären Wellen

Der alte Stand startete Welle 2 bei geöffnetem Shop. Ohne Eingabe kaufte er danach einen Medi-Blaster für 32 Material. Der reguläre Vergleichslauf am Warmen Damm begann den Shop mit 95 Material und endete nach dem automatischen Kauf mit 63. Beleg `Build/ws2_shop_before_editor.trace`.

- Der reguläre Shop hält den nächsten Wellenstart an, bis jemand ein Angebot kauft oder der Host **Weiter ohne Kauf** wählt. Bei einem Kauf prüft der Host erneut Angebot, Revision und gemeinsame Kasse. Die Figur, die den Kauf auslöst, erhält die Verbesserung. Im Solo erscheint dieselbe Option zum Überspringen.
- Angebote und Aktionen sind anklickbar. Die Zahlentasten `1`–`3` wählen ein Angebot, `R` zieht neue Angebote zum angezeigten Materialpreis und `0` setzt die Runde beim Host oder im Solo ohne Kauf fort. Unbezahlbare Karten bleiben sichtbar.
- Während der Pause zwischen den Wellen setzt Bodenschaden aus. Passive Regeneration setzt erst mit der nächsten Welle wieder ein. Der automatisierte Prüfbetrieb mit `-ws2auto` behält seinen eigenen Takt.
- Die aktuellen Angebote nutzen breitere Karten mit größeren Namen und Effekten. Preis und Fehlbetrag stehen in eigenen Zeilen. Die Kaufbestätigung nennt im Koop den Käufer, die Verbesserung und den Materialabzug.
- Nach einem regulären Kauf oder **Weiter ohne Kauf** kündigt das HUD die kommende Welle an. Der Host setzt die Startzeit 1,5 s nach der Entscheidung. Gäste berechnen ihren Countdown aus derselben replizierten Serverzeit. Das Shopfenster gibt vorher das Spielfeld frei und die Figuren können sich neu positionieren. Währenddessen läuft die beendete Welle nicht weiter.
- Die finale ShopFlowPreview hielt den regulären Shop in den Prüfläufen mindestens 10,5 s offen. Der Solo-Kauf zog 22 von 93 Material ab. Beim Überspringen blieben 93 erhalten. Der Kauf des Koop-Clients zog einmalig 42 von 83 Material ab und wurde Slot 1 zugeordnet. In allen drei Fällen lief der 1,5-s-Vorlauf bis zum einmaligen Start von Welle 2. Der Client zeigte die Server-Deadline im eigenen HUD. Belege `Build/shop-flow/solo-buy.trace`, `solo-skip.trace`, `regular-coop-buy.json` und `regular-coop-client.trace`.
- Die Kaufquittung im 720p-Bild zeigt Kiosk-Manni, den Feuerwehrhelm und 22 Material Abzug zusammen mit dem Countdown. Im separaten Null-Material-Test blieben alle drei Angebote lesbar und die Fehlbeträge standen neben den Preisen. Belege `Build/shop-flow/solo-buy-countdown.png`, `shortage.png` und `shortage.json`.
- Im regulären Editor-Lauf warteten Kauf und Überspringen jeweils 10,502 Spielsekunden. Das Überspringen ließ den Vorrat bei 94. Der Kauf zog 22 von 95 Material ab. Der Wellenstartzähler blieb in beiden Läufen bei genau einem Start von Welle 2. Belege `Build/ws2_shop_editor_skip.trace` und `Build/ws2_shop_editor_buy.trace`.
- Der Shipping-Regenerationsprüfstand setzte beim Öffnen 154,50 LP und eine Regeneration von 3 LP/s. Nach 10,501 Spielsekunden im Shop standen weiter 154,50 LP und 95 Material. Nach dem kostenlosen Überspringen blieb das Material gleich. Eine Spielsekunde nach dem Start von Welle 2 standen 157,50 LP. Beleg `Build/ws2_shop_shipping_skip.trace`.
- Im entpackten Windows-Paket zog der Solo-Kauf im regulären Lauf 22 von 95 Material ab. Im lokalen Koop blieb der Shop nach dem Überspringversuch des Clients 10,501 Spielsekunden bei 90 Material offen. Der anschließende Kauf per Taste `2` ging an Slot 1 und zog 42 Material für den Sanikoffer ab. Beide Rollen erreichten Welle 2. Belege `Build/ws2_shop_shipping_buy.trace`, `Build/ws2_shop_shipping_lan_host.trace` und `Build/ws2_shop_shipping_lan_client.trace`.

### Bossmaterial und vollständige Kampagne

- Eine Waffe gleicher oder niedrigerer Stufe als die bereits ausgerüstete Waffe ist für den jeweiligen Käufer mit „Bereits ausgerüstet“ markiert. Im normalen lokalen Koop war dieselbe Nunchaku-Karte beim Host gesperrt und für den Gast kaufbar. Der Host behielt bei der Ablehnung sein Material. Der Gast kaufte einmalig für 32 Material. Welle 2 startete nach dem Countdown. Beleg `Build/boss-reward/final/buyer-rerun/report.json`.
- Ein bestätigter Bossabschuss bucht die vorgesehene Belohnung in die gemeinsame Kasse und setzt eine kurze Materialmeldung. Normale Gegner hinterlassen Material in der Arena. Kurhaus brachte im beschleunigten lokalen Koop-Prüflauf +60 Material. Beim Händler sahen beide Spieler 154 Material. Der Kauf erfolgte vor Welle 20. Der Marktturm zahlte +200 und beide Endansichten meldeten 298 Material. Die Kassenabrechnung umfasst auch gewöhnliche Material-Pickups. Beleg `Build/boss-reward/final/coop-rerun/report.json`.
- Der vollständige Lauf am Warmen Damm startete bei Welle 1 und gewann Welle 20 nach 11:14 Minuten ab Programmstart. Er spielte 570 Spielsekunden in den 19 regulären Zeitwellen und besiegte die Thermalquelle mit 9.500 LP in allen drei Phasen. Der Testpilot verwendete Prüfunverwundbarkeit, eine kleine Bewegungsrunde und 19 Käufe bei 19 Entscheidungen. Jede nächste Welle wartete auf die Händlerentscheidung und den regulären Vorlauf von 1,5 s. Beleg `Build/boss-reward/final/campaign/report.json`.
- Der getrennte Durchlauf mit verwundbarem Ranger endete in Welle 9 mit einer Niederlage. Beleg `Build/boss-reward/final/vulnerable/run.json`.
- Die dichte Probe am Warmen Damm erreichte 300 Gegner. Normaler Treffer, kritischer Treffer und Block waren bei 298, 291 und 293 aktiven Gegnern im Bild. Belege `Build/boss-reward/final/hit-feedback/report.json`.
- Der eigenständige Solo-Prüfpfad `-ws2campaignproof -ws2campaignproofmove -ws2shoptestsolo=1 -ws2wavecadencetrace=1 -ws2bossdefeattrace` nutzt die normalen Shopaktionen und Wellenzeiten. Für vergleichbare reguläre Zeiten bleiben `-ws2auto` und `-ws2quit` aus.

### Wiederbelebung und Rundenergebnis

- Solange mindestens ein anderer Spieler steht, läuft für die ausgeschaltete Figur ein persönlicher Countdown von 3,2 Sekunden. Der Host gibt nach der Wiederbelebung volle LP und 1,25 Sekunden Schutz. Herkömmliche Heilung, Stufenaufstieg und automatische oder manuelle Waffen können den ausgeschalteten Zustand nicht aufheben.
- Fällt der letzte Spieler, stoppt der Host den Wellenfortschritt und storniert ausstehende Wiederbelebungen. Das Ergebnis bleibt mit Arena, Welle, besiegten Gegnern und Level sichtbar. Im Solo und auf dem Host startet **Erneut spielen** einen frischen Versuch. Gäste bleiben verbunden und behalten Helden und Spielerslot. Ausrüstung, LP, Kills, Level und Materialvorrat gehen auf den Ausgangsstand zurück.
- Siege und Niederlagen eines vollständigen Runs zählen einmal für das lokale Profil. Im Profil wird ein Arenaabschluss erst bei einem Sieg gesetzt. Der Bericht eines siegreichen Runs wird auch bei einem sofortigen Neustart geschrieben.
- Im Editor bestand die Einzelwiederbelebung nach 3,203 Spielsekunden mit 212 LP und abgefangenem Schaden. Beim gestaffelten Ausfall in Welle 4 lagen 0,802 Sekunden zwischen den letzten beiden Ausfällen. Die Team-Niederlage blieb über 4,803 Sekunden stabil. Im getrennten Timer-Szenario endete der Versuch 0,399 Sekunden vor Ablauf von Welle 20 als Niederlage. Der Solo-Kontrolllauf bestand den Sieg am Zeitlimit. Für die beiden Timer-Szenarien lief Welle 20 beschleunigt und ohne Boss.
- Im entpackten Windows-Paket erfolgte die Einzelwiederbelebung nach 3,201 Sekunden. Der vollständige Team-Ausfall 0,397 Sekunden vor Ende von Welle 20 blieb eine Niederlage. Host und Client sahen dieselbe Niederlage und Lauf 2 in Welle 1 mit 80 Material, Level 1, 0 XP und 0 Kills. Der schnelle Solo-Neustart nach einem Sieg erfolgte nach 0,801 Sekunden. Beide Ergebnisdateien hielten den Abschluss von 20 Wellen fest. Belege unter `Build/run-outcome/`.
- Der erste Endgegnerlauf erreichte Phase 3 vor dem Zeitlimit von 120 Sekunden. Mit verlängertem Zeitlimit endete der Lauf nach einem tatsächlichen Sieg über die Thermalquelle in Welle 20 mit 180 besiegten Gegnern und Level 17. Die drei Phasen stehen im Bericht, der Host protokollierte `RUN OUTCOME ... outcome=victory`. Belege `Build/ws2_run_outcome_boss_long_shipping_warmerdamm.json` und `.trace`. Der Prüflauf setzte den Boss auf 600 LP und verwendete Unverwundbarkeit.

### Eigene Treffer und gegnerische Bodengeschosse

- Die betroffene Spielfigur zeigt beim Schadenseingang einen kurzen Bogen mit Richtungspfeil. Gift hat zwei gelbgrüne Bögen. Die Markierung blendet innerhalb von 0,38 s aus. Mit `-ws2damagetrace=1` erfasst der Server die Schadensquelle und das lokale HUD die dargestellte Richtung. `-ws2damageshot=<Pfad.png>` erfasst einen sichtbaren Nahkampf- oder Projektiltreffer.
- Die Flugbahnen gewöhnlicher Bodengeschosse prüfen den ersten Treffer entlang ihrer Strecke. Der Spucker-Schuss wurde am Hindernis abgefangen und erzeugte einen Funken. Im offenen Korridor zog derselbe Angriff 6 LP ab. Der Mörser traf über dieselbe Deckung für 10 LP. Der eigenständige Prüffall läuft mit `-ws2shoptestsolo=1 -ws2enemycoverproof`. Beleg `Build/incoming-damage/cover/report.json`.
- Beide verwundbaren Ranger-Läufe erreichten den Prüfpunkt zu Beginn von Welle 11. Sie verwendeten dieselbe automatische Grundroute und reguläre Wellenzeiten. Die Ausweichautomatik erhielt im zweiten Lauf keine geeignete Nahkampfwarnung. In Welle 9 erlitten die Ranger 75 bis 92 LP Projektilschaden. Belege `Build/incoming-damage/control/verified-report.json` und `Build/incoming-damage/adaptive/verified-report.json`.
- In einer eigenen Prüfsituation mit 64 Läufern trat der verwundbare Ranger nach sichtbarer Warnung zur Seite. Der Server bestätigte den regulären Ausweichstart. Der Angriff verfehlte den Ranger. Zusätzlich bestanden alle sechs Einzelprüfungen für den Ausweichschritt, darunter der Stopp an einer dünnen Wand, die Abklingzeit und der Vergleich zwischen Stehenbleiben und Ausweichen bei einem Läuferangriff. Belege `Build/incoming-damage/evade/report.json` und `Build/incoming-damage/evade-mechanics-verified/result.json`.
- Normale Treffer, Block und Krit blieben in der dichten Warmer-Damm-Probe getrennt erkennbar. Sie erschienen bei 298, 292 und 293 Gegnern. Beleg `Build/incoming-damage/dense-rerun/report.json`.

### Spuckerbahn und Mörsereinschlag

- Der Spucker fixiert die hellgrüne Schussbahn 0,38 s vor dem Schuss. Der bisherige Treffer zieht 6 LP ab. Seitliches Ausweichen aus der Bahn hält die Figur unverletzt. Deckung fängt das Bodengeschoss ab, auch wenn sie erst nach dem Abschuss in die Bahn rückt.
- Der Mörser legt vor dem Abschuss einen festen orangefarbenen Zielkreis mit 74 cm Radius an. Ein innerer Bogen zeigt die verbleibende Zeit. Nach 0,34 s startet die Granate. Sie fliegt 1,35 s über Deckung und verursacht 10 LP Schaden im angekündigten Bereich. Wer die Fläche verlässt, bleibt unverletzt. Betäubung oder Abschuss des Mörsers brechen das Ausholen ab. Eine bereits gestartete Granate fliegt bis zum Einschlag.
- Der integrierte Einzeltest bestätigte 9 Fälle mit ungepanzertem, verwundbarem Ranger. Der lokale Koop bestätigte gleiche Startpunkte, Zielpunkte und Zeiten für 14 Spuckerbahnen und 7 Mörserangriffe. Belege `Build/ranged-warnings/verified/native/report.json`, `Build/ranged-warnings/verified/spitter/report.json` und `Build/ranged-warnings/verified/mortar/report.json`.
- Der verwundbare Ranger mit automatischer Bewegung erreichte den Prüfpunkt zu Beginn von Welle 11. Der reguläre Lauf protokollierte bis dahin 28 abgefeuerte Spucker-Geschosse und 29 Mörsereinschläge. In Welle 9 summierte sich der Projektilschaden auf 74 LP. In dieser Welle wurden 4 Spucker-Geschosse und 10 Mörsereinschläge protokolliert. Beleg `Build/ranged-warnings/verified/campaign/report.json`.
- Die dichte Probe am Warmen Damm erreichte 300 Gegner. Normaler Treffer, Block und Krit erschienen bei 298, 293 und 292 Gegnern. Beleg `Build/ranged-warnings/verified/dense/report.json`.

### Modelle und Bewegung von Spucker und Mörser

- Der Spucker hat vier Gelenkbeine, einen grünen Rückentank und einen asymmetrischen Kiefer. Das Modell hat 788 Dreiecke und 428 Animationsspalten. Der Mörser hat eine kupferfarbene Panzerung, vier in diagonalen Paaren laufende Beine und ein offenes, nach oben gerichtetes Rohr. Sein Modell hat 736 Dreiecke und 424 Animationsspalten. Die editierbaren Quellen liegen in `Art/Source/enemy_spitter_reservoir.blend` und `Art/Source/enemy_mortar.blend`. Beide Gangzyklen haben 20 Frames bei 24 Bildern pro Sekunde.
- `Tools/import_enemy_vat_variants.py` importiert mit `WS2_ENEMY_VARIANT_TARGET=ranged_art` beide Meshes und die zugehörigen Vertex-Animationsatlanten. Der getrennte Prüfprozess bestätigte Bodenpivot, Material, Dreiecke und die UV-Adressierung pro Flächenecke. Der erste Import meldete für beide FBX-Dateien fehlende Glättungsgruppen. Der Prüflauf lud beide Pakete mit 0 Fehlern und 0 Warnungen. Belege `Build/ranged-enemy-art/verified/import.json` und `verify.json`.
- Die Gegner richten das Modell an ihrer Blickrichtung aus. Das Ausholen folgt dem serverseitigen Start der Vorwarnung. Der Rückstoß beginnt mit dem Abschuss und klingt über 0,28 s aus. Der Client übernimmt die quantisierte Körperpose im vorhandenen Gegnersnapshot. Für die neuen Modelle fielen 0 weitere Meshy-Credits an.
- Im entpackten Shipping-Paket bestanden alle neun Treffer- und Deckungsfälle. Host und Gast auf demselben PC zeichneten beide Körperposen und dieselben Bahnen und Ziele für 14 Spucker- und acht Mörserangriffe. Belege `Build/ranged-enemy-art/verified/native/report.json`, `spitter/report.json` und `mortar/report.json`.
- Die Bildprobe bei 1280 × 720 startete je Art 300 Gegner. In der dichten Aufnahme projizierten 249 Spucker und 255 Mörser ins Bild. Alle wurden mit ihrer tatsächlichen Blickrichtung an den Renderer übergeben. Vergleichsläufe hielten Positionen und Kamera für das bisherige Modell, das neue Modell und die Animationsframes 0 und 8 gleich. Beide Schrittphasen ergaben messbar andere Bildpunkte an den Gegnerkörpern. Prüfbericht und Tafeln liegen unter `Build/ranged-enemy-art/verified/visual`.
- Für eine Vergleichsaufnahme `-ws2perf=300 -ws2perfarchetype=spitter` oder `-ws2perfarchetype=mortar` und `-ws2enemyvisualshots=<absoluter Pfadstamm>` setzen. `-ws2legacyrangedart` wählt die früheren Modelle. `-ws2spitterframe=8` und `-ws2mortarframe=8` fixieren je eine Schrittphase. `-ws2rangedarttrace` protokolliert den vom Renderer verwendeten Körperwinkel beim Ausholen und Rückstoß.
- Die dichte Probe am Warmen Damm erreichte 300 Gegner. Die drei Marker wurden bei 298 aktiven Gegnern für den normalen Treffer, 293 für den Block und 266 für den kritischen Treffer bestätigt. Beleg `Build/ranged-enemy-art/verified/dense/report.json`.

### Rhythmus regulärer Gegnerwellen

- `WS2WaveCadence.cpp` verteilt die geplante Gegnerliste über die verfügbare Spielzeit. Zwei Abschnitte mit wenigen neuen Gegnern wechseln mit dichteren Schüben. Der Schlussansturm erhält je nach Welle 19 bis 20 % der Liste. Vor dem Abpfiff bleiben zwischen 4,5 und 6,5 Sekunden, in denen bereits erschienene Gegner weiter angreifen können. Bosswellen und beschleunigte Prüfläufe verwenden ihren etablierten Zeitplan.
- Der Host prüft den endgültigen Spawn-Ort nach der Kollisionskorrektur. Er muss in freier Arena und mehr als 620 cm von jeder stehenden Figur entfernt liegen. Bleibt die begrenzte Suche erfolglos, bleibt der Gegner in der Warteschlange und der Host versucht die Platzierung nach 0,18 Spielsekunden erneut. Die Positionssuche hat einen eigenen Zufallsstrom und beeinflusst die Reihenfolge der Gegnerliste nicht.
- Im Editor-A/B am Warmen Damm erschienen in beiden Varianten dieselben 21 Gegner in identischer Reihenfolge. Der letzte Gegner erschien nach 9,831 beziehungsweise 16,501 Sekunden in der 21-Sekunden-Welle. Beim Abpfiff waren in beiden Varianten fünf Gegner aktiv. Die Spawnzeiten messen das Eintreffen von Verstärkung. Der Restbestand und die laufende Simulation bestimmen, wie viel Druck vor Ort bleibt.
- Im entpackten Windows-Paket startete Welle 1 regulär und ohne Unverwundbarkeit. Die Prüfvorrichtung setzte Wellen 8, 12 und 19 einzeln mit Prüfunverwundbarkeit an. Die Dauer lief jeweils in ungekürzter Spielzeit. Der A/B-Vergleich nutzte dieselbe Binärdatei mit `-ws2wavecadence=legacy` beziehungsweise `standard`, `-ws2wavecadencetrace=1` und `-ws2wavecadenceproof=<Welle>`. Verglichen wurden vollständige geordnete Gegnerlisten und die tatsächlich ausgeführten Spawns.

| Welle | Dauer | Gegner je Lauf | Letzter Spawn bisher | Letzter Spawn neu |
| --- | ---: | ---: | ---: | ---: |
| 1 | 21 s | 21 | 9,910 s | 16,501 s |
| 8 | 28 s | 71 | 18,593 s | 23,240 s |
| 12 | 32 s | 99 | 14,144 s | 26,562 s |
| 19 | 39 s | 152 | 12,542 s | 32,500 s |

Im Koop-Prüfstand lagen Host und Client zu Beginn der Welle 8 rund 12,55 m auseinander. Der kleinste Abstand einer der 71 Platzierungen zur jeweils näheren Figur betrug 620,064 cm. Beide Figuren blieben für den Test unverwundbar. Die Prüfung bestätigte 28 volle Spielsekunden bis zum Wellenende, eine leere Warteschlange und die replizierte Welle 8 am Client. Rohtraces und Berichte liegen unter `Build/wave-cadence/`.

### Gefechtsmix

- Der Welt-Mixer priorisiert Kampfgeräusche, Rückmeldungen und Warnsignale getrennt. Pro Gruppe laufen höchstens sechs, fünf beziehungsweise drei von ihm verwaltete Stimmen. Jede prozedurale Stimme endet nach ihrer Clipdauer plus 35 ms Puffer. Die drei Klangvarianten pro Ereignis werden je Spielwelt wiederverwendet. Ein Neustart im selben Koop räumt noch laufende Stimmen und alte Absenkungen auf.
- Normale Treffer, Blocks und Krits verwenden die Klassifizierung nach Schild und Rüstung. Krits haben einen eigenen Sendetakt. Die Bosswarnung der Thermalquelle hat zwei kurze Pulse. Warnungen senken auch laufende Schüsse, Treffer und Abschüsse um 9 dB. Nach der Haltezeit erholt sich die Kampfgruppe über 240 ms.
- `-ws2audiomix=legacy` verwendet den bisherigen Klangpfad für den Vergleich. `-ws2audiomixtrace=1` ergänzt die Paket-Traces um Lautstärke, Gruppe und Aufnahmezeit. Die A/B-Aufnahme greift gezielt den jeweiligen Windows-Spielprozess und seine Kinder ab. Das isolierte Testprofil setzt die Lautstärke bei fehlendem Fokus auf 1, damit die verdeckte Aufnahme den Mixer tatsächlich hören kann.
- Beide Windows-Aufnahmen starteten mit 300 Gegnern und aktivierter Unverwundbarkeit. An protokollierten Auslösezeitpunkten sank das 95. Perzentil der aktiven Unreal-Stimmen von 32 auf 4. Die acht Warnungen senkten die Kampfgruppe um 9 dB. Der neue Mix löste sieben Block- und zehn Krit-Signale bei laufendem Audiogerät aus. Seine Aufnahme erreichte −18,22 dBFS Spitze. Beide Mitschnitte enthielten keine übersteuerten Samples und keine gemeldeten Aufzeichnungslücken. Belege `Build/combat-mix/windows-report.json` und Paket-Traces.
- Der PCM-Abgleich fand im Windows-Mitschnitt alle acht neuen Warnungen mit beiden Pulsen und der jeweils protokollierten Klangvariante. Der Versatz zwischen Spiel- und Aufnahmedaten wurde über einen unabhängig erkannten Fähigkeitsklang kalibriert. Der 6,15-Sekunden-Hörvergleich beginnt mit dem bisherigen Mix und spielt danach den neuen bei den jeweils aufgezeichneten Pegeln. Beleg `Build/combat-mix/warning-waveform-report.json`.
- Im lokalen Koop zeichneten Host und Client dieselbe Warnfläche, spielten den Warnton bei offenem Audiogerät und senkten ihre Kampfgruppe um 9 dB. Beide Rollen erreichten Welle 3. Belege `Build/ws2_combat_audio_shipping_lan_host.trace` und `Build/ws2_combat_audio_shipping_lan_client.trace`.

### Gegnernavigation an Hindernissen

Gewöhnliche Bodengegner nutzen gemeinsame Routenfelder für ihr aktuelles Spielerziel. Die Felder haben auf den vorhandenen Arenen 20 cm Rasterabstand und zwei Radienstufen. Jeder gewählte Schritt prüft die aktuellen Rechtecke der Hindernisse und endet am nächsten Wegpunkt. Die Änderung greift beim Zulaufen auf den Spieler. Flugrouten, Umkreisen, Ausweichen, Teleportation und angesetzte Angriffe folgen ihren jeweiligen Bewegungsregeln.

Im Editor liefen je 32 Läufer mit identischen Startpositionen zehn Simulationssekunden gegen dieselbe Arena-Geometrie. Gemessen wurden die Querung des Hindernisses und die Annäherung auf höchstens 105 cm.

| Hindernis | Umrundet, bisher → neu | Bis auf 105 cm, bisher → neu | Erste Annäherung, bisher → neu |
| --- | --- | --- | --- |
| Musikpavillon | 1 → 32 | 1 → 25 | 4,75 → 2,27 s |
| Bewegliche Hecke | 32 → 32 | 21 → 30 | 6,57 → 3,15 s |

Die Hecke verschob sich in beiden Läufen um bis zu 119,10 cm. Der Prüfstand registrierte bei beiden Hindernissen null Durchdringungen der Kollisionsgrenzen. Ein getrenntes Geometriemodell prüfte auch den Eckfall und eine echte Labortür bei zwei Simulationsschrittgrößen. Berichte und Rohtraces liegen unter `Build/enemy-navigation/`.

Im entpackten Windows-Shipping-Paket kamen am Pavillon 32 statt 1 Läufer bis auf 105 cm an den Spieler heran. An der beweglichen Hecke waren es 31 statt 21. Die erste Annäherung sank am Pavillon von 4,77 auf 2,27 s und an der Hecke von 6,50 auf 2,70 s. Bei einer Heckenbewegung von bis zu 119,47 cm protokollierte der Prüfstand für beide Hindernisse null Durchdringungen. Beleg `Build/enemy-navigation/windows-obstructions.json`.

Die Szenarien lassen sich am Warmen Damm mit `-ws2invuln=1`, `-ws2enemynavproof=1` für den Pavillon beziehungsweise `-ws2enemynavproof=moving` für die Hecke starten. `-ws2legacyenemynav` aktiviert das alte Verhalten im Vergleichslauf. Die Zeilen `ENEMY NAV START` und `ENEMY NAV RESULT` kennzeichnen die Messung.

Im dichten Editor-Lauf blieb der Warme-Damm-Wegweiser geladen. Der Lauf erreichte 301 gleichzeitig lebende Gegner und zeichnete eine Warnphase der Thermalquelle. Das entpackte Windows-Paket zeichnete den normalen Treffer und den Krit bei 299 Gegnern sowie den Block bei 293 Gegnern. Beide Tests verwendeten Leonidas mit aktiver Prüfunverwundbarkeit. Belege `Build/enemy-navigation/editor-dense.json` und `Build/enemy-navigation/windows-dense.json`.

Ein weiterer Lauf desselben Windows-Pakets protokollierte bei aktivem Audiogerät 62 normale Trefferklänge, drei Block-Klänge, zehn Krit-Klänge und acht Bosswarnungen. Der prozessgebundene WASAPI-Mitschnitt dauerte 25,92 s und erreichte −17,43 dBFS Spitze ohne übersteuerte Samples oder gemeldete Lücken. Belege `Build/enemy-navigation/windows-audio.json`, `windows-audio.trace` und `windows-audio.wav` im selben Ordner.

### Läufer und Schlurfer

Der Läufer ist nach vorn geneigt und trägt eine ziegelrote Jacke mit asymmetrischer Schulter. Der Schlurfer ist breiter, trägt eine oliv-ockerfarbene Arbeitsjacke und setzt seine Stiefel unterschiedlich auf. Beide Blender-Quellen enthalten die vollständige Bewegungsschleife. Die Assets wurden lokal und ohne weitere Meshy-Credits erstellt.

| Gegner | Mesh | Geometrie | Atlas | Bewegung |
| --- | --- | --- | --- | --- |
| Läufer | `SM_RunnerFeral` | 636 Dreiecke, ein Materialslot | 344 × 20 | 20 Frames bei 30 fps |
| Schlurfer | `SM_WalkerWeathered` | 693 Dreiecke, ein Materialslot | 377 × 24 | 24 Frames bei 18 fps |

Das GPU-Material übernimmt die Eckfarben aus Blender und dreht den animierten Versatz mit der Gegnerinstanz. Die Ausrichtung folgt der tatsächlich zurückgelegten Strecke. Der Host sendet die Richtung als quantisiertes Byte im Gegner-Snapshot. Der Laufzeit-Loader lädt das neue Modell zusammen mit seinem Atlas und Material und fällt bei einem fehlenden Paar auf das bisherige Modell zurück. Die Spielradien betragen 11 cm für den Läufer und 14 cm für den Schlurfer.

Nach dem Import wurden Mesh, Textur und Material in einem getrennten Editor-Prozess neu geladen. Die OBJ-Ausgabe bestätigte alle 344 beziehungsweise 377 UV0-Atlasadressen. Der Editor-A/B prüfte exakt 300 Gegner mit je 75 Läufern und Schlurfern an identischen Positionen bei Simulationsschritt 30 und 180. In der zweiten Aufnahme lagen alle 150 im Sichtfeld. Der gesteuerte Bildvergleich pausierte Spawns und Waffenfeuer. Belege `Build/infantry/asset-verify.json` und `Build/infantry/editor-ab.json`.

`-ws2legacyinfantry` lädt die bisherigen Modelle für einen A/B-Lauf. `-ws2infantryframe=<Nummer>` stoppt die Schleife bei einem bestimmten Atlas-Frame. Mit `-ws2enemyvisualshots=<absoluter Dateistamm>` und `-ws2perf=300` lassen sich die Bilder im unverwundbaren Solo-Prüfbetrieb reproduzieren.

Im entpackten Windows-Paket bestätigte der wiederholte A/B die gleichen 300 Positionen für beide Modellvarianten, mit je 75 Läufern und Schlurfern im zweiten Bild. Eine frühe Aufnahme mit schwarzem Spielfeld wurde verworfen. Der Prüfhelfer kontrolliert jetzt auch, dass die Arena im Bild tatsächlich gerendert wurde. Atlas-Frame 0 und 8 zeigten bei denselben 300 Positionen die unterschiedlichen Posen.

Der getrennte Gefechtslauf mit aktiven Waffen zeichnete Normal- und Krit-Treffer bei 299 Gegnern und den Block bei 296. Der lokale Direktbeitritt bestätigte die Richtungsdaten auf dem Client, die gemeinsame Bosswarnung sowie Welle 3 mit zwei Spielern. Belege `Build/infantry/windows-ab.json`, `Build/infantry/windows-poses.json`, `Build/infantry/windows-dense.json` und `Build/ws2_infantry_lan_client.trace`.

### Brut

Die Brut ist der schnellste Gegnertyp der regulären ersten Welle. Beim geprüften Start stellte sie sieben von 21 Gegnern. Ihre bisherige helle Rundform ähnelte im dichten Bild der Beute. Das neue Modell `SM_SwarmBrood` hat einen flachen rostbraunen Panzer, zwei gegabelte Zangen und sechs Beine mit abwechselnden Bodenkontakten. Die Ausrichtung folgt der tatsächlichen Bewegung, im Koop über die vorhandenen replizierten Blickwinkel. Kollisionsradius und sichtbare Halbbreite betragen 8 beziehungsweise 12 cm.

Die Blender-Quelle ist `Art/Source/enemy_swarm_brood.blend`. Das Modell verwendet 576 Dreiecke und einen Materialslot mit Eckfarben. Der lineare Bewegungsatlas hat 322 Spalten und 20 Frames bei 36 fps. Ein zweiter Blender-Prozess prüfte alle 6.440 Positionen aus der gespeicherten Szene gegen den Atlas. Unreal importierte das Paar mit `WS2_ENEMY_VARIANT_TARGET=swarm` und lud es in einem getrennten Prozess erneut. Der LOD0-Export bestätigte sämtliche 322 Atlasadressen an 1.728 Dreiecksecken. Für dieses Blender-Modell fielen keine weiteren Meshy-Credits an.

`-ws2legacyswarm` lädt die bisherige Brut für den Vergleich. `-ws2swarmframe=<Nummer>` fixiert eine Phase des neuen Modells. Fehlt das neue Mesh oder sein Atlas, lädt der Laufzeit-Loader die bisherige Brut.

Der Editor-A/B lief am Warmen Damm mit 300 Gegnern an identischen Positionen. Bei Tick 180 lagen die Mittelpunkte aller 75 Brut-Instanzen im Sichtfeld. Die helle Rundform verschwand aus der Vergleichsaufnahme. In den dichtesten Gruppen überlagern sich einzelne kleine Gegner weiterhin. Der Vergleich pausiert Spawns und Waffenfeuer. Die regulären Wellen behalten ihre eigenen Gegnerlisten. Belege `Build/swarm/editor-ab.json` und `Build/swarm/asset-verify.json`.

Der Vergleich aus dem entpackten Windows-Paket bestätigte identische Positionen für alle 300 Gegner und zeigte dasselbe Modell in zwei getrennten Animationsphasen. Der erste Windows-Bildlauf zeichnete das HUD über einer schwarzen Welt. Die Bildprüfung wies ihn ab. Die Wiederholung aus demselben ZIP lieferte vollständige Aufnahmen für beide Varianten und beide Animationsphasen. Im getrennten Lauf mit aktiven Waffen wurde das neue Brut-Modell gebunden. Normaler Treffer, Block und Krit wurden bei 298, 295 und 291 Gegnern gezeichnet. Belege `Build/swarm/windows-ab-poses.json` und `Build/swarm/windows-dense.json`.

Die reguläre erste Welle mit verwundbarer Figur platzierte 21 Gegner, darunter sieben Brut-Instanzen. Im lokalen Koop luden beide Prozesse das Brut-Mesh samt Atlas und erreichten Welle 3 auf Level 4. Der Rollenvergleich prüfte die Asset-Bindung. Eine artspezifische Messung der Brut-Blickwinkel im Netz steht aus. Belege `Build/swarm/windows-wave1.json`, `Build/swarm/windows-coop.json` und die beiden Rollen-Traces.

### Nahkampfangriffe von Läufer und Schlurfer

Läufer und Schlurfer kündigen ihre Treffer mit einer festen Fläche am Boden an. Der Läufer hat eine kurze, rosarote Warnung mit schmaler Kapsel. Der Schlurfer holt länger aus und hat eine breitere, lilafarbene Kapsel. Nach dem Start bleiben Angriffsfläche und Blickrichtung fest, auch bei einer kleinen seitlichen Verschiebung. Beim Auslösen zählen der Spielerkörper in der markierten Fläche und freie Sicht zur ursprünglichen Angriffsposition. Aktuelle Mauern und bewegliche Hecken können die Achse beim Ansetzen kürzen und Treffer beim Auslösen abschirmen.

| Gegner | Vorwarnung | Länge × Breite im freien Raum | Schaden vor Rüstung | Erholungszeit nach dem Schlag |
| --- | --- | --- | --- | --- |
| Läufer | 0,29 s | 79 × 24 cm | 6 LP | 0,78 s |
| Schlurfer | 0,52 s | 70 × 46 cm | 8 LP | 1,05 s |

Pro Ziel bereiten höchstens zwei Gegner gleichzeitig einen Angriff vor. Zwischen Starts für dieselbe Figur liegen mindestens 0,18 s. Bei Tod, Betäubung, Verlust des Ziels oder starker Verschiebung des Gegners wird die Warnung entfernt. Der Host entscheidet über Treffer und repliziert die festgelegte Kapsel sowie die Auslösezeit.

Der Editor-Einzeltest setzte dieselbe Figur erneut bei 80 LP in eine freie Bahn. Der alte Kontaktpfad verringerte die LP im ersten Simulationsschritt. Im neuen Pfad verursachten Läufer und Schlurfer jeweils einen Treffer nach der Vorwarnung. Die seitliche Bewegung außerhalb der Läuferkapsel und die Betäubung des Schlurfers ließen die 80 LP erhalten. Belege `Build/melee/editor-report.json` und `Build/melee/editor-candidate.trace`.

Ein nativer Test derselben Geometrieimplementierung bestand drei Profil-, acht Kapsel- und 13 Hindernisfälle. Er prüfte auch die Berührung an Kante und Ecke sowie die aktuelle Position eines verschobenen Blockers. Beleg `Build/melee/geometry-tests.log`.

Ein zusätzlicher Editor-Versuch setzte während der Vorwarnung kurz einen seitlichen Kollisionsblock. Die laufende Simulationskorrektur verschob den Läufer um 3,00 cm. Die Abweichung der Blickrichtung betrug 0,00 Grad. Die Warnfläche blieb gleich und der Angriff löste den vorgesehenen Einzeltreffer aus. Belege `Build/melee/editor-facing.json` und `Build/melee/editor-facing-engine-marker.txt`.

`-ws2legacymelee` schaltet für einen Vergleich auf den alten Kontaktpfad. `-ws2meleeproof=1` aktiviert den Einzeltest. `-ws2meleetrace=1` protokolliert echte Start-, Ansichts-, Treffer- und Abbruchmarker. Die ursprüngliche Kontaktlogik führt Angriffe der übrigen normalen Gegnertypen aus.

Im entpackten Windows-Paket bestanden der Einzeltest und die seitliche Kollisionsprüfung erneut. Im dichten Gefecht entstanden 83 sichtbare Nahkampfwarnungen. Der Prüfstand erfasste die Läuferwarnung bei 300 und die Schlurferwarnung bei 297 lebenden Gegnern. Die Messung bestätigte maximal zwei angesetzte Angriffe auf dieselbe Figur und alle drei bisherigen Trefferformen. Belege `Build/melee/windows-report.json` und `Build/melee/windows-dense.json`.

Die reguläre erste Welle lief mit verwundbarem Spieler über 21 Sekunden und platzierte alle 21 geplanten Gegner. Zwei lokale Prozesse erreichten im normalen Koop-Prüflauf Welle 3 und bestätigten zwei übereinstimmende Läuferwarnungen. Ein zweiter Lauf mit einer gezielt gestarteten Schlurfergruppe bestätigte drei gemeinsame Schlurfer- und zwei Läuferwarnungen. Beide Rollen erreichten erneut Welle 3. Belege `Build/melee/windows-wave1.json`, `Build/melee/windows-coop.json` und `Build/melee/windows-coop-walker.json`.

### Nahkampfwarnungen im dichten Gefecht

- Die Läuferwarnung ist korallenfarben und zeigt einen Richtungspfeil. Die violette Schlurferwarnung zeigt zwei Innenbalken. Die Farblinie misst je nach Restzeit 5,8 bis 7,4 cm und hat eine dunkle Einfassung. Bei einer ausreichend hohen Perspektivkamera liegt die Kontur auf 207 cm entlang derselben Strahlen wie der geprüfte Bodenumriss. Unterhalb dieser Kamerahöhe verwendet sie die tiefer liegende Ebene. Der Abgleich betrifft normale Gegnerkörper und die Spielerkamera am Warmen Damm.
- Je zwei feste Takte mit 300 Panzern wurden in 1280 × 720 und 1920 × 1080 wiederholt. Die Vergleichsschalter `-ws2meleeoutlineproof` und `-ws2legacymeleeoutline` verwenden dieselben Gegnerpositionen und Kamera sowie die Kapselprofile mit 35 Prozent abgelaufener Vorwarnzeit. In der dichteren Aufnahme stieg beim Läufer der Anteil der erkannten Konturabschnitte bei 720p von 70 auf 93 Prozent, bei 1080p von 73 auf 98 Prozent. Die Schlurferkontur war in dieser Aufnahme durchgehend und gewann an sichtbarer Strichbreite. Die protokollierte Konturprojektion stimmte an allen Messpunkten überein. Belege `Build/melee-outline/visual-720p/inspection-report.json` und `visual-1080p/inspection-report.json`.
- Im Gefecht mit aktiver Bewegung und Waffen erschienen die regulären Warnungen bei 300 bzw. 296 Gegnern. Der unabhängige Einzeltest bestätigte die Treffer mit 6 und 8 LP, das Ausweichen aus der Läuferkapsel, den Abbruch durch Betäubung und 0 Grad Richtungsabweichung bei 3 cm seitlicher Korrektur. Ein früher Einzel-Screenshot zeigte nur das HUD. Die Bildprüfung wies ihn ab, und der Logiktest lief aus derselben EXE getrennt erfolgreich durch. Belege `Build/melee-outline/live/report.json` und `logic/report.json`.
- Zwei lokale Prozesse erreichten Welle 3, Level 5 und meldeten 77 übereinstimmende Nahkampfwarnungen beider Typen. Der erste Koop-Test endete auf dem Gast während der Händlerpause, bestätigte aber einen autoritativen Ausweichschritt von 125 cm auf freier Bahn. Im längeren Lauf wies der Host die ausgelöste Eingabe an Deckung korrekt bei 0 cm freiem Weg ab. Beleg `Build/melee-outline/coop/report.json`.
- Editor und Shipping wurden im selben Checkout gebaut. Die Bild- und Spielproben verwendeten die Shipping-EXE `a1d5fbc440d6b6b1055680ef933ee9bfad840fb278fb799f15a26bb09efd66cf` mit den bereits geprüften Daten der TankSteeringPreview. Die SHA-256-Liste bestätigt die übrigen 20 Windows-Dateien. Die integrierte Bildauswertung wurde nach Korrektur des Grafikexports aus denselben unveränderten Aufnahmen erneut ausgeführt. Beleg `Build/melee-outline/runtime-files.json`.

### Ausweichschritt

Shift oder die linke Schultertaste lösen einen gerichteten Ausweichschritt aus. Er nutzt die aktuelle Bewegungsrichtung und im Stand die letzte Eingaberichtung. In freier Bahn legt die Figur bis zu 125 cm in 0,18 s zurück. Der Schritt bremst zum Ende hin und stoppt vor Deckung. Bei weniger als 18 cm freier Bahn kann der Spieler nach einem Positionswechsel sofort neu ansetzen. Die ersten 0,14 s schützen vor vermeidbarem Kontakt-, Nahkampf-, Projektil- und Bossladungsschaden; Gift läuft weiter. Ein Treffer in diesem Fenster schaltet 2,5 s lang +25 % Angriffstempo frei. Danach wirkt Schaden wieder. Das HUD zeigt die 1,6 s Abklingzeit als Balken und Countdown und während des Surges „Adrenalin“ mit Restzeit in Gold. Eine kurze türkise, bei perfektem Ausweichen goldene Spur zeichnet den Weg.

Der Host prüft Richtung, Abklingzeit und Kollision mit den aktuellen Arenagrenzen und Hindernissen. Der Client erhält Bewegung, Spur und Zeitpunkt der nächsten Nutzung vom Host. Im ersten lokalen Koop-Lauf ergab die synchronisierte Clientzeit kurz 1,64 s angezeigte Restzeit. Die Anzeige ist nun auf 1,6 s begrenzt.

Vor diesem Pass bestanden im Unreal-Test bei 30 und 60 FPS je sechs Fälle. Der Schritt legte 125 cm in freier Bahn und 62 cm bis zur dünnen Prüfmauer zurück. Bei etwa 8 cm Abstand begann nur die normale Bewegung. Ein zweiter Tastendruck während der Erholung hatte keinen Effekt. Danach waren erneut 125 cm möglich. Beim identischen Läuferangriff sank Leonidas im Stand von 80 auf 71,3 LP. Mit Ausweichschritt behielt er 80 LP und lag bei der Auslösung 79 cm außerhalb der Trefferfläche. Ein separater echter Kontakttreffer während des Schritts wurde vom i-frame abgefangen; derselbe Treffer nach dem Schritt kostete 7 LP. `-ws2evadeproof=1 -ws2meleetrace=1` aktiviert die Einzelprüfung. Im aktuellen Stand bestand der Headless-Lauf `Build/final_proof10.log` alle sechs Fälle. Der Open-Fall legte 125 cm bei 1,5981 s Abklingzeit zurück, blockte zwei Kontakte im i-frame (80 → 80 LP), nahm im noch laufenden Dash nach dem 0,14-s-Fenster 7 LP (80 → 73 LP) und nach dem Schritt weitere 7 LP (73 → 66 LP). Der Surge stand bei 2,50 s, 2,46 s nach dem zweiten Kontakt, 2,26 s nach dem Schritt und 0,00 s am Ende. Der Cooldown-Fall lehnte den zweiten Druck ab und legte nach 1,3598 s erneut 125 cm zurück; Runner-Hold nahm 8,70 LP, Runner-Escape blieb bei 80 LP.

Für die Sichtprüfung lief der Open-Fall gerendert (`-windowed -ResX=1600 -ResY=900 -UseFixedTimeStep`, 1600×900). Die Aufnahme direkt nach dem geblockten Kontakt zeigt die goldene Zeile „Adrenalin 2,5 s“ in der Ausweichkarte, darunter den beginnenden goldenen Abklingbalken, die goldene Spur und 80 LP. Eine Sekunde später stand dieselbe Karte auf „Adrenalin 1,5 s“, der Balken war weiter gefüllt, die LP bei 66. Der HUD-Zustand las 2,43 s und 1,50 s; der erste Schuss lag im aktiven Dash (`firstActive=1`). Alle fünf HUD-Balken verwenden jetzt den gemeinsamen weißen Füllpinsel `WS2InterfaceStyle::ProgressFill()`, damit ihre deklarierten Farben sichtbar sind: LP rot, Fähigkeit grün, Darts rot, Boss rot, Adrenalin gold. Die normale Aufnahme zeigt den Adrenalin-Balken gold sowie LP rot und Fähigkeit grün; die Dart- und Boss-Balken sind im normalen Spielzustand ausgeblendet. Ein separater Testlauf mit `-ws2hudallbars` (`Build/evade_hud_allbars_surge.png`) zeigt die sonst verborgenen Dart- und Boss-Balken in Rot. Der gerenderte Proof lädt beide PNGs und prüft den linken Füllstreifen unter dem goldenen Adrenalin-Text. Er vergleicht die gemessene Farbe mit `WS2InterfaceStyle::Adrenaline`: `EVADE HUD COLOR result=PASS fillRGB=255,229,160 run=17 fillRGB2=255,229,160 run2=58`, `EVADE HUD SUMMARY ... color=PASS ... cyanRejected=1`. Die frühere Cyan-Aufnahme stammte vom Testhaken `-ws2evadehudcyan`, der den echten Balken absichtlich überschrieb; der Haken ist entfernt. Die Farbprüfung weist Cyan jetzt an einem synthetischen Bild nach: `EVADE HUD COLOR NEGATIVE cyanRejected=1 fillRGB=89,212,246 run=24`; der echte Balken bleibt gold. `-ws2evadehudshot=<absoluter PNG-Stamm>` wartet auf 20 stabile Bilder, zeichnet die Spur vorab und beendet sich nach dem Open-Fall mit `EVADE HUD SUMMARY` und `mode=hud`. Der Lauf lief bei 19 FPS; die sieben alten Shipping-Prozesse liefen weiter, ich habe sie nicht beendet. Der Editor-Build `Build/hud_build12.log` meldet `Result: Succeeded`. Belege `Build/evade_hud_surge.png`, `Build/evade_hud_countdown.png`, `Build/evade_hud_run16.log`, `Build/evade_hud_allbars_surge.png`, `Build/evade_hud_run15.log` und `Build/final_proof10.log`.

Im entpackten Windows-Paket bestanden dieselben sechs Fälle. Der gesonderte dichte Lauf mit Prüfunverwundbarkeit erreichte 300 Gegner und zeichnete den normalen Treffer bei 298, den Block bei 295 und den Krit bei 289 Gegnern. Die Läuferwarnung war bei 300 und die Schlurferwarnung bei 297 Gegnern sichtbar. Der Wegweiser ist auf den Unreal-Aufnahmen am linken Promenadenrand zu sehen. In einem weiteren Lauf protokollierte der Audiomischer 60 normale Trefferklänge, sieben Block-Klänge und zehn kritische Trefferklänge. Der prozessgebundene Mitschnitt dauerte 24,59 s ohne übersteuerte Samples oder Aufzeichnungslücken. Belege `Build/evade/windows-dense.json`, `windows-dense-*.png` und `windows-audio.json`.

Die reguläre Welle 1 platzierte alle 21 Gegner. Der lokale Koop-Test benutzte den echten Shift-Eingabepfad und bestätigte die korrigierte Anzeige beim Client. Die linke Schultertaste ist belegt und steht für einen Test mit physischem Gamepad noch aus. Belege `Build/evade/windows-report.json`, `windows-wave1.json`, `windows-coop.json` und die beiden Rollen-Traces.

### Schütze ab Welle 3

Der Schütze richtet sich auf eine feste Bahn aus und hält während der 0,44 s Vorwarnzeit an. Zwei gestrichelte bernsteinfarbene Linien mit Pfeilspitzen kennzeichnen die Flugbahn. Der Bolzen behält während des Flugs die angekündigte Richtung. Er fliegt mit 300 cm/s, verursacht beim Treffer 6 LP Schaden und reicht höchstens 720 cm weit. Die Warnbahn endet an der ersten Deckung in diesem Bereich. Neu in die Bahn geschobene Sperren stoppen den fliegenden Bolzen. Betäubung, Tod, Zielverlust oder starke Verschiebung des Schützen brechen die Vorwarnung ab. Pro Spielfigur dürfen maximal zwei Schützen gleichzeitig ansetzen.

Das Modell `SM_ShooterLookout` hat asymmetrisch gepolsterte Schultern, ein sandfarbenes Visier und einen breiten dunkelblauen Bolzenprojektor. Im Blender-Modell laufen die Füße, während die Arme die Ausrichtung des Projektors halten. `Art/Source/enemy_shooter_lookout.blend` enthält 584 Dreiecke und einen Materialslot. Der Bewegungsatlas umfasst 320 Spalten und 20 Frames bei 24 fps. Unreal prüfte alle Atlasadressen an 1.752 Dreiecksecken und lud die gespeicherten Assets erneut. Es fielen keine weiteren Meshy-Credits an.

`-ws2shooterproof=1 -ws2shootertrace=1` aktiviert die kontrollierte Einzelprüfung. `-ws2shooterdenseshot=<absoluter PNG-Pfad>` fordert eine Aufnahme einer sichtbaren Warnbahn im dichten Kampf an. `-ws2legacyshooter` verwendet den früheren unmittelbaren Schuss für einen Verhaltensvergleich. `-ws2legacyshooterart` wählt das frühere Mesh für den Bildvergleich.

Im Editor und im entpackten Windows-Paket bestanden je fünf Fälle auf der gleichen 210-cm-Bahn. Im Stand traf der Bolzen einmal für 6 LP. Beim seitlichen Ausweichen lief er an der Figur vorbei. Eine 2 cm dicke Sperre, die erst nach Abschuss in die Bahn kam, stoppte ihn. Betäubung und Deckung vor Beginn verhinderten den Abschuss. Im gemischten Gefecht war die Warnbahn bei 297 aktiven Gegnern sichtbar. Normaler Treffer, Block und Krit wurden bei 298, 290 und 287 Gegnern gezeichnet. Im Welle-3-Prüflauf mit Unverwundbarkeit erschienen alle 36 Gegner des regulären Plans, darunter sechs Schützen. Belege `Build/shooter/editor-proof.json`, `windows-proof.json`, `windows-dense.json` und `windows-wave3.json`.

Im lokalen Koop stimmten die Bahnkoordinaten und die serverseitige Abschusszeit bis auf die protokollierte Genauigkeit überein. Die erste Sichtung protokollierte 0,440 s Restzeit beim Host und 0,481 s beim Client. Die Restzeit beruht auf der jeweiligen Schätzung der Serverzeit. Der Prüflauf platzierte dazu gezielt einen Schützen nach dem Beitritt. Belege `Build/shooter/windows-coop.json` und die beiden Rollen-Traces.

Ein gesonderter Lasttest startete mit 300 Schützen. Bei bis zu 305 aktiven Gegnern setzte der Host 49 Warnungen an. Der Test erreichte das Limit von zwei gleichzeitig angekündigten Schüssen pro Spielfigur. Beleg `Build/shooter/windows-saturation.json`.

## Rebuild-Runbook (falls sich Code ändert)

Reihenfolge und erwartete Marker; Zeiten sind Erfahrungswerte dieser Maschine.

```bash
# 0. Diagnose (ändert nichts)
python Tools/ue_cache_plan.py

# 1. Cook + Archive (echter Lauf; wartet auf fremde UBT-/UAT-Builds)
python Tools/release_build.py --version 0.2.0-LevelUpProof --step buildcookrun --budget-seconds 9000

# 2. Paketieren und prüfen
python Tools/package_windows_release.py
python Tools/package_windows_release.py --verify

# 3. Doku-Hashes nachziehen (siehe unten), dann:
python Tools/package_windows_release.py --check-docs

# 4. Release-Preflight (Netzwerk + PyYAML + PowerShell nötig)
python Tools/check_release_workflow.py

# 5. Unit-Suiten
python -m unittest Tools.test_lan_tools Tools.test_asset_pipeline
python -m unittest Tools.test_release_flow

# 6. Echte LAN-Suiten (ca. 10 min; Adresswechsel erhöht sich selbst einmal)
python -m unittest Tools.test_lan_session
python Tools/lan_session_proof.py
python Tools/lan_session_proof.py --host-address-change

# 7. Whitespace
git diff --check
```

Erwartet: `PASS buildcookrun`, `PASS archive`, `RELEASE_BUILD_OK`,
`DOC_ARTIFACTS_OK`, `RELEASE_WORKFLOW_PREFLIGHT_OK`, `OK`,
`LAN SESSION PASS`, `LAN HOST ADDRESS CHANGE PASS`, Exit 0.

**Doku-Hashes.** `--check-docs` prüft die Werte des dokumentierten Release in
`README.md`, `AGENTS.md` und `Docs/LAN_VALIDATION_RUNBOOK.md` sowie
Inline-Angaben in `README.md` (derzeit keine). Beim Ersatz des dokumentierten Pakets dort die
drei ZIP-Hashes, die Hashdatei und die Download-Angaben nachziehen.
Lokale Vorschauen bekommen einen eigenen Versionsnamen und eine eigene Sidecar.
`--check-docs` nennt jede Abweichung mit Datei und beiden Werten.

## Fallen und Grenzen

- **Fremde Builds:** Ein anderer Unreal-Build auf dieser Maschine hält den
  AutomationTool-Singleton. Der Wrapper wartet und wiederholt
  (`WAIT  AutomationTool singleton …`). Diesen Build **nicht** beenden.
  `BuildCookRun`-Exit 10 + `Global\UnrealBuildTool_Mutex_…` heißt „anderer Build“,
  nicht „SDK fehlt“.
- **Zen:** Junction-Ziel, `DefaultEngine.ini` und
  `HKCU\Software\Epic Games\Zen` nicht anfassen. Der Override gilt nur für den
  Cook-Subprozess; danach ist nichts zurückzustellen.
- **Tests:** Nicht abschwächen, nicht skippen, keine Fehler schlucken. Ein
  rotes Gate wird an der Ursache repariert.
- **LAN-Proofs:** Sie erhöhen sich für den Adresswechsel einmal per UAC und legen
  kurzzeitig `192.168.1.150` an. Danach müssen Lease, Alias, Prozesse und
  Listener 7777/7779 weg sein; Endzustand prüfen:

  ```bash
  tasklist | grep -i Wiesbaden                 # leer
  netstat -ano | grep -E "7777|7779"           # leer
  netsh interface ipv4 show addresses           # nur 192.168.1.100
  ```

- **Große Verzeichnisse:** `Build/`, `Dist/`, `Binaries/`, `Intermediate/`,
  `Saved/`, `DerivedDataCache/` sind ignoriert. Logs und Artefakte gehören nicht
  in einen Commit.
- **Meshy:** `MESHY_API_KEY` nur in der Umgebung; `.codex/config.toml` enthält
  keinen Key. Verbindungstest ist `codex mcp list` plus kostenlose
  `meshy_check_balance`-Abfrage, keine Test-Generierung. Geprüft am 2026-11-28:
  Codex 0.155.0 listet `meshy` als `enabled`. Das Projekt muss in Codex als
  vertrauenswürdig gelten, sonst wird `.codex/config.toml` nicht geladen.

## Artefakte und Hashes

Das aktuelle Paket ist `WiesbadenSurvivors2-0.2.0-CombatReadabilityPreview.zip` und die zugehörige Datei `WiesbadenSurvivors2-0.2.0-CombatReadabilityPreview.zip.sha256`. SHA-256 der entpackten Shipping-EXE ist `22ba251ffaadf8a68abc2620ff7b51c7e7bde1ef87797e33f0956ec306229632`. Der SHA-256-Abgleich von Windows-Staging und Build-Archiv steht in `Build/combat-readability-release/stage-vs-archive.json`. Die drei ZIP-Manifeste, der kombinierte Hash-Nachweis und die separat entpackte Runtime stehen im Bericht `Build/combat-readability-release/extracted-package.json`.

Bei lokalen Vorschaupaketen ist die jeweils beigelegte `.zip.sha256` maßgeblich.
Die geprüfte Quelle für die reguläre Distribution ist die `DIST_ARTIFACTS`-Tabelle in `README.md` (identisch in
`AGENTS.md` und `Docs/LAN_VALIDATION_RUNBOOK.md`) sowie der echte Inhalt von
`Dist/`.

```bash
python Tools/package_windows_release.py --check-docs   # vier Doku-Tabellen + README-Inline-Claims gegen Dist
python Tools/package_windows_release.py --verify       # Manifeste, Payload-Hashes und die äußere .sha256
```

Bei einem neuen lokalen Vorschaupaket `--verify` zusätzlich mit dessen
`--release-dir`, `--release-name` und `--version` ausführen und die
`<Runtime-ZIP>.sha256` mitliefern.

## Prompt für Codex (kopieren)

```text
Lies AGENTS.md und HANDOFF.md. Prüfe zuerst Git-Status und aktuelle Belege.
Für LAN zwei physische PCs mit derselben Runtime einsetzen und Discovery
sowie Direktbeitritt dokumentieren. Vor dem Firewall-Negativtest die Regeln
für das aktive Profil und mögliche überlappende Freigaben prüfen.
Der Tag-Workflow veröffentlicht einen öffentlichen Release. Runner-Setup,
Push und Tag gemäß Freigabe behandeln. Commit nur mit ausdrücklicher Freigabe.
Fremde Unreal-Builds laufen lassen und Content/Art nur gezielt importieren.
```

## Stand 2026-12-08 · Eigenständige Mod-Ausgabe 1.0.0-Brandmauer

Separate Produktkennung und getrennte Staging- und Downloadpfade für das
Basisspiel 0.6.0-Beta1 und die Mod-Ausgabe. **Windows-Auslieferung ist `-r2`:**
`Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (347.116.028 Bytes, SHA-256
`60f43d001dea74f60ff61f171dbbfb99de49c0cd59c676dc9773c6c44961022d`). Die
Zwischenfassung `-r3` (346.712.103 Bytes, SHA-256 `6F8C…5787`) ist **überholt**:
Sie verkleinerte den 16:9-Titel auf 0,83× und wird nicht ausgeliefert. Der
korrigierte Shipping-Build rendert bei 1920×1080 wieder exakt in `-r2`-Größe
(Badge 333×60 bei (53,31), Startknopf (461,407)–(1101,555); Beleg
Belege `Mods/Brandmauer/Release/evidence/win16_fix_1to0.png` und `Mods/Brandmauer/Release/evidence/win_full_r2.png`). Die r2 und die APK wurden am 8. Dezember textkorrigiert: Die falsche Behauptung einer Logo-Freigabe ist aus Titel und Über-Dialog entfernt; es liegt keine Freigabe der Rechteinhaber vor, die Rechte bleiben bei den Parteien. Die alten Hashes `14AD3F40…E717` und `87DF1EE9…6EC9` sind ersetzt.

Android:
`Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk` (260.810.348 Bytes,
SHA-256 `e738700d0518b806bada57b95525f1d71c574a8fc1b526728bdff82193ee7694`),
Paket `de.wiesbadensurvivors.ws2.brandmauer`, Versionscode 16, minSdk 26,
targetSdk 36. Die vorige lokale APK (266.733.334 Bytes, SHA-256 `EDD55A9A…B91B`)
und die frühere GitHub-APK (266.730.170 Bytes, SHA-256 `0A978AB3…B2ED`) sind
ersetzt. Der Titel liegt in einer 1600×900-Leinwand, die auf den Viewport
skaliert; bei 1600×900 rendert er 1,0 und vollständig
(`Mods/Brandmauer/Preview/title.png`), bei 1920×1080 wie `-r2`
(`Mods/Brandmauer/Preview/title_1920.png`), auf 2340×1080 mit vollständigem
Fußstreifen und Chip (`Mods/Brandmauer/Release/evidence/android_title_r4.png`).

Solo-Start auf Android per Development-Logcat belegt
(`Mods/Brandmauer/Release/android_solo_proof_r4.log`: `L_Arena?autostart=1`, Welle 1 mit 67
Gegnern, `CLIENT RUN wave=1 players=1`, sechs `BRANDMAUER SKIN`-Zeilen).
Der GitHub-Release bietet nach der Prüfung am 8. Dezember genau drei Assets:
`WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (347.116.028 Bytes, SHA-256
`60f43d00…022d`), `WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk`
(260.810.348 Bytes, SHA-256 `e738700d…7694`) und `SHA256SUMS.txt` (234 Bytes).
Beide Pakete wurden heruntergeladen; `sha256sum -c SHA256SUMS.txt` meldet `OK`.
Die alte APK und die alte Summendatei sind entfernt.
Details in `Docs/Release-1.0.0-Brandmauer.md` und
`Mods/Brandmauer/Release/status.md`.
[GitHub-Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.0.0-Brandmauer/SHA256SUMS.txt)

**Quellstand-Nachbesserung (noch nicht in `-r2`/`-r4`):** Der Mod-Titel ist an
den vorhandenen `UWS2UpdateService` angebunden und zeigt bei einem neueren
GitHub-Release dasselbe Banner mit Release-Link und Ausblenden wie der
Basistitel; der `WS2.Update/DismissedTag` wird geteilt. Die Gegnerkill-Effekte
liegen jetzt durchgehend in Rot: vier Marker, eine Bodenwelle für alle Kills und
ein Splash aus Kern, Rim, Funken und Splittern. Die Caps bleiben bei 14 Cues und
3 Bodensparken. Die 3D-Assets stammen weiterhin aus der vorhandenen Meshy-Charge;
neue Meshy-Aufträge waren ohne Key nicht möglich, und die Parteimarken sind
Originale. Windows und Android führen beide die Kennung `1.0.0-Brandmauer`. Ein
neuer Build ist blockiert, weil UE 5.9 fehlt (`UE59_BUILD_ENV_BLOCKED`; damals
22,6 GiB, aktuell rund 22 GiB frei auf `C:`); die veröffentlichten Hashes gelten
unverändert nur für `-r2`/`-r4`.

## Konzept 1.2.0, Update-Probe und Umgebungsbefund (8. Dezember 2026)

- `Docs/Konzepte/1.2.0-Konzept.md` beschreibt Brainstorming, drei Säulen
  (AI-Integration, Blender-Pipeline, Wellen/Waffen) und den priorisierten
  Maßnahmenkatalog mit 28 PT und Abnahmekriterien je Punkt.
- `Tools/update_cycle_sim.py` fährt den Update-Weg 1.1.5 → 1.1.6 gegen das echte
  Paket: Loopback-Feed mit beiden Plattformdateien, SHA-256-Prüfung, Entpacken,
  Neustart ohne zweiten Download. Neue Schalter im Dienst:
  `-ws2updatedlbase=` (nur Loopback/HTTPS) und `-ws2localversion=` (Testseite).
- `WS2UpdateCheck.cpp` prüft Paket-URLs wieder gegen die **feste**
  Repository-Wurzel; die Ableitung aus der Feed-Seite erlaubte einen fremden
  Owner. `WS2.Update.PairedRelease` deckt genau das ab.
- `Docs/BUILD-UE59.md` Abschnitt 8 hält den gemessenen Ist-Zustand fest: Engine,
  VS, MSVC, SDK, JDK und NDK sind vollständig; offen ist nur der Platz auf `C:`
  (15,6 GiB frei, Minimum 20 GiB).
- Blockiert auf diesem Rechner: ein hängender Cook-Prozess hält
  `UnrealEditor-WS2Core.dll`, neue Spielprozesse bleiben ohne Log bei 274 MB
  stehen. Die Automationstests nach der Härtung und der Ende-zu-Ende-Lauf der
  Simulation brauchen einen Neustart; die Befehle stehen in
  `Docs/Release/v1.1.6/NOTIZEN.md`.

## Arbeitsstand 11. Dezember 2026, 19:50 Uhr

- Öffentliches letztes Release: v1.1.20 für Windows und Android; beide Downloads wurden vollständig geladen und anhand der veröffentlichten SHA-256-Prüfsummen geprüft. Echter Android-Windows-LAN-Test und In-App-Update-Test stehen aus.
- Fusions-Branch `ws2/weapon-fusion-mutator-20261211` ist bis `a93b964` auf GitHub gesichert; fünf Meshy-Waffenmodelle sind importiert. Freebuff bearbeitet denselben Worktree weiter; vorhandene uncommittete Änderungen nicht überschreiben. Offen: Cache-Invalidierung, richtige Slot-Zuordnung und Replikation der Fusion für LAN-Clients; Android-, Shop-, Speicher- und Sichtprüfung fehlen.
- VFX-Branch `ws2/weapon-vfx-motion-20261211` ist bis `0cbd1b8` auf GitHub gesichert. Review: Geschwindigkeitseffekt fehlt beim LAN-Client, Helligkeitsheuristik verändert auch andere Projektilteile, Sylvias Darts und weitere Waffenpfade sind nicht vollständig erfasst. Freebuff hat die Befunde als Folgeaufträge erhalten.
- Beide Branches sind Entwicklungsstände und nicht in v1.1.20 enthalten. Keine Freigabe als fertiges Update ohne Behebung und geeignete Tests. Der Freebuff-Auftrag zur Optimierung war um 19:50 noch aktiv; bestehende Prozesse und Worktrees nicht stören. Rohmodelle liegen unter `D:/WS2-Freebuff-Codex/Assets/Meshy/FusedWeapons`.
- Die geprüften A4-QR-PDFs stehen unter `C:/Users/HP/Documents/Codex/2026-11-28/c-users-hp-config-freebuff-desktop/output/pdf/`.

## Fortschritt 11. Dezember 2026, 20:15 Uhr

- Nutzerauftrag: skalierende Titelknöpfe, kompakte Figurenübersicht mit Porträts, bebilderte Spielhilfe, dezente gegnerische Schussbahnen, lebendigerer Titel mit passend ausgerichteten UFO-Lasern und QR über Ulrikes Hand; Teilen des Android-Links auf Android und Windows. Auf Basis v1.1.20 in Branch `ws2/release-1.1.20-20261211` integriert und bis Commit `65de592` nach GitHub gepusht. Der veröffentlichte Tag v1.1.20 ist unverändert; dies ist noch kein neues Release.
- Charakterauswahl: sechs Porträtausschnitte; andere Figuren vorläufig mit Initialen, Touch paginiert. Android-Teilen öffnet den Systemdialog, Windows bietet WhatsApp, Telegram und Link kopieren. Der QR erscheint nur auf Windows.
- Statische Prüfungen: QR-Matrix OK, Android-UPL-XML OK, Java-Methode für Android-Systemteilen gegen Android-36-SDK kompiliert, 13 Android-Update-Vertragstests bestanden, Git-Diff-Prüfung OK. Kein Unreal-Build dieser integrierten Änderungen, keine Sicht-, Geräte-, Controller- oder Share-Interaktionsprüfung.
- Der UE-5.9-Umgebungscheck für D: und Android meldet OK; C: hatte etwa 1,1 GiB frei. Freebuff führt im Fusions-Worktree gerade eigene Unreal-Host-/Client-Tests aus. Vor jedem eigenen UE-Lauf Prozesse und Speicher erneut prüfen; keine fremden Läufe stören.
- Freebuff-VFX-Commit `15a1b70` verbessert statisch die replizierte Geschwindigkeit, skaliert Trails aber weiterhin über eine Helligkeitsheuristik, die etwa Taubenflügel verändert. Die Fusion-Optimierungen und Replikationskorrekturen liegen noch uncommittet im separaten Freebuff-Worktree; keine verfrühte Übernahme oder Releasebehauptung. Freebuff behauptete fehlende Android-Plattform-Binaries, jedoch existiert `Engine/Binaries/DotNET/AutomationTool/AutomationScripts/Platforms/Android/net10.0/Android.Automation.dll`; tatsächlichen Android-Buildweg prüfen, nicht allein aus dieser Behauptung schließen.
- Halbstündliche Nachverfolgung im aktuellen Chat ist aktiv, Automation `a5674b69-9446-4e06-87c5-d27ee129d666`.

## Arbeitsstand 23. Dezember 2026 – Release 1.1.56

- **Auftrag:** Mobiles HUD und Touch-Steuerung nach rechts bzw. unten rechts
  verschieben; danach Commit, Push und Release.
- **Code:** Die HUD-/Touch-Änderungen liegen als Commit `1ebeb6a` auf Branch
  `ws2/gamefeel-1.1.25-20261214` (Wellen-/Vorschau-/Kopfgeld-/Elite-/Boss- und
  Warnanzeigen rechtsbündig oben rechts neben der Gegnerkarte; Aktionsbuttons
  Y/L/X/B/R/A und Menü-Knopf unten rechts; Steuerkreuz links über dem
  virtuellen Stick). Desktop, Linkshänder- und Einhand-Links-Layouts bleiben
  unverändert.
- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.56` / `Tag=v1.1.56`;
  `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.56` /
  `StoreVersion=73`; Eintrag `1.1.56` in `WS2WhatsNew.cpp`; Gerätecheck und
  Tests auf 1.1.56 (73) aktualisiert.
- **Build und Prüfung lokal:** `RELEASE_ALL_LOCAL_OK` für v1.1.56 (Shipping,
  Editor, BuildCookRun, Windows-Paket, Android-APK, Delta 1.1.55 → 1.1.56 mit
  100.709.056 Bytes und Update-Simulation PASS; `Build/release_all_1.1.56_local.log`);
  Automation `208/208 Success` (`Build/automation_full_1.1.56.log`); Python
  `434 Tests OK (2 übersprungen)` (`Build/python_release_1.1.56.log`);
  WARP-Sichtbelege bei 100 % sowie 135 % Schrift / HUD 80 % ohne Überlappung.
- **Android-APK 1.1.56:** 262.244.835 Bytes, Version 1.1.56 (Versionscode 73),
  SHA-256 `2C72F467F313DED0CE063DFDFADA0134F97DB9D3991346AE22416F85B672B27A`;
  Windows-ZIP 419.729.605 Bytes, SHA-256
  `DF699CD0CD8F4AF75C1EC708FB5C134EC639094EC90F2FC96A16C4B3B0F01A49`.
  Veröffentlichung über `Tools/release_all.py` (Draft-first, lokaler Pfad, da
  Runner `WS2-HP-UE59` offline ist).
- **Offen:** Manuelle Spielrunde und Geräteabnahme der 1.1.56-APK auf dem Poco
  F7 Pro stehen aus.
- **Veröffentlicht:** 23. Dezember 2026 um 05:38:50 CET
  (`published_at=2026-12-23T04:38:50Z`) als öffentliches `latest` mit neun
  Assets; Tag `v1.1.56` = Release-Commit
  `2c1de26a381016daf8ad4f86139b937edb23038e`; Publish-Log
  `Build/release_all_1.1.56_publish.log` endet mit
  `RELEASE_ALL_OK  v1.1.56 verified and public (9 assets)`.

## Arbeitsstand 23. Dezember 2026 – Release 1.1.57

- **Auftrag:** HUD auf dem Telefon weiter nach rechts unter das Menü, Buttons
  A/B usw. weiter nach unten, Performance überarbeiten, Absturz in Runde 3
  beheben; alle Freigaben erteilt, keine Rückfragen.
- **Code:** Die Änderungen liegen auf Branch `ws2/gamefeel-1.1.25-20261214`
  (HUD-Spalte mit Stat-Karte und Stapel rechts untereinander,
  `StackRight = Width - Margin`, `BottomEdgeInset=8`; `HitchFrameMs`,
  Android-Auflösungsstufen 55/70/85/100 über `r.ScreenPercentage`,
  FXAA-Standard auf Android; HUD-/GameMode-/Gegnerstatus-Optimierungen;
  `GetBossVisualSilhouette` nur noch über Bounds-Ecken).
- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.57` / `Tag=v1.1.57`;
  `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.57` /
  `StoreVersion=74`; Eintrag `1.1.57` in `WS2WhatsNew.cpp`; Gerätecheck und
  Tests auf 1.1.57 (74) aktualisiert.
- **Build und Prüfung lokal:** `RELEASE_ALL_LOCAL_OK` für v1.1.57 (Shipping,
  Editor, BuildCookRun, Windows-Paket, Android-APK, Delta 1.1.56 → 1.1.57 mit
  100.707.867 Bytes und Update-Simulation PASS; `Build/release_all_1.1.57_local.log`);
  Automation `208/208 Success` (`Build/automation_full_perf.log`); fokussiert
  9/9 (`Build/automation_perf_focus.log`); Python `434 Tests OK (2 übersprungen)`
  (`Build/python_release_1.1.57.log`); WARP-Sichtbelege bei 100 % sowie 135 %
  Schrift / HUD 80 % und Low-Vision.
- **Android-APK 1.1.57:** 262.250.919 Bytes, Version 1.1.57 (Versionscode 74),
  SHA-256 `5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051`;
  Windows-ZIP 419.728.417 Bytes, SHA-256
  `4CB9E2BD390773A3F32B24F50F33E500DDA98AF82C82DC53B4F21D5680D0A96A`.
- **Gerätetest Poco F7 Pro (`f030379a`, Android 17):** 1.1.57 (74) per
  `adb install -r` über 1.1.56 installiert, Fortschritt erhalten; WhatsNew
  1.1.57, Solo-Start, HUD rechts unter der Stat-Karte und tiefere Buttons
  gesehen (`Build/device_1.1.57_run.png`); Wave-5-Bosskampf rund 20 s bis
  „Runde verloren“ ohne Absturz, Prozess aktiv, kein `SIGSEGV`/`FATAL` im
  Logcat (`Build/device_1.1.57_boss20.png`); SurfaceFlinger TimeStats im
  Bossfenster 1126 Frames, 0 Drops, 1057×16 ms, 25×25 ms, 3×33 ms, Ø 58,1 fps
  (`Build/device_sf_1.1.57_boss.txt`) gegen 1.1.56-Baseline mit 17773 Frames,
  11 Drops, 383×33 ms, Ø 61,0 fps (kein gleich langer Vergleich).
- **Offen:** Vollständige manuelle Runde/mehrere Wellen mit 1.1.57 und ein
  Langzeit-/Thermik-Lauf stehen aus; der Absturz in Runde 3 wurde nicht über
  eine komplette Runde nachgestellt.
- **Veröffentlicht:** 23. Dezember 2026 um 12:38:39 CET
  (`published_at=2026-12-23T11:38:39Z`) als öffentliches `latest` mit neun
  Assets; Tag `v1.1.57` = Release-Commit
  `572c9fccec40b658cfc903a0da7bc2f74b4afa7b`; Publish-Log
  `Build/release_all_1.1.57_publish.log` endet mit
  `RELEASE_ALL_OK  v1.1.57 verified and public (9 assets)`;
  `--verify-only` endet mit `RELEASE_ALL_OK  verified published release v1.1.57`
  (`Build/release_all_1.1.57_verify.log`); `check_android_release.py --version
  1.1.57` meldet `ANDROID_ARTIFACT_OK 1.1.57 arm64-v8a 262250919
  5BF8CC93993105832D164F21A5E2DDA703E9F43D2962BD953769FF57FAC0D051`
  (`Build/android_release_check_1.1.57.log`).

## Arbeitsstand 23. Dezember 2026 – Release 1.1.58

- **Auftrag:** Verifikation 1.1.57 am Poco F7 Pro über mindestens drei Runden
  abschließen, Absturz/Ruckeln nachstellen und alles Gefundene beheben,
  FPS/Drops/Speicher/Thermik messen, Logcat prüfen, HUD und Touch prüfen,
  Version/Commit/Push/Release veröffentlichen; alle Freigaben erteilt.
- **Gefundener Bug:** Interaktiver 1.1.57-Lauf auf dem Gerät: Die
  Gegner-/Statistik-Karte verschwand nach dem ersten Shop dauerhaft unsichtbar,
  der Slot blieb reserviert. Ursache: Sichtbarkeits-Lambda direkt unter der
  immer sichtbaren `SScaleBox` von `StatCardWidget`.
- **Fix:** `Source/WS2UI/Private/WS2Hud.cpp`: äußere `SBox` mit der
  Sichtbarkeitsregel um die `SScaleBox`; innere Karte bleibt dauerhaft
  `SelfHitTestInvisible`.
- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.58` / `Tag=v1.1.58`;
  `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.58` /
  `StoreVersion=75`; Eintrag `1.1.58` in `WS2WhatsNew.cpp`; Gerätecheck und
  Tests auf 1.1.58 (75) aktualisiert.
- **Langzeitlauf 1.1.57 (Poco F7 Pro `f030379a`, Android 17, CampaignProof
  ranged, keine Unverwundbarkeit):** Lauf 1 Sieg über 20 Wellen (`COMPLETE
  wave=20 hp=279.38`, Boss 5/10/15/20); Lauf 2 Niederlage Welle 7 (Boss 5
  besiegt); Lauf 3 Niederlage Welle 11 (Boss 5/10 besiegt). Zusammen 38 Wellen.
  Logcat: 0 App-/Engine-Treffer nach Ausschluss fremder
  `BluetoothServiceJni`-Meldungen. SurfaceFlinger: 54.810 / 18.164 / 42.202
  Intervalle, Mittel 59,36 / 59,50 / 59,59 fps, p99 33,05 / 19,07 / 19,64 ms,
  >33 ms 571 / 119 / 237 (1,04 / 0,65 / 0,56 %), >50 ms 19 / 9 / 19; 5-s-Buckets
  Minimum 49,33 / 58,21 / 58,22 fps. PSS max 754 / 574 / 616 MB; Akku max
  36,0 / 34,1 / 35,2 °C; Thermal 0; Peak-Gegner 432 / 77 / 280. Belege:
  `Docs/Release/v1.1.58/evidence/`.
- **Build/Prüfung 1.1.58:** Editor-Build `PASS` (`Build/build_1158_editor.log`);
  lokaler Release `RELEASE_ALL_LOCAL_OK` (`Build/release_all_1.1.58_local.log`);
  Automation 208/208 Success (`Build/automation_full_1158.log`); Python 434 OK,
  2 übersprungen (`Build/python_release_1.1.58.log`); WARP-Sichtbeleg
  `Build/warp-1158/after_shop.png`; APK 262.250.447 Bytes, Version 1.1.58 (75),
  SHA-256 `DBC1C59FF210C6E4F6C4933EA8401C3772327363B61BB0A77028BDD320736B80`.
- **Gerätetest 1.1.58:** APK über 1.1.57 installiert (Fortschritt erhalten);
  Statistik-Karte nach dem ersten Shop in Welle 2 wieder sichtbar („GEGNER 5 /
  max 34 · BESIEGT 4 · MATERIAL 43“), Reroll, „Fertig“, Pause/„Weiterspielen“
  und Fähigkeit X funktionierten; 0 App-/Engine-Treffer im Logcat.
- **Veröffentlichung:** Commit, Tag `v1.1.58`, Publish über `Tools/release_all.py`
  und `--verify-only` folgen; danach werden Zeitpunkt, Release-Commit,
  Asset-Anzahl und Publish-Log hier ergänzt.

## Arbeitsstand 24. Dezember 2026 – Releases 1.1.59 bis 1.1.63

### Release 1.1.59 (23. Dezember 2026)

- **Arenen:** Bewegliche Wände und bewegliche Pflanztröge sind aus den Arenen
  entfernt; `arenas.json` setzt `movingWalls` für alle sieben Arenen auf 0, die
  Legacy-Zählung in `WS2Arena.cpp` ist ebenfalls 0. Bonuszonen verteilt
  `FindOpenRimZone` auf acht Randrichtungen mit mehr Abstand.
- **Gegner:** Optionaler Kontakt-Schatten unter regulären Gegnern
  (`ws2enemyshadow=1/2`) eingeführt, Standard in 1.1.59 noch 0.
- **Version:** 1.1.59, Android-Versionscode 76. Details in
  `Docs/Release/v1.1.59/NOTIZEN.md`.

### Release 1.1.60 (23. Dezember 2026)

- **Performance/Übersicht:** `DefaultAliveCap` von 320 auf 224 gesenkt; Welle 20
  behält ihren größeren Cap (1024, Wellenplan 905 Einträge).
- **Balance:** Waffenschaden um rund 30 Prozent erhöht; Guard-Band für T4 auf
  420,0 angehoben. Details in `Docs/Release/v1.1.60/NOTIZEN.md`.
- **Version:** 1.1.60, Android-Versionscode 77.

### Release 1.1.61 (23. Dezember 2026)

- **Fusion:** Eine Basiswaffe, die in eine Fusion aufgenommen wurde, ist
  verbraucht und kann nicht mehr gekauft oder aufgewertet werden
  (`AlreadyEquipped`). Details in `Docs/Release/v1.1.61/NOTIZEN.md`.
- **Version:** 1.1.61, Android-Versionscode 78, Tag `v1.1.61`.

### Release 1.1.62 (24. Dezember 2026)

- **Gegner:** Kontakt-Schatten standardmäßig an (`EnemyShadowMode()` startet
  bei 1, `-ws2enemyshadow=0` schaltet ab, 2 zeichnet breiter); Schatten-Ebene
  wird in `BeginPlay` registriert, damit der erste Gegner keinen Ruckler
  erzeugt.
- **HUD:** `RebuildSynergyHintRows` und `RebuildWeaponRows` vergleichen
  String-Referenzen statt pro Frame zu kopieren.
- **Tests:** Nahkampf- und Shop-Erwartungen aus 1.1.60 in
  `WS2MeleeBalanceTest.cpp`, `WS2ShopRankTest.cpp` und
  `Tools/test_melee_balance_data.py` nachgezogen; `test_release_147_ux.py`
  liest die Version dynamisch.
- **Belege:** 208/208 Automation, 434 Python-Tests OK (2 skipped), lokaler
  Lauf `RELEASE_ALL_LOCAL_OK`; APK 262.246.415 Bytes, Versionscode 79.
  Veröffentlicht am 24. Dezember 2026 (01:09:01 CET) als öffentliches
  Release `v1.1.62` mit neun Assets. Details in
  `Docs/Release/v1.1.62/NOTIZEN.md`.

### Release 1.1.63 (24. Dezember 2026) – vorheriger Stand

- **Auftrag:** Das offene Arbeitspaket als vollständiges Release 1.1.63
  abschließen: HUD-Profile, Rollenmarker, gepufferte Fähigkeitseingaben,
  Performance-Arbeit, Proof-Umbau und Android-Texturgrenze konsistent
  versionieren, vollständig testen, bauen und dokumentieren.
- **HUD-Profile:** `Source/WS2UI/Public/WS2InterfaceStyle.h` und `.cpp`
  ergänzen `EWS2HudProfile` (`Full`, `Compact`, `Minimal`), Persistenz in
  `GGameUserSettingsIni` `[WS2.Interface] HudProfile`, `HudProfileLabel`
  (VOLL/KOMPAKT/MINIMAL) und Sichtbarkeitshelfer für FPS-Zeile, Tipps,
  Wellenvorschau und Build-Leiste. Die Option `HUD-Profil · <Label>` in
  `WS2PlayerController.cpp` schaltet zyklisch; KOMPAKT blendet FPS-Zeile,
  Tipps und die Vorschau während einer Welle aus, MINIMAL zusätzlich die
  Build-Leiste. Neuer Test `WS2.HUD.Profile.VisibilityRules`.
- **Rollenmarker:** `Source/WS2Gameplay/Public/WS2EnemyRoleMarker.h` und
  `Private/WS2EnemyRoleMarker.cpp` definieren je eigene Bodenformen/Farben
  und Beschriftungen für Schütze, Spucker, Mörser, Heiler und Beschwörer
  (Priorität 1 für Off-Screen-Pfeile); `WS2Crowd.cpp` zeichnet sie über
  `DrawEnemyRoleMarker`. Neuer Test `WS2.Combat.Clarity.EnemyRoleMarkers`.
- **Fähigkeitseingaben:** `FWS2AbilityInput` in `WS2MovementInput.h` puffert
  einen Druck bis 0,15 s vor Ablauf der Abklingzeit (plus 0,10 s Nachlauf)
  und wirkt die Fähigkeit beim Freiwerden einmalig; Verdrahtung in
  `WS2PlayerController.cpp`, erweiterte Tests in `WS2MovementInputTest.cpp`.
- **Performance:** Inkrementelle Instanzpuffer (`FWS2InstanceFrameBuffer`,
  `SubmitDirectInstance`, `TrimFrameInstances`, `FlushHitFeedbackMeshes`,
  `FlushEnemyDefeatLayers`, `WS2GroundBars::FlushMesh`) in Crowd-, Boss-,
  Gefahren- und Effektdarstellung; HUD-Textzwischenspeicher und
  Rebuild-Zähler in `WS2Hud.h/.cpp`; `WS2GameMode.cpp`/`WS2GameState.cpp`
  kopieren den HUD-Zustand nicht mehr und verwenden Puffer in
  `BuildHudState` weiter. `WS2StageOneFeelTest.cpp` deckt die memoierte
  Anzeige ab.
- **Proof-Umbau:** 26 Proof-Quelldateien nach
  `Source/WS2Gameplay/Private/Proof/` verschoben; `WS2Gameplay.Build.cs`
  schließt `Private/Proof` für Shipping aus; `WS2ProofCompat.h` entfernt
  Proof-Schalter und -Texte aus den Laufzeitdateien. `WS2StageThreeAudio.cpp`
  kompiliert wieder mit Android-Clang (Iterator-Aufruf statt Schleife mit
  sofortigem `break`).
- **Android 1024:** `Config/DefaultDeviceProfiles.ini` (neu) begrenzt 20
  Texturgruppen im Android-Geräteprofil auf `MaxLODSize=1024`; UI, Pixels2D,
  8BitData, 16BitData und Bokeh bleiben unverändert. Gemessen: 262.035.439 →
  229.560.755 Bytes im Vorher-/Nachher-Vergleich; finale APK 229.561.327
  Bytes (Budget 285.000.000, Luft 55.438.673). Der Boden ist am Telefon
  etwas weicher.
- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.63` /
  `[WS2.ReleaseNotes] Tag=v1.1.63`; `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.63` / `StoreVersion=80`; neuer Eintrag `1.1.63` in
  `WS2WhatsNew.cpp`; `Tools/check_android_arm64_device.py` Standard 1.1.63
  (80); `Tools/test_check_android_arm64_device.py` und
  `Docs/Android-ARM64-Abnahme.md` nachgezogen.
- **Tests:** Python `435 tests OK (skipped=2)`, Exit 0
  (`Build/python_tests_1163.log`; Skips: Live-QR-Alias ohne
  `WS2_QR_LIVE_CHECK=1` und LAN-Session-Test ohne älteren paketierten Build).
  Die wiederholte Suite deckte einen Race in `Tools/ws2_relay.py` auf:
  `host_registered` und `guest_left` wurden erst nach der UDP-Antwort
  emittiert. Beide Ereignisse werden jetzt davor emittiert; 20 Wiederholungen
  der Relay-Tests und die komplette Suite liefen danach grün.
  UE-Automation `WS2.`: **213/213 Success**, 0 Fehlschläge, Exit 0,
  `Automation Test Queue Empty 213 tests performed`
  (`Build/automation_full_1163.log`). `weapon_balance.py --check`:
  `PASS 48 weapons, 240 tiers`; `check_cpp_balance.py`: `balanced`;
  `check_wave_balance.py` und `check_progression.py`: Exit 0;
  `git diff --check`: sauber.
- **Build/Paket:** Lokaler Lauf `python Tools/release_all.py --version 1.1.63
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.63
  --sim-work D:/WS2-Update-Sim-1.1.63 --zen-cache C:/WS2-Android-Zen-1.1.51
  --stop-after-sim`: Exit 0, `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.63_local.log`). Shipping, Editor und BuildCookRun
  `PASS` (`RELEASE_BUILD_OK steps=3`), Android-BuildCookRun `PASS`,
  Windows-Paket 24 Dateien, Download-Budget `DOWNLOAD_SIZE_OK 1.1.63
  apk_bytes=229561327 budget_bytes=285000000 headroom_bytes=55438673`,
  Delta 1.1.62 → 1.1.63 `PASS` (6 geändert, 0 entfernt, 100.486.662 Bytes,
  95,8 MiB), Update-Simulation 1.1.62 → 1.1.63 `PASS` (Download
  523.372.635 Bytes, 30 Einträge, Neustart ohne neue Anfrage). APK-SHA-256
  `BFFB7DD3BE881C1DDC18671DB8523CDB0A6B348B5ACB97BB878EC8C36312EED7`,
  Windows-ZIP-SHA-256
  `0A4213B273838E039CE2685E5DF75BCD755C3EA784778ADE657715812A24EF86`.
- **Gerätetest:** Poco F7 Pro (`f030379a`, Android 17/API 37, arm64-v8a),
  APK per `adb install -r` über 1.1.62 installiert (`Success`;
  `firstInstallTime` unverändert 2026-12-09 19:53:40, `lastUpdateTime`
  2026-12-24 05:47:12). `python Tools/check_android_arm64_device.py --serial
  f030379a --apk C:/WS2-Android-1.1.63/WiesbadenSurvivors2-Android-arm64.apk
  --observe-seconds 20 --logcat-out Build/android_1.1.63_device/logcat.txt
  --screenshot-dir Build/android_1.1.63_device/shots --json
  Build/android_1.1.63_device/report.json`: Exit 0,
  `ANDROID_ARM64_ACCEPTANCE_OK`; installierte Version 1.1.63 (80),
  installierter APK-Hash passend, Kaltstart `Status=ok` (574 ms), 21,52 s
  stabiler Vordergrund, kein `FATAL EXCEPTION`/ANR. Screenshot
  `Build/android_1.1.63_device/shots/ws2-01.png` zeigt „Was ist neu in
  1.1.63“ und den Titel „Version 1.1.63“.
- **Dokumentation:** `Docs/Release/v1.1.63/NOTIZEN.md`,
  `Docs/Release-1.1.63.md`, README, AGENTS, `Docs/LAN_VALIDATION_RUNBOOK.md`,
  `Docs/Android-Download-Groesse.md` und `Docs/Android-ARM64-Abnahme.md`
  beschreiben 1.1.63; die `DIST_ARTIFACTS`-Blöcke führen die 1.1.63-Pakete.
- **Offene Punkte:** Keine menschliche Testrunde über mehrere Wellen; kein
  längerer FPS-/Speicher-/Thermik-Lauf (Soak) und keine Sichtprüfung der
  HUD-Profile und Rollenmarker im laufenden Spiel auf dem Telefon; der
  In-App-Update-Weg 1.1.62 → 1.1.63 wurde nicht durchgespielt (nur
  `adb install -r`). Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten
  Geräten und hörbare Abnahme bleiben offen; Runner `WS2-HP-UE59` ist offline.
- **Veröffentlichung:** Commit `cd36a3352a39243bb0ffb2f07ec8bc0969b8ddd3`,
  Tag `v1.1.63`; Publish über den Draft-first-Pfad von `Tools/release_all.py`
  am 24. Dezember 2026 um 06:15:20 CET (`publishedAt=2026-12-24T05:15:20Z`)
  als öffentliches Release `latest` mit neun Assets. Publish-Log
  `Build/release_all_1.1.63_publish.log` endet mit `RELEASE_ALL_OK  v1.1.63
  verified and public (9 assets)`; `--verify-only`
  (`Build/release_all_1.1.63_verify.log`) endet mit `RELEASE_ALL_OK  verified
  published release v1.1.63`. URL:
  <https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.63>.
  Der Tag-Workflow `Windows release` steht auf dem selbstgehosteten Runner
  `WS2-HP-UE59` in `queued`, weil der Runner offline ist.

### Release 1.1.64 (24. Dezember 2026) – aktueller Stand

- **Auftrag:** T.Boehmer als GROXS neu aufsetzen (russisch fluchend, gelbes
  T-Shirt mit RAM-Aufdruck, Brille), den Weihnachts-/Isometrie-/Wellen-Stand
  mit veröffentlichen und alles committen, pushen und als Release freigeben.
- **Daten:** `Content/Data/characters.json` Zeile `bollwerk`: Name `GROXS`,
  Rolle `2,20m Riese · Russischer Flucher`, `col=#ffd21f`, `col2=#1c1d22`,
  Beschreibung, `skin.hat=brille`, `skin.chest=#ffd21f`; Fähigkeit
  `Russische Fluchtirade` (ID `raveaura`, Werte/CD unverändert).
  `Data/characters.csv` nachgezogen. `Content/Data/weapons.json` und
  `Data/weapons.csv`: Signatur von `musiknoten` heißt `GROXS-Signatur: …`.
  `Tools/test_run_boss_balance_proofs.py` erwartet `hero=GROXS`.
- **Modell:** `Art/scripts/build_invasion.py` mit eigenem `bollwerk`-Zweig
  (kurze Ärmel, gelber Torso, schwarze Brille mit Glanzstreifen und Bügeln,
  3D-`RAM`-Font auf die Torso-Ellipsoide projiziert, neues Material
  `bollwerk_Glasses`). Neuer Filter `--only <id>`; `SK_bollwerk.fbx` neu
  erzeugt (3.572 Vertices, 10 Materialslots). `Tools/import_invasion.py` um
  `-ws2rig=<id>` erweitert. Unreal-Reimport bestehender Pakete legte keine
  Animation an; die alten `bollwerk`-Pakete wurden beiseitegelegt und frisch
  importiert: `SK_bollwerk`, `SK_bollwerk_Anim` (3,833 s),
  `SK_bollwerk_Skeleton` und neue Materialien inkl. `bollwerk_Glasses`.
- **Flüche:** `WS2HeroAbility.cpp` Fall `EHeroPower::Rave` setzt zusätzlich
  `HeroAbilityCue.Text` mit vier rotierenden russischen Flüchen
  (`Бляха-муха!`, `Твою мать!`, `Чёрт побери!`, `Да ёлки-палки!`); HUD zeichnet
  die Sprechblase wie bei Jasmin. Mechanik unverändert (5 s +60 %
  Angriffstempo/+25 % Tempo, 360-cm-Impact), keine Sprachausgabe.
- **Weitere Inhalte:** Weihnachtstitel (`TitleWiesbadenWinter.jpg`), feste
  2,5D-Isometrie, Okkluder-Absenkung (`WS2CitySightlinesMath.h`,
  `ARENA SIGHTLINE`-Trace), Wellenrollen (`WS2WaveRoles.h/.cpp` mit
  Schwarm/Kessel/Belagerung ab Welle 4 und Boid-Verhalten), Waffen- und
  Fusionseffekte aus `fusion_recipes.json`. Details in
  `Docs/Weihnacht-Isometrie-Waffen-20261224.md` und
  `Docs/Wellen-Rollen-20261224.md`; offene Punkte dort auf den aktuellen Stand
  gebracht.
- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.64` /
  `[WS2.ReleaseNotes] Tag=v1.1.64`; `Config/Android/AndroidEngine.ini`
  `VersionDisplayName=1.1.64` / `StoreVersion=81`; neuer Eintrag `1.1.64` in
  `WS2WhatsNew.cpp`; `Tools/check_android_arm64_device.py` Standard 1.1.64
  (81); `Tools/test_check_android_arm64_device.py` und
  `Docs/Android-ARM64-Abnahme.md` nachgezogen.
- **Tests:** Editor-Build `Result: Succeeded`
  (`Build/editor_build_groxs.log`); Python **443 Tests OK, 2 übersprungen**
  (`Build/unittest_groxs.log`); `check_lobby_ui.py` `LOBBY_UI_CHECK_OK
  checks=55` (`Build/lobby_groxs.log`); `check_wave_balance.py` PASS
  (`Build/wave_balance_groxs.log`); `check_muzzle_proof.py`
  `MUZZLE_PROOF_OK` (`Build/muzzle_parser_groxs.log`); UE-Automation
  `WS2.` **224/224 Success**, 0 Fehlschläge (`Build/automation_groxs.log`);
  `git diff --check` sauber. GROXS-Preview
  (`Build/preview_grox/hero_preview_window.png`) und Blender-Turnaround
  `Art/Renders/grox_check_sheet.png` zeigen gelbes Shirt, RAM-Aufdruck und
  Brille.
- **Lokaler Release-Lauf:** `python Tools/release_all.py --version 1.1.64
  --ue-root D:/Epic-Unreal/UE_5.9 --android-out C:/WS2-Android-1.1.64
  --sim-work D:/WS2-Update-Sim-1.1.64 --zen-cache C:/WS2-Android-Zen-1.1.51
  --stop-after-sim` endete mit Exit 0 und `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.64_local.log`). Shipping, Editor, BuildCookRun
  bestanden (`RELEASE_BUILD_OK steps=3`), Windows-Paket 24 Dateien, Android-
  BuildCookRun bestanden. Download-Budget `DOWNLOAD_SIZE_OK 1.1.64
  apk_bytes=230021319 budget_bytes=285000000 headroom_bytes=54978681`;
  Delta 1.1.63 → 1.1.64 `PASS` (8 geändert, 0 entfernt, 415.478.766 Bytes,
  396,2 MiB); Update-Simulation 1.1.63 → 1.1.64 `PASS` (Download 524.061.586
  Bytes, 30 Einträge, Neustart ohne neue Anfrage).
- **Gerätetest 1.1.64:** Poco F7 Pro (`f030379a`, Android 17/API 37,
  arm64-v8a), 1.1.64/81 per `adb install -r` installiert (`Success`);
  `check_android_arm64_device.py` mit `--observe-seconds 20` endete mit
  `ANDROID_ARM64_ACCEPTANCE_OK`: APK-Hash
  `9e85cad412360f65006d2470c9f73363f682b268b6b6a0945081049e68d8cd19`,
  Kaltstart `Status=ok` (578 ms), 21,71 s stabiler Vordergrund, kein FATAL/ANR.
  Screenshot `Build/android_1.1.64_device/shots/ws2-01.png` zeigt Wintertitel
  und „Version 1.1.64“. Der 20-Wellen-Kampagnenlauf auf dem Gerät als GROXS
  im Kurpark endete mit Sieg W20 (894 Kills, 14 Level, 679 Material, 4210
  Schüsse, 7760 Treffer, 77 `ARENA SIGHTLINE`-Zeilen;
  `Build/android_campaign20_v2_final.trace`/`.log`).
- **Artefakte:** Windows-ZIP 419.951.300 Bytes
  `2E4EF04247962E5CC1FCC51A6EDD6FEFE442228BD6C19AFAD86169EC001FC92E`;
  APK 230.021.319 Bytes
  `9E85CAD412360F65006D2470C9F73363F682B268B6B6A0945081049E68D8CD19`;
  Debug-Symbole 77.194.813 Bytes
  `7099D0908996C52B4B5909727E6B3EB94D04F2F30F435AE827A4358A40DC164F`;
  Engine-Extras 21.828.121 Bytes
  `AB231A63EAF5A55EA7CA9809634B61ACB293266F9957E7F1B96ED40168F7162D`;
  Delta 1.1.63 → 1.1.64 415.478.766 Bytes
  `45B63C01F7EB1AF3C3762657E6B49E0AFEAF0C0AF1D00921802A934661260F5E`.
- **Dokumentation:** `Docs/Release/v1.1.64/NOTIZEN.md`,
  `Docs/Release-1.1.64.md`, README, AGENTS,
  `Docs/LAN_VALIDATION_RUNBOOK.md`, `Docs/Android-Download-Groesse.md` und
  `Docs/Android-ARM64-Abnahme.md` beschreiben 1.1.64; die
  `DIST_ARTIFACTS`-Blöcke führen die 1.1.64-Pakete.
- **Offene Punkte:** Keine vollständige manuelle Runde mit 1.1.64; die
  Flüche sind Text-Sprechblasen (keine Sprachausgabe) und die Sprechblase wurde
  nicht im laufenden Gefecht auf dem Telefon gesichtet. Kein Soak-/Thermik-Lauf
  und kein durchgespielter In-App-Update-Weg 1.1.63 → 1.1.64. Öffentlicher
  Relay-Server, LAN-Prüfung mit zwei echten Geräten und hörbare Abnahme bleiben
  offen; Runner `WS2-HP-UE59` ist offline.
- **Veröffentlichung:** Commit `8e8e091bab994a15d48cc42056b3eda638517efa`, Tag `v1.1.64`; Publish über den
  Draft-first-Pfad von `Tools/release_all.py` am 24. Dezember 2026 um 14:37:41
  CET (`publishedAt=2026-12-24T13:37:41Z`) als öffentliches Release `latest` mit neun
  Assets. Publish-Log `Build/release_all_1.1.64_publish.log` endet mit
  `RELEASE_ALL_OK  v1.1.64 verified and public (9 assets)`; `--verify-only`
  (`Build/release_all_1.1.64_verify.log`) endet mit
  `RELEASE_ALL_OK  verified published release v1.1.64`. URL:
  <https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.64>.
  Der Tag-Workflow `Windows release` steht auf dem selbstgehosteten Runner
  `WS2-HP-UE59` in `queued`, weil der Runner offline ist.

## Arbeitsstand 24. Dezember 2026 – Release 1.1.65

### Release 1.1.65 (24. Dezember 2026)

- **Meshy-GROXS:** `SK_GROXS` (11.800 Dreiecke, LOD-Vertices
  9.387/3.880/2.058, 28 Knochen, 93 Frames = 3,8333 s, PBR 2048²) aus Meshy Text to Image
  (`nano-banana-3`), Image to 3D (`meshy-t2.5`, `meshy-7`), Mixamo-Rig und
  `RunFast`; `prepare_meshy_cast.py` entfernt `mixamorig:`-Präfixe und
  überspringt die Arm-Glättung (0 verschobene Vertices). UE-Import über
  `import_invasion.py -ws2grox`, Bericht `Build/invasion-grox-import.json`.
  Spiel-ID bleibt `bollwerk`, Referenzhöhe 148.
- **Fluch-Symbole:** Vier Meshy-Bilder (`curse_01..04.png`, 160×160 RGBA) in
  `Content/Data/Icons/Curses`; `WS2Hud.cpp` zeigt sie in der gelb-schwarzen
  Sprechblase (`#FFD21F`), Jasmins Blase bleibt creme. Keine Sprachausgabe.
  Sichtprüfung auf dem Telefon: `Build/meshy_grox/phone_grox_curse.png`
  (1600×720, GROXS mit RAM-Shirt, „Бляха-муха!“ mit Fliegen-Symbol).
- **Mobile-Leistung:** `WS2StudioSplash_UPL.xml` verlagert
  `AndroidThunkJava_WS2Vibrate` auf `HandlerThread("WS2Haptics")` mit
  gecachtem Vibrator/`VibrationAttributes` und Latest-wins-Bündelung;
  `WS2Haptics.cpp/.h` cachen die JNI-Methode, führen `Touch` (12 ms/80 ms)
  und `TriggerTouch` ein, Bresche-Abstand 300 ms, Trace `callUs`;
  `RequestHitStop` ist auf Android per `#if !PLATFORM_ANDROID` übersprungen.
  `WS2VideoOptionsTest.cpp` prüft die neuen Gates.
- **Version:** 1.1.65, Android-Versionscode 82; `WS2WhatsNew.cpp`,
  `Config/DefaultGame.ini`, `Config/Android/AndroidEngine.ini`,
  `Tools/check_android_arm64_device.py` und Test angepasst.
- **Prüfungen:** Editor-Build `RELEASE_BUILD_OK steps=1`
  (`Build/editor_build_1.1.65.log`); Python 443 Tests OK, 2 übersprungen
  (`Build/unittest_1.1.65.log`), Gerätecheck-Tests 43 OK
  (`Build/unittest_device_check_1.1.65.log`); `check_lobby_ui.py`
  `LOBBY_UI_CHECK_OK checks=55` (`Build/lobby_1.1.65.log`);
  `check_wave_balance.py` Exit 0 (`Build/wave_balance_1.1.65.log`);
  UE-Automation `WS2.` **224/224 Success**, 0 Fehlschläge
  (`Build/automation_1.1.65.log`); `git diff --check` sauber.
- **Android-Kampagnenlauf (Entwicklungs-APK 1.1.65/82):** 20 Wellen Kurpark
  als GROXS auf `f030379a`: `RUN OUTCOME run=1 outcome=victory wave=20
  kills=885 level=14 players=1 materials=620`, `CAMPAIGN PROOF WAVE END
  wave=20 time=354.554 hp=273.00`, `CAMPAIGN PROOF COMPLETE wave=20`,
  `ARENA COMPLETE arena=kurpark after wave 20 (885 kills, 3640 shots, 6361
  hits)`, kein `FATAL EXCEPTION`. Trace: 379 `HAPTIC`-Aufrufe mit `callUs`
  59–615 µs (alle unter 1 ms: bresche_break 334, weapon_upgrade 26,
  flow_ready 14, level_up 5), 94 `ARENA SIGHTLINE`-Zeilen, keine
  `HIT STOP`-/`SLOWMO`-Zeilen (`Build/meshy_grox/android_campaign20_1165.trace`,
  `Build/meshy_grox/phone_campaign20.log`). Kurzlauf-Trace
  `Build/meshy_grox/grox_short.trace`: 6 Haptik-Aufrufe 103–1.245 µs.
  Benchmark (Entwicklungs-APK, 300 Gegner, 4 s/Stufe):
  `Build/meshy_grox/phone_benchmark.json` avg fps 57,24/59,98/59,86/59,85.
- **Lokaler Release-Lauf:** Exit 0, `RELEASE_ALL_LOCAL_OK`
  (`Build/release_all_1.1.65_local.log`); Shipping/Editor/BuildCookRun `PASS`
  (`RELEASE_BUILD_OK steps=3`), Windows-Paket 24 Dateien, Android-APK
  232.587.499 Bytes (`DOWNLOAD_SIZE_OK ... headroom_bytes=52412501`,
  eingebettete Spieldaten 151.302.083 Bytes), Delta 1.1.64 → 1.1.65 `PASS`
  (8 geändert, 0 entfernt, 422.753.225 Bytes, 403,2 MiB), Update-Simulation
  `PASS` (530.739.443 Bytes, 30 Einträge, Neustart ohne neue Anfrage).
- **Gerätetest 1.1.65 (Release-APK):** Poco F7 Pro (`f030379a`, Android
  17/API 37): 1.1.65/82 per `adb install -r` installiert (`Success`);
  `check_android_arm64_device.py` Exit 0, `ANDROID_ARM64_ACCEPTANCE_OK`,
  APK-Hash `c1fb9ae7…ba204e31`, Kaltstart `Status=ok` (WaitTime 568 ms,
  TotalTime 564 ms), 21,46 s stabiler Vordergrund, kein FATAL/ANR; Screenshot
  `Build/android_1.1.65_device/shots/ws2-01.png` zeigt „Was ist neu in 1.1.65“
  und „Version 1.1.65“ (`Build/android_1.1.65_device/`).
- **Artefakte:** Windows-ZIP 427.225.764 Bytes
  `1E1BA333C120CE779B60C4453081302C32979D44EF4953CFB8A92148735ED6B8`;
  APK 232.587.499 Bytes
  `C1FB9AE7EEB7436BF6009CA5B9A0B2709D28CE395BB54DE69CF1D8F2BA204E31`;
  Debug-Symbole 76.597.403 Bytes
  `16F494A585AAC7C0E1A9CB086FA4C5B74C6370526375AE989959FF6F5F69ADC2`;
  Engine-Extras 21.828.121 Bytes
  `C5BCA39F845B133E758EFDF8253E6631E785619944041AA0452BA1C7BD395C45`;
  Delta 1.1.64 → 1.1.65 422.753.225 Bytes
  `2F8192972A04050BC135BAF9A1FDA19099A57A390A77F34FD565CB2B3F442E3C`.
- **Dokumentation:** `Docs/Release/v1.1.65/NOTIZEN.md`,
  `Docs/Release-1.1.65.md`, `Docs/ASSET_CREDITS.md`, README, AGENTS,
  `Docs/LAN_VALIDATION_RUNBOOK.md`, `Docs/Android-Download-Groesse.md` und
  `Docs/Android-ARM64-Abnahme.md` beschreiben 1.1.65; die
  `DIST_ARTIFACTS`-Blöcke führen die 1.1.65-Pakete.
- **Offene Punkte:** Keine vollständige manuelle Runde mit 1.1.65;
  Kampagnenlauf, Fluchaufnahme und Benchmark liefen mit der Entwicklungs-APK
  (1.1.65/82), die finale Release-APK wurde beim Gerätecheck nur bis zum Titel
  beobachtet. Die asynchrone Haptik wurde nur auf dem Poco F7 Pro (Android 17)
  geprüft, der Touch-Puls `TriggerTouch` nicht separat am Gerät; kein
  Soak-/Thermik-Lauf und kein durchgespielter In-App-Update-Weg 1.1.64 → 1.1.65.
  Öffentlicher Relay-Server, LAN-Prüfung mit zwei echten Geräten und hörbare
  Abnahme bleiben offen; Runner `WS2-HP-UE59` ist offline.
- **Veröffentlichung:** Commit `28f3412590fdf719586d1a602274d2d3752225f9`, Tag
  `v1.1.65`; Publish über den Draft-first-Pfad von `Tools/release_all.py` am
  24. Dezember 2026 um 16:03:56 CET (`publishedAt=2026-12-24T15:03:56Z`) als
  öffentliches Release `latest` mit neun Assets. Publish-Log
  `Build/release_all_1.1.65_publish.log` endet mit `RELEASE_ALL_OK  v1.1.65
  verified and public (9 assets)`; `--verify-only`
  (`Build/release_all_1.1.65_verify.log`) endet mit
  `RELEASE_ALL_OK  verified published release v1.1.65`. URL:
  <https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.65>.
  Der Tag-Workflow `Windows release` steht auf dem selbstgehosteten Runner
  `WS2-HP-UE59` in `queued`, weil der Runner offline ist.

## Arbeitsstand 24. Dezember 2026 – Release 1.1.66 (lokal gebaut, Veröffentlichung ausstehend)

### Änderungen (ohne neue Features)

- **Fluch-Symbole vorgeladen:** `Source/WS2Core/Public/WS2CurseLines.h` (neu)
  enthält `WS2Curses::Line`/`EmblemIndex`; `WS2HeroAbility.cpp` und
  `WS2Hud.cpp` nutzen sie gemeinsam. `SWS2PlayerMarker::Construct` ruft
  `PreloadCurseIcons()` einmalig auf und hält die vier Texturen in
  `TStrongObjectPtr<UTexture2D>` sowie die Brushes in
  `TUniquePtr<FSlateBrush>`. Im `OnPaint` werden nur noch Kopien der
  vorgeladenen Brushes gezeichnet; kein `ImportFileAsTexture2D`, keine
  Texturerzeugung und kein `AddToRoot` mehr im Paint-Pfad.
- **Haptik-Hotline:** `WS2PackageTrace` cacht den Trace-Pfad und bietet
  `IsEnabled()`; `SendToAndroidWorker` in `WS2Haptics.cpp` nimmt den
  Trigger-Zeitpunkt entgegen und misst/formatiert `HAPTIC ... callUs` nur bei
  aktivem Trace oder Aufzeichnung. JNI-Aufruf und Haptik-Gates unverändert;
  Windows-Verhalten unverändert.
- **Messaufzeichnung:** `WS2PerfRecorder.h/.cpp` (neu) ist standardmäßig aus
  und schreibt nur mit `[WS2.Performance] FrameTrace=True` in der internen
  Android-`GameUserSettings.ini` (Shipping) oder `-ws2perftrace`
  (Development) `Saved/WS2/perf_frames.csv` (`time_sec,frame_ms,wave,alive,
  shop,levelup,run,finished`) und `perf_haptics.csv` (`time_sec,event,
  duration_ms,usage,call_us`). `WS2GameMode::Tick` ruft `RecordFrame`,
  `EndPlay` ruft `FlushBlocking`.
- **Version:** `Config/DefaultGame.ini` 1.1.66/`Tag=v1.1.66`,
  `Config/Android/AndroidEngine.ini` 1.1.66/`StoreVersion=83`,
  `WS2WhatsNew.cpp` Eintrag 1.1.66,
  `Tools/check_android_arm64_device.py` und Tests auf 1.1.66 (83).

### Gerätemessung (Shipping-APK, Poco F7 Pro `f030379a`, Android 17/API 37)

- **Gemessener Build:** Shipping-Kandidat 1.1.66/83
  (`C:/WS2-Android-1.1.66-cand2/WiesbadenSurvivors2-Android-arm64.apk`,
  232.591.535 Bytes, SHA-256
  `BAC3891AEF97AECE4FC398C30CE114B57DB17AC3E779DB5A669A8B018C65A6FF`),
  Code und Versionsnummer identisch mit der finalen Release-APK; danach nur
  „Was ist neu“-Text und Update-Notiz umformuliert.
- **Ablauf:** Echter Kaltstart, ADB-Touch-Navigation zu GROXS/Neroberg,
  Kiting per D-Pad-Halten, Fähigkeit per X-Tipp, dichte Touch-Tippfolgen auf
  „A Feuern“, Shop mit „Fertig“. Die Rohdaten stammen aus dem Übungslauf
  `ws2_drive.py practice` (`Build/practice2`) mit sechs Fluch-Screenshots
  während des Gefechts und Touch-Tippserien; es ist kein screenshotfreier
  Messlauf. Interne `GameUserSettings.ini` mit `FrameTrace=True`.
- **Ergebnis:** 81,03 s aktiver Kampf (Wellen 1–3), 4083 Frames, 128
  Haptikpulse im Kampf (`bresche_break` 55, `touch` 48, `ability` 4,
  `damage` 20, `flow_ready` 1). Nach 10 s Aufwärmzeit: 112 Pulse-Frames
  (116 Pulse im Frame-Intervall) avg 16,573 ms / p95 18,787 ms / Max
  22,977 ms (1 über 20 ms, 0 über 33 ms) gegenüber 3396 Frames ohne
  Haptikaufruf avg 16,639 ms / p95 18,239 ms / Max 52,397 ms; 1-s-Fenster
  mit ≥3 Pulsen (16 Fenster) avg 16,633 ms / p95 18,161 ms / Max 22,977 ms
  gegen ruhige 1-s-Fenster (10) avg 16,690 ms / p95 18,151 ms / Max
  22,831 ms. Der Aufwärmframe mit 244,837 ms bei 8,216 s enthält den
  Touch-Puls (0,774 ms vor dem Sample) und ist der einzige Pulse-Frame über
  33 ms; die Spitzen mit 258,0 ms (1,25 s), 73,1 ms (0,07 s), 41,6 ms
  (0,0 s) sowie die Wellen-3-Spitzen 52,397/43,015 ms (69,23/69,27 s)
  enthalten keinen Haptikaufruf. `call_us` max 1.245,8 µs (erster
  Bresche-Aufruf), sonst unter 300 µs; `ability` 12,2–42,9 µs, `touch`
  36,8–278,8 µs.
- **Fluch-Symbole:** Vier volle 3200×1440-Screenshots aus demselben Build:
  `Docs/evidence/android-perf-20261224/curse_01_fliege.png` bis
  `curse_04_tannenzweig.png` (Fliege, Matrjoschka, Teufel, Tannenzweig);
  Roh-CSVs, `analysis.json`, `INDEX.md`, `ws2_drive.py`, `analyze_perf.py` im
  selben Ordner.

### Prüfungen und Builds

- **Editor-/Shipping-Build + lokaler Release-Lauf:** `python Tools/release_all.py
  --version 1.1.66 --ue-root D:/Epic-Unreal/UE_5.9 --android-out
  C:/WS2-Android-1.1.66 --sim-work D:/WS2-Update-Sim-1.1.66 --zen-cache
  C:/WS2-Android-Zen-1.1.51 --stop-after-sim` endete mit Exit 0 und
  `RELEASE_ALL_LOCAL_OK` (`Build/release_all_1.1.66_local.log`); Shipping,
  Editor, BuildCookRun `PASS` (`RELEASE_BUILD_OK steps=3`); Android-APK
  232.591.059 Bytes (Versionscode 83), eingebettete Spieldaten 151.302.100
  Bytes, Budget `headroom_bytes=52408941`; Delta 1.1.65 → 1.1.66 101.157.259
  Bytes (6 geändert, 0 entfernt, 96,5 MiB); Update-Simulation 1.1.65 → 1.1.66
  `PASS` (530.691.489 Bytes, 30 Einträge, Neustart ohne neue Anfrage).
- **UE-Automation:** 224/224 Success, 0 Fehlschläge, Exit 0
  (`Build/automation_1.1.66.log`).
- **Python:** 443 Tests OK, 2 übersprungen, Exit 0
  (`Build/unittest_1.1.66.log`); `git diff --check` sauber.
- **Artefakte:** Windows-ZIP 427.231.754 Bytes
  `4E48A255CD021BE27D51EC7E7B7425A5DCF764CC0194B201758BDF646D30353C`;
  APK 232.591.059 Bytes
  `D4E84B5CEB83AD866B36DE80B7E95A707CE6BF37390646E9AF528D052FFA2500`;
  Debug-Symbole 76.544.323 Bytes
  `FB46AC0A0A08C083B1B3E3FFB1E74EC312D557D1593B546D52D3CA9F2EC91F50`;
  Engine-Extras 21.828.121 Bytes
  `91A4B00ED29F56BCBC2752C3F9E0F174E846DA2F46341577DDC68B1A22FDB798`;
  Delta 1.1.65 → 1.1.66 101.157.259 Bytes
  `E765B906F29FE5F00D81556BA8D98379833EB8C9B9750A64888CED8B7349BD9A`.
- **Dokumentation:** `Docs/Release/v1.1.66/NOTIZEN.md`, `Docs/Release-1.1.66.md`,
  README, AGENTS, `Docs/LAN_VALIDATION_RUNBOOK.md`,
  `Docs/Android-Download-Groesse.md`, `Docs/Android-ARM64-Abnahme.md` und
  `Docs/evidence/android-perf-20261224/` beschreiben 1.1.66; die
  `DIST_ARTIFACTS`-Blöcke führen die 1.1.66-Pakete. 1.1.65 bleibt das
  veröffentlichte `latest`. `package_windows_release.py --check-docs` endete
  mit `PASS`/`DOC_ARTIFACTS_OK`; `release_all.py --verify-only --version
  1.1.65 --android-out C:/WS2-Android-1.1.65` endete mit `RELEASE_ALL_OK
  verified published release v1.1.65`.

### Blockiert / offen

- **Poco F7 Pro nicht mehr verbunden:** Während des lokalen Release-Builds
  verlor das Gerät USB- und WLAN-Verbindung (`adb devices` leer, kein
  PnP-Gerät mit `VID_2717`/`VID_18D1`, Ping auf 192.168.1.157 100 % Verlust;
  `adb kill-server/start-server`, `adb reconnect`, `pnputil /scan-devices`
  ohne Erfolg). Deshalb konnte die finale 1.1.66-APK nicht mehr installiert,
  nicht auf dem Gerät gemessen und nicht mit `check_android_arm64_device.py`
  abgenommen werden. `check_android_arm64_device.py` mit der finalen APK
  endete mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (`FAIL target: requested
  serial f030379a is not attached`; APK-Identität 1.1.66/83 PASS;
  `Build/android_1.1.66_device/check.log`, Gerätezustand in
  `Build/android_1.1.66_device/device_offline.txt`). Der finale Gerätelauf,
  `ANDROID_ARM64_ACCEPTANCE_OK` für 1.1.66/83, ein screenshotfreier Messlauf,
  Tag/Publish und `--verify-only --version 1.1.66` stehen bis zum erneuten
  Anschließen aus. Der Quellstand wird auf dem Branch
  `ws2/gamefeel-1.1.25-20261214` als Commit gesichert.
- **1.1.65-Veröffentlichung:** unverändert öffentlich (Tag `v1.1.65` =
  `28f3412590fdf719586d1a602274d2d3752225f9`, neun Assets); GitHub-Body und
  `Docs/Release/v1.1.65/NOTIZEN.md` deckungsgleich; `--verify-only --version
  1.1.65 --android-out C:/WS2-Android-1.1.65` endete mit
  `RELEASE_ALL_OK  verified published release v1.1.65`
  (`Build/release_all_1.1.65_verify.log`).
- **Allgemein:** Keine menschliche Spielprüfung mit 1.1.66, kein Soak-/
  Thermik-Lauf, kein In-App-Update-Weg 1.1.65 → 1.1.66 auf dem Telefon;
  Haptik nur auf Poco F7 Pro (Android 17) geprüft. Öffentlicher Relay-Server,
  LAN-Prüfung mit zwei echten Geräten und hörbare Abnahme bleiben offen;
  Runner `WS2-HP-UE59` ist offline.
