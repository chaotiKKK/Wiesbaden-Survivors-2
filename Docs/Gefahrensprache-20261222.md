# Einheitliche Gefahrensprache (22. Dezember 2026)

Punkt 1 der Ausbaurangfolge ist umgesetzt: Jede Gegner- und Bossangriffsart
kündigt sich über Aufleuchten am Angreifer, eine eigene Boden-/Trefferform,
einen hellen Geschosskern, einen eigenen Klang und bei Angriffen außerhalb
des Sichtbereichs über einen beschrifteten Warnpfeil am Bildschirmrand an.
Die Unterscheidung hängt nicht an der Farbe: Jede Art hat zusätzlich eine
eigene Form/Muster-Kombination und einen eigenen prozeduralen Klang.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2DangerLanguage.h` und `WS2DangerLanguage.cpp`
enthalten die einzige Quelle für Art, Form, Muster, Farbe, Beschriftung und
Klangnamen (`WS2Danger::EKind`, 16 Arten):

| Art | Form / Muster | Klang |
| --- | --- | --- |
| `MeleeRunner` | Nahkampf-Kapsel + Pfeilspitze (Läufer) | `danger_melee_runner` |
| `MeleeWalker` | Nahkampf-Kapsel + Doppelbalken (Wucht) | `danger_melee_walker` |
| `RangedBolt` | durchgezogene Spur + Pfeil + Startraute | `danger_ranged_bolt` |
| `RangedSpitter` | gepunktete Spur + Endklecks | `danger_ranged_spitter` |
| `RangedBurst` | Speichen + Ring + Kreuz | `danger_ranged_burst` |
| `Mortar` | gestrichelter Landekreis + Innenring + Fadenkreuz + Zündbogen | `danger_mortar` |
| `Exploder` | Sprengkreis (Radius 120) + 8 Kerben + Mittelkreuz | `danger_exploder` |
| `BossRing` | Doppelring + 8 Außenkerben am Boden, HUD-Pfad + Glow + Pfeil | `danger_boss_ring` |
| `BossFan` | Fächer-Speichen + zwei Bogenreihen am Boden | `danger_boss_fan` |
| `BossCross` | gestrichelte Kreuzstrahlen + End-Chevrons + Mitteldiamant | `danger_boss_cross` |
| `BossScatter` | gestreute Diamant-Ziele am Boden | `danger_boss_scatter` |
| `BossCharge` | gestrichelte Seitenlinien + Richtungs-Chevrons (Laufbahn) | `danger_boss_charge` |
| `BossBulwark` | Doppelring + Schildblöcke | `danger_boss_bulwark` |
| `BossMend` | Doppelring + Plus-Zeichen | `danger_boss_mend` |
| `BossBlink` | gestrichelte Linie mit Chevrons + Landekreis + Zielkreuz | `danger_boss_blink` |
| `BossRally` | Doppelring + 16 Außen-Chevrons | `danger_boss_rally` |

Nicht-bossliche Arten nutzen die Limetten-Familie (`EnemyAttack`), Boss-Arten
die Magenta-Familie (`BossAttack`) aus `WS2CombatReadability`; dunkle Konturen
bleiben Pflicht. Statusringe, Bresche-Ring und Elite-Aura behalten ihre
bestehenden Farben, Formen und flachen Bodenebenen. Die neuen Bodenformen
liegen projiziert auf Fläche 186/196, Angreifer-Beacons auf 164.

## Umsetzung im Spiel

- **Aufleuchten am Angreifer:** `UpdateEnemyDangerStates` berechnet pro Gegner
  `DangerKind` (Art+1) und `DangerProgress` (0..255) aus aktiven Nahkampf-,
  Fernkampf-, Mörser- und Boss-Warnungen, Boss-Fähigkeitsfenster und der
  Exploder-Annäherung. `WS2DangerRender.cpp` zeichnet Raute mit dunkler
  Kontur, Basisfarbe, hellem Kern und Muster-Kerben; Boss-Beacons erhalten
  zusätzlich einen gebrochenen Außenkranz. Die Werte werden in
  `FWS2NetEnemy` im Snapshot an alle Clients repliziert.
- **Boden-/Trefferflächen:** Nahkampf-Kapseln und Fernkampf-Spuren in
  `WS2EnemyMeleeRender.cpp` unterscheiden Läufer/Wucht/Bolzen/Spucker/Salve
  jetzt über Formen; der Mörser zeigt wieder einen gestrichelten Landekreis
  mit Innenring, Fadenkreuz und wachsendem Zündbogen. Der Exploder zeigt vor
  Kontakt einen Warnkreis von 120 Einheiten (entspricht dem Schadensradius)
  und wird einmalig angesagt. Die fünf Boss-Warnstile zeichnen aus der
  replizierten `BossWarnings`-Liste jeweils eigene Bodenmuster (Doppelring,
  Fächer, Kreuzstrahlen, Streudiamanten, Laufbahn). Boss-Fähigkeiten legen
  bereits während des 0,65-s-Warnfensters eine replizierte Vorwarnform am
  Angreifer ab (Blink zusätzlich mit sicherer Landevorschau) und nach der
  Auslösung eine Trefferform für 0,95 s.
- **Heller Geschosskern:** `EnsureEnemyShotMeshes`/`RenderEnemyShot` ergänzen
  eine dritte helle Kernschicht (`EnemyShotCore`) auf allen Gegnergeschossen
  inklusive Boss-Salven; die Mörsergranate erhält einen sichtbaren Kern.
- **Bildschirmrand-Pfeile:** `AWS2Crowd::GetDangerMarkers` liefert alle
  aktiven Angriffswarnungen (auch replizierte Cues und Gegner-Snapshots).
  `GatherAbilityCuePaths` erzeugt daraus Randpfeile mit eindeutiger
  Beschriftung, Muster-Punkten und gestrichelter/durchgezogener Kontur, die
  `SWS2AbilityTelegraphs` zeichnet. Boss-Warnungen liefern zusätzlich Marker
  am entferntesten Angriffsende, damit auch Angriffe mit sichtbarem Boss aber
  außerhalb des Bildes liegendem Wirkbereich einen Randpfeil erhalten. Ein
  Boss-Randpfeil wird nicht auf den bereits vorhandenen Boss-Führungspfeil
  gestapelt. Bestehende Boss-/Elite-/Bounty-Pfeile und die Trace-Zeile
  `OFFSCREEN ARROWS count=… threats=…` bleiben unverändert; zusätzlich gibt
  es `OFFSCREEN DANGER arrows=… markers=…`.
- **Eigene Klänge:** 16 neue `WS2Audio::ESfx`-Cues am Enum-Ende mit eigener
  Wellenform, Dauer, Hüllkurve, Clip-Pegel und Mix-Policy (Alert-Bus). Sie
  werden prozedural erzeugt und über das bestehende `MulticastPlaySfx`
  abgespielt; keine neuen Binär-Assets.
- **Weniger Blitze:** `WS2Danger::GlowScale(true)=0.55`,
  `CoreScale(true)=0.82`, `PulseScale(true)=0.35`. Pulsamplitude, Kern- und
  Zusatzgrößen werden gedämpft; dunkle Kontur, Basisform und Klang bleiben
  vollständig lesbar.
- **Koop, Touch, Gamepad, Farbsehschwäche:** Formen, Beschriftungen und Klänge
  sind eingabeunabhängig; alle Cue-Listen (`MeleeCues`, `ShooterCues`,
  `MortarCues`, `DangerCues`, `FWS2NetEnemy.DangerKind/Progress`) werden an
  Mitspieler repliziert. Die Unterscheidung nutzt Form/Muster, Text und Ton
  zusätzlich zur Farbe.

## Balance und Daten

Keine Änderung an `Content/Data/bosses.json`, Gegnerdaten, Schaden, Timings
oder Fähigkeits-Cooldowns. Das Boss-Fähigkeitsfenster (0,65 s) ist rein
visuell/audio-visuell; die Exploder-Warnung ändert den Detonationszeitpunkt
nicht. Android: keine neuen Binär-Assets; alle Effekte nutzen die vorhandenen
BasicShapes und `M_WS2Color`.

## Nachweise (22. Dezember 2026)

- Editor-Build: `Build/danger_language_build.log` → `Result: Succeeded`.
- Automationslauf `WS2.`: `Build/danger_language_full_tests.log` →
  **190/190 Success, 0 Fehlschläge**; darin neu
  `WS2.Visual.DangerLanguage.Catalog`, `WS2.Audio.DangerLanguage.Cues`,
  `WS2.Visual.DangerLanguage.Runtime` sowie bestehend
  `WS2.Audio.FullCoverage`, `WS2.Visual.CombatReadability.Markers` und
  `WS2.Combat.Boss.*`. Der Runtime-Test nutzt die echten Auslösepfade
  (`UpdateEnemyMelee`, `UpdateEnemyShooter`, `UpdateEnemyMortar`,
  `BeginBossWarning`, `TryBossAbility`, `UpdateEnemyDangerStates`) und deckt
  Läufer, Bolzen, Spucker, Salve, Mörser, Exploder, alle fünf Boss-Warnstile
  sowie alle vier Boss-Fähigkeiten mit Vorwarn- und Trefferform ab.
- Python: `py -3 -m unittest discover -s Tools -p "test_*.py"` →
  **434 Tests OK (2 übersprungen)** in `Build/danger_language_python_tests.log`.
- `Tools/check_download_size.py` → `DOWNLOAD_SIZE_OK 1.1.54` (unverändert;
  keine neuen Assets), `git diff --check` ohne Fehler.
- `Content/Data/bosses.json` unverändert.

Nicht gesichtet: ein neuer Screenshot/Laufzeit-Sichtvergleich des Looks im
laufenden Renderfenster; der Nachweis stützt sich auf Build, Automation,
Klangpegel-/Katalogtests und die Laufzeit-Snapshot-/Marker-Prüfungen.
