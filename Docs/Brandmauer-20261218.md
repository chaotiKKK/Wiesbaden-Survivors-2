# Brandmauer-Mod: Waffen, Stufen und Darstellung (18. Dezember 2026)

Punkt 9 der Verbesserungsliste ist umgesetzt und belegt. Beide
Brandmauer-Startwaffen haben fünf Stufen, sind im Laden und HUD angebunden,
spielen ihre eigenen Audio-Cues, nutzen vorhandene Meshes/Texturen mit
Farbkennzeichnung und sind mit Automation, Headless-Proof, Mündungs-Proof,
HUD-Screenshot-Proof und Android-ARM64-Paket geprüft. Die HUD-Fallback-Icons
und Tints wurden dafür im gerenderten Editor-Spiel für beide Mod-Helden per
Screenshot gesichtet. Der frühere Blocker „braucht
Modelle/Icons/Audio“ war kein fehlendes Pflicht-Asset: Das Ordnungsgewehr hat
ein eigenes Mesh und beide Waffen eigene synthetische Cues; für die Icons gibt
es im Projekt den vorhandenen Starter-Textur-Fallback mit Katalogfarbe. Neue Binär-Assets wurden nicht angelegt.

> Hinweis: Mit den drei weiteren heldengebundenen Zweitwaffen vom
> 18. Dezember 2026 umfasst der Katalog inzwischen 48 Waffen/240 Tiers und der
> Mündungs-Proof 65 Aufnahmen (siehe
> [HeroWeapons-20261218.md](HeroWeapons-20261218.md)). Die Zahlen in diesem
> Dokument belegen den Brandmauer-Lauf mit 45 Waffen/225 Tiers/62 Aufnahmen.

## Datendefinition und Balance

- `Content/Data/weapons.json` (5 Tiers, 0..4, bereits seit 1.1.36):
  - `brandmauer_schildstoss` (`requiredHero=brandmauer_afd`, `melee`,
    `meleeRange=145`, Farbe `#0489DB`): Preise 18/36/74/150/300, Schaden
    13,99/22,39/23,40/37,75/47,19, `arc` 1,5/1,6/1,7/1,8/1,8 rad, `stun`
    0,5/0,6/0,7/0,8/0,8 s, `knock` 240/280/320/370/370.
  - `brandmauer_ordnungsgewehr` (`requiredHero=brandmauer_cdu`, `projectile`,
    Farbe `#E3000F`): Preise 30/60/124/250/500, Schaden
    13,49/22,46/35,96/55,07/68,84, `pierce` 2/3/4/5/5, Geschwindigkeit
    720/780/840/900/900.
- `python Tools/weapon_balance.py --check` → `PASS 45 weapons, 225 tiers`.
- `Tools/validate_brandmauer_mod.py` prüft jetzt fünf Tiers (0..4),
  Preis-/Schadensfortschritt, die Schildstoß-Extras (`arc`, `stun`, `knock`),
  Durchschlag/Geschwindigkeit des Gewehrs, vorhandene Meshes/Fallback-Texturen,
  HUD-Fallback-Symbole, Audio-Cues und Testnamen. Ergebnis: `OK: all checks
  passed`.
- `Tools/test_melee_balance_data.py` erwartet fünf Tiers, steigende Preise und
  die Schildstoß-Extras je Stufe. Ergebnis: 1 Test OK (in der Python-Suite).

## Modelle, Icons und Audio

- **Modelle:** `brandmauer_ordnungsgewehr` nutzt sein importiertes Mesh
  `SM_WS2Starter_brandmauer_ordnungsgewehr`; `brandmauer_schildstoss` nutzt
  bewusst das vorhandene `SM_WS2Starter_wrench`. Beide sind in
  `WS2WeaponVisualProfile.cpp` als Starter eingetragen.
- **Audio:** Beide Waffen haben eigene Cues (`WeaponBrandmauerSchildstoss`,
  `WeaponBrandmauerOrdnungsgewehr`) in der Starter-Palette. Die synthetische
  Palette erzeugt je Cue drei nichtleere, kurze und unterscheidbare PCM-Varianten
  (`WS2AudioPalette`).
- **HUD-Fallback:** `WS2HudStyle::WeaponFallbackIconId` ordnet
  `brandmauer_schildstoss` → `wrench` und `brandmauer_ordnungsgewehr` → `sniper`
  zu. `WS2HudStyle::WeaponFallbackIconTint` liest die Katalogfarbe und mischt
  sie zu 70 % mit Weiß, damit das vorhandene Symbol lesbar bleibt.
  `SWS2Hud::WeaponPortrait` versucht zuerst das eigene Katalog-Icon und die
  eigene Starter-Textur, danach die vorhandene Textur `T_WS2Starter_wrench`
  bzw. `T_WS2Starter_sniper` mit diesem Tint. Normale Waffen bleiben weiß
  (`WeaponFallbackIconId` leer). Trace:
  `WEAPON HUD SPRITE id=... asset=... fallback=1 tint=...`.
  Es wurden keine neuen PNG- oder `.uasset`-Dateien angelegt.

## Screenshot-Proof HUD-Fallback

Die Fallback-Symbole und Tints wurden im gerenderten Editor-Spiel (`-game
-RenderOffscreen -d3d12 -sm6`, 1920×1080, NVIDIA GeForce RTX 5070 Laptop GPU,
isoliertes `-UserDir`) mit dem vorhandenen Aufnahme-Haken
`-ws2hudshot=<absoluter Pfad>` und `-ws2weaponvisualtrace` für beide
Mod-Helden geprüft. Beide Läufe endeten in `innenstadt`, Welle 1, mit Exit 0,
`HUD CAPTURE ... viewport=1920x1080 wave=1` und `Tracing Screenshot ... taken
with size: 1920 x 1080`; die Screenshots zeigen jeweils die vollständige obere
linke HUD-Karte mit der Waffenzeile.

- **`brandmauer_cdu`:** Das HUD zeigt `CDU-Überläufer` und `WAFFE
  Ordnungsgewehr`. Trace: `WEAPON HUD SPRITE id=brandmauer_ordnungsgewehr
  asset=/Game/Art/Weapons/Starter/T_WS2Starter_sniper.T_WS2Starter_sniper
  fallback=1 tint=0.92,0.30,0.34`. Der Screenshot zeigt das Sniper-Symbol
  dunkelrot getönt; die farbigen Bildpunkte im Icon-Bereich sind rotdominant
  (Mittelwert RGB 70,9/44,8/50,9). Das Quell-Symbol ist dunkel, deshalb
  erscheint das Icon dunkelrot statt hellrot.
- **`brandmauer_afd`:** Das HUD zeigt `AfD-Defender` und `WAFFE Schildstoß`.
  Trace: `WEAPON HUD SPRITE id=brandmauer_schildstoss
  asset=/Game/Art/Weapons/Starter/T_WS2Starter_wrench.T_WS2Starter_wrench
  fallback=1 tint=0.31,0.68,0.90`. Der Screenshot zeigt das vorhandene
  Wrench-Symbol blau getönt; die farbigen Bildpunkte sind blaudominant
  (Mittelwert RGB 50,8/93,2/110,2).
- **Einordnung:** In beiden Vollbildern ist die Waffenzeile vollständig
  sichtbar. Das Mod-Overlay `FIKTIVES SZENARIO / 01 AUSZÄHLUNG` überlappt nur
  die obere Kante der HUD-Karte, nicht die Waffenzeile oder das Icon. Belege:
  `Docs/evidence/brandmauer-20261218/hud_screenshots/` (Vollbilder
  `brandmauer_cdu_hud_1920x1080.png` und `brandmauer_afd_hud_1920x1080.png`,
  HUD-Karten, dreifach vergrößerte Waffenzeilen-Ausschnitte,
  `hud_screenshot_trace.txt` und `hud_screenshot_check.txt`).

## Laden, Aufstieg und Effekte

- Die Shop-Beschriftung zeigt `Schildstoß` bzw. `Ordnungsgewehr`; die
  heldengebundene Prüfung blockt die Waffe des jeweils anderen Mod-Helden.
- Der echte Aufstiegspfad über `AddOrUpgradeWeapon` wurde für T1 bis T5
  geprüft; T5 ist nicht doppelt kaufbar (`AlreadyEquipped`). Der Händler
  bietet T5 erst ab Welle 16 an, nicht in Welle 15.
- **Schildstoß:** Der echte Pfad `FireProofOnce` meldet `melee arc=...
  hits=1`, entfernt Ziel-HP, setzt Stun (`ShockTime > 0,7 s`) und schiebt das
  Ziel entlang des Schwungs zurück.
- **Ordnungsgewehr:** Der echte Pfad spawnt ein Projektil (`spawned=1`), das
  nach den regulären Projektil-Updates Ziel-HP entfernt.

## Mündungs-Proof

Der Mündungs-Proof war seit 1.1.35 beschädigt: `FireProofOnce()` verlangt
seitdem ein gültiges Auto-Ziel, der Proof leerte aber vor den Einzelschüssen
die Gegnerliste; dadurch meldeten alle 45 Waffen `fired=0`. In
`WS2WeaponMuzzleProof.cpp` wird nach `ClearAll()` jetzt ein harmloses,
stationäres `walker`-Testziel in Reichweite gesetzt (`MUZZLE PROOF DUMMY`).
`Docs/WEAPON-MUZZLE-PROOF.md` beschreibt das Verhalten.

Frischer Lauf mit `python Tools/check_muzzle_proof.py --timeout 240`:
`MUZZLE_PROOF_OK weapons=45/45 chains=3/3 fused=5/5 shots=62/62
stream_counts=3x2 live_samples=11 live_max_streams=2
live_max_start_delta=0.765 live_max_tip_delta=0.000`. Die Brandmauer-Zeilen:
`idx=43 brandmauer_schildstoss fired=1` (Wrench-Mesh, `zero_emitter=1` als
Melee) und `idx=44 brandmauer_ordnungsgewehr fired=1` (eigenes Mesh,
`axis_error=0.0000`, `flash=1`, alle Deltas 0,0000).

## Tests, Proofs und Pakete

- **Editor-Build:** `python Tools/release_build.py --version 1.1.43 --step
  editor --ue-root D:/Epic-Unreal/UE_5.9` → `RELEASE_BUILD_OK`, Exit 0.
- **Automation:** `UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests
  WS2."` → 140 Tests, 140 `Success`, 0 `Fail`/`Error`.
  - Neu `WS2.Brandmauer.Weapons`: 5-Tier-Daten, Cues/Palette, Mesh- und
    Icon-Fallback/Tint, Hero-Gating, Aufstiege T1..T5, Shop-Beschriftung,
    Händler-T5 ab Welle 16, Feuerpfad für beide Waffen.
  - Neu `WS2.Brandmauer.ClientPresentation`: replizierte Slot-IDs/Caches für
    beide Mod-Waffen, gehaltenes Modell mit gerendertem Mündungspunkt, späte
    Fusionsreplikation (`dart_glut`) auf Slot 2 ändert das allgemeine Modell
    und lässt die Mod-Slots und ihre leeren Rezept-Caches intakt.
  - Erweitert `WS2.Brandmauer.Mod.Contract`: fünf Tiers, eigene Cues,
    vorhandene Assets/Texte.
- **Headless-Brandmauer-Läufe:** Zwei Editor-Läufe mit isoliertem `-UserDir`,
  `-ws2brandmauer=2`, `-ws2brandmauerhero=brandmauer_cdu` bzw.
  `brandmauer_afd`, `-ws2arms=1 -ws2alltypes=1 -ws2auto=1 -ws2invuln=1
  -ws2noboss=1 -ws2quit=8 -ws2nofocuspause -nullrhi -nosound
  -ws2weaponvisualtrace`. Beide enden in der Brandmauer-Arena `innenstadt`
  mit `Player ready` für den jeweiligen Helden und dessen Startwaffe,
  `WEAPON TINT` für beide Waffen (`SM_WS2Starter_wrench` blau,
  `SM_WS2Starter_brandmauer_ordnungsgewehr` rot), `WEAPON MATRIX fired=225/225`
  und im `weapon_matrix.json` je 225/225 sowie 10/10 gefeuerte
  Brandmauer-Stufenzeilen (beide Waffen, T1..T5).
- **HUD-Screenshot-Proof:** Gerenderte Editor-Läufe (D3D12 SM6, 1920×1080,
  NVIDIA GeForce RTX 5070 Laptop GPU, isoliertes `-UserDir`) mit
  `-ws2brandmauer=2`, `-ws2brandmauerhero=brandmauer_cdu` bzw.
  `brandmauer_afd`, `-ws2hudshot=<Pfad>`, `-ws2hudlayout=<Pfad>` und
  `-ws2weaponvisualtrace` → Exit 0, `HUD CAPTURE` 1920×1080 Welle 1,
  `WEAPON HUD SPRITE ... fallback=1 tint=...` für beide Waffen;
  Sichtprüfung der zwei Vollbilder und Ausschnitte bestanden
  (`ALL_CHECKS_PASS`). Details im Abschnitt „Screenshot-Proof HUD-Fallback“.
- **Android-ARM64-APK:** `python -B Tools/package_android.py --out
  Build/brandmauer_proof/android --ue-root D:/Epic-Unreal/UE_5.9
  --architecture arm64 --configuration Shipping --texture-format ETC2` →
  `PASS Android BuildCookRun`, `Android package verified`, Exit 0.
  Ergebnis: 323.003.963 Bytes, SHA-256
  `299405713880d8bf29e81e94733b68fdca0f07bdabf855a67828ef887b3cbc62`,
  Paket `de.wiesbadensurvivors.ws2`, Version 1.1.43, Versionscode 60,
  `arm64-v8a`, minSdk 26, targetSdk 36, eingebettete Spieldaten und
  v2-Signatur (`true`). Das lokale Gradle-Problem
  (`NoDefaultCurrentDirectoryInExePath`) löst `package_android.py` bereits.
- **Python:** 242 Tests OK (`skipped=1`) in den Stdlib-Suiten plus
  `test_melee_balance_data`, `test_weapon_fusion_data`,
  `test_fusion_presentation_guards`, `test_muzzle_proof`,
  `test_android_download_qr`, `test_lan_session`, `test_lan_lobby_proof`;
  zusätzlich `validate_brandmauer_mod.py`, `weapon_balance.py --check`,
  `test_lan_invite.py`, `check_cpp_balance.py`,
  `check_brandmauer_logo_contrast.py` und `check_wave_balance.py` grün.
  Am Wellen-Balance-Checker wurde dafür nur die veraltete Quelltextprüfung
  an die 1.1.38-Pulsquelle angepasst (Alias-Auflösung der Warnzeiten in
  `WS2RunState.h` und aktuelles Trigger-Muster `Elapsed + Lead < Due`);
  Ergebnis `PASS`.
- `git diff --check` grün; `python Tools/package_windows_release.py --version
  1.1.43 --check-docs` → `DOC_ARTIFACTS_OK`.

## Belege

Alle Belege liegen unter `Docs/evidence/brandmauer-20261218/`:

- `automation_tests.txt`, `automation_summary.txt` (140/140 `Success`)
- `build_editor.txt`
- `python_tests.txt`
- `muzzle_proof.log`, `muzzle_check.txt`
- `check_wave_balance.txt`
- `headless_brandmauer.txt`, `weapon_matrix_cdu.json`,
  `weapon_matrix_afd.json`
- `hud_screenshots/`: Vollbilder (`brandmauer_cdu_hud_1920x1080.png`,
  `brandmauer_afd_hud_1920x1080.png`), HUD-Karten, Waffenzeilen-Ausschnitte,
  `hud_screenshot_trace.txt`, `hud_screenshot_check.txt`, `docs_check.txt`
- `android_package.txt`, `android-package.json`
- `build_and_docs.txt`

## Offene Grenzen

- **Echter Zwei-Geräte-LAN-Lauf:** Die Client-Darstellung von Slot-/Fusions-
  Caches ist nur automatisiert geprüft (`WS2.Brandmauer.ClientPresentation` in
  `Source/WS2Gameplay/Private/WS2BrandmauerModelTest.cpp`). Es lief kein
  Zwei-Geräte-LAN-/WLAN-Lauf; der vorhandene Loopback-Proof
  `Tools/run_lan_lobby_proof.py` deckt den Standardmodus ab, nicht den
  Brandmauer-Modus.
- **Android-Gerät/Emulator:** Die APK ist gebaut und signatur-/manifestgeprüft,
  aber nicht auf einem echten ARM64-Gerät oder Emulator installiert und
  gespielt. Der frühere Emulatorlauf in `Docs/Release-1.1.43.md` bezog sich auf
  einen älteren Paketstand.
- **LAN-/Android-Sichtprüfung:** Die HUD-Sichtprüfung ist für beide
  Mod-Helden im gerenderten Editor-Spiel per Screenshot erledigt (siehe
  oben). Ein LAN-Client-Screenshot mit Mod-Helden-HUD und ein
  Android-Screenshot bleiben offen. Normale Waffen bleiben laut Trace
  (`fallback=0 tint=1.00,1.00,1.00`) ungetönt, wurden in diesem Proof aber
  nicht als Screenshot gesichtet.
- **Audio:** Keine hörbare Abnahme auf Gerät/Laptop und kein Headless-Hörbeleg
  (`-nosound`); geprüft sind Cue-Zuordnung und synthetische PCM-Varianten.
- Der Schildstoß nutzt absichtlich das vorhandene Wrench-Mesh und den
  Wrench-Fallback statt eigener neuer Binär-Assets; das historische
  `Docs/Release-1.1.43.md` nennt noch den alten `validate_brandmauer_mod.py`-
  Fehlschlag, der jetzt behoben und grün ist. Tag `v1.1.43`,
  `Dist/Release-1.1.43` und veröffentlichte Pakete wurden nicht verändert.
