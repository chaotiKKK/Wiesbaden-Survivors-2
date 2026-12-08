# Release-Status — Wiesbaden Survivors 2: Einreißen der Brandmauer

Produktkennung `1.0.0-Brandmauer` · GitHub-Vorabversion seit 7. Dezember 2026,
19:28 Uhr MEZ, aktualisiert am 8. Dezember 2026.
[Release und Downloads](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.0.0-Brandmauer)

## Zielpakete

| Ziel | Pfad | Kennung |
| --- | --- | --- |
| Windows x64, korrigierter Kandidat | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (Textkorrektur) | 347.116.028 Bytes, SHA-256 `60f43d001dea74f60ff61f171dbbfb99de49c0cd59c676dc9773c6c44961022d` |
| Windows x64, entpackt gestartet | `Dist/Release-1.0.0-Brandmauer-r2/Windows/` | `WiesbadenSurvivors2.exe`, Projektversion `1.0.0-Brandmauer` |
| Windows x64, **überholt** | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r3.zip` | 346.712.103 Bytes, SHA-256 `6F8C57601D092D803BC9F07ACFE7C57F2DA219BB5B747D0AA56E3DEEEBDC5787`; falsche 0,83×-Titelskalierung, **nicht ausliefern** |
| Android ARM64, korrigierter Kandidat | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk` | 260.810.348 Bytes, SHA-256 `e738700d0518b806bada57b95525f1d71c574a8fc1b526728bdff82193ee7694` |
| Windows x64, vor Textkorrektur | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (alte Fassung) | 346.710.753 Bytes, SHA-256 `14AD3F404DC03A7A08960E7BD0656F348A5CDE48D26C53D6F353DC797292E717`; ersetzt |
| Android ARM64, vor Textkorrektur | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64.apk` | 266.733.646 Bytes, SHA-256 `87DF1EE99B9B6AE1B9B47EE4F4FB8061F7709B1A6C3B7574219F22AD72FC6EC9`; aus dem Release entfernt |
| Android ARM64, ersetzt | voriger lokaler Bau | 266.733.334 Bytes, SHA-256 `EDD55A9AFB7A5BD5CCDAF047EB50F86E92BC00F9454ADDAB7DA637A21596B91B` |
| Android ARM64, ersetzt | früherer GitHub-Download | 266.730.170 Bytes, SHA-256 `0A978AB30800AFF4A1555C10178BCE495E782522422E7BD9BDEC10B1FC6CB2ED`; angeschnittener Fußstreifen |
| Windows x64, überholt | `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer.zip` | 346.707.783 Bytes, SHA-256 `5B9ABA9532175020E6BD617E967DFD34A1AC20DD8FD9464FC040F40995A50A1B`; erster Upload, lokal belassen |

Der GitHub-Release listet nach der Prüfung am 8. Dezember genau die
korrigierte `-r2`, die `r4`-APK und die neue `SHA256SUMS.txt`; die alte APK
und die alte Summendatei sind entfernt. Beide Pakete wurden heruntergeladen
und mit `sha256sum -c SHA256SUMS.txt` als `OK` bestätigt. Die lokale
`-r2.sha256` nennt den neuen ZIP-Hash `60f43d00…022d`.

Die Zwischenfassung `-r3` verkleinerte den Titel auf 16:9 um 0,83×. Der
korrigierte Quellstand rendert bei 1920×1080 in der vorgesehenen `-r2`-Größe.

Getrennt von der veröffentlichten `0.6.0-Beta1`: eigene Version, eigene
Android-Paketkennung, eigene Staging- und Downloadpfade.

## Quellstand 8. Dezember 2026 (nicht in `-r2`/`-r4`)

- [x] Quelländerung: Mod-Titel an `UWS2UpdateService` angebunden: gleiche
  Versionsprüfung, gleicher `WS2.Update/DismissedTag`, Banner mit **RELEASE
  ÖFFNEN** und **AUSBLENDEN**; kein stilles Selbst-Update.
- [x] Quelländerung: Produktlinienfilter im Update-Feed: Der Mod-Titel sieht nur
  `Brandmauer`-Releases, der Basistitel nur Basis-Releases; gemischter Testfall
  ergänzt, Ausführung ohne UE 5.9 offen.
- [x] Quelländerung: Gegnerkill-Palette auf Rot/Crimson umgestellt: vier Marker,
  Bodenwelle für alle Kills, Splash-Kern/Rim/Funken; Caps `MaxDefeatCues=14` und
  `MaxDefeatGroundSparks=3` unverändert.
- [ ] Bulletflug/Impact: vorhandene Trails und Muzzle-/Impact-Karten im
  Quelltext geprüft; Caps `MaxWeaponEffects=96` und `MaxImpactsPerFrame=16`
  unverändert; Laufzeit-/Sichtprüfung offen.
- [x] Windows- und Android-Kennung weiterhin `1.0.0-Brandmauer`.
- [ ] Neubau/Paketierung: blockiert, UE 5.9 fehlt
  (`UE59_BUILD_ENV_BLOCKED`, nur rund 22 GiB frei auf `C:`).
- [ ] Sichtprüfung/Paket-Smoke der neuen Effekte und des Banners: offen.

## Buildumgebung (historisch)

Für diese Ausgabe war `F:/Epic-Unreal/UE_5.9` nicht verfügbar; der Lauf nutzte
den vorhandenen Shipping-Binärstand und ersetzte die Textstellen direkt in den
Binärdateien. Die folgenden Pfade dokumentieren die frühere Buildumgebung, nicht
den Lauf vom 8. Dezember.

- Engine: `F:/Epic-Unreal/UE_5.9` (`Tools/release_build.py`,
  `Tools/package_windows_release.py`, `Tools/package_android.py`)
- Zen-/Cook-Cache: `D:/UE-Cache/1.0.0-Brandmauer`
- Android: SDK `C:/Users/HP/AppData/Local/Android/Sdk`, NDK 27.2.12479018, JDK 21
- Compilerpriorität: `Tools/raise_compiler_priority.ps1` hebt `cl.exe`/`link.exe`
  für Release-Builds auf Normal
- Start ohne Kommandozeile: `[/Script/WS2Gameplay.WS2Brandmauer]
  bDefaultEnabled=True`, Skins über `bSkinsDefaultEnabled=True`
- Touch: bestehende Android-Touchsteuerung (`DefaultVirtualJoysticks`, virtuelle
  Aktionsbuttons, Touch-Menüs)

## Titelscreen

Die komplette Spalte liegt in einer 1600×900-Leinwand, die der äußere
`SScaleBox` auf den Viewport skaliert. Der Mittelblock hat eine eigene
Fit-Stufe; das ist keine titelweite zweite Schrumpfung.

- **1600×900:** Faktor 1,0, vollständig, Badge 278×51 bei (44,26); neue
  Aufnahme `Mods/Brandmauer/Preview/title.png` (aus dem korrigierten
  Shipping-Paket, ohne Ladehinweis).
- **1920×1080:** Faktor 1,2; Badge 333×60 bei (53,31), Startknopf
  (461,407)–(1101,555), identisch zu `-r2`. Belege
  `Mods/Brandmauer/Release/evidence/win16_fix_1to0.png` und
  `Mods/Brandmauer/Release/evidence/win_full_r2.png`.
  Vorschau/Werbegrafik: `Mods/Brandmauer/Preview/title_1920.png`.
- **2340×1080 (20:9):** Badge 333×57 bei (328,32), tiefstes helles Pixel
  y=1003, Fußstreifen und Chip „MOD-PRODUKT · 1.0.0“ vollständig; links bleiben
  136 px Display-Aussparung frei, Aufnahme mit Host-GPU (Vulkan);
  `Mods/Brandmauer/Release/evidence/android_title_r4.png`.

## Interchange-Materialreferenzen

Ursache der sechs `LoadErrors`: Die glTF-/Interchange-Importe der drei
Gegner-Skins verwiesen auf `…/<slug>/Materials/<slug>_material_0`, die nie
erzeugt wurden. Neu angelegt als eigenständige Flat-Color-Materialien (Duplikate
von `/Game/Art/M_WS2Color`):

- `/Game/Art/Brandmauer/splitter_runner/Materials/splitter_runner_material_0`
- `/Game/Art/Brandmauer/shield_automaton/Materials/shield_automaton_material_0`
- `/Game/Art/Brandmauer/light_core/Materials/light_core_material_0`

Geprüft in einem echten Development-Lauf: **0** `LoadErrors` mit
`…/Brandmauer`, **6** `BRANDMAUER SKIN`-Zeilen ohne `-ws2brandmauerskins`
(Default-Aktivierung bestätigt). Berichte:
`Build/fix_brandmauer_mesh_materials.json`,
`Build/create_brandmauer_interchange_materials.json`.

## Schritte

- [x] Produktversion, Android-Paketkennung und Default-Aktivierung gesetzt
- [x] Materialreferenzen bereinigt (drei Materialpakete, LoadError-frei)
- [x] Skins ohne Kommandozeile standardmäßig aktiv (Log-Beleg)
- [x] Editor-/Shipping-Build Windows
- [x] Cook + Stage Windows, ZIP + Prüfsummen (`-r2`, Materialfix)
- [x] Windows-Paket entpackt gestartet: Titel und Solo-Lauf (mit `-r2`)
- [x] Windows-Smoke-Test der exakten `-r2`: Kaltstart, Titel, echter
  OS-Mausklick (`SendInput`) auf den Startknopf, Welle 1, Shop/Checkpoint,
  Pause/Beenden, Exit 0; 19/19 Checks, Gesamturteil **BESTANDEN**;
  `startMethod: click`, kein Enter-Fallback, Cursor zurückgesetzt;
  sichtbarer Ladehinweis N/A (`Docs/Release-Smoke-Windows-r2.md`,
  `Mods/Brandmauer/Release/evidence/smoke-win-r2/smoke-report.json`)
- [x] Titel-Layout korrigiert: 1600×900-Leinwand, viewport-abhängige Skalierung,
  Mittelblock als einzige Fit-Stufe
- [x] Windows-Shipping für den Layoutfix aus dem korrigierten Stand gebaut;
  die finale `-r2` wurde danach textgepatcht und neu gepackt, nicht neu
  kompiliert. In der Paketkopie gestartet: 1920×1080 exakt in `-r2`-Größe
  (`Mods/Brandmauer/Release/evidence/win16_fix_1to0.png`)
- [x] Neue 1600×900-Aufnahme ohne Ladehinweis
  (`Mods/Brandmauer/Preview/title.png`)
- [x] `-r3` als überholt gekennzeichnet, nicht veröffentlicht
- [x] Android-ARM64-APK nach dem Bibliothekspatch neu gepackt und signiert
  (260.810.348 Bytes, SHA-256 `e738700d…7694`); kein neuer C++-Build
- [x] Textkorrektur „keine Freigabe der Rechteinhaber“ im Windows-Binary und in
  `libUnreal.so` der APK ersetzt, APK neu signiert und auf dem Emulator geprüft
  (der Quelltext trägt dieselbe Korrektur; kein vollständiger Neubau, weil die
  UE-5.9-Engine fehlte)
- [x] APK-Signatur/Manifest/Kennung geprüft (`aapt dump badging`,
  `apksigner verify`: Paket `de.wiesbadensurvivors.ws2.brandmauer`,
  VersionCode 16, CN=Android Debug)
- [x] Geräteprüfung Android (Emulator): Release-APK installiert (`Success`),
  argumentloser Start, vollständiges Titelbild (`Mods/Brandmauer/Release/evidence/android_title_r4.png`)
- [x] Solo-Start belegt (Development-Build, gleicher Quellstand):
  `LoadMap L_Arena?autostart=1`, Welle 1 mit 67 Gegnern,
  `CLIENT RUN wave=1 players=1`, 6× `BRANDMAUER SKIN`
  (`Mods/Brandmauer/Release/android_solo_proof_r4.log`)
- [x] Release-Dokumente mit Prüfsummen und Belegen
  (`Docs/Release-1.0.0-Brandmauer.md`, README, HANDOFF)
- [x] GitHub-Release am 8. Dezember geprüft: genau `-r2` (347.116.028 Bytes,
  SHA-256 `60f43d00…022d`), APK `r4` (260.810.348 Bytes, SHA-256
  `e738700d…7694`) und `SHA256SUMS.txt` (234 Bytes); alte APK und alte
  Summendatei entfernt. Beide Pakete heruntergeladen und mit
  `sha256sum -c SHA256SUMS.txt` als `OK` bestätigt.
- [!] Kein ARM64-Hardwaregerät angeschlossen; Geräteprüfung nur im Emulator.
  Der Lauf war ein API-36-**x86_64**-Emulator mit NDK-Translation, also keine
  ARM64-Ausführung. Testplan:
  [Android-ARM64-Abnahme](../../../Docs/Android-ARM64-Abnahme.md)
- [!] Arena-Screenshot weiterhin nicht möglich: `adb exec-out screencap` nach dem
  Kartenwechsel Timeout (Exit 124, 90–120 s), Host-Vulkan blockiert die Aufnahme
- [!] Der Solo-Beleg ist ein Lade-/Wellennachweis, keine Spielbarkeitsmessung:
  Logcat meldet etwa 1,0 fps im Emulator
- [!] In den Paketen `-r2`/`-r4` nicht enthalten: spielbare Figuren AfD-Guy,
  CDU-Mann und BSW, ein eigener Brandmauer-Eintrag im Hauptmenü und ein
  LAN-/Koop-Einstieg. Der Quellstand enthält den Update-Hinweis im Mod-Titel und
  die roten Kill-Effekte, aber die Pakete wurden davor gebaut. Die UE-5.9-Engine
  lag in diesem Lauf nicht vor, daher kein neuer C++-Build.
- [!] Die Parteimarken sind Originale; eine Freigabe der Rechteinhaber liegt
  nicht vor (siehe `Docs/Release-1.0.0-Brandmauer.md`, „Marken und Rechte“)

## Android-Abbruch 17:32:36

Der erste Android-Cook (Start 17:24:41) wurde um ca. 17:30 vom Agenten beendet,
um vor dem Neustart die drei Materialpakete anzulegen; UAT meldete danach
`UnrealEditor-Cmd ExitCode=-1` / `ExitCode=25 (Error_UnknownCookFailure)`.
Es war kein Compiler- oder Cook-Fehler: die arm64-Kompilierung war fertig, der
Cook stand bei „Compiling global changed shaders for platform Android_ETC2“.
Der Neustart mit den korrigierten Assets lief durch: `BUILD SUCCESSFUL`,
`BuildCookRun` Exit 0, anschließend `ANDROID_ARTIFACT_OK` für die ARM64-APK.

## Startpfade

- Windows: `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` entpacken und
  `Windows/WiesbadenSurvivors2.exe` starten.
- Android: `adb install -r
  Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk`
