# Fusion und Waffenstufen fühlbar (22. Dezember 2026)

Punkt 3 der Ausbaurangfolge ist umgesetzt: Waffenstufen und Fusionen sind im
Spiel über Banner, dauerhafte Waffenabzeichen, Welt-Cues, eigene Klänge und
Haptik deutlich wahrnehmbar. Die Balance bleibt unverändert:
`Content/Data/weapons.json` und `Content/Data/fusion_recipes.json` wurden nicht
angefasst; Schaden, Abklingzeiten, Kosten und Rezepte stammen weiterhin
ausschließlich aus der Datenbank. Es gibt keine neuen Binär-Assets.

## Zentrale Tabelle

`Source/WS2Core/Public/WS2UpgradeFeel.h` und `WS2UpgradeFeel.cpp` enthalten
die einzige Präsentationstabelle (`Validate()` prüft Pips, Farben, Dauern und
eindeutige Rezept-IDs/Namen/Embleme):

| Stufe | Pips | Akzent | Puls | Dauer |
| --- | --- | --- | --- | --- |
| 1 | 1 | Silber | 0,90 | 1,05 s |
| 2 | 2 | Grün | 1,00 | 1,12 s |
| 3 | 3 | Blau | 1,08 | 1,20 s |
| 4 | 4 | Violett | 1,16 | 1,28 s |
| 5 | 5 | Magenta | 1,26 | 1,36 s |

| Rezept | Anzeigename | Emblem | Akzent | Puls | Dauer |
| --- | --- | --- | --- | --- | --- |
| `dart_thermoschock` | Thermoschock-Darts | Thermo | Lavendel | 1,32 | 1,65 s |
| `dart_glut` | Glutpfeile | Flamme | Korallenrot | 1,22 | 1,50 s |
| `dart_frost` | Frostpfeile | Frost | Eisblau | 1,24 | 1,58 s |
| `wasser_tesla` | Gewitterstrahl | Sturm | Türkis | 1,30 | 1,62 s |
| `schrot_frost` | Eisschrot | Splitter | Violett | 1,26 | 1,60 s |
| (Fallback) | Waffen verschmolzen | GenericFusion | Lavendel | 1,18 | 1,45 s |

Seit 1.1.73 ist Stufe 4 violett und der Fallback lavendel; die Stufenfarben
kommen aus `WS2GroundMarkers`, die Rezeptfarben (Tints) aus
`Content/Data/fusion_recipes.json` (Lavendel, Korallenrot, Eisblau, Türkis,
Violett).

Dazu kommen die Textbausteine (`STUFENAUFSTIEG · …`, `NEUE WAFFE · …`,
`FUSION · …`, `Stufe 1 auf 2`, `STUFE 2 · Glutpfeile`, Fusion-Toast), die
Puls-/Banner-Hüllkurven und die Dämpfung für „Weniger Blitze“
(`ReduceFlashPulseScale = 0,35`, Banner-Deckkraft 0,72; der Cue bleibt immer
sichtbar).

## Umsetzung in den Systemen

- **Gameplay:** `AWS2GameMode::PickShop` erzeugt bei einem Waffenkauf oder
  Stufenaufstieg das Banner, den Welt-Cue, den Klang `weapon_tier_up`, die
  Haptik `WeaponUpgrade` (45 ms) und den bestehenden Kauf-Toast mit
  `Stufe N`. `AWS2GameMode::FuseShopWeapons` erzeugt für eine erfolgreiche
  Fusion Banner, Fusion-Toast, Welt-Cue, den Klang `fusion_complete` und die
  Haptik `Fusion` (70 ms, umgeht den Mindestabstand). Die bestehenden
  Touch- und Gamepad-Wege für Kauf und Fusion rufen dieselben Serverpfade auf
  und erhalten das Feedback ohne neue Eingaben.
- **HUD und Hinweise:** `FWS2RunState`/`AWS2GameState` tragen Bannertext,
  Unterzeile, Akzentfarbe, Pips, Art (Stufe/Fusion), Restzeit und Dauer;
  `SWS2Hud` zeichnet das Banner im Shop-Panel mit Fade und
  „Weniger Blitze“-Deckkraft. Unter Primär- und Sekundärwaffe zeigt das HUD
  dauerhaft ein Abzeichen `STUFE N` bzw. `STUFE N · Rezeptname` in der
  Akzentfarbe; auf Touch/Mobil und bei Sehhilfe/LowVision erscheint es als
  kompakte eigene Zeile in der oberen Karte, weil dort die ausführlichen
  Waffenzeilen ausgeblendet sind. Primär-/Sekundärstufe und Fusionsname
  kommen aus dem replizierten Spielzustand.
- **Welt-Cues:** `Source/WS2Gameplay/Private/WS2UpgradeFeelRender.cpp` legt
  12 instanzierte Ebenen an (1 Kontur, 5 Stufenfarben, 5 Fusionsfarben,
  1 Fallback). Stufen zeigen Bodenring, Pips/Diamant und 4 Lichtbalken;
  Fusionen zeigen Ring, Emblem und 8 Lichtbalken in der Rezeptfarbe. Die
  Ebenen liegen auf Z 7,9 und überlagern Status, Bresche, Elite und die
  Gefahrensprache nicht. „Weniger Blitze“ dämpft Puls und Balkenhöhe, ohne
  den Cue auszublenden.
- **Audio:** Zwei neue prozedurale Cues am Ende von `WS2Audio::ESfx`
  (`WeaponTierUp` = `weapon_tier_up`, aufsteigende Glocken; `FusionComplete`
  = `fusion_complete`, tiefer Schlag mit Akkord), jeweils mit drei
  hörbaren, untereinander verschiedenen Takes (≤ 0,7 s), eigenem Trace-Namen,
  eigener Feedback-Mix-Policy (0,8 dB/0,22 s bzw. 1,6 dB/0,36 s, Ducking
  0,20/0,30) und `WS2.Audio.FullCoverage`.
- **Haptik:** `WS2Haptics::EEvent::WeaponUpgrade` und `Fusion` nutzen das
  bestehende Aktiviert-/Pause-Gating und das Android-Backend; die Auslösung
  läuft über das vorhandene `ClientHaptic`.
- **Koop-Replikation:** Die Waffenstufe je Spieler wird über
  `FWS2CoopPlayer::PrimaryWeaponTier`/`SecondaryWeaponTier` und die
  Fusionsnamen im replizierten `AWS2GameState::Players` übertragen;
  `AWS2Crowd::WeaponUpgradeCues` (`FWS2WeaponUpgradeCue`: Serial, Art,
  Stufe, Rezeptindex, Ursprung, Start-/Endzeit) wird per `DOREPLIFETIME`
  repliziert und auf Server und Client mit derselben Tabelle gerendert.
  Banner und Toast liegen im replizierten `AWS2GameState`; `BuildHudState`
  liefert sie an den Client-HUD.
- **Einstellungen:** „Weniger Blitze“ dämpft Banner, Welt-Cue und Puls;
  die Haptik-Einstellung gilt unverändert für die neuen Ereignisse. Keine
  neuen Optionen, keine Balance- oder Datenänderung.

## Tests und Belege

- `WS2.Feel.UpgradeFeel.CatalogAndAudio`: prüft `Validate()`, Stufen- und
  Fusionstabellen, Texte, Puls-/Banner-Hüllkurven mit und ohne
  „Weniger Blitze“, beide Audio-Cues (Trace-Name, Hörbarkeit, Dauer,
  verschiedene Takes) sowie Haptik-Gating, -Dauer und -Vorrang.
- `WS2.Feel.UpgradeFeel.GameplayPath`: nutzt die echten Pfade `PickShop`
  (Waffen-Upgrade), `AddOrUpgradeWeapon` (Spenderwaffe) und
  `FuseShopWeapons` (Dart + Flamer → Glutpfeile). Geprüft werden Stufe,
  die Waffenstufe im Spielzustand, Banner/Toast im GameMode, Welt-Cues auf `AWS2Crowd`,
  `UpdateNetState`/`BuildHudState` mit Banner, Primärstufe, Fusionsname,
  Abzeichen und Toast, die `CPF_Net`-Flags der neuen replizierten Felder auf
  `AWS2Crowd` und `AWS2GameState` sowie die HUD-Abzeichen auf Desktop,
  Touch-Layout (Mobil) und mit aktivierter Sehhilfe/LowVision. Die
  Touch-/Gamepad-Schaltflächen selbst werden nicht per Klick automatisiert;
  sie rufen unverändert die bestehenden Controller-Pfade für Kauf und Fusion
  auf.
- `WS2.Feel.UpgradeFeel.WorldCueAndReduceFlash`: legt die Ebenen über
  `InitWeaponUpgradeMeshes` an, emittiert Stufen- und Fusions-Cues, rendert
  in der Mitte des Cues und misst die Instanzen und die Balkenhöhe mit und
  ohne „Weniger Blitze“; die Rezept-Ebene des Fusion-Cues wird geprüft.
- Ergebnis: Editor-Build `Result: Succeeded`; vollständige Automation `WS2.`
  **195/195 Success**; Python `Ran 434 tests ... OK (skipped=2)`;
  `check_download_size.py` grün; `git diff --check` sauber;
  `weapons.json`, `fusion_recipes.json` und `bosses.json` unverändert.
- Ein Sicht-Screenshot des HUD-Banners, der Abzeichen und des Welt-Cues wurde
  nicht erstellt; die Darstellung ist nur über Build, Logik und
  Automationspfade geprüft, nicht per Auge.

## Rangfolgepunkte

Die Punkte 1-3 sind umgesetzt. Die Punkte 4-6 folgten in eigenen Runden:

4. **Koop-Signale:** siehe `Docs/Koop-Signale-20261222.md`.
5. **Arena-Atmosphäre:** siehe `Docs/Arena-Atmosphaere-20261222.md`.
6. **Fortschritt sichtbar abschließen:** siehe `Docs/Rundenfortschritt-20261222.md`.

