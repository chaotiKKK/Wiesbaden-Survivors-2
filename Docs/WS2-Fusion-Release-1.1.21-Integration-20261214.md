# Waffenfusion auf Release 1.1.21 – Integrationsstand (2026-12-14)

**Nicht freigegeben:** Kein Unreal-Build, keine Automation-Tests, kein LAN-/Gerätetest aus diesem Arbeitsbaum. VFX-Commits aus Release 1.1.21 (e3c86e7) wurden nicht erneut integriert.

## Arbeitsbaum

- Basiscommit: `e3c86e7` (`ws2/release-1.1.20-20261211`, Release 1.1.21).
- Neuer Branch: `ws2/weapon-fusion-on-release-1.1.21-20261214`.
- Neuer Pfad: `D:/WS2-Fusion-Release-1.1.21-20261214`.
- Bestehender Fusionszweig `ws2/weapon-fusion-mutator-20261211` (Commit `04a8577`) und seine Assets blieben unverändert erhalten.
- Gemeinsamer Release-Checkout `D:/WS2-Codex-Release-20261210` wurde nicht verändert.

## Integrierte Fusions-Commits (Cherry-Pick)

1. `eca705b` Add optional bounded weapon fusion mutator
2. `a93b964` Import and wire five Meshy fused weapons into the fusion system
3. `365eaea` Fusion review fixes: replicated recipe ID + cache key
4. `04a8577` Fusion: LOD, collision and texture optimization for fused weapons

## Konfliktlösung

- `Source/WS2Gameplay/Public/WS2Crowd.h`: Friend-Deklarationen beider Seiten behalten:
  - `friend class FWS2MeleeBalanceTest;` (Release-Seite)
  - `friend class FWS2FusionHitTest;` (Fusionsseite)

## Behobener Fehler: Mesh-Cache der Waffenslots

- Dateien:
  - `Source/WS2Gameplay/Public/WS2PlayerPawn.h`
  - `Source/WS2Gameplay/Private/WS2PlayerPawn.cpp`
  - `Source/WS2Gameplay/Private/WS2HeldWeapon.cpp`
- Problem: `UpdateCarriedWeaponPresentation` prüfte nur `CarriedWeaponIds[Slot]` gegen `LoadedCarriedWeaponIds[Slot]`. Bei gleicher Waffen-ID und neuem Rezept wurde das Slot-Modell nicht neu geladen. Bei getrennt eintreffender Replikation von `CarriedWeaponIds` und `CarriedFusionRecipeIds` konnte der Rezeptwechsel verloren gehen.
- Fix:
  - Neues Mitglied `TArray<FName> LoadedCarriedFusionRecipeIds;` (Initialisierung im Konstruktor).
  - Cache-Bedingung jetzt: `Id != LoadedCarriedWeaponIds[Slot] || RecipeId != LoadedCarriedFusionRecipeIds[Slot]`.
  - Beim Neuladen werden beide Werte aktualisiert.
  - `GetRenderedWeaponEmitter` akzeptiert Fusions-Cache-Schlüssel (`id|recipe`) statt nur der reinen ID. Damit fällt der gerenderte Mündungspunkt bei einer Fusion nicht auf den Fallback zurück.
  - Die importierten Fusionsmeshes haben keine Sockets. `WS2WeaponVisual::FusedEmitterLocal` setzt den Mündungspunkt deshalb auf den äußersten Punkt der längsten lokalen Mesh-Achse. Gerenderter und autoritativer Mündungspunkt nutzen denselben Wert.
  - Späte Rezeptreplikation: `UpdateWeaponPresentation` bildet den Cache-Schlüssel aus ID und Rezept und lädt das gehaltene Modell neu, sobald das Rezept eintrifft. Der Mündungspunkt nutzt danach wieder den gehaltenen Mesh-Transform.
  - Slot-Zuordnung: `UpdateWeaponPresentation` bestimmt den gehaltenen Slot jetzt über `ResolveWeaponSlot(Id, WeaponFireView.WeaponSlot)` statt über `IndexOfByKey`. Bei gleichen IDs wird damit der bevorzugte replizierte Slot und dessen Rezept gelesen, nicht der erste Treffer.
  - Doppelte Waffen-IDs: `AddOrUpgradeWeapon` verwendet einen vorhandenen Slot weiter; `ValidateInventory` lehnt doppelte Zutaten ab. Doppelte IDs sind damit nicht zulässig; die Slot-Auflösung bleibt trotzdem defensiv korrekt.

## Exakte geänderte Dateien (neu)

- `Source/WS2Gameplay/Public/WS2PlayerPawn.h`
- `Source/WS2Gameplay/Private/WS2PlayerPawn.cpp`
- `Source/WS2Gameplay/Private/WS2HeldWeapon.cpp`

## Tests und Prüfungen

- Python-Datenvertrag: `python -B -m unittest Tools.test_weapon_fusion_data -v` → 3 Tests bestanden.
- Quelltext-Wächter: `python -B -m unittest Tools.test_fusion_presentation_guards -v` → 3 Tests bestanden. Sie schlagen fehl, wenn der Mündungspunkt wieder nur die ID vergleicht, der Slot-Cache das Rezept ignoriert oder der gehaltene Slot wieder über `IndexOfByKey` läuft.
- `git diff --check` → sauber.
- Keine UE-Builds gestartet, weil ein anderer Freebuff-Laserzirkel-Build läuft.

## Build- und Testlauf 2026-12-14

Der Editor wurde geschlossen, danach lief genau ein Unreal-Prozess zur Zeit.

- Build 1: `WiesbadenSurvivors2Editor Win64 Development` → `Result: Succeeded` (35 Aktionen, 72,79 s).
- Build 2 nach dem neuen Test: `Result: Succeeded` (15 Aktionen, 75,83 s).
- Build 3 nach dem Sichtbarkeits-Fix im Test: `Result: Succeeded` (4 Aktionen, 7,06 s).
- Automation: `Automation RunTests WS2.Mutator.WeaponFusion` → 3 Tests, alle `Success`:
  - `WS2.Mutator.WeaponFusion.ActualStatus`
  - `WS2.Mutator.WeaponFusion.Contract`
  - `WS2.Mutator.WeaponFusion.PresentationCache` (neu)
- Der erste Lauf von `PresentationCache` schlug fehl, weil der Test das Mesh `HiddenInGame` ließ. Der Fix lag nur im Test: `SetHiddenInGame(false)` plus `SetVisibility(true, true)`. Danach grün.
- Python: 6 Tests bestanden (`Tools.test_fusion_presentation_guards`, `Tools.test_weapon_fusion_data`).
- `python Tools/check_cpp_balance.py`: balanced. `git diff --check`: sauber.
- Build-Logs: `Build/fusion-build-1.log`, `Build/fusion-build-2.log`, `Build/fusion-build-3.log`.
- Automation-Logs: `Build/fusion-automation-3.log`, `Build/fusion-automation-3-stdout.log`.

Der neue Test prüft konkret:
- `LoadedWeaponLook = "dart|dart_glut"` liefert einen gerenderten Mündungspunkt.
- Der Mündungspunkt folgt einer geänderten Held-Transform.
- Gleiche Waffen-ID `dart`, neue Rezept-ID `dart_glut` lädt das Slot-Modell neu.
- Doppelte IDs lösen über den bevorzugten Slot auf (`ResolveWeaponSlot("dart", 1) == 1`).

## Kurzer Editor-Lauf 2026-12-14

Ein kurzer Editor-Lauf mit `UnrealEditor-Cmd` prüfte nur `WS2.Mutator.WeaponFusion.PresentationCache`:

```text
Test Completed. Result={Success} Name={PresentationCache} Path={WS2.Mutator.WeaponFusion.PresentationCache}
Automation Test Queue Empty 1 tests performed.
```

Der Test läuft in einer echten `UWorld` mit den echten Meshes und dem echten Darstellungscode. Er ist kein manueller Spielstart mit Eingabe. Log: `Build/fusion-live-check-20261214.log`.

## End-to-End-Gameplay-Test 2026-12-14

Neuer Test: `WS2.Mutator.WeaponFusion.GameplayPath` in `Source/WS2Gameplay/Private/WS2WeaponFusionGameplayTest.cpp`.

Der Test fährt den echten Spielweg:

- echte `UWorld` mit `AWS2GameMode` als Auth-GameMode, `AWS2GameState`, `AWS2PlayerController` und `AWS2PlayerPawn`
- `StartRun()` und `OpenShop(false)`
- Inventar über `AddOrUpgradeWeapon` (Starter-Dart plus Flammer)
- Fusion über `AWS2GameMode::FuseShopWeapons` mit der echten Shop-Revision
- danach wird nur `CarriedFusionRecipeIds` verzögert gesetzt, wie bei getrennter Replikation

Geprüft:

- Die Waffe existiert und ist vor dem Rezept benutzbar.
- Nach dem späten Rezept ist das gehaltene Slot-Modell das echte Fusionsmesh, kein Fallback.
- Der Slot-Cache speichert die späte Rezept-ID.
- Der gerenderte Mündungspunkt sitzt am Mesh-Tip und bewegt sich gegenüber dem Starter-Mündungspunkt.
- Der autoritative Mündungspunkt nutzt ebenfalls den Fusions-Tip.
- Doppelte Dart-Slots entstehen nicht; ein zweiter Kauf wird blockiert.

Ergebnis des Gesamtlaufs:

```text
Test Completed. Result={Success} Name={ActualStatus}       Path={WS2.Mutator.WeaponFusion.ActualStatus}
Test Completed. Result={Success} Name={Contract}           Path={WS2.Mutator.WeaponFusion.Contract}
Test Completed. Result={Success} Name={GameplayPath}       Path={WS2.Mutator.WeaponFusion.GameplayPath}
Test Completed. Result={Success} Name={PresentationCache}  Path={WS2.Mutator.WeaponFusion.PresentationCache}
Automation Test Queue Empty 4 tests performed.
```

Build: `Result: Succeeded` (`Build/fusion-gameplay-build-4.log`). Test-Log: `Build/fusion-suite-final.log`. Nach dem Lauf läuft kein `UnrealEditor.exe`.

## Verbleibende Grenzen

- Kein UE-5.9-Compile/Link dieses Arbeitsbaums (Build nicht gestartet).
- Keine Ausführung der UE-Automation-Tests (`WS2.Mutator.WeaponFusion.Contract`, `WS2.Mutator.WeaponFusion.ActualStatus`, Checkpoint-/LAN-Tests).
- Keine LAN-/Reconnect-/Hostverlust- oder Android-Geräteprüfung.
- Mesh-Cache-Fix ist code-seitig begründet, aber nicht durch einen Automation-Test belegt; der bestehende Darstellungspfad (`UpdateWeaponPresentation`/`UpdateCarriedWeaponPresentation`) ist die relevante Stelle.
- Die sechs Waffenplätze (`FWS2ShopWeaponSlot::Count`) werden weiterhin über `CarriedWeapons`/`CarriedWeaponIds`/`CarriedFusionRecipeIds` mitgeführt; die Cache-Änderung gilt für alle Slots.

## Kommandos

```bash
cd /d/WS2-Fusion-Release-1.1.21-20261214
git status --short --branch
python -B -m unittest Tools.test_weapon_fusion_data -v
git diff --check
```

UE-Build (erst nach Freigabe, nicht parallel zu anderem Build):

```bash
"/d/Epic-Unreal/UE_5.9/Engine/Build/BatchFiles/Build.bat" WiesbadenSurvivors2Editor Win64 Development -project="D:/WS2-Fusion-Release-1.1.21-20261214/WiesbadenSurvivors2.uproject" -waitmutex
```

UE-Automation (nach erfolgreichem Build):

```bash
"/d/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "D:/WS2-Fusion-Release-1.1.21-20261214/WiesbadenSurvivors2.uproject" -unattended -nosplash -nullrhi -nosound -nop4 -ForceLogFlush -ExecCmds="Automation RunTests WS2.Mutator.WeaponFusion" -TestExit="Automation Test Queue Empty"
```

Keine Tags, Releases oder Änderungen am gemeinsamen Release-Checkout. Keine Veröffentlichung vor Abschluss der oben genannten Prüfungen.
