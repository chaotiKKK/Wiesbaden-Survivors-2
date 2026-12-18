# Android-Fokus-Pause (18. Dezember 2026)

Ein laufender Solo-Lauf pausiert auf Android jetzt, sobald die App in den
Hintergrund geht, und läuft beim Zurückkehren ohne Zeitsprung weiter. Die
Desktop-Fokus-Pause und Koop bleiben unverändert.

## Änderung

- `WS2FocusPause.h`/`WS2FocusPause.cpp`: `IsApplicationForeground()` liefert den
  Vordergrund. Auf dem Desktop fragt es `FApp::HasFocus()`, auf Android
  `FAppEventManager::IsGameInFocus()` und `!IsGamePaused()`. `FApp::HasFocus()`
  ist auf Android immer wahr; `FPlatformApplicationMisc::IsThisApplicationForeground()`
  ist dort nicht implementiert und beendet die App per Fatal Error.
- `WS2PlayerController`: bindet auf Android
  `FCoreDelegates::ApplicationWillEnterBackgroundDelegate` und
  `FCoreDelegates::ApplicationHasEnteredForegroundDelegate`. Der
  Hintergrund-Callback pausiert vor der Suspension (während der Suspension
  laufen keine Game-Thread-Ticks), der Vordergrund-Callback hebt nur diese
  Pause wieder auf. Der Desktop pollt wie bisher in `TickFocusPause()`. Die
  Pause gilt nur im Standalone-Modus (`NM_Standalone`); im LAN-Koop wird nie
  `SetPause` gerufen.
- `WS2PlayerController`: neuer Headless-Proof `-ws2focuspauseproof`.
- `WS2FocusPauseTest`: deckt Desktop- und Android-Vordergrundkombinationen
  sowie Solo/Koop ab.

## Belege

- **Headless-Proof** (`Docs/evidence/focuspause-20261218/focuspause_proof.txt`,
  `focuspause_trace.log`): Editor-Build mit `-game -RenderOffscreen
  -ws2focuspauseproof`. 4 s Hintergrundphase: `paused=1 widget=1 focusLoss=1
  appCallback=1 worldDelta=-0.000 waveDelta=0.000 pawnDelta=0.000
  enemyDelta=0.000 hpDelta=0.000 enemyHpDelta=0.000 alive=8 kills=1
  startFrozen=1`, `HOLD RESULT hold=PASS`. Rückkehr: `worldDelta=1.319
  postResume=1.400 waveDecrease=1.319 enemyDelta=142.850 hp=110.00 alive=12`,
  `RESUME RESULT resume=PASS` (kein Zeitsprung um die 4 s Pause). Desktop-Poll:
  `POLL HOLD paused=1 ... worldDelta=0.005 result=PASS`, `POLL RESUME paused=0
  worldDelta=0.997 result=PASS`. Gesamt: `FOCUSPAUSE RESULT PASS hold=PASS
  resume=PASS poll=PASS`.
- **Automation** (`automation_tests.txt`): `Automation RunTests WS2.` mit 124
  Tests, alle `Success`, darunter `WS2.Menu.FocusLossPause`.
- **LAN-Koop** (`lan_coop_report.json`): Loopback-Proof
  (`Tools/run_lan_lobby_proof.py`, Host + Client, Editor-Build) mit
  `pass: true`, `host_ordered: true`, `client_ordered: true`,
  `no_failure_marker: true`.
- **Android-Zielbuild** (`android_compile.txt`): `Build.bat WiesbadenSurvivors2
  Android Shipping` kompiliert `WS2FocusPause.cpp` und `WS2PlayerController.cpp`
  für arm64 und linkt `WiesbadenSurvivors2-Android-Shipping-arm64.so`.

## Grenzen

Kein physisches Android-Gerät und kein Emulator-Lauf für diese Änderung. Der
Android-Zweig ist für arm64 Shipping kompiliert und gelinkt; die anschließende
Gradle-APK-Paketierung brach lokal ab, weil `gradlew.bat` wegen
`NoDefaultCurrentDirectoryInExePath` nicht gefunden wurde, und war nicht Teil
der Prüfung. Das Verhalten prüft der Editor-Build unter Windows über den
Override in `-ws2focuspauseproof` und die echten Controller-Handler. Die
veröffentlichte Version 1.1.43, Tag `v1.1.43` und `Dist/Release-1.1.43`
bleiben unverändert.
