# Release auf einen Ersatz-Runner umstellen

Der Tag-Workflow `.github/workflows/windows-release.yml` baut und
veröffentlicht ein Release auf einem Windows-Rechner mit Unreal Engine 5.9.
Der bisherige Runner `WS2-HP-UE59` ist offline.

## Was vorbereitet ist

- Der Workflow liest die Runner-Labels aus der Repository-Variable
  `RELEASE_RUNNER_LABELS`. Ohne Variable gelten die Standard-Labels
  `["self-hosted","windows","x64","unreal-5.9"]`.
- Die gehostete Vorprüfung sucht einen Online-Runner mit allen diesen Labels.
  Fehlt er, wird nur der Windows-Build übersprungen; Vorprüfung und
  Python-Tests laufen weiter.
- Der Build-Job nutzt dieselbe Labelliste. Ein zweiter Rechner mit UE 5.9 kann
  den Build übernehmen. Ein eigenes Zusatz-Label wie `ws2-backup` wählt ihn
  gezielt aus.
- `Tools/test_release_runner_fallback.py` und
  `Tools/check_release_workflow.py` prüfen Standard und Auswahl.
- Der lokale Weg ohne Runner nutzt weiterhin `Tools/release_all.py` und
  `Tools/release_finalize.py`.

Ohne zweiten Rechner lässt sich kein Runner registrieren. Diese Schritte macht
der Nutzer auf dem Ersatz-Rechner und in GitHub.

## 1. Ersatz-Runner einrichten

Der Rechner braucht Windows x64, Unreal Engine 5.9 (Pfad in der
Repository-Variable `UE_ROOT` oder am Standardort, siehe `Docs/BUILD-UE59.md`),
Python 3.9 oder neuer und `gh` im `PATH`. Der Workflow meldet sich selbst mit
`GITHUB_TOKEN` an; ein eigenes `gh`-Login auf dem Runner ist nicht nötig.

In GitHub: Settings → Actions → Runners → New self-hosted runner. Den Token
nicht in das Repository schreiben. Den Runner im eigenen Ordner einrichten.
GitHub vergibt `self-hosted`, `Windows` und `X64` automatisch; dazu kommen die
Zusatz-Labels `unreal-5.9` und optional `ws2-backup`:

```text
.\config.cmd --url https://github.com/chaotiKKK/Wiesbaden-Survivors-2 --token <TOKEN> --labels unreal-5.9,ws2-backup
```

Danach den Runner starten, zum Beispiel im Vordergrund mit `.\run.cmd` oder als
Dienst mit `.\svc.cmd install` und `.\svc.cmd start`. Prüfen, ob er online ist:

```text
gh api repos/chaotiKKK/Wiesbaden-Survivors-2/actions/runners --jq '.runners[] | select(.status == "online") | [.name, ([.labels[].name] | join(","))] | @tsv'
```

## 2. Probelauf auf dem Ersatz-Runner

Im sauberen Arbeitsbaum des Release-Stands:

```text
python Tools/release_all.py --version <Version> --ue-root <Pfad> --stop-after-sim
```

Der Lauf endet mit `RELEASE_ALL_LOCAL_OK ... (not published)`. Optional prüft
`--draft-only` den vollen Weg bis zu einem privaten Entwurf und endet mit
`RELEASE_ALL_DRAFT_OK`. `--draft-only` und `--stop-after-sim` dürfen nicht
zusammen stehen.

## 3. Runner auswählen

**Gleiche Labels:** Der Ersatz-Runner trägt `self-hosted`, `Windows`, `X64` und
`unreal-5.9`; dann ist keine Variable nötig. Fehlt `WS2-HP-UE59`, nimmt der
Workflow den Ersatz-Runner. Eine vorhandene Variable mit alten Labels vorher
löschen (Befehl unter „Zurück zum Standard“).

**Eigenes Zusatz-Label:** Soll nur der Ersatz-Runner bauen, zum Beispiel mit
`ws2-backup`, ersetzt die Variable die Standardliste vollständig. Alle nötigen
Labels eintragen:

```text
gh variable set RELEASE_RUNNER_LABELS --repo chaotiKKK/Wiesbaden-Survivors-2 --body '["self-hosted","windows","x64","unreal-5.9","ws2-backup"]'
gh variable get RELEASE_RUNNER_LABELS --repo chaotiKKK/Wiesbaden-Survivors-2
```

**Zurück zum Standard:** Variable löschen:

```text
gh variable delete RELEASE_RUNNER_LABELS --repo chaotiKKK/Wiesbaden-Survivors-2
```

## 4. Release bauen und veröffentlichen

**Normalfall mit Runner:** Tag `v<Version>` auf `origin` legen und pushen:

```text
git tag -a v<Version> -m "Release <Version>"
git push origin v<Version>
```

Der Workflow startet die gehostete Vorprüfung und danach den Build-Job auf dem
passenden Runner. Der Build-Job baut, verpackt, veröffentlicht und prüft über
`Tools/release_all.py`. Danach den Endzustand prüfen:

```text
python Tools/release_finalize.py --version <Version> --verify-only
```

Nicht gleichzeitig `Tools/release_finalize.py --version <Version>` ohne
`--verify-only` starten: Dieser Weg veröffentlicht aus dem lokalen
`Dist`-Paket. Eins von beidem wählen.

**Tag wurde schon ohne Runner gepusht:** Dann wurde der Build-Job
übersprungen. Sobald ein passender Runner online ist, den Workflow-Lauf
wiederholen; ein neuer Tag ist nicht nötig. In GitHub: Actions → Release
(Windows und Android) → Lauf öffnen → Re-run all jobs. Mit der GitHub-CLI:

```text
gh run list --workflow windows-release.yml --repo chaotiKKK/Wiesbaden-Survivors-2
gh run rerun <RUN_ID> --repo chaotiKKK/Wiesbaden-Survivors-2
```

Die neue Ausführung wertet die Runner-Erkennung neu aus und startet den
Build-Job, wenn ein passender Runner online ist.

## 5. Lokaler Notfallweg ohne Runner

Wenn kein passender Runner online ist, baut und veröffentlicht ein Rechner mit
UE 5.9 lokal. Der Arbeitsbaum muss sauber sein. Ein Entwurf bleibt bei einem
Fehler reparierbar; öffentliche Releases werden nie geändert oder gelöscht.

**Weg A — mit vorbereitetem Paket (empfohlen):**

1. Bauen, verpacken, Delta und Update-Simulation prüfen. Das geht schon vor
   dem Tag; es wird nichts hochgeladen:

   ```text
   python Tools/release_all.py --version <Version> --ue-root <Pfad> --stop-after-sim
   ```

   Erwartet: `RELEASE_ALL_LOCAL_OK ... (not published)`.

2. Tag und Veröffentlichung in einem Schritt:

   ```text
   python Tools/release_finalize.py --version <Version>
   ```

   Das Werkzeug prüft Notizen und Doku, setzt und schiebt den Tag `v<Version>`
   falls nötig, veröffentlicht das fertige Paket über `Tools/release_all.py
   --skip-build --skip-package --skip-sim`, wartet auf die Tag-Workflows,
   wiederholt den Doku-Preflight nach der Veröffentlichung falls nötig und
   prüft Release und Assets.

**Weg B — direkt auf dem Release-Tag:** Der Tag `v<Version>` muss auf `origin`
liegen und auf `HEAD` zeigen:

```text
git tag -a v<Version> -m "Release <Version>"
git push origin v<Version>
python Tools/release_all.py --version <Version> --ue-root <Pfad>
```

Erwartet: `RELEASE_ALL_OK ... verified and public`. Bei einem Fehler während
des Uploads bleibt das Release ein Entwurf; die Reparatur nutzt dasselbe
Paket:

```text
python Tools/release_all.py --version <Version> --skip-build --skip-package --skip-sim
```

Nach einer lokalen Veröffentlichung prüft
`python Tools/release_finalize.py --version <Version> --verify-only` Tag,
Release und Tag-CI. Der übersprungene Build-Job bleibt im Tag-Workflow als
übersprungen dokumentiert.

## Was der Nutzer noch anstoßen muss

1. Einen zweiten Windows-Rechner mit UE 5.9, Python und `gh` als Runner
   registrieren und starten, gern mit Zusatz-Label `ws2-backup`.
2. Auf diesem Rechner den Probelauf `Tools/release_all.py --stop-after-sim`
   bestehen.
3. Die Runner-Labels prüfen und `RELEASE_RUNNER_LABELS` setzen oder löschen.
4. Den Tag pushen oder den übersprungenen Workflow-Lauf wiederholen; ohne
   Runner den lokalen Weg wählen.
