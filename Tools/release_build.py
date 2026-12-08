"""Run the documented Windows release builds with a bounded UBT-mutex retry.

This is the local release path: the same targets, flags and archive directory
that `.github/workflows/windows-release.yml` uses, executed one step at a time
and protected against the global UnrealBuildTool mutex by `Tools/unreal_step.py`.

Usage:

    python Tools/release_build.py --version 0.2.0
    python Tools/release_build.py --version 0.2.0 --step buildcookrun
    python Tools/release_build.py --version 0.2.0 --budget-seconds 1800

Steps: `shipping` (Build.bat), `editor` (Build.bat), `buildcookrun`
(RunUAT.bat BuildCookRun into `Dist/Release-<version>`). Packaging stays with
`python Tools/package_windows_release.py`.

The cook step also places the Zen cache store: `Tools/ue_cache_plan.py` measures
how much room the configured store volume really has (following a junction) and,
only when it is too small, points this cook's store at a directory with room via
`UE-ZenDataPath`. That is the supported override in `ZenServerInterface.cpp`, so
no junction, config or registry value is touched and nothing has to be restored.
`--zen-cache-dir` and `--min-free-gb` override the decision.
"""
from __future__ import annotations

import argparse
import contextlib
import json
import os
import re
import sys
from pathlib import Path
from typing import List, Optional

sys.path.insert(0, str(Path(__file__).resolve().parent))

import ue_cache_plan  # noqa: E402
import unreal_step  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PROJECT = ROOT / "WiesbadenSurvivors2.uproject"
BUILD_BAT = Path("Engine/Build/BatchFiles/Build.bat")
RUN_UAT = Path("Engine/Build/BatchFiles/RunUAT.bat")
EDITOR_CMD = Path("Engine/Binaries/Win64/UnrealEditor-Cmd.exe")
BUILD_VERSION = Path("Engine/Build/Build.version")
ENGINE_VERSION_PATTERN = re.compile(r"[0-9]+\.[0-9]+")
VERSION_PATTERN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]*$")
STEPS = ("shipping", "editor", "buildcookrun")


def find_ue_root(explicit: Optional[str] = None, *, project: Path = PROJECT) -> Path:
    """Resolve the requested installation and verify the project's engine version."""
    descriptor = json.loads(project.read_text(encoding="utf-8-sig"))
    association = descriptor.get("EngineAssociation", "")
    expected = association if ENGINE_VERSION_PATTERN.fullmatch(association) else None
    requested = explicit or os.environ.get("UE_ROOT")
    required = (BUILD_BAT, RUN_UAT, EDITOR_CMD, BUILD_VERSION)
    if requested:
        candidate = Path(requested).resolve()
    else:
        program_files = Path(os.environ.get("ProgramFiles", "C:/Program Files"))
        candidate = program_files / "Epic Games" / f"UE_{expected or '5.8'}"

    missing = [entry.as_posix() for entry in required if not (candidate / entry).is_file()]
    if missing:
        raise SystemExit(
            f"Unreal installation at {candidate} is incomplete. Missing: {', '.join(missing)}\n"
            "Point at the right installation with --ue-root <engine root> or UE_ROOT.")
    try:
        version = json.loads((candidate / BUILD_VERSION).read_text(encoding="utf-8-sig"))
        actual = f"{version['MajorVersion']}.{version['MinorVersion']}"
    except (OSError, ValueError, KeyError, TypeError) as error:
        raise SystemExit(f"Cannot read Unreal Engine version at {candidate / BUILD_VERSION}: {error}") from error
    if expected and actual != expected:
        raise SystemExit(f"{project.name} requires Unreal Engine {expected}, but {candidate} reports {actual}.")
    return candidate


def shipping_command(ue_root: Path, project: Path = PROJECT) -> List[str]:
    return [str(Path(ue_root) / BUILD_BAT), "WiesbadenSurvivors2", "Win64", "Shipping",
            "-Project=%s" % project, "-WaitMutex"]


def editor_command(ue_root: Path, project: Path = PROJECT) -> List[str]:
    return [str(Path(ue_root) / BUILD_BAT), "WiesbadenSurvivors2Editor", "Win64", "Development",
            "-Project=%s" % project, "-WaitMutex"]


def buildcookrun_command(ue_root: Path, archive_dir: Path, project: Path = PROJECT) -> List[str]:
    return [str(Path(ue_root) / RUN_UAT), "BuildCookRun",
            "-project=%s" % project,
            "-noP4", "-platform=Win64",
            "-clientconfig=Shipping", "-serverconfig=Shipping",
            "-cook", "-build", "-stage", "-pak", "-archive",
            "-archivedirectory=%s" % archive_dir,
            "-unattended", "-utf8output"]


def archive_dir_for(version: str, dist: Optional[Path] = None) -> Path:
    # UAT resolves a relative -archivedirectory against its own working
    # directory (the engine root), so a relative --dist would write the archive
    # under the engine installation.  Resolve it here, at the boundary.
    return ((Path(dist) if dist else ROOT / "Dist") / ("Release-%s" % version)).resolve()


def launcher_path(archive_dir: Path) -> Path:
    return Path(archive_dir) / "Windows" / "WiesbadenSurvivors2.exe"


def normalize_windows_archive(archive_dir: Path) -> Path:
    """Keep the Windows subdirectory expected by the archive and LAN tools."""
    archive_dir = archive_dir.resolve()
    launcher = launcher_path(archive_dir)
    if launcher.is_file() or not (archive_dir / launcher.name).is_file():
        return launcher

    entries = list(archive_dir.iterdir())
    windows = launcher.parent
    windows.mkdir()
    moved = []
    try:
        for entry in entries:
            entry.rename(windows / entry.name)
            moved.append(entry)
    except OSError:
        for entry in reversed(moved):
            (windows / entry.name).rename(entry)
        windows.rmdir()
        raise
    return launcher


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Build the Windows release targets with a bounded UBT-mutex retry.")
    parser.add_argument("--version", required=True,
                        help="release version used for Dist/Release-<version>")
    parser.add_argument("--step", choices=("all",) + STEPS, default="all")
    parser.add_argument("--ue-root", default=None,
                        help="engine root; defaults to UE_ROOT, then the Epic Games install")
    parser.add_argument("--budget-seconds", type=float, default=900.0,
                        help="total time to wait for the UBT mutex per step (default: %(default)s)")
    parser.add_argument("--first-delay", type=float, default=30.0,
                        help="first retry delay, doubled per attempt up to 120s (default: %(default)s)")
    parser.add_argument("--max-delay", type=float, default=120.0,
                        help="maximum retry delay (default: %(default)s)")
    parser.add_argument("--dist", default=None, help="output root for the archive (default: Dist)")
    parser.add_argument("--min-free-gb", type=float, default=ue_cache_plan.DEFAULT_MIN_FREE_BYTES / ue_cache_plan.GIB,
                        help="free space the cook's Zen cache volume needs (default: %(default)s)")
    parser.add_argument("--zen-cache-dir", default=None,
                        help="use exactly this directory for the cook's Zen cache store")
    args = parser.parse_args(argv)

    if not VERSION_PATTERN.match(args.version) or ".." in args.version:
        parser.error("--version must be a single safe path component (letters, digits, . _ -)")

    ue_root = find_ue_root(args.ue_root)
    archive_dir = archive_dir_for(args.version, Path(args.dist) if args.dist else None)
    print("engine:  %s" % ue_root)
    print("archive: %s" % archive_dir)

    planned = STEPS if args.step == "all" else (args.step,)
    if "buildcookrun" in planned and archive_dir.exists():
        # BuildCookRun recreates the archive folder; a stale one would publish
        # files from an older build.
        import shutil
        shutil.rmtree(archive_dir)
        print("removed stale archive folder %s" % archive_dir)
    archive_dir.parent.mkdir(parents=True, exist_ok=True)

    cache_plan: Optional[ue_cache_plan.CachePlan] = None
    if "buildcookrun" in planned:
        try:
            cache_plan = ue_cache_plan.plan(
                ue_root, PROJECT,
                min_free_bytes=int(args.min_free_gb * ue_cache_plan.GIB),
                cache_dir=Path(args.zen_cache_dir) if args.zen_cache_dir else None)
        except ue_cache_plan.CachePathError as exc:
            print("FAIL  cache: %s" % exc)
            return 1
        for line in cache_plan.lines():
            print(line)

    results = []
    for step in planned:
        if step == "shipping":
            command = shipping_command(ue_root)
        elif step == "editor":
            command = editor_command(ue_root)
        else:
            command = buildcookrun_command(ue_root, archive_dir)
        log_path = ROOT / "Build" / ("release_%s.log" % step)
        with ue_cache_plan.applied(cache_plan) as _cache:
            result = unreal_step.run_step(
                command, log_path,
                budget_seconds=args.budget_seconds,
                first_delay=args.first_delay,
                max_delay=args.max_delay,
            )
        results.append((step, result))
        print(unreal_step.format_result(step, result))
        if not result.ok:
            return 1

    if "buildcookrun" in planned:
        try:
            launcher = normalize_windows_archive(archive_dir)
        except OSError as error:
            print(f"FAIL  archive: could not normalize the Windows package: {error}")
            return 1
        if not launcher.is_file():
            print("FAIL  archive: BuildCookRun reported success but %s is missing" % launcher)
            return 1
        print("PASS  archive  (%s)" % launcher)

    waited = sum(result.waited_seconds for _step, result in results)
    attempts = sum(result.attempts for _step, result in results)
    print("RELEASE_BUILD_OK  steps=%d attempts=%d waited=%.0fs"
          % (len(results), attempts, waited))
    return 0


if __name__ == "__main__":
    sys.exit(main())
