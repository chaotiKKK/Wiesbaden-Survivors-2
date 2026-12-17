# Steuerung, Touch und Lesbarkeit – 1.1.33 (Windows und Android)

Stand 17. Dezember 2026. 1.1.33 baut auf dem veröffentlichten 1.1.32 auf und
bündelt die Änderungen seit diesem Release: Buttonmapping mit Auswahl und
Gamepad-Layout, Touch- und UI-Größen, Projektil-Konturen, die Heldenvorschau
mit Henry sowie den späten Horden-Schub ab Welle 16.

## Änderungen

- **Buttonmapping.** Vier Geräte-Reiter: Tastatur & Maus, Gamepad und Touch
  (Touch nur bei aktivem Touch-Layout). Ein Tipp auf eine Belegung öffnet ein
  zentriertes Auswahl-Overlay mit Tasten-Grid (A–Z, 0–9, Leertaste, Umschalt
  links, Strg links, Maus links/rechts; Gamepad: Y, X, LB, RB, LT, RT, linke
  und rechte Sticks). Die aktuelle Taste ist gold markiert; bereits vergebene
  Tasten werden getauscht; Maustasten sind für Bewegung und Pause deaktiviert.
  Die Auswahl schließt mit Android-Zurück, ESC und Gamepad B. Ohne offene
  Auswahl schließen Zurück/ESC weiterhin das Optionsmenü.
- **Gamepad-Layout.** `WS2TitleMenu::MakeGamepadLayout` zeichnet ein
  Controller-Layout mit festen (grauen) Tasten und konfigurierbaren Tasten:
  Schulter links = `PadEvade` (Ausweichen), Gamepad Y = `PadAbility`
  (Fähigkeit). Im Options-Gamepad-Tab sind diese Tasten antippbar und öffnen
  die Tastenauswahl; die Seite „Steuerung“ zeigt das Layout oben read-only.
- **Touch-Layout.** `WS2Touch::MakeSettingsSection` zeigt oben eine Vorschau
  mit Steuerkreuz und Face-Cluster; ein Tipp wechselt die Aktion der Taste.
  Android nutzt das Touch-HUD immer (`SupportsTouchInput` oder
  `GetUseVirtualJoysticks`), auch mit angeschlossenem Gamepad/Tastatur. Die
  Touch-Tasten sind auf 92 px (DPad) und 108 px (Face) vergrößert; Pfeile sind
  ASCII (`^`, `<`, `>`, `v`); Beschriftungen skalieren per `SScaleBox` nach
  unten. Shop-Tasten bleiben bei 176 px.
- **Größere Menüs und HUD.** Titel-, Lobby-, Options- und Shop-Buttons sowie
  Texte sind im Touch-Layout größer. `WS2InterfaceStyle` stellt gemeinsame
  `Panel()`- und `Card()`-Pinsel bereit; Buttons werden einmalig gecacht.
  Der Shop nutzt 1500 px Breite und 48 px Innenabstand; die HUD-Karten sind
  bei offenem Shop ausgeblendet, das Touch-Laufmenü ebenfalls. Die mobilen
  HUD-Texte (Waffe, Held, HP, Gruppe) sind größer; Fähigkeits-, Ausweich- und
  Meta-Zeile bleiben auf Touch kompakt ausgeblendet.
- **Projektil-Kontur.** `WS2FriendlyProjectileRender` legt hinter jedes
  Projektil eine leicht größere, fast schwarze Kontur (`OutlineLayerOffset`
  100000, unlit `ProjectileOutlineColor`). Runde Teile haben nur 0,4 Tiefe,
  damit die Kontur nicht durch die farbige Fläche sticht; der Layer-Abstand
  beträgt 6.
- **Heldenvorschau.** `WS2HeroPreview` lädt für Jasmin Henrys Skeletal Mesh
  (`/Game/Art/Invasion/Meshy/Henry/SK_Henry`) und setzt ihn seitlich neben die
  Heldin. `ApplyHenryFurMaterial` tönt Henry braun über `M_WS2WeaponTint`
  (Skeletal-Mesh-Nutzung im Material und im Generator aktiviert). Die
  Touch-Vorschau ist auf 320 px vergrößert (Render-Target 384).
- **Später Horden-Schub.** `WS2WaveCadence::EnemyHealthScaleFor` multipliziert
  für Gegner mit Basis-HP <= 100 ab Welle 16 zusätzlich mit
  `1 + 0.0244 * (Welle - 15)` (Welle 20: ×1,122). Die bestehende Stufe ab
  Welle 13 (`+5 %/Welle`) bleibt; schwere Einzelziele bleiben auf der
  Basiskurve. `WS2WaveEntryTest` prüft Welle 15 (×1,15) und Welle 20 (>×1,55);
  `Tools/check_wave_balance.py` bildet den Schub nach.
- **Proof-Bot.** `WS2CampaignProof` erlaubt im Headless-Lauf Melee-Cues ohne
  Viewport, weicht um Gegnergruppen und Wände aus und kann Schildquellen
  bevorzugen. Das betrifft nur Proof-Läufe, nicht das Spiel.
- **Tasten-Namen.** `WS2Settings::KeyName` liefert deutsche Namen für Trigger
  und Sticks (Trigger links/rechts, Stick links/rechts); `KeyDisplay` nutzt
  die Funktion.

## Prüfstatus

- Editor-Build: `Result: Succeeded`
  (`Build/build_backclose.log`).
- Windows Shipping, Editor und BuildCookRun:
  `RELEASE_BUILD_OK steps=3 attempts=3 waited=0s` (`BUILD SUCCESSFUL`),
  Ausgabe `Dist/Release-1.1.33/Windows/WiesbadenSurvivors2.exe`
  (`Build/release_all_1.1.33_local.log`).
- Android ARM64 Shipping: `Android package verified`
  (`D:/WS2-Android-1.1.33/WiesbadenSurvivors2-Android-arm64.apk`, Version
  1.1.33, Versionscode 50, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36).
- Update-Simulation 1.1.32 → 1.1.33: bestanden, Download und Installation
  geprüft (`RELEASE_ALL_LOCAL_OK`, noch nicht veröffentlicht).
- `Tools/check_wave_balance.py`: Exit 0
  (`Build/check_wave_balance_1.1.33.log`).
- `Tools/check_touch_controls.py`: Exit 0 (`Build/check_touch_1.1.33.log`);
  die Prüfung akzeptiert jetzt die konfigurierte `ShopSlap`-Bindung und prüft
  den Standardwert `EKeys::Y` separat.
- Sichtbelege im Windows-Touch-Layout (1920 × 1080): Buttonmapping-Tabs,
  Gamepad-Layout, Touch-Vorschau, Tastenauswahl für Tastatur und Gamepad,
  Steuerungsseite sowie Schließen per ESC und simuliertem Android-Zurück
  (`C:/Users/HP/AppData/Local/Temp/ws2_ui_review/`).
- `Tools/package_windows_release.py --version 1.1.33 --check-docs`:
  `DOC_ARTIFACTS_OK` (`Build/check_docs_1.1.33.log`).
- `Tools/package_windows_release.py --version 1.1.33 --verify`: bestanden
  (`Build/package_verify_1.1.33.log`).
- `Tools/check_android_release.py --version 1.1.33`: `ANDROID_ARTIFACT_OK`
  (`Build/check_android_1.1.33.log`).
- `Tools/check_release_workflow.py`: `RELEASE_WORKFLOW_PREFLIGHT_OK`
  (`Build/check_release_workflow_1.1.33.log`); `Tools/test_release_flow.py`: 72
  Tests bestanden (`Build/test_release_flow_1.1.33.log`).

## Pakete

| Datei | Byte | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.33.zip` | 454.252.841 | `7C1142725CFCA5AB950ACC1AB4398F591E5051D111CF187554F36A24EB7F07FE` |
| `WiesbadenSurvivors2-1.1.33-debug-symbols.zip` | 74.929.567 | `4778AFE635BDAD5BAEF9C45F0068AE9C577CCA855726568CC730C1C16F6081A7` |
| `WiesbadenSurvivors2-1.1.33-engine-extras.zip` | 21.828.121 | `A9B2FC58E1AA842690BA74E539364AC974B3993FE4AB645B74EEF0D2A6F1FA5D` |
| `WiesbadenSurvivors2-1.1.33.sha256` | 319 | `A75C4F34F9CDECA966D3E99A686A591F0962EDB7502C2339E40E7A48993F2B8C` |
| `WiesbadenSurvivors2-1.1.33-Android-arm64.apk` | 297.341.943 | `C1B61184234BEED87C5445D4793FB4CB2E7DF585B28958E5EFD7B0B9D58C518B` |

Android: Versionscode 50, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
targetSdk 36. Auf GitHub heißen die Uploads
`WiesbadenSurvivors2-1.1.33-Windows-x64.zip` und
`WiesbadenSurvivors2-1.1.33-Android-arm64.apk`; die Prüfsummen liegen als
Sidecar und in `SHA256SUMS.txt` bei.

## Veröffentlichung

- `RELEASE_ALL_OK v1.1.33 published and verified (7 assets)`
  (`Build/release_all_1.1.33_publish.log`, Exit 0).
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.33
- Sieben Assets über die API geprüft: Größe und SHA-256 stimmen mit den lokalen
  Dateien überein (Windows, Android, Debug-Symbole, Engine-Extras, Prüfsummen).

## Nachtrag 17.12.2026: Gerätetest und Proof-Bot

- **Android-Gerätetest auf dem Poco F7 Pro** (`f030379a`, Modell `24117RK2CG`,
  Android 17, 3200 × 1440): 1.1.33-APK (Code 50) über 1.1.32 installiert, keine
  FATAL-/ANR-Einträge. Buttonmapping-Tabs, Auswahl-Overlay, Schließen per
  Android-Zurück und Touch-Größe 100/115/130 % funktionieren.
- **Befunde:** Der Tab „Tastatur & Maus“ ist rechts abgeschnitten. Das
  Gamepad-Layout überlappt stark (Schulter-links-Button unter L-Stick/Back/Start,
  „Gamepad Y“ unter X/B, „B Zurück“ läuft aus dem Chip). Touch-Vorschau und
  In-Game-Touch-Labels überlappen (Schelle/Ausweichen/Fähigkeit/Schießen/
  Neuwerfen, Vorwärts/Rückwärts). Belege: `Build/android_1.1.33_device/`.
- **Proof-Bot 1.1.33:** Frische Läufe in
  `Build/playtest_horde_20261217/final_v1133/` (Bollwerk ranged Seed 81201,
  Petra melee Seed 2026, 60 Hz, 20 Wellen): beide Sieg W20. Ranged identisch zum
  1.1.32-Late-Surge-Lauf (3363 Kills, HP 373,38, 1094,03 s); Melee mit neuem
  Headless-Kiting 4331 Kills, HP 339,00, 973,67 s, Schaden 1526,67 (vorher
  8261,84). Roster-HP-Pool 1.146.515,5 → 1.187.993,3 (+3,62 %); W16–W20
  +2,16 % bis +10,84 % (W20-Min-HP 157,2 → 176,4). Audit:
  `Build/playtest_horde_20261217/audit_final_v1133.txt`.

## Bekannte Grenzen

- Die oben genannten Layout-Befunde auf dem Handy (Tab-Text abgeschnitten,
  Gamepad-Layout und Touch-Labels überlappend) sind in 1.1.33 nicht behoben.
- Der GitHub-Workflow `windows-release.yml` bleibt auf dem selbst gehosteten
  `unreal-5.8`-Runner stehen und wurde nicht ausgeführt; gebaut und
  veröffentlicht wurde lokal mit UE 5.9 über `Tools/release_all.py`.
