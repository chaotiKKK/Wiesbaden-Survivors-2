# Release auf einen Ersatz-Runner umstellen

Der Tag-Workflow `.github/workflows/windows-release.yml` baut und
veröffentlicht ein Release auf einem Windows-Rechner mit Unreal Engine 5.9.
Der bisherige Runner `WS2-HP-UE59` ist offline.

## Standard und Ersatz

Der Workflow liest die Runner-Labels aus der Repository-Variable
`RELEASE_RUNNER_LABELS`. Ohne Variable gelten die Standard-Labels
`["self-hosted","windows","x64","unreal-5.9"]`. Das ist der bisherige Runner.

Der Ersatz-Runner braucht dieselben Fähigkeiten:

- Windows, x64, Unreal Engine 5.9 (Pfad in `UE_ROOT` oder Standardort, siehe
  `Docs/BUILD-UE59.md`), Python 3.9 oder neuer, `gh` mit Schreibrecht.
- GitHub Actions Runner mit den Labels `self-hosted`, `windows`, `x64`,
  `unreal-5.9`.

## Schritte auf dem Ersatz-Runner

1. UE 5.9 installieren und den Runner bei GitHub registrieren
   (GitHub → Settings → Actions → Runners → New self-hosted runner).
2. Probelauf ohne Veröffentlichung machen:

   ```text
   python Tools/release_all.py --version <Version> --ue-root <Pfad> --stop-after-sim
   ```

   Er endet mit `RELEASE_ALL_LOCAL_OK ... (not published)`.
3. Optional: Entwurfslauf mit `--draft-only`. Er prüft den vollen Weg bis zu
   einem privaten Entwurf und endet mit `RELEASE_ALL_DRAFT_OK`.
   `--draft-only` und `--stop-after-sim` dürfen nicht zusammen stehen.

## Umstellen

1. Repository-Variable setzen (Beispiel mit den Labels des Ersatz-Runners):

   ```text
   gh variable set RELEASE_RUNNER_LABELS --repo chaotiKKK/Wiesbaden-Survivors-2 --body '["self-hosted","windows","x64","unreal-5.9"]'
   ```

   Die Variable gilt nur, wenn der Ersatz-Runner diese Labels trägt. Für einen
   anderen Labelsatz die Liste anpassen; `unreal-5.9`, `self-hosted` und
   `windows` müssen enthalten bleiben.
2. Prüfen: `python Tools/check_release_workflow.py` endet mit
   `RELEASE_WORKFLOW_PREFLIGHT_OK`.
3. Einen Tag `v*` pushen. Der Workflow läuft dann auf dem Ersatz-Runner.
4. Zurückstellen: Variable löschen mit
   `gh variable delete RELEASE_RUNNER_LABELS --repo chaotiKKK/Wiesbaden-Survivors-2`.

## Lokaler Weg ohne Runner

Ist kein Runner online, kann derselbe Lauf lokal auf einem Rechner mit UE 5.9
gemacht werden:

```text
python Tools/release_all.py --version <Version> --ue-root <Pfad>
```

Der Lauf braucht einen sauberen Git-Baum und das Tag `v<Version>` auf `origin`.
Er baut, verpackt, prüft Größe und Update-Simulation, lädt hoch und
veröffentlicht erst nach voller Prüfung. Bei einem Fehler bleibt das Release
ein Entwurf.
