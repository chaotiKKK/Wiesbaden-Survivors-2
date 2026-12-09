**[Windows x64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.13/WiesbadenSurvivors2-1.1.13-Windows-x64.zip)** · **[Android ARM64 herunterladen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.13/WiesbadenSurvivors2-1.1.13-Android-arm64.apk)** · [SHA-256-Prüfsummen](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/download/v1.1.13/SHA256SUMS.txt)

## Update · Version 1.1.13

Windows-ZIP und Android-APK kommen aus demselben Quellstand. Die Android-Kennung
`de.wiesbadensurvivors.ws2`, die Signatur und die Update-Prüfung bleiben wie in 1.1.12.
Der Android-`versionCode` steigt von 29 auf 30, damit Android das Update installiert.

## Neu

- **Touch-Steuerung:** Sichtbare Y-/Schelle-Taste, belegbares Steuerkreuz und
  A/B/X/Y/L/R-Tasten für Android. Große, lesbare Flächen.
- **Windows:** Die mittlere Maustaste löst dieselbe Aktion aus wie die Y-Taste.
- PlayerController gezielt ergänzt, bestehende Eingaben bleiben erhalten.

## Prüfung

- Automatischer Prüflauf: `Tools/check_touch_controls.py` meldet 10 Steuerelemente
  und 6 Tests, Ergebnis OK.
- Windows und Android wurden aus demselben Commit gebaut; Signatur, Kennung und
  Prüfsummen werden vor der Veröffentlichung geprüft.
- **Noch offen:** Test am Android-Gerät, Test der Mehrspieler-Autorität und eine
  vollständige Runde auf Windows mit Touch-/Mausbedienung. Diese Punkte sind hier
  nicht als geprüft dargestellt.

## Hinweise

- Ein Update von 1.1.12 ist auf beiden Plattformen möglich.
- Wenn ein Download fehlt, die Seite neu laden; die Dateien erscheinen nach dem
  Upload.
