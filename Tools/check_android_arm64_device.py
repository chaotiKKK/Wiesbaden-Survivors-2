#!/usr/bin/env python3
"""Android ARM64 acceptance check for the published 1.1.48 APK.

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
DEFAULT_VERSION = "1.1.48"
DEFAULT_VERSION_CODE = "65"
DEFAULT_APK = Path("Dist") / f"WiesbadenSurvivors2-{DEFAULT_VERSION}-Android-arm64.apk"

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
    return {
        "version_name": version.group(1).strip() if version else None,
        "version_code": code.group(1) if code else None,
        "primary_cpu_abi": abi.group(1).strip() if abi else None,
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

    direct_patterns = (
        re.compile(rf"\bANR in\s+{re.escape(package)}\b"),
        re.compile(rf"\bProcess:\s*{re.escape(package)}\b"),
        re.compile(rf"Force finishing activity .*{re.escape(package)}"),
        re.compile(rf"{re.escape(package)}.*\b(?:has died|died|crash(?:ed)?)\b", re.I),
        re.compile(rf"\bFATAL EXCEPTION\b.*{re.escape(package)}"),
    )
    for index, line in enumerate(lines):
        if any(pattern.search(line) for pattern in direct_patterns):
            add(line)
            continue
        if (
            "FATAL EXCEPTION" in line
            or "ANR in" in line
            or "Process: " in line
            or "Force finishing activity" in line
        ):
            start = max(0, index - 8)
            end = min(len(lines), index + 25)
            block = "\n".join(lines[start:end])
            if package in block or (pid and f"PID: {pid}" in block):
                add(line)
    return hits[:25]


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
        fg_result = shell(adb, serial, "dumpsys activity activities", timeout=30)
        pid_result = shell(adb, serial, f"pidof {PACKAGE}", timeout=15)
        error = None
        activity = None
        pid = None
        if fg_result is None or fg_result.returncode != 0:
            error = "dumpsys activity activities failed"
        else:
            activity = parse_foreground(fg_result.stdout)
        if pid_result is None:
            error = error or "pidof command failed"
        elif pid_result.returncode not in (0, 1):
            error = error or "pidof command failed"
        elif pid_result.returncode == 0:
            pid = parse_pid(pid_result.stdout)
        if error:
            query_errors.append(error)
        return {
            "at_seconds": round(time.monotonic() - started, 2),
            "activity": activity,
            "foreground": bool(activity and activity.startswith(PACKAGE + "/")),
            "pid": pid,
            "error": error,
        }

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
            "installed APK sha256, real cold app start, foreground stability and crash/ANR window. "
            "Stops the app first (am force-stop) before clearing logcat and starting it again."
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
