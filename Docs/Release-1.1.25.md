# Spielgefühl-Kandidat 1.1.25 (Windows und Android)

Stand 14. Dezember 2026. Kandidat aus dem Branch
`ws2/gamefeel-1.1.25-20261214`: Commit `700c9e1` (Spielgefühl,
aus der Codex-Sitzung übernommen) und Commit `a1d625a` (Behebung
eines Buildfehlers). Ausgangspunkt ist der veröffentlichte Stand
1.1.24 (`b56a7b8`).

## Neu in 1.1.25

- **Ausweichen:** Ein Tastendruck bis 120 ms vor Ende der Abklingzeit
  wird angenommen und ausgelöst, sobald die Abklingzeit endet. Die
  Richtung kommt vom zuletzt gehaltenen Stick-Stand. Pause, Chat, Shop
  und Niederlage verwerfen den gespeicherten Druck. Ein Druck löst nur
  ein Ausweichen aus. Beleg: `WS2.Movement.BufferedEvadeAndLanInput`.
- **LAN-Bewegung:** Richtungswechsel und Stopp gehen sofort an den Host
  und werden im nächsten Bild einmal wiederholt. Bei gleichbleibender
  Bewegung folgen höchstens 20 Auffrischungen pro Sekunde. Ein stehender
  Spieler sendet nichts.
- **Darstellung:** Gegnerkörper, Bodenschatten, Projektile und
  Waffeneffekte werden in Gruppen an Unreal übergeben. Ändert sich die
  Anzahl, passt Unreal nur das Ende der Gruppe an. Der LAN-Host behält
  beim Senden die Restzeit des letzten Bilds. Im Solospiel entfallen
  diese Netzwerkdaten. Die Schwebeanimation der Bosse hat eine stabile
  Phase.
- **Waffentakt:** Schussabstände laufen über `WS2WeaponCadence`. Ein
  verspätetes Bild löst keinen Nachholschuss aus. Der Dart-Vorlauf
  überlappt mit dem Ende des Intervalls. Beleg:
  `WS2.Combat.WeaponCadence`.
- **Version:** 1.1.25, Android-Versionscode 42 (vorher 41). Der
  veröffentlichte Stand 1.1.24 bleibt unverändert.

## Prüfungen

- Umgebung: `python Tools/check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9`
  meldet `UE59_BUILD_ENV_OK`.
- Editor-Build:
  `python Tools/release_build.py --version 1.1.25 --step editor --ue-root D:/Epic-Unreal/UE_5.9`
  meldet `PASS  editor`, UnrealBuildTool meldet `Result: Succeeded`.
  Log: `Build/release_editor.log`.
- Automation: 13 Tests, alle `Success`. Filter:
  `WS2.Movement.+WS2.Combat.WeaponCadence+WS2.Combat.EnemyMotion.+WS2.Combat.Evade.+WS2.Combat.Dart.+WS2.Combat.WeaponEffects.+WS2.Combat.ProjectileMotion.+WS2.Combat.EnemyDefeat.+WS2.Combat.SpatialGrid.+WS2.Combat.Impact.`
  Darin sind die zwei neuen Tests und die Kampf-, Waffen- und
  Bewegungsprüfungen. Beleg: `Build/automation-1.1.25.log`.
- Der erste Editor-Build brach ab: `WS2TitleInvasionAlpha.cpp` und
  `WS2TitleInvasionPreview.cpp` hatten gleich benannte Helfer im
  anonymen Namensraum. Durch die neuen Quelldateien legte
  UnrealBuildTool beide Dateien in ein Unity-Blob, dadurch kam es zur
  Doppeldefinition. Die Helfer der Invasionsvorschau haben jetzt eigene
  Namen. Danach lief der Build durch.

## Nicht geprüft

- Kein Shipping-Build und kein BuildCookRun, also kein Windows-Paket und
  keine Android-APK.
- Kein Lauf aus einem Paket, kein Gerätetest auf Android, kein
  LAN-Test mit zwei Geräten.
- Keine Sichtprüfung der neuen Darstellung im laufenden Spiel, also
  keine Aussage zu Bildern pro Sekunde.
- Nicht veröffentlicht. Kein Tag, kein GitHub-Release, kein Upload.

## Nächster Schritt

1. Sichtprüfung im Editor: Ausweichen an der Abklingzeitgrenze,
   Richtungswechsel im LAN, Gegner in großer Zahl, Dart-Serie.
2. Danach Shipping-Build und Paketpaar über `Tools/package_lan_pair.py`.
3. Erst nach bestandener Prüfung Tag und Release auf GitHub.
