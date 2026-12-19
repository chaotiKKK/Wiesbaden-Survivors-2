# Wiesbaden Survivors 2 · 1.1.49 (Windows und Android)

Stand 19. Dezember 2026. 1.1.49 bringt die erste Ausbaustufe „Sofort spürbar“
für Gameplay und Gunplay: Flow-Meter mit Zugabe, perfektes Ausweichen mit
Zeitlupe und Abklingzeit-Rückgabe, Wellen-Vorschau mit wählbaren Aufträgen,
Kopfgeld-Elite, Arena-Kills, Build-Leiste und Todes-Coach. Dazu kommen die
Härtungen seit dem 1.1.48-Release: gepinntes Android-Signaturzertifikat,
Download-Größenbudget, öffentliche QR-Alias-Prüfung, Testgate im Tag-Workflow
und der LAN-Worst-Case-Checkpoint. Version 1.1.49, Android-Versionscode 66.

**Veröffentlicht:** 19. Dezember 2026, 16:46:45 MEZ
[GitHub-Release v1.1.49](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases/tag/v1.1.49)
(`latest`, neun Assets); Tag `v1.1.49` zeigt auf Commit `5005486`, der
[Tag-Lauf 50500364269](https://github.com/chaotiKKK/Wiesbaden-Survivors-2/actions/runs/50500364269)
hat das Release veröffentlicht (Veröffentlichungsschritt `success`; Lauf
`failure`, weil Runner `WS2-HP-UE59` beim nachgelagerten Artifact-Upload offline
ging). Größen und SHA-256-Werte stehen in
[Docs/Release-1.1.49.md](../../Release-1.1.49.md).

## Das ist neu

### Gameplay und Gunplay

- **Flow und Zugabe.** Schnelle Kills (innerhalb von 2,5 Sekunden) füllen
  drei Flow-Stufen; Elite-Kills zählen dreifach, Boss-Kills fünffach. Auf
  Stufe 3 ist „Zugabe“ bereit: Die nächste Heldenfähigkeit kostet keine
  Abklingzeit. Nach einer ruhigen Phase verfällt die Kette. Eine HUD-Leiste
  und ein pulsierendes Licht am Spieler zeigen den Stand; die Musik wechselt
  auf Stufe 3 in die Druckschicht.
- **Perfektes Ausweichen.** Ein perfekter Dodge gibt 20 % der
  Ausweich-Abklingzeit zurück, zeigt einen Goldring um den Spieler und
  verlangsamt das Spiel kurz (0,30 s, Faktor 0,45).
- **Wellen-Vorschau.** Vor jeder Welle zeigt das HUD Muster, Ereignis oder
  Bosskampf der nächsten Welle samt Kurzbeschreibung. Die Vorschau ist für
  LAN synchronisiert.
- **Wellen-Aufträge.** Vor der Welle lässt sich ein Auftrag wählen:
  „Ohne Treffer“ verlangt eine Welle ohne Spielerschaden und zahlt
  20 Material; „Kopfgeldjagd“ verlangt den rechtzeitigen Abschuss der
  markierten Elite und zahlt einen Gratis-Reroll. Gewählter und aktiver
  Auftrag stehen im HUD und im Laden.
- **Kopfgeld-Elite.** Jede Welle markiert eine Elite als „KOPFGELD“ mit
  Zeitfenster. Ein rechtzeitiger Spieler-Kill zahlt auf ungeraden Wellen
  18 Material, auf geraden Wellen einen Gratis-Reroll. Arena-Hazards zählen
  nicht. Markierungen bevorzugen Boss, Elite und Kopfgeld, damit sie im
  Getümmel sichtbar bleiben.
- **Arena-Kills.** Giftflächen und bewegte Wände verletzen auch Gegner.
  Tötet die Arena einen Gegner, gibt es „ARENA-KILL!“ mit 15 EP und
  4 Material. Bewegte Wände fügen Spielern außerdem Quetschschaden zu.
- **Build-Leiste.** Das HUD zeigt Heldensynergie (Fortschritt und aktive
  Stufe) sowie laufende Buffs mit Restzeit in Sekunden.
- **Todes-Coach.** Nach dem Tod nennt der Ergebnisbildschirm die Ursache
  (Quelle, Angriff, Schaden) und einen passenden Tipp je nach Gegnertyp oder
  Angriffsart.
- **Gratis-Rerolls.** Aufträge und Kopfgeld-Belohnungen können kostenlose
  Rerolls im Laden geben; das HUD und der Reroll-Knopf zeigen die Anzahl.
- **Solo-Checkpoint.** Der Checkpoint speichert Wellenauftrag, Gratis-Rerolls
  und Stufenkarten-Zähler. Die LAN-Fortsetzung ist auch im Worst Case
  abgesichert: Snapshot-Limit 16.384 Bytes, `ShopPicks` höchstens 8.192
  Zeichen, gemessener Worst Case 14.666 Bytes.

### Stabilität und Release

- **Android-Signaturzertifikat gepinnt.** Paketbau, Release-Prüfung,
  LAN-Paket und `--verify-only` verlangen genau das Zertifikat aller
  bisherigen APKs; der Debug-Keystore wird schon vor dem langen Build
  geprüft.
- **Öffentliche QR-Alias-Prüfung.** `release_all.py` prüft
  `releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk` anonym
  per HTTP-HEAD auf HTTP 200 und exakte Asset-Größe.
- **Download-Größenbudget.** `check_download_size.py` prüft die APK gegen
  350 MB (Warnung ab 335 MB) und ist im Release-Pfad und in
  `check_android_release.py` eingebunden. 1.1.48 lag bei 323,2 MB.
- **Testgate vor dem Shipping-Build.** Der Tag-Workflow führt
  `Tools.test_release_flow` und `Tools.test_android_download_qr` aus und
  bricht vor dem Build ab, wenn sie fehlschlagen.
- **Direktdownload unter Windows.** Die Seite „Spiel teilen“ bietet den
  Knopf „Android-App herunterladen“ für dieselbe Alias-URL.
- **Neue Automationsprüfungen.** `WS2.Combat.Flow.StagesAndZugabe`,
  `WS2.Combat.Evade.PerfectRewards`, `WS2.Gameplay.Bounty.Conditions`,
  `WS2.Gameplay.Contracts.Bonus`, `WS2.Gameplay.DeathCoach.CauseAndTip`,
  `WS2.HUD.StageOne.PreviewAndBuildText` und
  `WS2.LAN.HostContinuation.WorstCase`.

### Version

- 1.1.49, Android-Versionscode 66; `WS2WhatsNew.cpp` enthält einen neuen
  Eintrag `1.1.49`, die Einträge `1.1.48` und `1.1.47` bleiben erhalten.

## Prüfungen

- Editor-Build 1.1.49: `PASS editor`, `RELEASE_BUILD_OK`.
- Automationstests (8/8 Success): `WS2.Combat.Evade.PerfectRewards`,
  `WS2.Combat.Evade.PerfectWindow`, `WS2.Combat.Flow.StagesAndZugabe`,
  `WS2.Gameplay.Bounty.Conditions`, `WS2.Gameplay.Contracts.Bonus`,
  `WS2.Gameplay.DeathCoach.CauseAndTip`,
  `WS2.HUD.StageOne.PreviewAndBuildText`,
  `WS2.LAN.HostContinuation.WorstCase` (14.666 Bytes bei Limit 16.384).
- Download-Größen-Gate an der gebauten 1.1.49-APK:
  `DOWNLOAD_SIZE_OK 1.1.49 apk_bytes=323229907 budget_bytes=350000000`
  (lokaler Kandidat, 26,8 MB Luft). Im Tag-Lauf an der veröffentlichten APK:
  `DOWNLOAD_SIZE_OK 1.1.49 apk_bytes=323231311 budget_bytes=350000000`
  (26.768.689 Bytes Luft).
- Python: `Tools.test_release_147_ux`, `Tools.test_release_flow`,
  `Tools.test_android_update_install`, `Tools.test_download_size` und
  `Tools.test_android_download_qr` OK; `check_progression.py` PASS;
  `check_release_workflow.py` → `RELEASE_WORKFLOW_PREFLIGHT_OK`;
  `git diff --check` ohne Befund.
- Einzelheiten und die veröffentlichten Prüfwerte stehen nach dem Tag-Lauf
  in `Docs/Release-1.1.49.md`.
