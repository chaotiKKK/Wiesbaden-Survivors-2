# Vorab-Spawnhinweise, Boss-Texturen und Kamera-Option – 1.1.37

Stand 17. Dezember 2026. 1.1.37 baut auf dem veröffentlichten 1.1.36 auf.
Gegner-Spawns kündigen sich jetzt wie bei Brotato vorher auf dem Boden an,
Bosse haben Texturen und Animationen, die 3rd-Person-Kamera ist in den Optionen
wählbar und im Titelmenü gibt es wieder **Nach Update suchen**.

## Änderungen

- **Vorab-Spawnhinweise wie bei Brotato.** Jeder Gegner-Spawn kündigt sich vor
  seinem Erscheinen auf dem Boden an. Die Warnfläche wächst während der
  Vorwarnzeit, ein heller Kern füllt sich bis zum Spawn und die
  Strich-Schraffur bleibt lesbar. Reguläre Wellen-Beats zeigen 0,64 s
  Vorwarnung, der Schlussblock (Catch-up) 0,24 s mit größerer Fläche und
  Nachglüh-Ring (0,42 s), Beschwörer- und Boss-Adds 0,64 s. Die Zeiten stehen
  an einer Stelle (`WS2SpawnTelegraphVisual::WaveBeatLeadSeconds`,
  `CatchUpLeadSeconds`, `CrowdLeadSeconds`) und werden von WaveDirector,
  Crowd-Warteschlange und Anzeige gemeinsam gelesen.
- **HUD zeigt Vorwarnzeit und Anzahl.** Aus denselben replizierten
  Telegraphen-Zeilen berechnet die Anzeige die exakte Restzeit bis zum
  nächsten Spawn und zeigt sie unter dem Wellentimer:
  „VORWARNUNG · 3 GEGNER · 0.4 s“ bzw. „SCHLUSSBLOCK · 6 GEGNER · 0.2 s“.
  Die Zeile aktualisiert sich mit jedem Netz-Update und verschwindet, sobald
  kein Spawn mehr angekündigt ist.
- **Ungenau angezeigte Infos korrigiert.** Der Schlussblock hieß fälschlich
  „NAHKAMPF“; er enthält den Rest des Wellen-Rosters und heißt jetzt
  „SCHLUSSBLOCK · LETZTE GEGNER“. Die Gegner-Zeile zeigte „12/80 max“ und
  meinte damit den Höchststand; sie heißt jetzt „12 / max 80“. Die FPS-Zeile
  zeigte den Lauf-Mittelwert und ist als „FPS Ø“ beschriftet. Veraltete
  Kommentare zum angeblich fehlenden Wellen-Hinweis sind bereinigt.
- **Bosse mit Texturen.** Acht neue 512×512-Texturpaare (Basis + Glut) in
  `Art/Textures/Bosses/` werden von `Tools/import_boss_textures.py` als
  `T_Boss_<Name>_Base` / `_Glow` nach `/Game/Art/Bosses/Textures` importiert.
  Das neue Material `M_WS2BossSurface` (lit, ISM-fähig) kombiniert Basis-Textur
  mit Boss-Farbe (`Tint`), Glut-Textur mit pulsierender Emission (`GlowStrength`,
  Time-Puls) und dem Ladeparameter `Charge`. Die sechs nicht bemalten Bosse
  (Nerobahn, Kochbrunnen, Rogueki, Bergbahn, Sirenkollektiv, Thermalquelle)
  nutzen das Textur-Material; Kurhaus und Marktturm behalten ihre bemalten
  Innenstadt-Meshes. Fehlt ein Asset, bleibt der alte Farb-Fallback.
- **Bosse mit Animationen.** Alle Bosse atmen sichtbar (Bewegung ±5,5 cm,
  Skalierung ±3 %, Rollen ±2,2°), lehnen sich beim Aufladen eines Angriffs
  zurück (Neigung −9°, Skalierung +3,5 %, Absenkung), und der Ladefortschritt
  speist die Glut (Material-Parameter `Charge`). Die beiden bemalten
  Stadtbosse behalten zusätzlich ihre bestehende Windup-Färbung.
- **3rd-Person-Kamera wählbar.** Die Kamera-Umschaltung (Taste V, weiterhin
  umbelegbar) war vorhanden, aber nicht in der Oberfläche. Jetzt gibt es in
  **Optionen → Bild und Bewegung** den Schalter „Kamera · 3RD PERSON · AN/AUS“,
  der die Einstellung `ThirdPersonCamera` in `GameUserSettings.ini` speichert
  und sofort auf die Kamera anwendet. Die Taste steht außerdem in der
  Tastenbelegung und auf der Steuerungsseite. Die Einstellung wird beim
  Kamera-Aufbau erneut angewendet.
- **Nach Update suchen.** Das Titelmenü hat wieder die Schaltfläche
  **Nach Update suchen** (unter „Was ist neu“ / „Beenden“). Sie startet sofort
  die manuelle Prüfung (`WS2CheckForUpdates`) und zeigt darunter den Status
  („Suche nach Updates …“, „Neue Version gefunden.“, „Deine Version ist
  aktuell.“ oder „Updatesuche fehlgeschlagen. Erneut versuchen.“); bei einem
  Treffer erscheint wie bisher das Update-Banner.
- **Erhalten aus 1.1.36.** Fünfte Waffenstufe (T4) für alle 45 Waffen,
  Gegner-Schiebe-Fix, Auto-Zielsuche, Shop-Rerolls und alle Änderungen aus
  1.1.34 bleiben enthalten.

## Prüfstatus

- Editor-Build: `Result: Succeeded`; Automationstests **124 von 124 bestanden,
  0 Fehlschläge** (`Build/automation_full_1.1.37.log`, Zeile 5229), darunter die
  erweiterten `WS2.HUD.CatchUpTelegraph.Feedback` und
  `WS2.HUD.WaveClock.Modes`.
- Release-Build: `RELEASE_BUILD_OK steps=3 attempts=3` für Shipping, Editor und
  BuildCookRun (`Build/release_all_1.1.37_local.log`).
- Windows-Paket `WiesbadenSurvivors2-1.1.37.zip`: 476.857.344 Bytes, SHA-256
  `78519BD1E6A8E923F6CC15D4B6B07AC3054E60053F888CFEFC33B4CA4B68927E`;
  Debug-Symbole (75.322.724 Bytes, SHA-256
  `55670DA100BADCFDC6608EA20EE6E4084355457A0836E648473D321F08E55581`),
  Engine-Extras (21.828.121 Bytes, SHA-256
  `C4666525047504017D0DB12EFD2E7830A287539B68A365854D12ADC13772A503`) und
  `.sha256` (319 Bytes). `--verify`, `--check-docs` und `--check-reproducible`
  bestehen.
- Android-ARM64-APK `WiesbadenSurvivors2-1.1.37-Android-arm64.apk`:
  320.406.723 Bytes, SHA-256
  `CBB1A58BC488CF406D90A715939C00FD21A3C9C2626E9E772EA25B714994C387`,
  Versionscode 54, `Android package verified`. Die Update-Simulation
  1.1.36 → 1.1.37 ist bestanden (`RELEASE_ALL_LOCAL_OK`).
- Veröffentlichung: `RELEASE_ALL_OK v1.1.37 published and verified (7 assets)`
  (`Build/release_all_1.1.37_publish.log`, Exit 0); alle sieben Assets über
  die GitHub-API mit Größe und SHA-256 geprüft. Release:
  https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.37
- Boss-Texturen: `python Art/scripts/gen_boss_textures.py` erzeugt 16 Texturen
  (`Art/Export/Bosses/boss_texture_manifest.json`), der Unreal-Import meldet
  `BOSS TEXTURE IMPORT OK textures=16` (`Build/boss_texture_import.log`).
- Python-Gates grün: `check_character_evidence.py`, `check_progression.py`,
  `check_lobby_ui.py` (`LOBBY_UI_CHECK_OK checks=40`),
  `check_doves_and_darts.py` (`RESULT PASS`), `check_release_workflow.py`
  (`RELEASE_WORKFLOW_PREFLIGHT_OK` inklusive Android-Gate).

Eine vollständige technische Fassung steht in
[Docs/Release-1.1.37.md](../../Release-1.1.37.md).
