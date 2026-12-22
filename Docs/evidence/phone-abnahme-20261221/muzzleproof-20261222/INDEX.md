# MuzzleProof-Lauf `fused-held` am Telefon (Poco F7 Pro, 22. Dezember 2026)

Gerät: Poco F7 Pro (`f030379a`), 3200×1440, Bildschirm entsperrt, App im
Vordergrund. Installierter Build:
`C:/WS2-Android-1.1.54-layoutfix-20261222/WiesbadenSurvivors2-Android-arm64.apk`,
262.242.935 Bytes, SHA-256
`59a5e33fcf859c13de1557a142bae7e08b9812510581b738040768c27bd6da2d`,
Version 1.1.54 / Code 71 (`lastUpdateTime=2026-12-22 23:03:59`; siehe
`../layoutfix-20261222/build_info.txt` und `../layoutfix-20261222/device_state.txt`).

## Kommandozeile und Start

Temporäre `UECommandLine.txt` (121 Bytes, 22. Dezember 2026 23:57) im
App-Ordner `files/UnrealGame/WiesbadenSurvivors2/UECommandLine.txt`:

```
-ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2MuzzleTrace.log -ws2invuln=1 -ws2muzzleproof=1 -ws2shoptestsolo=1
```

Logcat nach `adb logcat -c` (Auszug `muzzle_logcat_commandline.txt`, Rohdatei
`muzzle_logcat_full.txt`, 13.269 Zeilen, 1.742.687 Bytes):

```
D/UE      ( 9263): [GameActivity] Using commandline from: /data/user/0/de.wiesbadensurvivors.ws2/files/UnrealGame/WiesbadenSurvivors2/UECommandLine.txt
D/UE      ( 9263): [GameActivity] Parsing commandline: -ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2MuzzleTrace.log -ws2invuln=1 -ws2muzzleproof=1 -ws2shoptestsolo=1
```

Logcat enthält 0 Zeilen `MUZZLE PROOF`: Der Proof schreibt seine Zeilen über
`WS2PackageTrace` in die Trace-Datei (`-ws2trace=...`) und zusätzlich in
`Saved/WS2/MuzzleProof/muzzle_proof.log`.

## Lauf und Ergebnis

Lauf 22. Dezember 2026 23:58:00–23:58:42, App-PID 9263, Arena `warmerdamm`,
Held `David`. Trace (`muzzle_trace_full.txt`, 625 Zeilen, 184.035 Bytes, roh
mit Zeitstempel-/PID-Präfix `[2026-12-22 23:58:00 pid=9263 pkg=...]`):

- `RUN START players=1 full=0 arena=kurpark hero=Leonidas run=C0311AC175994867B9180369FA1D78DC serial=1` (23:58:01, erster Solo-Start)
- `RUN START players=1 full=0 arena=warmerdamm hero=David run=85AB4EE686514D49A2E7EB0D71F5995B serial=1` (23:58:01, Proof-Start)
- `MUZZLE PROOF START real=0.000 arena=warmerdamm hero=david world=1 weapons=48` (23:58:01)
- `MUZZLE PROOF RESULT weapons=48 chains=3 fused=5 shots_requested=70 shots_verified=70 live_samples=11 live_max_streams=2 live_max_start_delta=99.258 live_max_tip_delta=0.000 real=41.357` (23:58:42)

Proof-Log (`muzzle_proof.log`, 179 Zeilen, 61.049 Bytes, roh aus
`Saved/WS2/MuzzleProof/muzzle_proof.log` des Geräts) enthält dieselbe
Ergebniszeile und
`MUZZLE PROOF LIVE RESULT samples=11 max_streams=2 max_start_delta=99.258 max_tip_delta=0.000 switched=1`.
Zählung im Log: 70 Zeilen `MUZZLE PROOF SHOT name=...`, davon 5 mit
`name=fused-held-...`, 0 Zeilen `MUZZLE PROOF SHOT missing=`. Auf dem Gerät
lagen 70 Shot-PNGs (1600×720; die 5 `fused-held-*.png` mit
1.374.595–1.393.337 Bytes, Zeitstempel 23:58).

## Die fünf `fused-held`-Shots

Alle fünf Shots wurden vor dem Schuss angefordert (Trace-Zeitstempel
23:58:29–23:58:33), jeweils mit `requested=1`; kein Shot fehlt. Die JPGs sind
aus den geräte-eigenen 1600×720-PNGs umkodiert; die `*_crop.jpg` sind
Ausschnitte (Region 880–1260 × 250–580 der 1600×720-Fläche, 2× vergrößert).
Die `fused-*.jpg` sind die zugehörigen Schuss-Shots aus demselben Lauf.

| Rezept | Proof-Log (Auszug) | Gehaltener Shot zeigt |
| --- | --- | --- |
| `dart_thermoschock` | `FUSED SETUP recipe=dart_thermoschock base=dart donors=2 targets=1`; `FUSED ... style=11 fired=1 mesh=none comp=none rendered_set=0 ... emitter=(85.782,184.344,129.392)` | violettes Dreiring-Gerät an der Hand der Spielfigur (`fused-held-dart_thermoschock.jpg`) |
| `dart_glut` | `FUSED SETUP recipe=dart_glut base=dart donors=1 targets=1`; `style=11 fired=1 mesh=none comp=none ... emitter=(109.695,184.304,104.585)` | roter Nadeldart an der Hand (`fused-held-dart_glut.jpg`) |
| `dart_frost` | `FUSED SETUP recipe=dart_frost base=dart donors=1 targets=1`; `style=12 fired=1 mesh=none comp=none ... emitter=(109.524,184.447,106.559)` | rosa Kristalldart an der Hand (`fused-held-dart_frost.jpg`) |
| `wasser_tesla` | `FUSED SETUP recipe=wasser_tesla base=loeschwasser donors=1 targets=1`; `style=8 fired=1 mesh=/Game/Art/Weapons/Fused/Gewitterstrahl/model.Model comp=HeldWeapon rendered_set=1 rendered=(111.718,262.094,92.130)` | cyanfarbenes Gewitterstrahl-Modell im unteren Bildbereich vor der Bank, an der Hand ein rosa Dart (`fused-held-wasser_tesla.jpg`); im Schuss-Shot `fused-wasser_tesla.jpg` sitzt das Modell an der Hand und feuert einen blauen Strahl |
| `schrot_frost` | `FUSED SETUP recipe=schrot_frost base=shotgun donors=1 targets=1`; `style=12 fired=1 mesh=/Game/Art/Weapons/Fused/Eisschrot/model.Model comp=HeldWeapon rendered_set=1 rendered=(110.723,264.609,99.368)` | goldenes Eisschrot-Modell am unteren Bildrand an der Bankkante, hellblaue Waffe an der Hand (`fused-held-schrot_frost.jpg`); im Schuss-Shot `fused-schrot_frost.jpg` gelber Schuss |

Die drei `fused-held-dart_*`-Shots zeigen die gehaltenen Dart-Modelle
(violettes Dreiring-Gerät bei `dart_thermoschock`, roter Nadeldart bei
`dart_glut`, rosa Kristalldart bei `dart_frost`) vor dem Wurf. In den
Schuss-Shots `fused-dart_*.jpg` sind an der Hand ein kleiner dunkelroter Dart
(`thermoschock`), der rote Nadeldart (`glut`) und der rosa Kristalldart
(`frost`) sowie darunter der geworfene Dart zu sehen; das violette
Dreiring-Gerät zeigt nur der gehaltene Shot. `wasser_tesla` und `schrot_frost`
tragen laut Proof-Log ein
Import-Modell (`mesh=...`, `comp=HeldWeapon`, `rendered_set=1`); die
gehaltenen Shots zeigen es im unteren Bildbereich, die Schuss-Shots an der
Hand beim Feuern.

## Nach dem Lauf

Die App beendete sich selbst über `RequestExit` (`MUZZLE PROOF RESULT`), der
Launcher war danach im Vordergrund. Anschließend wurde das Telefon auf
Standardwerte zurückgesetzt (Standard-INI 8410 Bytes, SHA-256 `7c9da67c…7c96`),
alle Proof-/Test-/Kommandozeilendateien im App-Ordner wurden entfernt
(`UECommandLine.txt`, `WS2MuzzleTrace.log`, `WS2PackageTrace.log`,
`Saved/WS2/MuzzleProof/` mit Log und 70 Shots; `/data/local/tmp`-Tempdateien)
und ein finaler Kaltstart durchgeführt (nur APK-Kommandozeile, Intro →
Titelmenü): siehe `../layoutfix-20261222/INDEX.md` und
`../layoutfix-20261222/device_state.txt`.

## Belege in diesem Ordner

- `muzzle_proof.log` – rohes Proof-Log vom Gerät (179 Zeilen, 61.049 Bytes;
  `MUZZLE PROOF START`, 5× `fused-held`, `MUZZLE PROOF RESULT ... 70/70`).
- `muzzle_trace_full.txt` – vollständiger Trace (625 Zeilen, 184.035 Bytes).
- `muzzle_logcat_full.txt` – vollständiges Logcat des Laufs (13.269 Zeilen,
  1.742.687 Bytes); `muzzle_logcat_commandline.txt` – die zwei
  Kommandozeilen-Zeilen (PID 9263).
- `fused-held-dart_thermoschock.jpg`, `fused-held-dart_glut.jpg`,
  `fused-held-dart_frost.jpg`, `fused-held-wasser_tesla.jpg`,
  `fused-held-schrot_frost.jpg` – gehaltene Shots (1600×720-JPG aus den
  Proof-PNGs); je `*_crop.jpg` als 2×-Ausschnitt.
- `fused-dart_thermoschock.jpg`, `fused-dart_glut.jpg`, `fused-dart_frost.jpg`,
  `fused-wasser_tesla.jpg`, `fused-schrot_frost.jpg` – Schuss-Shots desselben
  Laufs.
