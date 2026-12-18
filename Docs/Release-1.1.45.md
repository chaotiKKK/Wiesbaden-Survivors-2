# Release 1.1.45 (Windows und Android)

Stand 18. Dezember 2026. 1.1.45 setzt das priorisierte Tester-Feedback um:
lesbarer und die Höhe füllender Android-Shop, synchrone Spawn-Vorankündigungen
mit rund einer Sekunde Vorlauf, schließbare Einsteiger-Tipps, skalierbares HUD
und leichtere erste Läufe. Tag `v1.1.44`, `Dist/Release-1.1.44` und die
veröffentlichten 1.1.44-Pakete blieben unverändert; es gibt keine neuen
Binär-Assets.

## Änderungen

- **Version:** `Config/DefaultGame.ini` `ProjectVersion=1.1.45` /
  `Tag=v1.1.45`, `Config/Android/AndroidEngine.ini` `VersionDisplayName=1.1.45`
  / `StoreVersion=62`, Eintrag `1.1.45` in `WS2WhatsNew.cpp`.
- **Android-Shop:** Im mobilen Layout entfallen Fusionsübersicht und
  Bauhilfe; kompaktere Abstände und Kartenmaße, `ShopMobileWidth = 1400`,
  `ScaleBox.StretchDirection = Both`, Panel-Inset 22 px, vertikaler Inset
  16 px. Die Karte nutzt die verfügbare Höhe (1920×1080: etwa 1400×1000 px)
  und bleibt lesbar. Desktop behält `DownOnly` und seine Abstände.
- **Spawn-Vorankündigungen:** Vorlauf 1,10 s für reguläre Wellen-Beats, 0,42 s
  für Catch-up-Beats, 0,85 s für Summoner-/Boss-Adds; Bodenflecken 24 % größer,
  breitere Streifen, kräftigeres HUD-Warnband mit Anzahl und Restzeit aus
  denselben replizierten Zeilen (`FWS2SpawnTelegraph`, `ForceNetUpdate()`).
  Beim Fälligwerden entfallen Kamera- und Spielerabstand-Drops für
  angekündigte Beats. Die Catch-up-Gruppe umfasst bis zu zehn Gegner, damit
  die Schlussblöcke der Wellen 16–19 trotz längerem Vorlauf vor der Hupe fertig
  werden.
- **Einsteiger-Tipps:** Knopf **„Tipp ausblenden“** auf der Karte
  `ERSTE SCHRITTE` (Container `SelfHitTestInvisible`, damit der Knopf klickbar
  ist), dauerhaft gespeichert unter `WS2.Interface/OnboardingHidden`; Option
  `EINSTEIGER-TIPPS · AN/AUS`; „Auf Standard zurücksetzen“ setzt Tipps und
  HUD-Größe zurück.
- **HUD-Größe:** Option **HUD-GRÖSSE · 80–140 %** mit Stufen
  80/90/100/110/125/140 (`WS2.Interface/InterfaceScalePercent`), angewendet
  auf HUD-Schriften und feste HUD-Maße (`HudFont`/`HudMetric`), Proof-Override
  `-ws2interfacescale=N`. Menüs und Spielwelt werden nicht skaliert.
- **Leichtere erste Läufe:** `StandardRosterPicks` Basis Welle 1–4 von 16 auf
  8 Picks: Welle 1 = 16, Welle 2 = 24, Welle 3 = 32, Welle 4 = 40; Welle 5+
  unverändert (Basis 32 Picks plus 8 pro Welle). Waffen unverändert.
- **Tester-Paket:** Tages-Herausforderung mit teilbarem Code
  `WS2-DAILY-1|date=…|seed=…|score=…|wave=…|kills=…|level=…|materials=…`,
  „Heute: X / Bestwert: Y“, Kopieren und Vergleich mit gültiger/ungültiger
  Eingabe; Diagnose-Export liest die aktive echte Logdatei auch bei `-abslog=`
  und gesperrtem Schreibzugriff und enthält echte `[LOG]`-Zeilen.

## Build und Pakete

- Editor-Build: `PASS editor`, `RELEASE_BUILD_OK`
  (`Build/tester_feedback_editor_12.log`).
- Windows-Release-Lauf `python Tools/release_build.py --version 1.1.45 --step
  all --ue-root D:/Epic-Unreal/UE_5.9` und
  `python Tools/package_windows_release.py --release-dir Dist/Release-1.1.45
  --release-name Release-1.1.45 --version 1.1.45 --dist-dir Dist`:
  `PASS shipping`, `PASS editor`, `PASS buildcookrun`, `RELEASE_BUILD_OK
  steps=3` (`Build/release_all_1.1.45_build.log`); Windows-Paket mit
  `--verify` bestanden (`PASS staged manifest files=33`, 24 Dateien im
  Hauptarchiv; `Build/package_windows_1.1.45.log`,
  `Build/verify_windows_1.1.45.log`).
- Windows-Paket `Dist/WiesbadenSurvivors2-1.1.45.zip`:
  479.358.056 Bytes, SHA-256
  `082106F3D8ADFA8899D20FFCCC0E992ABAF6F935DD9C8E5447F1060AE99B01F3`.
  Debug-Symbole: 75.883.859 Bytes, SHA-256
  `8A1D30B41FB158DABA3C94EB02B070E607EC775B2B7FB8831A3C15410BD1C60A`.
  Engine-Extras: 21.828.121 Bytes, SHA-256
  `757860CA710D2B51CF201465992E745091B2A59615C6B3F6F69DD5721D2183D0`.
  Outer-Sidecar `WiesbadenSurvivors2-1.1.45.sha256`: 319 Bytes, SHA-256
  `CFB334298E21D5A1C7457811FAFE9393765C3CCD8650BE8CC619A9BF54C522EE`.
- Android-ARM64-APK: gebaut mit
  `python Tools/package_android.py --out C:/WS2-Android-1.1.45 --architecture
  arm64 --ue-root D:/Epic-Unreal/UE_5.9`, gespiegelt nach
  `Dist/Android-1.1.45/` und `Dist/WiesbadenSurvivors2-1.1.45-Android-arm64.apk`.
  `PASS Android BuildCookRun`, `Android package verified`
  (`Build/package_android_1.1.45.log`); Sidecars und
  `android-build-fingerprint.json` / `android-package.json` gespiegelt.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.45-Android-arm64.apk`:
  323.169.651 Bytes, SHA-256
  `3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2`,
  Versionscode 62, Paket
  `de.wiesbadensurvivors.ws2`, minSdk 26, targetSdk 36.

| Paket | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.45-Android-arm64.apk` | 323.169.651 | `3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2` |

## Prüfungen

- Automation: `Automation RunTests WS2` → **157/157 `Success`**, 0 `Fail`,
  Exit 0 (`Build/automation_feedback4.log`); Python `Ran 280 tests ... OK
  (skipped=1)`; `weapon_balance.py --check` → `PASS 48 weapons, 240 tiers`;
  `package_windows_release.py --version 1.1.45 --check-docs` →
  `DOC_ARTIFACTS_OK`; `check_android_release.py --version 1.1.45` →
  `ANDROID_ARTIFACT_OK`; `git diff --check` Exit 0 (nur CRLF-Hinweise).
- Gerenderte Proofs (WARP, Editor-Build): Optionskarte Desktop/Touch
  `fails=0` (HUD-Größe 100 → 110 %, Tipps AN → AUS → AN, Diagnose-Export mit
  echten Logzeilen); Onboarding Desktop/Mobil `result=PASS fails=0
  hidden=1 hintGone=1 closeGone=1`; Spawn-Sync `result=PASS fails=0
  lead=1.001 count=4 aliveAfter=4`; mobiler Shop bei 1920×1080 gesichtet;
  Daily-Share `result=PASS fails=0` (Datum 2026-12-18, Seed 1323782819,
  Score 1.000.010, „Heute: 1.000.010 / Bestwert: 1.000.010“).
- Belege: [Docs/evidence/tester-feedback-20261218/INDEX.md](evidence/tester-feedback-20261218/INDEX.md)
  und [Docs/Tester-Feedback-20261218.md](Tester-Feedback-20261218.md).
- Design-Report `check_wave_balance.py`: kein CI-Gate, aber auf die
  1.1.45-Balance angepasst (Pins 37/56/76, Boss-off-W20 905,
  Hordenpuls-Schwelle 0,75 s) und mit **PASS**, Exit 0 grün
  (`Docs/evidence/tester-feedback-20261218/automation/check_wave_balance.txt`).
  Die Spielbalance selbst wurde dafür nicht geändert.

## Nachtrag: Relay-Server live geprüft (18. Dezember 2026)

Der Windows-Relay-Server (`Tools/ws2_relay_server.py`) wurde auf einem echten
Windows-PC live geprüft: Firewall-Regel per UAC angelegt und bestätigt,
LAN-Test vom Telefon erfolgreich, Starlink-Router ohne UPnP-IGD, öffentliche
IPv4 `145.224.83.97` erkannt aber wegen CGNAT vom Mobilfunk nicht direkt
erreichbar. Host/Gast-Protokolllauf über zwei Netze (PC-Host-Proxy, Android im
Mobilfunk) lief über einen temporären Pinggy-TCP-Tunnel mit lokalem TCP→UDP-
Eingangsadapter (inkl. `WS2JOIN-OK` und zwei Echo-Paketen je Richtung).
Dabei behoben: PowerShell-`UnicodeDecodeError`, doppelter Port bei
`--public-host host:port`, veraltete Paketzähler in der Statusdatei und
Annahme von CGNAT-/RFC1918-Adressen in `parse_public_ip`. Nur Werkzeug/Doku
geändert; Spielcode und 1.1.45-Pakete blieben unverändert (Windows-ZIP und
Android-APK: Größen/SHA-256 unverändert). Belege:
[Docs/evidence/relay-live-20261218/INDEX.md](evidence/relay-live-20261218/INDEX.md).

## Veröffentlichung

- Am 18. Dezember 2026 veröffentlicht (`publishedAt` 2026-12-18T22:50:01Z =
  23:50:01 MEZ), `isDraft=false`, `isPrerelease=false`, GitHub-Release „Latest“.
- Release-URL:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.45
- Über `Tools/release_all.py --version 1.1.45 --android-out Dist/Android-1.1.45
  --skip-build --skip-package --skip-sim` hochgeladen (vorhandene Pakete;
  Delta 1.1.44 → 1.1.45 automatisch gebaut) und mit der GitHub-API gegen Größe
  und SHA-256 geprüft; acht Assets: Windows-x64-ZIP (479.358.056 Bytes,
  `082106F3D8ADFA8899D20FFCCC0E992ABAF6F935DD9C8E5447F1060AE99B01F3`),
  Windows-Sidecar (109 Bytes,
  `74D066868D2AE1302BB5301141656BF1DFA06F542B2E3AC9D1DFAEEBB39BB254`),
  Android-ARM64-APK (323.169.651 Bytes,
  `3AC8DFA28792DB8D698C937F5BC034E7CF9D8F58A3FD435FA3E7D804D9966AC2`),
  Android-Sidecar (111 Bytes,
  `8D7DD4709998B6712E24AEE58C489573CCC2D3C4F983BF1CBE92B75FC6404A3C`),
  Debug-Symbole (75.883.859 Bytes,
  `8A1D30B41FB158DABA3C94EB02B070E607EC775B2B7FB8831A3C15410BD1C60A`),
  Engine-Extras (21.828.121 Bytes,
  `757860CA710D2B51CF201465992E745091B2A59615C6B3F6F69DD5721D2183D0`),
  `SHA256SUMS.txt` (220 Bytes,
  `0594DEF5B27FF199F0DCDBF69ECECCB7C047869AFDF35689F337C900C6FAB32E`),
  Delta 1.1.44 → 1.1.45 (100.436.908 Bytes,
  `B5BC057F93E2B512AEC1C1832AE357C2B5E24F5971E0F608A83FC1138EA331BA`).
- Logs: `Build/release_all_1.1.45_publish.log`
  (`RELEASE_ALL_OK v1.1.45 published and verified (8 assets)`) und
  `Build/release_all_1.1.45_verify.log`
  (`RELEASE_ALL_OK verified published release v1.1.45`); Belege unter
  [Docs/Release/v1.1.45/evidence/INDEX.md](Release/v1.1.45/evidence/INDEX.md).
- Tag `v1.1.45` zeigt auf Commit `5e7672c1a6a593af3cbe2e81d56da01b859a2070`
  (Release-Notizen); dieser Doku-Nachtrag zum Veröffentlichungsstatus
  verschiebt den Tag nicht.

## Bekannte Grenzen

- Android wurde gebaut, signiert und verifiziert, aber nicht auf einem
  physischen ARM64-Telefon gestartet; der Shop-, Options- und Onboarding-Proof
  lief per WARP mit Touch-Steuerung im Editor.
- Die Proofs liefen mit WARP-Software-Rendering (~2 fps); ein LAN-Lauf mit zwei
  realen Geräten für die replizierten Spawn-Vorankündigungen steht aus.
