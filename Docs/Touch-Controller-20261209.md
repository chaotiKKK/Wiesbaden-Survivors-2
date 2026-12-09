# Touch-Controller und Schelle-Taste (9. Dezember 2026)

Eigenständiger Arbeitsstand neben dem Hauptchat. Basis ist der veröffentlichte
Tag `v1.1.12` (Commit `4eda188`), nicht der laufende Hauptstand.

- Worktree: `C:/Users/HP/.codex/worktrees/ws2-touch-controller-20261209/WiesbadenSurvivors2`
- Branch: `ws2/touch-controller-20261209`
- Kein Unreal-Build, kein Paket, kein Release in diesem Lauf.

## Ergebnis

Android hat jetzt zusätzlich zu den zwei virtuellen Sticks eine eigene
Touch-Controller-Oberfläche. Sie ist im Spiel sichtbar und im Shop auf eine
große Y-Taste reduziert:

- Steuerkreuz oben/unten/links/rechts
- A, B, X, Y
- Schulter L und R
- Große Taste `Y · Schelle` im Shop/Wartekontext

Die Shop-Y ruft dieselbe Funktion wie Tastatur-Y und Gamepad-Y auf:
`AWS2PlayerController::RequestShopSlap()` → `ServerRequestShopSlap()` →
`AWS2GameMode::TryShopSlap()`. Damit bleiben Mehrspieler-Autorität,
145-cm-Distanz, Sichtlinie und 0,82-s-Abklingzeit unverändert. Der Empfänger
bekommt weiterhin roten Blitz, Kamerawackeln und Ton über
`ClientPlayShopSlap()`.

Auf Windows löst zusätzlich die mittlere Maustaste die Schelle aus. Tastatur-Y
und Gamepad-Oben bleiben unverändert gebunden.

## Standardbelegung

| Kontrolle | Aktion | Anzeige |
|---|---|---|
| Steuerkreuz oben | `MoveUp` | Vorwärts |
| Steuerkreuz unten | `MoveDown` | Rückwärts |
| Steuerkreuz links | `MoveLeft` | Links |
| Steuerkreuz rechts | `MoveRight` | Rechts |
| Taste A | `Fire` | Feuern |
| Taste B | `ShopClose` | Schließen |
| Taste X | `Ability` | Fähigkeit |
| Taste Y | `Slap` | Schelle |
| Schulter L | `Evade` | Ausweichen |
| Schulter R | `ShopReroll` | Neuwürfeln |

Jede Kontrolle ist in den Einstellungen unter **Touch-Steuerung** umbelegbar.
Die Zeile zeigt die aktuelle Aktion; ein Tippen schaltet zur nächsten
kompatiblen, noch nicht vergebenen Aktion weiter. Das Steuerkreuz nimmt nur
Bewegungsaktionen an, die Tasten und Schultern nur Spiel-, Shop- und
Pausenaktionen.

## Persistenz

`GGameUserSettingsIni`, Sektion `[WS2.Touch]`:

```ini
[WS2.Touch]
Enabled=True
SizePercent=100
MarginPercent=2
LeftHanded=False
Control_DPadUp=MoveUp
Control_DPadDown=MoveDown
Control_DPadLeft=MoveLeft
Control_DPadRight=MoveRight
Control_FaceA=Fire
Control_FaceB=ShopClose
Control_FaceX=Ability
Control_FaceY=Slap
Control_ShoulderL=Evade
Control_ShoulderR=ShopReroll
```

`Load()` prüft jeden Wert gegen die erlaubten Aktionen, korrigiert Dubletten
und klemmt Größe (85/100/115/130 %) und Rand (0/2/4/6 %) auf gültige Stufen.
Ungültige oder fehlende Werte fallen auf die Standardbelegung zurück.

## Anpassung an Bildschirm und Safe Areas

- Die Oberfläche liegt in einer `SSafeZone`, also innerhalb der vom Gerät
  gemeldeten sicheren Fläche (Notch, Gestenleiste).
- Beide Bediengruppen enden bei 58 % der Bildschirmhöhe. Darunter liegt der
  virtuelle Stick (Mitte 15 % / 77 %). Die Gruppen überdecken den Stick nicht.
- Größe 85–130 %, Rand 0–6 %, Rechts- oder Linkshänder-Layout (vertauschte
  Gruppen).
- Im Shop wird nur die große Y-Taste oben rechts gezeigt. Die Shop-Karten
  bleiben frei.
- In Menü, Pause, Chat und nach dem Run-Ende wird die Oberfläche entfernt. Im
  Shop wird der Stick deaktiviert; ein noch gehaltener D-Pad-Finger wird
  gelöscht.

## Geänderte Dateien

Neu:

- `Source/WS2Gameplay/Public/WS2TouchControls.h`
- `Source/WS2Gameplay/Private/WS2TouchControls.cpp`
- `Source/WS2Gameplay/Private/WS2TouchControlsTest.cpp`
- `Tools/check_touch_controls.py`
- `Docs/Touch-Controller-20261209.md`

Angepasst (kleine, klar abgegrenzte Stellen):

- `Source/WS2Gameplay/Private/WS2PlayerController.cpp`
  - Include, Mittelklick-Bindung neben Y/Gamepad-Y
  - `UseMobileTouchLayout()` nutzt `WS2Touch::IsTouchLayoutRequested()`
  - `Tick()` ruft `ApplyTouchMovement()`
  - `ReleaseMobileTouchControls()` / `UpdateMobileTouchControls()` ersetzt
  - neue Methoden `RebuildMobileTouchControls()`, `HandleTouchAction()`,
    `IsTouchActionEnabled()`, `ApplyTouchMovement()`
  - Optionsmenü: Karte „TOUCH-STEUERUNG“ (nur auf Touch-Geräten bzw. in
    Dev-Builds mit `-ws2touchcontrols`)
- `Source/WS2Gameplay/Public/WS2PlayerController.h`
  - Include, vier Methoden, Mitglieder für Layout, Hold-State und Overlay
- `Source/WS2Gameplay/Private/WS2PlayerPawn.cpp` / `Public/WS2PlayerPawn.h`
  - `SetTouchMovement()` ersetzt die Bildschirm-Eingabe für einen Frame
- `Source/WS2Gameplay/Private/WS2GameState.cpp`
  - Shop-Hinweis nennt Touch-Y und mittlere Maustaste

`WS2Gameplay.Build.cs` braucht keine Änderung: `Slate`, `SlateCore`,
`InputCore` und `WS2UI` sind bereits Abhängigkeiten.

## Tests

Native Automation-Tests in `WS2TouchControlsTest.cpp`:

| Test | Prüft |
|---|---|
| `WS2.Input.Touch.LayoutDefaults` | 10 Kontrollen, eindeutige und kompatible Standardaktionen, Y = Schelle |
| `WS2.Input.Touch.Sanitize` | Größen-/Randstufen, ungültige Aktion, Dubletten, vollständig kaputtes Layout |
| `WS2.Input.Touch.Config` | Persistenz-Roundtrip, ungültige Texte und Werte |
| `WS2.Input.Touch.NextAction` | Umbelegen bleibt kompatibel und eindeutig |
| `WS2.Input.Touch.SlapGate` | Shop-/Warte-/Level-Up-/Menü-/Pause-Sperre, Mittelklick |
| `WS2.Input.Touch.MultiTouch` | zwei Finger diagonal, einzelnes Loslassen, gleiche Taste doppelt, Unterlauf |

Bauen und starten (nicht in diesem Lauf ausgeführt):

```text
"C:/Program Files/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" WiesbadenSurvivors2Editor Win64 Development -Project="<worktree>/WiesbadenSurvivors2.uproject"
"D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" WiesbadenSurvivors2.uproject -ExecCmds="Automation RunTests WS2.Input.Touch" -TestExit="Automation Test Queue Empty" -unattended -nosplash -nullrhi -log
```

Statisches Gate (in diesem Lauf ausgeführt):

```text
python Tools/check_touch_controls.py
git diff --check
```

## Nicht geprüft und offene Grenzen

- **Kein Unreal-Build und kein Automation-Lauf in diesem Lauf.** Zum Zeitpunkt
  der Änderung lief ein fremder Unreal-Build (`cl.exe`, `UnrealEditor-Cmd.exe`,
  UBT-Mutex). Nach AGENTS.md darf kein zweiter Build gestartet werden. Die
  C++-Tests sind deshalb geschrieben, aber nicht ausgeführt.
- **Kein Android-Gerät und kein Screenshot.** Die Ansicht auf einem echten
  Telefon, die Safe-Area-Werte des Geräts und das Verhalten bei sehr kleinen
  Displays sind offen.
- **Mittelklick auf Windows nicht im Spiel getestet.**
- **Mehrfingertouch nicht auf Hardware getestet.** Der Hold-State ist mit
  Zählern pro Aktion gegen Doppelpressung und Unterlauf abgesichert; Slate
  verteilt getrennte Finger auf getrennte Buttons.
- Die Gruppen enden bei 58 % der Höhe. Falls ein Gerät eine deutlich größere
  Stick-Trefferfläche meldet als der Engine-Standard, kann die Unterkante
  nachjustiert werden. Das ist eine Hardware-Frage, keine Logikfrage.
- Die Shop-Y ist nur aktiv, wenn der eigene Einkauf fertig ist
  (`bWaitingForShopPeers`), genau wie Tastatur- und Gamepad-Y. Vorher zeigt sie
  den Hinweis „Nach dem Einkauf am Mitspieler“.

## Konflikte mit Hauptchat und Android-Installer-Chat

- `PlayerController.cpp` ist der einzige stark umkämpfte Ort. Die Änderungen
  liegen in vier Blöcken: Include/Bindung, `UseMobileTouchLayout`, die beiden
  Touch-Funktionen und die Optionskarte. Der Hauptstand hat laut `git diff`
  bereits andere Änderungen in derselben Datei. Beim Zusammenführen diese
  Blöcke einzeln übernehmen, nicht die ganze Datei.
- `WS2GameState.cpp`: eine Zeile im Shop-Hinweis.
- `WS2PlayerPawn`: zwei Methoden, keine Signaturänderung an bestehenden
  Funktionen.
- `WS2Settings.cpp/.h`: **nicht** angefasst. Die Touch-Belegung hat eine eigene
  Sektion und eigene Dateien, damit die Tastenbelegung des Hauptchats nicht
  kollidiert.
- Android-Installer: keine Gradle-, Manifest-, SDK- oder `Build.cs`-Änderung.
  Ein neuer Build nimmt die neuen `.cpp`-Dateien automatisch mit. Es gibt keine
  neue Abhängigkeit und keine neue Permission.

## Übergabe an Codex/Hauptchat

Meldung zum Weitergeben (Kurzfassung):

> Branch `ws2/touch-controller-20261209` im Worktree
> `C:/Users/HP/.codex/worktrees/ws2-touch-controller-20261209/WiesbadenSurvivors2`,
> Branch-Spitze `ws2/touch-controller-20261209`, Basis Tag `v1.1.12`. Neu: Touch-Controller (Steuerkreuz,
> A/B/X/Y, L/R) plus grosse Shop-Y, die unverändert über RequestShopSlap →
> ServerRequestShopSlap → TryShopSlap läuft (145 cm, Sichtlinie, 0,82 s).
> Windows-Mittelklick zusätzlich. Keine Änderung an WS2Settings, Build.cs,
> Manifest oder Gradle. Bitte die vier PlayerController-Blöcke einzeln
> übernehmen; Editor bauen und `Automation RunTests WS2.Input.Touch` fahren.
> Kein UE-Build in diesem Lauf (fremder Build aktiv), kein Android-Test.

1. Branch `ws2/touch-controller-20261209` prüfen und die vier Blöcke in
   `WS2PlayerController.cpp` übernehmen.
2. Editor bauen, danach `Automation RunTests WS2.Input.Touch` ausführen.
3. Auf Windows `-ws2touchcontrols` starten, Layout prüfen, dann im Shop mit der
   mittleren Maustaste eine Schelle gegen einen zweiten lokalen Prozess testen.
4. Auf Android installieren, Shop öffnen, Y drücken, Empfänger-Feedback und
   145-cm-Grenze prüfen.
5. Erst dann Version/Release anfassen.
