# Wiesbaden Survivors 2 · 1.1.73 (Windows und Android)

Stand 26. Dezember 2026. 1.1.73 entfernt die letzten gelben und
amber-farbenen Boden- und Zielmarkierungen, bündelt alle Markierungsfarben in
einer zentralen Palette und sichert das mit automatisierten Tests ab.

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
  Palette. „Zugabe bereit“ ist türkis statt amber, Slap rosé statt amber,
  Zugabe hellmagenta statt blassrosa; Down, Revive, Ready, Ability und Evade
  bleiben in ihrer Farbfamilie, aber ohne Gelb- und Amber-Töne.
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
  die rote Palette statt orange. Der Slate-Menürahmen im Lobby-Bildschirm
  bleibt als reine Menüfarbe unverändert.
- **Keine Spielwertänderung:** Schaden, Abklingzeiten, Trefferfenster,
  Gegnerzahlen, Wellen und Balance bleiben gleich.

### Tests

- **Python-Test `Tools/test_marker_palette.py`:** prüft alle 74
  Paletteneinträge, alle strikten Marker-Quellen, den Crowd-Markerblock,
  Marker-Schlüsselwortzeilen in gemeinsamen Dateien, die Fusionstints und den
  PlayerController. Der Detektor entspricht `WS2GroundMarkers::IsYellowAmber`
  (Linearwerte als RGB, `FColor` als Byte/255, HSV-Helligkeit ≥ 0,40,
  Sättigung ≥ 0,25, Farbton 18°–70°) und weist die alten Stun-, Bresche-,
  Shooter-, Gold- und Amber-Farben zurück. Der Test ist in beiden CI-Gates
  (`Python-Tests` und Tag-Release) und in
  `Tools/check_release_workflow.py` eingetragen.
- **UE-Automation `WS2.Visual.GroundMarkers.NoYellowAmber`:** prüft die
  Palette, Status-, Rollen-, Lesbarkeits-, Danger-, Koop-, Upgrade-, Flow-
  und Boss-Akzente sowie die Marker-Quellen auf Gelb/Amber.
- **Bestehende UE-Automation:** Die Erwartungen an die Flow-Auren in
  `WS2StageOneFeelTest.cpp` lesen jetzt die neuen Palette-Akzente. 20 Tests
  in neun Gruppen (Flow, Evade, Clarity, GroundMarkers, CombatReadability,
  DangerLanguage, BossSignatures, CoopSignals, UpgradeFeel) sind grün;
  Beleg `Build/automation_marker_suites_1.1.73.log`.

### Version und Update

- `Config/DefaultGame.ini`: `ProjectVersion=1.1.73`, `Tag=v1.1.73`;
  `Config/Android/AndroidEngine.ini`: `VersionDisplayName=1.1.73`,
  `StoreVersion=90`; `Source/WS2Gameplay/Private/WS2WhatsNew.cpp`: Eintrag
  1.1.73; `Tools/check_android_arm64_device.py`: erwartet `1.1.73` (90);
  `Docs/Plan-Naechstes-Release.md`: Verweise auf 1.1.73 aktualisiert.

## Prüfungen und Release-Build

- Release-Lauf `Tools/release_all.py --version 1.1.73 --ue-root
  D:/Epic-Unreal/UE_5.9` auf dem lokalen Rechner mit UE 5.9 (der Runner
  `WS2-HP-UE59` ist offline): Shipping-, Editor- und BuildCookRun-Schritt,
  Windows-ZIP, Android-APK, Größenprüfung, Delta 1.1.72 → 1.1.73 und
  Update-Simulation. Beleg: `Build/release_all_1.1.73_local.log`.
- Python-Tests (`Build/unittest_1.1.73.log`), fokussierte UE-Automation
  (`Build/automation_evade_1.1.73.log`,
  `Build/automation_markers_1.1.73.log`, 20 Tests in
  `Build/automation_marker_suites_1.1.73.log`), `Tools/bump_release.py --check`,
  `Tools/package_windows_release.py --check-docs` und
  `Tools/check_release_workflow.py` sind grün.

## Offen

- Die menschliche Testrunde auf dem Telefon (BINKA-40-Hörbarkeit,
  Flash-Empfänger, Spielgefühl, Ergebnisbildschirm per Touch) und der LAN-Test
  mit zwei echten Geräten brauchen Personen und Geräte.
- Android-Gerätecheck 1.1.73: kein Gerät per ADB verbunden.
- Der selbst gehostete Windows-Runner `WS2-HP-UE59` ist offline; der
  Release-Build lief lokal mit UE 5.9. Die Python-Tests auf dem getaggten
  Commit laufen in GitHub Actions.
