# Mündungs- und Wasserstrahl-Prüfung

`FWS2WeaponMuzzleProof` (`Source/WS2Gameplay/Private/WS2WeaponMuzzleProof.cpp`)
prüft im laufenden Spiel, wo Mündungsfeuer, Projektile, Blitze und
Löschwasserstrahlen starten. Es ist nur im Entwicklungsbuild aktiv
(`#if !UE_BUILD_SHIPPING`) und startet mit `-ws2muzzleproof=1`.

## Start

```text
"D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" \
  "D:/WS2-FamilyFriendsBeta-1.1.23/WiesbadenSurvivors2.uproject" \
  "L_Arena?autostart=1?arena=kurpark?hero=leonidas" -game -windowed \
  -ResX=1280 -ResY=720 -nosplash -nosound -nop4 \
  -ws2muzzleproof=1 -ws2invuln=1 -ws2quit=200 \
  -ws2weaponvisualtrace -ws2hoseanchortrace \
  -ws2trace=D:/WS2-FamilyFriendsBeta-1.1.23/Saved/WS2/MuzzleProof/runtime.trace \
  -abslog=D:/WS2-FamilyFriendsBeta-1.1.23/Saved/WS2/MuzzleProof/run.log
```

Ergebnis: `Saved/WS2/MuzzleProof/muzzle_proof.log`, `run.log`,
`runtime.trace` und `shots/` (60 Aufnahmen). Der Lauf endet selbst mit Exit 0.
Etwa 30 s einplanen.

## Phasen

1. Ring mit sechs Waffen, zwei Löschwasserwaffen, zwei Impulse, echte Kamera.
2. Alle 45 Waffen einzeln (Mündungsfeuer, Projektil, Strahl, Blitz).
3. Drei Kettenwaffen mit sechs stehenden Testgegnern.
4. Fünf Fusionsrezepte (Darts sind geworfen und haben kein Rohr).
5. Wasserstrahl der Heldenfähigkeit.
6. Laufende Welle mit Dauerfeuer auf zwei Schläuchen und Waffenwechsel im
   Strahl.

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
