# Telefon-Reset und Normalstart-Nachweis (Poco F7 Pro, 22. Dezember 2026)

Gerät: Poco F7 Pro (`f030379a`), 3200×1440, Paket
`de.wiesbadensurvivors.ws2`, Version 1.1.54 (Code 71), installiert seit
21. Dezember 2026 13:01:34 (APK 262.078.543 Bytes, Branch-Build `mobilefix3`,
`Build/mobilefix_android_package3.log`). `run-as` ist verfügbar. Am
22. Dezember 2026 war das Telefon ab ca. 22:20 entsperrt und per ADB
bedienbar. (Stand zu Beginn dieses Resets; danach wurde am selben Abend der
Layout-Fix-Build installiert und am Gerät belegt: siehe
[`../layoutfix-20261222/INDEX.md`](../layoutfix-20261222/INDEX.md).
MuzzleProof `fused-held` und der zweite Reset mit finalem Kaltstart stehen in
[`../muzzleproof-20261222/INDEX.md`](../muzzleproof-20261222/INDEX.md).)

## Ursache des gemeldeten Fehlers

Im internen App-Ordner lag aus dem MuzzleProof-Lauf vom 21. Dezember 2026
13:14 noch die Kommandozeilen-Übersteuerung
`files/UnrealGame/WiesbadenSurvivors2/UECommandLine.txt`:

```
-ws2trace=/data/data/de.wiesbadensurvivors.ws2/files/WS2PackageTrace.log -ws2invuln=1 -ws2muzzleproof=1 -ws2shoptestsolo=1
```

Android-UE liest diese Datei bei jedem Start statt der APK-Kommandozeile
(Logcat: `Using commandline from: .../UECommandLine.txt`). Dadurch startete
jeder Kaltstart direkt in den automatischen Proof-Lauf (Leonidas in der
Arena, feste Proof-Kamera, Waffen feuern von selbst) statt in Studio-Intro
und Titelmenü. Die Datei wurde am 22. Dezember 2026 entfernt; danach lag
weder intern noch unter
`/storage/emulated/0/Android/data/de.wiesbadensurvivors.ws2/files/` eine
`*CommandLine*`-Datei. Die installierte APK ist unverändert.

## Zurücksetzen der Abnahme-Testwerte

Über das Telefon-Menü `Optionen` → `Alle Einstellungen zurücksetzen` (echte
Touch-Bedienung, `WS2VideoOptions::ResetAll()`) zurückgesetzt. Die
Standardwerte stammen aus `WS2InterfaceStyle::ResetPreferences()` und
`WS2Settings::ResetAll()`. Vorher/Nachher (Endstand nach dem finalen
Kaltstart, vollständige Dateien in `GameUserSettings.before.ini` und
`GameUserSettings.final.ini`):

| Wert | vor Reset | nach Reset (Endstand) |
| --- | --- | --- |
| `TextPercent` | 135 | 100 |
| `InterfaceScalePercent` | 80 | 100 |
| `HighContrast` | True | False |
| `LowVision` | False | False |
| `ColorVision` | 0 | 0 |
| `OnboardingHidden` | False | False |
| `MasterPercent` | 61 | 100 |
| `MusicPercent` | 100 | 100 |
| `MusicEnabled` | True | True |
| `PixelFilter` | True | False |
| `EffectDensity` | minimal | full |
| `ImpactMotion` | (nicht gespeichert) | full |
| `Haptics` | (nicht gespeichert) | True |
| `AutoQuality` | (nicht gespeichert) | True |
| `sg.*` (außer `ResolutionQuality=100`) | 0 | 2 |

Spielstände (`WS2Profile.sav`, `WS2SoloRun.sav`), `[WS2.Update]`,
`[WS2.ReleaseNotes]`, Touch-Layout (`WS2.Touch`, bereits Standard) und
Tastenbelegung blieben unverändert. Bei diesem Reset blieben Diagnose- und
Proof-Reste (`WS2PackageTrace.log`, `Saved/WS2/MuzzleProof`, `LastCrash.txt`)
sowie der Update-Ordner (`Updates/*.apk`) unverändert. Nach dem MuzzleProof-Lauf
vom 22. Dezember 2026 23:58 wurden `WS2PackageTrace.log` und
`Saved/WS2/MuzzleProof/` (Log und 70 Shots) sowie die Trace- und
Kommandozeilendateien aus dem App-Ordner entfernt; `LastCrash.txt` und
`Updates/*.apk` blieben. Belege:
[`../muzzleproof-20261222/INDEX.md`](../muzzleproof-20261222/INDEX.md) und
[`../layoutfix-20261222/INDEX.md`](../layoutfix-20261222/INDEX.md).
`AutoQuality=True` ist Standard: Während
des Probelaufs stellte die Auto-Qualität Skalierung und Effektdichte wieder
auf `sg.*=0` / `EffectDensity=minimal`; deshalb wurde nach dem Probelauf
erneut über das Menü zurückgesetzt und die App ohne weiteren Lauf im
Titelmenü belassen.

## Nachweis am Gerät

1. **Sauberer Kaltstart ohne Übersteuerung** (22:27, PID 24279; Einstellungen
   bereits Standard, keine `UECommandLine.txt`): Logcat
   `Using APK commandline` und `Parsing commandline:
   -project="../../../WiesbadenSurvivors2/WiesbadenSurvivors2.uproject"`.
   Screenshot-Serie: Studio-Intro („SEBBO'S chaotiKKK GAMESTUDIO
   PRÄSENTIERT“) bei ca. 1–3 s, danach Titelmenü bei 100 % Schrift ohne
   Hochkontrast. Danach per Touch: `EINZELSPIELER` → Leonidas
   (vorausgewählt) → `FIGUR BESTÄTIGEN` → `NEROBERG-ARENA` →
   `EINZELSPIELER STARTEN`. `Perf.json` meldete während des Laufs
   `arena=neroberg` und `wave=1` (kein Snapshot archiviert). Gehaltene
   D-Pad-Taste `Rechts` bzw. `Links` bewegt Held und Kamera (Screenshots
   `play_move_before/right/left.jpg`).
2. **Startpfad-Trace** (PID 25334, temporäre `UECommandLine.txt` mit
   ausschließlich `-ws2trace=...`, kein Proof-Flag; danach entfernt):
   `STARTUP studio` (22:31:51) → `STARTUP title canLoad=1` (22:31:54),
   0 `RUN START`, 0 `MUZZLE PROOF`; nach Touch-Auswahl `STARTUP solo` →
   `RUN START players=1 full=1 arena=neroberg hero=Leonidas
   run=D2B391676DC14CF38C63797C6BFCE26E serial=1` (22:32:24). Die zweite
   Zeile `STARTUP title canLoad=1` (22:32:24) zwischen `STARTUP solo` und
   `RUN START` kommt vom neu geladenen Solo-Controller, nicht vom Titelmenü;
   der Titelpfad ist die erste Folge 22:31:51 → 22:31:54. Auszug:
   `trace_startup_run.txt`; vollständiger Sitzungsabschnitt:
   `trace_pid25334_full.txt` (308 Zeilen, 0 Treffer `MUZZLE PROOF`,
   1 Treffer `RUN START`).
3. **Finaler Kaltstart** (22:35, PID 26753, keine Übersteuerung im
   App-Ordner): Logcat `Using APK commandline` mit nur `-project=...`,
   Studio-Intro → Titelmenü (Screenshots `final_cold_intro.jpg`,
   `final_cold_title.jpg`), App im Vordergrund, kein Absturz. Die Trace-Datei
   wuchs nicht (`WS2PackageTrace.log` letzte Zeile weiter 22:32:47,
   PID 25334); `Perf.json` im Titel-Leerlauf: `arena=kurpark`, 0 Gegner,
   `avgFps=59.91` (`perf_title_idle.json`). Endstand der Einstellungen siehe
   `checks.txt` und `GameUserSettings.final.ini`.

## Belege in diesem Ordner

- `before_title_135_hc.jpg` – Titelmenü vor dem Reset (135 % Schrift,
  Hochkontrast, HUD 80 %).
- `after_options_standard.jpg` – Optionen nach dem Reset:
  `KONTRAST · STANDARD`, `SEHHILFE-MODUS · AUS`, Schrift 100 %.
- `after_reset_bottom.jpg` – Optionen unten mit „Alle Einstellungen
  zurücksetzen“ und Rückmeldung „Zurückgesetzt: Audio, Lesbarkeit, Bild,
  Kamera und Tasten.“
- `final_cold_intro.jpg`, `final_cold_title.jpg` – finaler Kaltstart ohne
  Kommandozeilen-Übersteuerung (ca. 2 s / ca. 7 s).
- `leonidas_arena_select.jpg` – Figuren-/Arenaauswahl: Leonidas und
  `NEROBERG-ARENA` mit `EINZELSPIELER STARTEN`.
- `play_start_run.jpg` – Laufstart nach dem Reset: `NEROBERG-ARENA`,
  `WELLE 1`, Leonidas-HUD, D-Pad und Aktionsknöpfe.
- `play_move_before.jpg`, `play_move_right.jpg`, `play_move_left.jpg` – vor
  der Bewegung, beim Halten von `Rechts`, beim Halten von `Links`: Held und
  Kamera bewegen sich sichtbar mit.
- `GameUserSettings.before.ini`, `GameUserSettings.final.ini` – vollständige
  Einstellungsdatei vor/nach dem Reset.
- `checks.txt` – Geräte-, Kommandozeilen-, Einstellungs-, Prozess- und
  Logcat-Abgleich nach dem finalen Kaltstart.
- `trace_startup_run.txt` – Trace-Auszug (PID 25334, Startpfad und Laufstart,
  0 `MUZZLE PROOF`).
- `trace_pid25334_full.txt` – vollständiger Trace-Abschnitt der Sitzung
  PID 25334 (308 Zeilen; 0 `MUZZLE PROOF`, 1 `RUN START`).
- `logcat_coldstart.txt` – Logcat-Auszug des finalen Kaltstarts (PID 26753).
- `perf_title_idle.json` – `Perf.json` im Titel-Leerlauf nach dem finalen
  Kaltstart.

## Weiter offen (nicht Teil dieses Resets)

Dieser Reset sichert den Stand `mobilefix3` (262.078.543 Bytes). Am selben
Abend wurde der Layout-Fix-Build vom 22. Dezember installiert, die vier
Layout-Fixes wurden bei 135 %/Hochkontrast belegt und das Telefon danach erneut
auf Standard gesetzt. Aktueller Stand und Belege:
[`../layoutfix-20261222/INDEX.md`](../layoutfix-20261222/INDEX.md) sowie
[`../INDEX.md`](../INDEX.md) unter `Offene Punkte (Stand 23. Dezember 2026)`.
