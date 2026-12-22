# Fernkampf-Messung und Brandmauer-Banner – 19. Dezember 2026

Nachtrag 22.12.2026: Die hier dokumentierte `only_bulwark`-Niederlage in
Welle 5 ist ein historischer Stand vor der Wellenmuster-Endregel. Unter der
Endregel gewinnt `petra_only_bulwark` W20; den messbaren Bulwark-Effekt
belegt jetzt `Build/pattern_proof/final_matrix/EVIDENCE.txt` (siehe
`Docs/Remaining-Points-20261218.md`, Abschluss 22.12.2026).

Stand: Arbeitsbaum auf `HEAD 026c015` (1.1.49). Es wurde nichts committet oder
gepusht, fremde uncommittete Änderungen blieben unangetastet. Die
Fernkampf-Messung lief auf dem Editor-Build, der nach der
Brandmauer-Banner-Änderung gebaut wurde (`Result: Succeeded`).

## 1. Fernkampf-Messung

### Aufbau

Beide Proofs liefen headless auf der Arena `warmerdamm` mit Held `leonidas`:

- Basis: `L_Arena?autostart=1?arena=warmerdamm?hero=leonidas -game -nullrhi
  -unattended -nosound -nosplash -nop4 -ws2nofocuspause`
- Schützen-Proof: `-ws2shooterproof=1 -ws2shootertrace=1 -ws2quit=40`
- Deckungs-/Ziel-Proof: `-ws2enemycoverproof -ws2quit=25` (der Schalter ist ein
  Parameter ohne `=1`)
- Evidenz: `Build/ranged-measurement-20261219/shooter.{log,trace}` und
  `Build/ranged-measurement-20261219/cover_clean.{log,trace}`

### Schützen-Proof: 5/5 PASS

| Fall | Ergebnis | Gemessene Werte |
|---|---|---|
| `hold` | PASS | Stehen bleiben: 80 → 71 HP, 1 Treffer, 9 HP Schaden. Cue beginnt 0,7980 s, `due=1,3580 s`, Windup **0,5600 s**, erster Treffer 1,9184 s, Flug bis zum Treffer **0,56 s** (166,993 Einheiten bei 300 Einheiten/s), Bolzenradius 9. |
| `sidestep` | PASS | Ausweichen: 0 Treffer, 0 Schaden, 57 Einheiten Abstand beim Ausweichen, Bolzen fliegt 719,964 Einheiten und verfällt am Reichweitenende. |
| `intercept` | PASS | Deckung dazwischen: 0 Treffer, 0 Schaden; 2 cm dicke Wand stoppt den Bolzen nach 0,257 s bzw. 100,952 Einheiten. |
| `stun` | PASS | Betäubung: 0 Treffer, kein Bolzen; Warnung wird 6,2760 s abgebrochen, geplanter Schuss wäre 6,7880 s gewesen (0,512 s vorher). |
| `covered` | PASS | Spieler hinter Deckung: kein Cue, kein Bolzen, 0 Schaden. |

Abschluss: `SHOOTER PROOF SUMMARY cases=5 result=PASS`.

### Deckungs- und Ziel-Proof: 9/9 PASS

| Fall | Ergebnis | Gemessene Werte |
|---|---|---|
| `blocked` | PASS | Spitter-Bolzen an Wand: 0 HP Verlust, 1 Deckungsfunke, Flug 1,170 s. |
| `clear` | PASS | Spitter-Bolzen freie Bahn: 9 HP Verlust, Flug 0,420 s. |
| `special` | PASS | Mörser über Deckung: 15 HP Verlust, Flug 1,350 s. |
| `spitter_hold` | PASS | Stehen bleiben: 9 HP Verlust, Warnzeit 0,500 s. |
| `spitter_exit` | PASS | Cue verlassen: 0 HP Verlust, 1 Deckungsfunke, Warnzeit 0,500 s. |
| `spitter_cover` | PASS | Hinter Deckung: 0 HP Verlust, 1 Deckungsfunke. |
| `spitter_range` | PASS | außer Reichweite: 0 HP Verlust, keine Warnung. |
| `spitter_endpoint` | PASS | Schussende geprüft: 0 HP Verlust. |
| `mortar_exit` | PASS | Mörserzone verlassen: 0 HP Verlust, Warnzeit 0,340 s, Flug 1,350 s. |

Abschluss: `ENEMY COVER PROOF RESULT result=PASS` und
`ENEMY AIM PROOF RESULT result=PASS`.

### Kennzahlen und Bewertung

- **Trefferquote in den Szenarien:** In den 4 Soll-Treffer-Fällen (`hold`,
  `clear`, `special`/Mörser, `spitter_hold`) traf jeder Schuss (4/4 = 100 %).
  In den 10 Ausweich-, Deckungs-, Stun-, Reichweiten- und Endpunkt-Fällen
  traf keiner (0/10 = 0 %). Insgesamt: **14/14 Proof-Fälle PASS**.
- **Schaden pro Treffer:** 9 HP für Schützen- und Spitter-Bolzen, 15 HP für den
  Mörser (Basisschaden 6 bzw. 10, im Proof mit Faktor 1,5 skaliert).
- **DPS:** Schussintervall 1,9 s → **4,74 HP/s pro Bahn** (9 / 1,9). Pro Spieler
  sind höchstens 2 Bahnen gleichzeitig aktiv (`MaxLanesPerPlayer = 2`) →
  **9,47 HP/s** bei zwei Schützen. Gegen 80 HP braucht eine einzelne Bahn 9
  Treffer: erster Treffer nach 1,92 s, der neunte nach 17,1 s; mit zwei Bahnen
  rechnerisch rund 9,5 s, wenn man stehen bleibt.
- **Reaktionsfenster:** Schütze 0,56 s Warnung + 0,56 s Flug = **1,12 s** bis zum
  Treffer bei 210 Einheiten Abstand; Spitter 0,50 s + 0,42 s = **0,92 s**;
  Mörser 0,34 s + 1,35 s = **1,69 s**. Ausweichen (57 Einheiten Abstand),
  Deckung, Unterbrechen per Stun und Verlassen der Mörserzone verhindern den
  Schaden vollständig.
- **Reichweite und Sichtlinie:** Die Reichweiten sind endlich: 720 Einheiten für
  normale Bolzen (300 Einheiten/s × 2,4 s Lebenszeit), 700 für Burst-Gegner,
  820 für den Sentinel-Burst und 620 für den Mörser. Die `range`-Werte in
  `Content/Data/enemies.json` (400, 340, 999, 620, 560) sind keine
  Laufzeitgrenze; insbesondere `spinner` mit 999 bedeutet keine unendliche
  Reichweite. Normale Bolzen werden von Wänden gestoppt und Deckung verhindert
  das Zielen; der Mörser fliegt bewusst über Deckung, hat aber 1,69 s Vorwarnung
  und lässt sich durch Verlassen der Zone vermeiden.
- **Fazit:** Die Messung zeigt kein Ausweichfenster-, Deckungs-, Reichweiten-
  oder Durch-Wände-Problem. Ein Gameplay-Bug trat nicht auf; daher wurde in
  diesem Schritt **kein Gameplay-Code geändert**. Die vorhandenen Schutzregeln
  in `WS2EnemyShooter.cpp` und `WS2EnemyMortar.cpp` sind mit den Proofs belegt.

### Wellen-Balance und 20-Wellen-Kampagnenproof

- `python Tools/check_wave_balance.py` → Exit 0, **PASS** (Log:
  `Build/ranged-measurement-20261219/check_wave_balance.log`). Der Fernkampf-
  Anteil ist gegenüber 1.1.28 mindestens halbiert und in jeder Welle mindestens
  20 % niedriger; Nahkampf bleibt in jeder Welle die Mehrheit.
- Ältere Referenzmessung `Build/playtest_horde_20261217/final_v1133/` (17.12.,
  vor den Boss-Fähigkeiten): **2/2 Siege** über 20 Wellen (Bollwerk/ranged:
  Sieg W20, 3367 Kills; Petra/melee: Sieg W20, 4331 Kills). Fernkampf-Anteil im
  Roster: 4 von 5730 Spawns = 0,070 %, maximale Wellenquote 0,42 % (W7).
- Frische Kampagnenläufe auf aktuellem Stand (19.12., gleiche Seeds/Strategien,
  Logs in `Build/ranged-measurement-20261219/campaign/`): **0/2 Siege**, beide
  **Defeat in Welle 5** gegen den Boss `bergbahn` (Bollwerk: 270 Kills, Level 6,
  Phase 2 bei 199,133 s, Phase 3 bei 245,300 s; Petra: 155 Kills, Level 5,
  Phase 2 bei 150,017 s). Ein sequenzieller Wiederholungslauf von Bollwerk
  (`confirm_r.trace`) lieferte identische Werte (Defeat W5, Phase 2 bei
  199,133 s, Phase 3 bei 245,300 s), also kein Effekt paralleler Prozesse.

### Isolierter Vergleichslauf: Boss-Fähigkeiten statt Fernkampf

Für den Vergleich wurden nur die `ability`-Felder der drei `bergbahn`-Phasen in
`Content/Data/bosses.json` temporär geändert (Helfer
`Build/ranged-measurement-20261219/set_bergbahn_ability.py`); andere Bosse,
Gegner, Waffen und Spielmechanik blieben unverändert. `WS2Data` liest die JSON
zur Laufzeit, ein Rebuild war nicht nötig. Das Original-Backup liegt unter
`Build/ranged-measurement-20261219/bosses.json.orig` (SHA-256
`4a92e487e8a6459dfc179d076e337b162743742e76b49a9d40679b66e8c8a8c4`);
danach wurde `Content/Data/bosses.json` wiederhergestellt
(`git diff --exit-code -- Content/Data/bosses.json` = 0). Die temporären
`Saved_ws2ablate_*`-Ordner wurden gelöscht. Rohdaten:
`Build/ranged-measurement-20261219/ablation/*.trace`, Auswertung:
`ablation/summary.txt` und `ablation/summary.json`. Gleiche Seeds/Strategien
wie im Basis-Proof (`r` = Bollwerk/ranged Seed 81201, `s` = Petra/melee Seed
2026). `both_off` = `bulwark`/`mend` aus, `blink` an; `all_off` = alle drei
Bergbahn-Fähigkeiten aus.

| Lauf | Fähigkeiten P1/P2/P3 | Ergebnis | Phasen 2/3 (s) | Kills / Level / Material | Welle-5-Schaden | Tod |
|---|---|---|---|---|---|---|
| `base_r` | bulwark / mend / blink | **Defeat W5** | 199,133 / 245,300 | 270 / 6 / 282 | 249,560: Projektil 244,509 (97,98 %), Kontakt 4,897, Gift 0,153 | Cablewhip (9 Strahlen in einem Frame) |
| `no_blink_r` | bulwark / mend / none | **Victory W20** | 199,133 / 245,300 | 4126 / 25 / 4075; HP 408,20, 1109,000 s | 96,623: Waterjet 91,837, Kontakt 4,786; Projektil in Phase 3 = 0 | – |
| `both_off_r` | none / none / blink | **Defeat W5** | 160,950 / 185,817 | 217 / 6 / 210 | 168,389: Projektil 164,913 (97,94 %) = Cablewhip 113,893 + Bomber 51,020; Kontakt 3,476 | Cablewhip |
| `all_off_r` | none / none / none | **Victory W20** | 160,950 / 185,817 | 3676 / 23 / 3534; HP 384,20, 1070,350 s | 2,438: nur Kontakt; Projektil 0 | – |
| `base_s` | bulwark / mend / blink | **Defeat W5** | 150,017 / – | 155 / 5 / 164 | 117,607: Nahkampf 115,764 (98,43 %), Kontakt 1,844 (1,57 %), Projektil 0 | Weber · Kontakt |
| `no_blink_s` | bulwark / mend / none | **Defeat W5** | 150,017 / – | 155 / 5 / 164 | 117,607 (identisch zu `base_s`), Projektil 0 | Weber · Kontakt |
| `only_bulwark_s` | bulwark / none / none | **Defeat W5** | 150,017 / – | 155 / 5 / 164 | 117,607 (identisch zu `base_s`), Projektil 0 | Weber · Kontakt |
| `only_mend_s` | none / mend / none | **Victory W20** | 140,917 / 151,150 | 3654 / 23 / 3949; HP 289,38, 1115,183 s | 23,225: Nahkampf 21,514, Kontakt 1,712; Projektil 0 | – |
| `both_off_s` | none / none / blink | **Defeat W5** | 140,917 / 151,150 | 182 / 5 / 208 | 114,585: Projektil 91,033 (79,45 %) = Cablewhip 69,293 + Bomber 21,739; Nahkampf 21,514, Kontakt 2,039 | Weber · Kontakt (0,05) |
| `all_off_s` | none / none / none | **Victory W20** | 140,917 / 151,150 | 3387 / 21 / 3327; HP 277,38, 1078,983 s | 30,032: Nahkampf 28,685, Kontakt 1,348; Projektil 0 | – |

**Bollwerk: `blink` in Phase 3 ist allein ursächlich.** `base_r` und
`no_blink_r` haben dieselben Phasenzeiten (199,133 s / 245,300 s); der einzige
Unterschied ist `blink` aus in Phase 3. Trotz `bulwark` (9 Casts) und `mend`
(5 Casts) gewinnt `no_blink_r` W20 mit 4126 Kills; `both_off_r` (nur `blink`,
4 Casts) verliert erneut in Phase 3; `all_off_r` gewinnt. Im Basislauf castet
der Boss `blink` dreimal (248,733 s, 253,900 s, 259,583 s). Der dritte Sprung
geht von `(230,1, 184,0)` nach `(122,0, 122,0)` und legt nur 124,6 statt 340
Einheiten zurück, weil das Ziel in der Arena-Ecke geclampt wird
(`Arena->ResolveCircle` in `WS2BossAttacks.cpp`). Im selben Frame löst
`cablewhip` (`ringGap`: 10 Schüsse minus eine Lücke = 9 Strahlen) vom Ursprung
`(230,1, 184,0)` auf. Alle 9 Strahlen treffen in einem Frame
(8 × 10,84184 + 2,79996 = **89,61 Schaden**, HP 89,61 → 0) – trotz
`BOSS WARN START ... lead=0,680 s`, weil die Ringstrahlen direkt am Spieler
entstehen. Tod bei 259,583 s durch `Gegner · Projektil` (Cablewhip), nicht
durch einen regulären Fernkämpfer.

**Petra: `bulwark` in Phase 1 ist allein ursächlich.** `base_s`,
`no_blink_s` und `only_bulwark_s` sind praktisch identisch (Defeat W5, 155
Kills, Level 5, Material 164, Phase 2 bei 150,017 s, 117,607 Schaden, 0
Projektil, 0 Blink-Casts, 0 Mend-Casts). `only_mend_s` gewinnt W20 (3654
Kills, Phase 2 bei 140,917 s, 23,225 Welle-5-Schaden, 0 Projektil);
`all_off_s` gewinnt ebenfalls. `bulwark` gibt in Phase 1 Startschild 408
(16 % von 2550) und drei Pulse von je 153 (128,417 s, 136,417 s, 144,517 s;
Cap 714 = 28 %); alle drei Schilde brechen (561 + 153 + 153 = **867
absorbierter Schild**). Dadurch dauert Phase 1 26,584 s statt 17,484 s
(**+9,1 s**). In dieser Zeit nimmt Petra 15 Nahkampftreffer (115,764) statt 3
(21,514, `only_mend_s`); bei Phasenwechsel hat sie 9,04 HP, ein weiterer
Nahkampftreffer (7,17) lässt 1,87 HP, danach tötet Weber-Kontakt (0,03).
`both_off_s` (nur `blink`) verliert ebenfalls in Phase 3 (182 Kills, 91,033
Projektil = 79,45 %, Tod Weber-Kontakt), aber `blink` kommt im Basislauf nie
zum Einsatz; `only_mend_s` belegt, dass `mend` allein harmlos ist.

**Bewertung:** Die Niederlagen kommen aus den nach der 17.12.-Referenz
eingebauten Bergbahn-Fähigkeiten `blink` (Bollwerk) und `bulwark` (Petra), nicht
aus `mend`; `mend` allein gewinnt. Mit `blink` und `bulwark` aus gewinnen beide
Läufe W20 (2/2). Kein regulärer Fernkampf-Gegner und keine
Fernkampf-Spielmechanik ist ursächlich. Daher wurde **kein Boss- und kein
Fernkampf-Gameplay-Code geändert**; die Boss-Lücke ist unten präzisiert.

### Fernkampf-Anteil, Wände und Ausweichfenster in Welle 5

- **Roster Welle 5 (identisch in allen Läufen):** `COMBAT ROSTER wave=5
  total=56 melee=55 ranged=0 support=1` (exploder:1, flyer:2, runner:16,
  swarm:21, tank:3, walker:12, weaver:1). Es gibt **keinen regulären
  Fernkampf-Gegner** (kein Shooter, Spitter, Mörser, Sentinel); daraus folgen
  0 Treffer, 0 Schaden und 0 Tode durch reguläre Fernkampf-Gegner.
- **Boss-Bomber (Phase 3):** Die einzigen Projektil-Adds sind die vom Boss
  beschworenen `bomber` (`source=bossadd bossAddAI=bomber`, `summon: bomber`
  war bereits in der Basis-JSON). Sie schießen über den Schützenpfad mit
  `Shot.bBlockedByCover = Cue.bSpitter || bBomber`
  (`WS2EnemyShooter.cpp:140`), also Deckung/Wand-blockiert, und mit 0,56 s
  Windup (Trace `SHOOTER START begun=259.400 fire=259.960`). Treffer:
  `base_r` 3 × 10,204 = **30,612** (12,27 % der 249,560; 12,52 % des
  Projektilschadens), `base_s` **0** (Phase 3 nicht erreicht); `both_off_r`
  5 × 10,204 = 51,020 (30,30 %), `both_off_s` 2 × 10,870 = 21,739 (18,97 %).
  Kein Bomber-Treffer war tödlich.
- **Boss-Projektile im Basislauf:** `base_r`: Waterjet 12 × 7,653 = 91,837
  (36,80 %) + Cablewhip 11 × 10,842 + 2,80 (Resttreffer) = 122,060 (48,91 %)
  = **213,897 (85,71 %)**; Kontakt 4,897 (1,96 %), Gift 0,153 (0,06 %).
  `base_s`: **0 Projektil**, Nahkampf 115,764 (98,43 %) + Kontakt 1,844
  (1,57 %). `both_off_r`: Cablewhip 113,893 + Bomber 51,020; `both_off_s`:
  Cablewhip 69,293 + Bomber 21,739. Die Zuordnung nutzt die eindeutigen
  Schadenswerte und die Zeitnähe zu `BOSS WARN RESOLVE` bzw. `SHOOTER
  START/RELEASE`, weil `PLAYER DAMAGE` keine Quelle nennt; `DEATH COACH`
  markiert jeden Projekthit als `Gegner · Projektil` (der Tipp „Fernkämpfer
  zuerst ausschalten“ ist nur generischer Text und kein Beleg für einen
  Fernkämpfer).
- **Wände:** Reguläre Bolzen/Spitter-Bolzen und Bomber-Bolzen laufen über
  `AdvanceGroundEnemyShot`/`WS2ProjectileCover::FirstContact` und werden von
  Deckung gestoppt (Proofs: `intercept` 0 Schaden, `blocked` 0 HP,
  `spitter_cover` 0 HP). In den Welle-5-Läufen gibt es keinen
  Wand-Durchschlag durch reguläre Fernkämpfer und keinen solchen Treffer.
  Boss-Muster (`waterjet`, `cablewhip`) nutzen den nicht Deckung-geprüften
  `EnemyProjectiles`-Pfad und sind als Telegrafie-Attacken ausgelegt; im
  tödlichen Cablewhip-Fall entstehen die Strahlen direkt am Spieler, ein
  Wandproblem ist das nicht.
- **Ausweichfenster:** Die regulären Fernkampf-Proofs bleiben 14/14 PASS
  (Windup 0,56 s / 0,50 s / 0,34 s, Flug 0,56 s / 0,42 s / 1,35 s); Bomber
  haben 0,56 s Windup. Der einzige Treffer ohne nutzbares Fenster ist der
  Cablewhip-Ring nach `blink` (9/9 Strahlen in einem Frame, 89,61 Schaden).
  `base_s` erleidet überhaupt keinen Projektil-Treffer. Ein Sichtlinien-,
  Reichweiten-, Windup- oder DPS-Fehler der Fernkampf-Gegner ist damit nicht
  belegt; die Fernkampf-Proofs und `check_wave_balance.py` bleiben PASS.

## 2. Brandmauer-Banner

- `WS2BrandmauerScreen.h/.cpp`: `FUpdateActions` hat jetzt `ActionLabel`
  (`TAttribute<FText>`), das Slate-Widget bindet sie an den Knopf. Der statische
  Text `UPDATE ÖFFNEN` ist entfernt; nur ein leeres Label fällt darauf zurück.
  `AUSBLENDEN` und `WAHLBERICHT ÖFFNEN` wurden auf `FText` umgestellt.
- `WS2PlayerController.cpp` (`ShowBrandmauer`): setzt `ActionLabel` additiv aus
  `UWS2UpdateService::GetActionLabel()`, analog zum Titelmenü. Der fremde
  LowVision-Diff in dieser Datei bleibt unverändert.
- Zustand vor dem Tippen auf Android: `UpdateBannerLabel()` liefert
  `GetDownloadLabel()` → `Version <x> ist verfügbar · <n> MB · Download über
  WLAN empfohlen.`; der Knopf zeigt `HERUNTERLADEN`. Weitere Zustände:
  `WIRD GELADEN …`, `ERNEUT VERSUCHEN`, `UPDATE INSTALLIEREN`, `UPDATE ÖFFNEN`.
- Test: `Tools/test_android_update_install.py`,
  `test_brandmauer_banner_uses_the_dynamic_action_label` prüft die Verdrahtung
  und dass der feste Knopftext nicht mehr vorkommt.
- Eine gerenderte Sichtprüfung des Brandmauer-Banners wurde nicht durchgeführt
  (kein Android-Gerät und keine UI-Sichtprüfung in diesem Lauf); belegt sind
  Quelltextvertrag, Editor-Build und Automation.

## 3. Checks

| Prüfung | Ergebnis |
|---|---|
| Editor-Build (`WiesbadenSurvivors2Editor Win64 Development`) | **Succeeded** (`Build/ranged-measurement-20261219/build_editor.log`) |
| Automation `WS2.Update` | **10/10 Success, 0 Fail**, inkl. `AndroidConsent`; `Automation Test Queue Empty 10 tests performed` (`automation_update.log`) |
| Python-Gate (`test_release_flow`, `test_android_download_qr`, `test_android_update_install`, `test_download_size`, `test_update_delta`) | **OK**, 131 Tests, 1 Skip (`python_gate.log`) |
| `python Tools/check_release_workflow.py` | **RELEASE_WORKFLOW_PREFLIGHT_OK** (`check_release_workflow.log`) |
| `python Tools/check_wave_balance.py` | Exit 0, **PASS** (`check_wave_balance.log`) |
| `git diff --check` | Exit 0, nur CRLF-Hinweise fremder Dateien, keine Whitespace-Fehler (`git_diff_check.log`) |

## 4. Offen

- **Android-Geräteabnahme:** kein Telefon verbunden (`adb` ohne Gerät); echte
  APK-Installation, In-App-Update, WLAN-Hinweis und Touch-Banner nicht am Gerät
  geprüft. Die Brandmauer-Banner-Sichtprüfung steht ebenfalls aus.
- **Android-Cook/Downloadgröße:** weiterhin kein vollständiger Android-Cook auf
  diesem Rechner (9,1 GB frei auf `D:`, 6,4 GB auf `C:`); 323-MB-Paket bleibt.
- **Keystore-Backup außerhalb des Rechners:** braucht die Passphrase des
  Nutzers; der Keystore blieb unangetastet.
- **Boss-Balance Welle 5 (offene Lücke, kein Fernkampf):** Die 20-Wellen-Proofs
  enden 0/2 in Welle 5 gegen `bergbahn`, obwohl die 17.12.-Referenz 2/2 gewann.
  Der isolierte Vergleichslauf belegt als Ursache die Boss-Fähigkeiten:
  - **`blink` (Phase 3, Bollwerk):** `BlinkDistance(2) = 340`, Cooldown 6 s ×
    0,86 = 5,16 s, `BlinkFireDelay = 0,55 s`. Bei Bollwerk landet der dritte
    Sprung durch `Arena->ResolveCircle` in der Ecke `(122,122)` (nur 124,6
    statt 340 bewegt); der anschließende `cablewhip`-Ring (`ringGap`, 9
    Strahlen, je 10,842 Schaden bei Bollwerk) trifft 9/9 in einem Frame =
    89,61 Schaden und tötet aus 89,61 HP. `no_blink_r` gewinnt W20 (4126
    Kills), `both_off_r` verliert erneut; `blink` ist für Bollwerk allein
    ausreichend und notwendig.
  - **`bulwark` (Phase 1, Petra):** Startschild 408 + 3 Pulse × 153 (Cap 714),
    insgesamt 867 absorbierter Schild; Phase 1 dauert +9,1 s (26,584 statt
    17,484 s), Petra nimmt 15 statt 3 Nahkampftreffer und stirbt bei
    Phasenwechsel mit 9,04 → 1,87 → 0 HP an Weber-Kontakt (0 Projektil).
    `only_bulwark_s` verliert identisch; `only_mend_s` und `all_off_s` gewinnen
    W20.
  - **`mend`:** allein harmlos (`only_mend_s` Sieg W20, 1 Cast mit +56,1 HP);
    `no_blink_r` gewinnt mit `bulwark`+`mend`.
  - **Konsequenz:** Kein Boss- oder Fernkampf-Code geändert; ein Fix gehört in
    die Boss-Balance (z. B. Blink-Ziel nach Clamp auf Abstand zum Spieler
    prüfen bzw. Cablewhip-Ring nicht auf der Spielerposition auflösen;
    `bulwark`-Schild/Phasenzeit für Petra prüfen). Messzahlen und Matrix stehen
    oben; die temporäre JSON-Änderung ist vollständig zurückgesetzt.

## 5. Nachtrag 20. Dezember 2026: Boss-Lücke in Welle 5 behoben

Die in Abschnitt 4 beschriebene Lücke ist umgesetzt und neu gemessen; Details,
Dateien und Prüfprotokolle stehen in
[Boss-Balance 20. Dezember 2026](Boss-Balance-20261220.md).

- **`Content/Data/bosses.json`:** `bergbahn` startet Phase 1 mit `rally` statt
  `bulwark` (Phasen: `rally` / `mend` / `blink`). Die globalen
  `bulwark`-Werte blieben unverändert.
- **`blink`:** bis zu zwölf Landekandidaten mit Mindestabstand
  `max(120, 0,75 × BlinkDistance)` zum Spieler; ohne sicheren Punkt wird der
  Sprung ausgelassen und nach 1,5 s erneut versucht.
- **Boss-Salven:** Boss-Mustersschüsse tragen `bBossVolley` und treffen einen
  Spieler nur einmal pro 0,22 s (`BossVolleyHitGuard`), damit ein Ring nicht
  mehr mit neun Strahlen im selben Frame addiert.
- **Neue Proofs (sauber, je ein Lauf pro Trace, Logs unter
  `Build/boss-balance-20261220/`):** Bollwerk/ranged Seed 81201 **Victory W20**
  (3979 Kills, Level 24, 399,12 HP, 1082,683 s; Bergbahn Phase 2/3 bei
  168,450 / 223,817 s) und Petra/melee Seed 2026 **Victory W20** (3438 Kills,
  Level 21, 277,38 HP, 1079,000 s; Phase 2/3 bei 140,283 / 149,617 s) =
  **2/2 Siege**. 17 Blink-Sprünge, keiner ausgelassen, kürzeste Landung
  284,1 Einheiten.
- **Tests:** Editor-Build Succeeded; Automation `Automation RunTests WS2`
  177/177 Success; `check_cpp_balance.py` balanced, `check_wave_balance.py`
  und `check_progression.py` Exit 0.
- **Offen:** manuelle Spielprüfung, Android-Geräteabnahme (Telefon weiterhin
  getrennt) und die übrigen geräteabhängigen Punkte.
