#!/usr/bin/env python3
"""Fail-loud preflight for the tag-driven Windows release workflow.

Usage:
    python Tools/check_release_workflow.py

The check is intentionally repeatable and does not require a GitHub runner:
it lints the workflow, resolves action pins and inputs over HTTPS, compares
the workflow's commands with the repository's real CLIs, and executes the
packaging step in a temporary synthetic build.  It never writes to the real
``Dist`` tree.

Requires Python 3.9+ with PyYAML and PowerShell.  If actionlint is installed
(or present at ``Build/tools/actionlint.exe``) it is used; otherwise a small
static fallback validates the workflow structure and fails on any finding.
"""

from __future__ import annotations

import glob
import hashlib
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
VERSION = "9.9.9"
DEBUG_MANIFEST = "WiesbadenSurvivors2/Binaries/Win64/WiesbadenSurvivors2.pdb"
SYNTHETIC_EXTRAS = (
    "Windows/WiesbadenSurvivors2/Binaries/Win64/D3D12/x64/d3d12SDKLayers.dll",
    "Windows/WiesbadenSurvivors2/Binaries/Win64/DML/x64/DirectML.dll",
    "Windows/Engine/Plugins/NNE/NNERuntimeORT/Binaries/ThirdParty/Onnxruntime/Win64/onnxruntime.dll",
    "Windows/Engine/Binaries/ThirdParty/NVIDIA/NVaftermath/Win64/GFSDK_Aftermath_Lib.x64.dll",
    "Windows/Engine/Binaries/ThirdParty/MsQuic/v220/win64/msquic.dll",
    "Windows/Engine/Binaries/ThirdParty/DbgHelp/dbghelp.dll",
)
EXPECTED_RELEASE_ASSETS = (
    "Dist/WiesbadenSurvivors2-{version}.zip",
    "Dist/WiesbadenSurvivors2-{version}.zip.sha256",
    "Dist/WiesbadenSurvivors2-{version}-debug-symbols.zip",
    "Dist/WiesbadenSurvivors2-{version}-engine-extras.zip",
    "Dist/WiesbadenSurvivors2-{version}.sha256",
    "Dist/SHA256SUMS",
)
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


def find_step(steps: list[dict[str, Any]], needle: str, label: str) -> dict[str, Any]:
    matches = [
        step for step in steps
        if needle.lower() in str(step.get("run", "")).lower()
        or needle.lower() in str(step.get("name", "")).lower()
    ]
    require(len(matches) == 1, "expected exactly one workflow step for %s, found %d" % (label, len(matches)))
    return matches[0]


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


def github_json(url: str) -> dict[str, Any]:
    headers = dict(HTTP_HEADERS)
    token = os.environ.get("GITHUB_TOKEN")
    if token:
        headers["Authorization"] = "Bearer %s" % token
    request = urllib.request.Request(url, headers=headers)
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
    request = urllib.request.Request(url, headers={"User-Agent": HTTP_HEADERS["User-Agent"]})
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


def check_release_permissions(workflow: dict[str, Any]) -> None:
    for job_name, job in workflow["jobs"].items():
        for step in job["steps"]:
            use = str(step.get("uses", ""))
            if not use.startswith("softprops/action-gh-release@"):
                continue
            permissions = job.get("permissions", workflow.get("permissions"))
            require(isinstance(permissions, dict), "release job has no permissions mapping")
            require(
                permissions.get("contents") == "write",
                "permissions.contents must be 'write' for the release job (found %r)"
                % permissions.get("contents"),
            )
            return
    fail("workflow has no softprops/action-gh-release step")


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


def check_command_contract(workflow: dict[str, Any], package_step: dict[str, Any]) -> list[str]:
    steps = workflow["jobs"]["build"]["steps"]
    shipping = find_step(steps, "Build Shipping target", "Shipping build")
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

    engine = Path("C:/UE_5.8")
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

    package_command = normalized(package_step["run"])
    for needle in (
        "python Tools/package_windows_release.py",
        "--release-dir", "--release-name", "--version", "--verify",
    ):
        require_text(package_command, needle, "package step")
    result = subprocess.run(
        [sys.executable, "Tools/package_windows_release.py", "--help"],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    require(result.returncode == 0, "package_windows_release.py --help failed:\n%s" % result.stderr)
    for flag in ("--release-dir", "--release-name", "--version", "--verify"):
        require_text(result.stdout, flag, "package_windows_release.py argparse")

    return [
        "workflow calls Tools/release_build.py (shipping, editor, buildcookrun)",
        "release_build.py Shipping/Editor targets (-WaitMutex, -Project)",
        "release_build.py BuildCookRun flags and archive directory",
        "UBT mutex retry: bounded wait, mutex cause on expiry, no SDK label",
        "UnrealEditor-Cmd verify flags/report",
        "package_windows_release.py argparse",
    ]


def write_file(path: Path, data: bytes | str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(data, str):
        with path.open("w", encoding="utf-8", newline="\n") as handle:
            handle.write(data)
    else:
        path.write_bytes(data)


def create_synthetic(workspace: Path) -> Path:
    release = workspace / "Dist" / ("Release-%s" % VERSION)
    shutil.copytree(ROOT / "Packaging" / "Runtime", workspace / "Packaging" / "Runtime")
    (workspace / "Tools").mkdir(parents=True)
    shutil.copy2(ROOT / "Tools" / "package_windows_release.py", workspace / "Tools" / "package_windows_release.py")
    write_file(release / "Windows/WiesbadenSurvivors2.exe", b"synthetic launcher\n")
    write_file(
        release / "Windows/WiesbadenSurvivors2/Binaries/Win64/WiesbadenSurvivors2-Win64-Shipping.exe",
        b"synthetic shipping executable\n",
    )
    write_file(release / "Windows/WiesbadenSurvivors2/Content/Paks/test.pak", b"synthetic pak\n")
    write_file(release / "Windows/WiesbadenSurvivors2/Binaries/Win64/WiesbadenSurvivors2.pdb", b"synthetic pdb\n")
    write_file(
        release / "Windows/Manifest_DebugFiles_Win64.txt",
        DEBUG_MANIFEST + "\n",
    )
    for relative in SYNTHETIC_EXTRAS:
        write_file(release / relative, b"synthetic optional engine dll\n")
    write_file(workspace / "Build" / "ci_shipping.log", "synthetic build log\n")
    return release


def run_extracted_package(workspace: Path, package_step: dict[str, Any]) -> str:
    script = workspace / "package_step.ps1"
    with script.open("w", encoding="utf-8", newline="\n") as handle:
        handle.write(package_step["run"])
    shell = shutil.which("pwsh") or shutil.which("powershell")
    require(shell is not None, "PowerShell (pwsh or powershell) is required to execute the packaging step")
    command = [shell, "-NoProfile"]
    if os.name == "nt":
        command.extend(["-ExecutionPolicy", "Bypass"])
    command.extend(["-File", str(script)])
    env = os.environ.copy()
    env["VERSION"] = VERSION
    env["GITHUB_WORKSPACE"] = str(workspace)
    result = subprocess.run(command, cwd=workspace, env=env, capture_output=True, text=True)
    if result.returncode != 0:
        fail(
            "extracted packaging step failed (exit %d):\n%s\n%s"
            % (result.returncode, result.stdout, result.stderr)
        )
    require("PASS" in result.stdout, "extracted packaging step did not report PASS:\n%s" % result.stdout)
    return result.stdout


def check_globs(workspace: Path, label: str, text: str) -> list[str]:
    patterns = [line.strip() for line in text.splitlines() if line.strip()]
    require(patterns, "%s has no file patterns" % label)
    matched = []
    for pattern in patterns:
        concrete = pattern.replace("${{ env.VERSION }}", VERSION)
        found = sorted(glob.glob(str(workspace / concrete)))
        require(found, "%s pattern matched no files: %s" % (label, concrete))
        matched.append(concrete)
    return matched


def verify_manifest(path: Path) -> int:
    require(path.is_file(), "checksum manifest is missing: %s" % path)
    count = 0
    for line in path.read_text(encoding="ascii").splitlines():
        if not line.strip():
            continue
        try:
            digest, name = line.split(" *", 1)
        except ValueError:
            fail("malformed checksum line in %s: %r" % (path, line))
        target = path.parent / name
        require(target.is_file(), "checksum target is missing: %s" % target)
        actual = hashlib.sha256(target.read_bytes()).hexdigest()
        require(digest.lower() == actual, "%s: checksum mismatch for %s" % (path, name))
        count += 1
    require(count > 0, "checksum manifest is empty: %s" % path)
    return count


def check_packaging(workflow: dict[str, Any], package_step: dict[str, Any]) -> dict[str, Any]:
    upload = find_step(workflow["jobs"]["build"]["steps"], "Upload release artifacts", "upload step")
    release = find_step(workflow["jobs"]["build"]["steps"], "Publish GitHub release", "release step")
    require(
        release.get("with", {}).get("fail_on_unmatched_files") is True,
        "release step must set fail_on_unmatched_files: true",
    )

    with tempfile.TemporaryDirectory(prefix="ws2-release-preflight-") as temp:
        workspace = Path(temp) / "workspace"
        workspace.mkdir()
        create_synthetic(workspace)
        output = run_extracted_package(workspace, package_step)

        release_globs = check_globs(workspace, "release files", release["with"]["files"])
        upload_globs = check_globs(workspace, "upload paths", upload["with"]["path"])
        upload_assets = [item for item in upload_globs if not item.startswith("Build/ci_")]
        expected = [item.format(version=VERSION) for item in EXPECTED_RELEASE_ASSETS]
        require(
            release_globs == expected,
            "release asset globs differ from expected: %r != %r" % (release_globs, expected),
        )
        require(
            upload_assets == expected,
            "upload asset globs differ from release assets: %r != %r" % (upload_assets, expected),
        )
        require(
            any(item.startswith("Build/ci_") for item in upload_globs),
            "upload step lost its build-log glob",
        )

        checks = {
            "combined sidecar": verify_manifest(workspace / "Dist" / ("WiesbadenSurvivors2-%s.sha256" % VERSION)),
            "runtime ZIP sidecar": verify_manifest(workspace / "Dist" / ("WiesbadenSurvivors2-%s.zip.sha256" % VERSION)),
            "Dist/SHA256SUMS": verify_manifest(workspace / "Dist" / "SHA256SUMS"),
            "staged SHA256SUMS.txt": verify_manifest(workspace / "Dist" / ("Release-%s" % VERSION) / "SHA256SUMS.txt"),
        }
        return {
            "assets": expected,
            "checks": checks,
            "output_sha256": hashlib.sha256(output.encode("utf-8")).hexdigest(),
        }


def check_documented_artifacts() -> None:
    """The docs' DIST_ARTIFACTS table must match the real packaged Dist files."""
    completed = subprocess.run(
        [sys.executable, str(ROOT / "Tools" / "package_windows_release.py"), "--check-docs"],
        cwd=str(ROOT), capture_output=True, text=True, timeout=180,
    )
    output = ((completed.stdout or "") + (completed.stderr or "")).strip()
    require(completed.returncode == 0,
            "documented Dist artifacts do not match Dist:\n%s" % output)
    require("DOC_ARTIFACTS_OK" in output,
            "package_windows_release.py --check-docs did not print DOC_ARTIFACTS_OK")
    print("PASS docs: README.md, AGENTS.md and Docs/LAN_VALIDATION_RUNBOOK.md "
          "match the packaged Dist artifacts")


def current_project_version() -> str:
    text = (ROOT / "Config" / "DefaultGame.ini").read_text(encoding="utf-8-sig")
    match = re.search(r"^\s*ProjectVersion\s*=\s*([0-9][0-9A-Za-z._-]*)\s*$", text, re.M)
    if not match:
        fail("ProjectVersion missing in Config/DefaultGame.ini")
    return match.group(1)


def check_android_artifact() -> None:
    """When an Android APK is present, run the gate for the current project version."""
    packages = sorted((ROOT / "Dist").glob("WiesbadenSurvivors2-*-Android-arm64.apk"))
    if not packages:
        return
    version = current_project_version()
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


def main() -> int:
    require(WORKFLOW_PATH.is_file(), "workflow file is missing: %s" % WORKFLOW_PATH)
    workflow = yaml.safe_load(WORKFLOW_PATH.read_text(encoding="utf-8"))
    require(isinstance(workflow, dict), "workflow YAML does not contain a mapping")
    require("jobs" in workflow and isinstance(workflow["jobs"], dict), "workflow has no jobs mapping")
    require("build" in workflow["jobs"], "workflow has no build job")

    print("PASS lint: %s" % lint_workflow(workflow))
    for action in resolve_actions(workflow):
        print("PASS action: %s" % action)
    check_release_permissions(workflow)
    print("PASS permissions: release job contents=write")

    package_step = find_step(
        workflow["jobs"]["build"]["steps"],
        "Package split archives and checksums",
        "packaging step",
    )
    for item in check_command_contract(workflow, package_step):
        print("PASS command: %s" % item)

    result = check_packaging(workflow, package_step)
    for item in result["assets"]:
        print("PASS asset: %s" % item)
    for label, lines in result["checks"].items():
        print("PASS checksum: %s (%d lines)" % (label, lines))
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
