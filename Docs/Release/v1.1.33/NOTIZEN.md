# Steuerung, Touch und Lesbarkeit – 1.1.33 (Windows und Android)

Stand 17. Dezember 2026. 1.1.33 baut auf 1.1.32 auf.

## Was neu ist

- **Buttonmapping mit Geräte-Auswahl.** Der Bereich „BUTTONMAPPING“ hat Reiter
  für **Tastatur & Maus**, **Gamepad** und **Touch** (Touch nur im
  Touch-Layout). Wer eine Belegung antippt, wählt die neue Taste aus einer
  Liste statt „Taste drücken“. Bereits vergebene Tasten werden getauscht; die
  aktuelle Taste ist markiert, ungültige Maustasten sind für Bewegung und
  Pause deaktiviert. Die Auswahl schließt mit **Android-Zurück**, **ESC** und
  **Gamepad B**. Ohne offene Auswahl schließen Zurück und ESC weiterhin das
  Optionsmenü.
- **Gamepad-Layout.** Das Gamepad wird als sichtbares Layout gezeigt. Änderbare
  Tasten (Schulter links = Ausweichen, Gamepad Y = Fähigkeit) sind groß und
  antippbar; feste Tasten sind grau beschriftet. Das Layout steht auch auf der
  Seite „Steuerung“.
- **Touch-Layout und Android-Bedienung.** Die Touch-Vorschau zeigt Steuerkreuz
  und Tastencluster; ein Tipp auf eine Taste wechselt ihre Aktion. Android
  nutzt das Touch-HUD immer, auch mit angeschlossenem Gamepad oder Tastatur.
  Die Touch-Tasten sind größer (92 px / 108 px), die Pfeile sind einfache
  ASCII-Zeichen und lange Beschriftungen skalieren automatisch. Menüs, Shop
  und HUD haben größere Texte und einheitliche Karten; der Shop bleibt auf
  einem Schirm, und die HUD-Karten werden bei offenem Shop ausgeblendet.
- **Projektil-Kontur.** Dunkle Kontur hinter den Projektilen hält sie auf
  hellen Arena-Böden lesbar; runde Teile sind dünner, damit die Kontur nicht
  durch die farbige Fläche sticht.
- **Heldenvorschau.** Jasmin zeigt in der Vorschau ihren Hund Henry. Henry hat
  braunes Fell über ein eigenes Material und ist als Skeletal Mesh eingebunden.
- **Später Horden-Schub ab Welle 16.** Leichte und mittlere Horden erhalten ab
  Welle 16 zusätzlich +2,44 % HP je Welle (Welle 20: +12,2 %), zusätzlich zu
  +5 % HP je Welle ab Welle 13. Schwere Einzelziele bleiben auf der
  Basiskurve. Der Eintragstest und der Balance-Check sind angepasst.
- **Erhalten aus 1.1.32.** Späte Nahkampf-Horden, skalierende Splitterlinge,
  Schadenszahlen, Waffen- und Hordenbalance, bereinigtes Titelmenü und
  hellere Arena-Böden bleiben enthalten.

## Prüfstatus

- Editor-Build: `Result: Succeeded`.
- Windows Shipping und BuildCookRun: `RELEASE_BUILD_OK steps=3 attempts=3`,
  `BUILD SUCCESSFUL` (`Build/release_1.1.33_local.log`).
- Android ARM64 Shipping: `Android package verified` (Version 1.1.33,
  Versionscode 50).
- Update-Simulation 1.1.32 → 1.1.33: bestanden
  (`RELEASE_ALL_LOCAL_OK`, noch nicht veröffentlicht).
- Sichtbelege zum Buttonmapping, Gamepad-Layout und zur Touch-Vorschau wurden
  im Windows-Touch-Layout (1920 × 1080) geprüft. Die Auswahl schloss per ESC
  und per simuliertem Android-Zurück-Event (`Build/backclose_1.1.33/`).
- `python Tools/check_wave_balance.py`: Exit 0
  (`Build/check_wave_balance_1.1.33.log`).
- `python Tools/check_touch_controls.py`: Exit 0
  (`Build/check_touch_1.1.33.log`).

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
Sidecar und in `SHA256SUMS.txt` bei. Die Veröffentlichung ist mit Tag `v1.1.33`
auf GitHub erfolgt und über die API geprüft (7 Assets, Größe und SHA-256).

## Bekannte Grenzen

- **Kein Gerätetest für 1.1.33.** Das Xiaomi-Handy war während der Erstellung
  nicht an ADB angeschlossen. Buttonmapping, Gamepad-Layout und Touch-Größen
  wurden nur im Windows-Touch-Layout geprüft, nicht auf dem Handy.
- Der Horden-Schub ab Welle 16 ist über Quelltext, Test und Balance-Check
  belegt, aber nicht mit einem neuen menschlichen oder Proof-Bot-Lauf gemessen.
- Die Balance aus 1.1.32 stammt aus Proof-Bot-Läufen mit festen Seeds, nicht
  aus einem menschlichen Spieltest.

## Nachtrag 17.12.2026

- **Android-Gerätetest:** Poco F7 Pro (`f030379a`, Modell `24117RK2CG`,
  Android 17, 3200 × 1440), 1.1.33-APK (Code 50) über 1.1.32 installiert, keine
  FATAL-/ANR-Einträge. Buttonmapping-Tabs, Auswahl-Overlay, Schließen per
  Android-Zurück und Touch-Größe 100/115/130 % funktionieren.
- **Befunde:** Tab „Tastatur & Maus“ rechts abgeschnitten; Gamepad-Layout
  überlappt stark (Schulter-links-Button unter L-Stick/Back/Start, „Gamepad Y“
  unter X/B, „B Zurück“ läuft aus dem Chip); Touch-Vorschau und
  In-Game-Touch-Labels überlappen. Belege: `Build/android_1.1.33_device/`.
- **Proof-Bot 1.1.33:** Beide Läufe (Bollwerk ranged Seed 81201, Petra melee
  Seed 2026) gewinnen W20. Ranged identisch zum 1.1.32-Late-Surge-Lauf (3363
  Kills, HP 373,38, 1094,03 s); Melee mit neuem Headless-Kiting 4331 Kills,
  HP 339,00, 973,67 s, Schaden 1526,67. Roster-HP-Pool 1.146.515,5 →
  1.187.993,3 (+3,62 %); W16–W20 +2,16 % bis +10,84 % (W20-Min-HP 157,2 →
  176,4). Audit: `Build/playtest_horde_20261217/audit_final_v1133.txt`.
