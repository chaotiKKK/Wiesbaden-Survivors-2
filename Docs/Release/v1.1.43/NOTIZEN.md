# Wiesbaden Survivors 2 · 1.1.43 (Windows und Android)

Stand 18. Dezember 2026 (Nachträge; Release-Build vom 17. Dezember 2026).
1.1.43 baut auf dem veröffentlichten 1.1.42 auf und
macht Effekte, Statusanzeigen, Untergründe und Kamera deutlich lesbarer.
Version 1.1.43, Android-Versionscode 60.

## Das ist neu

- **Giftblick („böser Blick“) klar sichtbar.** Sylvia feuert jetzt einen
  kräftigen, hellen Doppelstrahl aus beiden Augen mit Augenfunkeln,
  Einschlagfunken und heller Mitte. Der Strahl bleibt mit 0,36 s länger
  sichtbar als bisher (0,20 s) und wird auch als Zweitwaffe nicht mehr vom
  Spieler-Schutzbereich verdeckt.
- **Statusanzeigen am Gegner.** Gift, Brand, Verlangsamung, Markierung und
  Betäubung zeigen sich als deutlicher, pulsierender Bodenring und als
  aufsteigende bzw. umlaufende Partikel direkt am Gegner. Die Anzeigen werden
  im LAN auch an Mitspieler übertragen.
- **Dunklere Untergründe.** Der helle Schleier über den Arenaböden ist durch
  einen dunklen, etwa 17 % deckenden Ton ersetzt; die Fallback-Helligkeit sinkt
  von 1,85 auf 1,60. Figuren, Projektile und Bodeneffekte heben sich besser ab.
- **Kamera 10 % näher.** Das Topdown-Framing multipliziert den Kameraabstand
  mit 0,90; Figuren und Gegner wirken größer, Boss- und Gedränge-Framing bleiben
  erhalten.
- **Erhalten aus 1.1.42:** David als neuer Charakter, das neue Titelbild und
  alle Punkte aus 1.1.41 und früher.

## Prüfstatus

- Release-Build: Shipping, Editor und BuildCookRun Exit 0; Android
  `Android package verified`; Update-Simulation 1.1.42 → 1.1.43 bestanden
  (`RELEASE_ALL_LOCAL_OK local steps passed for v1.1.43 (not published)`,
  `Build/release_all_1.1.43_local.log`). Windows-Paket mit
  `package_windows_release.py --verify` geprüft.
- Automationstests: **124 von 124 bestanden, 0 Fehlschläge**
  (`Build/automation_full_1.1.43.log`), Exit 0.
- Proof-Läufe gegen die finale Shipping-EXE 1.1.43:
  - „Was ist neu“: `WHATSNEW PROOF DONE fails=0` bei 1920×1080, 960×540 und
    800×450, `closeInside=1 heading=1`, Auto-Schließen
    `elapsed=19.9 solo=1 result=PASS`.
  - Titel 16:9, 21:9 und Touch 1280×720: jeweils `TITLE PROOF DONE fails=0`,
    Statuszeile „Version 1.1.43“.
  - Kamera: `CAMERA PROOF DONE result=PASS fails=0` für `camera`,
    `camera_persist` und `camera_alley`.
  - Spawn-Vorwarnung: Welle 1 `frames=4 of=4` (`serial=5`, `incoming=5`),
    Welle 9 Schlussblock `frames=2 of=2` (`serial=191`, `incoming=6`),
    Beschwörer `frames=4 of=4`.
  - Bosse: `BOSS PROOF DONE bosses=8 frames=24`.
  - HUD: acht Stress-Aufnahmen (4 Zustände × 16:9/21:9), alle
    `HUD PROOF DONE`.
  - David: Läufe auf 16:9 (`warmerdamm`) und 21:9 (`kurpark`) zeigen
    `HERO VISUAL hero=david mesh=SM_David static=1` und
    `RUN START ... hero=David`; die Aufnahmen zeigen den dunkleren Boden und
    die nähere Kamera.
  - Giftblick: 45 Waffen nacheinander gefeuert, 45 Aufnahmen;
    `proj_giftblick.png` zeigt den hellen Doppelstrahl und den grünen Gift-Ring
    mit Bläschen am Ziel.
  - Giftblick als Zweitwaffe (Lauf 21 gegen die finale Shipping-EXE, Exit 0):
    Der Kampagnen-Bot kaufte im ersten Laden Giftblick (`SHOP pick=[0]
    kind=weapon id=giftblick`, `WEAPON CARRY ... slot=1 id=giftblick`), die
    Hauptwaffe blieb Dartpfeile. Der Trace enthält 7 `GIFTBLICK`-Feuerungen,
    4× Strahl `slot=1`, 0× `SIGNAL PROTECT kind=beam` und 0× `SIGNAL PROTECT
    ... family=toxin slot=1`; `giftblick_secondary.png` zeigt den Doppelstrahl
    durch den eigenen Schutzring mit Gift-Ring am Ziel
    (`traces/giftblick_secondary_proof.txt`).
  - Titel 16:9, Kamera und Bosse liefen im Parallel-Lauf nach bestandener
    Prüfung in den Zeitrahmen und wurden einzeln mit frischem Profil und
    Exit 0 wiederholt. Die Evidence stammt aus diesen Wiederholungen.
- Evidence: 88 Aufnahmen und 11 Trace-Dateien in
  [Docs/Release/v1.1.43/evidence/INDEX.md](evidence/INDEX.md).
- Windows-Paket `WiesbadenSurvivors2-1.1.43.zip`: 479.187.535 Bytes, SHA-256
  `57C1C41C7FB5285FAFED390A76F5FABF51B1959F14A140D7935924B41A391619`;
  Debug-Symbole 75.429.134 Bytes, SHA-256
  `DAFF5C3CBEE4488F847E920DE1186B9B5C7009D5B2A68376896E1205E451699D`;
  Engine-Extras 21.828.121 Bytes, SHA-256
  `706867A03037E1D3C5C8215774A049EC04BE91C95D85B932D92D7C1F12C5B2CB`.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.43-Android-arm64.apk`:
  322.948.091 Bytes, SHA-256
  `41BFF1C69BDD5FBD95375BE8134F5025C35C159A7298FA773FFFF42BF4C1F83B`,
  Versionscode 60, Paket `de.wiesbadensurvivors.ws2`, minSdk 26,
  targetSdk 36. Gebaut und verifiziert. Ein Test auf einem realen ARM64-Gerät
  war nicht möglich (kein ADB-Gerät angeschlossen); die vorhandenen
  Emulator-Images sind nur x86_64 (`traces/android_device_check.txt`).
  Ersatzprüfung im AVD `ws2-qa-116` (Android 16/API 36): Installation
  `Success` (Paket 1.1.43, Versionscode 60, `primaryCpuAbi=arm64-v8a`). Mit
  Software-GPU (`swiftshader_indirect`) scheiterte die Darstellung am
  fehlenden Vulkan-Treiber (`android_emulator_launch.png`: „No Vulkan driver
  found!“). Mit `-gpu host` (Vulkan über NVIDIA GeForce RTX 5070 Laptop GPU)
  startete das Spiel sichtbar: `pid=2996`, `topResumedActivity=...GameActivity`,
  Emulator-Log mit `VkInstance` für `WiesbadenSurvivors2` (`UnrealEngine5.9`)
  und GPU-Decompression-Pipeline; `android_emulator_menu.png` (2400×1080) zeigt
  den Titelbildschirm mit „Version 1.1.43“. Beim Laden der Arena blieb der
  Host-GPU-Emulator hängen (Gast per `adb` nicht mehr erreichbar, Prozess
  nicht beendbar). Mit `-gpu lavapipe` (llvmpipe, Vulkan 1.4.318), 1280×720
  und `-AllowSoftwareRendering` in `UECommandLine.txt` lief eine gespielte
  Runde (AVD-Kopie `ws2-qa-116b`, `pid=5093`): Einzelspieler → Leonidas →
  Kurpark, Welle 1 mit Timer, Gegnern, LP und Material, Bewegung per
  `input swipe`. `android_emulator_gameplay_1.png` (Welle 1, 16 s, 110/110 LP,
  9 Gegner) und `android_emulator_gameplay_2.png` (Welle 1, 10 s, 36/110 LP,
  23 Gegner, 2 besiegt) zeigen Gameplay; Logcat 0 Fatals. Nur ein Test auf
  einem realen ARM64-Gerät bleibt umgebungsbedingt offen.
- Aufräum-Hinweis (18. Dezember 2026): Die Emulator-, ADB- und Hilfsprozesse
  des letzten Laufs (`emulator-5556`, `netsimd`, `crashpad_handler`, `adb`)
  sind beendet. Zwei QEMU-Prozesse aus den gescheiterten `-gpu host`-Versuchen
  bleiben als bekannte Einschränkung hängen: `qemu-system-x86_64-headless`
  PID 27092 (ca. 5,3 GB Arbeitsspeicher) und PID 31260. Beide ließen sich mit
  `taskkill /F /T`, PowerShell `Stop-Process -Force`, WMI-/CIM-`Terminate` und
  .NET `Process.Kill()` – auch als Administrator – nicht beenden. Meldungen:
  `taskkill` „Von dieser Aufgabe wird momentan keine Instanz ausgeführt“,
  WMI/CIM `ReturnValue=2`, .NET „Zugriff verweigert“. Sie hängen mit dem
  Host-GPU-Treiberhänger beim Laden der Arena zusammen und verschwinden
  voraussichtlich erst mit einem Neustart von Windows.

## Veröffentlichung

- Am 17. Dezember 2026 über `Tools/release_all.py` veröffentlicht und mit
  `--verify-only` bestätigt: sieben Assets, Größen und SHA-256 stimmen
  (`RELEASE_ALL_OK verified published release v1.1.43`).
- Die Nachträge vom 18. Dezember 2026 (Giftblick-Zweitwaffen-Proof,
  Android-Ersatzprüfung) ändern Tag, Release-Assets und Version nicht.
- Release-URL: https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.43

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.43.md](../../Release-1.1.43.md).
