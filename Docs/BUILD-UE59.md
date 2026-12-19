# UE 5.9 Buildumgebung und reproduzierbarer Shipping-Build

Stand 8. Dezember 2026. Diese Anleitung dokumentiert die wiederhergestellte
Umgebung für die gemeinsame Testversion 1.1.0. Die früheren Einzelbuilds von
`1.0.0-Brandmauer` stehen weiter unten.

## Installierte Umgebung

Seit dem 8. Dezember, 13:56 Uhr, ist Unreal Engine 5.9.0 Preview 2
(Build 60738873) mit Windows x64 und Android unter `D:/Epic-Unreal/UE_5.9`
installiert. Der Launcher bestätigte beide Installationsschritte. Für den
aktuellen gemeinsamen Stand bestand der Vorabcheck mit Android SDK 36,
NDK r27c und JDK 21. Der Editor-Build und zehn gezielte native Tests waren
erfolgreich. Den weiteren Stand von 1.1.0 führt die [Übergabe](../HANDOFF.md).

## Gemeinsames Paketpaar bauen

Das Zielverzeichnis muss neu sein. Die Skripte bauen beide Plattformen aus
demselben Quellstand und schreiben das Prüfprotokoll sowie `SHA256SUMS.txt`
in das Zielverzeichnis.

```powershell
python -B Tools/package_lan_pair.py --ue-root D:/Epic-Unreal/UE_5.9 --out D:/WS2-Paketpaar --zen-cache-dir D:/WS2-Zen
```

## Befund vor der Wiederherstellung am 8. Dezember

| Prüfung | Befund |
| --- | --- |
| Projekt | `WiesbadenSurvivors2.uproject` fordert `EngineAssociation: "5.9"`; Module `WS2Core`, `WS2UI`, `WS2Gameplay` |
| Engine | **nicht verfügbar**: Die frühere vollständige Installation lag unter `F:/Epic-Unreal/UE_5.9`; `F:` ist aktuell nicht eingebunden. `C:/Program Files/Epic Games/UE_5.9` enthält nur 38 MB `.egstore`-Metadaten, keine `Build.bat` |
| Datenträger | `C:` 24,0 GiB frei, `D:` 179,9 GiB frei, `E:` 47,5 GiB frei. Der Windows-x64-Profilinhalt ist 36.411.365.345 Bytes (~33,9 GiB), der Download 13.755.994.864 Bytes; `C:` reicht nicht |
| Visual Studio | Community 2022 **17.14.39** mit Workload „Game development with C++“, MSVC **14.44.35207**, Windows SDK **10.0.26100.0** |
| Weitere Toolchain | Build Tools 17.14.42, Python 3.14.7, Git 2.56.0; CMake/Ninja vorhanden, für UBT nicht erforderlich |
| .NET | Systemweit kein SDK sichtbar; UE bringt sein eigenes .NET 10 mit (in 5.8 belegt: 10.0.203). Das gebündelte SDK ist maßgeblich |
| Android (optional) | JDK 21.0.12, SDK-Plattform 36 und NDK 27.2 vorhanden; `ANDROID_HOME`/`ANDROID_SDK_ROOT` sind nicht gesetzt. Für Windows Shipping nicht nötig |

Die Visual-Studio-Kette passt zu den offiziellen UE-5.9-Anforderungen
(Visual Studio 2022 17.14+, MSVC mindestens 14.38, Windows SDK mindestens
10.0.22621; Epic baut den Release mit VS 17.14, MSVC 14.44.35207 und SDK
10.0.22621). Nach den vorliegenden Prüfungen fehlt für den Windows-Build
ausschließlich die Engine-Installation; das gebündelte .NET kann erst mit ihr
abschließend geprüft werden.

## Geltungsbereich und CI-Grenze

Dieses Dokument beschreibt den **Windows-x64-Shipping-Build**. Android ARM64
ist ein separater Cook und steht in Abschnitt 4. Der GitHub-Workflow
`.github/workflows/windows-release.yml` ist auf UE 5.9 umgestellt: Runner-Label
`unreal-5.9`, Engine-Kandidaten `UE_5.9` (`UE_ROOT`, `ProgramFiles`,
`D:\Epic-Unreal\UE_5.9`) und Prüfung der `Engine/Build/Build.version` auf
Version 5.9. Der Preflight prüft diese Vorgaben und den unveränderten
Draft-first-Publish-Pfad. Der selbstgehostete Runner `WS2-HP-UE59` ist mit
Label `unreal-5.9` registriert und online; solange kein Tag-Lauf auf ihm
ausgeführt ist, bleibt der GitHub-Lauf ein offener Nachweis. Die lokale
Wrapper-Kette ist die maßgebliche Quelle.

## 1. Engine wiederherstellen

### Weg A — vorhandene F:-Installation zurückholen (bevorzugt)

Wenn das Laufwerk mit der früheren Installation wieder verfügbar ist:

```text
F:\Epic-Unreal\UE_5.9\Engine\Build\BatchFiles\Build.bat
F:\Epic-Unreal\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat
F:\Epic-Unreal\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe
F:\Epic-Unreal\UE_5.9\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll
F:\Epic-Unreal\UE_5.9\Engine\Build\Build.version
```

Alle diese Dateien müssen vorhanden sein. Dann `UE_ROOT` auf diesen Pfad setzen; es ist kein
erneuter Download nötig. Die Capacity-Datei belegt die Profilgrößen, nicht den
konkreten Komponenteninhalt der früheren F:-Installation; die vorhandene
Installation ist vor dem Build mit dem Checker zu prüfen.

### Weg B — Neuinstallation über den Epic Games Launcher

1. Epic Games Launcher öffnen, **Unreal Engine → Library** wählen.
2. Bei **Engine Versions** `5.9` auswählen und **Install** anklicken.
3. Im Dialog **Browse** wählen und als Ziel
   `D:\Epic-Unreal\UE_5.9` eintragen. **Nicht** den unvollständigen
   `C:\Program Files\Epic Games\UE_5.9`-Eintrag weiterverwenden; `C:` hat zu
   wenig Platz.
4. Unter **Options** mindestens **Windows** aktivieren. Für Android zusätzlich
   **Android ARM64**; das erhöht den Profilinhalt auf 47.269.711.103 Bytes und
   den Download auf 16.076.736.901 Bytes.
5. EULA/Pricing akzeptieren und **Install** starten. Der Download beträgt für
   Windows x64 etwa 13,76 GB; der Launcher prüft und entpackt anschließend.
6. Nach Abschluss die fünf obigen Dateien prüfen. `Build.version` muss
   `MajorVersion: 5`, `MinorVersion: 9` melden.

Der unvollständige C:-Eintrag kann nach erfolgreicher D:-Installation im
Launcher entfernt werden. Nicht manuell in `Program Files` löschen.

Am 8. Dezember 2026 wurde die Installations-URI
`com.epicgames.launcher://apps/ue%3Abcb2c746e050475bb0a0363aa5a8dff9%3AUE_5.9?action=installer`
an den Epic-Launcher übergeben; das Launcher-Log bestätigt die Verarbeitung
durch `FAppInstallUriHandler`. Der Launcher meldet aber `SignedIn=0`; deshalb
wurde noch kein Download gestartet. Anmeldung und die Zielauswahl
`D:\Epic-Unreal\UE_5.9` sind der nächste notwendige Klick.

## 2. Toolchain prüfen

```powershell
python Tools/check_ue59_build_env.py --ue-root D:\Epic-Unreal\UE_5.9
```

Erwartet:

```text
PASS  project              WiesbadenSurvivors2.uproject: EngineAssociation=5.9
PASS  engine files         ...
PASS  engine version       5.9.0 (...)
PASS  Visual Studio        17.14... at C:\Program Files\Microsoft Visual Studio\2022\Community
PASS  MSVC                 14.44.35207 ...
PASS  Windows SDK          10.0.26100.0 ...
PASS  bundled .NET         10.0...
PASS  disk space           ...
PASS  project disk         ...
WARN  git state           ... (nur wenn der Arbeitsbaum nicht clean ist)
UE59_BUILD_ENV_OK
```

Das Skript ist read-only: Es installiert, baut und verändert nichts. `--android`
ergänzt die Android-Prüfungen (JDK 21, SDK 36, NDK r27c); ohne diese Option sind
Android-Lücken nur Warnungen. Der `UE59_BUILD_ENV_OK`-Pfad wurde mit einer
isolierten Fixture geprüft; das ist kein Nachweis einer echten 5.9-Engine.

## 3. Reproduzierbarer Windows-Shipping-Build

`Tools/release_build.py` ist der einzige Release-Einstiegspunkt. Es liest die
Engine-Version aus `WiesbadenSurvivors2.uproject`, prüft
`Engine/Build/Build.version` und ruft `Build.bat` bzw. `RunUAT.bat` mit den
unten dokumentierten Argumenten auf. `UE_ROOT` oder `--ue-root` zeigt auf die
Engine; der Standardpfad ist `C:/Program Files/Epic Games/UE_5.9` und damit
aktuell der unvollständige C:-Eintrag. Der Checker benutzt dieselbe Auflösung
(`release_build.find_ue_root`), damit ein `UE59_BUILD_ENV_OK` nicht auf eine
andere Engine zeigt als der anschließende Build.

### Einmalig pro Shell

```powershell
$env:UE_ROOT = "D:\Epic-Unreal\UE_5.9"
```

### Shipping-Target kompilieren

```powershell
python Tools/release_build.py --version 1.0.0-Brandmauer --step shipping
```

Entspricht exakt:

```text
D:\Epic-Unreal\UE_5.9\Engine\Build\BatchFiles\Build.bat WiesbadenSurvivors2 Win64 Shipping -Project=<Projekt>\WiesbadenSurvivors2.uproject -WaitMutex
```

Erwartet im Step-Log `Build/release_shipping.log`: `Result: Succeeded`; kein
`BUILD FAILED`, kein fremder UBT-Mutex. Den Marker `RELEASE_BUILD_OK` schreibt
der Wrapper nur auf stdout, nicht in dieses Step-Log.

### Editor-Target für Asset-Prüfungen

```powershell
python Tools/release_build.py --version 1.0.0-Brandmauer --step editor
```

Entspricht:

```text
...\Build.bat WiesbadenSurvivors2Editor Win64 Development -Project=<Projekt>\WiesbadenSurvivors2.uproject -WaitMutex
```

### Kochen, stagen, paketieren und archivieren

```powershell
python Tools/release_build.py --version 1.0.0-Brandmauer --step buildcookrun --dist "$PWD\Dist" --zen-cache-dir "D:\Epic-Unreal\ZenCache"
```

Der Wrapper verwendet:

```text
D:\Epic-Unreal\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat BuildCookRun
  -project=<Projekt>\WiesbadenSurvivors2.uproject
  -noP4 -platform=Win64 -clientconfig=Shipping -serverconfig=Shipping
  -cook -build -stage -pak -archive
  -archivedirectory=<absoluter Dist-Pfad>\Release-1.0.0-Brandmauer
  -unattended -utf8output
```

`--dist` sollte absolut sein (der Wrapper löst relative Pfade gegen das
Prozess-Arbeitsverzeichnis auf; ein absoluter Pfad ist eindeutig). Mit
`--zen-cache-dir` wird der Zen-Cache immer nach `D:\Epic-Unreal\ZenCache`
gelegt; ohne diese Option greift die Platzmangel-Heuristik. Die
Engine-/Registry-Konfiguration wird nicht verändert.

Erwartet: `BUILD SUCCESSFUL` im BuildCookRun-Log, `RELEASE_BUILD_OK` auf
stdout und `Dist/Release-1.0.0-Brandmauer/Windows/WiesbadenSurvivors2.exe`.
Logs: `Build/release_buildcookrun.log`, `Build/release_shipping.log`,
`Build/release_editor.log`.

### Nur der eine Befehl für den gesamten Lauf

```powershell
python Tools/release_build.py --version 1.0.0-Brandmauer --step all --dist "$PWD\Dist" --zen-cache-dir "D:\Epic-Unreal\ZenCache"
```

Für die Fehlersuche sind die drei Einzelschritte besser, weil jeder sein eigenes
Log hat. Der Marker `RELEASE_BUILD_OK` wird einmal am Ende des jeweiligen
Wrapper-Aufrufs auf stdout geschrieben, nicht pro Step innerhalb eines
`--step all`-Laufs.

## 4. Android ARM64 (separater Cook, nicht Teil des Windows-Shipments)

Die Android-Kette ist grundsätzlich vorhanden (JDK 21, SDK 36, NDK r27c), aber
`ANDROID_HOME`/`ANDROID_SDK_ROOT` sind noch nicht gesetzt. Dieser Abschnitt ist
dokumentiert, **nicht in diesem Lauf verifiziert**: `package_android.py --check`
ist maßgeblich und prüft zusätzlich die Engine-Konfiguration, Build-Tools und
CMake. Zuerst die Voraussetzungen prüfen, dann den eigentlichen Cook starten:

```powershell
python Tools/package_android.py --out "$PWD\Dist\Android-1.0.0-Brandmauer" --ue-root "D:\Epic-Unreal\UE_5.9" --architecture arm64 --configuration Shipping --texture-format ETC2 --zen-cache "D:\Epic-Unreal\ZenCache" --check
python Tools/package_android.py --out "$PWD\Dist\Android-1.0.0-Brandmauer" --ue-root "D:\Epic-Unreal\UE_5.9" --architecture arm64 --configuration Shipping --texture-format ETC2 --zen-cache "D:\Epic-Unreal\ZenCache"
```

Erwartet wird die APK unter dem mit `--out` gewählten Verzeichnis. Android wird
hier nur dokumentiert und in diesem Lauf nicht gebaut; der Windows-Shipping-Build
hat Vorrang.

Ob ein ARM64-Gerät oder ein belastbarer Emulator für die Abnahme bereitsteht,
prüft `python Tools/check_android_arm64_device.py` read-only. Der konkrete
Testplan, der Cloud-Fallback und die Restgrenze stehen in
[Android-ARM64-Abnahme.md](Android-ARM64-Abnahme.md). Auf diesem Host führt nur
ein x86_64-Emulator die `arm64-v8a`-Bibliotheken über die NDK-Translation aus;
das ist kein ARM64-Abnahmelauf.

## 5. Reproduzierbarkeit: was festgehalten wird

Ein Unreal-Build ist nicht allein durch den Quellcommit bestimmt. Für jeden
Release-Kandidaten werden deshalb folgende Eingaben eingefroren:

- Quellstand: `git rev-parse HEAD` und sauberer Arbeitsbaum (`git status --short`).
- Engine: `Engine/Build/Build.version` (Major/Minor/Patch, Changelist,
  BranchName) und der Installationspfad.
- Compiler: Visual Studio-Version, MSVC-Toolset, Windows-SDK-Version.
- Python und die verwendeten Skripte aus `Tools/`.
- Exakte Kommandozeile, `--version`, `--dist`, `--zen-cache-dir`.
- Die drei Step-Logs und der `RELEASE_BUILD_OK`-Marker.

Der Build ist **reproduzierbar im Sinne gleicher Eingaben und prüfbarer
Ergebnisse**, nicht als Behauptung bitgleicher `.exe`/`.pdb`. Die
Paket-Reproduzierbarkeit wird separat geprüft:

```powershell
python Tools/package_windows_release.py --verify
python Tools/package_windows_release.py --check-reproducible
```

`--check-reproducible` kopiert das gestagte Release, ändert alle mtimes, packt
erneut und verlangt identische Archiv-Hashes. Das ist die belastbare
Reproduzierbarkeitsprüfung für die ZIPs; sie ersetzt keine Bitgleichheit der
Engine-/Compiler-Ausgabe.

Die Verify-Kette war am 8. Dezember 2026 rot: `check_release_workflow.py` und
`package_windows_release.py --check-docs` fanden in `Dist/` den
0.6.0-Beta1-/9.9.9-Teststand, während README/AGENTS 1.0.0-Brandmauer nannten.
Dieser Zustand ist behoben: auf dem Stand 1.1.36 (17.12.2026) melden
`package_windows_release.py --check-docs` wieder `DOC_ARTIFACTS_OK` und
`Tools/check_release_workflow.py` wieder `RELEASE_WORKFLOW_PREFLIGHT_OK`.

## 6. Was bei diesem Lauf nicht gemacht wurde

- Keine Mod-Quelldatei, kein Content und kein Release-Asset geändert.
- Kein Upload, kein `gh release upload`, kein `gh release edit`.
- Keine Engine installiert und kein Download gestartet: `D:\Epic-Unreal` und
  das leere Zielverzeichnis `D:\Epic-Unreal\UE_5.9` sind angelegt. Die
  Installations-URI wurde an den Epic-Launcher übergeben
  (`FAppInstallUriHandler`), aber ohne Anmeldung (`SignedIn=0`) und Zielauswahl
  läuft kein Download. `C:` ist mit 24 GiB frei zu klein für die
  33,9-GiB-Windows-Installation.
- Kein Shipping-Build ausgeführt, solange `UE59_BUILD_ENV_BLOCKED` gilt.

## 7. Nächster konkreter Schritt

1. `F:` mit der vorhandenen 5.9-Installation anschließen **oder** im Epic
   Launcher `D:\Epic-Unreal\UE_5.9` als Ziel wählen und installieren.
2. `python Tools/check_ue59_build_env.py --ue-root D:\Epic-Unreal\UE_5.9`
   muss `UE59_BUILD_ENV_OK` melden.
3. Erst danach `python Tools/release_build.py --version <version> --step shipping`
   starten. Ein Build ist noch keine Veröffentlichung; Upload bleibt separat
   freigabepflichtig.

## 8. Verifizierter Stand am 8. Dezember 2026 (Release 1.1.6)

Die Abschnitte 1–7 sind der historische Befund **vor** der Wiederherstellung.
Für 1.1.6 wurde die Umgebung erneut gemessen; C++ wird seither durchgehend
gebaut. Die frühere Aussage „nur Blueprints, C++-Toolchain fehlt“ war falsch.

```text
py -3 Tools/check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9 --android

PASS  engine files     Build.bat, RunUAT.bat, UnrealEditor-Cmd.exe, UnrealBuildTool.dll
PASS  engine version   5.9.0 (Changelist 60738873)
PASS  bundled .NET     10.0.203
PASS  Visual Studio    17.14.37614.0 (Community)
PASS  MSVC             14.44.35207
PASS  Windows SDK      10.0.26100
PASS  Android JDK      OpenJDK 21.0.12
PASS  Android SDK/NDK  android-36, NDK 27.2.12479018
FAIL  project disk     15,6 GiB frei auf C:, Minimum 20 GiB
WARN  git state        Arbeitsbaum nicht clean (erwartet vor dem Commit)
```

Belegt durch echte Läufe: Editor-Target und Shipping-Target übersetzen, für
1.1.6 lief `BuildCookRun` mehrfach bis `RELEASE_BUILD_OK` (zuletzt nach
`D:/WS2-1.1.6-Build`, Paket in `Dist/`), und der ARM64-APK-Bau lieferte eine
signierte APK. Der jüngste Cook blieb dagegen bei 915 von 1.297 Paketen stehen,
weil der Rechner nach dem Emulator-Versuch keine neuen Grafikprozesse mehr
startet; das ist kein Platzproblem, sondern der Treiberzustand. Der Cook lief
auf D:, die Zwischenstände (`Intermediate`, `Saved`, `Build`) liegen auf C: —
genau dort fehlt Platz.

### Was tatsächlich fehlt: nur Platz auf C:

Keine VS-Workload und keine UE-Komponente blockiert einen C++-Build. Offen ist
allein der Platz, den der Checker als `FAIL project disk` meldet:

1. Auf C: mindestens **20 GiB** freimachen (Ziel 25 GiB). Schnellste Hebel:
   `Intermediate/`, `Saved/Logs`, `Saved/Shaders`, alte `Dist/`-Ordner und
   `%LOCALAPPDATA%\UnrealEngine\Common` (DDC) prüfen und löschen. Der DDC wird
   bei Bedarf neu erzeugt.
2. Alternativ die Caches auf D: legen: `--zen-cache-dir D:/Epic-Unreal/ZenCache`
   (macht `release_build.py` bereits) und für den Editor
   `-DDC=InstalledDerivedDataBackendGraph` mit Pfad auf D:.
3. Danach muss der Checker `UE59_BUILD_ENV_OK` melden; erst das ist die
   Freigabe für den nächsten Release-Build.

### Optional, nicht erforderlich

| Komponente | Wofür | Größe | Nötig? |
|---|---|---|---|
| VS „C++ Profiling Tools“ | ETW/Unreal Insights auf CPU-Spuren | ~1 GB | nein |
| VS „Windows SDK Debugging Tools“ | Crash-Dumps auswerten | ~0,5 GB | nein |
| VS „Unreal Engine installer“-Workload | nur wenn VS die Engine verwalten soll | klein | nein, Engine liegt unter D: |
| UE „Engine Source“ | in Engine-Code debuggen | ~4,5 GB | nein |
| UE „Editor symbols for debugging“ | Engine-Stack lesbar | ~30 GB | nein, und bei 37 GiB frei auf D: zu teuer |
| UE „Starter Content“/„Templates“ | Beispielinhalte | ~1 GB | nein, Projekt hat eigenen Content |
| UE „Android“ | ARM64-APK | bereits installiert | erledigt |
| Epic-Launcher-Anmeldung | Engine-Updates | — | nur für 5.10+ |
