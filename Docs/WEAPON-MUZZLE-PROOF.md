# Mündungs- und Wasserstrahl-Prüfung

`FWS2WeaponMuzzleProof` (`Source/WS2Gameplay/Private/WS2WeaponMuzzleProof.cpp`)
prüft im laufenden Spiel, wo Mündungsfeuer, Projektile, Blitze und
Löschwasserstrahlen starten. Der Proof ist auch im Shipping-Build enthalten
und startet mit `-ws2muzzleproof=1`.

## Start

```text
"D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" \
  "D:/WS2-FamilyFriendsBeta-1.1.23/WiesbadenSurvivors2.uproject" \
  "L_Arena?autostart=1?arena=kurpark?hero=leonidas" -game -windowed \
  -ResX=1280 -ResY=720 -nosplash -nosound -nop4 \
  -ws2muzzleproof=1 -ws2invuln=1 -ws2quit=3000 \
  -ws2weaponvisualtrace -ws2hoseanchortrace \
  -ws2trace=D:/WS2-FamilyFriendsBeta-1.1.23/Saved/WS2/MuzzleProof/runtime.trace \
  -abslog=D:/WS2-FamilyFriendsBeta-1.1.23/Saved/WS2/MuzzleProof/run.log
```

Ergebnis: `Saved/WS2/MuzzleProof/muzzle_proof.log`, `run.log`,
`runtime.trace` und `shots/` (65 Aufnahmen). Der Lauf endet selbst mit Exit 0.
Etwa 30 s einplanen. `-ws2quit=3000` ist nur ein Sicherheits-Selbstabbruch;
bei langsamer GPU oder fremder GPU-Last verhindert der hohe Wert, dass
Frame-Stalls den Proof vorzeitig beenden.

## Shipping / entpacktes Paket

Der Shipping-Proof nutzt denselben Schalter und ein eigenes `-UserDir`:

```text
<entpackt>/Release-1.1.27/Windows/WiesbadenSurvivors2.exe \
  -ws2arena=kurpark -ws2muzzleproof=1 -ws2invuln=1 -ws2quit=3000 \
  -ws2weaponvisualtrace -ws2hoseanchortrace -ws2effectdensity=full \
  -ws2trace=<trace.log> -UserDir=<userdir> \
  -windowed -resx=1280 -resy=720 -nosplash
```

Ergebnis liegt unter `<userdir>/Saved/WS2/MuzzleProof/` (`muzzle_proof.log`,
`shots/`). Stage 0 wartet 2,20 s nach Start, weil die ersten Shipping-Frames
für `FScreenshotRequest` noch schwarz sein können. Waffen-Nahaufnahmen werden
12 ms nach dem Schuss angefragt, damit der kurze Mündungsblitz im Bild ist.
Der Proof pausiert die Wellen und macht den Helden unverwundbar; die vorherige
Live-Phase zeigt den normalen Wellenbetrieb. Seit 1.1.35 verlangt
`FireProofOnce()` ein gültiges Auto-Ziel; für die Einzel- und Ringprüfungen
setzt der Proof deshalb ein harmloses, stationäres `walker`-Testziel in
Reichweite (`MUZZLE PROOF DUMMY`). Belegte Paketausgabe 1.1.27:
60/60 Aufnahmen, 0 schwarz, `Build/smoke-1.1.27/visual/index.md`.

## Automatische Prüfung

`python Tools/check_muzzle_proof.py` startet den Proof selbst (1280×720,
`-ws2effectdensity=full`, eigenes Lauf-Log unter `Saved/WS2/MuzzleProof/`)
und prüft danach `Saved/WS2/MuzzleProof/muzzle_proof.log`. Ein altes Log wird
vor dem Start gelöscht, damit ein Fehlschlag nicht als alter Erfolg durchgeht.
Wenn die Hardware-GPU nicht nutzbar ist, startet `python
Tools/check_muzzle_proof.py --warp` den Proof offscreen mit Software-D3D12
(`-RenderOffscreen -dx12 -sm6 -WARP -AllowSoftwareRendering -NoVSync
-ForceRes`) und standardmäßig 640×360. Mit `--res-x` und `--res-y` lässt sich
die Auflösung überschreiben. Parser und Schwellen bleiben gleich.

`python Tools/check_muzzle_proof.py --log <datei>` prüft nur ein vorhandenes
Log. Das Skript braucht nur Python 3.9 oder neuer und die Standardbibliothek.

Geprüft werden 48 Waffen, 3 Kettenwaffen, 5 Fusionsrezepte, die
Wasserfähigkeit, je zwei Strahlen in beiden Testimpulsen und in der laufenden
Welle und der Waffenwechsel im Strahl. Die 65 Aufnahmen ergeben sich aus dem
Proof-Umfang: 48 Waffen, 2 zusätzliche `held`-Aufnahmen (Dart und
Getränkekisten), 4 Ring-/Schlauch-Aufnahmen, 1 Ingame-Aufnahme, 3
Kettenwaffen, 5 Fusionsrezepte, 1 Wasserfähigkeits-Aufnahme und 1
Live-Aufnahme (`48 + 2 + 4 + 1 + 3 + 5 + 1 + 1 = 65`).

Der Parser verlangt für jede Waffenzeile `kind` und `flash` sowie
`rendered_set=1` für alle Waffen außer den bewusst mesh-losen Fällen `knife`,
`kettensaege`, `dart` und `getraenkekisten`. Falls `rendered_set=1`, müssen
`forward=1`, `emitter_rendered_delta` und `fire_rendered_delta` innerhalb von
0,05 cm liegen. `zero_emitter=1` ist nur für Melee-Waffen erlaubt; für alle
anderen Waffen (`zero_emitter=0`) muss `axis_error` innerhalb von ±0,05 cm
liegen. Für Fernkampf-Kinds (`projectile`, `cone`, `charge`, `hitscan`,
`chain`) verlangt der Parser `flash=1` (außer `dart`, `getraenkekisten` und
`giftblick`) und für `kind=stream` `stream=1`. Für die laufende Welle gilt
unverändert `live_max_start_delta <= 3,0 cm`. Zusätzlich prüft der Parser die
Aufnahme-Kategorien: 50 `weapon-`-Aufnahmen (davon 2 `held`), 4 Ring-/Hose-,
1 Ingame-, 3 Ketten-, 5 Fused-, 1 Ability- und 1 Live-Aufnahme. Für die
beiden gerenderten Fusionen `wasser_tesla` und `schrot_frost` verlangt der
Parser `rendered_set=1`, für die drei Dart-Fusionen `rendered_set=0`. Jede
Zeile liefert `MUZZLE_PROOF_OK ...` mit Exit 0 oder `MUZZLE_PROOF_FAIL ...`
mit den einzelnen Fehlern und Exit 1.

Frischer WARP-Lauf auf dem finalen Editor-Build (18. Dezember 2026, 640×360):
`MUZZLE_PROOF_OK weapons=48/48 chains=3/3 fused=5/5 shots=65/65
stream_counts=3x2 live_samples=10 live_max_streams=2
live_max_start_delta=2.408 live_max_tip_delta=0.000`; Belege unter
`Docs/evidence/hero_weapons-20261218/` (`muzzle_proof.log`, `muzzle_check.txt`,
`muzzle_run_summary.txt`, `muzzle_shots/`).

`python -m unittest Tools.test_muzzle_proof` prüft Parser und CLI mit einem
synthetischen gültigen Log und mehreren Fehlerfällen.

## Phasen

1. Ring mit sechs Waffen, zwei Löschwasserwaffen, zwei Impulse, echte Kamera.
2. Alle 48 Waffen einzeln (Mündungsfeuer, Projektil, Strahl, Blitz).
3. Drei Kettenwaffen mit sechs stehenden Testgegnern.
4. Fünf Fusionsrezepte (Darts sind geworfen und haben kein Rohr).
5. Wasserstrahl der Heldenfähigkeit.
6. Laufende Welle mit Dauerfeuer auf zwei Schläuchen und Waffenwechsel im
   Strahl. Im Waffenwechsel-Frame wird bewusst nicht gesamplet: Zu diesem
   Zeitpunkt enthält `ActiveWeaponFx` noch den alten Löschwasserstrahl von
   Slot 1, während Slot 1 bereits die Pistole trägt. Eine Probe in diesem
   Frame würde den Start der vorherigen Waffe statt den echten Startframe
   des neuen Loadouts messen. Der Proof wartet 0,05 s und samplet dann; die
   Schwelle `live_max_start_delta <= 3,0 cm` bleibt unverändert.

## Regeln

- Mündungsquelle ist immer das gerenderte Waffenmodell
  (`GetRenderedWeaponEmitter`, `MuzzleLocal` = vorderes Ende der Box).
- Nahaufnahmen brauchen eine steile Kamera (Pitch über 64°), sonst projiziert
  die 2,5D-Effektebene den Strahl versetzt. Das ist eine Eigenschaft der
  Prüfkamera, kein Spielfehler.
- Für den Bildformat-Test denselben Befehl mit `-ResX=1024 -ResY=768`
  wiederholen.
- LAN-Client: Host mit `-ws2testhost=1 -ws2muzzlelan -ws2muzzleproof=1`,
  Client mit `-ws2testjoin=127.0.0.1:7777 -ws2muzzlelan
  -ws2muzzleclienttrace`. Der Client schreibt `MUZZLE PROOF CLIENT` in seinen
  Trace; `streams=2` und `tip_delta=0.000` sind die Erwartung.
