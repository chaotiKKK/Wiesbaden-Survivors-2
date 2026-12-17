# Phasenmechaniken, Waffen-Feedback und Ein-Schirm-Shop – 1.1.29 (Windows)

Stand 15. Dezember 2026. Dieser Release baut auf der unveröffentlichten
Balance-Arbeit aus 1.1.28 auf.

## Was neu ist

- **Boss-Phasen als echte Arenazustände.** Jede der 24 Phasen in
  `Content/Data/bosses.json` hat jetzt `arenaState`, `arenaName` und `addAI`.
  Vier Zustände verändern den Kampf: `burn` (Bodenbrand, 1,7 Schaden/s),
  `pull` (Sog zur Bossmitte, 82/s), `slow` (Spieler 0,80×, Adds 1,12×) und
  `overdrive` (Boss-Cooldown 0,78×, Schüsse 1,14× schneller, 1,10× Schaden).
  Die Boss-Anzeige nennt Arenazustand und Regel.
- **Neue Gegner-KI für Beschwörungen.** Adds kämpfen als `flanker` (seitlich
  umgehen), `orbiter` (Kreis um den Spieler), `bomber` (Abstand halten und
  Druck aufbauen) oder `guardian` (Schadensaura, 0,78× im Radius 360).
- **Bodenwarnungen nur bei Bossen.** Mörser-Ringe und Zünder am Boden sind
  entfernt; nur Boss-Angriffe behalten ihre Warnflächen. Gegnerische
  Flugkörper bleiben sichtbar.
- **Waffen lesbar und kleiner.** Alle Waffen bekommen zur Laufzeit eine
  Material-Instanz aus `M_WS2Color` mit der Farbe aus `weapons.json`.
  Handwaffe 0,58×, Ringwaffe 0,50×. Die Giftblick-Waffe und die
  Klingen-Vordergrundkopie sind wieder sichtbar.
- **Jede Waffe mit eigenem Effekt und Sound.** 45 Waffen erhalten eine eigene
  FX-Palette (Farbe, Layer-Key, runde Akzente) und einen eigenen Cue. 28 neue
  Cues sind synthetisiert; `SoundFor` deckt alle Waffen ab.
- **Gegner zerplatzen.** Der Todeseffekt wirft 11–16 Shards, einen radialen
  Funkenkranz, mehr Plumes und größere Kern-/Ring-/Wellenflächen.
- **Weniger Level-ups in Welle 1.** Die XP-Kurve ist `55 + 25 × Level`
  (`NextLevelXp`). Eine volle Welle 1 mit etwa 80 XP ergibt höchstens ein
  Level-up; mehrere Karten nach Runde 1 entfallen.
- **Shop wie Brotato auf einem Schirm.** Angebote, Waffenplätze, Rezepte,
  Material, Reroll und „Fertig“ sind gleichzeitig sichtbar. Der alte
  Umschalter zwischen Angeboten und Waffenplätzen ist entfernt; die
  Fokus-Reihenfolge führt durch beide Bereiche.
- **Spawn-Vorankündigung.** Neue Gegner erscheinen 0,64 s vorher als kleines
  dunkles Feld mit fünf diagonalen Schraffurstreifen (Catch-up 0,45 s).
- **Dritte-Person-Kamera.** `V` schaltet zwischen Draufsicht und
  Third-Person-Pose hinter dem Spieler um; die Bindung ist in den
  Einstellungen sichtbar.
- **Meshy.ai.** Vorhandene Meshy-Assets werden weiter genutzt
  (fünf Fused-Waffen, Messer, Kettensäge, Starter-Meshes). Neue
  Meshy-Generierungen waren nicht möglich, weil `MESHY_API_KEY` in dieser
  Umgebung nicht gesetzt ist. Die Grenze ist bewusst dokumentiert.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/build_phase5.log`).
- Automation: 113 Tests, alle `Success`, 0 `Fail`
  (`Build/automation_full_1.1.29.log`).
- Python-Checker: `weapon_balance.py --check`, `check_wave_balance.py`,
  `check_progression.py`, `check_cpp_balance.py` und
  `test_melee_balance_data.py` bestanden. `check_doves_and_darts.py` meldete
  damals drei bekannte Dart-Look-Abweichungen (Körper plus kurzer Trail,
  gedimmter Trail, Wake-Erkennung); am 17.12.2026 wurden die Prüfungen auf den
  aktuellen Stand 1.1.36 nachgezogen, alle drei Werkzeugprüfungen laufen mit
  Exit 0.
- Release-Build und Paket: siehe Abschnitt „Pakete“ nach dem Lauf.

## Bekannte Grenzen

- Keine Sichtprüfung der neuen Shop-Ein-Schirm-Ansicht, der Waffenfarben und
  der Spawn-Schraffur in einem echten Fenster; geprüft sind Build, Automation
  und Datenpfade.
- Kein Test über zwei echte Netze und kein Android-Gerätetest in diesem Lauf.
- Meshy.ai: keine neuen Modelle ohne API-Key; nur vorhandene Assets.
- Die Balance-Arbeit bleibt berechnet und automatisiert geprüft, kein
  echter Spielspaß-Nachweis.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.29.zip` | 449615946 | `F981BEC00ED8755FEAD62C849D3DAB36D4B2F06D4FF506730FE7B298100521EE` |
| `WiesbadenSurvivors2-1.1.29-debug-symbols.zip` | 75395872 | `210709118984E6A29E10B3CA469BACDF81C315755CA0BC6205E229F51681CEB3` |
| `WiesbadenSurvivors2-1.1.29-engine-extras.zip` | 21828121 | `CB6E1DF7E52543F62C3FCE8DEF406E6CE0D62F302B6E215A049F6BAE8582EC7E` |
| `WiesbadenSurvivors2-1.1.29.sha256` | 319 | `B5FE36528AE90324031B565684F3AFF8BBCCFDBA17EBF751681F7487A5806364` |

Windows-Paket: `--verify` bestanden, 33 Dateien im Staging-Manifest
(`Build/package_verify_1.1.29.log`). Android wurde in diesem Lauf nicht neu
gebaut; die letzte Android-APK bleibt 1.1.28.
