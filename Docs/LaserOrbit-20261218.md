# Laserzirkel: Trefferfläche an die sichtbaren Bögen angleichen (18. Dezember 2026)

Der Laserzirkel zeigt jetzt wieder die zwei rotierenden Schnittbögen aus seiner
Beschreibung, und nur diese beiden Bögen verursachen Schaden. Der Server
berechnet Treffer und Darstellung aus derselben Geometrie; die frühere volle
Kreisfläche ist für den Laserzirkel abgelöst. Andere Auren, Getränkekisten und
alle übrigen Waffen bleiben unverändert.

## Änderung

- `WS2WeaponVisualProfile.h`: gemeinsame Geometrie für Darstellung und Schaden:
  2 Bögen, je 43° Spannweite, 180° versetzt, 480°/s Kopfdrehung. Enthält den
  Instant-Test `IsOnLaserOrbitArc`, die geschlossene Trefferfunktion
  `LaserOrbitSweepFraction` und `LaserOrbitArcSweepFraction` (Körperradius
  wird als Winkeltoleranz berücksichtigt).
- `WS2WeaponComponent.cpp`: Nur `laserzirkel` nutzt den neuen Pfad
  `SustainLaserOrbit`. Schaden pro Prüfung ist
  `Damage * CheckInterval / AttackInterval` mit
  `CheckInterval = max(0,04 s, AttackInterval / 16)`. Auf einem Bogen bleibt
  die DPS damit genau so hoch wie bei der alten Kreisfläche, außerhalb der
  Bögen entsteht kein Schaden (fester Gegner: etwa ein Viertel bis ein Drittel
  der Zeit auf einem Bogen).
- `WS2Crowd.h`/`WS2Crowd.cpp`: `FLaserOrbitState` je Besitzer (max. 8),
  `SustainLaserOrbit` (sofortiger Anteil + Besitzer-FX), `ApplyLaserOrbitCheck`
  (Sweep über das Zeitfenster seit der letzten Prüfung, gekappt auf
  `max(0,4 s, 10 * Intervall)`, damit ein Ruckler weder Treffer verliert noch
  unbegrenzt Schaden nachholt), `StepLaserOrbitCheck` für Tests mit fester
  Zeit, `PruneLaserOrbitStates` und `RemoveLaserOrbitFx`. Der Tick prüft jeden
  Besitzer an seiner lebenden Position mit der Server-Uhr, die auch der
  Renderer nutzt. Besitzer-Zuordnung (getrennter Schütze bleibt für Welle,
  Brand-Ursprung und Lebensraub zuständig), Lifesteal auf Folgeschnitte,
  Aufräumen bei `RemovePlayer`, `ClearAll` und bei totem/abgelaufenem Besitzer.
- `WS2WeaponEffects.cpp`: Darstellung der zwei Bögen aus derselben Geometrie;
  der eigene Effekt wird je Pawn einmal gehalten, auf die lebende
  Besitzerposition zentriert und bei totem/fehlendem Besitzer nicht gezeichnet.
  Eigene Orbit-Effekte werden nicht aus dem Effektbudget geworfen. Im
  Netz-Snapshot (`WS2Crowd.cpp`) werden sie wie gehaltene Wasserstrahlen
  bevorzugt mitgesendet, damit Koop-Clients sie sehen.
- `WS2WeaponVisualTypes.h`: `LaserOrbitOwner` am `FWS2WeaponFx`.
- `WS2WeaponVisualProfile.cpp`: Lebensdauer eines gehaltenen Orbit-Effekts aus
  dem Auffrischfenster (`Aperture`).
- `WS2Crowd.cpp`: Proof-Zähler und Trace `-ws2laserproof` (nur mit diesem
  Schalter aktiv): `laser_checks`, `laser_arc_hits`,
  `laser_ring_enemy_checks`, `laser_ring_noarc_checks`, `laser_sparks`,
  `laser_feedback`, `laser_damage_dealt` sowie `LASER PROOF ARC-HIT` und
  `LASER PROOF RING-NOARC`.

## Tests

- Neu: `WS2LaserOrbitDamageTest.cpp` (`WS2.Combat.LaserOrbit.ArcDamage`) prüft
  Geometrie in mehreren Phasen inklusive Umlauf, Radiusband und Körperradius,
  zwei Besitzer mit getrenntem Schützen und Waffenherkunft,
  Besitzerbewegung, toten Besitzer, Aufräumen, FX pro Besitzer,
  Sweep-Treffer, Lifesteal nur für den Schützen, Schrittweiten-Unabhängigkeit
  und die Ruckler-Kappung.
- Angepasst: `WS2WaveCombatReportFireTest.cpp` (`WS2.Combat.WaveReport.FirePaths`)
  platziert das Laserzirkel-Ziel auf die Bogenmitte zum aktuellen Zeitpunkt
  und prüft weiter die Buchung unter `laserzirkel` und den Brand-Ursprung.

## Belege

- **Editor-Build** (`Build/release_editor_laser.log`): `Result: Succeeded`,
  `RELEASE_BUILD_OK`.
- **Automation** (`Docs/evidence/laserorbit-20261218/automation_tests.txt`):
  `Automation RunTests WS2.` mit 125 Tests, alle `Success`, 0 `Fail`; darunter
  `WS2.Combat.LaserOrbit.ArcDamage` und `WS2.Combat.WaveReport.FirePaths`.
- **Headless-Proof** (`Docs/evidence/laserorbit-20261218/laser_proof_trace.txt`):
  Editor `-game -nullrhi` mit Kampagnen-Proof, Waffe `laserzirkel` Tier 1,
  festem 60-Hz-Schritt, einer Welle und `-ws2laserproof`. Exit 0; Trace:
  `CAMPAIGN PROOF LOADOUT weapon=laserzirkel tier=1`,
  `CAMPAIGN PROOF COMPLETE wave=1 hp=112.46 time=20.050`, sowie
  `WEAPON STATS stage=COMPLETE ... laser_checks=380 laser_arc_hits=203
  laser_ring_enemy_checks=505 laser_ring_noarc_checks=302 laser_sparks=199
  laser_feedback=203 laser_damage_dealt=56.6`. Das heißt: 505 Gegner lagen im
  Ringband, 302 davon außerhalb der sichtbaren Bögen und erhielten keinen
  Schaden; 203 Bogen-Treffer buchten Schaden.

## Grenzen

Kein Lauf auf Android-Gerät oder Emulator für diese Änderung und kein
LAN-Koop-Lauf mit zwei Laserzirkel-Besitzern; die Zwei-Besitzer-Logik und die
Aufnahme in den Netz-Snapshot sind durch den Automationstest und den Code
belegt, nicht durch einen echten Netzwerk-Lauf. Die zwei Bögen wurden nicht
per Screenshot in der laufenden Darstellung geprüft; Proof und Tests decken
Geometrie, Schaden und Effektaufnahme ab. Veröffentlichte Version 1.1.43, Tag
`v1.1.43`, `Dist/Release-1.1.43` und die Pakete bleiben unverändert.
