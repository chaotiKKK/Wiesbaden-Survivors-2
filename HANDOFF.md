# Übergabe — WiesbadenSurvivors2

Stand: **2026-11-28**, Branch `master`, HEAD `c2ea1a0`
(`Add real LAN discovery and self-contained runtime helpers`), Tag `v0.2.0`
(zeigt auf `60f0e43`, nicht auf HEAD).

Diese Datei beschreibt den **echten Zustand dieses Checkouts**, nicht einen Plan.
Verbindlich für alle Agents ist zusätzlich `AGENTS.md` (Hard Rules, Build- und
LAN-Details). Vor dem ersten Befehl beides lesen. Befehle, die hier stehen, wurden
in diesem Checkout ausgeführt; Logpfade sind relativ zum Repo-Root.

## Kurzfassung

- **Nichts committet, nichts gepusht.** Der Arbeitsbaum enthält **28 Pfade**
  (14 modifiziert, 14 untracked): alle Pfade der letzten Runde plus diese
  Übergabedatei. `AGENTS.md`, `.codex/`, `.github/` und zehn neue
  `Tools/`-Dateien existieren **nur lokal**. `HANDOFF.md` gehört in den
  Doku-Commit (Gruppe 4) und bleibt bis zur Commit-Freigabe untracked.
- Release `0.2.0-LevelUpProof` ist gebaut, gepackt und verifiziert (`Dist/`).
- Alle Gates waren am 2026-11-28 grün (Belege unten). Der Cook lief mit
  `UE-ZenDataPath` auf `Build/ue-cache/zen`, ohne `Failed to establish oplog`
  und ohne HTTP 507.
- Offen ist keine bekannte Codearbeit, sondern **Entscheidungen**: Commit-Freigabe,
  Plattenplatz, Zwei-Geräte-Abnahme, CI-Lauf auf einem self-hosted Runner.

## Was fertig ist

| Thema | Zustand | Beleg |
| --- | --- | --- |
| LAN-Session mit Late Join, 100-s-Soak, Client-Kill und Reconnect | PASS, 190,8 s, echte Prozesse über `192.168.1.100:7777` | `Build/lan_final_normal.log` |
| Host-Verlust, Host-Neustart und Adresswechsel | implementiert; Adresswechsel-Proof PASS, 165,0 s, 5/5 Wellen, Host 2 auf `192.168.1.150` | `Build/lan_final_address.log` |
| Abort-/Phasen-Cleanup (Alias, Lease, Prozesse, Listener) | bewiesen: `abort_proof` PASS mit 10 Phasen, `phase_proofs` PASS; letzte Kette 10/10 Schritte Exit 0 inkl. zwei gestapelter Abbrüche | `Build/abort_proof.json`, `Build/phase_proofs.json`, `Build/chain_runs.log` |
| Release-Wrapper: UBT-Mutex **und** AutomationTool-Singleton | echter Lauf: 3× `WAIT`, 210 s gewartet, dann `PASS buildcookrun` | `Build/release_cook_verify.log` (Wrapper), `Build/release_buildcookrun.log` (Step) |
| Zen-Cache-Planung auf vollem Volume | `UE-ZenDataPath` auf `Build/ue-cache/zen`, Junction/INI/Registry unverändert, 0× 507 | `Build/release_cook_verify.log` |
| Packaging + deterministische Archive + `--verify` | 24 Payload-Dateien (306,1 MiB; ZIP zusätzlich mit eigenem `SHA256SUMS.txt`), Exit 0 | `Build/package_after_cachefix.log` |
| Release-CI-Preflight (Workflow, Actions, Kommandos, simuliertes Packaging, Docs) | `RELEASE_WORKFLOW_PREFLIGHT_OK` | `Build/gate_workflow2.log` |
| Asset-Pipeline (FBX/GLB/glTF, Einheiten, LODs, Budgets) | Unit-Suiten grün | `Build/gate_units2.log` |
| Doku-Hashes in README/AGENTS/RUNBOOK | 4 Artefakte + 4 Inline-Claims stimmen | `Build/gate_checkdocs3.log` |

## Belege prüfen (schnell)

```bash
grep -a "LAN SESSION PASS" Build/lan_final_normal.log
grep -a "LAN HOST ADDRESS CHANGE PASS" Build/lan_final_address.log
grep -aE "PASS buildcookrun|PASS archive|RELEASE_BUILD_OK" Build/release_cook_verify.log
grep -ac "WAIT  AutomationTool singleton" Build/release_cook_verify.log   # 3
grep -a "data dir" Build/release_buildcookrun.log | head -1
grep -acE "Failed to establish oplog|Insufficient Storage| 507" Build/release_buildcookrun.log   # muss 0 sein
grep -a "DOC_ARTIFACTS_OK" Build/gate_checkdocs3.log
grep -a "RELEASE_WORKFLOW_PREFLIGHT_OK" Build/gate_workflow2.log
grep -aE "Ran 77 tests|^OK$" Build/gate_units2.log
grep -aE "Ran 4 tests|^OK$" Build/final_suite.log
grep -a "RUNNER_EXIT=0" Build/chain_runs.log | tail -1
```

Erwartete Marker: `LAN SESSION PASS`, `LAN HOST ADDRESS CHANGE PASS`,
`PASS buildcookrun`, `RELEASE_BUILD_OK`, `DOC_ARTIFACTS_OK`,
`RELEASE_WORKFLOW_PREFLIGHT_OK`, `Ran 77 tests … OK` (LAN-/Asset-Unit-Suiten),
`Ran 21 tests … OK` (Release-Flow) und `Ran 4 tests … OK` (echte
`Tools/test_lan_session.py`-Szenarien, ca. 10 min).

## Arbeitsbaum (28 Pfade, exakt `git status --porcelain=v1`)

**Entscheidung zu `HANDOFF.md`:** Diese Datei gehört in den Doku-Commit
(Gruppe 4) und soll mit eingecheckt werden, damit der Verweis in `AGENTS.md`
auch in einem frischen Clone funktioniert. Bis zur ausdrücklichen
Commit-Freigabe bleibt sie untracked — deshalb ist sie der 28. Pfad.

<!-- WORKTREE:BEGIN -->
```text
 M .gitignore
 M Docs/LAN_VALIDATION_RUNBOOK.md
 M README.md
 M Source/WS2Gameplay/Private/WS2PlayerController.cpp
 M Source/WS2Gameplay/Private/WS2PlayerPawn.cpp
 M Source/WS2Gameplay/Public/WS2PackageTrace.h
 M Source/WS2Gameplay/Public/WS2PlayerController.h
 M Source/WS2Gameplay/WS2Gameplay.Build.cs
 M Tools/attach_asset_lods.py
 M Tools/import_assets.py
 M Tools/import_lods.py
 M Tools/package_windows_release.py
 M Tools/run_packaged_mp_proof.py
 M Tools/test_lan_tools.py
?? .codex/
?? .github/
?? AGENTS.md
?? HANDOFF.md
?? Tools/asset_pipeline.py
?? Tools/check_release_workflow.py
?? Tools/lan_session_proof.py
?? Tools/release_build.py
?? Tools/test_asset_pipeline.py
?? Tools/test_lan_session.py
?? Tools/test_release_flow.py
?? Tools/ue_cache_plan.py
?? Tools/ue_import.py
?? Tools/unreal_step.py
```
<!-- WORKTREE:END -->

Zählung: 14 × `M`, 14 × `??`, zusammen 28.

Vorschlag für thematische Commits (vor dem Stagen `git diff` lesen; README und
`AGENTS.md` enthalten Abschnitte zu allen Themen, daher entweder passende Hunks
stagen oder als letzten Doku-Commit führen). Die vier Gruppen enthalten zusammen
genau die 28 Pfade aus der Liste oben, jeden genau einmal:

1. **Asset-Pipeline + Meshy (8):** `.codex/`, `.gitignore`,
   `Tools/asset_pipeline.py`, `Tools/attach_asset_lods.py`,
   `Tools/import_assets.py`, `Tools/import_lods.py`,
   `Tools/test_asset_pipeline.py`, `Tools/ue_import.py`.
2. **LAN-Multiplayer (10):** `Docs/LAN_VALIDATION_RUNBOOK.md`,
   `Source/WS2Gameplay/Private/WS2PlayerController.cpp`,
   `Source/WS2Gameplay/Private/WS2PlayerPawn.cpp`,
   `Source/WS2Gameplay/Public/WS2PackageTrace.h`,
   `Source/WS2Gameplay/Public/WS2PlayerController.h`,
   `Source/WS2Gameplay/WS2Gameplay.Build.cs`, `Tools/lan_session_proof.py`,
   `Tools/run_packaged_mp_proof.py`, `Tools/test_lan_session.py`,
   `Tools/test_lan_tools.py`.
3. **Release-Pipeline + CI (7):** `.github/`,
   `Tools/check_release_workflow.py`, `Tools/package_windows_release.py`,
   `Tools/release_build.py`, `Tools/test_release_flow.py`,
   `Tools/ue_cache_plan.py`, `Tools/unreal_step.py`.
4. **Doku (3):** `AGENTS.md`, `HANDOFF.md`, `README.md`.

## Nächste Schritte

### P0 — Commit-Freigabe (Nutzerentscheidung)

Ohne ausdrückliche Freigabe **nicht committen und nicht pushen**. Der gesamte
Fortschritt dieser Runde (Multiplayer-Härtung, Cache-/UAT-Pipeline, CI-Workflow,
Doku) liegt als **28 Pfade inkl. `HANDOFF.md`** ungesichert im Arbeitsbaum. Wenn
die Freigabe kommt: erst `git diff`/`git status` prüfen, dann die thematischen
Commits oben; Commit-Footer wie im Repo üblich.

### P1 — Plattenplatz (Nutzerentscheidung)

Momentaufnahme 2026-11-28: `C:` **13 GiB** frei (der Cache-Plan meldet 12,1 GiB),
`E:` 1,3 GiB (99–100 % belegt). Die Werte schwanken; vor einem Build
`python Tools/ue_cache_plan.py` laufen lassen. Der Plan erkennt die Lage korrekt
und lenkt den Cook nach `Build/ue-cache/zen` (12,1 GiB frei auf C:). Fällt C:
unter die 4-GiB-Schwelle, gibt es kein Ziel mit Platz und der Build stoppt bewusst
mit `FAIL  cache: …` (kein Build-Defekt).

Optionen (nur nach Entscheidung ausführen): C: entlasten, regenerierbare Caches
löschen (`Build/ue-cache/zen` ≈ 0,4 GB, `Intermediate/`, `DerivedDataCache/`),
alte `Dist/`-Stände entfernen oder den Zen-Cache dauerhaft auf ein Laufwerk mit
Platz legen. **Nicht** die Junction umbiegen, `DefaultEngine.ini` oder die
Registry ändern — dafür gibt es `UE-ZenDataPath` und `--zen-cache-dir`.

### P2 — Zwei-Geräte-Abnahme (nicht hier möglich)

`Docs/LAN_VALIDATION_RUNBOOK.md`: Host und Client starten
`python Tools/run_packaged_mp_proof.py --role host|client`, danach `--merge` der
beiden Reports. Nötig ist ein zweiter PC im selben WLAN/LAN. Das ist eine echte
Außenprüfung, die diese Maschine nicht leisten kann.

### P3 — Release-CI (nicht autorisiert)

`.github/workflows/windows-release.yml` ist statisch und mit simuliertem
Packaging geprüft, lief aber nie auf GitHub: Es braucht einen self-hosted
Windows-Runner mit Label `unreal-5.8`, `UE_ROOT`, Python 3.9+ und einen
Tag-Push. **Nicht** ohne Freigabe pushen.

### P4 — Optionale Härtung

- LAN-Proof auf dem entpackten Runtime-ZIP: `python Tools/run_packaged_mp_proof.py --exe <pfad>`.
- `python Tools/package_windows_release.py --check-reproducible` (deterministische Archive).
- Die in `AGENTS.md` genannten Runner-Lücken bleiben bestehen, bis P2/P3 real liefen.

## Rebuild-Runbook (falls sich Code ändert)

Reihenfolge und erwartete Marker; Zeiten sind Erfahrungswerte dieser Maschine.

```bash
# 0. Diagnose (ändert nichts)
python Tools/ue_cache_plan.py

# 1. Cook + Archive (echter Lauf; wartet auf fremde UBT-/UAT-Builds)
python Tools/release_build.py --version 0.2.0-LevelUpProof --step buildcookrun --budget-seconds 9000

# 2. Paketieren und prüfen
python Tools/package_windows_release.py
python Tools/package_windows_release.py --verify

# 3. Doku-Hashes nachziehen (siehe unten), dann:
python Tools/package_windows_release.py --check-docs

# 4. Release-Preflight (Netzwerk + PyYAML + PowerShell nötig)
python Tools/check_release_workflow.py

# 5. Unit-Suiten
python -m unittest Tools.test_lan_tools Tools.test_asset_pipeline
python -m unittest Tools.test_release_flow

# 6. Echte LAN-Suiten (ca. 10 min; Adresswechsel erhöht sich selbst einmal)
python -m unittest Tools.test_lan_session
python Tools/lan_session_proof.py
python Tools/lan_session_proof.py --host-address-change

# 7. Whitespace
git diff --check
```

Erwartet: `PASS buildcookrun`, `PASS archive`, `RELEASE_BUILD_OK`,
`DOC_ARTIFACTS_OK`, `RELEASE_WORKFLOW_PREFLIGHT_OK`, `OK`,
`LAN SESSION PASS`, `LAN HOST ADDRESS CHANGE PASS`, Exit 0.

**Doku-Hashes:** `--check-docs` prüft nur die `DIST_ARTIFACTS`-Blöcke in
`README.md`, `AGENTS.md`, `Docs/LAN_VALIDATION_RUNBOOK.md` sowie vier
Inline-Claims in `README.md`. Nach jedem Repackage alle vier Werte (drei ZIPs +
`.sha256`) in den drei Blöcken ersetzen, die vier README-Claims und den
Download-Hash im README-Prosa-Text nachziehen. Ein Temp-Helfer dafür lag unter
`%TEMP%\ws2_update_dist_docs.py`; er ist **nicht** Teil des Repos und kann
verschwinden. `--check-docs` nennt jede Abweichung mit Datei und beiden Werten.

## Fallen und Grenzen

- **Fremde Builds:** Ein anderer Unreal-Build auf dieser Maschine hält den
  AutomationTool-Singleton. Der Wrapper wartet und wiederholt
  (`WAIT  AutomationTool singleton …`). Diesen Build **nicht** beenden.
  `BuildCookRun`-Exit 10 + `Global\UnrealBuildTool_Mutex_…` heißt „anderer Build“,
  nicht „SDK fehlt“.
- **Zen:** Junction-Ziel, `DefaultEngine.ini` und
  `HKCU\Software\Epic Games\Zen` nicht anfassen. Der Override gilt nur für den
  Cook-Subprozess; danach ist nichts zurückzustellen.
- **Tests:** Nicht abschwächen, nicht skippen, keine Fehler schlucken. Ein
  rotes Gate wird an der Ursache repariert.
- **LAN-Proofs:** Sie erhöhen sich für den Adresswechsel einmal per UAC und legen
  kurzzeitig `192.168.1.150` an. Danach müssen Lease, Alias, Prozesse und
  Listener 7777/7779 weg sein; Endzustand prüfen:

  ```bash
  tasklist | grep -i Wiesbaden                 # leer
  netstat -ano | grep -E "7777|7779"           # leer
  netsh interface ipv4 show addresses           # nur 192.168.1.100
  ```

- **Große Verzeichnisse:** `Build/`, `Dist/`, `Binaries/`, `Intermediate/`,
  `Saved/`, `DerivedDataCache/` sind ignoriert. Logs und Artefakte gehören nicht
  in einen Commit.
- **Meshy:** `MESHY_API_KEY` nur in der Umgebung; `.codex/config.toml` enthält
  keinen Key. Verbindungstest ist `codex mcp list` plus kostenlose
  `meshy_check_balance`-Abfrage, keine Test-Generierung. Geprüft am 2026-11-28:
  Codex 0.155.0 listet `meshy` als `enabled`. Das Projekt muss in Codex als
  vertrauenswürdig gelten, sonst wird `.codex/config.toml` nicht geladen.

## Artefakte und Hashes

`HANDOFF.md` dupliziert bewusst keine Dateigrößen oder SHA-256-Werte; sie würden
nach dem nächsten Repackage veralten, ohne dass `--check-docs` sie prüft. Die
geprüfte Quelle ist die `DIST_ARTIFACTS`-Tabelle in `README.md` (identisch in
`AGENTS.md` und `Docs/LAN_VALIDATION_RUNBOOK.md`) sowie der echte Inhalt von
`Dist/`.

```bash
python Tools/package_windows_release.py --check-docs   # drei Doku-Tabellen + README-Inline-Claims gegen Dist
python Tools/package_windows_release.py --verify       # Manifeste, Payload-Hashes und die äußere .sha256
```

Nach einem Repackage beide Befehle laufen lassen und die Werte in den drei
geprüften Dokumenten nachziehen. `HANDOFF.md` bleibt dadurch ein reiner Verweis
und kann nicht unbemerkt veralten.

## Prompt für Codex (kopieren)

Codex im Repo-Root starten (`codex`, oder nicht-interaktiv `codex exec "…"`), dann
den folgenden Text als erste Nachricht einfügen:

```text
Du übernimmst WiesbadenSurvivors2 in diesem Checkout. Lies zuerst AGENTS.md und
HANDOFF.md vollständig, dann git status --porcelain und die dort genannten
Beleg-Logs. Fasse in fünf Zeilen den Stand zusammen und schlage die nächsten drei
konkreten Schritte vor.

Regeln: nichts committen oder pushen ohne ausdrückliche Freigabe; keine Tests,
Skips oder Assertions abschwächen; Zen-Junction, DefaultEngine.ini und
Epic-Games\Zen-Registry nicht ändern; fremde Unreal-Builds nicht beenden;
Content/Art nicht als Testnebenwirkung neu schreiben.

Offene Entscheidungen: Commit-Freigabe für die 28 Pfade (inkl. HANDOFF.md),
Platz auf C:/E:, Zwei-Geräte-LAN-Abnahme, CI-Lauf auf self-hosted Runner.
Beginne mit der Bestandsaufnahme, nicht mit einem Rebuild. Frage nur nach, wenn
eine Entscheidung die Arbeit wirklich blockiert.
```
