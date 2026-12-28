# Wiesbaden Survivors 2 · 1.1.75 (Windows und Android)

Stand 28. Dezember 2026. 1.1.75 ist ein Wartungsupdate: Spiel, Balance und
Darstellung bleiben wie in 1.1.74. Die Shop-Schelle im LAN kommt jetzt
zuverlässig beim Gegenüber an (Flash und Ton). Neu sind die gehärtete
Preflight-Wiederholung des Release-Abschlusses, die überarbeitete
Ersatz-Runner-Anleitung mit Tests und die Offline-Vorprüfung der Telefonrunde
(BINKA-40-Pegel, Ergebnisbildschirm-Screenshots, Schellen-Flash-Nachweis,
Rundenordner).

## Änderungen

### Shop-Schelle im LAN

- **Zuverlässige Übertragung:** `ServerRequestShopSlap` und
  `ClientPlayShopSlap` sind jetzt `Reliable` statt `Unreliable`. Im
  Zwei-Prozess-Beleg kam die Schelle beim Gast vorher in rund der Hälfte der
  Läufe nicht an; Flash und Treffer-Ton fehlten dann. Nach der Änderung lief
  der Beleg (`--shop-independent --shop-slap`) in drei Läufen hintereinander
  durch; `SHOP SLAP accepted by recipient` steht im Gast-Trace.
- **Prüf-Harnisch:** `WS2ShopIndependentNetProof` vergibt zwei echte
  Stufenaufstiege (zweimal die aktuelle XP-Schwelle statt fester 20 XP) und
  hält beide Prüf-Figuren für Welle 1 unverwundbar, damit der Gast nicht vor
  dem Händler kampfunfähig wird. Der Proof-Code ist aus Shipping
  ausgeschlossen.

### Release und Dokumentation

- **Release-Abschluss:** `Tools/release_finalize.py` wiederholt leere oder
  fehlerhafte Preflight-Job-Abfragen kurz und begrenzt (6 Versuche, 5 s
  Abstand) und bricht bei dauerhaften HTTP-Fehlern (401/403/404) sofort mit
  klarer Meldung ab; Tests in `Tools/test_release_finalize.py`.
- **Ersatz-Runner:** `Docs/Runner-Ersatz.md` ist neu gegliedert (Einrichten,
  Labels, Auswahl, lokaler Notfallweg) und wird durch
  `Tools/test_release_runner_fallback.py` gesichert. Der Tag-Workflow
  `windows-release.yml` verweist auf die Anleitung und überspringt den
  Windows-Job ohne passenden Runner sauber.
- **Android-Gerätecheck:** `Tools/check_android_arm64_device.py` erwartet
  Version `1.1.75` und Versionscode `92`.
- **Prüflisten:** `Docs/Pruefliste-Telefon-LAN-Test.md` nennt Version 1.1.75
  (Versionscode 92); `Config/Android/AndroidEngine.ini` und
  `Config/DefaultGame.ini` tragen 1.1.75/92, Hinweis- und Versionsnotizen sind
  ergänzt (Whats-New-Eintrag in `WS2WhatsNew.cpp`).

### Offline-Vorprüfung der Telefonrunde

- **BINKA-40-Pegel:** Der Editor-Test `WS2.Audio.Binka40Probe`
  (`Source/WS2Gameplay/Private/WS2AudioLevelProbeTest.cpp`) decodiert die drei
  Musikstücke und misst Spitzen, RMS und integrierte Lautheit (ITU-R BS.1770-4)
  sowie acht SFX-Clips. `Tools/measure_binka_levels.py` rechnet die
  Ausgabepegel mit den echten Musik- und Mixer-Konstanten und das Verhältnis
  Musik zu SFX. Belege: `Docs/evidence/phone-offline-1.1.75/INDEX.md`,
  `audio/binka40_levels.md`, `audio/binka40_levels.json`,
  `audio/binka40_probe.log`.
- **Ergebnisbildschirm:** Zwei Screenshots aus dem Proof `-ws2proof=death` mit
  Touch-Layout und 135 % Text (1600×720) zeigen den gescrollten Block
  „SCHADEN JE QUELLE“ und den Todes-Coach; Trace:
  `DEATH HUD PROOF EXIT result=PASS fails=0`. Belege:
  `result-scroll/death_breakdown.png`, `result-scroll/death_coach.png`,
  `result-scroll/result_defeat_touch135_trace.txt`.
- **Schellen-Flash:** Der Zwei-Prozess-Proof (`run_lan_lobby_proof.py
  --shop-independent --shop-slap`) besteht alle Prüfungen
  (`guest_received_slap: true`); Belege:
  `shop-slap/report.json`, `shop-slap/host.trace`, `shop-slap/client.trace`.
  Zusätzlich lief die Automation `WS2.Feel.CoopSignals.ShopPaths` und die
  Ergebnis-Layouttests mit `Result={Success}`.
- **Rundenordner:** `python Tools/run_phone_test_round.py --prepare-only` legte
  den lokalen Ordner `Build/PhoneTest-1.1.75-20261228-165735` mit
  `PRUEFLISTE.md`, `diagnosebericht.md`, `report.json`, `photos/` und
  `diagnostics/` an (nicht im Repository).

### Tests

- **Python-Tests:** 468 Tests OK, 1 Umgebungs-Skip (`Build/unittest_1.1.75.log`).
  Die 21 Testmodule aus `.github/workflows/python-tests.yml` liefen mit
  `python -B -m unittest -v`; neu sind `Tools/test_release_finalize.py` und
  `Tools/test_release_runner_fallback.py` erweitert.
- **Release-Lauf:** `python Tools/release_all.py --version 1.1.75 --ue-root
  D:/Epic-Unreal/UE_5.9 --stop-after-sim` bestand Shipping, Editor,
  BuildCookRun, Windows-ZIP, Android-APK, Download-Größenprüfung, Delta
  1.1.74 → 1.1.75 und Update-Simulation (`RELEASE_ALL_LOCAL_OK`,
  `Build/release_all_1.1.75_local.log`).
- **Editor-Belege:** `WS2.Audio.Binka40Probe` und die Automationen
  `WS2.Feel.CoopSignals.ShopPaths`, `WS2.UI.Result.DamageBreakdownLayout`,
  `WS2.UI.Result.DamageBreakdown`, `WS2.UI.Layout.ResultReport` endeten mit
  `Result={Success}`; der Zwei-Prozess-Slap-Proof endete mit `pass: true`.
- **Wächter:** `python Tools/bump_release.py --check` meldet
  `VERSION_SYNC_OK 1.1.75 (92)`; `python Tools/release_docs.py --check-docs
  --version 1.1.75` meldet `RELEASE_DOCS_OK`; `python
  Tools/package_windows_release.py --check-docs` meldet `DOC_ARTIFACTS_OK`;
  `python Tools/check_doc_facts.py` meldet `DOC_FACTS_OK`; `python
  Tools/check_release_workflow.py` meldet `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `python Tools/check_android_release.py --version 1.1.75` meldet
  `ANDROID_ARTIFACT_OK`.

### Artefakte 1.1.75

- **Windows-ZIP:** 428.586.185 Bytes, SHA-256
  `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26`
- **Android-APK:** 233.916.991 Bytes, SHA-256
  `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a`
- **Delta 1.1.74 → 1.1.75:** 428.452.461 Bytes, SHA-256
  `7b9a5ad622a42382e73b0584b29854bf8b28d18a1b0fc2681f85be5c0f1e360c`
  (18 geändert, 0 entfernt)
- **Debug-Symbole:** 77.970.929 Bytes, SHA-256
  `6dadff1378756972395a618e31869f819da59f2c5dd68b1cbbbc5375f1d9a2e8`
- **Engine-Extras:** 21.828.119 Bytes, SHA-256
  `8b286804fd39d0b5ae7e40457d9ec3800e49d9bf1c8f53c28b6b95425ee1e0d8`
- **Äußere `.sha256`:** 319 Bytes, SHA-256
  `e8268acb68edf586c931b902847edeac596331cd89cbd5cae6e7b246e7fe90de`
- **`SHA256SUMS.txt`:** 220 Bytes, SHA-256
  `4b2078697c0ae3ddf6037e9810003ac4779a476a666ccd4292d3de571a98fcbe`
- **Update-Simulation:** 533.523.222 Bytes, 30 Einträge
- **Prüfwerte:** Download-Budget 285.000.000 Bytes, APK 233.916.991 Bytes,
  Luft 51.083.009 Bytes, Python-Tests 468 OK (1 Skip), Delta 18 geändert /
  0 entfernt
- **Version 1.1.75 · Android-Versionscode 92 · Paket
  `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`**

### Android-APK 1.1.75

Die APK trägt Paket `de.wiesbadensurvivors.ws2`, Version `1.1.75`,
Versionscode 92, native `arm64-v8a` und die v2-Signatur mit dem Release-Signer.
Quelle `D:/WS2-Android-1.1.75/`, Spiegel `Dist/Android-1.1.75/` und
`Dist/WiesbadenSurvivors2-1.1.75-Android-arm64.apk`.

## Offline-Vorprüfung: BINKA-40, Ergebnisbildschirm, Schelle

Die vollständigen Tabellen und Belege stehen unter
`Docs/evidence/phone-offline-1.1.75/INDEX.md`.

- **BINKA-40-Ausgabe (Standardlautstärke):** Titeltrack Spitze −9,96 dBFS,
  RMS −24,10 dBFS, −22,68 LUFS; Arena-Spitze −14,67 bzw. −14,52 dBFS, RMS
  −27,31 bzw. −27,36 dBFS, je −25,36 LUFS. SFX-Spitzen −16,96 (`Shot`) bis
  −4,10 dBFS (`BossWarning`); Musik-LUFS liegt 5,72 bis 21,26 dB unter den
  SFX-Spitzen. Gemessen am PCM-Stand und der Spiel-Gain-Kette, nicht am
  Android-Decoder und ohne Gehöreindruck.
- **Ergebnisbildschirm:** Screenshots `death_breakdown.png` und
  `death_coach.png` (1600×720, Touch-Layout, Text 135 %) belegen das Scrollen
  zum Quellen-Block und zum Todes-Coach; der Proof endet mit `result=PASS
  fails=0`. Kein Ersatz für echtes Wischen am Telefon.
- **Schelle:** Host und Gast kaufen für 18 bzw. 20 Material, die Peer-Stände
  bleiben erhalten; der Gast bestätigt die Schelle. Der Beleg läuft auf einem
  Rechner ohne Grafik und ohne echtes WLAN.

## Offen

- Menschliche Telefon-Testrunde (BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl, Ergebnisbildschirm per Touch) und LAN-Test mit zwei echten
  Geräten.
- Android-Gerätecheck 1.1.75 ohne ADB-Gerät nicht möglich; letzter bestandener
  Gerätecheck: 1.1.70 auf dem Poco F7 Pro.
- Selbst gehosteter Windows-Runner
  `WS2-HP-UE59` offline; der Tag-Lauf
  überspringt den Windows-Job sauber und dokumentiert, der lokale Lauf mit
  UE 5.9 hat gebaut und veröffentlicht.
