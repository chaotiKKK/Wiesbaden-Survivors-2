#!/usr/bin/env python3
"""Android ARM64 acceptance check for the published 1.1.56 APK.

This check is the physical-device acceptance gate. It does not install or build
anything, but it clears logcat, launches the installed app and observes it.

A run reports ``ANDROID_ARM64_ACCEPTANCE_OK`` (exit 0) only when all of these
proofs are present:

* a physical, non-translated ``arm64-v8a`` device is attached,
* the expected local APK identity matches versionName/versionCode and sha256,
* the installed package on the device reports the expected versionName and
  versionCode and native ABI ``arm64-v8a``,
* the installed base APK sha256 matches the expected published APK hash when a
  local APK (or ``--expected-sha256``) is available,
* ``am start -W`` reports ``Status: ok`` and the app stays in the foreground
  with the same live process for the observation window, and
* the logcat/crash buffer for the package contains no FATAL EXCEPTION or ANR.

A device detection alone never produces PASS. Missing devices, wrong versions,
wrong hashes, failed starts, lost foreground or crash/ANR evidence end with a
distinct BLOCKED/FAIL verdict and exit code 1.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import re
import shutil
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

ABI = "arm64-v8a"
PACKAGE = "de.wiesbadensurvivors.ws2"
SPLASH_ACTIVITY = "com.epicgames.unreal.SplashActivity"
GAME_ACTIVITY = "com.epicgames.unreal.GameActivity"
DEFAULT_VERSION = "1.1.56"
DEFAULT_VERSION_CODE = "73"
DEFAULT_APK = Path("Dist") / f"WiesbadenSurvivors2-{DEFAULT_VERSION}-Android-arm64.apk"
PERF_JSON_PATH = (
    "files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/WS2/Perf.json"
)

TRANSLATORS = ("libndk_translation.so", "libhoudini.so", "libberberis.so")

VERDICT_OK = "ANDROID_ARM64_ACCEPTANCE_OK"
VERDICT_BLOCKED = "ANDROID_ARM64_ACCEPTANCE_BLOCKED"
VERDICT_EMULATOR_ONLY = "ANDROID_ARM64_ACCEPTANCE_EMULATOR_ONLY"
VERDICT_APK_FAILED = "ANDROID_ARM64_ACCEPTANCE_APK_FAILED"
VERDICT_APP_NOT_INSTALLED = "ANDROID_ARM64_ACCEPTANCE_APP_NOT_INSTALLED"
VERDICT_VERSION_MISMATCH = "ANDROID_ARM64_ACCEPTANCE_VERSION_MISMATCH"
VERDICT_ABI_MISMATCH = "ANDROID_ARM64_ACCEPTANCE_ABI_MISMATCH"
VERDICT_HASH_FAILED = "ANDROID_ARM64_ACCEPTANCE_HASH_FAILED"
VERDICT_HASH_MISMATCH = "ANDROID_ARM64_ACCEPTANCE_HASH_MISMATCH"
VERDICT_HASH_NOT_VERIFIED = "ANDROID_ARM64_ACCEPTANCE_HASH_NOT_VERIFIED"
VERDICT_DEVICE_QUERY_FAILED = "ANDROID_ARM64_ACCEPTANCE_DEVICE_QUERY_FAILED"
VERDICT_LOGCAT_FAILED = "ANDROID_ARM64_ACCEPTANCE_LOGCAT_FAILED"
VERDICT_START_FAILED = "ANDROID_ARM64_ACCEPTANCE_START_FAILED"
VERDICT_NOT_FOREGROUND = "ANDROID_ARM64_ACCEPTANCE_NOT_FOREGROUND"
VERDICT_NOT_STABLE = "ANDROID_ARM64_ACCEPTANCE_NOT_STABLE"
VERDICT_CRASH_DETECTED = "ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED"
VERDICT_CRASH_CHECK_FAILED = "ANDROID_ARM64_ACCEPTANCE_CRASH_CHECK_FAILED"
VERDICT_UPDATE_FAILED = "ANDROID_ARM64_ACCEPTANCE_UPDATE_FAILED"
VERDICT_SOAK_FAILED = "ANDROID_ARM64_ACCEPTANCE_SOAK_FAILED"
VERDICT_METRICS_FAILED = "ANDROID_ARM64_ACCEPTANCE_METRICS_FAILED"
VERDICT_SCREENSHOT_FAILED = "ANDROID_ARM64_ACCEPTANCE_SCREENSHOT_FAILED"


def now_utc() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def fail(message: str) -> "NoReturn":
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def sdk_roots() -> list[Path]:
    roots: list[Path] = []
    local_app_data = os.environ.get("LOCALAPPDATA", "")
    candidates = [
        os.environ.get("ANDROID_HOME", ""),
        os.environ.get("ANDROID_SDK_ROOT", ""),
        str(Path(local_app_data) / "Android/Sdk") if local_app_data else "",
    ]
    for value in candidates:
        if not value:
            continue
        root = Path(value)
        if root.is_dir() and root not in roots:
            roots.append(root)
    return roots


def find_adb(explicit: str | None) -> Path:
    if explicit:
        path = Path(explicit)
        if path.is_file():
            return path
        fail(f"adb not found: {explicit}")
    env = os.environ.get("ADB")
    if env:
        path = Path(env)
        if path.is_file():
            return path
    for root in sdk_roots():
        for name in ("adb.exe", "adb"):
            candidate = root / "platform-tools" / name
            if candidate.is_file():
                return candidate
    for name in ("adb", "adb.exe"):
        found = shutil.which(name)
        if found:
            return Path(found)
    fail("adb not found; pass --adb or set ADB/ANDROID_HOME/ANDROID_SDK_ROOT")
    raise AssertionError("unreachable")


def find_aapt2(explicit: str | None) -> str | None:
    if explicit:
        return explicit if Path(explicit).is_file() else None
    found = shutil.which("aapt2")
    if found:
        return found
    versions: list[tuple[tuple[int, ...], str]] = []
    for root in sdk_roots():
        build_tools = root / "build-tools"
        if not build_tools.is_dir():
            continue
        for entry in build_tools.iterdir():
            for name in ("aapt2.exe", "aapt2"):
                candidate = entry / name
                if candidate.is_file():
                    versions.append((tuple(int(part) for part in re.findall(r"\d+", entry.name)), str(candidate)))
                    break
    return max(versions)[1] if versions else None


def run(cmd: list[str], timeout: int = 30) -> subprocess.CompletedProcess[str] | None:
    try:
        return subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
            check=False,
        )
    except (OSError, subprocess.SubprocessError):
        return None


def shell(adb: Path, serial: str, command: str, timeout: int = 30) -> subprocess.CompletedProcess[str] | None:
    return run([str(adb), "-s", serial, "shell", command], timeout=timeout)


def list_devices(adb: Path) -> list[dict[str, str]]:
    result = run([str(adb), "devices", "-l"], timeout=15)
    if result is None or result.returncode != 0:
        detail = "" if result is None else (result.stderr or result.stdout).strip()
        fail(f"adb devices -l failed{': ' + detail if detail else ''}")
    devices: list[dict[str, str]] = []
    for line in result.stdout.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith("List of devices") or stripped.startswith("*"):
            continue
        fields = stripped.split()
        if len(fields) >= 2:
            devices.append({"serial": fields[0], "state": fields[1]})
    return devices


def read_props(adb: Path, serial: str) -> dict[str, str]:
    result = shell(adb, serial, "getprop", timeout=20)
    props: dict[str, str] = {}
    if result is None or result.returncode != 0:
        return props
    for line in result.stdout.splitlines():
        match = re.match(r"^\[([^\]]+)\]:\s*\[(.*)\]$", line.strip())
        if match:
            props[match.group(1)] = match.group(2)
    return props


def classify(props: dict[str, str], min_sdk: int, serial: str) -> tuple[str, str]:
    abi = props.get("ro.product.cpu.abi", "")
    abilist = [part.strip() for part in props.get("ro.product.cpu.abilist", "").split(",") if part.strip()]
    bridge = props.get("ro.dalvik.vm.native.bridge", "")
    isa64 = props.get("ro.dalvik.vm.isa.arm64", "")
    translated_isa = isa64.lower() in ("x86", "x86_64")
    qemu = props.get("ro.kernel.qemu", "")
    emulator = qemu == "1" or serial.startswith("emulator-")
    try:
        sdk = int(props.get("ro.build.version.sdk", "0") or 0)
    except ValueError:
        sdk = 0
    if not props:
        return "unusable", "getprop returned no properties"
    if ABI not in abilist:
        return "not-arm64", f"device ABI list has no {ABI} (abi={abi or '?'}, abilist={','.join(abilist) or '?'})"
    if bridge in TRANSLATORS or translated_isa:
        return (
            "translated",
            f"ARM64 runs through native bridge {bridge or 'unknown'} "
            f"(ro.dalvik.vm.isa.arm64={isa64 or 'unset'})",
        )
    if sdk < min_sdk:
        return "too-old", f"API {sdk} is below minSdk {min_sdk}"
    if emulator:
        return "emulator-arm64", "genuine ARM64 system image on an ARM64 host"
    return "hardware-arm64", "physical ARM64 device"


def apk_identity(apk: Path, aapt2: str | None) -> dict:
    if not apk.is_file():
        return {"path": str(apk), "ok": False, "error": "APK file not found"}
    digest = hashlib.sha256()
    with apk.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    identity: dict = {"path": str(apk), "size": apk.stat().st_size, "sha256": digest.hexdigest()}
    if not aapt2:
        identity.update(ok=False, error="aapt2 not found")
        return identity
    result = run([aapt2, "dump", "badging", str(apk)], timeout=30)
    if result is None or result.returncode != 0:
        identity.update(ok=False, error="aapt2 dump badging failed")
        return identity
    package = re.search(r"package: name='([^']+)' versionCode='(\d+)' versionName='([^']+)'", result.stdout)
    native = re.search(r"native-code: '([^']+)'", result.stdout)
    min_sdk = re.search(r"(?:minSdkVersion|sdkVersion):'([^']+)'", result.stdout)
    target_sdk = re.search(r"targetSdkVersion:'([^']+)'", result.stdout)
    if not package:
        identity.update(ok=False, error="package identity not found in aapt2 output")
        return identity
    native_list = native.group(1).split("' '") if native else []
    identity.update(
        ok=True,
        package=package.group(1),
        version_code=int(package.group(2)),
        version_name=package.group(3),
        native_code=native_list,
        min_sdk=min_sdk.group(1) if min_sdk else None,
        target_sdk=target_sdk.group(1) if target_sdk else None,
    )
    if identity["package"] != PACKAGE:
        identity.update(ok=False, error=f"APK package is {identity['package']}, expected {PACKAGE}")
    elif ABI not in native_list:
        identity.update(ok=False, error=f"APK has no native {ABI} code (native={native_list})")
    return identity


def parse_package_info(text: str) -> dict:
    version = re.search(r"^\s*versionName=(\S+)", text, re.M)
    code = re.search(r"^\s*versionCode=(\d+)", text, re.M)
    abi = re.search(r"^\s*primaryCpuAbi=(\S+)", text, re.M)
    first = re.search(r"^\s*firstInstallTime=(.+?)\s*$", text, re.M)
    last = re.search(r"^\s*lastUpdateTime=(.+?)\s*$", text, re.M)
    data_dir = re.search(r"^\s*dataDir=(\S+)", text, re.M)
    return {
        "version_name": version.group(1).strip() if version else None,
        "version_code": code.group(1) if code else None,
        "primary_cpu_abi": abi.group(1).strip() if abi else None,
        "first_install_time": first.group(1).strip() if first else None,
        "last_update_time": last.group(1).strip() if last else None,
        "data_dir": data_dir.group(1).strip() if data_dir else None,
    }


def parse_base_apk_path(text: str) -> str | None:
    for line in text.splitlines():
        stripped = line.strip()
        if stripped.startswith("package:"):
            path = stripped.removeprefix("package:").strip()
            if path.startswith("/") and " " not in path:
                return path
    return None


def parse_sha256(text: str) -> str | None:
    match = re.search(r"(?m)^([0-9a-fA-F]{64})\b", text)
    return match.group(1).lower() if match else None


def parse_foreground(text: str) -> str | None:
    lines = text.splitlines()
    for marker in ("topResumedActivity", "mResumedActivity"):
        for line in lines:
            if marker not in line:
                continue
            match = re.search(r"([A-Za-z0-9_.]+/[A-Za-z0-9_.$]+)", line)
            if match:
                return match.group(1)
    return None


def parse_pid(text: str) -> str | None:
    for token in text.split():
        if token.isdigit():
            return token
    return None


def parse_am_start(text: str) -> dict:
    status = re.search(r"Status:\s*(\S+)", text)
    activity = re.search(r"Activity:\s*(\S+)", text)
    wait_time = re.search(r"WaitTime:\s*(\d+)", text)
    total_time = re.search(r"TotalTime:\s*(\d+)", text)
    this_time = re.search(r"ThisTime:\s*(\d+)", text)
    return {
        "ok": bool(status and status.group(1).lower() == "ok"),
        "status": status.group(1) if status else None,
        "activity": activity.group(1) if activity else None,
        "wait_time_ms": int(wait_time.group(1)) if wait_time else None,
        "total_time_ms": int(total_time.group(1)) if total_time else None,
        "this_time_ms": int(this_time.group(1)) if this_time else None,
    }


def find_crash_hits(log_text: str, package: str, pid: str | None) -> list[str]:
    lines = log_text.splitlines()
    hits: list[str] = []
    seen: set[str] = set()

    def add(line: str) -> None:
        cleaned = line.strip()
        if cleaned and cleaned not in seen:
            seen.add(cleaned)
            hits.append(cleaned)

    pkg = re.escape(package)
    # Package names end at a char that cannot continue a Java package name. A
    # plain word boundary would also accept "pkg.other" as "pkg".
    pkg_end = rf"{pkg}(?![A-Za-z0-9_.])"

    # A bare "died" after the package name is not a crash: Xiaomi's SmartPower
    # logs process state transitions such as "<pkg>/10681(0): died->visible".
    # Only process death/crash statements count.
    direct_patterns = (
        re.compile(rf"\bANR in\s+{pkg_end}"),
        re.compile(rf"(?<![A-Za-z0-9_])Process:\s*{pkg_end}"),
        re.compile(rf"\bProcess\s+{pkg_end}.*\b(?:has died|died|crashed)\b", re.I),
        re.compile(rf"{pkg_end}.*\b(?:has died|app crash|crash(?:ed)?)\b", re.I),
        re.compile(rf"\bFATAL EXCEPTION\b.*{pkg_end}"),
    )
    force_activity = re.compile(r"\bForce finishing activity\s+(\S+)")
    force_owner = re.compile(rf"(?:^|[/=]){pkg_end}")
    tombstone_marker = re.compile(rf">>>\s*{pkg}\s*<<<")
    owner_process = re.compile(r"(?<![A-Za-z0-9_])Process:\s*([A-Za-z0-9_.]+)")
    tombstone_pid = re.compile(r"\bpid:\s*(\d+)\b")
    fatal_pid = re.compile(r"\bpid[:\s]+(\d+)\b")
    stack_owned = re.compile(rf"(?m)^\s*(?:at\s+|Caused by:\s*){pkg}\.[A-Z]")
    block_owned = re.compile(rf"(?<![A-Za-z0-9_.]){pkg}(?![A-Za-z0-9_.])")

    for index, line in enumerate(lines):
        if tombstone_marker.search(line):
            # Native crash tombstone: "pid: ..., >>> <pkg> <<<" plus the
            # preceding "Fatal signal ..." line of the same process.
            add(line)
            marker_pid = tombstone_pid.search(line)
            for back in range(index - 1, max(-1, index - 33), -1):
                candidate = lines[back]
                if "Fatal signal" not in candidate:
                    continue
                fatal_match = fatal_pid.search(candidate)
                if marker_pid is not None:
                    if fatal_match is not None and fatal_match.group(1) != marker_pid.group(1):
                        continue
                elif fatal_match is not None and package not in candidate:
                    # A pid-less marker cannot borrow an unrelated process signal.
                    continue
                add(candidate)
                break
            continue
        if any(pattern.search(line) for pattern in direct_patterns):
            add(line)
            continue
        force = force_activity.search(line)
        if force is not None:
            # Match only the finished activity component, not a package that
            # happens to appear later in the same log line.
            if force_owner.search(force.group(1)):
                add(line)
            continue
        if "FATAL EXCEPTION" not in line:
            continue
        # A Java crash header belongs to the "Process: <pkg>" line below it,
        # up to the next crash header. Never borrow ownership from an unrelated
        # process line in a wide log window.
        owner = None
        for follow in lines[index + 1:index + 9]:
            if "FATAL EXCEPTION" in follow:
                break
            match = owner_process.search(follow)
            if match:
                owner = match.group(1)
                break
        if owner is not None:
            if owner == package:
                add(line)
            continue
        # Truncated crash dump without a Process line: only the header and its
        # immediate stack lines may identify the app.
        block = "\n".join(lines[index:index + 4])
        pid_matches = bool(pid and re.search(rf"\bPID:\s*{re.escape(pid)}\b", block))
        if block_owned.search(block) or stack_owned.search(block) or pid_matches:
            add(line)
    return hits[:25]


def parse_meminfo(text: str) -> dict:
    pss = re.search(r"(?mi)^\s*TOTAL PSS:\s*(\d+)", text)
    if not pss:
        pss = re.search(r"(?mi)^\s*TOTAL:\s*(\d+)\b", text)
    if not pss:
        pss = re.search(r"(?mi)^\s*TOTAL\s+(\d+)\s+", text)
    rss = re.search(r"(?i)TOTAL RSS:\s*(\d+)", text)
    return {
        "pss_kb": int(pss.group(1)) if pss else None,
        "rss_kb": int(rss.group(1)) if rss else None,
    }


def parse_battery(text: str) -> dict:
    temperature = re.search(r"(?mi)^\s*temperature:\s*(-?\d+)", text)
    level = re.search(r"(?mi)^\s*level:\s*(\d+)", text)
    return {
        "temperature_c": round(int(temperature.group(1)) / 10.0, 1) if temperature else None,
        "level": int(level.group(1)) if level else None,
    }


def parse_thermal(text: str) -> dict:
    status = re.search(r"(?i)Thermal Status:\s*(\d+)", text) or re.search(r"(?i)mStatus=(\d+)", text)
    values = []
    for match in re.finditer(r"(?i)mValue=(-?\d+(?:\.\d+)?)", text):
        values.append(float(match.group(1)))
    return {
        "status": int(status.group(1)) if status else None,
        "values": values[:16],
    }


def parse_gfxinfo(text: str) -> dict:
    frames = re.search(r"(?i)Total frames rendered:\s*(\d+)", text)
    janky = re.search(r"(?i)Janky frames:\s*(\d+)", text)
    return {
        "frames": int(frames.group(1)) if frames else None,
        "janky_frames": int(janky.group(1)) if janky else None,
    }


def parse_logcat_fps(text: str) -> float | None:
    for pattern in (
        r"WS2 PERF\b[^\n]*?\bavg=(\d+(?:\.\d+)?)fps",
        r"\bavg=(\d+(?:\.\d+)?)fps",
        r"\bfps\s*[=:]\s*(\d+(?:\.\d+)?)",
    ):
        matches = re.findall(pattern, text, re.I)
        if matches:
            return float(matches[-1])
    return None


def parse_perf_json(text: str) -> dict | None:
    """Read average FPS and run time from the game's Saved/WS2/Perf.json."""
    try:
        data = json.loads(text)
    except (TypeError, ValueError):
        return None
    if not isinstance(data, dict):
        return None
    value = data.get("avgFps")
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return None
    run_time = data.get("t")
    if isinstance(run_time, bool) or not isinstance(run_time, (int, float)):
        run_time = None
    else:
        run_time = float(run_time)
    return {"avg_fps": float(value), "t": run_time}


def collect_metrics(adb: Path, serial: str, shell_fn=None) -> dict:
    """Read FPS, thermal/battery and memory values through adb/dumpsys/logcat.

    Shipping builds do not write ``WS2 PERF`` to logcat and ``dumpsys gfxinfo``
    only counts HWUI frames, not the Unreal surface. The game's own
    ``Saved/WS2/Perf.json`` (written every few seconds by ``LogPerformance``) is
    therefore read through ``run-as`` as an additional FPS source when the app
    is debuggable. ``gfx_frames``/``janky_frames`` are informational only and
    never serve as FPS.
    """
    shell_cmd = shell_fn or shell
    errors: list[str] = []

    def query(command: str, timeout: int = 30) -> str:
        result = shell_cmd(adb, serial, command, timeout=timeout)
        if result is None or result.returncode != 0:
            errors.append(f"{command} failed")
            return ""
        return result.stdout or ""

    def optional_query(command: str, timeout: int = 20) -> str:
        result = shell_cmd(adb, serial, command, timeout=timeout)
        if result is None or result.returncode != 0:
            return ""
        return result.stdout or ""

    memory = parse_meminfo(query(f"dumpsys meminfo {PACKAGE}", 30))
    battery = parse_battery(query("dumpsys battery", 20))
    thermal = parse_thermal(query("dumpsys thermalservice", 20))
    gfx = parse_gfxinfo(query(f"dumpsys gfxinfo {PACKAGE}", 30))
    logcat_fps = parse_logcat_fps(query("logcat -d -v brief -t 1000", 30))
    perf = parse_perf_json(optional_query(f"run-as {PACKAGE} cat {PERF_JSON_PATH}"))
    perf_fps = perf["avg_fps"] if perf else None
    perf_t = perf["t"] if perf else None
    if logcat_fps is not None:
        fps, fps_source = logcat_fps, "logcat"
    elif perf_fps is not None:
        fps, fps_source = perf_fps, "perf_json"
    else:
        fps, fps_source = None, None
    return {
        "pss_kb": memory["pss_kb"],
        "rss_kb": memory["rss_kb"],
        "battery_temp_c": battery["temperature_c"],
        "battery_level": battery["level"],
        "thermal_status": thermal["status"],
        "thermal_values_c": thermal["values"],
        "gfx_frames": gfx["frames"],
        "janky_frames": gfx["janky_frames"],
        "logcat_fps": logcat_fps,
        "perf_json_fps": perf_fps,
        "perf_json_t": perf_t,
        "fps": fps,
        "fps_source": fps_source,
        "errors": errors,
    }


def run_bytes(cmd: list[str], timeout: int = 60):
    try:
        return subprocess.run(
            cmd,
            capture_output=True,
            timeout=timeout,
            check=False,
        )
    except (OSError, subprocess.SubprocessError):
        return None


def capture_screenshots(
    adb: Path,
    serial: str,
    out_dir: str | Path,
    count: int = 1,
    interval: float = 1.0,
    sleep_fn=None,
    capture_fn=None,
) -> dict:
    """Capture PNG screenshots with ``adb exec-out screencap -p``."""
    sleep = sleep_fn or time.sleep
    capture = capture_fn or run_bytes
    directory = Path(out_dir)
    files: list[str] = []
    errors: list[str] = []
    try:
        directory.mkdir(parents=True, exist_ok=True)
    except OSError as error:
        return {
            "ok": False,
            "dir": str(directory),
            "count": int(count),
            "files": files,
            "errors": [f"cannot create screenshot directory: {error}"],
        }
    for index in range(max(1, int(count))):
        if index > 0 and interval > 0:
            sleep(float(interval))
        result = capture(
            [str(adb), "-s", serial, "exec-out", "screencap", "-p"],
            timeout=60,
        )
        if result is None:
            errors.append(f"screenshot {index + 1}: adb exec-out screencap failed")
            continue
        if result.returncode != 0:
            errors.append(f"screenshot {index + 1}: screencap exit code {result.returncode}")
            continue
        data = result.stdout
        if isinstance(data, str):
            data = data.encode("utf-8", "replace")
        if not isinstance(data, (bytes, bytearray)) or len(data) < 100 or not bytes(data).startswith(b"\x89PNG\r\n\x1a\n"):
            errors.append(f"screenshot {index + 1}: output is not a PNG image")
            continue
        target = directory / f"ws2-{index + 1:02d}.png"
        target.write_bytes(bytes(data))
        files.append(str(target))
    return {
        "ok": not errors,
        "dir": str(directory),
        "count": int(count),
        "files": files,
        "errors": errors,
    }


def adb_install(
    adb: Path,
    serial: str,
    apk_path: str | Path,
    *,
    allow_downgrade: bool = False,
    runner=None,
    timeout: int = 240,
):
    command = [str(adb), "-s", serial, "install", "-r"]
    if allow_downgrade:
        command.append("-d")
    command.append(str(apk_path))
    execute = runner or run
    return execute(command, timeout=timeout)


def _command_output(result) -> str:
    if result is None:
        return ""
    return ((result.stdout or "") + (result.stderr or "")).strip()


def perform_update(
    adb: Path,
    serial: str,
    old_apk: str | Path,
    new_apk: str | Path,
    expected_version: str,
    expected_version_code: str,
    aapt2: str | None,
    shell_fn=None,
    runner=None,
) -> dict:
    """Install an old APK, install the new APK over it and verify preserved data."""
    shell_cmd = shell_fn or shell
    result: dict = {
        "ok": False,
        "old_apk": str(old_apk),
        "new_apk": str(new_apk),
        "steps": {},
        "errors": [],
        "data_preserved": False,
    }
    old_identity = apk_identity(Path(old_apk), aapt2)
    result["old_identity"] = old_identity
    if not old_identity.get("ok"):
        result["errors"].append(
            f"old APK identity failed: {old_identity.get('error', 'unknown error')}")
        return result
    old_version = str(old_identity.get("version_name"))
    old_code = str(old_identity.get("version_code"))
    result.update(
        old_version_name=old_version,
        old_version_code=old_code,
        new_version_name=str(expected_version),
        new_version_code=str(expected_version_code),
    )
    if old_version == str(expected_version) and old_code == str(expected_version_code):
        result["errors"].append("old APK has the same version as the new APK")
        return result

    install_old = adb_install(adb, serial, old_apk, allow_downgrade=True,
                              runner=runner, timeout=240)
    old_output = _command_output(install_old)
    result["steps"]["install_old"] = {
        "returncode": None if install_old is None else install_old.returncode,
        "output": old_output,
    }
    if install_old is None or install_old.returncode != 0 or "success" not in old_output.lower():
        code = None if install_old is None else install_old.returncode
        result["errors"].append(
            f"old version install failed (returncode={code}): {old_output[:300] or 'no output'}")
        return result

    old_package = shell_cmd(adb, serial, f"dumpsys package {PACKAGE}", timeout=30)
    old_info = (parse_package_info(old_package.stdout or "")
                if old_package is not None and old_package.returncode == 0 else {})
    result["installed_old"] = old_info
    if str(old_info.get("version_name")) != old_version or str(old_info.get("version_code")) != old_code:
        result["errors"].append("old version was not installed before the update")
        return result
    first_before = old_info.get("first_install_time")
    data_dir_before = old_info.get("data_dir")
    if not first_before:
        result["errors"].append(
            "old package firstInstallTime is missing; data preservation cannot be verified")
        return result
    if not data_dir_before:
        result["errors"].append(
            "old package dataDir is missing; data preservation cannot be verified")
        return result

    install_new = adb_install(adb, serial, new_apk, allow_downgrade=False,
                              runner=runner, timeout=240)
    new_output = _command_output(install_new)
    result["steps"]["install_new"] = {
        "returncode": None if install_new is None else install_new.returncode,
        "output": new_output,
    }
    if install_new is None or install_new.returncode != 0 or "success" not in new_output.lower():
        code = None if install_new is None else install_new.returncode
        result["errors"].append(
            f"new version install over old version failed (returncode={code}): {new_output[:300] or 'no output'}")
        return result

    new_package = shell_cmd(adb, serial, f"dumpsys package {PACKAGE}", timeout=30)
    new_info = (parse_package_info(new_package.stdout or "")
                if new_package is not None and new_package.returncode == 0 else {})
    result["installed_new"] = new_info
    if str(new_info.get("version_name")) != str(expected_version) or str(new_info.get("version_code")) != str(expected_version_code):
        result["errors"].append(
            "updated package version "
            f"{new_info.get('version_name')} ({new_info.get('version_code')}) does not match expected "
            f"{expected_version} ({expected_version_code})")
        return result
    first_after = new_info.get("first_install_time")
    data_dir_after = new_info.get("data_dir")
    result["first_install_time_before"] = first_before
    result["first_install_time_after"] = first_after
    result["data_dir_before"] = data_dir_before
    result["data_dir_after"] = data_dir_after
    result["data_preserved"] = bool(
        first_after and first_after == first_before
        and data_dir_after and data_dir_after == data_dir_before)
    if not result["data_preserved"]:
        if not first_after:
            result["errors"].append(
                "updated package firstInstallTime is missing; data preservation not verified")
        elif first_after != first_before:
            result["errors"].append(
                "app data was not preserved: firstInstallTime changed from "
                f"{first_before} to {first_after}")
        elif not data_dir_after:
            result["errors"].append(
                "updated package dataDir is missing; data preservation not verified")
        else:
            result["errors"].append(
                "app data was not preserved: dataDir changed from "
                f"{data_dir_before} to {data_dir_after}")
        return result
    result["ok"] = True
    return result


def foreground_sample(adb: Path, serial: str, shell_fn=None) -> dict:
    shell_cmd = shell_fn or shell
    fg_result = shell_cmd(adb, serial, "dumpsys activity activities", timeout=30)
    pid_result = shell_cmd(adb, serial, f"pidof {PACKAGE}", timeout=15)
    error = None
    activity = None
    pid = None
    if fg_result is None or fg_result.returncode != 0:
        error = "dumpsys activity activities failed"
    else:
        activity = parse_foreground(fg_result.stdout or "")
    if pid_result is None:
        error = error or "pidof command failed"
    elif pid_result.returncode not in (0, 1):
        error = error or "pidof command failed"
    elif pid_result.returncode == 0:
        pid = parse_pid(pid_result.stdout or "")
    return {
        "activity": activity,
        "foreground": bool(activity and activity.startswith(PACKAGE + "/")),
        "pid": pid,
        "error": error,
    }


def run_soak(
    adb: Path,
    serial: str,
    duration_seconds: float,
    poll_interval: float = 2.0,
    metrics_interval: float = 5.0,
    expected_pid: str | None = None,
    sleep_fn=None,
    shell_fn=None,
) -> dict:
    """Run the app for a defined time and collect stability plus metrics."""
    sleep = sleep_fn or time.sleep
    shell_cmd = shell_fn or shell
    interval = max(0.1, float(poll_interval))
    duration = max(0.0, float(duration_seconds))
    polls = max(1, int(math.ceil(duration / interval)))
    metrics_every = max(1, int(math.ceil(max(0.1, float(metrics_interval)) / interval)))
    stable_pid = expected_pid
    samples: list[dict] = []
    metric_samples: list[dict] = []
    query_errors: list[str] = []
    foreground_lost = False
    pid_changed = False
    previous_perf_t: float | None = None
    started = time.monotonic()

    for index in range(polls):
        if index > 0:
            sleep(interval)
        core = foreground_sample(adb, serial, shell_fn=shell_cmd)
        if core["error"]:
            query_errors.append(core["error"])
        sample = {
            "at_seconds": round(time.monotonic() - started, 2),
            **core,
        }
        samples.append(sample)
        if not (sample["foreground"] and sample["pid"]):
            foreground_lost = True
        if stable_pid is None and sample["pid"]:
            stable_pid = sample["pid"]
        if sample["pid"] and stable_pid and sample["pid"] != stable_pid:
            pid_changed = True
        if index % metrics_every == 0 or index == polls - 1:
            metrics = collect_metrics(adb, serial, shell_fn=shell_cmd)
            metrics["at_seconds"] = round(time.monotonic() - started, 2)
            if metrics.get("fps_source") == "perf_json":
                perf_t = metrics.get("perf_json_t")
                if perf_t is None or previous_perf_t is None or perf_t == previous_perf_t:
                    # Trust a Perf.json value only after the file's run time has
                    # changed between two samples. A first or repeated value can
                    # be a stale file from an earlier run or a frozen app.
                    metrics["fps"] = None
                    metrics["fps_source"] = None
                if perf_t is not None:
                    previous_perf_t = perf_t
            if metrics.get("fps") is not None:
                metrics["fps_source"] = metrics.get("fps_source") or "logcat"
            # HWUI frames from dumpsys gfxinfo are informational only; they
            # are not a game frame rate and never fill the FPS gate.
            metric_samples.append(metrics)

    log_result = shell_cmd(adb, serial, "logcat -d -v threadtime", timeout=90)
    crash_buffer_result = shell_cmd(adb, serial, "logcat -d -b crash -v threadtime", timeout=30)
    if log_result is None or log_result.returncode != 0:
        query_errors.append("soak logcat -d failed")
        crash_hits: list[str] = []
        logcat_included = False
    else:
        log_parts = [log_result.stdout or ""]
        if crash_buffer_result is not None and crash_buffer_result.returncode == 0:
            log_parts.append(crash_buffer_result.stdout or "")
        crash_hits = find_crash_hits("\n".join(log_parts), PACKAGE, stable_pid)
        logcat_included = True

    fps_values = [float(m["fps"]) for m in metric_samples if m.get("fps") is not None]
    pss_values = [int(m["pss_kb"]) for m in metric_samples if m.get("pss_kb") is not None]
    temp_values = [float(m["battery_temp_c"]) for m in metric_samples
                   if m.get("battery_temp_c") is not None]
    thermal_values: list[float] = []
    thermal_statuses: list[int] = []
    for item in metric_samples:
        if item.get("thermal_status") is not None:
            thermal_statuses.append(int(item["thermal_status"]))
        thermal_values.extend(float(value) for value in (item.get("thermal_values_c") or []))
    missing_metrics: list[str] = []
    if not pss_values:
        missing_metrics.append("memory")
    if not temp_values and not thermal_values and not thermal_statuses:
        missing_metrics.append("thermal")
    if not fps_values:
        missing_metrics.append("fps")

    return {
        "planned_seconds": duration,
        "elapsed_seconds": round(time.monotonic() - started, 2),
        "polls": polls,
        "metrics_polls": len(metric_samples),
        "samples": samples,
        "metric_samples": metric_samples,
        "foreground_lost": foreground_lost,
        "pid_changed": pid_changed,
        "query_errors": query_errors,
        "crash_hits": crash_hits,
        "logcat_included": logcat_included,
        "crash_buffer_included": bool(crash_buffer_result is not None
                                      and crash_buffer_result.returncode == 0),
        "missing_metrics": missing_metrics,
        "metric_query_errors": sorted({error for item in metric_samples
                                       for error in item.get("errors", [])}),
        "metrics": {
            "samples": len(metric_samples),
            "fps_min": min(fps_values) if fps_values else None,
            "fps_max": max(fps_values) if fps_values else None,
            "fps_avg": round(sum(fps_values) / len(fps_values), 1) if fps_values else None,
            "pss_kb_min": min(pss_values) if pss_values else None,
            "pss_kb_max": max(pss_values) if pss_values else None,
            "battery_temp_c_min": min(temp_values) if temp_values else None,
            "battery_temp_c_max": max(temp_values) if temp_values else None,
            "thermal_status_max": max(thermal_statuses) if thermal_statuses else None,
            "thermal_values_c": thermal_values,
            "missing": missing_metrics,
        },
    }


def observe_foreground(
    adb: Path,
    serial: str,
    observe_seconds: float,
    poll_interval: float,
    start_timeout: float,
    sleep_fn=None,
) -> dict:
    """Poll foreground activity and PID after the launch command."""
    sleep = sleep_fn or time.sleep
    interval = max(0.1, float(poll_interval))
    start_polls = max(1, int(math.ceil(max(0.0, float(start_timeout)) / interval)))
    observe_polls = max(1, int(math.ceil(max(0.0, float(observe_seconds)) / interval)))
    samples: list[dict] = []
    query_errors: list[str] = []
    started = time.monotonic()

    def poll_once() -> dict:
        core = foreground_sample(adb, serial)
        if core["error"]:
            query_errors.append(core["error"])
        return {"at_seconds": round(time.monotonic() - started, 2), **core}

    first_foreground_index: int | None = None
    for index in range(start_polls):
        sample = poll_once()
        samples.append(sample)
        if sample["foreground"] and sample["pid"]:
            first_foreground_index = index
            break
        if index < start_polls - 1:
            sleep(interval)

    result = {
        "samples": samples,
        "first_foreground": first_foreground_index is not None,
        "first_foreground_seconds": samples[first_foreground_index]["at_seconds"]
        if first_foreground_index is not None
        else None,
        "activity": samples[first_foreground_index]["activity"]
        if first_foreground_index is not None
        else None,
        "stable_pid": samples[first_foreground_index]["pid"] if first_foreground_index is not None else None,
        "foreground_lost": False,
        "pid_changed": False,
        "query_errors": query_errors,
        "observed_seconds": 0.0,
        "observation_polls": 0,
    }
    if first_foreground_index is None:
        return result

    stable_pid = result["stable_pid"]
    if observe_seconds > 0:
        observe_started = time.monotonic()
        for index in range(observe_polls):
            sleep(interval)
            sample = poll_once()
            samples.append(sample)
            if not (sample["foreground"] and sample["pid"]):
                result["foreground_lost"] = True
            elif sample["pid"] != stable_pid:
                result["pid_changed"] = True
        result["observed_seconds"] = round(time.monotonic() - observe_started, 2)
        result["observation_polls"] = observe_polls
    return result


def write_report(path: str | None, report: dict) -> None:
    if not path:
        return
    out = Path(path)
    if out.parent and not out.parent.exists():
        out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def finalize(report: dict, json_path: str | None, verdict: str, exit_code: int) -> int:
    report["verdict"] = verdict
    report["exit_code"] = exit_code
    write_report(json_path, report)
    print(verdict)
    return exit_code


def main() -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Android ARM64 acceptance gate: physical device, installed versionName/versionCode, "
            "installed APK sha256, real cold app start, foreground stability and crash/ANR window, "
            "optional update flow, defined-duration soak with FPS/thermal/memory metrics and "
            "screenshots. Stops the app first (am force-stop) before clearing logcat and starting it again."
        )
    )
    parser.add_argument("--adb", help="path to adb (default: PATH, ADB, ANDROID_HOME)")
    parser.add_argument("--aapt2", help="path to aapt2 (default: PATH, ANDROID_HOME build-tools)")
    parser.add_argument("--apk", default=None, help=f"expected local APK (default: {DEFAULT_APK}; use 'none' to skip local APK identity)")
    parser.add_argument("--expected-version", default=None, help=f"expected installed versionName (default: {DEFAULT_VERSION} or APK version)")
    parser.add_argument("--expected-version-code", default=None, help=f"expected installed versionCode (default: {DEFAULT_VERSION_CODE} or APK version)")
    parser.add_argument("--expected-sha256", default=None, help="expected installed APK sha256 (default: sha256 of --apk)")
    parser.add_argument("--min-sdk", type=int, default=26, help="minimum device API level (default: 26)")
    parser.add_argument("--serial", default=None, help="adb serial to accept when more than one device is attached")
    parser.add_argument("--observe-seconds", type=float, default=15.0, help="foreground stability observation window in seconds (default: 15)")
    parser.add_argument("--poll-interval", type=float, default=2.0, help="foreground/pid poll interval in seconds (default: 2)")
    parser.add_argument("--start-timeout", type=float, default=10.0, help="seconds to wait for the app to reach the foreground (default: 10)")
    parser.add_argument("--logcat-out", default=None, help="optional path to save the inspected logcat output")
    parser.add_argument("--update-from-apk", default=None, metavar="OLD_APK",
                        help="install this older APK first, then install the new --apk over it and verify version upgrade plus preserved firstInstallTime/data")
    parser.add_argument("--duration-seconds", type=float, default=0.0,
                        help="sustained run duration in seconds after the cold start (0 disables; default 0)")
    parser.add_argument("--metrics-interval", type=float, default=5.0,
                        help="FPS/thermal/memory sample interval during the sustained run in seconds (default 5)")
    parser.add_argument("--screenshot-dir", default=None,
                        help="capture PNG screenshots into this directory after the app reaches the foreground")
    parser.add_argument("--screenshot-count", type=int, default=1,
                        help="number of screenshots to capture (default 1)")
    parser.add_argument("--screenshot-interval", type=float, default=1.0,
                        help="seconds between screenshots (default 1)")
    parser.add_argument("--json", help="write the full machine-readable report to this path")
    args = parser.parse_args()

    adb = find_adb(args.adb)
    print(f"ANDROID_ARM64_DEVICE_CHECK adb={adb}")
    report: dict = {
        "timestamp": now_utc(),
        "adb": str(adb),
        "min_sdk": args.min_sdk,
        "package": PACKAGE,
        "expected_version": args.expected_version,
        "expected_version_code": args.expected_version_code,
        "expected_sha256": args.expected_sha256.lower() if args.expected_sha256 else None,
        "devices": [],
        "checks": {},
        "errors": [],
        "smoke_only": [],
    }

    device_rows = list_devices(adb)
    entries: list[dict] = []
    for device in device_rows:
        serial = device["serial"]
        if device["state"] != "device":
            entry = {
                "serial": serial,
                "adb_state": device["state"],
                "kind": "unusable",
                "reason": f"adb state is {device['state']}",
                "model": None,
                "release": None,
                "api": None,
                "abi": None,
            }
        else:
            props = read_props(adb, serial)
            kind, reason = classify(props, args.min_sdk, serial)
            entry = {
                "serial": serial,
                "adb_state": device["state"],
                "kind": kind,
                "reason": reason,
                "model": props.get("ro.product.model"),
                "release": props.get("ro.build.version.release"),
                "api": props.get("ro.build.version.sdk"),
                "abi": props.get("ro.product.cpu.abi"),
            }
        entries.append(entry)
        report["devices"].append(entry)
        kind = entry["kind"]
        reason = entry["reason"]
        if kind == "hardware-arm64":
            print(
                f"INFO device {serial}: {reason} "
                f"(Android {entry['release']}/API {entry['api']}, {entry['abi']})"
            )
        elif kind in ("emulator-arm64", "emulator-x86"):
            report["smoke_only"].append(serial)
            print(f"INFO device {serial}: {kind} ({reason}) - smoke only, not physical acceptance")
        else:
            print(f"FAIL device {serial}: {kind} ({reason})")

    apk_skipped = args.apk is not None and str(args.apk).strip().lower() == "none"
    expected_version = args.expected_version or DEFAULT_VERSION
    expected_version_code = args.expected_version_code or DEFAULT_VERSION_CODE
    expected_sha256 = args.expected_sha256.lower() if args.expected_sha256 else None
    if args.update_from_apk and apk_skipped:
        message = "--update-from-apk requires a local --apk (not 'none')"
        report["errors"].append(message)
        report["checks"]["update"] = False
        print(f"FAIL update: {message}")
        return finalize(report, args.json, VERDICT_APK_FAILED, 1)
    if args.screenshot_dir and args.screenshot_count < 1:
        fail("--screenshot-count must be at least 1")
    if args.duration_seconds < 0:
        fail("--duration-seconds must not be negative")

    if apk_skipped:
        report["apk"] = {"path": "none", "skipped": True, "ok": True}
        report["checks"]["apk"] = False
    else:
        apk_path = Path(args.apk) if args.apk else DEFAULT_APK
        identity = apk_identity(apk_path, find_aapt2(args.aapt2))
        report["apk"] = identity
        if not identity.get("ok"):
            message = f"apk identity failed: {identity.get('error', 'unknown error')}"
            report["errors"].append(message)
            report["checks"]["apk"] = False
            print(f"FAIL apk: {message}")
            return finalize(report, args.json, VERDICT_APK_FAILED, 1)
        apk_version = str(identity.get("version_name"))
        apk_code = str(identity.get("version_code"))
        if str(expected_version) != apk_version or str(expected_version_code) != apk_code:
            message = (
                f"apk identity version {apk_version} ({apk_code}) does not match expected "
                f"{expected_version} ({expected_version_code})"
            )
            report["errors"].append(message)
            print(f"FAIL apk: {message}")
            return finalize(report, args.json, VERDICT_APK_FAILED, 1)
        apk_sha = str(identity.get("sha256", "")).lower()
        if expected_sha256 is None:
            expected_sha256 = apk_sha
        elif apk_sha != expected_sha256:
            message = f"local apk sha256 {apk_sha} does not match expected {expected_sha256}"
            report["errors"].append(message)
            print(f"FAIL apk: {message}")
            return finalize(report, args.json, VERDICT_APK_FAILED, 1)
        report["checks"]["apk"] = True
        native = ",".join(identity.get("native_code") or [])
        print(
            f"PASS apk: {identity.get('package')} {apk_version} ({apk_code}) "
            f"minSdk={identity.get('min_sdk')} targetSdk={identity.get('target_sdk')} "
            f"native={native} {identity.get('size')} bytes sha256={apk_sha}"
        )

    expected_version = str(expected_version)
    expected_version_code = str(expected_version_code)
    report["expected_version"] = expected_version
    report["expected_version_code"] = expected_version_code
    report["expected_sha256"] = expected_sha256

    if apk_skipped and expected_sha256 is None:
        print("INFO apk: local APK identity skipped (--apk none); hash comparison needs --expected-sha256")

    hardware = [entry for entry in entries if entry["kind"] == "hardware-arm64"]
    emulators = [entry for entry in entries if entry["kind"] == "emulator-arm64"]
    target: dict | None = None
    if args.serial:
        matches = [entry for entry in entries if entry["serial"] == args.serial]
        if not matches:
            message = f"requested serial {args.serial} is not attached"
            report["errors"].append(message)
            print(f"FAIL target: {message}")
            return finalize(report, args.json, VERDICT_BLOCKED, 1)
        if matches[0]["kind"] != "hardware-arm64":
            message = f"requested serial {args.serial} is {matches[0]['kind']}: {matches[0]['reason']}"
            report["errors"].append(message)
            print(f"FAIL target: {message}")
            return finalize(report, args.json, VERDICT_BLOCKED, 1)
        target = matches[0]
    elif len(hardware) == 1:
        target = hardware[0]
    elif len(hardware) > 1:
        serial_list = ", ".join(entry["serial"] for entry in hardware)
        message = f"multiple physical ARM64 devices attached ({serial_list}); pass --serial"
        report["errors"].append(message)
        print(f"FAIL target: {message}")
        return finalize(report, args.json, VERDICT_BLOCKED, 1)
    elif emulators:
        message = (
            f"only genuine ARM64 emulator attached ({emulators[0]['serial']}); "
            "physical ARM64 acceptance is not proven"
        )
        report["errors"].append(message)
        print(f"FAIL target: {message}")
        return finalize(report, args.json, VERDICT_EMULATOR_ONLY, 1)
    else:
        message = f"no physical ARM64 device attached (adb devices returned {len(device_rows)} device(s))"
        report["errors"].append(message)
        print(f"FAIL target: {message}")
        print("INFO next: connect/unlock the physical ARM64 phone over USB and verify it with 'adb devices -l'")
        return finalize(report, args.json, VERDICT_BLOCKED, 1)

    serial = target["serial"]
    report["target"] = target
    print(f"INFO target: using physical ARM64 device {serial}")

    if args.update_from_apk:
        new_apk_path = Path(args.apk) if args.apk else DEFAULT_APK
        update = perform_update(
            adb,
            serial,
            Path(args.update_from_apk),
            new_apk_path,
            expected_version,
            expected_version_code,
            find_aapt2(args.aapt2),
        )
        report["update"] = update
        if not update.get("ok"):
            detail = "; ".join(update.get("errors") or ["unknown error"])
            message = f"update flow failed: {detail}"
            report["errors"].append(message)
            report["checks"]["update"] = False
            print(f"FAIL update: {message}")
            return finalize(report, args.json, VERDICT_UPDATE_FAILED, 1)
        report["checks"]["update"] = True
        print(
            f"PASS update: {update.get('old_version_name')} ({update.get('old_version_code')}) "
            f"-> {update.get('new_version_name')} ({update.get('new_version_code')}), "
            f"data preserved (firstInstallTime={update.get('first_install_time_after')})"
        )

    package_result = shell(adb, serial, f"dumpsys package {PACKAGE}", timeout=30)
    if package_result is None or package_result.returncode != 0:
        message = "dumpsys package failed; installed version cannot be verified"
        report["errors"].append(message)
        report["checks"]["installed_query"] = False
        print(f"FAIL installed: {message}")
        return finalize(report, args.json, VERDICT_DEVICE_QUERY_FAILED, 1)
    installed = parse_package_info(package_result.stdout)
    report["installed"] = installed
    if not installed["version_name"] or not installed["version_code"]:
        message = f"{PACKAGE} is not installed or versionName/versionCode are missing"
        report["errors"].append(message)
        report["checks"]["installed"] = False
        print(f"FAIL installed: {message}")
        return finalize(report, args.json, VERDICT_APP_NOT_INSTALLED, 1)
    report["checks"]["installed"] = True
    print(
        f"PASS installed: {PACKAGE} versionName={installed['version_name']} "
        f"versionCode={installed['version_code']} primaryCpuAbi={installed['primary_cpu_abi']}"
    )
    if installed["version_name"] != expected_version or installed["version_code"] != expected_version_code:
        message = (
            f"installed version {installed['version_name']} ({installed['version_code']}) "
            f"does not match expected {expected_version} ({expected_version_code})"
        )
        report["errors"].append(message)
        report["checks"]["version"] = False
        print(f"FAIL installed-version: {message}")
        return finalize(report, args.json, VERDICT_VERSION_MISMATCH, 1)
    report["checks"]["version"] = True
    if installed["primary_cpu_abi"] != ABI:
        message = f"installed primaryCpuAbi is {installed['primary_cpu_abi']!r}, expected {ABI!r}"
        report["errors"].append(message)
        report["checks"]["installed_abi"] = False
        print(f"FAIL installed-abi: {message}")
        return finalize(report, args.json, VERDICT_ABI_MISMATCH, 1)
    report["checks"]["installed_abi"] = True
    print(f"PASS installed-version: {expected_version} ({expected_version_code})")

    path_result = shell(adb, serial, f"pm path {PACKAGE}", timeout=30)
    installed_apk = parse_base_apk_path(path_result.stdout) if path_result and path_result.returncode == 0 else None
    if not installed_apk:
        message = "pm path did not return the installed base.apk path"
        report["errors"].append(message)
        print(f"FAIL installed-hash: {message}")
        if expected_sha256:
            report["checks"]["installed_hash"] = False
            return finalize(report, args.json, VERDICT_HASH_FAILED, 1)
        report["checks"]["installed_hash"] = False
    else:
        hash_result = shell(adb, serial, f"sha256sum {installed_apk}", timeout=120)
        installed_hash = parse_sha256(hash_result.stdout) if hash_result and hash_result.returncode == 0 else None
        report["installed_apk_path"] = installed_apk
        report["installed_sha256"] = installed_hash
        if not installed_hash:
            message = f"could not compute sha256 for installed APK {installed_apk}"
            report["errors"].append(message)
            report["checks"]["installed_hash"] = False
            print(f"FAIL installed-hash: {message}")
            if expected_sha256:
                return finalize(report, args.json, VERDICT_HASH_FAILED, 1)
        elif expected_sha256:
            if installed_hash != expected_sha256:
                message = f"installed APK sha256 {installed_hash} does not match expected {expected_sha256}"
                report["errors"].append(message)
                report["checks"]["installed_hash"] = False
                print(f"FAIL installed-hash: {message}")
                return finalize(report, args.json, VERDICT_HASH_MISMATCH, 1)
            report["checks"]["installed_hash"] = True
            print(f"PASS installed-hash: {installed_hash} matches expected")
        else:
            report["checks"]["installed_hash"] = False
            print(f"INFO installed-hash: {installed_hash} (no expected hash available for comparison)")

    force_stop_command = f"am force-stop {PACKAGE}"
    force_stop_result = shell(adb, serial, force_stop_command, timeout=30)
    report["force_stop"] = {
        "command": force_stop_command,
        "returncode": None if force_stop_result is None else force_stop_result.returncode,
    }
    if force_stop_result is None or force_stop_result.returncode != 0:
        message = "am force-stop failed; a fresh app start cannot be established"
        report["errors"].append(message)
        report["checks"]["force_stop"] = False
        print(f"FAIL start: {message}")
        return finalize(report, args.json, VERDICT_START_FAILED, 1)
    report["checks"]["force_stop"] = True

    clear_result = shell(adb, serial, "logcat -c", timeout=30)
    if clear_result is None or clear_result.returncode != 0:
        message = "logcat -c failed; crash/ANR window cannot be established"
        report["errors"].append(message)
        print(f"FAIL logcat: {message}")
        return finalize(report, args.json, VERDICT_LOGCAT_FAILED, 1)

    start_command = f"am start -W -n {PACKAGE}/{SPLASH_ACTIVITY}"
    start_at = now_utc()
    start_result = shell(adb, serial, start_command, timeout=90)
    start_stdout = start_result.stdout.strip() if start_result else ""
    report["start"] = {
        "command": start_command,
        "started_at": start_at,
        "returncode": None if start_result is None else start_result.returncode,
        "output": start_stdout,
    }
    if start_result is None or start_result.returncode != 0:
        message = f"am start failed (returncode={None if start_result is None else start_result.returncode})"
        report["errors"].append(message)
        report["checks"]["start"] = False
        print(f"FAIL start: {message}")
        return finalize(report, args.json, VERDICT_START_FAILED, 1)
    parsed_start = parse_am_start(start_stdout)
    report["start"].update(parsed_start)
    if not parsed_start["ok"]:
        message = f"am start did not report Status: ok (status={parsed_start['status']!r})"
        report["errors"].append(message)
        report["checks"]["start"] = False
        print(f"FAIL start: {message}")
        return finalize(report, args.json, VERDICT_START_FAILED, 1)
    report["checks"]["start"] = True
    print(
        f"PASS start: started_at={start_at} Status={parsed_start['status']} "
        f"activity={parsed_start['activity']} WaitTime={parsed_start['wait_time_ms']}ms "
        f"TotalTime={parsed_start['total_time_ms']}ms"
    )

    foreground = observe_foreground(
        adb,
        serial,
        observe_seconds=args.observe_seconds,
        poll_interval=args.poll_interval,
        start_timeout=args.start_timeout,
    )
    report["foreground"] = foreground

    log_result = shell(adb, serial, "logcat -d -v threadtime", timeout=90)
    crash_result = shell(adb, serial, "logcat -d -b crash -v threadtime", timeout=30)
    log_parts: list[str] = []
    if log_result is None or log_result.returncode != 0:
        message = "logcat -d failed; crash/ANR window cannot be verified"
        report["errors"].append(message)
        report["checks"]["crash_check"] = False
        print(f"FAIL crash-check: {message}")
        return finalize(report, args.json, VERDICT_CRASH_CHECK_FAILED, 1)
    log_parts.append(log_result.stdout)
    if crash_result is not None and crash_result.returncode == 0:
        log_parts.append(crash_result.stdout)
    combined_log = "\n".join(log_parts)
    if args.logcat_out:
        out = Path(args.logcat_out)
        if out.parent and not out.parent.exists():
            out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(combined_log, encoding="utf-8")
    crash_hits = find_crash_hits(combined_log, PACKAGE, foreground.get("stable_pid"))
    report["logcat"] = {
        "lines": len(combined_log.splitlines()),
        "crash_buffer_included": bool(crash_result is not None and crash_result.returncode == 0),
        "crash_hits": crash_hits,
    }
    report["checks"]["crash_check"] = not crash_hits

    if foreground.get("query_errors"):
        message = "foreground query failed: " + "; ".join(sorted(set(foreground["query_errors"])))
        report["errors"].append(message)
        report["checks"]["foreground"] = False
        print(f"FAIL foreground: {message}")
        return finalize(report, args.json, VERDICT_DEVICE_QUERY_FAILED, 1)

    if not foreground.get("first_foreground"):
        report["checks"]["foreground"] = False
        message = (
            f"{PACKAGE} never reached the foreground within {args.start_timeout:g}s of am start"
        )
        report["errors"].append(message)
        print(f"FAIL foreground: {message}")
        if crash_hits:
            print(f"FAIL crash-check: {len(crash_hits)} crash/ANR indicator(s) found: {crash_hits[:3]}")
            return finalize(report, args.json, VERDICT_CRASH_DETECTED, 1)
        return finalize(report, args.json, VERDICT_NOT_FOREGROUND, 1)

    samples = foreground.get("samples", [])
    first_sample = next(
        (sample for sample in samples if sample.get("foreground") and sample.get("pid")),
        samples[0] if samples else {},
    )
    foreground_activity = first_sample.get("activity")
    if foreground.get("foreground_lost") or foreground.get("pid_changed"):
        report["checks"]["foreground"] = False
        reasons = []
        if foreground.get("foreground_lost"):
            reasons.append("app left the foreground during observation")
        if foreground.get("pid_changed"):
            reasons.append("app process PID changed during observation")
        message = "; ".join(reasons)
        report["errors"].append(message)
        print(
            f"FAIL foreground: {message} (stable_pid={foreground.get('stable_pid')}, "
            f"samples={len(samples)})"
        )
        if crash_hits:
            print(f"FAIL crash-check: {len(crash_hits)} crash/ANR indicator(s) found: {crash_hits[:3]}")
            return finalize(report, args.json, VERDICT_CRASH_DETECTED, 1)
        return finalize(report, args.json, VERDICT_NOT_STABLE, 1)

    report["checks"]["foreground"] = True
    print(
        f"PASS foreground: activity={foreground_activity} pid={foreground.get('stable_pid')} "
        f"first_foreground={foreground.get('first_foreground_seconds')}s "
        f"observed={foreground.get('observed_seconds')}s samples={len(samples)}"
    )

    if crash_hits:
        report["checks"]["crash_check"] = False
        message = f"{len(crash_hits)} crash/ANR indicator(s) found for {PACKAGE}"
        report["errors"].append(message)
        print(f"FAIL crash-check: {message}: {crash_hits[:3]}")
        return finalize(report, args.json, VERDICT_CRASH_DETECTED, 1)
    print(
        f"PASS crash-check: no FATAL EXCEPTION/ANR for {PACKAGE} in "
        f"{foreground.get('observed_seconds')}s observation window"
    )

    if args.screenshot_dir:
        screenshots = capture_screenshots(
            adb,
            serial,
            args.screenshot_dir,
            count=args.screenshot_count,
            interval=args.screenshot_interval,
        )
        report["screenshots"] = screenshots
        report["checks"]["screenshots"] = bool(screenshots.get("ok"))
        if not screenshots.get("ok"):
            detail = "; ".join(screenshots.get("errors") or ["unknown error"])
            message = f"screenshot capture failed: {detail}"
            report["errors"].append(message)
            print(f"FAIL screenshots: {message}")
            return finalize(report, args.json, VERDICT_SCREENSHOT_FAILED, 1)
        print(
            f"PASS screenshots: {len(screenshots.get('files', []))} file(s) "
            f"in {screenshots.get('dir')}"
        )

    if args.duration_seconds > 0:
        soak = run_soak(
            adb,
            serial,
            duration_seconds=args.duration_seconds,
            poll_interval=args.poll_interval,
            metrics_interval=args.metrics_interval,
            expected_pid=foreground.get("stable_pid"),
        )
        report["soak"] = soak
        report["checks"]["soak"] = not (
            soak.get("query_errors") or soak.get("foreground_lost") or soak.get("pid_changed")
        )
        report["checks"]["soak_metrics"] = not soak.get("missing_metrics")
        report["checks"]["soak_crash"] = not soak.get("crash_hits")
        if soak.get("query_errors"):
            message = "soak query failed: " + "; ".join(sorted(set(soak["query_errors"])))
            report["errors"].append(message)
            print(f"FAIL soak: {message}")
            return finalize(report, args.json, VERDICT_DEVICE_QUERY_FAILED, 1)
        if soak.get("foreground_lost") or soak.get("pid_changed"):
            reasons = []
            if soak.get("foreground_lost"):
                reasons.append("app left the foreground during the sustained run")
            if soak.get("pid_changed"):
                reasons.append("app process PID changed during the sustained run")
            message = "; ".join(reasons)
            report["errors"].append(message)
            print(f"FAIL soak: {message}")
            return finalize(report, args.json, VERDICT_SOAK_FAILED, 1)
        if soak.get("crash_hits"):
            message = f"{len(soak['crash_hits'])} crash/ANR indicator(s) found during sustained run"
            report["errors"].append(message)
            print(f"FAIL soak-crash: {message}: {soak['crash_hits'][:3]}")
            return finalize(report, args.json, VERDICT_CRASH_DETECTED, 1)
        if soak.get("missing_metrics"):
            message = "missing measurements during sustained run: " + ", ".join(soak["missing_metrics"])
            report["errors"].append(message)
            print(f"FAIL soak-metrics: {message}")
            return finalize(report, args.json, VERDICT_METRICS_FAILED, 1)
        metrics = soak.get("metrics", {})
        print(
            f"PASS soak: planned={soak.get('planned_seconds')}s elapsed={soak.get('elapsed_seconds')}s "
            f"polls={soak.get('polls')} metrics_polls={soak.get('metrics_polls')} "
            f"fps_avg={metrics.get('fps_avg')} fps_min={metrics.get('fps_min')} "
            f"pss_kb={metrics.get('pss_kb_min')}..{metrics.get('pss_kb_max')} "
            f"thermal_status_max={metrics.get('thermal_status_max')} "
            f"battery_temp_c={metrics.get('battery_temp_c_min')}..{metrics.get('battery_temp_c_max')}"
        )

    if not expected_sha256 or not report["checks"].get("installed_hash"):
        message = (
            "installed APK hash was not compared with the published APK; "
            "pass --apk or --expected-sha256"
        )
        report["errors"].append(message)
        report["checks"]["installed_hash"] = False
        print(f"FAIL installed-hash: {message}")
        return finalize(report, args.json, VERDICT_HASH_NOT_VERIFIED, 1)

    return finalize(report, args.json, VERDICT_OK, 0)


if __name__ == "__main__":
    raise SystemExit(main())
