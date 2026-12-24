# Android-ARM64-Abnahme — Testmittel, Testplan, Fallback, Restgrenze

Für die gemeinsame **1.1.0** ist das Poco F7 Pro per USB erkannt worden. Das
Upgrade über die installierte Basis-APK, die dichte Welle und das WLAN-Spiel
mit dem Poco als Gastgeber wurden auf diesem Gerät geprüft. Der aktuelle
Paket- und Teststand steht in der [Übergabe](../HANDOFF.md).

**Stand 1.1.48 (19. Dezember 2026):** Die Installation der 1.1.48-APK per
`adb install -r` auf `f030379a` meldete `Success` (Exit 0, 14 s); direkt danach
war das Gerät vom USB getrennt (`adb devices -l` leer, PnP `Present=False`,
`adb connect 192.168.1.157:5555` abgelehnt). Der frühere read-only
`check_android_arm64_device.py`-Lauf war grün (`ANDROID_ARM64_ACCEPTANCE_OK`),
ist aber kein Installations-/Startnachweis. Das Skript wurde geschärft und
meldet ohne die vollständige Nachweiskette nie mehr PASS (siehe unten).
Ergebnisse, Blocker und die exakten Befehle für die verbleibende Geräte- und
Sichtprüfung stehen in
[Docs/evidence/android-device-20261219/INDEX.md](../evidence/android-device-20261219/INDEX.md).
Die Abschnitte unten beschreiben den früheren 1.0.0-Brandmauer-Testplan.

## Aktueller Abnahmecheck 1.1.48 (geschärft, 19. Dezember 2026)

`python Tools/check_android_arm64_device.py` ist der einzige vollständige
physische ARM64-Abnahmecheck. Für 1.1.48 erwartete er standardmäßig
`Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk` mit `versionName=1.1.48`,
`versionCode=65`, `native=arm64-v8a` und SHA-256
`861a92a1701682b841bb2e2ff7a051b02071c773ceba2e2267c218f1ac038ce6`.
Seit 1.1.66 ist der Default 1.1.66 (83); für ältere APKs die passende
Version mit `--expected-version` und `--expected-version-code` mitgeben.
Der Lauf zur 1.1.64-APK am 24. Dezember 2026 auf dem Poco F7 Pro (`f030379a`)
endete mit `ANDROID_ARM64_ACCEPTANCE_OK` (Belege in `HANDOFF.md` und
`Build/android_1.1.64_device/`); der frühere Lauf zur 1.1.63-APK ebenfalls.
Der Lauf zur 1.1.65-APK am 24. Dezember 2026 auf demselben Gerät endete
ebenfalls mit `ANDROID_ARM64_ACCEPTANCE_OK` (Version 1.1.65/82, APK-Hash
`c1fb9ae7…ba204e31`, Belege in `Build/android_1.1.65_device/`).
Für 1.1.66 (83) ist die finale APK lokal gebaut
(`C:/WS2-Android-1.1.66/WiesbadenSurvivors2-Android-arm64.apk`, 232.591.059
Bytes), der Abnahmecheck mit dieser APK steht aber aus, weil das Poco F7 Pro
während des Release-Builds USB- und WLAN-Verbindung verlor (`adb devices`
leer, kein PnP-Gerät). `check_android_arm64_device.py` mit der finalen APK
endete mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (`FAIL target: requested serial
f030379a is not attached`; APK-Identität 1.1.66/83 PASS,
`Build/android_1.1.66_device/check.log`). Die Frame-/Haptik-Aufzeichnung der
Shipping-APK im Gefecht ist für den Kandidaten mit identischem Code als
Praxislauf dokumentiert: `Docs/evidence/android-perf-20261224/INDEX.md` (u. a.
112 Pulse-Frames nach 10 s Aufwärmzeit avg 16,573 ms, Max 22,977 ms, 0 über
33 ms; dichte 1-s-Fenster Max 22,977 ms gegenüber ruhigen Fenstern Max
22,831 ms). Der Praxislauf enthält sechs Screenshots während des Gefechts und
Touch-Tippserien; der Aufwärmframe mit 244,8 ms bei 8,2 s enthält einen
Touch-Puls an seinem Ende. Ein screenshotfreier Messlauf auf der finalen
Release-APK steht aus.

### Messaufzeichnung auf dem Gerät (opt-in)

Die Shipping-APK enthält `WS2PerfRecorder` standardmäßig abgeschaltet. Für
einen Messlauf `[WS2.Performance]` mit `FrameTrace=True` in die **interne**
`Saved/Config/Android/GameUserSettings.ini` schreiben (Shipping ignoriert
externe `Saved`-Pfade; Zugriff über `adb shell run-as
de.wiesbadensurvivors.ws2`, Datei unter
`files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/Config/Android/`).
Entwicklung-Builds können stattdessen `-ws2perftrace` übergeben. Der Lauf
schreibt `Saved/WS2/perf_frames.csv` (`time_sec,frame_ms,wave,alive,shop,
levelup,run,finished`) und `perf_haptics.csv` (`time_sec,event,duration_ms,
usage,call_us`). Auswertung: `Docs/evidence/android-perf-20261224/analyze_perf.py`;
Treiber für Navigation, Kiting, Fähigkeit und Touch-Serien:
`Docs/evidence/android-perf-20261224/ws2_drive.py`. Nach der Messung den
Schlüssel wieder entfernen und die CSV-Dateien löschen.

Ein Lauf endet nur dann mit `ANDROID_ARM64_ACCEPTANCE_OK` (Exit 0), wenn alle
Nachweise real vorliegen:

1. physisches, nicht übersetztes `arm64-v8a`-Gerät (kein Emulator, keine
   NDK-/Houdini-Translation; mehrere Geräte brauchen `--serial`),
2. lokale APK-Identität stimmt (Paket, Version 1.1.48/65, `arm64-v8a`,
   minSdk 26, targetSdk 36, Größe, SHA-256),
3. `dumpsys package de.wiesbadensurvivors.ws2` meldet `versionName=1.1.48`,
   `versionCode=65`, `primaryCpuAbi=arm64-v8a`,
4. `pm path` + `sha256sum` auf dem Gerät liefern denselben APK-Hash wie die
   veröffentlichte 1.1.48-APK (ohne Vergleichshash kein PASS:
   `ANDROID_ARM64_ACCEPTANCE_HASH_NOT_VERIFIED`),
5. `am force-stop`, `logcat -c`, `am start -W -n
de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity` liefern
   `Status: ok`; Startzeitpunkt und Aktivität werden ins JSON geschrieben,
6. die App bleibt im 15-Sekunden-Fenster (Standard, `--observe-seconds`,
   alle 2 s abgefragt) durchgehend im Vordergrund (`topResumedActivity` bzw.
   `mResumedActivity`) und der PID bleibt gleich,
7. Logcat und Crash-Buffer enthalten im Fenster kein `FATAL EXCEPTION` und
   kein `ANR in de.wiesbadensurvivors.ws2`.

Differenzierte Urteile (jeder Nicht-OK-Fall endet mit Exit 1, nie mit PASS):
`ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein physisches Gerät, mehrere Geräte ohne
`--serial`, Wunsch-Serial fehlt), `..._EMULATOR_ONLY`, `..._APK_FAILED`,
`..._APP_NOT_INSTALLED`, `..._VERSION_MISMATCH`, `..._ABI_MISMATCH`,
`..._HASH_FAILED`, `..._HASH_MISMATCH`, `..._HASH_NOT_VERIFIED`,
`..._DEVICE_QUERY_FAILED`, `..._LOGCAT_FAILED`, `..._START_FAILED`,
`..._NOT_FOREGROUND`, `..._NOT_STABLE`, `..._CRASH_DETECTED`,
`..._CRASH_CHECK_FAILED`. Eine reine Geräte-Detection oder ein grüner
APK-Dateicheck ergibt nie `ANDROID_ARM64_ACCEPTANCE_OK`.

Weitere Skripte decken nur Teilziele ab und tragen **nicht** die volle
ARM64-Abnahme:

| Skript | Prüft | Trägt volle Abnahme? |
| --- | --- | --- |
| `Tools/check_android_arm64_device.py` | Gerät, APK, installierte Version/ABI, APK-Hash, Kaltstart, Vordergrund, Crash/ANR | **Ja**, nur `ANDROID_ARM64_ACCEPTANCE_OK` bei Exit 0 |
| `Tools/test_check_android_arm64_device.py` | 22 Vertragstests für Parsing, Klassifikation, PASS-Kette und Fehlerpfade | Nein, Host-Test |
| `Tools/check_poco_qa.py` | QA-Receipt und Paket-Erhalt/Hashes von stabilem und QA-Paket | Nein: prüft keine stabile Version, keinen Start, keinen Vordergrund und kein Crash-/ANR-Fenster; kein QA-Receipt vorhanden |
| `Tools/check_android_release.py` | Host-Gate für die APK-Datei (Version, ABI, Signatur, Fingerprint) | Nein: kein Gerätezugriff, kein Start |

Reale Belege vom 19. Dezember 2026: 22 Vertragstests OK
(`acceptance_tests_1.1.48.txt`), realer Lauf gegen das getrennte Poco
`f030379a` endet mit `ANDROID_ARM64_ACCEPTANCE_BLOCKED` und Exit 1
(`acceptance_no_device_1.1.48.txt`/`.json`), APK-Identität dabei PASS;
Installation der APK zuvor `Success` (Exit 0, 14 s). Alle Dateien liegen unter
[Docs/evidence/android-device-20261219/](../evidence/android-device-20261219/INDEX.md).
Es fehlen nur noch der physische Geräteanschluss und die manuelle
Sichtprüfung; die exakten Befehle stehen im Evidenzdokument und in
[HANDOFF.md](../HANDOFF.md).

## Früherer Prüfstand der eigenständigen 1.0.0-Brandmauer

Stand 8. Dezember 2026. Dieses Dokument beantwortet eine Frage: **steht auf
diesem Rechner ein echtes ARM64-Gerät oder ein belastbarer Emulator für die
Abnahme der Android-ARM64-APK bereit?** Es ändert keine APK, baut nichts und
installiert nichts. Der damalige read-only Detection-Check ist durch den
vollständigen Abnahmecheck oben ersetzt; seine historische Ausgabe bleibt zur
Einordnung stehen.

### Ergebnis beim damaligen Stand

Bei dieser Prüfung war kein ARM64-Hardwaregerät angeschlossen, und auf diesem
x86_64-Windows-Host ist kein ARM64-Emulator lauffähig. Der einzige laufende
Emulator führt `arm64-v8a` ausschließlich über die NDK-Translation aus
(`libndk_translation.so`); das ist ein Rauchtest, keine ARM64-Abnahme.
Der Checker meldet deshalb `ANDROID_ARM64_ACCEPTANCE_BLOCKED`.

Damit bleibt die Geräteabnahme der `1.0.0-Brandmauer`-APK offen. Der Testplan
unten ist vollständig vorbereitet und läuft, sobald ein ARM64-Telefon mit
USB-Debugging angeschlossen ist. Ein Cloud-Gerät (Abschnitt 6) ist der
Fallback, deckt aber kein LAN ab.

## 1. Maschinenprüfung am 8. Dezember 2026

| Prüfung | Befund |
| --- | --- |
| `adb devices -l` | nur `emulator-5554` (`device`); **kein** USB- oder Netzwerkgerät |
| Emulator-Modell | `sdk_gphone64_x86_64`, API 34, Android 14, AVD `fc3d` |
| ABI des Emulators | `ro.product.cpu.abi=x86_64`, `abilist=x86_64,arm64-v8a` |
| ARM64-Ausführung | `ro.dalvik.vm.native.bridge=libndk_translation.so`, `ro.dalvik.vm.isa.arm64=x86_64` |
| installierte System-Images | nur `android-34/google_apis/x86_64` und `android-36/google_apis/x86_64` |
| lokale AVDs | die fünf AVD-Verzeichnisse unter `~/.android/avd` und das separat liegende `FHD_PhoneClone_API36` (C:) nennen `abi.type=x86_64`; die übrigen `.ini` zeigen auf nicht eingebundenes `F:` |
| ARM64-System-Image auf der Platte | keines |
| SDK | build-tools 36.1.0, platform-tools 37.0.1, emulator 37.2.12, NDK 27.2 |
| Beschleunigung | AEHD 2.2 installiert und nutzbar (`emulator -accel-check`) |
| `F:` | nicht eingebunden; dort liegen keine erreichbaren AVDs oder Images |
| früher genutzter AVD `ws2qa3` | existiert nicht mehr; in `~/.android/avd` nicht vorhanden |

Der Checker-Aufruf:

```bash
python Tools/check_android_arm64_device.py \
  --apk Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk \
  --json Build/android-arm64-device-check.json
```

Ergebnis (gekürzt):

```text
INFO emulator-5554: translated (model=sdk_gphone64_x86_64 api=34 abi=x86_64 abi-list=x86_64,arm64-v8a bridge=libndk_translation.so)
PASS apk: de.wiesbadensurvivors.ws2.brandmauer 1.0.0-Brandmauer (16) minSdk=26 targetSdk=36 native=arm64-v8a 260810348 bytes sha256=E738700D…7694
FAIL target: no physical ARM64 device and no genuine ARM64 emulator attached
INFO smoke only (NDK translation, not an ARM64 acceptance run): emulator-5554
ANDROID_ARM64_ACCEPTANCE_BLOCKED
```

Damaliger Skriptstand (vor der Schärfung am 19. Dezember 2026): Exit 0
bedeutete `ANDROID_ARM64_ACCEPTANCE_OK` (Hardware) oder
`ANDROID_ARM64_ACCEPTANCE_EMULATOR_ONLY` (echtes ARM64-Image auf ARM64-Host,
nur funktional), ohne Installation oder Start zu prüfen. Das ist ausdrücklich
kein Abnahmebeleg mehr. Heute gilt die Urteilstabelle im Abschnitt „Aktueller
Abnahmecheck 1.1.48“; `ANDROID_ARM64_ACCEPTANCE_OK` gibt es nur mit
vollständiger Nachweiskette und Exit 0, Emulatoren enden mit Exit 1.

## 2. Warum der laufende Emulator keine ARM64-Abnahme trägt

Google liefert seit Android 11 (API 30) in den x86_64-Images eine
ARM-Übersetzung mit: Das Image enthält x86, x86_64, ARMv7 und ARM64, und
ARM-Binaries werden im App-Prozess nach x86 übersetzt, statt das ganze System
zu emulieren
([Emulator-Release-Notizen 30.0.0](https://developer.android.com/studio/releases/emulator),
[Android Developers Blog](https://android-developers.googleblog.com/2020/03/run-arm-apps-on-android-emulator.html)).
Genau das ist hier aktiv: `ro.dalvik.vm.isa.arm64=x86_64` und
`libndk_translation.so`.

Für eine Abnahme zählt das nicht, weil die geprüfte Datei nie auf einer
ARM64-CPU läuft:

- `lib/arm64-v8a/libUnreal.so` wird übersetzt; NEON-Pfade, Speicherordnung und
  Codegen verhalten sich anders als auf echter ARM64-Hardware.
- Die Grafik läuft über den Host-Übersetzer
  (`Android Emulator OpenGL ES Translator … NVIDIA GeForce RTX 5070`), nicht
  über einen Android-GPU-Treiber.
- Der vorhandene Beleg zeigt die Folge: `WS2 PERF … avg=1.0fps min=0.4fps`
  (`Mods/Brandmauer/Release/android_solo_proof_r4.log`). Das ist ein
  Translationsartefakt und keine Aussage über die Geräteleistung.

**Rolle dieses Emulators:** Installation, Start, Cook-Daten laden, Titellayout
und Logmarken prüfen — mehr nicht. In Berichten darf ein solcher Lauf nicht als
„auf ARM64 geprüft“ bezeichnet werden.

## 3. Warum hier kein ARM64-Emulator möglich ist

- ARM64-System-Images brauchen einen ARM64-Host; auf Intel/AMD-Hosts können sie
  die VM-Beschleunigung nicht nutzen
  ([Hardwarebeschleunigung](https://developer.android.com/studio/run/emulator-acceleration)).
- Der Emulator verweigert arm64-Images auf x86_64-Hosts
  (`PANIC: Avd's CPU Architecture 'arm64' is not supported by the QEMU2 emulator
  on x86_64 host`).
- Google ordnet die arm64-Images API 28–31 den M1-Hosts zu und verweist für ARM
  auf x86_64-Hosts ausdrücklich auf die übersetzenden API-30/31/28-Images
  ([Issue 210099270](https://issuetracker.google.com/issues/210099270)).
- Das volle ARM-Emulieren über TCG scheidet aus: Google nennt die Leistung
  „not good enough for watchdogs inside Android“ (ebenda).

Ein „belastbarer Emulator“ in diesem Sinne ist auf diesem Rechner also nicht
herstellbar. Ein echtes ARM64-Image auf einem ARM64-Host (Apple Silicon, Linux
arm64 mit KVM) wäre der einzige Emulator-Fallback; er ist hier nicht vorhanden.

## 4. Testmittel-Matrix

| Mittel | Führt ARM64 nativ aus? | Trägt die Abnahme? | Grenze |
| --- | --- | --- | --- |
| **A** ARM64-Telefon per USB (z. B. POCO F7 Pro, Android 16) | ja | **ja, verbindlich** | ein Gerät/GPU-Typ je Lauf |
| **B** Cloud-Gerätefarm (reale Telefone) | ja | ja für Installation, Start, Rendering, Touch | kein LAN/WLAN, kein Windows-Host im selben Netz, Datenupload |
| **C** ARM64-Emulator auf ARM64-Host | ja, virtuell | eingeschränkt (funktional) | virtueller GPU-Treiber, keine Thermik, kein echtes WLAN |
| **D** x86_64-Emulator mit NDK-Translation (hier) | nein | **nein**, nur Rauchtest | Übersetzung, ~1 fps |

## 5. Testplan A — ARM64-Telefon (verbindlich)

### 5.1 Voraussetzungen

- Android 8.0 oder neuer (minSdk 26), `arm64-v8a`, USB-Debugging aktiv.
- Kabel mit Datenleitung, `adb devices -l` zeigt das Gerät als `device`, nicht
  `unauthorized`.
- `python Tools/check_android_arm64_device.py` meldet nur nach vollständiger
  Nachweiskette (Version, Hash, Start, Vordergrund, kein Crash/ANR)
  `ANDROID_ARM64_ACCEPTANCE_OK`; ein Gerätefund allein genügt nicht.

### 5.2 APK unverändert prüfen (kein Neubau)

```bash
mkdir -p Build/android-arm64-<YYYYMMDD>
sha256sum Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk
# PowerShell: Get-FileHash -Algorithm SHA256 .\Dist\WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk
# neueste installierte build-tools, hier 36.1.0
"$LOCALAPPDATA/Android/Sdk/build-tools/36.1.0/aapt2.exe" dump badging \
  Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk \
  | tee Build/android-arm64-<YYYYMMDD>/apk-identity.txt
```

Erwartet: 260.810.348 Bytes, SHA-256
`e738700d0518b806bada57b95525f1d71c574a8fc1b526728bdff82193ee7694`,
Paket `de.wiesbadensurvivors.ws2.brandmauer`, VersionCode 16,
VersionName `1.0.0-Brandmauer`, `native-code: 'arm64-v8a'`, minSdk 26,
targetSdk 36. Weicht etwas ab, wird nicht getestet, sondern der Ursprung geklärt.

### 5.3 Installieren und Identität am Gerät prüfen

```bash
adb -s <serial> install -r Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-Android-arm64-r4.apk \
  | tee Build/android-arm64-<YYYYMMDD>/install.txt
adb -s <serial> shell dumpsys package de.wiesbadensurvivors.ws2.brandmauer \
  | grep -E "versionName|versionCode|primaryCpuAbi" \
  | tee -a Build/android-arm64-<YYYYMMDD>/install.txt
```

Erwartet: `Success`, `versionName=1.0.0-Brandmauer`, `versionCode=16`,
**`primaryCpuAbi=arm64-v8a`**. `INSTALL_FAILED_NO_MATCHING_ABIS` bedeutet, dass
das Gerät nicht ARM64 ist — dann ist das Testmittel falsch, nicht die APK.

### 5.4 Kaltstart und Titel

```bash
adb -s <serial> logcat -c
adb -s <serial> shell am start -W -n \
  de.wiesbadensurvivors.ws2.brandmauer/com.epicgames.unreal.GameActivity \
  | tee Build/android-arm64-<YYYYMMDD>/start.txt
adb -s <serial> exec-out screencap -p > Build/android-arm64-<YYYYMMDD>/title.png
```

Erwartet: der **Brandmauer-Titel** – Badge „FIKTIVES SZENARIO“, Chip
`MOD-PRODUKT · 1.0.0`, die drei Knöpfe **WAHL-GEWAND STARTEN**, **ÜBER DEN MOD**
und **BEENDEN**. Dieser Titel zeigt **keine** Versionszeile.
`TotalTime`/`WaitTime` aus `am start -W` notiert, keine
`FATAL EXCEPTION`/`ANR in` im Log.

Der Mod-Titel hat keinen LAN-Einstieg. Deshalb den Basisspiel-Titel separat
prüfen:

```bash
adb -s <serial> shell am start -n \
  de.wiesbadensurvivors.ws2.brandmauer/com.epicgames.unreal.GameActivity \
  -e cmdline "-ws2brandmauer=0"
```

Erwartet: unten links die Versionszeile mit `1.0.0-Brandmauer` und der
LAN-Einstieg im Menü. Ohne `-ws2brandmauer=0` erscheint wegen
`bDefaultEnabled=True` der Mod-Titel.

Das laufende Log schreibt ein **zweites** Terminal mit
`adb -s <serial> logcat -v threadtime > Build/android-arm64-<YYYYMMDD>/logcat.txt`
mit; dieser Aufruf blockiert. Für eine Momentaufnahme nach dem Lauf genügt
`adb -s <serial> logcat -d -v threadtime > Build/android-arm64-<YYYYMMDD>/logcat.txt`.

### 5.5 Solo-Lauf und Touch

```bash
adb -s <serial> shell am start -n \
  de.wiesbadensurvivors.ws2.brandmauer/com.epicgames.unreal.GameActivity \
  -e cmdline "-ws2brandmauer=2"
adb -s <serial> exec-out screencap -p > Build/android-arm64-<YYYYMMDD>/wave1.png
```

Prüfen: virtueller Joystick und Aktionsknöpfe reagieren, Welle 1 startet,
Gegner laufen an, HUD ist vollständig, Pause über das Touch-Menü, danach
Home-Taste und Rückkehr in die App (kein Neustart, kein schwarzes Bild).
Belege: Screenshot der Welle 1, Logzeilen `WAVE 1 start`, `LoadMap … L_Arena`.

### 5.6 Boss und längere Welle

`Data/bosses.csv` ist maßgeblich: Kurpark ist bosslos, Rheinufer hat einen Boss
(Neroberg-Wurm), Innenstadt zwei (Kurhaus-Koloss, Marktturm). Im vollen
20-Wellen-Lauf legt `WS2::WaveCadence::BossWaveOrdinal` sie auf die letzten
Wellen: bei zwei Bossen 19 und 20, bei einem Boss 20. Die Welle-5-Zuordnung gilt
nur für einen kurzen Proof-Slice, nicht für den vollen Lauf.

Für eine schnelle Vorprüfung gibt es `-ws2bossproof=1`: kurzer Slice mit
600 statt 3.400/27.000 Boss-LP, der Kampf dauert wenige Minuten.

```bash
adb -s <serial> shell am start -n \
  de.wiesbadensurvivors.ws2.brandmauer/com.epicgames.unreal.GameActivity \
  -e cmdline "-ws2brandmauer=2 -ws2arena=innenstadt -ws2bossproof=1"
```

Der Slice ist **nur** eine Vorprüfung. Für die Abnahme bleibt ein
vollständiger Bosslauf im 20-Wellen-Lauf (Wellen 19/20) erforderlich, weil der
Slice Wellenlänge, Gegnerdruck und Langzeitverhalten nicht abbildet. Prüfen:
Bossbalken, Phasenwechsel, keine Fatal-Meldung.

### 5.7 LAN mit Windows-Host

Der Mod-Titel bietet **keinen** LAN-Einstieg. `Config/DefaultGame.ini` setzt
`bDefaultEnabled=True`, deshalb zeigt ein Start ohne Argumente den
Brandmauer-Titel mit den drei Knöpfen „Wahl-Gewand starten“, „Über den Mod“
und „Beenden“. Für den LAN-Test starten **beide** Seiten das Basisspiel mit
`-ws2brandmauer=0`.

Beide Geräte im selben WLAN, gleiche Version; Ablauf nach
[LAN_VALIDATION_RUNBOOK.md](LAN_VALIDATION_RUNBOOK.md):

1. Windows-ZIP `Dist/WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip` vollständig
   entpacken (oberster Ordner `Release-1.0.0-Brandmauer-r2/`); dort liegt
   `LAN_Setup.ps1`. Einmal mit Administratorrechten ausführen.
2. Host: `Windows\WiesbadenSurvivors2.exe -ws2brandmauer=0`, dann
   **Spiel starten** → Arena → **LAN eröffnen**. Im Log erscheinen
   `LAN ADVERTISE ip=<host> gamePort=7777 discoveryPort=7779` und
   `LAN HOST bind=<host>:7777`.
3. Telefon mit dem Basisspiel starten, dann **LAN suchen** oder Host-IP
   eintragen und **Verbinden**:

   ```bash
   adb -s <serial> shell am start -n \
     de.wiesbadensurvivors.ws2.brandmauer/com.epicgames.unreal.GameActivity \
     -e cmdline "-ws2brandmauer=0"
   ```
4. Beide spielen bis zur ersten Belohnungsphase; prüfen: zwei Spieler in der
   Lobby, gleiche Welle (±1), eigene Händlerauslage je Spieler, gemeinsame
   Materialkasse, Wellenstart erst nach „Fertig“ beider.
5. Gast über **Menü** zum Titel, erneut beitreten, Host beendet.

Belege: Telefon `adb -s <serial> logcat -d -v threadtime | grep -E "LAN |NETVERIFY"`
nach `Build/android-arm64-<YYYYMMDD>/lan-phone.txt`; die Windows-Datei
`Saved\Logs\WiesbadenSurvivors2.log` aus dem entpackten Ordner nach
`lan-host.log` kopieren.

Loopback oder Emulator-NAT ersetzt diesen Schritt nicht. Optionaler
Gegenbeweis: Windows-Firewallregel für UDP 7777 kurz deaktivieren — der
Telefon-Beitritt muss dann scheitern.

### 5.8 Messwerte

`WS2 PERF` wird standardmäßig alle 5 s geloggt
(`ws2.PerfLogSeconds`, Default 5; `LogPerformance` schreibt zusätzlich
`Saved/WS2/Perf.json`):

```bash
adb -s <serial> logcat -d -v threadtime | grep -E "WS2 PERF|FATAL EXCEPTION|ANR in"
ADB_DATA=/sdcard/Android/data/de.wiesbadensurvivors.ws2.brandmauer
PERF=$ADB_DATA/files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/WS2/Perf.json
adb -s <serial> shell "ls -l $PERF"
adb -s <serial> pull "$PERF" Build/android-arm64-<YYYYMMDD>/Perf.json
# falls /sdcard/Android/data nicht lesbar ist (APK ist debuggable):
adb -s <serial> shell run-as de.wiesbadensurvivors.ws2.brandmauer cat "$PERF" \
  > Build/android-arm64-<YYYYMMDD>/Perf.json
```

Fehlt die Datei, ist die `WS2 PERF`-Zeile im Logcat der maßgebliche Messbeleg;
sie wird alle 5 s geschrieben.

Notiert werden Gerät, Android-Version, Arena, Welle, `avg`/`min` fps und
`peak`-Gegnerzahl. Es gibt **keine erfundene fps-Schwelle**: Die Werte werden
gegen frühere Messungen desselben Geräts verglichen und im Bericht genannt.

### 5.9 Abnahmekriterien

| # | Prüfung | Bestanden wenn | Beleg |
| --- | --- | --- | --- |
| 1 | Installation | `Success`, `primaryCpuAbi=arm64-v8a` | `dumpsys package` |
| 2 | Kaltstart Mod | Badge „FIKTIVES SZENARIO“, Chip `MOD-PRODUKT · 1.0.0`, drei Knöpfe, kein `FATAL`/`ANR` | `am start -W`, Logcat, Screenshot |
| 2b | Basisspiel-Titel | `-ws2brandmauer=0`: Versionszeile mit `1.0.0-Brandmauer`, LAN-Einstieg vorhanden | Screenshot |
| 3 | Solo Welle 1 | Gegner, HUD, Joystick und Knöpfe reagieren | Screenshot, `WAVE 1 start` |
| 3b | Mod-Solo | `-ws2brandmauer=2` startet die Arena, sechs `BRANDMAUER SKIN`-Zeilen | Logcat |
| 4 | Boss | ein Boss bis Phase 3 ohne Fatal | Logcat, Screenshot |
| 5 | Pause/Resume | Rückkehr ohne Neustart oder schwarzes Bild | Logcat, Screenshot |
| 6 | 10-Minuten-Lauf | kein ANR, kein Absturz, Speicher notiert | `dumpsys meminfo` vorher/nachher |
| 7 | LAN | zwei Spieler, gleiche Welle ±1, getrennte Händler | Logs beider Seiten |
| 8 | Messwerte | `WS2 PERF` vorhanden und übertragen | Logcat, `Perf.json` |

**Freigabeblockierend** sind die Kriterien 1, 2, 2b, 3, 3b, 4, 5 und 7. Die
Kriterien 6 und 8 sind Messungen und werden berichtet; ein Absturz oder ANR im
10-Minuten-Lauf blockiert ebenfalls. Ohne Kriterium 7 (LAN mit echtem
Windows-Host im selben WLAN) gilt die Android-Abnahme als **nicht
abgeschlossen**, auch wenn alle Solo-Kriterien bestehen.

**Abbruchkriterien:** `FATAL EXCEPTION`, `ANR in`, schwarzes Bild länger als
5 s, Einfrieren, fehlende Touch-Reaktion, `INSTALL_FAILED_*`,
Signaturkonflikt. Ein Abbruch wird mit Logcat-Auszug dokumentiert, nicht
wegretuschiert.

### 5.10 Ablage der Belege

`Build/android-arm64-<YYYYMMDD>/` (gitignored) mit
`android-arm64-device-check.json` (Checker), `install.txt`, `start.txt`,
`logcat.txt`, `Perf.json`, `title.png`, `wave1.png`, `lan-host.log`,
`lan-phone.txt`. Im Release-Dokument wird nur zusammengefasst, was dort
tatsächlich liegt.

## 6. Fallback B — Cloud-Gerätefarm

Wenn kein ARM64-Telefon verfügbar ist, ist eine Cloud-Gerätefarm der einzige
Fallback mit **echter** ARM64-Ausführung. Ablauf: APK hochladen, ein
arm64-Gerät mit API ≥ 26 wählen, App starten, eine manuelle Sitzung oder eine
generische UI-Automation ausführen, Bericht und Screenshot sichern. Dieses
Projekt bringt kein Instrumentation-Harness für die Farm mit. Verbreitete Anbieter sind Firebase
Test Lab, BrowserStack und AWS Device Farm; ihre Tarife und Gerätekataloge sind
hier **nicht geprüft**, eine Integration besteht nicht. Zugangsdaten gehören in
das Nutzerkonto, nie ins Repo.

Das belegt: Installation, Start, Rendering, Touch und Absturzfreiheit auf einem
benannten realen Modell. Nicht belegt sind LAN-Koop, Thermik und echte
WLAN-Latenz; die vollständige Liste steht in Abschnitt 8. Ein Farm-Lauf
ersetzt Abschnitt 5.7 nicht.

**Fallback B2 — ARM64-Emulator auf ARM64-Host:** Apple Silicon oder Linux
arm64 mit KVM führt ARM64-Befehle nativ aus und ist damit deutlich näher an der
Abnahme als die hiesige Translation. GPU, Treiber und Thermik bleiben virtuell;
LAN bleibt eingeschränkt. Ergebnis nur als „funktional geprüft“ bezeichnen.

## 7. Fallback C — lokaler Rauchtest (sofort, nicht Abnahme)

Der vorhandene `fc3d`-Emulator (API 34, x86_64) kann die APK installieren und
starten. Sinnvoll ist das für genau drei Fragen: Installiert das Paket, lädt
der Cook, erscheint der Titel? Wegen der Übersetzung ist mit sehr niedrigen
Bildraten zu rechnen (belegter Lauf: 1,0 fps). Ein Screenshot der laufenden
Arena kann am Host-Vulkan scheitern (`screencap` lief 90–120 s in einen
Timeout). Dieser Lauf wird als `translated` gekennzeichnet und nie als
ARM64-Abnahme gezählt.

## 8. Restgrenze

Auch nach bestandenem Testplan A bleibt offen:

1. **Ein Gerät, eine GPU-Familie.** Keine Aussage über andere ARM64-SoCs,
   Treiber oder Android-Versionen.
2. **LAN nur mit zwei echten Geräten im selben WLAN.** Farm und Emulator
   können das nicht liefern; der Windows-Host muss mit im Netz sein.
3. **Keine Thermik-/Dauerlastaussage.** Der 10-Minuten-Lauf ist ein
   Rauchtest, kein Stabilitätsnachweis über 30+ Minuten.
4. **Testkennung.** Die APK ist debug-signiert und `debuggable`, kein
   Play-Store-Build; Verteilung und Update-Pfad sind damit nicht abgenommen.
5. **Kein Neubau.** Die UE-5.9-Engine lag in diesem Lauf nicht vor; die APK
   bleibt byte-fest. Ein Quellfix kann erst nach wiederhergestellter Engine
   gebaut werden ([BUILD-UE59.md](BUILD-UE59.md)).
6. **Klarstellung zum 1.0.0-Beleg.** Der dort genannte „API-36-Emulator
   (arm64-v8a)“ war ein **x86_64**-Emulator mit NDK-Translation; `arm64-v8a`
   bezeichnete die Ziel-ABI der APK. Belege: `ro.product.model =
   sdk_gphone64_x86_64` in `Build/android_solo_logcat_r4.txt`, während
   `UPL Init: arm64-v8a` nur die gepackte Architektur nennt. Auch die
   Kopfzeile von `Mods/Brandmauer/Release/android_solo_proof_r4.log`
   („arm64-v8a“) meint die Ziel-ABI, nicht das Testgerät; der Logtext selbst
   bleibt unverändert. Die Aussage „kein ARM64-Hardwaregerät“ bleibt richtig,
   die Ausführungsumgebung war übersetzt. In den Release-Dokumenten sind
   die betroffenen Stellen klargestellt.
7. **Keine Aussage über Spielbarkeit.** Frühere Emulatorläufe belegen Laden und
   Wellenstart, nicht Framerate, Eingabegerfühl oder Balancing auf Hardware.

## 9. Nächster Schritt

1. ARM64-Telefon anschließen, USB-Debugging erlauben.
2. `python Tools/check_android_arm64_device.py --apk Dist/WiesbadenSurvivors2-1.1.48-Android-arm64.apk --expected-version 1.1.48 --expected-version-code 65 --json Build/android-arm64-device-check.json`
   muss die vollständige Nachweiskette (Version, Hash, Start, Vordergrund,
   kein Crash/ANR) mit `ANDROID_ARM64_ACCEPTANCE_OK` bestätigen.
3. Testplan A ab 5.3 ausführen, Belege unter `Build/android-arm64-<YYYYMMDD>/`
   sammeln.
4. Erst danach in `Docs/Release-1.0.0-Brandmauer.md` und
   `Mods/Brandmauer/Release/status.md` „Geräteabnahme ARM64“ als bestanden
   eintragen — mit Gerät, Android-Version und Belegpfad.

## Verweise

- [Buildumgebung UE 5.9](BUILD-UE59.md)
- [LAN-Abnahme](LAN_VALIDATION_RUNBOOK.md) · [LAN-Stabilität](LAN_RESILIENCE_RESULTS.md)
- [Release 1.0.0-Brandmauer](Release-1.0.0-Brandmauer.md) · [Paketstatus](../Mods/Brandmauer/Release/status.md)
- Prüfwerkzeug: `Tools/check_android_arm64_device.py` (vollständiger Abnahmecheck; startet die installierte App und verändert sonst keine Dateien)
