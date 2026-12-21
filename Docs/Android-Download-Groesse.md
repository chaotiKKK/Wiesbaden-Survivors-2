# Android-Download: Groesse, Messung und Budget (Stand 1.1.48, 19. Dezember 2026)

Gemessen mit `python Tools/check_download_size.py --version 1.1.48` an der
veroeffentlichten APK `Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk`
(323.181.171 Bytes, SHA-256 `861A92A1…8CE6`). Die Zahlen sind aus dem Paket
gelesen, nicht geschaetzt.

## Womit die 323,2 MB ankommen

| Teil | Bytes | MB | Hinweis |
|---|---:|---:|---|
| `assets/main.obb.png` (Spieldaten) | 242.105.190 | 242,1 | in der APK unkomprimiert gespeichert |
| `lib/arm64-v8a/libUnreal.so` | 75.621.374 | 75,6 | unkomprimiert 194,7 MB, in der APK gepackt |
| `classes*.dex` | 4.081.636 | 4,1 | |
| `resources.arsc` + `res/` | 786.068 | 0,8 | |
| weitere `lib/*.so` | 455.632 | 0,5 | swappy, vkquality, psoservice |
| Rest | 26.085 | 0,0 | |

## Was in den Spieldaten steckt (203,5 MB gepackte Spielinhalte)

| Ordner (gekocht) | MB | davon unkomprimiert | Bemerkung |
|---|---:|---:|---|
| `Art/Invasion/Meshy` | 63,4 | 6,4 | Helden, Gegner, Henry: `T_Normal.ubulk` je 5,6 MB, `T_Base` je 2,1–2,4 MB |
| `Art/Audio/Music` | 28,6 | 28,6 | drei Titel, je 9,0–10,2 MB, alle unkomprimiert |
| `Art/Weapons/Fused` | 22,1 | 0,0 | |
| Shader-Code | 10,8 | 10,8 | |
| `Art/Arena/Warmerdamm` | 10,0 | 0,0 | |
| `Engine/Content/EngineMaterials` | 7,8 | 1,2 | u. a. `FastBlueNoise` 2,1 MB, `New_LUT` 2,8 MB |
| `Art/Weapons/Starter` | 4,1 | 0,3 | |
| `Art/Arena/OpenGround` | 3,7 | 0,0 | |
| `Engine/Plugins/Interchange` | 3,1 | 0,0 | Plugin-Inhalt, zur Laufzeit nicht gebraucht |
| `Art/Brandmauer/shield_automaton` | 2,7 | 0,0 | |

In der `main.obb.png` liegen ausserdem `WiesbadenSurvivors2-Android_ETC2.pak`
(28,8 MB), `global.ucas` (3,8 MB) und `Engine/Content/SlateDebug/Fonts/LastResort.ttf`
(5,4 MB).

## Budget-Regel

- `Tools/check_download_size.py` prueft die APK gegen **350.000.000 Bytes**
  (Warnung ab 335.000.000). 1.1.48 hat 26,8 MB Luft.
- `Tools/check_android_release.py` bricht mit `ANDROID_ARTIFACT_FAILED` ab, wenn
  die APK ueber dem Budget liegt.
- `Tools/release_all.py` faehrt den Bericht nach dem Paketieren als Schritt
  `download size` und bricht vor Upload und Simulation ab, wenn er scheitert.
- Budget absichtlich aendern: `APK_BUDGET_BYTES` in `Tools/check_download_size.py`.
  Fuer einen einmaligen Lauf: `--max-apk-mb <n>`.

## Moegliche Verkleinerungen (noch nicht umgesetzt, brauchen Cook)

Rangfolge nach erwarteter Wirkung je Aufwand; die Wirkung ist geschaetzt, nicht
gemessen — erst ein neuer Android-Cook belegt sie.

1. **Normal-Maps der Meshy-Figuren auf 1024 statt 2048.** Acht `T_Normal.ubulk`
   gehoeren zum Charakterpaket; sieben davon sind 3,3–5,6 MB gross (zusammen
   35,7 MB), das achte (`Getraenkekisten`) 1,0 MB. Halbe Kantenlaenge spart grob
   25 MB in der APK. Aufwand: Import-Einstellung, kein Code.
2. **Musik komprimieren.** 28,6 MB liegen unkomprimiert im Inhalt. Niedrigere
   Bitrate oder anderes Format spart grob 20 MB. Aufwand: Sound-Assets neu
   importieren; die Hoerbarkeit muss am Geraet geprueft werden.
3. **Engine-Ballast nicht mitkochen.** `Interchange`-Plugin-Inhalt, `New_LUT`,
   `FastBlueNoise` und `LastResort.ttf` sind zusammen rund 13 MB, die das Spiel
   nicht braucht. Aufwand: Ausschluss beim Kochen, muss ein neuer Cook belegen.
4. **Fused-Waffen-Texturen pruefen.** 22,1 MB fuer fuenf Waffen; 1024er-Texturen
   waeren hier ebenfalls moeglich.

Nicht wirksam ohne neuen Cook und deshalb offen: Das `main.obb.png` muss laut
Android-Paketierung unkomprimiert in der APK liegen bleiben; die APK erneut mit
Deflate zu packen bringt nur wenige MB und ist nicht noetig.

## Abgrenzung

Der Windows-Delta `1.1.47 → 1.1.48` ist 474,9 MB gross (voller Download
479,4 MB). Er enthaelt die ganze `WiesbadenSurvivors2-Windows.ucas` (374,2 MB
gepackt) und die Shipping-EXE (74,1 MB gepackt), weil beide bei jedem Build neu
entstehen. Ein Datei-Delta hilft dort nicht; nur ein Block-Delta wuerde wirken.
Das betrifft Windows, nicht den Android-Download.

## Rang-9-Telefonabnahme (Nachtrag 21. Dezember 2026)

- **Sichtpruefung:** die 1024er-Texturen der Meshy-Figuren und Fused-Waffen sind
  am Telefon noch nicht gesichtet (im Rang-9-Lauf am 21. Dezember 2026 nicht
  geoeffnet).
- **Geraetepruefung:** Android-Geraeteabnahme (Rang 2) und Testrunde mit
  Menschen (Rang 1) bleiben extern offen. Die Rang-9-Telefonabnahme mit dem
  Branch-Build 1.1.54 ist am 21. Dezember 2026 durchgefuehrt
  (`ANDROID_ARM64_ACCEPTANCE_OK`, Update 1.1.53->1.1.54 per adb inkl.
  Datenpruefung, 30-min-Dauerlauf, 12 Screenshots (3 Skript, 9 eigene)); Lauf 2
  mit gehaertetem FPS-Gate (Historie) und Lauf 3 mit dem finalen Skript (kein
  `gfxinfo`-Fallback) ebenfalls `ANDROID_ARM64_ACCEPTANCE_OK` (Exit 0, alle 13
  Checks `true`, `errors=[]`, 167 von 181 Proben aus fortgeschriebener
  `Perf.json`, 0 Proben aus `gfxinfo`, je 9 Screenshots in `run2_gehaertet/`
  und `run3_final/`, zusammen 30; Belege in
  `Docs/evidence/android-device-20261221/INDEX.md`). Offen bleiben der
  In-App-Update-Weg auf dem Telefon, Ton/Vibration, LAN mit zweitem Geraet
  und die 1024er-Sichtpruefung (siehe `HANDOFF.md`).
