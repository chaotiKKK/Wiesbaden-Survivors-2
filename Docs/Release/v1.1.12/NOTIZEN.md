**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.12/WiesbadenSurvivors2-1.1.12-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.12/WiesbadenSurvivors2-1.1.12-Android-arm64.apk)** · [SHA-256-Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.12/SHA256SUMS.txt)

## Kleines Update · Version 1.1.12

Diese Version ändert gegenüber 1.1.11 nur eine Sache: Das Titelhintergrundbild zeigt Henry jetzt in der korrigierten Fassung. Das Bild ist 1670 × 941 Pixel groß und liegt als PNG bei.

Spielweise, Figuren, Waffen, Arenen, Ton und Netzwerk bleiben unverändert. Die laufende Figurenintegration ist nicht enthalten.

### Beide Pakete aus einem Stand

Windows-ZIP und Android-APK stammen aus demselben Quellstand. Die Android-Paketkennung, die Signatur und die Update-Prüfung bleiben wie in 1.1.11. Der Android-`versionCode` steigt von 28 auf 29, damit Android das Update installiert.

### So aktualisiert ihr

- **Windows:** Entpackt das ZIP in einen neuen Ordner und startet `Windows/WiesbadenSurvivors2.exe`. Der eingebaute Update-Download prüft beim Start die neue Version.
- **Android:** Installiert die APK über die bisherige Version. Bei gleicher Signatur bleiben die Spieldaten erhalten.

### Prüfsummen

`SHA256SUMS.txt` enthält die SHA-256-Werte beider Pakete. Die beiden `.sha256`-Dateien gehören direkt zum jeweiligen Download.

### Geprüft

- **Windows:** Das veröffentlichte ZIP wurde entpackt und gestartet. Der Titelschirm zeigt das neue Bild und die Version 1.1.12. Eine Runde lief bis Welle 2.
- **Update von 1.1.11:** Mit einer lokalen Testablage wurden Erkennung, Download, SHA-256 und Neustart geprüft. Alle Schritte liefen durch.
- **Android:** Die APK hat die Kennung `de.wiesbadensurvivors.ws2`, `versionCode` 29, dieselbe Signatur wie 1.1.11 und eine gültige v2-Signatur.
- **Nicht geprüft:** Ein Lauf auf einem echten Android-Gerät. Es war kein Gerät angeschlossen.
