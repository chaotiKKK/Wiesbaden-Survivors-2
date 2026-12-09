# Wiesbaden Survivors 2 · 1.1.8

Produktkennung `1.1.8`, Android `VersionDisplayName` 1.1.8 und `StoreVersion` 25.

## Was sich ändert

- **V-Sync** und **Bildrate** (60, 120, 144, unbegrenzt) laufen über eigene
  Funktionen, die auch die Automationstests aufrufen. Der Test zeigt, dass ein
  Klick den Wert im laufenden Spiel ändert, die Engine-Bildrate setzt und die
  Einstellung einen Neustart überlebt.
- **Alle Einstellungen zurücksetzen** setzt Audio, Schriftgröße, Farbkorrektur,
  Kameraeffekte, Tasten, V-Sync, Bildrate und den Musikschalter zurück. Auch
  Musik, die vorher aus war, ist danach wieder an.
- Die Optionsseite **scrollt mit der Tastatur** mit: Wer mit Tab oder den
  Pfeiltasten nach unten geht, bekommt die Tastaturkarte und die
  Zurücksetzen-Zeile sicher ins Bild. Damit ist die Seite auch auf 1600×900
  vollständig erreichbar.

## Prüfstand

- Editor-Build: `Result: Succeeded`.
- 56 Automationstests der Suite `WS2.` bestehen, darunter die neuen
  `WS2.Options.VSyncToggle`, `WS2.Options.FrameLimitCycle` und
  `WS2.Options.ResetAllDefaults`.
- Der Bildraten-Zyklus wurde Schritt für Schritt geprüft: 60 → 120 → 144 →
  unbegrenzt → 60, jeweils mit `GEngine->GetMaxFPS()` und der gespeicherten
  Einstellung.
- Der Reset-Test startet mit Musik aus, 40/30/50 Prozent Lautstärke,
  Deuteranopie, 135 Prozent Schrift, reduzierten Kameraeffekten, geänderter
  Feuertaste, V-Sync aus und 144 FPS und prüft danach jeden Standardwert.
- Bildschirmfotos aus dem gepackten Spiel: `Saved/MenuProof/118/` (Optionen
  oben, V-Sync AN, 60/120/144 FPS, unbegrenzt, Reset unten, Zustand nach dem
  Neustart).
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

## Pakete

| Plattform | Datei | Größe | SHA-256 |
| --- | --- | --- | --- |
| Windows x64 | `WiesbadenSurvivors2-1.1.8-Windows-x64.zip` | 423.839.300 B | `bb08381893babc3e106614c2be0a2cd17ffc646c5b75abb3644d1e94991c500a` |
| Android ARM64 | `WiesbadenSurvivors2-1.1.8-Android-arm64.apk` | 266.810.397 B | `4ea732536cbc71853d354a2ea14093729a7f70a3b8be359f7d3f208d0268729d` |

Die Prüfsummen stehen auch in `SHA256SUMS.txt` am Release.
