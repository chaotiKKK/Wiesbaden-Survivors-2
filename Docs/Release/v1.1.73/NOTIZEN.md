# Wiesbaden Survivors 2 · 1.1.73 (Windows und Android)

Stand 26. Dezember 2026. 1.1.73 entfernt die letzten gelben und
amber-farbenen Boden- und Zielmarkierungen, bündelt alle Markierungsfarben in
einer zentralen Palette, prüft sämtliche Quellen vollständig gegen Gelb/Amber
und sichert beides mit einer gemeinsamen Wächter-Policy ab.

## Änderungen

### Markierungspalette

- **Eine zentrale Palette:** `Source/WS2Core/Public/WS2GroundMarkers.h` und
  `Source/WS2Core/Private/WS2GroundMarkers.cpp` enthalten alle 74 Farben für
  Boden- und Zielmarkierungen: Statusringe, Funken und Glyphen, Rollen-
  zeichen, Bresche-Druckanzeige, Boss-Schild, Kampf-Lesbarkeitsmarker,
  Core-Weiß, Flow-Auren, Upgrade-Stufen, Koop-Signale und Boss-Akzente.
  Kein Eintrag nutzt Gelb, Gold oder Amber.
- **Statusringe:** Stun ist jetzt ein eis-cyaner Ring mit hellen Funken und
  Glyphe statt des alten gelben Rings. Brennen bleibt orange-rot, Gift grün,
  Zeitlupe blau, Markierung rot, Sprödigkeit hellviolett; alle Statusfarben
  kommen aus der Palette.
- **Bresche-Druckring:** dunkle Spur, kühlweiße Füllung und helle
  Gewinn-Funken statt der alten amber-farbenen Füllung.
- **Rollenmarker:** Der Shooter-Marker ist himmelblau statt amber; Spitter
  klar grün, Mortar orange-rot, Heiler türkis, Summoner violett.
- **Kampf-Lesbarkeit und Zielmarkierungen:** Elite-Aura, EnemyAttack, Boss-
  Attack und die Referenzfarben der Lesbarkeitstests lesen aus der Palette.
  EnemyAttack ist klares Grün, BossAttack Magenta; die Marker bleiben über
  Bewegung und Umriss unterscheidbar.
- **Kerne:** Enemy-Shot-Kern, Danger-Kern, Mortar-Kern und der Boss-Defeat-
  Ring nutzen das kühlweiße `CoreWhite` der Palette.
- **Koop-Signale:** Alle acht Signale (Down, Revive, Ready, Slap, Ability,
  ZugabeReady, Zugabe, Evade) und die vier Platzfarben kommen aus der
  Palette. „Zugabe bereit“ ist jetzt türkis, Slap ist auf Rose umgestellt,
  Zugabe auf helles Magenta; Down, Revive, Ready, Ability und Evade bleiben
  in ihrer Farbfamilie, aber ohne Gelb- und Amber-Töne.
- **Upgrades und Fusionen:** Stufe 4 ist violett statt gold, der Ersatz-Fusion-
  Akzent lavendel. Die Fusionstints in `Content/Data/fusion_recipes.json`
  wechseln von Pfirsich/Orange auf Lavendel (`#D6C4FF`) und Korallenrot
  (`#FF3B4A`).
- **Flow-Auren:** Die Stufen 1–3 laufen blau → violett → magenta statt
  blau → orange → gold.
- **Boss-Akzente:** Kurhaus blau statt amber, Kochbrunnen karmesinrot statt
  orange, Thermalquelle türkis statt gold; Nerobahn, Rogueki, Bergbahn,
  Sirenkollektiv und Marktturm kommen aus der Palette.
- **HUD-Cues:** Die Sägeblatt-Kante ist kühlweiß, die Messerkante eis-cyan,
  der Bullseye-Text kühlweiß; Projektiltreffer und Projektilschaden nutzen
  die rote Palette statt orange. Der Slate-Menüakzent im Lobby-Bildschirm
  (Hervorhebung und Schaft) ist jetzt lavendel. Der Steuerungshinweis im
  Titelmenü nennt jetzt schmale farbige Linien statt gelber oder grüner
  Gegnerlinien.
- **Weitere Laufzeitfarben:** Alle übrigen warmen Farbliterale in `Source`
  (u. a. in `WS2Crowd.cpp`, `WS2BossDefeatRender.cpp`, `WS2PlayerPawn.cpp`,
  Boss-Fallback, Gegnerhit-Feedback, thermische Skalen, Arena-, Brandmauer-,
  Titel- und UI-Akzente) sind auf Rose, Pflaume, Lavendel oder Kupferrot
  umgestellt. Außer den absichtlichen Negativ-Fixtures des Palettentests
  enthält `Source` damit kein Gelb- oder Amber-Literal mehr.
- **Arena-Daten und Farbbenennungen:** Die Akzente in
  `Content/Data/arenas.json` für Innenstadt (`#ff9ec7`) und Warmer Damm
  (`#ff61ad`) stimmen wieder mit der Atmosphärentabelle überein; die Stimmung
  und der Regelname heißen jetzt `Abendrose` mit der Tagline „Rosiges Licht“.
  Veraltete Farbbenennungen in Kommentaren, lokalen Variablen,
  Proof-Helfern (Adrenalin-Balken statt Gold) und in den Gestaltungsdokumenten
  (Arena, Flow, Koop, Fusion, Boss-Signaturen) sind bereinigt.
- **Keine Spielwertänderung:** Schaden, Abklingzeiten, Trefferfenster,
  Gegnerzahlen, Wellen und Balance bleiben gleich.

### Tests und Wächter

- **Eine gemeinsame Policy:** `Config/WS2MarkerPalettePolicy.json` ist die
  einzige Quelle für Palette, Detektor-Schwellen und -Muster, benannte
  Farben, Scan-Wurzeln und -Endungen, die einzige Ausnahme
  (`Source/WS2Gameplay/Private/WS2GroundMarkerPaletteTest.cpp` für die
  Negativ-Fixtures), strikte Dateien, Crowd-Prüfungen,
  Paletten-Erwartungen, Fusionstints und Negativ-Proben. Python- und
  UE-Wächter enthalten keine duplizierten Datei- oder Schlüsselwortlisten
  mehr.
- **Vollständiger Scan ohne Schlüsselwörter:** Beide Wächter scannen jede
  Datei unter `Source` mit den konfigurierten Endungen (`.cpp`, `.h`, `.hpp`,
  `.inl`, `.cs`, `.xml`) vollständig – ohne Marker-Schlüsselwort-Abhängigkeit
  und ohne Ausnahme für Hilfsfunktionen oder lokale Arrays. Einzige Ausnahme
  ist der Palettentest selbst mit seinen absichtlichen Negativ-Fixtures. Ein
  Abdeckungstest stellt sicher, dass jede Datei unter `Source` von den
  Endungen erfasst wird; Negativ-Proben in `.cs`- und `.xml`-Dateien werden
  ebenfalls rot.
- **Benannte Farben:** `FLinearColor::Yellow`, `FColor::Yellow`,
  `FLinearColor::Orange`, `FColor::Orange`, `FLinearColor::Gold` und
  `FColor::Gold` werden über die Farbtabelle der Policy erkannt; die Muster
  erfassen auch Literale mit Variablennamen.
- **Python-Test `Tools/test_marker_palette.py`:** lädt die Policy und prüft
  alle 74 Paletteneinträge, alle strikten Marker-Quellen, den
  Crowd-Markerblock, die Fusionstints, den PlayerController und den
  vollständigen Quellscan.   Negativ-Tests speisen Linear-, Byte-, Hex- und
  benannte Farbproben ein, schleusen ein gelbes Helper-Literal in jede
  früher ausgenommene Datei (`WS2Crowd.cpp`, `WS2BossDefeatRender.cpp`,
  `WS2PlayerPawn.cpp`) ein und prüfen eine Hex-Probe in einer `.cs`- und
  einer `.xml`-Datei; der Scan wird nachweislich rot und ohne Einschleusung
  wieder grün. Belege:
  `Build/negative_probe_python.log` (rot mit eingeschleustem Gelb-Helper),
  `Build/negative_probe_named_python.log` (rot mit benannten Farben
  `FLinearColor::Yellow` und `FLinearColor::Gold`) und
  `Build/unittest_marker_1.1.73.log` (grün).
- **UE-Automation `WS2.Visual.GroundMarkers.NoYellowAmber`:** liest dieselbe
  Policy und prüft Palette, Status-, Rollen-, Lesbarkeits-, Danger-, Koop-,
  Upgrade-, Flow- und Boss-Akzente, den vollständigen Quellscan, die
  strikten Dateien, Erwartungen, den Crowd-Markerblock sowie Negativ-Proben
  inklusive Einschleusung eines gelben Helper- und eines benannten
  Farb-Literals sowie Hex-Proben in `.cs`- und `.xml`-Dateien. Belege:
  `Build/negative_probe_ue.log` (rot mit eingeschleustem Gelb-Helper),
  `Build/negative_probe_named_ue.log` (rot mit benannter Farbe
  `FLinearColor::Yellow`) und `Build/ue_automation_1.1.73.log` (grün).
- **Bestehende UE-Automation:** Die Erwartungen an die Flow-Auren in
  `WS2StageOneFeelTest.cpp` lesen die neuen Palette-Akzente; der frühere
  „Pinned legacy look“-Kommentar ist durch die Palettenreferenz ersetzt. 20
  Tests in neun Gruppen (Flow, Evade, Clarity, GroundMarkers,
  CombatReadability, DangerLanguage, BossSignatures, CoopSignals,
  UpgradeFeel) sind grün; Beleg `Build/automation_marker_suites_1.1.73.log`.
  Zusätzlich sind 15 Tests in Arena-, Sichtlinien-, Fortschritts- und
  Progressionsgruppen grün, darunter der Akzentabgleich der Arena-Atmosphäre
  mit `arenas.json` und der Regelname `Abendrose` im Rundenfortschritt;
  Beleg `Build/automation_arena_suites_1.1.73.log` (15 Success, 0 Fail).
- **Tag-CI ohne Runner-Abbruch:** Der Tag-Workflow hat einen gehosteten
  `preflight`-Job auf `windows-latest`, der den vollständigen Python-Testlauf
  (16 Module), den Versions-Sync, die Doku-Artefaktprüfung gegen die
  veröffentlichten Release-Assets und den Workflow-Preflight ausführt und
  anschließend per Actions-API prüft, ob ein selbst gehosteter Runner mit
  den nötigen Labels online ist. Der Windows-`build`-Job hängt von diesem
  Ergebnis ab und wird bei fehlendem Runner sauber übersprungen und in der
  Job-Zusammenfassung dokumentiert, statt den Lauf rot oder abgebrochen zu
  machen. Der `Python-Tests`-Workflow läuft zusätzlich bei Tags `v*`.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.73`, `Tag=v1.1.73`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.73`,
  `StoreVersion=90`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.73; `Tools/check_android_arm64_device.py`: erwartet `1.1.73` (90);
  `Docs/Plan-Naechstes-Release.md`: Verweise auf 1.1.73 aktualisiert.

## Prüfungen und Release-Build

- Release-Lauf `Tools/release_all.py --version 1.1.73 --ue-root
  D:/Epic-Unreal/UE_5.9 --stop-after-sim` auf dem lokalen Rechner mit UE 5.9
  (der Runner `WS2-HP-UE59` ist offline): Shipping-, Editor- und
  BuildCookRun-Schritt, Windows-ZIP, Android-APK, Größenprüfung
  (`DOWNLOAD_SIZE_OK 1.1.73 apk_bytes=232955235 budget_bytes=285000000
  headroom_bytes=52044765`), Delta 1.1.72 → 1.1.73 (6 geändert, 0 entfernt,
  101.502.768 Bytes) und Update-Simulation (531.358.413 Bytes, 30 Einträge,
  kein neuer Download nach Neustart). Beleg:
  `Build/release_all_1.1.73_local.log` (`RELEASE_ALL_LOCAL_OK`).
- Veröffentlichung aus den fertigen `Dist`-Paketen mit
  `Tools/release_all.py --version 1.1.73 --skip-build --skip-package
  --skip-sim`: `RELEASE_ALL_OK v1.1.73 verified and public (9 assets)`;
  Beleg `Build/release_all_1.1.73_publish.log`. Das öffentliche Release
  `v1.1.73` ist Latest mit 9 Assets und genau diesem Notiztext.
- Artefakte: Windows-ZIP 427.577.277 Bytes, SHA-256
  `57e064936a29887fc22da339acc99385dbce3310b2d89d7fcd95ba8a4ab8f7a5`;
  Android-APK 232.955.235 Bytes, SHA-256
  `53af19f31683ac92932638ba06f57d7c100540ae9a832936ccc2b78d5ecb086a`;
  Debug-Symbole 76.848.631 Bytes; Engine-Extras 21.828.121 Bytes.
- Python-Tests: 372 Tests OK, 1 Umgebungs-Skip (`Build/unittest_1.1.73.log`);
  fokussierter Wächterlauf grün in `Build/unittest_marker_1.1.73.log`.
- UE-Automation: 20 Tests in 9 Gruppen, 0 Fehler
  (`Build/automation_marker_suites_1.1.73.log`), darunter
  `WS2.Combat.Flow.FeelRulesAndCallout`, `WS2.Combat.Evade.*` und
  `WS2.Visual.GroundMarkers.NoYellowAmber`; grüner Wächter-Einzellauf
  `Build/ue_automation_1.1.73.log`; zusätzlich 15 Tests in Arena-,
  Sichtlinien-, Fortschritts- und Progressionsgruppen, 0 Fehler
  (`Build/automation_arena_suites_1.1.73.log`).
- `Tools/bump_release.py --check` → `VERSION_SYNC_OK 1.1.73 (90)`;
  `Tools/package_windows_release.py --check-docs` → `DOC_ARTIFACTS_OK`;
  `Tools/check_release_workflow.py` → `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `Tools/check_android_release.py --version 1.1.73` → `ANDROID_ARTIFACT_OK`.
- GitHub-CI auf Tag `v1.1.73`: Der gehostete `preflight`-Job im Workflow
  `Windows release` führt die vollständigen Python-Tests, den Versions-Sync,
  die Doku-Artefaktprüfung gegen die veröffentlichten Release-Assets und den
  Workflow-Preflight aus; der Windows-Build-Job wird bei offline Runner
  `WS2-HP-UE59` sauber übersprungen und dokumentiert. Der Tag-Lauf ist grün;
  die Run-ID steht im Abschlussbericht.

## Offen

- Die menschliche Testrunde auf dem Telefon (BINKA-40-Hörbarkeit,
  Flash-Empfänger, Spielgefühl, Ergebnisbildschirm per Touch) und der LAN-Test
  mit zwei echten Geräten brauchen Personen und Geräte.
- Android-Gerätecheck 1.1.73: kein Gerät per ADB verbunden.
- Der selbst gehostete Windows-Runner `WS2-HP-UE59` ist offline; der
  Release-Build lief lokal mit UE 5.9. Der Tag-Lauf führt die gehosteten
  Prüfungen grün aus und überspringt den Windows-Job sauber und dokumentiert.
- Keystore-Sicherung liegt nur beim Nutzer und gehört nicht ins Repository.
