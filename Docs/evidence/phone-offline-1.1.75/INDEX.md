# Offline-Belege 1.1.75: BINKA-40-Pegel, Ergebnisbildschirm, Schellen-Flash (28. Dezember 2026)

Diese Belege decken die Teile der Telefonrunde ab, die ohne Telefon und ohne
zweites Gerät prüfbar sind. Sie ersetzen keine menschliche Hörprobe und keinen
Test auf echter Hardware. Stand: Version 1.1.75 (Android-Versionscode 92),
lokaler Build mit Unreal Engine 5.9 (`D:/Epic-Unreal/UE_5.9`), Windows-Editor.

Der Rundenordner für die menschliche Prüfung liegt lokal unter
`Build/PhoneTest-1.1.75-20261228-165735` (angelegt mit `python
Tools/run_phone_test_round.py --prepare-only`, nicht im Repository): darin
`PRUEFLISTE.md` (Version 1.1.75/92), `diagnosebericht.md`, `report.json`,
`photos/` und `diagnostics/`.

## 1. BINKA-40-Hörprobe: Lautstärke, Spitzen, Verhältnis Musik zu SFX

Gemessen wurden die drei importierten Musikstücke (PCM) und acht
repräsentative SFX-Clips mit dem Editor-Automationstest
`WS2.Audio.Binka40Probe`, danach die Ausgabepegel mit den echten
Wiedergabe-Konstanten aus `WS2MusicSubsystem.cpp` und `WS2AudioMix.cpp`.

- Probe: `UnrealEditor-Cmd.exe <uproject> -NullRHI -unattended -NoSound -nop4 -ForceLogFlush -stdout -FullStdOutLogOutput -ExecCmds="Automation RunTests WS2.Audio.Binka40Probe" -TestExit="Automation Test Queue Empty" -abslog=<log>`
  → `Test Completed. Result={Success}` (`audio/binka40_probe.log`).
- Auswertung: `python Tools/measure_binka_levels.py --log Build/binka40_probe.log --json Docs/evidence/phone-offline-1.1.75/audio/binka40_levels.json --markdown Docs/evidence/phone-offline-1.1.75/audio/binka40_levels.md`
  → `MEASURE_BINKA_OK music=3 sfx=8`.
- Vollständige Tabellen: `audio/binka40_levels.md` (Maschinenwerte:
  `audio/binka40_levels.json`).

Ergebnis bei Standardlautstärke (Musik- und SFX-Regler je 100 %, Master −3 dB):

| Titel | Rolle | Spitze | RMS | LUFS |
| --- | --- | ---: | ---: | ---: |
| `Title_SteelAndNerve` | Titel | −9,96 dBFS | −24,10 dBFS | −22,68 LUFS |
| `Arena_LaserLikeTieFighter` | Arena | −14,67 dBFS | −27,31 dBFS | −25,36 LUFS |
| `Arena_LaserLikeTieFighterAlt` | Arena | −14,52 dBFS | −27,36 dBFS | −25,36 LUFS |

SFX-Ausgabespitzen: `Shot` −16,96, `WeaponPistol` −15,33, `Hit` −13,75,
`Kill` −8,24, `HitCritical` −6,15, `PerfectEvade` −6,54, `LevelUp` −8,15,
`BossWarning` −4,10 dBFS.

Verhältnis Musik zu SFX (Musik-LUFS minus SFX-Spitze, ungeduckt): Titel
−5,72 bis −18,58 dB (gegen `Shot` −5,72 dB, gegen `BossWarning` −18,58 dB);
Arena −8,40 bis −21,26 dB (gegen `Shot` −8,40 dB, gegen `BossWarning`
−21,26 dB). Die Musik liegt also unter den SFX-Spitzen, die beiden Arenatitel
sind rund 2,7 dB leiser als der Titeltrack. Die optionalen Ducks (−7,5 dB
Warnung, −5,5 dB lokale Säge) sind in der JSON-Ausgabe getrennt ausgewiesen
und nicht in diese Werte eingerechnet.

Grenzen: Gemessen ist der decodierte PCM-Stand und die Spiel-Gain-Kette, nicht
die BINKA-Dekodierung auf dem Android-Gerät und kein Gehöreindruck. Die
menschliche Hörprobe (T1 der Prüfliste) bleibt offen.

## 2. Ergebnisbildschirm: Scrollen per Screenshot

Der Proof `-ws2proof=death` mit Touch-Layout und 135-%-Text
(`-ws2touchcontrols -ws2mobilehudproof -ws2textpercentproof=135
-ws2proofmultidamage=1`) scrollt den Ergebnisbildschirm ohne Animation zum
Quellen-Block und danach zum Todes-Coach und prüft die Texte.

Kommando (gekürzt, vollständig im Log):
`UnrealEditor-Cmd.exe <uproject> L_Arena?autostart=1?arena=kurpark?hero=leonidas -game -RenderOffscreen -dx12 -sm6 -WARP -AllowSoftwareRendering -NoVSync -nosplash -nosound -nop4 -unattended -nopause -ws2nofocuspause -ws2noupdate -ws2autoquality=0 -ws2shot=-1 -ExecCmds=DisableAllScreenMessages -ForceRes -ResX=1600 -ResY=720 -ws2touchcontrols -ws2mobilehudproof -ws2textpercentproof=135 -ws2noboss=1 -ws2proof=death -ws2proofmultidamage=1 -ws2proofdir=<Verzeichnis>`

| Datei | Größe | Inhalt |
| --- | --- | --- |
| `result-scroll/death_breakdown.png` | 1600×720, 783.395 B | Ergebnisbildschirm nach dem Scrollen zum Block „SCHADEN JE QUELLE“ (Mehrquellen-Daten: 8 Waffen, Fähigkeit, nicht zugeordnet). |
| `result-scroll/death_coach.png` | 1600×720, 819.943 B | Ergebnisbildschirm nach dem Scrollen zum Todes-Coach. |

Belege im Trace `result-scroll/result_defeat_touch135_trace.txt`:
`DEATH HUD MULTIDAMAGE ... weapons=8 total=54100`,
`UI PROOF SHOT tag=death_breakdown`, `DEATH HUD CHECK name=death_title/death_cause/death_tip pass=1`,
`UI PROOF SHOT tag=death_coach`, `DEATH HUD PROOF DONE result=PASS fails=0`,
`DEATH HUD PROOF EXIT result=PASS fails=0`. Log:
`result-scroll/result_defeat_touch135.log`.

Zusätzlich liefen die Layout-Tests `WS2.UI.Result.DamageBreakdownLayout`,
`WS2.UI.Result.DamageBreakdown` und `WS2.UI.Layout.ResultReport` im Editor
mit `Result={Success}` (`Build/slap_automation.log`, lokaler Lauf).

Grenzen: Die Bilder stammen aus dem Windows-Editor mit Touch-Layout in
1600×720 und 135 % Text, nicht vom Telefon. Echtes Wischen mit dem Finger und
das Schließen auf dem Gerät (T4 der Prüfliste) bleiben offen.

## 3. Schellen-Flash: Zwei-Prozess-Beleg

Der Proof `--shop-independent --shop-slap` startet Host und Gast als zwei
Prozesse im Editor (Loopback, Null-Rendering). Beide kaufen nach zwei
Stufenaufstiegen beim Händler; der Host gibt danach die Shop-Schelle aus, und
der Gast muss sie annehmen.

Kommando:
`python Tools/run_lan_lobby_proof.py --exe D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe --project D:/WS2-FamilyFriendsBeta-1.1.23/WiesbadenSurvivors2.uproject --out-dir <Temp-Ordner> --shop-independent --shop-slap --timeout 100`

Ergebnis (`shop-slap/report.json`): `pass: true`, `runtime: editor`,
`shop.checks`: `host_two_levels_and_merchant`, `guest_two_levels_and_merchant`,
`both_purchases_preserve_peer_material`, `no_shop_failure_marker`,
`guest_received_slap` alle `true`; `first_buyer: host`; Host kauft für 18
(65 → 47), Gast für 20 (65 → 45), der jeweils andere Stand bleibt erhalten.

Trace `shop-slap/client.trace` enthält
`SHOP SLAP accepted by recipient` (18:04:48); `shop-slap/host.trace` enthält
`COOP SIGNAL kind=slap slot=0 target=1 hero=David detail=David`. Weitere
Dateien: `host.log`, `client.log`; die Automation `WS2.Feel.CoopSignals.ShopPaths`
lief zusätzlich mit `Result={Success}` (`shop-slap/automation_slap.log`).

Dabei gefundene und behobene Fehler in 1.1.75:

- `WS2ShopIndependentNetProof` gab fest 20 XP (nur eine Stufe statt zwei);
  jetzt zweimal die aktuelle Schwelle. Außerdem sind beide Prüf-Figuren für
  Welle 1 unverwundbar, damit der Gast nicht vor dem Händler kampfunfähig wird.
- `ServerRequestShopSlap` und `ClientPlayShopSlap` waren `Unreliable`; im
  Beweis kam die Schelle beim Gast in etwa der Hälfte der Läufe nicht an
  (kein Flash, kein Ton). Beide sind jetzt `Reliable`. Nach der Änderung lief
  der Proof in drei Läufen hintereinander durch; der Beleglauf ist der obige.

Grenzen: Der Beleg ist ein Zwei-Prozess-Lauf auf einem Rechner ohne Grafik
und ohne echtes WLAN. Die sichtbare Flash-Wirkung auf einem echten Telefon
(T2 der Prüfliste) und der LAN-Test mit zwei Geräten bleiben offen.
