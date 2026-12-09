# Wiesbaden Survivors 2 · 1.1.9

Produktkennung `1.1.9`, Android `VersionDisplayName` 1.1.9 und `StoreVersion` 26.

## Was sich ändert

- **V-Sync** und **Bildrate** (60, 120, 144, unbegrenzt) laufen über eigene
  Funktionen, die auch die Automationstests aufrufen. Ein Klick ändert den Wert
  im laufenden Spiel, setzt die Engine-Bildrate und überlebt einen Neustart.
- **Alle Einstellungen zurücksetzen** setzt jetzt auch die **Anzeige** zurück
  (Vollbild/Fenster) und stellt jede der neun Tastenbelegungen wieder her.
  Damit stimmt die Zeile „Alle Einstellungen stehen wieder auf Standard“.
  Musik, die vorher aus war, ist danach wieder an.
- Die Optionsseite **scrollt mit der Tastatur** mit: Wer mit Tab oder den
  Pfeiltasten nach unten geht, bekommt die Tastaturkarte und die
  Zurücksetzen-Zeile sicher ins Bild. Damit ist die Seite auch auf 1600×900
  vollständig erreichbar.

## Prüfstand

- Editor-Build: `Result: Succeeded`.
- Alle 56 Automationstests der Suite `WS2.` bestehen, darunter
  `WS2.Options.VSyncToggle`, `WS2.Options.FrameLimitCycle` und
  `WS2.Options.ResetAllDefaults`.
- Der Reset-Test startet mit Musik aus, 40/30/50 Prozent Lautstärke,
  Deuteranopie, 135 Prozent Schrift, reduzierten Kameraeffekten, geänderter
  Feuertaste, Fenstermodus, V-Sync aus und 144 FPS. Danach prüft er Lautstärken,
  Farbkorrektur, Schrift, Kameraeffekte, alle neun Tastenbelegungen, Musik,
  V-Sync, Bildrate und Anzeige — live und nach dem Neuladen von der Platte.
- Der Bildraten-Zyklus wurde Schritt für Schritt geprüft: 60 → 120 → 144 →
  unbegrenzt → 60, jeweils mit `GEngine->GetMaxFPS()` und der gespeicherten
  Einstellung.
- Gepacktes Spiel, Tastaturweg: `V-Sync · AUS` wird mit Enter zu `V-Sync · AN`,
  die gespeicherte Datei zeigt danach `bUseVSync=True`. Die Bildrate zeigt
  nacheinander `60 FPS`, `120 FPS`, `144 FPS`, `UNBEGRENZT`, `60 FPS`, und
  `FrameRateLimit` folgt jedem Schritt. Der Reset setzt `bUseVSync=True`,
  `FrameRateLimit=0` und `MusicEnabled=True`.
- Neustart des gepackten Spiels: Die Optionsseite zeigt 100 Prozent Lautstärke,
  `MUSIK AN`, 100 Prozent Schrift, `V-Sync · AN` und `Bildrate · UNBEGRENZT`;
  die gespeicherte Datei bestätigt dieselben Werte.
- Erreichbarkeit: Mit Tab und den Pfeiltasten bringt die Optionsseite die
  Tastaturkarte und die Zurücksetzen-Zeile auf 1600×900 vollständig ins Bild.
- Anzeige-Reset im gepackten Spiel: Im Fenstermodus (gespeichert `FullscreenMode=2`)
  setzt der Reset den Modus auf `FullscreenMode=1` zurück, die Seite zeigt wieder
  `ANZEIGE: VOLLBILD`, und ein Neustart liest denselben Wert.
- Belegbilder liegen lokal unter `Saved/MenuProof/119/` (nicht Teil des Downloads).

## Pakete

| Plattform | Datei | Größe | SHA-256 |
| --- | --- | --- | --- |
| Windows x64 | `WiesbadenSurvivors2-1.1.9-Windows-x64.zip` | 423.839.997 B | `92e491c0ada13e1e54ee1b3a12f0c45029223eb725358a1e663d7fc2b03c2d74` |
| Android ARM64 | `WiesbadenSurvivors2-1.1.9-Android-arm64.apk` | 266.811.985 B | `6038ede49212f104315011a16acc49aff4d02d88ddc1aad43f20b9c25a21f8d3` |

- Update-Lauf 1.1.8 → 1.1.9 in der Simulation: 7 von 7 Schritten bestehen
  (Angebot, Download, Prüfsumme, Paket, Einrichtung, Neustart).

Die Prüfsummen stehen auch in `SHA256SUMS.txt` am Release.
