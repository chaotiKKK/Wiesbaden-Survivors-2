# Release 1.1.47 (Windows und Android)

Stand 18. Dezember 2026. 1.1.47 setzt die voll implementierbaren P1-Punkte aus
[Docs/Naechste-Schritte-20261218.md](Naechste-Schritte-20261218.md) um:
vollständige Audio-/Musikabdeckung mit Lautstärkeregelung, Barrierefreiheit
mit eigenem Hochkontrast, Textskalierung und Beschriftungen sowie die ohne
zweites Gerät prüfbare LAN-Beitritts-UX. Die geräteabhängigen Punkte (LAN mit
zwei echten Geräten, Leistung/Thermik, In-App-Update am Gerät, hörbare
Audio-/Fingerabnahme) bleiben offen und sind unten klar markiert.
Tag `v1.1.46`, `Dist/Release-1.1.46` und die veröffentlichten 1.1.46-Pakete
blieben unverändert; es gibt keine neuen Binär-Assets.

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.47` /
  `Tag=v1.1.47`, `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.47`
  / `StoreVersion=64`, Eintrag `1.1.47` in `WS2WhatsNew.cpp`.
- **Audio-Abdeckung:** `WS2Audio::ESfx::PerfectEvade` war nur im Legacy-Pfad
  versorgt und erzeugte im modernen Mixer keinen Klang. `WS2AudioPalette.cpp`
  hat jetzt Clip-Level und Klangerzeugung (3 Varianten, Peak 0,56). Der
  Ergebnisbildschirm beendet die Musik nicht mehr stumm: `ERecordedContext`
  hat `Result`, `TickRecordedMusic` hält die Musik nach Sieg/Niederlage aktiv
  und nutzt dafür den bislang unbenutzten Track
  `Hauptmenue_Abend_ueber_Wiesbaden` (NewTitleTrack) in Titel-Lautstärke;
  Ducking und Saw-Fokus gelten im Ergebnis nicht.
- **Audio-Tests:** `WS2.Audio.FullCoverage` prüft alle 74 `ESfx`-Klänge
  (nicht leer, hörbarer Peak, unterscheidbare Varianten, Trace-Name) und die
  Existenz aller sechs Menüton-Assets über `WS2MenuAudio::CueAssetPath`.
  `WS2.Audio.VolumeMix` prüft Multiplikation von Master/Musik/Effekten,
  Clamping 0–100 %, Persistenz und den getrennten Musik-Schalter.
  `WS2.Audio.RecordedMusicAssets` prüft alle sieben Musikdateien und den
  neuen Ergebnis-Kontext. `WS2.Audio.MenuMusicContexts` enthält Result-Fälle.
- **Lautstärkeregelung:** `MakeVolumeRow` speichert jede Änderung sofort über
  `WS2Settings::Save()`, gibt Slidern eine dynamische Beschriftung
  („Gesamt, 100 Prozent“ usw.) und spielt beim Musik-Regler eine Vorschau mit
  `WS2Settings::MusicGain()` über das neue `WS2MenuAudio::PlayWithGain`
  (Belohnungs-Cue, 75 %), während Gesamt/Effekte den Auswahlton mit
  Effektlautstärke nutzen. Der Audio-Abschnitt erklärt 5-%-Schritte,
  Vorschau und die Trennung von `MUSIK AN/AUS`; der Musik-Schalter hat eine
  dynamische zugängliche Beschriftung.
- **Barrierefreiheit/Kontrast:** `WS2InterfaceStyle` hat die unabhängige,
  in `[WS2.Interface] HighContrast` gespeicherte Option
  `HighContrastEnabled/SetHighContrastEnabled/HighContrastActive`. Im
  Hochkontrast werden `Panel()` und `Card()` auf dunkle Flächen mit weißem
  Rahmen umgestellt, `Button()` nutzt die Hochkontrast-Stile und `Font()`
  setzt Konturen auch ohne Textoption. Der Sehhilfe-Modus aktiviert den
  Hochkontrast automatisch; die Option `KONTRAST · HOCH (SEHHILFE-MODUS)`
  ist dann deaktiviert und erklärt das. `ResetPreferences()` setzt
  Schriftgröße (100 %), Sehhilfe, Hochkontrast, Weniger Blitzen, HUD-Größe
  (100 %) und Einsteiger-Tipps zurück; `WS2VideoOptions::ResetAll` nutzt es.
- **Barrierefreiheit/Beschriftungen und Touch-Ziele:** Neue
  `AccessibleText`-Beschriftungen für Musik-Schalter, Bewegungseffekt-Regler,
  Figurenseiten, Figur bestätigen, Solo-/Host-/Relay-Start, LAN-Suchen,
  Verbinden, Host-Zeilen und Titelmenü-Aktionen; kleinere Touch-Innenabstände
  wurden an den LAN-Feldern auf 18×16 bzw. 14×10 erhöht. Der Test prüft
  minimale Touch-Felder bei 85 % (>48 logische Pixel, Shop >64) sowie
  Text-Clamping/Persistenz und Reset.
- **LAN-Beitritts-UX:** Neue reine Helfer in `WS2LanLobbyRules.h`:
  `TrimJoinInput`, `FormatLanHostLabel`, `FormatLanHostAccessibleLabel`,
  `FormatLanHostHeading`, `LanSearchButtonLabel`, `FormatLocalLanHint`.
  Die Party-UI löst Arena-Kennungen über `WS2::FDatabase::FindArena` zu
  Anzeigenamen auf, zeigt `LAN-RUNDEN IN DER NÄHE · n`, schaltet den
  Suchknopf während der Suche auf `SUCHE LÄUFT …` (deaktiviert), zeigt den
  eigenen LAN-Zugang (`Code … · IP:Port`) direkt unter dem Beitrittsbereich,
  gibt dem Adressfeld einen Hinweistext und fängt leere Eingaben mit
  „Bitte Einladungscode, IP:Port oder LAN-Eintrag eingeben.“ plus
  Hinweiston ab. Die LAN-Suche meldet das Zeitfenster und korrigierte
  Umlaute; `StopLanDiscovery`/Timeout setzen `bLanDiscovering` zurück.
  `WS2.Network.Lobby.StartEligibility` prüft die Helfer (Arena-Fallback,
  Zähler, Suchstatus, Trimmen, lokaler Hinweis). `Tools/test_release_147_ux.py`
  sichert die Quelltext-Verträge.
- **Ranking:** `Docs/Naechste-Schritte-20261218.md` erhält den Abschnitt
  „Umsetzung in 1.1.47“; die Punkte 3, 4, 5 (hörbare Abnahme), 6 (echter
  Finger/Farbsehschwäche) und 7 bleiben als geräteabhängig offen.

## Dateien und Prüfsummen

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.47.zip` | 479.370.428 | `65E25A23F0738BD2CAFA79F3F88D62C30695CA00D3AB049C18834502DBAD55C3` |
| `WiesbadenSurvivors2-1.1.47-debug-symbols.zip` | 75.706.674 | `EC5F0415B990E6555228A0DD39ADA5994ADA94EB2EAE59ACED6D6CEFA31B97E1` |
| `WiesbadenSurvivors2-1.1.47-engine-extras.zip` | 21.828.121 | `27D47717F1613471E5313E524BB517AE834F77F30E141547EC3A35021F8D1831` |
| `WiesbadenSurvivors2-1.1.47.sha256` | 319 | `C672475735C5789B0ECEA219E0519AD2CFD3A2B9F850F02D5C68D28C0DF33E02` |
| `WiesbadenSurvivors2-1.1.47-Windows-x64.zip` | 479.370.428 | `65E25A23F0738BD2CAFA79F3F88D62C30695CA00D3AB049C18834502DBAD55C3` |
| `WiesbadenSurvivors2-1.1.46-to-1.1.47-Windows-x64-delta.zip` | 474.898.240 | `BF81EB96E2709E42ED2C09086F3DEFA5E3D5FC7777A73FFED34E69761850E366` |
| `WiesbadenSurvivors2-1.1.47-Android-arm64.apk` | 323.178.899 | `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F` |

Die Android-APK hat Versionscode 64, Paket `de.wiesbadensurvivors.ws2`,
minSdk 26, targetSdk 36. Das Windows-Archiv enthält 24 Dateien (581,8 MiB roh,
457,2 MiB ZIP); Debug-Symbole 3 Dateien (261,9 MiB roh, 72,2 MiB ZIP);
Engine-Extras 6 Dateien (49,0 MiB roh, 20,8 MiB ZIP). Das Delta enthält
8 geänderte und 0 entfernte Dateien (452,9 MiB).

## Prüfungen

- Automation: `Automation RunTests WS2` → **161/161 `Success`**, 0 `Fail`,
  Exit 0 (`Build/automation_1.1.47.log`); Python
  `Ran 287 tests ... OK (skipped=1)` (`Build/python_tests_1.1.47.log`);
  `Tools/check_lobby_ui.py` `LOBBY_UI_CHECK_OK`;
  `Tools/check_touch_controls.py` `TOUCH_CONTROLS_CHECK_OK`;
  `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `check_wave_balance.py` Exit 0; `validate_brandmauer_mod.py` und
  `check_progression.py` OK; `git diff --check` Exit 0.
- Build und Pakete: Editor-Build `PASS`
  (`Build/release_1.1.47_editor_compile.log`);
  `release_all.py --version 1.1.47 --stop-after-sim` → Exit 0,
  `PASS shipping`, `PASS editor`, `PASS buildcookrun`,
  `PASS Android BuildCookRun`, `Android package verified`,
  `PASS delta ... (8 changed, 0 removed, 452.9 MiB)`, Update-Simulation
  1.1.46 → 1.1.47 `PASS` (Download, SHA-256, Installation von 30 Einträgen,
  Neustart), `RELEASE_ALL_LOCAL_OK local steps passed for v1.1.47 (not
  published)` (`Build/release_all_1.1.47.log`).
- Windows-Paket: `package_windows_release.py --version 1.1.47 --verify` →
  Exit 0, `PASS staged manifest files=33`, ZIP/Debug/Extras/Sidecar `PASS`
  (`Build/windows_verify_1.1.47.log`).
- Docs: `package_windows_release.py --version 1.1.47 --check-docs` →
  `DOC_ARTIFACTS_OK` (`Build/docs_check_1.1.47.log`).
- Android: `check_android_release.py --version 1.1.47` → Exit 0,
  `ANDROID_ARTIFACT_OK` (`Build/android_check_1.1.47.log`);
  `check_release_workflow.py` → Exit 0 (`Build/release_workflow_check_1.1.47.log`);
  `check_android_arm64_device.py` → `ANDROID_ARM64_ACCEPTANCE_BLOCKED`
  (kein physisches ARM64-Telefon angeschlossen,
  `Build/android_arm64_device_1.1.47.log`), siehe geräteabhängig offen.
- GitHub-API und Paketprüfung: `release_all.py --skip-build --skip-package
  --skip-sim` lud acht Assets hoch, prüfte Größe und SHA-256 gegen die
  GitHub-API und schaltete den Release öffentlich (`RELEASE_ALL_OK v1.1.47
  published and verified (8 assets)`); `--verify-only` bestätigte
  `RELEASE_ALL_OK verified published release v1.1.47`. Nach dem QR-Nachtrag
  unten enthält das Release neun Assets.

## Geräteabhängig offen (nicht in 1.1.47 abgenommen)

- **LAN mit zwei echten Geräten:** Windows-Host und Android-Gast im selben
  WLAN, zwei Wellen, Lobby/Kick/Reconnect und Spawn-Synchronität mit Logs auf
  beiden Geräten. Die LAN-Beitritts-UX ist in 1.1.47 umgesetzt und logisch/
  statisch geprüft, aber nicht auf zwei Geräten gesichtet.
- **Leistung, Bildrate und Wärme auf dem Telefon:** Messreihe über drei
  Wellen (`gfxinfo`/Frame-Zeiten, Temperatur), Auto-Qualität und Startstufe.
- **In-App-Update auf physischem Gerät:** Update-Suche, Download,
  Fortschritt, Wiederaufnahme und Neustart über den Update-Banner; geprüft
  sind Update-Simulation 1.1.46 → 1.1.47 und Desktop-Pfad.
- **Hörbare Audio-Abnahme und Barrierefreiheit mit echtem Finger /
  Farbsehschwäche:** Lautstärke-/Balanceprüfung auf Telefonlautsprecher,
  Laptop und Kopfhörern; Linkshänder-/140-%-HUD-Lauf sowie Kontrast- und
  Blitzprüfung im Gefecht.
- **Physisches Telefon:** `check_android_arm64_device.py` meldet in dieser
  Umgebung `ANDROID_ARM64_ACCEPTANCE_BLOCKED` (kein nutzbares ARM64-Gerät
  angeschlossen); ein neuer 1.1.47-Geräte- oder Sichtprüfungslauf fehlt
  daher. Die 1.1.46-Gerätebelege bleiben unter
  [Docs/Android-Geraetepruefung-1.1.46.md](Android-Geraetepruefung-1.1.46.md)
  erhalten.

## Veröffentlichung

Am 19. Dezember 2026 wurde 1.1.47 über `Tools/release_all.py --version 1.1.47
--android-out Dist/Android-1.1.47 --skip-build --skip-package --skip-sim` als
Draft angelegt, mit acht Assets hochgeladen, per GitHub-API gegen Größe und
SHA-256 geprüft und öffentlich geschaltet (`publishedAt`
2026-12-19T01:33:30Z = 02:33:30 MEZ, `isDraft=false`, `isPrerelease=false`,
GitHub „Latest“; `releases/latest` liefert `v1.1.47`). `--verify-only`
bestätigte `RELEASE_ALL_OK verified published release v1.1.47`. Acht Assets:
Windows-x64-ZIP (479.370.428 Bytes), Windows-Sidecar (109),
Android-ARM64-APK (323.178.899), Android-Sidecar (111), Debug-Symbole
(75.706.674), Engine-Extras (21.828.121), `SHA256SUMS.txt` (220) und Delta
1.1.46 → 1.1.47 (474.898.240 Bytes). Tag `v1.1.47` zeigt auf
`58fba2f14367303907068d7d537e3707342aaf8e` und ist auf dem Branch gepusht.
Release-URL:
https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.47.
Logs: `Build/release_all_1.1.47_publish.log` und
`Build/release_all_1.1.47_verify.log`; Belege:
[Release/v1.1.47/evidence/INDEX.md](Release/v1.1.47/evidence/INDEX.md).

### QR-Code-Nachtrag (19. Dezember 2026)

Der QR-Code im Windows-Titelmenü und der Teilen-Link zeigen auf
`https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk`.
Dieses feste Alias-Asset fehlte im Release v1.1.47 (und in den Releases
davor); die URL antwortete mit HTTP 404. Ursache: `Tools/release_all.py` lud
nur die versionierte APK hoch, obwohl
[Docs/Android-QR-Download-20261211.md](Android-QR-Download-20261211.md) das
Alias-Asset verlangt. Behoben:

- `Tools/release_all.py` führt `android_alias` jetzt als Pflicht-Asset in
  `network_asset_names`, `prepare_upload_assets` (Digest-Gleichheit zur
  versionierten APK) und `verify_published` (fehlendes oder abweichendes
  Alias-Asset schlägt fehl); `--verify-only` prüft neun Assets.
- `Tools/test_release_flow.py` prüft die Aufnahme des Alias und die
  Fehlerfälle fehlendes bzw. abweichendes Alias-Asset.
- Das Alias-Asset `WiesbadenSurvivors2-Android-arm64.apk` wurde dem
  öffentlichen Release v1.1.47 hinzugefügt (323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`,
  identisch zur versionierten APK).
- Anonymer Download über die QR-URL: HTTP 200, 323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`.
  `release_all.py --version 1.1.47 --android-out Dist/Android-1.1.47
  --verify-only` → `RELEASE_ALL_OK verified published release v1.1.47`
  (neun Assets); `releases/latest` liefert weiterhin `v1.1.47`.
- Decode-Beweis ohne Telefon: `Tools/test_android_download_qr.py` baut die
  Matrix aus `WS2AndroidDownloadQr.h` mit der Slate-Zeichenlogik aus
  `WS2TitleMenu.cpp` für die Module 2, 3 und 6 nach und dekodiert sie mit
  `zxing-cpp 3.2.2`; das Ergebnis ist exakt die Alias-URL. Der Test prüft
  zusätzlich, dass `WS2Share.cpp` dieselbe URL-Konstante nutzt und
  `WS2TitleMenu.cpp` die Matrix rendert; der Python-Tests-Workflow installiert
  `pillow`, `qrcode` und `zxing-cpp` und führt das Modul aus (saubere Skips,
  falls Decoder fehlen). Live-Lauf mit `WS2_QR_LIVE_CHECK=1`: HTTP 200,
  323.178.899 Bytes, SHA-256
  `29F2AB09375BD8E0F9BA531312F61B745C15CE3CB26FDBE3D9060D3318070D8F`;
  Gesamtsuite 292 Tests OK (`skipped=2`). Belege:
  [Release/v1.1.47/evidence/INDEX.md](Release/v1.1.47/evidence/INDEX.md),
  [qr_alias_render.png](Release/v1.1.47/evidence/qr_alias_render.png).
- Die Kamera-Sichtprüfung des QR-Codes auf einem entsperrten Telefon bleibt
  offen (kein Gerät angeschlossen); Decode der gerenderten Matrix und echter
  Download mit Prüfsumme sind belegt.
