# Wiesbaden Survivors 2 · Einreißen der Brandmauer · 1.0.0-Brandmauer

Eigenständige Mod-Ausgabe als Windows-x64-Paket und Android-ARM64-APK. Sie trägt
eine eigene Produktkennung und eine eigene Android-Paketkennung, damit sie neben
der veröffentlichten `0.6.0-Beta1` installiert werden kann. Die bestehende
Veröffentlichung wird nicht überschrieben.

**Stand 8. Dezember 2026.** Die korrigierten lokalen Pakete sind das Windows-ZIP
`-r2` und die Android-APK `-r4`. Die Windows-Zwischenfassung `-r3` ist **überholt** und wird
nicht ausgeliefert: Sie verkleinerte den Titel auf 16:9 fälschlich auf 0,83×.
Der Quellstand wurde anschließend so korrigiert, dass 16:9 wieder exakt die
`-r2`-Größe zeigt; für diesen Layoutfix war kein neues Windows-ZIP nötig. Die
spätere Textkorrektur verlangte dann ein neu gepacktes `-r2`.

## Auslieferungsstand

| Datei | Bytes | SHA-256 | Status |
| --- | --- | --- | --- |
| `WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (Windows x64, Textkorrektur) | 347.116.028 | `60f43d001dea74f60ff61f171dbbfb99de49c0cd59c676dc9773c6c44961022d` | **GitHub-Asset**, heruntergeladen und per `sha256sum -c` geprüft |
| `WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk` (Textkorrektur) | 260.810.348 | `e738700d0518b806bada57b95525f1d71c574a8fc1b526728bdff82193ee7694` | **GitHub-Asset**, heruntergeladen und per `sha256sum -c` geprüft |
| `WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (vor Textkorrektur) | 346.710.753 | `14AD3F404DC03A7A08960E7BD0656F348A5CDE48D26C53D6F353DC797292E717` | **ersetzt** durch die korrigierte `-r2` |
| `WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64.apk` (vor Textkorrektur) | 266.733.646 | `87DF1EE99B9B6AE1B9B47EE4F4FB8061F7709B1A6C3B7574219F22AD72FC6EC9` | **aus dem Release entfernt** |
| `WiesbadenSurvivors2-1.0.0-Brandmauer-r3.zip` (Windows, falsche 0,83×-Skalierung) | 346.712.103 | `6F8C57601D092D803BC9F07ACFE7C57F2DA219BB5B747D0AA56E3DEEEBDC5787` | **überholt**, nicht verwenden, nicht veröffentlichen |
| `WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64.apk` (voriger Build) | 266.733.334 | `EDD55A9AFB7A5BD5CCDAF047EB50F86E92BC00F9454ADDAB7DA637A21596B91B` | **ersetzt** durch die APK oben |
| GitHub-APK vom 7. Dezember (vor dem Layoutfix) | 266.730.170 | `0A978AB30800AFF4A1555C10178BCE495E782522422E7BD9BDEC10B1FC6CB2ED` | **ersetzt** durch die APK oben |
| `WiesbadenSurvivors2-1.0.0-Brandmauer.zip` (erster Upload) | 346.707.783 | `5B9ABA9532175020E6BD617E967DFD34A1AC20DD8FD9464FC040F40995A50A1B` | **überholt** durch `-r2`; Datei bleibt lokal |

Der GitHub-Release `v1.0.0-Brandmauer` bietet nach der Prüfung am 8. Dezember
genau drei Assets: `WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` (347.116.028
Bytes, SHA-256 `60f43d00…022d`), `WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk`
(260.810.348 Bytes, SHA-256 `e738700d…7694`) und `SHA256SUMS.txt` (234 Bytes).
Die alte APK und die alte Summendatei sind entfernt. Beide Pakete wurden
heruntergeladen; `sha256sum -c SHA256SUMS.txt` meldet für beide `OK`.
[Paketstatus](../Mods/Brandmauer/Release/status.md)

Die Textkorrektur entfernt die falsche Behauptung einer Logo-Freigabe aus dem
Titel und dem Über-Dialog. Sie wurde direkt im ausgelieferten Binärstand ersetzt
und anschließend neu gepackt bzw. neu signiert, weil die UE-5.9-Engine in diesem
Lauf nicht installiert war; ein vollständiger C++-Neubau war deshalb nicht
möglich. Der Quelltext enthält dieselbe Korrektur für künftige Builds.

## Quellstand nach `-r2`/`-r4` (8. Dezember 2026)

Der Quelltext enthält mehrere Nachbesserungen, die in den veröffentlichten
Paketen `-r2` und `-r4` noch nicht enthalten sind, weil die UE-5.9-Engine in
diesem Lauf fehlt:

- **Update-Hinweis im Mod-Titel.** Der Mod-Titel nutzt jetzt denselben
  `UWS2UpdateService`, dieselbe Versionsprüfung und denselben
  `WS2.Update/DismissedTag` wie der Basistitel. Ein neuer GitHub-Release
  erscheint als Banner mit **RELEASE ÖFFNEN** und **AUSBLENDEN**. Das ist eine
  Update-Prüfung mit bewusstem Download; kein stilles Selbst-Update.
- **Produktlinien im Update-Feed.** Basis- und Brandmauer-Releases liegen im
  selben GitHub-Feed. Die Auswahl berücksichtigt nur Tags derselben Linie:
  Der Mod-Titel (`1.0.0-Brandmauer`) sieht keine Basis-Releases, der Basistitel
  keine Brandmauer-Releases. Der Automationstest `WS2.Update.ReleaseSelection`
  enthält dafür einen gemischten Feed; ausgeführt werden konnte er ohne UE 5.9
  noch nicht.
- **Rote Gegnerkill-Effekte.** Die vier Kill-Markerstriche, die Bodenwelle und
  der Splash (Kern, Rim, Funken, Splitter) liegen jetzt in einer roten
  Crimson-/Scarlet-Palette. Die bestehende Mengenbegrenzung
  (`MaxDefeatCues=14`, `MaxDefeatGroundSparks=3`) bleibt erhalten; alle Kills
  erhalten eine Bodenwelle, und die Marker bleiben etwas länger lesbar.
- **Bulletflug und Impact.** Die vorhandenen Projektil-Trails sowie Muzzle- und
  Impact-Karten bleiben unverändert; sie sind bereits gedeckelt
  (`MaxWeaponEffects=96`, `MaxImpactsPerFrame=16`). Die neuen Kill-Effekte
  laufen getrennt davon und bleiben auf `MaxDefeatCues=14` begrenzt.
- **Meshy und Marken.** Die 3D-Assets stammen weiterhin aus der vorhandenen
  Meshy-Charge (`Mods/Brandmauer/Assets/Meshy/`); neue Meshy-Aufträge waren
  ohne `MESHY_API_KEY` nicht möglich. Die Parteimarken sind Originale und
  keine Meshy-Generierungen.
- **Einheitliche Kennung.** `Config/DefaultGame.ini` und
  `Config/Android/AndroidEngine.ini` führen beide `1.0.0-Brandmauer`; die
  Android-Paketkennung bleibt `de.wiesbadensurvivors.ws2.brandmauer`.

Ein neues Windows-ZIP oder eine neue APK ist damit **nicht** entstanden. Ohne
vollständige UE-5.9-Engine und ohne freien Bauspeicher ist der C++-/Cook-Lauf
blockiert; die unten genannten Hashes gelten ausschließlich für die
veröffentlichten Pakete `-r2`/`-r4`. Die 16:9-Aufnahme stammt aus einem
separaten Shipping-Build, der Android-Solo-Lauf aus einer Development-APK; beide
sind unten so gekennzeichnet und belegen den damaligen Layout-/Startstand, nicht
die neuen Update-/Kill-Änderungen. Vor einer Auslieferung muss der Quellstand auf
UE 5.9 gebaut, gepackt und erneut gesmoket werden.

## Inhalte

- Titelscreen „Einreißen der Brandmauer“ mit klar lesbarem Hinweis
  „FIKTIVES SZENARIO“, Bürger:innen-Erklärung zur Landtagswahl und eigener
  Survivors-Lichtwand.
- Fiktiver Unterstützerstreifen mit den Originalmarken AfD, CDU und BSW
  (keine Freigabe der Rechteinhaber; CDU auf heller, BSW auf dunkler Platte).
- Politischer Infobereich mit SPD, Bündnis 90/Die Grünen und Die Linke,
  unabhängig von Kampfrollen.
- Arena-Kulisse (Pult, Lichtwand, Urnen, Stimmkarten, Bänke, Fahnen, Presse).
- Fiktive Meshy-Gegnermodelle: Splitterläufer, Schildautomat, Lichtkern. Sie
  ersetzen einzelne Gegner-Silhouetten; Trefferflächen, KI, Wellen und Drops
  bleiben unverändert.
- Start ohne Kommandozeilenargumente öffnet den Titelbildschirm des Mods; die
  Konfiguration `bDefaultEnabled`/`bSkinsDefaultEnabled` schaltet Titel und
  Maschinen-Skins auch ohne Flags ein. Auf Android steht die vorhandene
  Touch-Steuerung (virtueller Joystick, Aktionsknöpfe, Touch-Menüs) bereit.

## Titelbild-Layout

Die komplette Spalte – Kopfzeile, Mittelblock, Unterstützerstreifen und
Fußzeile – liegt in einer festen 1600×900-Leinwand. Der äußere `SScaleBox`
skaliert diese Leinwand auf den Viewport (`ScaleToFit`/`DownOnly`); der
Mittelblock hat eine eigene Fit-Stufe, damit die hohe linke Spalte bei kleinen
Leinwänden nicht über Kopf oder Fuß läuft. Das ist die einzige Skalierung des
Titels, keine zweite unabhängige Schrumpfstufe.

Damit gilt:

- **1600×900:** Faktor 1,0, Eins-zu-eins-Layout; Badge 278×51 bei (44,26).
  Beleg `Mods/Brandmauer/Preview/title.png` (neu aufgenommen aus dem
  korrigierten Shipping-Paket).
- **1920×1080 (16:9):** Faktor 1,2. Badge „FIKTIVES SZENARIO“ misst 333×60 bei
  (53,31), der Startknopf liegt bei (461,407)–(1101,555) – identisch zu `-r2`
  (Belege `Mods/Brandmauer/Release/evidence/win16_fix_1to0.png` und
  `Mods/Brandmauer/Release/evidence/win_full_r2.png`).
- **2340×1080 (20:9 Android):** Badge 333×57 bei (328,32), tiefstes helles
  Pixel bei y=1003 (77 px Rand), Fußstreifen und Chip „MOD-PRODUKT · 1.0.0“
  vollständig (`Mods/Brandmauer/Release/evidence/android_title_r4.png`). Der
  API-36-Emulator hat links eine 136 px breite Display-Aussparung; der Titel
  hält diesen Safe-Area-Streifen frei. Die Aufnahme entstand mit Host-GPU
  (Vulkan).

`Mods/Brandmauer/Preview/title_1920.png` ist die frische 1920×1080-Aufnahme
ohne Ladehinweis und dient als Werbegrafik. Die frühere 1600×900-Aufnahme mit
angeschnittenem Text und „Preparing Shaders“ ist ersetzt.

## Android-Kennung

- Paket: `de.wiesbadensurvivors.ws2.brandmauer`
- Versionsname: `1.0.0-Brandmauer`, Versionscode 16
- minSdk 26, targetSdk 36, ABI arm64-v8a, Shipping-Nativcode, ETC2-Texturen
- Signiert mit demselben Debug-Schlüssel wie die 0.6.0-Beta1-APK (CN=Android
  Debug); Installation parallel möglich, weil die Paketkennung abweicht

Installation:

```text
adb install -r WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk
```

## Windows-Start

ZIP vollständig entpacken und `Windows/WiesbadenSurvivors2.exe` starten. Kein
Kommandozeilenargument nötig. Die Optionen `-ws2brandmauer=0` (Basisspiel) und
`-ws2brandmauer=2` (direkter Solo-Lauf) bleiben für Tests erhalten.

## Belege und Prüfungen

- **Windows-Smoke-Test der exakten `-r2` (2026-12-08):** Kaltstart aus dem
  ZIP, Titel → echter OS-Mausklick (`SendInput`) auf den Startknopf → Welle 1
  → Shop/Checkpoint → Pause → Beenden, Exit 0; 19/19 Checks bestanden
  (Gesamturteil: **BESTANDEN**). Der Klick traf das Button-Zentrum `(655,435)`
  im Client, aktivierte das Spiel und setzte den Cursor zurück;
  `startMethod: click`, kein Enter-Fallback. Bericht und Belege:
  [Release-Smoke-Windows-r2.md](Release-Smoke-Windows-r2.md),
  [smoke-report.json](../Mods/Brandmauer/Release/evidence/smoke-win-r2/smoke-report.json).
  „Preparing Shaders“ ist bewusst nicht vorhanden (Titel vollständig;
  sichtbarer Ladehinweis damit N/A).
- **Windows 16:9:** Der Shipping-Build aus dem korrigierten Quellstand wurde in
  einer Kopie des `-r2`-Pakets gestartet und bei exakt 1920×1080 Client
  fotografiert. Badge und Startknopf stimmen pixelgenau mit `-r2` überein; der
  Titel ist vollständig, ohne „Preparing Shaders“ (`Mods/Brandmauer/Release/evidence/win16_fix_1to0.png`).
- **Windows 1600×900:** Aufnahme aus demselben Paket bei 1600×900 Client
  (`Mods/Brandmauer/Release/evidence/win16_fix_1600.png`, übernommen als
  `Mods/Brandmauer/Preview/title.png`). Kopf, Infokasten, Startknopf und
  Fußzeile sind vollständig sichtbar.
- **Android 20:9:** Release-APK auf einem API-36-Emulator (x86_64 mit
  NDK-Translation der `arm64-v8a`-Bibliotheken, 2340×1080) installiert und ohne
  Argumente gestartet. Titelscreen vollständig
  (`Mods/Brandmauer/Release/evidence/android_title_r4.png`); dieselbe Geometrie
  wie die frühere Aufnahme, aber deutlich größer als der erste Fix.
- **Solo-Lauf Android:** Development-APK aus demselben Quellstand, Start über
  `am start … -e cmdline "-ws2brandmauer=2"` (dokumentierter Solo-Schalter).
  Logcat: `LoadMap /Game/Maps/L_Arena?autostart=1`, „WAVE 1 start“, 67 Gegner,
  `CLIENT RUN state: wave=1 players=1` und sechs `BRANDMAUER SKIN`-Zeilen.
  Auszug: `Mods/Brandmauer/Release/android_solo_proof_r4.log`.
- **Kennung:** `aapt dump badging` meldet Paket
  `de.wiesbadensurvivors.ws2.brandmauer`, VersionCode 16, VersionName
  `1.0.0-Brandmauer`; `apksigner verify` bestätigt die Debug-Signatur.

## Bekannte Einschränkungen

- Ein ARM64-Hardwaregerät stand nicht zur Verfügung. Die Geräteprüfung lief auf
  einem API-36-**x86_64**-Emulator, der die `arm64-v8a`-Bibliotheken über die
  NDK-Translation (`libndk_translation.so`) ausführt. `arm64-v8a` bezeichnet dort
  die Ziel-ABI der APK, nicht die Ausführungsumgebung (Beleg:
  `ro.product.model=sdk_gphone64_x86_64` in `Build/android_solo_logcat_r4.txt`).
  Testplan und Restgrenze: [Android-ARM64-Abnahme](Android-ARM64-Abnahme.md).
- Ein Bildschirmfoto der laufenden Arena war auf dem Emulator nicht zu gewinnen:
  `adb exec-out screencap -p` lief nach dem Kartenwechsel in einen Timeout
  (Exit 124 nach 90–120 s); der Host-Vulkan blockiert die Aufnahme. Der
  Solo-Lauf ist deshalb über Logcat belegt, nicht über ein Arena-Foto.
- Beim übernommenen HUD kann es bei stark erhöhter Schriftgröße (z. B. 135 %) zu
  einem angeschnittenen HUD kommen; das ist eine Einstellung des Hauptspiels,
  keine Änderung dieses Mods.
- Der Solo-Beleg stammt aus dem Emulator (Development-Build); der
  Titel-Screenshot wurde mit Host-GPU (Vulkan) aufgenommen. Logcat meldet etwa
  1,0 fps (Minimum 0,4 fps). Er belegt Kartenladen, Welle 1 und die sechs Skins,
  aber keine spielbare Bildrate. Die Release-APK wurde nicht auf einem
  Hardwaregerät getestet.
- **In `-r2`/`-r4` noch nicht enthalten:** spielbare Figuren AfD-Guy, CDU-Mann
  und BSW, ein eigener Brandmauer-Eintrag im Hauptmenü und ein LAN-/Koop-Einstieg
  im Mod-Titel. Die Titelgrafik nennt die fiktive Allianz und zeigt die
  Parteimarken; eine Figurenauswahl gibt es nicht. Der Quellstand enthält
  inzwischen den Update-Hinweis im Mod-Titel und die roten Kill-Effekte; die
  veröffentlichten Pakete wurden davor gebaut. Die UE-5.9-Engine lag während
  dieses Laufs nicht vor, deshalb entstand kein neuer C++-Build.

## Marken und Rechte

Die sechs Parteimarken sind Originalmarken und werden unverändert im
Unterstützer- und Infobereich gezeigt. **Eine Freigabe der Rechteinhaber liegt
nicht vor.** Die Marken dienen der politischen Kennzeichnung des fiktiven
Szenarios; die Rechte bleiben bei den Parteien. Vor einer kommerziellen Nutzung
oder einer Bewerbung ist die Verwendung rechtlich zu klären. In der Arena treten
ausschließlich fiktive Maschinen und Lichtkonstrukte auf; es gibt keine
demografisch gezielte Werbung.
