# Release 1.1.75

Kurznotiz zur Veröffentlichung: 1.1.75 ist ein Wartungsupdate. Spiel, Balance
und Darstellung bleiben wie in 1.1.74; die Shop-Schelle im LAN kommt jetzt
zuverlässig beim Gegenüber an (Flash und Ton). Neu sind die gehärtete
Preflight-Wiederholung des Release-Abschlusses, die überarbeitete
Ersatz-Runner-Anleitung mit Tests und die Offline-Vorprüfung der Telefonrunde
(Pegel-Messung der BINKA-40-Musik, Ergebnisbildschirm-Screenshots,
Schellen-Flash-Automation, Rundenordner). Details:
[Docs/Release/v1.1.75/NOTIZEN.md](Release/v1.1.75/NOTIZEN.md).

## Artefakte 1.1.75

Endstand aus dem Release-Lauf vom 28. Dezember 2026:

Alle Größen, Hashes und Prüfwerte stehen im Build-Manifest
`Docs/Release/v1.1.75/manifest.json` (einzige Quelle); der folgende Block wird
mit `python Tools/release_docs.py --sync --version 1.1.75` erzeugt:

<!-- RELEASE_VALUES:BEGIN -->
- Windows-ZIP: 428.586.185 Bytes, SHA-256 `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26`
- Android-APK: 233.916.991 Bytes, SHA-256 `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a`
- Delta 1.1.74 → 1.1.75: 428.452.461 Bytes, SHA-256 `7b9a5ad622a42382e73b0584b29854bf8b28d18a1b0fc2681f85be5c0f1e360c`
- Debug-Symbole: 77.970.929 Bytes, SHA-256 `6dadff1378756972395a618e31869f819da59f2c5dd68b1cbbbc5375f1d9a2e8`
- Engine-Extras: 21.828.119 Bytes, SHA-256 `8b286804fd39d0b5ae7e40457d9ec3800e49d9bf1c8f53c28b6b95425ee1e0d8`
- Äußere `.sha256`: 319 Bytes, SHA-256 `e8268acb68edf586c931b902847edeac596331cd89cbd5cae6e7b246e7fe90de`
- `SHA256SUMS.txt`: 220 Bytes, SHA-256 `4b2078697c0ae3ddf6037e9810003ac4779a476a666ccd4292d3de571a98fcbe`
- Update-Simulation: 533.523.222 Bytes, 30 Einträge
- Prüfwerte: Download-Budget 285.000.000 Bytes, APK 233.916.991 Bytes, Luft 51.083.009 Bytes, Python-Tests 468 OK (1 Skip), Delta 18 geändert / 0 entfernt
- Version 1.1.75 · Android-Versionscode 92 · Paket `de.wiesbadensurvivors.ws2` · minSdk 26 · targetSdk 36 · `arm64-v8a`

| Artefakt | Bytes | SHA-256 |
| --- | ---: | --- |
| `WiesbadenSurvivors2-1.1.75-Windows-x64.zip` | 428.586.185 | `4cbf3fcdcffba4e037193e7ba4fa639a5e54cefd6c1f97fcae649975c91f5b26` |
| `WiesbadenSurvivors2-1.1.75-Android-arm64.apk` | 233.916.991 | `e19bf6a546f4a0a8aab8d267696c6c746f3b6110ff407425215eefe57cf8273a` |
<!-- RELEASE_VALUES:END -->

### Android-APK 1.1.75

Die Android-Zeile im generierten Block oben nennt Paket, Version, Versionscode,
minSdk, targetSdk und `arm64-v8a`; die APK trägt die v2-Signatur mit dem
Release-Signer.

## Offen

- Menschliche Telefon-Testrunde (BINKA-40-Hörbarkeit, Flash-Empfänger,
  Spielgefühl, Ergebnisbildschirm per Touch) und LAN-Test mit zwei echten
  Geräten.
- Android-Gerätecheck 1.1.75 ohne ADB-Gerät nicht möglich.
- Selbst gehosteter Windows-Runner `WS2-HP-UE59` offline; der Tag-Lauf
  überspringt den Windows-Job deshalb sauber und dokumentiert, der lokale Lauf
  mit UE 5.9 hat gebaut und veröffentlicht.
