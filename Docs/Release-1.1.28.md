# Trefferrichtung, Boss-Aufgaben, Fusionsrezepte und Online-Direkt-IP – 1.1.28 (Windows und Android)

Branch `ws2/gamefeel-1.1.25-20261214`, Stand 15. Dezember 2026.

## Was neu ist

- **Trefferrichtung.** `AppendLocalDamageCuePaths` zeichnet den roten Bogen und
  den Pfeil jetzt 0,55 s (vorher 0,38 s). Das Ausblenden beginnt bei 35 % der
  Dauer statt bei 17 %; der Hurt-Flash bleibt bei 0,42 s.
- **Boss-Phasen.** `Content/Data/bosses.json` gibt jeder der 24 Phasen eine
  Aufgabe, ein Gegenmittel und eine Musterregel. `WS2BossPattern.cpp` setzt die
  Regeln um: `ringGap`/`edgeSafe` lassen einen Ringspeichen aus, `railGap` und
  `laserSafe` lassen einen Kreuzstrahl aus, `narrowFan`/`wideFan` ändern den
  Fächerwinkel, `stoneGap` lässt einen Steinplatz frei, `chargeSide` dreht den
  Charge um 25°. Die Boss-Anzeige zeigt Aufgabe und Gegenmittel; die
  Beschwörungen bleiben an die Phasen gebunden.
- **Fusionsrezepte.** `WS2WeaponFusion::DescribeRecipes` liefert alle fünf
  Rezepte mit Formel, Wirkung, Status, Fortschritt und fehlenden Zutaten.
  `FWS2FusionRecipeView` wird im HUD-State und im Koop-Row repliziert. Im Shop
  öffnet „Rezepte“ die Liste; „Ziel“ merkt ein Rezept, Shop-Karten zeigen
  `FUSION-BASIS`/`FUSION-ZUTAT`, die Statuszeile zeigt Fortschritt oder
  `BEREIT`, und die Auswahl zeigt vor dem Bestätigen `Wird: …` oder
  `Wird: Experiment`.
- **Online-Koop.** Titelmenü, Lobby und Hilfe heißen „MEHRSPIELER · ONLINE /
  LAN“. Der Gastgeber nutzt die vorhandene UDP-7777-Lobby; im Internet leitet
  er UDP 7777 am Router auf seinen PC weiter und nennt seine öffentliche IP.
  Der Gast gibt die öffentliche IP im Feld „Öffentliche IP oder LAN-Suche“ ein.
  Die LAN-Suche über UDP 7779 bleibt unverändert. `Packaging/Runtime/LAN_README.txt`
  beschreibt beide Wege. Es gibt kein Matchmaking und keinen Relay.

## Prüfstatus

- Editor-Build: `Result: Succeeded` (`Build/release_build_1.1.28.log`).
- Windows-Shipping und BuildCookRun: `BUILD SUCCESSFUL`,
  `RELEASE_BUILD_OK steps=3` (`Build/release_build_1.1.28.log`).
- Windows-Paket: `--verify` bestanden, 33 Dateien im Staging-Manifest
  (`Build/package_1.1.28.log`).
- Gezielte Automationstests: `WS2.UI.PlayMode.DirectChoice`,
  `WS2.Mutator.WeaponFusion.*`, `WS2.Boss.Warning.ViewportIngress`,
  `WS2.Combat.Boss.PartyDamage` – 7 Tests, alle `Success`.
- Vollständige Automation: 112 Tests, alle `Success`, 0 `Fail`
  (`Build/automation_full_1.1.28.log`).
- Android ARM64 Shipping (ETC2): `Android package verified`,
  Version 1.1.28, Versionscode 45, Paket `de.wiesbadensurvivors.ws2`,
  minSdk 26, targetSdk 36, v2-Signatur; `Tools/check_android_release.py`
  bestanden.
- Android-APK: 292.575.751 Bytes, SHA-256
  `13BDF975A7B0E8952B91A1EA8D08EA357971859C65BE92E89087C14DC8AF7DC1`;
  Build-Log `Build/android_1.1.28.log`.
- Sichtprüfung der neuen Shop-Rezeptliste und der Online-Lobby: nicht
  durchgeführt; nur Build und Automation.

## Bekannte Grenzen

- Online braucht eine erreichbare öffentliche IPv4-Adresse und eine
  Portfreigabe UDP 7777. CGNAT und DS-Lite blockieren den direkten Weg.
- Kein Test über zwei echte Netze und kein Android-Gerätetest.
- Kein Internet-Matchmaking, keine Konten, kein Relay.
- Die Boss-Aufgaben sind Hinweise und Musterregeln; eigene Arenazustände oder
  neue Gegner-KI für alle Konzeptphasen sind nicht enthalten.

## Pakete

| Datei | Byte | SHA-256 |
| --- | --- | --- |
| `WiesbadenSurvivors2-1.1.28.zip` | 449603720 | `1B2C5D5A45A6F61FAE73F45FE96F0B6AB3BB93E2E634443F050E164D13359B9B` |
| `WiesbadenSurvivors2-1.1.28-debug-symbols.zip` | 75202091 | `66523440E942A594B32EEF965A6DB3C7DCE83A71CD04A02C20130819E65AAF76` |
| `WiesbadenSurvivors2-1.1.28-engine-extras.zip` | 21828121 | `457A06FA549F417CA62E5E0ABFD97CBB363D23997E7A1A324D9FDF0C19E33982` |
| `WiesbadenSurvivors2-1.1.28.sha256` | 319 | `177F3AF43D45D447A8195C4CE945B9D968CB5F9824E5921DB07542263670445D` |
| `WiesbadenSurvivors2-1.1.28-Android-arm64.apk` | 292.575.751 | `13BDF975A7B0E8952B91A1EA8D08EA357971859C65BE92E89087C14DC8AF7DC1` |
