# Belege: Bossphasen-Fähigkeiten (18. Dezember 2026)

Stand: Umsetzung von Punkt 4 aus `Docs/Remaining-Points-20261218.md`
(Bossphasen-Fähigkeiten zusätzlich zu Arena-Ereignissen, Wellenmustern und
Elite-Affixen). Keine Änderung an Tag `v1.1.43`, `Dist/Release-1.1.43` oder
veröffentlichten Paketen; keine neuen Binär-Assets.

## Umsetzung

- `Content/Data/bosses.json`: alle 24 Bossphasen (8 Bosse × 3) mit
  `ability`; pro Boss 3 unterschiedliche Fähigkeiten, alle 4 Mechaniken
  vertreten (`bulwark`, `mend`, `blink`, `rally`).
- `Source/WS2Core/Public/WS2BossAbilities.h`: Parsing, Schlüssel,
  Anzeigename und Tuning (Cooldown, Startdelay, Schildanteile, Mend-Anteil,
  Blink-Distanz, Rally-Radius/Dauer/Tempo).
- `Source/WS2Core/Public/WS2Data.h`/`Private/WS2Data.cpp`:
  `FBossPhase::Ability` und JSON-Parsing.
- `Source/WS2Gameplay/Public/WS2Crowd.h`/`Private/WS2Crowd.cpp`:
  `BossAbilityTimer`, `HasteTime`, `HasteMul`, `FBossRuntime::PhaseAbilities`
  und `AbilityCasts`; HUD-Aufgabe mit Fähigkeitsname; Haste-Timer und
  Schrittmultiplikator in der Bewegung.
- `Source/WS2Gameplay/Private/WS2BossAttacks.cpp`: Phasenstart setzt
  Schild/Timer, Fähigkeiten nur im Boss-Leerlauf, Stun pausiert, Traces
  `BOSS PHASE ... ability=...` und `BOSS ABILITY ...`.
- `Source/WS2Gameplay/Private/WS2GameMode.cpp`: Boss-Ergebnis-JSON additiv um
  `abilities` und `abilityCasts`.
- `Source/WS2Gameplay/Private/WS2BossPhaseAbilitiesTest.cpp`: Automation
  `WS2.Combat.Boss.PhaseAbilities`.

## Geprüft

- `editor_build.log`:
  `python Tools/release_build.py --version 1.1.43 --step editor --ue-root D:/Epic-Unreal/UE_5.9`
  → `PASS  editor (exit 0, 1 attempt(s), waited 0s)`, `RELEASE_BUILD_OK`,
  Exit 0.
- `automation_focused.log` / `automation_focused_keylines.log`:
  `Automation RunTests WS2.Combat.Boss+WS2.Wave.ArenaEvents` → 7
  `Result={Success}`, 0 `Result={Fail}`, Exit 0: `WS2.Combat.Boss.AddAI`,
  `WS2.Combat.Boss.ArenaStates`, `WS2.Combat.Boss.GuardianAura`,
  `WS2.Combat.Boss.PartyDamage`, `WS2.Combat.Boss.PhaseAbilities`,
  `WS2.Combat.BossEliteEdge`, `WS2.Wave.ArenaEvents`.
  Trace-Beispiele aus `WS2.Combat.Boss.PhaseAbilities`:
  - `BOSS SPAWN id=kurhaus ... ability=bulwark`
  - `BOSS PHASE id=kurhaus ... phase=2 ... ability=rally`
  - `BOSS PHASE id=kurhaus ... phase=3 ... ability=blink`
  - `BOSS ABILITY boss=kurhaus phase=1 ability=bulwark name=SCHILDWALL ... shield=708.0 gained=204.0 maxShield=952.0`
  - `BOSS ABILITY boss=nerobahn phase=2 ability=mend name=REGENERATION ... amount=125.4 radius=340 bossGain=125.4 cue=1`
  - `BOSS ABILITY boss=nerobahn phase=1 ability=blink name=PHASENSPRUNG ... moved=410.4`
  - `BOSS ABILITY boss=kurhaus phase=2 ability=rally name=SCHLACHTRUF ... radius=580 duration=4.00 mult=1.26 affected=1`
- `automation_all.log` / `automation_all_keylines.log`:
  `Automation RunTests WS2` → **155 `Result={Success}`**, 0
  `Result={Fail}`, Exit 0.
- `python_tests.log`: `python -m unittest discover -s Tools -p "test_*.py"`
  → `Ran 274 tests ... OK (skipped=1)`, Exit 0.
- `weapon_balance.log`: `python Tools/weapon_balance.py --check` →
  `PASS 48 weapons, 240 tiers`, Exit 0.
- `docs_check.log`: `python Tools/package_windows_release.py --version 1.1.43 --check-docs`
  → `DOC_ARTIFACTS_OK`, Exit 0.
- `diff_check.log`: `git diff --check` → Exit 0 (nur CRLF-Hinweise).

## Grenzen

- Keine neuen 3D-Modelle oder eigenen Schild-VFX; Schildwall nutzt das
  vorhandene Block-Schadensfeedback und die HUD-Aufgabe (`· SCHILDWALL`).
- Keine Sichtprüfung der HUD-/Toast-Anzeige und keine Live-Mehrspieler-
  Sichtprüfung der neuen Fähigkeiten; belegt durch Automation und Traces.
- Fähigkeiten laufen nur auf der Autorität; es gibt keine neuen
  Replikationsfelder (HUD-Aufgabe wird weiterhin über den vorhandenen
  `BossTask`-Pfad übertragen).
- Kein neuer Headless-Screenshot-Proof; die bestehenden Headless-Proofs
  wurden für diese Änderung nicht erneut ausgeführt.

## Abschluss 18.12.2026: sichtbares HUD und Schildfeedback

Die hier beschriebene Grenze (keine Sichtprüfung von Toast/HUD, kein eigenes
Schild-VFX) ist geschlossen: Boss-Fähigkeitsfelder und Schildzustand werden
repliziert, Bosskarte und Toast zeigen Name/Wirkung/Schild-Prozent, und der
Schild nutzt die vorhandenen Effektstile als Ring mit Puls und Bruch-Sparks
(keine neuen 3D-Modelle). Proof `-ws2proof=bossability` ACTIVE/PULSE/END PASS
und Automation `WS2.Combat.Boss.AbilityPresentation`; Belege:
[Docs/evidence/remaining-points-closure-20261218/INDEX.md](../remaining-points-closure-20261218/INDEX.md).
