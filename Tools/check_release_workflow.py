#!/usr/bin/env python3
"""Fail-loud preflight for the tag-driven Windows release workflow.

Usage:
    python Tools/check_release_workflow.py

The check is intentionally repeatable and does not require a GitHub runner:
it lints the workflow, resolves action pins and inputs over HTTPS, compares
the workflow's commands with the repository's real CLIs, and dry-runs the
release_all.py draft -> verify -> publish state machine against synthetic
assets.  It never writes to the real ``Dist`` tree.

Requires Python 3.9+ with PyYAML.  If actionlint is installed (or present at
``Build/tools/actionlint.exe``) it is used; otherwise a small static fallback
validates the workflow structure and fails on any finding.  An existing
``GH_TOKEN``/``GITHUB_TOKEN`` is used for GitHub API requests if present.
"""

from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path
from typing import Any

try:
    import yaml
except ImportError:  # pragma: no cover - exercised only on a bare Python
    print(
        "RELEASE_WORKFLOW_PREFLIGHT_FAILED: PyYAML is required "
        "(python -m pip install PyYAML)",
        file=sys.stderr,
    )
    raise SystemExit(2)

ROOT = Path(__file__).resolve().parent.parent
WORKFLOW_PATH = ROOT / ".github" / "workflows" / "windows-release.yml"
PYTHON_TESTS_PATH = ROOT / ".github" / "workflows" / "python-tests.yml"
VERSION = "9.9.9"
BUILD_FLAGS = (
    "-noP4",
    "-platform=Win64",
    "-clientconfig=Shipping",
    "-serverconfig=Shipping",
    "-cook",
    "-build",
    "-stage",
    "-pak",
    "-archive",
    "-unattended",
    "-utf8output",
)
HTTP_HEADERS = {
    "Accept": "application/vnd.github+json",
    "User-Agent": "ws2-release-workflow-preflight/1",
}


class PreflightError(RuntimeError):
    pass


def fail(message: str) -> "None":
    raise PreflightError(message)


def require(condition: bool, message: str) -> None:
    if not condition:
        fail(message)


def normalized(run_text: str) -> str:
    """Join PowerShell continuations and collapse whitespace."""
    text = run_text.replace("`\r\n", " ").replace("`\n", " ")
    return re.sub(r"\s+", " ", text).strip()


def require_text(command: str, needle: str, label: str) -> None:
    require(needle.lower() in command.lower(), "%s is missing %r" % (label, needle))


def read_text(path: Path) -> str:
    if not path.is_file():
        fail("required file is missing: %s" % path)
    return path.read_text(encoding="utf-8")


def unittest_modules(command: str) -> list[str]:
    """Return the Tools.test_* module names used by an unittest command."""
    return sorted(set(re.findall(r"Tools\.(test_[A-Za-z0-9_]+)", command)))


REQUIRED_RELEASE_TEST_MODULES = (
    "test_release_runner_fallback",
    "test_release_147_ux",
    "test_camera_impact_debug_gate",
    "test_bump_release",
    "test_marker_palette",
    "test_package_fingerprint",
    "test_release_docs",
    "test_doc_facts",
    "test_phone_test_round",
    "test_release_finalize",
)


def check_python_tests_workflow(release_gate_command: str) -> list[str]:
    """Every release gate test module must also run in the Python-Tests workflow."""
    require(PYTHON_TESTS_PATH.is_file(),
            "python tests workflow is missing: %s" % PYTHON_TESTS_PATH)
    tests_workflow = yaml.safe_load(read_text(PYTHON_TESTS_PATH))
    require(isinstance(tests_workflow, dict),
            "python tests workflow YAML does not contain a mapping")
    jobs = tests_workflow.get("jobs")
    require(isinstance(jobs, dict) and "tests" in jobs,
            "python tests workflow has no tests job")
    test_job = jobs["tests"]
    steps = test_job.get("steps") if isinstance(test_job, dict) else None
    require(isinstance(steps, list) and steps, "python tests workflow has no steps")
    commands = [
        normalized(str(step.get("run", "")))
        for step in steps
        if isinstance(step, dict) and "run" in step
    ]
    gates = [command for command in commands
             if "-m unittest" in command and "Tools.test_" in command]
    require(len(gates) == 1,
            "python tests workflow must run exactly one Tools.test_* gate, found %d"
            % len(gates))
    listed = unittest_modules(gates[0])
    gate = unittest_modules(release_gate_command)
    require(gate, "release tool test gate has no Tools.test_* modules")
    missing = [name for name in gate if name not in listed]
    require(not missing,
            "python tests workflow is missing release gate modules: %s"
            % ", ".join(missing))
    missing_required = [name for name in REQUIRED_RELEASE_TEST_MODULES if name not in listed]
    require(not missing_required,
            "python tests workflow is missing new test modules: %s"
            % ", ".join(missing_required))
    return listed


def find_step(steps: list[dict[str, Any]], needle: str, label: str) -> dict[str, Any]:
    matches = [
        step for step in steps
        if needle.lower() in str(step.get("run", "")).lower()
        or needle.lower() in str(step.get("name", "")).lower()
    ]
    require(len(matches) == 1, "expected exactly one workflow step for %s, found %d" % (label, len(matches)))
    return matches[0]


def check_tag_preflight(workflow: dict[str, Any], python_tests_modules: list[str]) -> None:
    """The tag workflow must stay green when the Windows runner is offline.

    The hosted preflight job runs the complete Python tests, version sync,
    docs artifacts and this preflight.  The Windows build job depends on the
    hosted job's runner detection output and is skipped when no matching
    self-hosted runner is online.
    """
    jobs = workflow.get("jobs")
    require(isinstance(jobs, dict) and "preflight" in jobs,
            "tag workflow has no hosted preflight job")
    preflight = jobs["preflight"]
    build = jobs["build"]
    require(isinstance(preflight, dict), "preflight job is not a mapping")
    runs_on = preflight.get("runs-on")
    require(isinstance(runs_on, str) and runs_on in ("windows-latest", "ubuntu-latest"),
            "preflight job must run on a GitHub-hosted runner, got %r" % (runs_on,))
    permissions = preflight.get("permissions")
    require(isinstance(permissions, dict) and permissions.get("contents") == "read"
            and permissions.get("actions") == "read",
            "preflight job must have contents: read and actions: read permissions")
    steps = preflight.get("steps")
    require(isinstance(steps, list) and steps, "preflight job has no steps")

    test_gate = find_step(steps, "Tools.test_release_flow", "hosted preflight Python test gate")
    test_command = normalized(test_gate["run"])
    preflight_modules = unittest_modules(test_command)
    missing = [name for name in python_tests_modules if name not in preflight_modules]
    require(not missing,
            "hosted preflight Python test gate is missing modules: %s" % ", ".join(missing))
    require_text(test_command, "$LASTEXITCODE", "hosted preflight Python test gate")
    require_text(test_command, "throw", "hosted preflight Python test gate")

    version = find_step(steps, "bump_release.py --check", "hosted version sync check")
    require_text(normalized(version["run"]), "Tools/bump_release.py --check", "version sync check")

    docs = find_step(steps, "package_windows_release.py --check-docs", "hosted docs artifact check")
    docs_command = normalized(docs["run"])
    require_text(docs_command, "--check-docs", "hosted docs artifact check")
    require_text(docs_command, "Tools/release_docs.py --check-docs", "hosted docs artifact check")
    require_text(docs_command, "Tools/check_doc_facts.py", "hosted docs artifact check")
    docs_env = docs.get("env") or {}
    require("WS2_DOC_ARTIFACT_MANIFEST" in docs_env,
            "hosted docs artifact check must use the release asset manifest")
    require("release_exists" in str(docs.get("if", "")),
            "hosted docs artifact check must be conditional on the published release")

    preflight_step = find_step(steps, "Tools/check_release_workflow.py", "hosted workflow preflight")
    require_text(normalized(preflight_step["run"]), "--skip-artifact-gates",
                 "hosted workflow preflight fallback")
    preflight_token_env = preflight_step.get("env") or {}
    require("GITHUB_TOKEN" in preflight_token_env
            or "GITHUB_TOKEN" in normalized(preflight_step["run"]),
            "hosted workflow preflight token handling is missing GITHUB_TOKEN")

    runner = None
    for step in steps:
        if isinstance(step, dict) and "/actions/runners" in str(step.get("run", "")):
            runner = step
            break
    require(runner is not None, "hosted preflight has no self-hosted runner detection step")
    require(runner.get("id") == "runner", "runner detection step must have id 'runner'")
    runner_command = normalized(runner.get("run", ""))
    for needle in ("runner_available=true", "runner_available=false", "GITHUB_STEP_SUMMARY",
                   "online"):
        require_text(runner_command, needle, "hosted runner detection")

    outputs = preflight.get("outputs") or {}
    require(outputs.get("runner_available") == "${{ steps.runner.outputs.runner_available }}",
            "preflight job must export steps.runner.outputs.runner_available")
    needs = build.get("needs")
    needs_list = [needs] if isinstance(needs, str) else list(needs or [])
    require("preflight" in needs_list, "build job must need the hosted preflight job")
    condition = normalized(str(build.get("if", "")))
    require("needs.preflight.outputs.runner_available == 'true'" in condition,
            "build job must be skipped unless the self-hosted runner is online")


def find_actionlint() -> str | None:
    candidates = []
    if os.environ.get("ACTIONLINT"):
        candidates.append(os.environ["ACTIONLINT"])
    on_path = shutil.which("actionlint")
    if on_path:
        candidates.append(on_path)
    candidates.extend(
        str(ROOT / "Build" / "tools" / name)
        for name in ("actionlint.exe", "actionlint")
    )
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return candidate
    return None


def static_fallback(workflow: dict[str, Any]) -> None:
    """A deliberately small fallback when actionlint is unavailable.

    This still fails on malformed top-level structure, empty jobs/steps, and
    missing run/uses keys.  actionlint remains the preferred full linter.
    """
    trigger = workflow.get("on", workflow.get(True))
    require(isinstance(trigger, dict) and "push" in trigger, "workflow has no push trigger")
    pushes = trigger.get("push") or {}
    tags = pushes.get("tags") if isinstance(pushes, dict) else None
    require(isinstance(tags, list) and tags, "workflow push trigger has no tag filter")
    jobs = workflow.get("jobs")
    require(isinstance(jobs, dict) and jobs, "workflow has no jobs")
    for name, job in jobs.items():
        require(isinstance(job, dict), "job %s is not a mapping" % name)
        steps = job.get("steps")
        require(isinstance(steps, list) and steps, "job %s has no steps" % name)
        for index, step in enumerate(steps):
            require(isinstance(step, dict), "job %s step %d is not a mapping" % (name, index))
            require(
                ("run" in step) != ("uses" in step),
                "job %s step %d must have exactly one of run/uses" % (name, index),
            )


def lint_workflow(workflow: dict[str, Any]) -> str:
    actionlint = find_actionlint()
    if actionlint:
        result = subprocess.run(
            [actionlint, "-no-color", "-oneline", str(WORKFLOW_PATH)],
            cwd=ROOT,
            capture_output=True,
            text=True,
        )
        output = (result.stdout or "") + (result.stderr or "")
        require(
            result.returncode == 0 and not output.strip(),
            "actionlint reported findings:\n%s" % output.strip(),
        )
        return "actionlint (%s)" % Path(actionlint).name
    static_fallback(workflow)
    return "static fallback (actionlint unavailable)"


def github_headers() -> dict[str, str]:
    """Use an existing token when present so rate limits do not block preflight."""
    headers = dict(HTTP_HEADERS)
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if token:
        headers["Authorization"] = "Bearer %s" % token
    return headers


def github_json(url: str) -> dict[str, Any]:
    request = urllib.request.Request(url, headers=github_headers())
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            return json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        fail("GitHub request failed (%s): %s" % (exc.code, url))
    except (urllib.error.URLError, TimeoutError) as exc:
        fail("GitHub request failed: %s (%s)" % (url, exc))
    except ValueError as exc:
        fail("GitHub returned invalid JSON for %s: %s" % (url, exc))
    raise AssertionError("unreachable")


def raw_text(url: str) -> str:
    request = urllib.request.Request(url, headers=github_headers())
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            return response.read().decode("utf-8")
    except urllib.error.HTTPError as exc:
        fail("action metadata request failed (%s): %s" % (exc.code, url))
    except (urllib.error.URLError, TimeoutError) as exc:
        fail("action metadata request failed: %s (%s)" % (url, exc))
    raise AssertionError("unreachable")


def major_of(tag: str) -> int:
    match = re.match(r"v?(\d+)", tag)
    if not match:
        fail("cannot determine the major version of %r" % tag)
    return int(match.group(1))


def resolve_actions(workflow: dict[str, Any]) -> list[str]:
    uses = []
    for job in workflow["jobs"].values():
        for step in job["steps"]:
            if "uses" in step:
                uses.append(step["uses"])
    require(uses, "workflow contains no action references")

    resolved = []
    seen = set()
    for use in uses:
        if use in seen:
            continue
        seen.add(use)
        require("@" in use and not use.startswith(("./", "docker://")), "unsupported action reference %r" % use)
        name, ref = use.rsplit("@", 1)
        parts = name.split("/")
        require(len(parts) >= 2, "action reference has no owner/repository: %r" % use)
        owner, repo = parts[0], parts[1]
        subpath = "/".join(parts[2:]) or "action.yml"

        encoded_ref = urllib.parse.quote(ref, safe="")
        github_json(
            "https://api.github.com/repos/%s/%s/git/ref/tags/%s"
            % (owner, repo, encoded_ref)
        )
        latest = github_json("https://api.github.com/repos/%s/%s/releases/latest" % (owner, repo))
        latest_tag = latest.get("tag_name", "")
        require(latest_tag, "%s has no latest release tag" % name)
        require(
            major_of(ref) == major_of(latest_tag),
            "%s@%s is not the current major (latest release is %s)"
            % (name, ref, latest_tag),
        )

        metadata_url = "https://raw.githubusercontent.com/%s/%s/%s/%s" % (
            owner, repo, ref, subpath,
        )
        metadata = yaml.safe_load(raw_text(metadata_url))
        require(isinstance(metadata, dict), "%s has invalid action metadata" % name)
        declared = metadata.get("inputs") or {}
        require(isinstance(declared, dict), "%s has invalid inputs metadata" % name)

        for job in workflow["jobs"].values():
            for step in job["steps"]:
                if step.get("uses") != use:
                    continue
                with_values = step.get("with") or {}
                require(isinstance(with_values, dict), "%s step has invalid with values" % name)
                unknown = sorted(set(with_values) - set(declared))
                require(
                    not unknown,
                    "%s@%s has unknown with input(s): %s (declared: %s)"
                    % (name, ref, ", ".join(unknown), ", ".join(sorted(declared))),
                )
        resolved.append("%s@%s (latest %s)" % (name, ref, latest_tag))
    return resolved


FORBIDDEN_RELEASE_PUBLISH = (
    "softprops/action-gh-release",
    "gh release create",
    "gh release upload",
    "gh release edit",
    "draft: false",
    "prerelease: false",
)


DIRECT_SCRIPT_PUBLISH = (
    re.compile(r"(?i)\bgh\s+release\s+(create|edit|upload)\b"),
    re.compile(r"(?i)softprops/action-gh-release"),
    re.compile(r"(?i)\bdraft\s*:\s*false\b"),
    re.compile(r"(?i)[\"']--draft=false[\"']"),
    re.compile(r"(?i)[\"']gh[\"']\s*,\s*[\"']release[\"']\s*,\s*"
               r"[\"'](create|edit|upload)[\"']"),
    re.compile(r"(?i)gh\s*\(\s*\[\s*[\"']release[\"']\s*,\s*"
               r"[\"'](create|edit|upload)[\"']"),
)
SCRIPT_SUFFIXES = {".py", ".ps1", ".sh", ".bat", ".cmd", ".yml", ".yaml", ".js", ".mjs"}


def check_single_publisher() -> int:
    """No tracked script outside release_all.py may invoke a release write."""
    completed = subprocess.run(["git", "ls-files", "-z"], cwd=str(ROOT),
                               capture_output=True, timeout=60)
    require(completed.returncode == 0,
            "git ls-files failed while scanning for direct release publishers")
    scanned = 0
    checked = 0
    for raw in completed.stdout.decode("utf-8", errors="replace").split("\0"):
        if not raw:
            continue
        rel = raw.replace("\\", "/")
        path = ROOT / rel
        if path.suffix.lower() not in SCRIPT_SUFFIXES or not path.is_file():
            continue
        scanned += 1
        if rel == "Tools/release_all.py" or rel == "Tools/check_release_workflow.py":
            continue
        if rel.startswith("Tools/test_") or "/test_" in rel:
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for pattern in DIRECT_SCRIPT_PUBLISH:
            match = pattern.search(text)
            if match is not None:
                fail("%s contains a direct release publishing command %r; "
                     "only Tools/release_all.py may publish" % (rel, match.group(0)))
        checked += 1
    require(scanned > 0, "no tracked scripts found for direct-publisher scan")
    return checked


def check_release_permissions(workflow: dict[str, Any]) -> None:
    """Only release_all.py may publish; every workflow must route through it."""
    job = workflow["jobs"]["build"]
    permissions = job.get("permissions", workflow.get("permissions"))
    require(isinstance(permissions, dict), "release job has no permissions mapping")
    require(
        permissions.get("contents") == "write",
        "permissions.contents must be 'write' for the release job (found %r)"
        % permissions.get("contents"),
    )
    checkout = find_step(job["steps"], "Check out the tagged revision", "checkout step")
    require(str(checkout.get("uses", "")).startswith("actions/checkout@"),
            "checkout step does not use actions/checkout")
    with_values = checkout.get("with") or {}
    require(with_values.get("persist-credentials") is False,
            "checkout step must set persist-credentials: false so build steps "
            "do not keep a write token")
    publish_steps = [
        step for step in job["steps"]
        if "Tools/release_all.py" in str(step.get("run", ""))
    ]
    require(len(publish_steps) == 1,
            "workflow must have exactly one Tools/release_all.py publish step")
    env = publish_steps[0].get("env") or {}
    require(env.get("GH_TOKEN") == "${{ github.token }}",
            "release_all.py step must receive GH_TOKEN: ${{ github.token }}")
    require(all("GH_TOKEN" not in (step.get("env") or {})
                for step in job["steps"] if step is not publish_steps[0]),
            "only the release_all.py step may receive GH_TOKEN")

    workflows = sorted((ROOT / ".github" / "workflows").glob("*.y*ml"))
    require(workflows, "no workflow files found")
    for path in workflows:
        text = path.read_text(encoding="utf-8")
        lowered = text.lower()
        for needle in FORBIDDEN_RELEASE_PUBLISH:
            require(needle not in lowered,
                    "%s contains forbidden direct release publishing %r; "
                    "all releases must go through Tools/release_all.py"
                    % (path.name, needle))


MUTEX_SAMPLE = (
    "A conflicting instance of Global\\UnrealBuildTool_Mutex_deadbeef is already running.\n"
    "Result: Failed (ConflictingInstance)\n"
    "AutomationTool exiting with ExitCode=10 (Error_SDKNotFound)\n"
    "BUILD FAILED\n"
)


def load_release_entry_point() -> tuple[Any, Any]:
    """Import the entry point the workflow calls, so its behaviour is checked live."""
    tools = str(ROOT / "Tools")
    if tools not in sys.path:
        sys.path.insert(0, tools)
    try:
        import release_build  # noqa: PLC0415 - imported on purpose inside the check
        import unreal_step  # noqa: PLC0415
    except Exception as exc:  # noqa: BLE001 - report the import problem as a finding
        fail("cannot import the release entry point Tools/release_build.py: %s" % exc)
    return release_build, unreal_step


def check_entry_point_retry(unreal_step: Any) -> None:
    """The workflow's entry point must retry a held UBT mutex - proven by running it."""
    log = Path(tempfile.gettempdir()) / "ws2_preflight_entry_point.log"
    quiet = {"sleep": lambda _seconds: None, "echo": lambda _message: None}

    def clean(command, log_path):
        return 0, "Result: Succeeded\n"

    plain = unreal_step.run_step(["entry-point"], log, runner=clean, budget_seconds=60, **quiet)
    require(plain.status == "passed" and plain.attempts == 1,
            "the release entry point retried a step that never hit the mutex "
            "(status=%s attempts=%d)" % (plain.status, plain.attempts))

    def markerless(command, log_path):
        return 0, "Total execution time: 0.2 seconds\n"

    hollow = unreal_step.run_step(["entry-point"], log, runner=markerless, budget_seconds=60, **quiet)
    require(hollow.status != "passed",
            "exit 0 without a BUILD SUCCESSFUL / Result: Succeeded marker was accepted as success")
    require("no success marker" in unreal_step.describe_failure(hollow),
            "a marker-less exit 0 does not report the missing success marker")

    seen = {"attempts": 0}

    def mutex_once(command, log_path):
        seen["attempts"] += 1
        if seen["attempts"] == 1:
            return 10, MUTEX_SAMPLE
        return 0, "BUILD SUCCESSFUL\n"

    retried = unreal_step.run_step(["entry-point"], log, budget_seconds=60,
                                   runner=mutex_once, **quiet)
    require(retried.status == "passed" and retried.attempts == 2,
            "the release entry point did not retry a UBT mutex conflict "
            "(status=%s attempts=%d)" % (retried.status, retried.attempts))
    require(retried.waited_seconds > 0,
            "the release entry point retried without waiting for the mutex")

    def mutex_always(command, log_path):
        return 10, MUTEX_SAMPLE

    expired = unreal_step.run_step(["entry-point"], log, budget_seconds=10,
                                   first_delay=10, max_delay=10,
                                   runner=mutex_always, **quiet)
    require(expired.status == "mutex-timeout",
            "a permanently held UBT mutex did not end as a mutex timeout (status=%s)"
            % expired.status)
    cause = unreal_step.describe_failure(expired)
    require("UnrealBuildTool mutex" in cause,
            "the mutex timeout does not name the held mutex: %s" % cause)
    require("different Unreal project" in cause,
            "the mutex timeout does not name the foreign build: %s" % cause)
    require("SDKNotFound" not in cause,
            "the mutex timeout repeats AutomationTool's misleading SDK label: %s" % cause)


RUNS_ON_EXPR = re.compile(
    r"^\$\{\{\s*fromJSON\(\s*vars\.RELEASE_RUNNER_LABELS\s*\|\|\s*'(\[[^']*\])'\s*\)\s*\}\}$"
)


def runs_on_default_labels(runs_on: Any) -> list[str]:
    """Labels the release job uses when no RELEASE_RUNNER_LABELS override is set.

    Accepts a literal list, or the fallback form that reads the
    RELEASE_RUNNER_LABELS repository variable and falls back to a JSON list.
    """
    if isinstance(runs_on, list):
        return [str(label) for label in runs_on]
    require(isinstance(runs_on, str) and RUNS_ON_EXPR.match(runs_on.strip()) is not None,
            "runs-on must be a label list or the RELEASE_RUNNER_LABELS fallback: %r"
            % (runs_on,))
    labels = json.loads(RUNS_ON_EXPR.match(runs_on.strip()).group(1))
    require(isinstance(labels, list) and all(isinstance(item, str) for item in labels),
            "RELEASE_RUNNER_LABELS default is not a JSON list of labels")
    return labels


def check_command_contract(workflow: dict[str, Any],
                           publish_step: dict[str, Any]) -> list[str]:
    job = workflow["jobs"]["build"]
    steps = job["steps"]
    runs_on = job.get("runs-on")
    default_labels = runs_on_default_labels(runs_on)
    require("unreal-5.9" in default_labels and "self-hosted" in default_labels
            and "windows" in default_labels,
            "release workflow must default to the self-hosted unreal-5.9 runner: %r"
            % (runs_on,))
    require("unreal-5.8" not in default_labels,
            "release workflow still targets the retired unreal-5.8 runner")
    locate = find_step(steps, "Validate tag and locate Unreal Engine", "UE locator")
    locate_command = normalized(locate["run"])
    for needle in ("Epic Games\\UE_5.9", "D:\\Epic-Unreal\\UE_5.9",
                   "Engine\\Build\\Build.version", "Unreal Engine 5.9",
                   "MajorVersion -ne 5", "MinorVersion -ne 9"):
        require_text(locate_command, needle, "UE 5.9 locator")
    workflow_text = read_text(WORKFLOW_PATH)
    for stale in ("unreal-5.8", "UE_5.8", "Unreal Engine 5.8"):
        require(stale.lower() not in workflow_text.lower(),
                "release workflow still contains stale UE 5.8 reference %r" % stale)

    test_gate = find_step(steps, "Tools.test_release_flow", "release tool test gate")
    test_gate_command = normalized(test_gate["run"])
    require_text(test_gate_command, "Tools.test_android_download_qr", "release tool test gate")
    require_text(test_gate_command, "Tools.test_android_update_install", "release tool test gate")
    require_text(test_gate_command, "Tools.test_download_size", "release tool test gate")
    require_text(test_gate_command, "Tools.test_android_download_plan", "release tool test gate")
    require_text(test_gate_command, "Tools.test_update_delta", "release tool test gate")
    require_text(test_gate_command, "Tools.test_check_android_arm64_device", "release tool test gate")
    for module in REQUIRED_RELEASE_TEST_MODULES:
        require_text(test_gate_command, "Tools." + module, "release tool test gate")
    require_text(test_gate_command, "$LASTEXITCODE", "release tool test gate exit-code guard")
    require_text(test_gate_command, "throw", "release tool test gate failure guard")
    shipping = find_step(steps, "Build Shipping target", "Shipping build")
    require(steps.index(test_gate) < steps.index(shipping),
            "release tool tests must run before the Shipping build")
    editor = find_step(steps, "Build Editor target", "Editor build")
    verify = find_step(steps, "-run=pythonscript", "asset verification")
    cook = find_step(steps, "Cook, stage, and archive", "BuildCookRun")

    release_build, unreal_step = load_release_entry_point()

    # The workflow may only reach the engine through the entry point; the raw
    # Build.bat / RunUAT.bat invocations live in Tools/release_build.py, which is
    # checked below by executing its command builders.
    for label, step, step_flag in (
        ("Shipping build", shipping, "shipping"),
        ("Editor build", editor, "editor"),
        ("BuildCookRun", cook, "buildcookrun"),
    ):
        command = normalized(step["run"])
        require_text(command, "python Tools/release_build.py", label + " command")
        require_text(command, "--version $env:VERSION", label + " command")
        require_text(command, "--step " + step_flag, label + " command")
        require_text(command, "$LASTEXITCODE", label + " exit-code guard")
        require_text(command, "RELEASE_BUILD_OK", label + " success marker")
        # The step must stream into its log and the console, not buffer the output.
        require_text(command, "Tee-Object", label + " live log")
        require_text(command, "Out-Host", label + " live console output")
        # Comments are allowed to name the batch files; the executed lines are not.
        executed = "\n".join(
            line for line in str(step["run"]).splitlines()
            if not line.strip().startswith("#")
        )
        require(
            re.search(r"(Build|RunUAT)\.bat", executed, re.IGNORECASE) is None,
            "%s still calls Build.bat/RunUAT.bat directly instead of Tools/release_build.py"
            % label,
        )

    entry_source = read_text(ROOT / "Tools" / "release_build.py")
    for needle in ("def shipping_command", "def editor_command", "def buildcookrun_command",
                   "find_ue_root", "UE_ROOT", "unreal_step"):
        require_text(entry_source, needle, "Tools/release_build.py")

    engine = Path("C:/UE_5.9")
    shipping_command = list(release_build.shipping_command(engine))
    require(Path(shipping_command[0]).name == "Build.bat",
            "release_build.py no longer builds through Build.bat")
    require(shipping_command[1:4] == ["WiesbadenSurvivors2", "Win64", "Shipping"],
            "release_build.py Shipping target/configuration changed: %r"
            % (shipping_command[1:4],))
    require("-WaitMutex" in shipping_command,
            "release_build.py Shipping step lost -WaitMutex")
    require(any(item.startswith("-Project=") and item.endswith("WiesbadenSurvivors2.uproject")
                for item in shipping_command),
            "release_build.py Shipping step lost the -Project=<uproject> argument")

    editor_command = list(release_build.editor_command(engine))
    require(editor_command[1:4] == ["WiesbadenSurvivors2Editor", "Win64", "Development"],
            "release_build.py Editor target/configuration changed: %r" % (editor_command[1:4],))
    require("-WaitMutex" in editor_command,
            "release_build.py Editor step lost -WaitMutex")
    require(any(item.startswith("-Project=") and item.endswith("WiesbadenSurvivors2.uproject")
                for item in editor_command),
            "release_build.py Editor step lost the -Project=<uproject> argument")

    require(
        "class WiesbadenSurvivors2Target" in read_text(ROOT / "Source" / "WiesbadenSurvivors2.Target.cs")
        and "TargetType.Game" in read_text(ROOT / "Source" / "WiesbadenSurvivors2.Target.cs"),
        "Shipping target source does not define the Game target",
    )
    require(
        "class WiesbadenSurvivors2EditorTarget" in read_text(ROOT / "Source" / "WiesbadenSurvivors2Editor.Target.cs")
        and "TargetType.Editor" in read_text(ROOT / "Source" / "WiesbadenSurvivors2Editor.Target.cs"),
        "Editor target source does not define the Editor target",
    )
    require(
        "BuildConfiguration=PPBC_Shipping" in read_text(ROOT / "Config" / "DefaultGame.ini"),
        "DefaultGame.ini does not select PPBC_Shipping",
    )

    verify_command = normalized(verify["run"])
    for needle in (
        "UnrealEditor-Cmd.exe",
        "$env:GITHUB_WORKSPACE\\WiesbadenSurvivors2.uproject",
        "-run=pythonscript",
        "-script=$env:GITHUB_WORKSPACE\\Tools\\verify_assets.py",
        "-unattended", "-nopriv", "-nosplash", "-NullRHI",
        "-abslog=$env:GITHUB_WORKSPACE\\Build\\ci_verify_assets.log",
    ):
        require_text(verify_command, needle, "asset verification command")
    verify_source = read_text(ROOT / "Tools" / "verify_assets.py")
    for needle in ("-run=pythonscript", "-unattended", "-nopriv", "-nosplash", "-NullRHI"):
        require_text(verify_source, needle, "verify_assets.py usage")
    require(
        "Saved/WS2/asset_report.json" in verify_source
        and "Saved\\WS2\\asset_report.json".lower() in verify_command.lower(),
        "asset report path does not match verify_assets.py",
    )

    archive = Path("C:/repo/Dist") / ("Release-%s" % VERSION)
    cook_command = list(release_build.buildcookrun_command(engine, archive))
    require(cook_command[1] == "BuildCookRun",
            "release_build.py no longer runs the BuildCookRun command")
    for flag in BUILD_FLAGS:
        require(flag in cook_command,
                "release_build.py BuildCookRun lost the %s flag" % flag)
    archived = [item for item in cook_command if item.startswith("-archivedirectory=")]
    require(len(archived) == 1,
            "release_build.py BuildCookRun must pass exactly one -archivedirectory")
    require(Path(archived[0].split("=", 1)[1]).as_posix().endswith("Dist/Release-%s" % VERSION),
            "release_build.py BuildCookRun archive directory is not Dist/Release-<version>")
    require(any(item.startswith("-project=") and item.endswith("WiesbadenSurvivors2.uproject")
                for item in cook_command),
            "release_build.py BuildCookRun lost the -project=<uproject> argument")
    require(
        release_build.archive_dir_for(VERSION, Path("C:/repo/Dist")).as_posix()
        == "C:/repo/Dist/Release-%s" % VERSION,
        "release_build.py archive_dir_for() does not resolve to Dist/Release-<version>",
    )
    cook_command_text = normalized(cook["run"])
    require_text(cook_command_text, "--dist", "BuildCookRun dist argument")
    require_text(
        cook_command_text,
        'Join-Path $env:GITHUB_WORKSPACE "Dist\\Release-$env:VERSION"',
        "BuildCookRun archive directory definition",
    )

    check_entry_point_retry(unreal_step)

    publish_command = normalized(publish_step["run"])
    for needle in (
        "python Tools/release_all.py",
        "--version $env:VERSION",
        "--skip-build",
        "--skip-sim",
        "--android-out",
        'Join-Path $env:GITHUB_WORKSPACE "Dist\\Android-$env:VERSION"',
        "$LASTEXITCODE",
        "RELEASE_ALL_OK",
        "Select-String",
        "Build\\ci_release_publish.log",
    ):
        require_text(publish_command, needle, "publish step")
    require("release_all.py" in publish_command.lower()
            and "package_windows_release.py" not in publish_command.lower(),
            "publish step must route packaging and publishing through release_all.py")

    tools = str(ROOT / "Tools")
    if tools not in sys.path:
        sys.path.insert(0, tools)
    import release_all  # noqa: PLC0415

    expected = {
        "windows_zip": "WiesbadenSurvivors2-9.9.9-Windows-x64.zip",
        "windows_sha": "WiesbadenSurvivors2-9.9.9-Windows-x64.sha256",
        "android_apk": "WiesbadenSurvivors2-9.9.9-Android-arm64.apk",
        "android_sha": "WiesbadenSurvivors2-9.9.9-Android-arm64.sha256",
        "debug_symbols": "WiesbadenSurvivors2-9.9.9-debug-symbols.zip",
        "engine_extras": "WiesbadenSurvivors2-9.9.9-engine-extras.zip",
        "sums": "SHA256SUMS.txt",
        "android_alias": "WiesbadenSurvivors2-Android-arm64.apk",
    }
    require(release_all.network_asset_names("9.9.9") == expected,
            "release_all.network_asset_names no longer lists all Windows and Android assets")
    result = subprocess.run(
        [sys.executable, "Tools/release_all.py", "--help"],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    require(result.returncode == 0, "release_all.py --help failed:\n%s" % result.stderr)
    for flag in ("--version", "--android-out", "--skip-build", "--skip-sim",
                 "--verify-only", "--replace"):
        require_text(result.stdout, flag, "release_all.py argparse")

    return [
        "workflow targets UE 5.9: runner unreal-5.9, UE_5.9 locator, Build.version check",
        "release tool tests (flow, QR, update install, download size, delta) run before the build",
        "workflow calls Tools/release_build.py (shipping, editor, buildcookrun)",
        "release_build.py Shipping/Editor targets (-WaitMutex, -Project)",
        "release_build.py BuildCookRun flags and archive directory",
        "UBT mutex retry: bounded wait, mutex cause on expiry, no SDK label",
        "UnrealEditor-Cmd verify flags/report",
        "release_all.py publish path: draft, Android APK, checksum and signature checks",
    ]


def check_packaging(workflow: dict[str, Any],
                    publish_step: dict[str, Any]) -> dict[str, Any]:
    """Check artifact globs and dry-run draft -> verify -> publish in-process."""
    from unittest.mock import patch

    tools = str(ROOT / "Tools")
    if tools not in sys.path:
        sys.path.insert(0, tools)
    import release_all  # noqa: PLC0415

    upload = find_step(workflow["jobs"]["build"]["steps"],
                       "Upload release artifacts", "upload step")
    paths = [line.strip() for line in str(upload.get("with", {}).get("path", "")).splitlines()
             if line.strip()]
    required_paths = (
        "Dist/WiesbadenSurvivors2-${{ env.VERSION }}-Windows-x64.zip",
        "Dist/WiesbadenSurvivors2-${{ env.VERSION }}-Windows-x64.sha256",
        "Dist/WiesbadenSurvivors2-${{ env.VERSION }}-debug-symbols.zip",
        "Dist/WiesbadenSurvivors2-${{ env.VERSION }}-engine-extras.zip",
        "Dist/WiesbadenSurvivors2-${{ env.VERSION }}.sha256",
        "Dist/WiesbadenSurvivors2-${{ env.VERSION }}-*-delta.zip",
        "Dist/SHA256SUMS.txt",
        "Dist/Android-${{ env.VERSION }}/**",
        "Build/ci_*.log",
    )
    missing = [pattern for pattern in required_paths if pattern not in paths]
    require(not missing, "upload step is missing artifact paths: %s" % ", ".join(missing))

    with tempfile.TemporaryDirectory(prefix="ws2-release-preflight-") as temp:
        root = Path(temp)
        dist = root / "dist"
        android = root / "android"
        dist.mkdir()
        android.mkdir()
        (dist / "WiesbadenSurvivors2-9.9.9.zip").write_bytes(b"synthetic windows zip\n")
        (dist / "WiesbadenSurvivors2-9.9.9-debug-symbols.zip").write_bytes(b"synthetic symbols\n")
        (dist / "WiesbadenSurvivors2-9.9.9-engine-extras.zip").write_bytes(b"synthetic extras\n")
        (android / "WiesbadenSurvivors2-Android-arm64.apk").write_bytes(b"synthetic apk\n")
        assets = release_all.prepare_upload_assets("9.9.9", dist, android)
        names = release_all.network_asset_names("9.9.9")
        require({asset.name for asset in assets} == set(names.values()),
                "prepared assets differ from the expected release names")
        paths_by_name = {asset.name: asset.path for asset in assets}

        def run_pipeline(*, draft: bool, include_alias: bool = True,
                         wrong_alias: bool = False, corrupt_sums: bool = False,
                         fail_signature: bool = False, omit_key: str | None = None):
            tag = "v9.9.9"
            state = {"release": {"tag_name": tag, "draft": draft, "prerelease": False},
                     "uploaded": not draft, "uploads": 0, "publishes": [], "latest": []}

            def published_assets():
                result = []
                if not state["uploaded"]:
                    return result
                for index, asset in enumerate(assets):
                    if omit_key and asset.name == names[omit_key]:
                        continue
                    if not include_alias and asset.name == names["android_alias"]:
                        continue
                    digest = "ff" * 32 if wrong_alias and asset.name == names["android_alias"] else asset.sha256
                    result.append({
                        "id": index + 1, "name": asset.name, "size": asset.size,
                        "state": "uploaded", "digest": "sha256:" + digest.lower(),
                        "url": "https://api.github.com/repos/o/r/releases/assets/%d" % (index + 1),
                    })
                return result

            def fake_get_release(repo, release_tag, policy):
                rev = dict(state["release"])
                rev["assets"] = published_assets()
                return rev

            def fake_ensure_release(repo, release_tag, version, policy, **kwargs):
                return fake_get_release(repo, release_tag, policy)

            def fake_upload_assets(repo, release_tag, items, policy, replace, **kwargs):
                state["uploads"] += 1
                state["uploaded"] = True

            def fake_download_asset(repo, release_tag, name, directory, policy, **kwargs):
                target = Path(directory) / name
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(paths_by_name[name], target)
                if corrupt_sums and name == names["sums"]:
                    target.write_text("%s  %s\n%s  %s\n"
                                      % ("0" * 64, names["windows_zip"],
                                         "0" * 64, names["android_apk"]),
                                      encoding="ascii", newline="\n")
                return target

            def fake_gh(args, policy, timeout=180.0):
                if args[:2] != ["release", "edit"]:
                    raise AssertionError("unexpected gh call in dry-run: %r" % (args,))
                require("--draft=false" in args and "--latest" in args,
                        "publish edit must set --draft=false and --latest")
                state["publishes"].append(args[2])
                state["release"]["draft"] = False
                return ""

            def fake_verify_latest(repo, release_tag, policy, **kwargs):
                state["latest"].append(release_tag)
                return {"tag_name": release_tag, "draft": False, "prerelease": False}

            with patch.object(release_all, "get_release", side_effect=fake_get_release), \
                    patch.object(release_all, "ensure_release", side_effect=fake_ensure_release), \
                    patch.object(release_all, "upload_assets", side_effect=fake_upload_assets), \
                    patch.object(release_all, "download_asset", side_effect=fake_download_asset), \
                    patch.object(release_all, "gh", side_effect=fake_gh), \
                    patch.object(release_all, "verify_latest_release", side_effect=fake_verify_latest):
                def verifier(_asset):
                    if fail_signature:
                        raise release_all.ReleaseError("not signed with APK Signature Scheme v2")

                outcome = "ok"
                try:
                    release_all.publish_release_assets(
                        "o/r", tag, "9.9.9", assets, release_all.RetryPolicy(),
                        ue_root=None, apk_verifier=verifier,
                        echo=lambda _line: None)
                except release_all.ReleaseError:
                    outcome = "failed"
            return outcome, state

        outcome, state = run_pipeline(draft=True, fail_signature=False, omit_key=None)
        require(outcome == "ok", "draft -> verify -> publish dry-run failed")
        require(state["publishes"] == ["v9.9.9"] and state["latest"] == ["v9.9.9"],
                "draft dry-run did not publish and confirm releases/latest")
        require(state["uploads"] == 1 and not state["release"]["draft"],
                "draft dry-run did not upload to the draft before publishing")

        outcome, state = run_pipeline(draft=True, corrupt_sums=True, fail_signature=False, omit_key=None)
        require(outcome == "failed", "corrupt SHA256SUMS.txt in a draft was accepted")
        require(state["publishes"] == [] and state["release"]["draft"],
                "failed draft verification must leave the release as a draft")

        outcome, state = run_pipeline(draft=True, fail_signature=True, omit_key=None)
        require(outcome == "failed" and state["publishes"] == [] and state["release"]["draft"],
                "failed APK signature must leave the release as a draft")

        for key in names:
            outcome, state = run_pipeline(draft=True, omit_key=key, fail_signature=False)
            require(outcome == "failed" and state["publishes"] == [] and state["release"]["draft"],
                    "draft missing required asset %s was published or accepted" % key)

        outcome, state = run_pipeline(draft=False, include_alias=False, fail_signature=False, omit_key=None)
        require(outcome == "failed" and state["uploads"] == 0 and state["publishes"] == [],
                "incomplete public release was mutated or accepted")

        outcome, state = run_pipeline(draft=False, wrong_alias=True, fail_signature=False, omit_key=None)
        require(outcome == "failed" and state["uploads"] == 0 and state["publishes"] == [],
                "public release with mismatched QR alias was accepted")

        outcome, state = run_pipeline(draft=False, fail_signature=False, omit_key=None)
        require(outcome == "ok" and state["uploads"] == 0
                and state["publishes"] == [] and state["latest"] == ["v9.9.9"],
                "complete public release must verify without upload or edit")

        checks = {
            "SHA256SUMS.txt": len((dist / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines()),
            "draft dry-run": 12,
        }
        return {"assets": [asset.name for asset in assets], "checks": checks}


def run_doc_gate(script: str, args: list[str], marker: str, label: str) -> None:
    completed = subprocess.run(
        [sys.executable, str(ROOT / "Tools" / script)] + args,
        cwd=str(ROOT), capture_output=True, text=True, timeout=300,
    )
    output = ((completed.stdout or "") + (completed.stderr or "")).strip()
    require(completed.returncode == 0, "%s failed:\n%s" % (label, output))
    require(marker in output, "%s did not print %s" % (label, marker))


def check_documented_artifacts() -> None:
    """The docs' artifact blocks, build manifest and design facts must match."""
    version = current_project_version()
    run_doc_gate("package_windows_release.py", ["--check-docs", "--version", version],
                 "DOC_ARTIFACTS_OK", "documented Dist artifacts")
    print("PASS docs: README.md, AGENTS.md and Docs/LAN_VALIDATION_RUNBOOK.md "
          "match the packaged Dist artifacts")
    run_doc_gate("release_docs.py", ["--check-docs", "--version", version],
                 "RELEASE_DOCS_OK", "release manifest/docs check")
    print("PASS manifest: build manifest, generated value blocks and release notes match")
    run_doc_gate("check_doc_facts.py", [], "DOC_FACTS_OK", "design document facts check")
    print("PASS facts: current design documents match colours and data totals")


def check_finalize_workflow() -> None:
    """The hosted post-release check must exist and stay read-only for contents."""
    path = ROOT / ".github" / "workflows" / "release-finalize.yml"
    require(path.is_file(), "release finalize workflow is missing: %s" % path)
    workflow = yaml.safe_load(path.read_text(encoding="utf-8"))
    require(isinstance(workflow, dict), "release finalize workflow YAML is not a mapping")
    triggers = workflow.get("on", workflow.get(True))
    require(isinstance(triggers, dict) and "workflow_dispatch" in triggers,
            "release finalize workflow must use workflow_dispatch")
    permissions = workflow.get("permissions")
    require(isinstance(permissions, dict) and permissions.get("contents") == "read"
            and permissions.get("actions") == "write",
            "release finalize workflow needs contents: read and actions: write")
    jobs = workflow.get("jobs")
    require(isinstance(jobs, dict) and len(jobs) == 1,
            "release finalize workflow must define exactly one job")
    job = next(iter(jobs.values()))
    require(isinstance(job, dict) and job.get("runs-on") in ("windows-latest", "ubuntu-latest"),
            "release finalize workflow must run on a GitHub-hosted runner")
    commands = [normalized(str(step.get("run", ""))) for step in job.get("steps", [])
                if isinstance(step, dict) and "run" in step]
    joined = "\n".join(commands)
    require_text(joined, "Tools/release_finalize.py", "release finalize workflow")
    require_text(joined, "--verify-only", "release finalize workflow")
    require("GH_TOKEN" in (job.get("env") or {}) or "GH_TOKEN" in joined,
            "release finalize workflow must pass GH_TOKEN for gh api")
    print("PASS finalize-workflow: hosted verify-only check with actions: write, contents: read")


def current_project_version() -> str:
    text = (ROOT / "Config" / "DefaultGame.ini").read_text(encoding="utf-8-sig")
    match = re.search(r"^\s*ProjectVersion\s*=\s*([0-9][0-9A-Za-z._-]*)\s*$", text, re.M)
    if not match:
        fail("ProjectVersion missing in Config/DefaultGame.ini")
    return match.group(1)


def check_android_artifact() -> None:
    """Gate the current version's Android package once it is in Dist.

    Before a release candidate is packaged, Dist can still hold only the
    previous version. That old APK cannot attest the new source state, so the
    gate stays inactive until Android-<version> or its versioned APK exists;
    a partially written package for the current version still fails loudly.
    """
    version = current_project_version()
    dist = ROOT / "Dist"
    current_dir = dist / ("Android-%s" % version)
    current_apk = dist / ("WiesbadenSurvivors2-%s-Android-arm64.apk" % version)
    if not (current_dir.exists() or current_apk.exists()):
        older = sorted(dist.glob("WiesbadenSurvivors2-*-Android-arm64.apk"))
        if older:
            newest = max(older, key=lambda path: path.stat().st_mtime)
            print("SKIP android: current version %s has no Android package in Dist yet; "
                  "%d older APK(s) remain (newest %s)" % (version, len(older), newest.name))
        return
    completed = subprocess.run(
        [sys.executable, str(ROOT / "Tools" / "check_android_release.py"), "--version", version],
        cwd=str(ROOT), capture_output=True, text=True, timeout=300,
    )
    output = ((completed.stdout or "") + (completed.stderr or "")).strip()
    require(completed.returncode == 0,
            "Android artifact gate failed:\n%s" % output)
    require("ANDROID_ARTIFACT_OK" in output,
            "check_android_release.py did not print ANDROID_ARTIFACT_OK")
    print("PASS android: APK, receipt, sidecar and release notes match")


def main(argv: list[str] | None = None) -> int:
    import argparse  # noqa: PLC0415
    parser = argparse.ArgumentParser(description="Preflight for the tag-driven Windows release workflow")
    parser.add_argument("--skip-artifact-gates", action="store_true",
                        help="skip the Dist-backed docs/Android gates for an unreleased tag; "
                             "the hosted preflight still checks the workflow and tool contracts")
    args = parser.parse_args(argv)
    require(WORKFLOW_PATH.is_file(), "workflow file is missing: %s" % WORKFLOW_PATH)
    workflow = yaml.safe_load(WORKFLOW_PATH.read_text(encoding="utf-8"))
    require(isinstance(workflow, dict), "workflow YAML does not contain a mapping")
    require("jobs" in workflow and isinstance(workflow["jobs"], dict), "workflow has no jobs mapping")
    require("build" in workflow["jobs"], "workflow has no build job")

    print("PASS lint: %s" % lint_workflow(workflow))
    for action in resolve_actions(workflow):
        print("PASS action: %s" % action)
    check_release_permissions(workflow)
    print("PASS permissions: release job contents=write; persist-credentials=false; "
          "only release_all.py publishes")
    print("PASS single publisher: %d tracked scripts scanned, no direct release writes"
          % check_single_publisher())


    publish_step = find_step(
        workflow["jobs"]["build"]["steps"],
        "Package Android, publish draft, verify and release",
        "release_all.py publish step",
    )
    for item in check_command_contract(workflow, publish_step):
        print("PASS command: %s" % item)
    gate_command = normalized(find_step(
        workflow["jobs"]["build"]["steps"], "Tools.test_release_flow",
        "release tool test gate")["run"])
    mirrored = check_python_tests_workflow(gate_command)
    print("PASS python-tests: %d release tool test modules mirrored" % len(mirrored))
    check_tag_preflight(workflow, mirrored)
    check_finalize_workflow()
    print("PASS tag-preflight: hosted Python tests, version sync, docs artifacts, workflow "
          "preflight and offline-runner skip guard are wired")

    result = check_packaging(workflow, publish_step)
    for item in result["assets"]:
        print("PASS asset: %s" % item)
    for label, lines in result["checks"].items():
        print("PASS checksum: %s (%d lines)" % (label, lines))
    if args.skip_artifact_gates:
        print("SKIP artifact gates: release for this tag is not published yet; "
              "the build job runs the packaged checks")
    else:
        check_documented_artifacts()
        check_android_artifact()
    print("RELEASE_WORKFLOW_PREFLIGHT_OK")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except PreflightError as exc:
        print("RELEASE_WORKFLOW_PREFLIGHT_FAILED: %s" % exc, file=sys.stderr)
        raise SystemExit(1)
