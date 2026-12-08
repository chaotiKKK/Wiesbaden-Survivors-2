#!/usr/bin/env python3
"""Read-only preflight for the Unreal Engine 5.9 Windows build environment.

The project requires UE 5.9 (``EngineAssociation`` in the .uproject).  This
script does not build, install, download or modify anything.  It answers one
question: can ``Tools/release_build.py`` build the Windows Shipping target on
this machine, and if not, which prerequisite is missing?

Usage:
    python Tools/check_ue59_build_env.py
    python Tools/check_ue59_build_env.py --ue-root D:/Epic-Unreal/UE_5.9
    python Tools/check_ue59_build_env.py --ue-root F:/Epic-Unreal/UE_5.9 --android

Exit codes:
    0  all required Windows checks passed (UE59_BUILD_ENV_OK)
    1  one or more required checks failed (UE59_BUILD_ENV_BLOCKED)
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import List, Optional, Sequence, Tuple

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "Tools"))
import release_build  # noqa: E402  (the actual build-path authority)

# These are only hints for the operator.  The pass/fail path deliberately uses
# release_build.find_ue_root(), so the preflight can never report OK for an
# engine that the next release_build.py invocation would not select.
DEFAULT_ENGINE_CANDIDATES = (
    Path(r"D:/Epic-Unreal/UE_5.9"),
    Path(r"F:/Epic-Unreal/UE_5.9"),
    Path(r"C:/Program Files/Epic Games/UE_5.9"),
)
ENGINE_REQUIRED_FILES = (
    release_build.BUILD_BAT,
    release_build.RUN_UAT,
    release_build.EDITOR_CMD,
    Path("Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll"),
    release_build.BUILD_VERSION,
)
ENGINE_MIN_BYTES = {
    release_build.BUILD_BAT: 1_000,
    release_build.RUN_UAT: 1_000,
    release_build.EDITOR_CMD: 100_000,
    Path("Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll"): 100_000,
}
# Measured Windows x64 profile from Epic's manifest.
WINDOWS_PROFILE_BYTES = 36_411_365_345
MIN_FREE_BYTES = 55 * 1024**3  # install + download/temp headroom
MIN_BUILD_FREE_BYTES = 20 * 1024**3  # engine + Intermediate/Dist/cook headroom
MSVC_MIN = (14, 38)
MSVC_PREFERRED = (14, 44)
SDK_MIN = (10, 0, 22621)
SDK_PREFERRED = (10, 0, 26100)


def run(command: Sequence[str], timeout: int = 30, cwd: Optional[Path] = None) -> Tuple[int, str]:
    try:
        result = subprocess.run(
            [str(part) for part in command],
            cwd=str(cwd) if cwd else None,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
            check=False,
        )
        return result.returncode, result.stdout.strip()
    except (OSError, subprocess.TimeoutExpired) as error:
        return 127, str(error)


def version_tuple(text: str) -> Tuple[int, ...]:
    return tuple(int(part) for part in re.findall(r"\d+", text)[:3]) if text else ()


def version_string(parts: Tuple[int, ...]) -> str:
    return ".".join(str(part) for part in parts)


class Report:
    def __init__(self) -> None:
        self.rows: List[Tuple[str, str, str]] = []

    def add(self, status: str, label: str, detail: str) -> None:
        self.rows.append((status, label, detail))

    def ok(self, label: str, detail: str) -> None:
        self.add("PASS", label, detail)

    def warn(self, label: str, detail: str) -> None:
        self.add("WARN", label, detail)

    def fail(self, label: str, detail: str) -> None:
        self.add("FAIL", label, detail)

    @property
    def failed(self) -> bool:
        return any(status == "FAIL" for status, _label, _detail in self.rows)

    def print(self) -> None:
        width = max((len(label) for _status, label, _detail in self.rows), default=0)
        for status, label, detail in self.rows:
            print(f"{status:4}  {label:<{width}}  {detail}")


def project_descriptor(report: Report) -> Optional[dict]:
    candidates = sorted(ROOT.glob("*.uproject"))
    if len(candidates) != 1:
        report.fail("project", f"expected exactly one .uproject in {ROOT}, found {len(candidates)}")
        return None
    try:
        data = json.loads(candidates[0].read_text(encoding="utf-8-sig"))
    except (OSError, ValueError, json.JSONDecodeError) as error:
        report.fail("project", f"cannot read {candidates[0].name}: {error}")
        return None
    association = str(data.get("EngineAssociation", ""))
    if association != "5.9":
        report.fail("project", f"{candidates[0].name} declares EngineAssociation={association!r}, expected '5.9'")
    else:
        report.ok("project", f"{candidates[0].name}: EngineAssociation=5.9")
    return data


def resolve_engine(explicit: Optional[str]) -> Tuple[Path, str]:
    """Resolve exactly the path release_build.py would use.

    There is intentionally no auto-detection here: release_build.py uses C: by
    default and only D:/F: when --ue-root/UE_ROOT names them.  Returning a D:
    engine here without the same argument would produce a false OK.
    """
    requested = explicit or os.environ.get("UE_ROOT")
    source = "argument" if explicit else ("UE_ROOT" if requested else "default")
    try:
        return release_build.find_ue_root(requested), source
    except SystemExit as error:
        candidate = Path(requested).expanduser().resolve() if requested else Path(
            os.environ.get("ProgramFiles", r"C:/Program Files")
        ) / "Epic Games/UE_5.9"
        print(f"engine resolution: {str(error).splitlines()[0]}")
        return candidate, source


def alternate_engine_hint(primary: Path) -> Optional[Path]:
    """Find a complete engine the wrapper would use only with an explicit path."""
    for candidate in DEFAULT_ENGINE_CANDIDATES:
        if candidate.resolve() == primary.resolve():
            continue
        try:
            return release_build.find_ue_root(str(candidate))
        except SystemExit:
            continue
    return None


def check_engine(report: Report, engine: Path, source: str) -> bool:
    print(f"engine:  {engine}  (source: {source})")
    missing = [entry.as_posix() for entry in ENGINE_REQUIRED_FILES if not (engine / entry).is_file()]
    if missing:
        report.fail("engine files", f"missing: {', '.join(missing)}")
        if engine == Path(r"C:/Program Files/Epic Games/UE_5.9"):
            report.warn("engine install", "only .egstore metadata exists here; this is not an engine installation")
        return False
    too_small = [
        entry.as_posix() for entry, minimum in ENGINE_MIN_BYTES.items()
        if (engine / entry).stat().st_size < minimum
    ]
    if too_small:
        report.fail("engine files", f"suspiciously small: {', '.join(too_small)}")
        return False
    report.ok("engine files", f"Build.bat, RunUAT.bat, UnrealEditor-Cmd.exe, UnrealBuildTool.dll in {engine}")

    build_version = engine / "Engine/Build/Build.version"
    try:
        data = json.loads(build_version.read_text(encoding="utf-8-sig"))
        actual = (int(data["MajorVersion"]), int(data["MinorVersion"]))
        patch = int(data.get("PatchVersion", 0))
        changelist = data.get("Changelist", "?")
    except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as error:
        report.fail("engine version", f"cannot read {build_version}: {error}")
        return False
    detail = f"{actual[0]}.{actual[1]}.{patch} (Changelist {changelist})"
    if actual != (5, 9):
        report.fail("engine version", f"{detail}; project requires 5.9")
        return False
    report.ok("engine version", detail)

    dotnet = sorted((engine / "Engine/Binaries/ThirdParty/DotNet").glob("*/win-x64/dotnet.exe"))
    if dotnet:
        code, output = run([dotnet[-1], "--list-sdks"])
        sdk_lines = [line.strip() for line in output.splitlines() if line.strip()]
        if code == 0 and sdk_lines:
            report.ok("bundled .NET", f"{dotnet[-1]} -> {sdk_lines[0]}")
        else:
            report.fail("bundled .NET", f"{dotnet[-1]} --list-sdks failed: {output or code}")
            return False
    else:
        report.fail("bundled .NET", "no Engine/Binaries/ThirdParty/DotNet/*/win-x64/dotnet.exe found")
        return False
    return True


def check_visual_studio(report: Report) -> None:
    program_files_x86 = Path(os.environ.get("ProgramFiles(x86)", r"C:/Program Files (x86)"))
    vswhere = program_files_x86 / "Microsoft Visual Studio/Installer/vswhere.exe"
    if not vswhere.is_file():
        report.fail("Visual Studio", f"vswhere.exe not found at {vswhere}")
        return
    code, output = run([
        vswhere, "-latest", "-products", "*",
        "-requires", "Microsoft.VisualStudio.Workload.NativeGame",
        "-format", "json",
    ])
    if code != 0 or not output.strip():
        report.fail("Visual Studio", "no installation with the 'Game development with C++' workload")
        return
    try:
        installs = json.loads(output)
    except ValueError:
        report.fail("Visual Studio", "vswhere returned invalid JSON")
        return
    if not installs:
        report.fail("Visual Studio", "no NativeGame installation returned by vswhere")
        return
    install = installs[0]
    path = Path(install.get("installationPath", ""))
    version = install.get("installationVersion", "")
    if version_tuple(version) < (17, 14):
        report.fail("Visual Studio", f"{version} at {path}; UE 5.9 requires 17.14 or newer")
    else:
        report.ok("Visual Studio", f"{version} at {path}")

    msvc_root = path / "VC/Tools/MSVC"
    versions = sorted(
        (version_tuple(entry.name), entry)
        for entry in msvc_root.iterdir()
        if entry.is_dir()
    ) if msvc_root.is_dir() else []
    if not versions:
        report.fail("MSVC", f"no MSVC toolset under {msvc_root}")
    else:
        actual, actual_path = versions[-1]
        if actual < MSVC_MIN:
            report.fail("MSVC", f"{version_string(actual)} at {actual_path}; minimum 14.38")
        elif actual < MSVC_PREFERRED:
            report.warn("MSVC", f"{version_string(actual)} at {actual_path}; 14.44 is the tested build-farm toolset")
        else:
            report.ok("MSVC", f"{version_string(actual)} at {actual_path}")


def check_windows_sdk(report: Report) -> None:
    program_files_x86 = Path(os.environ.get("ProgramFiles(x86)", r"C:/Program Files (x86)"))
    include = program_files_x86 / "Windows Kits/10/Include"
    versions = sorted((version_tuple(entry.name), entry) for entry in include.iterdir() if entry.is_dir()) if include.is_dir() else []
    if not versions:
        report.fail("Windows SDK", f"no SDK include directories under {include}")
        return
    actual, actual_path = versions[-1]
    if actual < SDK_MIN:
        report.fail("Windows SDK", f"{version_string(actual)} at {actual_path}; minimum 10.0.22621.0")
    elif actual < SDK_PREFERRED:
        report.warn("Windows SDK", f"{version_string(actual)} at {actual_path}; 10.0.26100 is recommended")
    else:
        report.ok("Windows SDK", f"{version_string(actual)} at {actual_path}")


def check_dotnet_fallback(report: Report) -> None:
    # The engine ships its own .NET SDK.  A system SDK is only a fallback while
    # the engine is absent; its absence is not a build blocker on its own.
    executable = shutil.which("dotnet")
    if not executable:
        report.warn("system .NET", "no dotnet on PATH; the engine's bundled SDK is authoritative")
        return
    code, output = run([executable, "--list-sdks"])
    sdks = [line.strip() for line in output.splitlines() if line.strip()]
    if code == 0 and sdks:
        report.ok("system .NET", sdks[-1])
    else:
        report.warn("system .NET", "no SDK visible; the engine's bundled SDK is authoritative")


def check_disk(report: Report, engine: Path, installed: bool) -> None:
    if installed and engine.exists():
        anchor = engine
    elif engine.parent.exists():
        anchor = engine.parent
    else:
        anchor = Path("D:/")
    try:
        usage = shutil.disk_usage(anchor)
    except OSError as error:
        report.fail("disk space", f"cannot inspect {anchor}: {error}")
        return
    free_gib = usage.free / 1024**3
    profile = WINDOWS_PROFILE_BYTES if not installed else 0
    detail = f"{free_gib:.1f} GiB free on {anchor.anchor or anchor}"
    if installed:
        if usage.free < MIN_BUILD_FREE_BYTES:
            report.fail("disk space", detail + "; at least 20 GiB is needed for build/cook output")
        else:
            report.ok("disk space", detail)
        return
    if usage.free < MIN_FREE_BYTES:
        report.fail(
            "disk space",
            detail + f"; engine install needs about {profile / 1024**3:.1f} GiB plus download/temp "
            f"({MIN_FREE_BYTES / 1024**3:.0f} GiB recommended)",
        )
    else:
        report.ok("disk space", detail + f"; enough for the ~{profile / 1024**3:.1f} GiB engine profile")


def check_android(report: Report, required: bool) -> None:
    java_home = os.environ.get("JAVA_HOME", "")
    java = Path(java_home) / "bin/java.exe" if java_home else None
    if java and java.is_file():
        code, output = run([java, "-version"])
        first = output.splitlines()[0] if output else ""
        major = re.search(r'version "(\d+)', first)
        if code == 0 and major and int(major.group(1)) >= 21:
            report.ok("Android JDK", f"{java} ({first})")
        elif required:
            report.fail("Android JDK", f"{java} reports {first or code}; JDK 21 is required")
        else:
            report.warn("Android JDK", f"{java} reports {first or code}; JDK 21 is recommended")
    elif required:
        report.fail("Android JDK", "JAVA_HOME does not point at a JDK 21")
    else:
        report.warn("Android JDK", "JAVA_HOME is not set; only needed for Android packaging")

    sdk = Path(
        os.environ.get("ANDROID_SDK_ROOT")
        or os.environ.get("ANDROID_HOME")
        or Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData/Local")) / "Android/Sdk"
    )
    platform = sdk / "platforms/android-36"
    ndk_root = sdk / "ndk"
    ndks = sorted((version_tuple(entry.name), entry) for entry in ndk_root.iterdir() if entry.is_dir()) if ndk_root.is_dir() else []
    if platform.is_dir() and ndks:
        # UE 5.9's Android toolchain is validated against NDK r27c (27.2).
        # Prefer that exact branch instead of blindly taking a newer NDK (29.x).
        compatible = [item for item in ndks if item[0][:2] == (27, 2)]
        ndk_version, _ndk_path = (compatible[-1] if compatible else ndks[-1])
        detail = f"SDK {sdk} (android-36), NDK {version_string(ndk_version)}"
        if not compatible:
            (report.fail if required else report.warn)(
                "Android SDK/NDK", detail + "; UE 5.9 expects NDK r27c (27.2); newer NDK is not the tested toolchain"
            )
        else:
            report.ok("Android SDK/NDK", detail)
    elif required:
        report.fail("Android SDK/NDK", f"expected android-36 and an NDK under {sdk}")
    else:
        report.warn("Android SDK/NDK", f"not complete under {sdk}; only needed for Android packaging")


def check_python(report: Report) -> None:
    if sys.version_info < (3, 9):
        report.fail("Python", f"{sys.version.split()[0]}; 3.9 or newer is required")
    else:
        report.ok("Python", sys.version.split()[0])


def check_project_disk(report: Report) -> None:
    try:
        usage = shutil.disk_usage(ROOT)
    except OSError as error:
        report.fail("project disk", f"cannot inspect {ROOT}: {error}")
        return
    free_gib = usage.free / 1024**3
    detail = f"{free_gib:.1f} GiB free on {ROOT.anchor or ROOT}"
    if usage.free < MIN_BUILD_FREE_BYTES:
        report.fail("project disk", detail + "; Intermediate, Dist and saved caches live here; 20 GiB minimum")
    else:
        report.ok("project disk", detail + "; enough for Intermediate/Dist (engine/cache on D: remains separate)")


def check_git_state(report: Report) -> None:
    code, output = run(["git", "status", "--short"], cwd=ROOT)
    if code != 0:
        report.warn("git state", f"git status failed: {output or code}; record the commit manually")
    elif output.strip():
        report.warn("git state", "working tree is not clean; record HEAD plus the uncommitted files in the build note")
    else:
        report.ok("git state", "working tree clean")


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--ue-root", default=None,
                        help="engine root; defaults to UE_ROOT, then C:/Program Files/Epic Games/UE_5.9 (same as release_build.py)")
    parser.add_argument("--android", action="store_true",
                        help="also require the Android SDK/NDK/JDK (Windows Shipping does not need them)")
    args = parser.parse_args(argv)

    print("UE 5.9 BUILD ENVIRONMENT CHECK")
    print(f"project: {ROOT}")
    report = Report()
    project_descriptor(report)
    check_python(report)

    engine, source = resolve_engine(args.ue_root)
    installed = check_engine(report, engine, source)
    if not installed:
        report.fail("engine", "no complete UE 5.9 installation found; Windows Shipping cannot start")
        if not args.ue_root and not os.environ.get("UE_ROOT"):
            hint = alternate_engine_hint(engine)
            if hint:
                print(f"hint: complete engine at {hint}; rerun with --ue-root {hint} or set UE_ROOT")
    check_visual_studio(report)
    check_windows_sdk(report)
    if not installed:
        check_dotnet_fallback(report)
    check_disk(report, engine, installed)
    check_project_disk(report)
    check_git_state(report)
    check_android(report, args.android)

    print()
    report.print()
    print()
    if report.failed:
        print("NEXT")
        if not installed:
            print("  - Reconnect the drive that contains F:/Epic-Unreal/UE_5.9, or install UE 5.9 from the")
            print("    Epic Games Launcher to D:/Epic-Unreal/UE_5.9 (Browse; do not use the incomplete")
            print("    C:/Program Files/Epic Games/UE_5.9 slot).")
            print("  - The Windows profile is about 33.9 GiB; leave at least 55 GiB free on the target drive.")
        print("  - Then rerun this check with --ue-root <engine root>.")
        print("UE59_BUILD_ENV_BLOCKED")
        return 1
    print("UE59_BUILD_ENV_OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
