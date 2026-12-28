#!/usr/bin/env python3
"""Finalize and verify one release without hand-clicking steps on one PC.

One command performs the complete repository-side release sequence:

1. check the release notes ``Docs/Release/v<version>/NOTIZEN.md`` and the
   generated docs (``release_docs.py --check-docs``, ``bump_release.py --check``),
2. require a clean tree, create (or with ``--move-tag`` move) the annotated tag
   ``v<version>`` on HEAD and push it to the remote,
3. publish through the single publisher ``Tools/release_all.py`` with
   ``--skip-build --skip-package --skip-sim`` (uses the packaged ``Dist`` files,
   creates/repairs the draft, uploads, verifies and makes it public),
4. wait for the tag workflows ``windows-release.yml`` and
   ``python-tests.yml`` at the tag commit,
5. check the hosted preflight step "Check documented artifacts" after the
   release exists; if it was skipped on the first run, rerun only the preflight
   job through the Actions API and wait again (transient empty or malformed job
   listings during the restart are retried a bounded number of times),
6. verify the final state: remote tag at HEAD, release public, stable and
   latest, 9 uploaded assets matching the build manifest, release body equal to
   ``NOTIZEN.md``.

``--verify-only`` skips steps 1-3 (no tag, no publish, no local ``Dist``
needed) and only verifies tag, release and tag CI; it is safe on a GitHub-hosted
runner and is used by ``.github/workflows/release-finalize.yml``.  All GitHub
access uses ``gh api``/the Actions API; the script never runs a direct release
write itself, only ``Tools/release_all.py`` does.

Usage:
    python Tools/release_finalize.py --version 1.1.74 --dry-run
    python Tools/release_finalize.py --version 1.1.74
    python Tools/release_finalize.py --version 1.1.74 --verify-only
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "Tools"
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import release_all  # noqa: E402

PRODUCT = release_all.PRODUCT
WINDOWS_WORKFLOW = "windows-release.yml"
PYTHON_WORKFLOW = "python-tests.yml"
DOCS_STEP_NAME = "Check documented artifacts"
VERDICT_OK = "RELEASE_FINALIZE_OK"
VERDICT_DRY_RUN = "RELEASE_FINALIZE_DRY_RUN"
VERDICT_FAILED = "RELEASE_FINALIZE_FAILED"
RELEASE_ASSET_COUNT = 9
PREFLIGHT_JOB_MAX_ATTEMPTS = 6
PREFLIGHT_JOB_RETRY_DELAY = 5.0
PERMANENT_HTTP_ERROR = re.compile(r"(?:HTTP\s+|status\s+)(401|403|404)\b", re.IGNORECASE)


class FinalizeError(RuntimeError):
    pass


def run_process(command, timeout=120, cwd=None):
    """Run one command and return (returncode, stdout, stderr) as text."""
    try:
        completed = subprocess.run(
            [str(part) for part in command],
            cwd=str(cwd) if cwd else None,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        return 127, "", str(error)
    return completed.returncode, completed.stdout or "", completed.stderr or ""


def _normalize(text: str) -> str:
    return release_all.normalize_release_text(text)


def _notes_path(version: str, root: Path) -> Path:
    return root / "Docs" / "Release" / f"v{version}" / "NOTIZEN.md"


def _manifest_path(version: str, root: Path) -> Path:
    return root / "Docs" / "Release" / f"v{version}" / "manifest.json"


def _load_manifest(version: str, root: Path) -> dict:
    path = _manifest_path(version, root)
    try:
        manifest = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as error:
        raise FinalizeError(f"cannot read build manifest {path}: {error}") from error
    if not isinstance(manifest, dict) or manifest.get("version") != version:
        raise FinalizeError(f"build manifest {path} does not belong to {version}")
    if not isinstance(manifest.get("artifacts"), dict) or not manifest["artifacts"]:
        raise FinalizeError(f"build manifest {path} has no artifacts")
    return manifest


def _delta_asset_name(manifest: dict) -> str:
    names = [name for name in manifest["artifacts"] if name.endswith("-Windows-x64-delta.zip")]
    if len(names) != 1:
        raise FinalizeError(f"build manifest names {len(names)} delta archives, expected exactly one")
    return names[0]


def expected_release_assets(version: str, manifest: dict) -> list[str]:
    names = set(release_all.network_asset_names(version).values())
    names.add(_delta_asset_name(manifest))
    return sorted(names)


def _gh_api(runner, repo: str, endpoint: str, *, method: str | None = None,
            headers: list[str] | None = None, timeout: float = 120.0) -> str:
    command = ["gh", "api"]
    if method:
        command += ["--method", method]
    for header in headers or []:
        command += ["-H", header]
    command.append(endpoint.replace("{repo}", repo))
    rc, stdout, stderr = runner(command, timeout=timeout)
    if rc != 0:
        raise FinalizeError(f"gh api {endpoint} failed (exit {rc}): "
                            f"{(stderr or stdout).strip()[:400]}")
    return stdout


def _gh_json(runner, repo: str, endpoint: str, *, timeout: float = 120.0):
    text = _gh_api(runner, repo, endpoint, timeout=timeout)
    try:
        return json.loads(text)
    except (ValueError, TypeError) as error:
        raise FinalizeError(f"gh api {endpoint} returned invalid JSON: {error}") from error


def _git(runner, root: Path, args: list[str], *, timeout: float = 120.0) -> tuple[int, str, str]:
    return runner(["git", "-C", str(root)] + args, timeout=timeout)


def _git_ok(runner, root: Path, args: list[str], label: str, *, timeout: float = 120.0) -> str:
    rc, stdout, stderr = _git(runner, root, args, timeout=timeout)
    if rc != 0:
        raise FinalizeError(f"{label} failed (exit {rc}): {(stderr or stdout).strip()[:400]}")
    return stdout.strip()


def _check_notes(version: str, root: Path, echo) -> Path:
    notes = _notes_path(version, root)
    if not notes.is_file():
        raise FinalizeError(f"release notes are missing: {notes}")
    text = notes.read_text(encoding="utf-8", errors="replace")
    if not text.strip():
        raise FinalizeError(f"release notes are empty: {notes}")
    if version not in text:
        raise FinalizeError(f"release notes {notes} do not name version {version}")
    label = str(notes.relative_to(root)).replace("\\", "/") if root in notes.parents else str(notes)
    echo(f"PASS notes: {label} ({len(text.encode('utf-8'))} bytes, names {version})")
    return notes


def _check_local_docs(runner, version: str, root: Path, echo) -> None:
    rc, stdout, stderr = runner(
        [sys.executable, str(root / "Tools" / "release_docs.py"), "--check-docs",
         "--version", version, "--root", str(root)], timeout=300,
    )
    output = (stdout + stderr).strip()
    if rc != 0 or "RELEASE_DOCS_OK" not in output:
        raise FinalizeError("release docs check failed: " + (output[-500:] or f"exit {rc}"))
    echo("PASS docs: manifest, generated blocks and release notes match")
    rc, stdout, stderr = runner(
        [sys.executable, str(root / "Tools" / "bump_release.py"), "--check"], timeout=120,
    )
    output = (stdout + stderr).strip()
    if rc != 0 or "VERSION_SYNC_OK" not in output:
        raise FinalizeError("version sync check failed: " + (output[-500:] or f"exit {rc}"))
    echo("PASS version: " + next((line for line in output.splitlines()
                                  if "VERSION_SYNC_OK" in line), "VERSION_SYNC_OK"))


def _remote_tag(runner, root: Path, remote: str, tag: str) -> str | None:
    rc, stdout, stderr = _git(
        runner, root, ["ls-remote", "--tags", remote, f"refs/tags/{tag}", f"refs/tags/{tag}^{{}}"],
        timeout=120,
    )
    if rc != 0:
        raise FinalizeError(f"git ls-remote failed (exit {rc}): {(stderr or stdout).strip()[:400]}")
    direct = None
    peeled = None
    for line in stdout.splitlines():
        parts = line.split()
        if len(parts) < 2:
            continue
        if parts[1] == f"refs/tags/{tag}^{{}}":
            peeled = parts[0]
        elif parts[1] == f"refs/tags/{tag}":
            direct = parts[0]
    return peeled or direct


def _tag_state(runner, root: Path, remote: str, tag: str) -> tuple[str | None, str | None]:
    rc, stdout, _stderr = _git(runner, root, ["rev-parse", "-q", "--verify", f"refs/tags/{tag}^{{commit}}"])
    local = stdout.strip() if rc == 0 and stdout.strip() else None
    remote_commit = _remote_tag(runner, root, remote, tag)
    return local, remote_commit


def _create_and_push_tag(runner, root: Path, remote: str, tag: str, version: str, head: str,
                         local_commit: str | None, remote_commit: str | None,
                         move_tag: bool, echo) -> tuple[bool, bool]:
    created = False
    pushed = False
    if local_commit is not None and local_commit != head and not move_tag:
        raise FinalizeError(f"tag {tag} already exists at {local_commit[:12]}, HEAD is {head[:12]}; "
                            "rerun with --move-tag to move it")
    if local_commit is None:
        _git_ok(runner, root, ["tag", "-a", tag, "-m", f"Wiesbaden Survivors 2 {version}", head],
                f"create tag {tag}")
        created = True
        echo(f"PASS tag: created annotated tag {tag} at {head[:12]}")
    elif local_commit != head:
        _git_ok(runner, root, ["tag", "-fa", tag, "-m", f"Wiesbaden Survivors 2 {version}", head],
                f"move tag {tag}")
        created = True
        echo(f"PASS tag: moved annotated tag {tag} from {local_commit[:12]} to {head[:12]}")
    else:
        echo(f"PASS tag: {tag} already at HEAD {head[:12]}")

    if remote_commit is not None and remote_commit != head and not move_tag:
        raise FinalizeError(f"tag {tag} on {remote} points at {remote_commit[:12]}, HEAD is "
                            f"{head[:12]}; rerun with --move-tag to move it")
    if remote_commit != head:
        push = ["push"]
        if created or remote_commit is not None:
            push.append("--force")
        push += [remote, f"refs/tags/{tag}"]
        _git_ok(runner, root, push, f"push tag {tag}", timeout=300)
        pushed = True
        echo(f"PASS tag: pushed {tag} to {remote}")
        confirmed = _remote_tag(runner, root, remote, tag)
        if confirmed != head:
            raise FinalizeError(f"tag {tag} on {remote} reports {confirmed}, expected {head}")
    else:
        echo(f"PASS tag: {tag} already on {remote} at {head[:12]}")
    return created, pushed


def _publish(runner, version: str, root: Path, echo) -> None:
    command = [sys.executable, str(root / "Tools" / "release_all.py"), "--version", version,
               "--skip-build", "--skip-package", "--skip-sim"]
    rc, stdout, stderr = runner(command, timeout=7200)
    for line in (stdout or "").splitlines():
        if line.strip():
            echo("  " + line.rstrip())
    if rc != 0 or "RELEASE_ALL_OK" not in (stdout or ""):
        detail = (stderr or stdout).strip()[-600:]
        raise FinalizeError(f"release_all.py publish failed (exit {rc}): {detail}")
    echo(f"PASS publish: release_all.py reported RELEASE_ALL_OK for {version}")


def _latest_run(runner, repo: str, workflow: str, sha: str) -> dict | None:
    data = _gh_json(
        runner, repo,
        f"repos/{{repo}}/actions/workflows/{workflow}/runs?head_sha={sha}&per_page=20",
    )
    runs = data.get("workflow_runs") if isinstance(data, dict) else None
    if not isinstance(runs, list):
        return None
    matches = [
        run for run in runs
        if isinstance(run, dict) and run.get("head_sha") == sha
        and run.get("event") in (None, "push")
    ]
    if not matches:
        return None
    return max(matches, key=lambda run: int(run.get("id") or 0))


def _wait_for_run(runner, repo: str, workflow: str, sha: str, *, deadline: float, poll: float,
                  sleep, clock, label: str) -> dict:
    while True:
        run = _latest_run(runner, repo, workflow, sha)
        if run is not None and run.get("status") == "completed":
            conclusion = run.get("conclusion")
            if conclusion != "success":
                raise FinalizeError(
                    f"{label} run {run.get('id')} for {sha[:12]} ended with {conclusion!r} "
                    f"({run.get('html_url', '')})")
            return run
        if clock() >= deadline:
            if run is None:
                raise FinalizeError(f"timed out waiting for a {label} run for {sha[:12]}")
            raise FinalizeError(f"timed out waiting for {label} run {run.get('id')} "
                                f"(status {run.get('status')!r})")
        sleep(poll)


def _preflight_error_is_permanent(message: str) -> bool:
    """Auth, not-found and missing-tool errors do not get better by waiting."""
    return "(exit 127)" in message or PERMANENT_HTTP_ERROR.search(message) is not None


def _preflight_job_once(runner, repo: str, run_id) -> tuple[dict | None, str | None]:
    """Fetch one preflight job, or return a readable problem for a retry."""
    data = _gh_json(runner, repo, f"repos/{{repo}}/actions/runs/{run_id}/jobs?per_page=100")
    jobs = data.get("jobs") if isinstance(data, dict) else None
    if not isinstance(jobs, list):
        return None, f"run {run_id} returned no jobs list"
    matches = [
        job for job in jobs
        if isinstance(job, dict) and "preflight" in str(job.get("name", "")).lower()
    ]
    if len(matches) != 1:
        return None, (f"run {run_id} has {len(matches)} hosted preflight jobs, "
                      "expected exactly one")
    job = matches[0]
    if not isinstance(job.get("id"), int) or isinstance(job.get("id"), bool):
        return None, f"run {run_id} returned a preflight job without a numeric id"
    if not isinstance(job.get("steps"), list):
        return None, f"run {run_id} returned a preflight job without a steps list"
    return job, None


def _preflight_job(runner, repo: str, run_id, *, label: str = "preflight",
                   sleep=time.sleep, echo=None) -> dict:
    """Return the preflight job, retrying brief empty or malformed job listings.

    GitHub can briefly return an empty or incomplete jobs list right after a
    job rerun starts.  Retry a bounded number of times with a short pause; a
    permanently wrong response fails with the last problem and the attempt
    limit instead of hanging or reporting a misleading zero-job error.
    """
    last_problem = f"run {run_id} returned no usable jobs list"
    for attempt in range(1, PREFLIGHT_JOB_MAX_ATTEMPTS + 1):
        try:
            job, problem = _preflight_job_once(runner, repo, run_id)
        except FinalizeError as error:
            problem = str(error)
            if _preflight_error_is_permanent(problem):
                raise FinalizeError(
                    f"{label}: {problem} (permanent error; not retried; "
                    "check token, permissions and run)"
                ) from error
            job = None
        if job is not None:
            return job
        last_problem = problem or last_problem
        if attempt < PREFLIGHT_JOB_MAX_ATTEMPTS:
            if echo is not None:
                echo(f"WAIT {label}: {last_problem}; retrying in "
                     f"{PREFLIGHT_JOB_RETRY_DELAY:g}s "
                     f"(attempt {attempt}/{PREFLIGHT_JOB_MAX_ATTEMPTS})")
            sleep(PREFLIGHT_JOB_RETRY_DELAY)
    raise FinalizeError(
        f"{label}: {last_problem} (gave up after {PREFLIGHT_JOB_MAX_ATTEMPTS} attempts, "
        f"{PREFLIGHT_JOB_RETRY_DELAY:g}s apart; check the run and rerun with "
        "--verify-only later)"
    )


def _docs_step(job: dict, *, label: str) -> dict:
    steps = job.get("steps") or []
    docs = [
        step for step in steps
        if isinstance(step, dict) and step.get("name") == DOCS_STEP_NAME
    ]
    if len(docs) != 1:
        raise FinalizeError(f"{label}: expected exactly one {DOCS_STEP_NAME!r} step, "
                            f"found {len(docs)}")
    return docs[0]


def _check_tag_ci_docs(runner, repo: str, run: dict, *, deadline: float, poll: float,
                       sleep, clock, echo) -> tuple[dict, bool]:
    """Require the hosted preflight docs step to succeed after the release exists.

    When the step was skipped (release did not exist yet when the tag run
    started), rerun only the hosted preflight job through the Actions API.
    """
    run_id = run.get("id")
    job = _preflight_job(runner, repo, run_id, sleep=sleep, echo=echo)
    step = _docs_step(job, label=f"run {run_id}")
    conclusion = step.get("conclusion")
    if conclusion == "success":
        echo(f"PASS ci-docs: {DOCS_STEP_NAME!r} succeeded in preflight job {job.get('id')}")
        return run, False
    if conclusion != "skipped":
        raise FinalizeError(f"run {run_id}: {DOCS_STEP_NAME!r} ended with {conclusion!r} "
                            f"(job {job.get('id')})")
    job_id = job.get("id")
    old_attempt = int(job.get("run_attempt") or 1)
    echo(f"RETRY preflight job {job_id} of run {run_id}: docs step was skipped before the "
         "release existed")
    _gh_api(runner, repo, f"repos/{{repo}}/actions/jobs/{job_id}/rerun", method="POST")
    while True:
        job = _preflight_job(runner, repo, run_id, sleep=sleep, echo=echo)
        attempt = int(job.get("run_attempt") or 1)
        if attempt > old_attempt and job.get("status") == "completed":
            break
        if clock() >= deadline:
            raise FinalizeError(f"timed out waiting for preflight job {job_id} rerun")
        sleep(poll)
    step = _docs_step(job, label=f"run {run_id} rerun")
    if step.get("conclusion") != "success":
        raise FinalizeError(f"run {run_id}: {DOCS_STEP_NAME!r} after preflight rerun ended with "
                            f"{step.get('conclusion')!r}")
    while True:
        refreshed = _gh_json(runner, repo, f"repos/{{repo}}/actions/runs/{run_id}")
        if refreshed.get("status") == "completed" and refreshed.get("conclusion") == "success":
            echo(f"PASS ci-docs: preflight job {job_id} rerun succeeded; docs step is green")
            return refreshed, True
        if clock() >= deadline:
            raise FinalizeError(f"timed out waiting for run {run_id} after preflight rerun "
                                f"(status {refreshed.get('status')!r})")
        sleep(poll)


def _wait_ci(runner, repo: str, sha: str, *, timeout: float, poll: float,
             sleep, clock, echo) -> dict:
    deadline = clock() + timeout
    windows = _wait_for_run(runner, repo, WINDOWS_WORKFLOW, sha, deadline=deadline, poll=poll,
                            sleep=sleep, clock=clock, label=WINDOWS_WORKFLOW)
    run, rerun = _check_tag_ci_docs(runner, repo, windows, deadline=deadline, poll=poll,
                                    sleep=sleep, clock=clock, echo=echo)
    python_run = _wait_for_run(runner, repo, PYTHON_WORKFLOW, sha, deadline=deadline, poll=poll,
                               sleep=sleep, clock=clock, label=PYTHON_WORKFLOW)
    echo(f"PASS ci: {WINDOWS_WORKFLOW} run {run.get('id')} and {PYTHON_WORKFLOW} run "
         f"{python_run.get('id')} are green for {sha[:12]}")
    return {
        "windows_run": run.get("id"),
        "python_run": python_run.get("id"),
        "docs_step": "success",
        "preflight_rerun": rerun,
    }


def verify_release(runner, repo: str, version: str, root: Path, manifest: dict, *,
                   allow_not_latest: bool = False) -> dict:
    """Verify the public release against NOTIZEN.md and the build manifest."""
    tag = "v" + version
    release = _gh_json(runner, repo, f"repos/{{repo}}/releases/tags/{tag}")
    if not isinstance(release, dict):
        raise FinalizeError(f"release {tag} returned no JSON object")
    problems: list[str] = []
    if release.get("tag_name") != tag:
        problems.append(f"release tag is {release.get('tag_name')!r}, expected {tag!r}")
    if release.get("draft") is not False:
        problems.append(f"release is still a draft (draft={release.get('draft')!r})")
    if release.get("prerelease") is not False:
        problems.append(f"release is a prerelease (prerelease={release.get('prerelease')!r})")
    latest = _gh_json(runner, repo, "repos/{repo}/releases/latest")
    if not isinstance(latest, dict) or latest.get("tag_name") != tag:
        if not allow_not_latest:
            problems.append(f"releases/latest points to {latest.get('tag_name') if isinstance(latest, dict) else '?'!r}, "
                            f"expected {tag!r}")
    notes = _notes_path(version, root)
    if not notes.is_file():
        problems.append(f"local release notes are missing: {notes}")
    else:
        body = release.get("body")
        expected_text = notes.read_text(encoding="utf-8", errors="replace")
        if not isinstance(body, str):
            problems.append("release body is missing")
        elif _normalize(body) != _normalize(expected_text):
            problems.append(f"release body differs from Docs/Release/v{version}/NOTIZEN.md")
    raw_assets = release.get("assets")
    if not isinstance(raw_assets, list):
        problems.append("release has no assets list")
        raw_assets = []
    assets = {}
    for item in raw_assets:
        if isinstance(item, dict) and isinstance(item.get("name"), str):
            assets[item["name"]] = item
    expected_names = expected_release_assets(version, manifest)
    missing = sorted(set(expected_names) - set(assets))
    extra = sorted(set(assets) - set(expected_names))
    if missing:
        problems.append("release is missing assets: " + ", ".join(missing))
    if extra:
        problems.append("release has unexpected assets: " + ", ".join(extra))
    if len(raw_assets) != RELEASE_ASSET_COUNT or len(expected_names) != RELEASE_ASSET_COUNT:
        problems.append(f"expected {RELEASE_ASSET_COUNT} release assets, release lists "
                        f"{len(raw_assets)}, manifest expects {len(expected_names)}")
    digests: dict[str, str] = {}
    sizes: dict[str, int] = {}
    for name, asset in assets.items():
        if asset.get("state") != "uploaded":
            problems.append(f"{name}: state is {asset.get('state')!r}, expected 'uploaded'")
        digest = str(asset.get("digest") or "")
        if not re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
            problems.append(f"{name}: API digest {digest!r} is not sha256:<64 hex>")
        else:
            digests[name] = digest.removeprefix("sha256:")
        size = asset.get("size")
        if not isinstance(size, int) or size <= 0:
            problems.append(f"{name}: invalid size {size!r}")
        else:
            sizes[name] = size
    for name, entry in manifest["artifacts"].items():
        if name not in assets:
            continue
        if digests.get(name) and digests[name] != entry["sha256"]:
            problems.append(f"{name}: release digest {digests[name]} differs from manifest "
                            f"{entry['sha256']}")
        if sizes.get(name) is not None and sizes[name] != int(entry["bytes"]):
            problems.append(f"{name}: release size {sizes[name]} differs from manifest "
                            f"{entry['bytes']}")
    names = release_all.network_asset_names(version)
    alias = names["android_alias"]
    apk = names["android_apk"]
    if alias in assets and apk in assets:
        if digests.get(alias) and digests.get(apk) and digests[alias] != digests[apk]:
            problems.append(f"{alias}: digest differs from {apk}")
        if sizes.get(alias) is not None and sizes.get(apk) is not None \
                and sizes[alias] != sizes[apk]:
            problems.append(f"{alias}: size differs from {apk}")
    # The checksum files are tiny; read them through the Actions/Releases API so
    # verify-only also rejects corrupted sidecars or SHA256SUMS.txt without Dist.
    def asset_text(name: str) -> str | None:
        asset = assets.get(name)
        if asset is None:
            return None
        if not isinstance(asset.get("id"), int):
            problems.append(f"{name}: release asset has no id; cannot verify checksum content")
            return None
        try:
            return _gh_api(runner, repo, f"repos/{{repo}}/releases/assets/{asset['id']}",
                           headers=["Accept: application/octet-stream"], timeout=120)
        except FinalizeError as error:
            problems.append(f"{name}: cannot read asset content: {error}")
            return None

    def check_checksum_file(name: str, expected: dict[str, str]) -> None:
        if name not in assets or not all(expected.values()):
            return
        text = asset_text(name)
        if text is None:
            return
        try:
            parsed = release_all.parse_checksums(text)
        except release_all.ReleaseError as error:
            problems.append(f"{name}: invalid checksum file: {error}")
            return
        if parsed != expected:
            problems.append(f"{name}: checksum content differs from the release assets ({parsed})")

    check_checksum_file(names["sums"], {
        names["windows_zip"]: digests.get(names["windows_zip"], ""),
        apk: digests.get(apk, ""),
    })
    for key, asset_key in (("windows_sha", "windows_zip"), ("android_sha", "android_apk")):
        target = names[asset_key]
        check_checksum_file(names[key], {target: digests.get(target, "")})
    if problems:
        raise FinalizeError(f"release {tag} failed final verification:\n  " + "\n  ".join(problems))
    return {
        "release_id": release.get("id"),
        "tag": tag,
        "assets": len(assets),
        "latest": isinstance(latest, dict) and latest.get("tag_name") == tag,
        "body_matches_notes": True,
    }


def finalize(
    version: str,
    *,
    repo: str | None = None,
    root: Path = ROOT,
    remote: str = "origin",
    verify_only: bool = False,
    skip_publish: bool = False,
    skip_ci: bool = False,
    move_tag: bool = False,
    allow_not_latest: bool = False,
    dry_run: bool = False,
    timeout: float = 18000.0,
    poll: float = 30.0,
    runner=None,
    sleep=time.sleep,
    clock=time.monotonic,
    echo=print,
) -> tuple[int, dict]:
    root = Path(root).resolve()
    tag = "v" + version
    report: dict = {
        "version": version,
        "tag": tag,
        "repo": repo,
        "root": str(root),
        "verify_only": verify_only,
        "dry_run": dry_run,
        "tag_created": False,
        "tag_pushed": False,
        "published": False,
        "ci": None,
        "release": None,
        "verdict": None,
    }
    if runner is None:
        runner = lambda command, timeout=120: run_process(command, timeout=timeout, cwd=root)
    try:
        if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?", version):
            raise FinalizeError(f"invalid version {version!r}")
        if not repo:
            rc, stdout, stderr = runner(["gh", "repo", "view", "--json", "nameWithOwner",
                                         "--jq", ".nameWithOwner"], timeout=60)
            if rc != 0 or not stdout.strip():
                # Fall back to the origin remote URL.
                rc2, remote_url, err2 = _git(runner, root, ["remote", "get-url", remote])
                slug = release_all.parse_github_slug(remote_url.strip()) if rc2 == 0 else None
                if not slug:
                    raise FinalizeError("cannot determine GitHub repo; pass --repo owner/name "
                                        f"({(stderr or err2 or stdout).strip()[:200]})")
                repo = slug
            else:
                repo = stdout.strip()
        report["repo"] = repo
        manifest = _load_manifest(version, root)
        _check_notes(version, root, echo)

        if verify_only:
            rc, stdout, _stderr = _git(runner, root, ["rev-parse", "-q", "--verify",
                                                      f"refs/tags/{tag}^{{commit}}"])
            tag_sha = stdout.strip() if rc == 0 and stdout.strip() else None
            if tag_sha is None:
                tag_sha = _remote_tag(runner, root, remote, tag)
            if not tag_sha:
                raise FinalizeError(f"tag {tag} does not exist locally or on {remote}")
            remote_tag = _remote_tag(runner, root, remote, tag)
            if remote_tag is None:
                raise FinalizeError(f"tag {tag} is not on {remote}")
            if remote_tag != tag_sha:
                raise FinalizeError(f"tag {tag} on {remote} reports {remote_tag[:12]}, local tag is "
                                    f"{tag_sha[:12]}")
            report["commit"] = tag_sha
            echo(f"PASS tag: {tag} at {tag_sha[:12]} (local and {remote})")
        else:
            _check_local_docs(runner, version, root, echo)
            status = _git_ok(runner, root, ["status", "--porcelain"], "git status")
            if status:
                raise FinalizeError("working tree is not clean; commit or stash changes first:\n"
                                    + "\n".join(status.splitlines()[:10]))
            echo("PASS tree: working tree is clean")
            head = _git_ok(runner, root, ["rev-parse", "HEAD"], "git rev-parse HEAD")
            if not re.fullmatch(r"[0-9a-f]{40}", head):
                raise FinalizeError(f"unexpected HEAD commit {head!r}")
            local_commit, remote_commit = _tag_state(runner, root, remote, tag)
            report["commit"] = head
            if dry_run:
                if local_commit is None:
                    echo(f"DRY_RUN would create annotated tag {tag} at {head[:12]}")
                elif local_commit != head:
                    if not move_tag:
                        raise FinalizeError(f"tag {tag} exists at {local_commit[:12]} != HEAD "
                                            f"{head[:12]} (use --move-tag)")
                    echo(f"DRY_RUN would move tag {tag} from {local_commit[:12]} to {head[:12]}")
                if remote_commit != head:
                    echo(f"DRY_RUN would push tag {tag} to {remote}")
                if not skip_publish:
                    echo(f"DRY_RUN would run Tools/release_all.py --version {version} "
                         "--skip-build --skip-package --skip-sim")
                if not skip_ci:
                    echo(f"DRY_RUN would wait for {WINDOWS_WORKFLOW} and {PYTHON_WORKFLOW} at "
                         f"{head[:12]}, verify {DOCS_STEP_NAME!r} and rerun preflight if skipped")
                echo(f"DRY_RUN would verify release {tag}: public, latest, "
                      f"{RELEASE_ASSET_COUNT} assets, body equals NOTIZEN.md")
                report["verdict"] = VERDICT_DRY_RUN
                echo(VERDICT_DRY_RUN)
                return 0, report
            created, pushed = _create_and_push_tag(
                runner, root, remote, tag, version, head, local_commit, remote_commit,
                move_tag, echo,
            )
            report["tag_created"] = created
            report["tag_pushed"] = pushed
            if not skip_publish:
                _publish(runner, version, root, echo)
                report["published"] = True
            if not skip_ci:
                report["ci"] = _wait_ci(runner, repo, head, timeout=timeout, poll=poll,
                                        sleep=sleep, clock=clock, echo=echo)
            confirmed = _remote_tag(runner, root, remote, tag)
            if confirmed != head:
                raise FinalizeError(f"remote tag {tag} reports {confirmed}, expected {head}")
            echo(f"PASS tag-final: {tag} on {remote} points at {head[:12]}")
            tag_sha = head

        if verify_only and not skip_ci:
            report["ci"] = _wait_ci(runner, repo, tag_sha, timeout=timeout, poll=poll,
                                    sleep=sleep, clock=clock, echo=echo)
        report["release"] = verify_release(
            runner, repo, version, root, manifest, allow_not_latest=allow_not_latest,
        )
        echo(f"PASS release: {tag} is public, stable, latest={report['release']['latest']}, "
             f"{report['release']['assets']} assets, body equals NOTIZEN.md")
        report["verdict"] = VERDICT_OK
        ci = report.get("ci") or {}
        echo(f"{VERDICT_OK} version={version} tag={tag} commit={tag_sha[:12]} "
             f"windows_run={ci.get('windows_run')} python_run={ci.get('python_run')} "
             f"preflight_rerun={ci.get('preflight_rerun')} assets={report['release']['assets']}")
        return 0, report
    except FinalizeError as error:
        report["verdict"] = VERDICT_FAILED
        report["error"] = str(error)
        print(f"{VERDICT_FAILED}: {error}", file=sys.stderr)
        return 1, report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--version", default=None, help="release version (default: ProjectVersion)")
    parser.add_argument("--repo", default=None, help="owner/name (default: origin remote)")
    parser.add_argument("--remote", default="origin", help="git remote (default: origin)")
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root (for tests)")
    parser.add_argument("--verify-only", action="store_true",
                        help="only verify tag, public release and tag CI; no tag, publish or Dist needed")
    parser.add_argument("--skip-publish", action="store_true",
                        help="skip the Tools/release_all.py publish step after pushing the tag")
    parser.add_argument("--skip-ci", action="store_true", help="skip waiting for tag CI")
    parser.add_argument("--move-tag", action="store_true",
                        help="move an existing tag that points at another commit to HEAD")
    parser.add_argument("--allow-not-latest", action="store_true",
                        help="accept a release that is not GitHub releases/latest")
    parser.add_argument("--dry-run", action="store_true",
                        help="check notes, tree and tag state and print the planned steps only")
    parser.add_argument("--timeout", type=float, default=18000.0,
                        help="CI wait timeout in seconds (default 18000)")
    parser.add_argument("--poll", type=float, default=30.0, help="CI poll interval in seconds (default 30)")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    version = (args.version or "").strip()
    if not version:
        try:
            version = release_all.read_project_version() if root == ROOT else ""
        except Exception:
            version = ""
        if not version:
            text = (root / "Config" / "DefaultGame.ini").read_text(encoding="utf-8-sig")
            match = re.search(r"^\s*ProjectVersion\s*=\s*([0-9][0-9A-Za-z._-]*)\s*$", text, re.M)
            if not match:
                print(f"{VERDICT_FAILED}: ProjectVersion missing in Config/DefaultGame.ini",
                      file=sys.stderr)
                return 1
            version = match.group(1)
    exit_code, _report = finalize(
        version, repo=args.repo, root=root, remote=args.remote,
        verify_only=args.verify_only, skip_publish=args.skip_publish, skip_ci=args.skip_ci,
        move_tag=args.move_tag, allow_not_latest=args.allow_not_latest, dry_run=args.dry_run,
        timeout=args.timeout, poll=args.poll,
    )
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())
