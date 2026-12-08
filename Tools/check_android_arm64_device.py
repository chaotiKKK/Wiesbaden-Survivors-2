"""Read-only check for an Android ARM64 acceptance target.

An x86_64 emulator can list ``arm64-v8a`` in its ABI list because the system
image translates ARM64 through the NDK native bridge.  That is a smoke test,
not an ARM64 acceptance run: the packaged ``lib/arm64-v8a/libUnreal.so`` never
executes on an ARM64 CPU.  This check separates six cases:

* ``hardware-arm64``   - physical ARM64 device (the only full acceptance target)
* ``emulator-arm64``   - genuine ARM64 system image on an ARM64 host
* ``translated``       - x86/x86_64 CPU with ARM64 translation (smoke only)
* ``not-arm64``        - device without ``arm64-v8a`` in its ABI list
* ``too-old``          - ARM64 device below the app's minSdk
* ``unusable``         - unauthorized, offline or unreadable device

It changes nothing: no install, no build, no APK modification.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ABI = "arm64-v8a"
TRANSLATORS = ("libndk_translation.so", "libhoudini.so", "libberberis.so")
PROP = re.compile(r"^\[([^\]]+)\]: \[(.*)\]$")


def fail(message: str) -> None:
    print(f"ANDROID_ARM64_DEVICE_FAILED: {message}", file=sys.stderr)
    raise SystemExit(1)


def sdk_roots() -> list[Path]:
    roots = []
    for key in ("ANDROID_HOME", "ANDROID_SDK_ROOT"):
        value = os.environ.get(key)
        if value:
            roots.append(Path(value))
    if os.environ.get("LOCALAPPDATA"):
        roots.append(Path(os.environ["LOCALAPPDATA"]) / "Android/Sdk")
    return roots


def find_adb(explicit: Path | None) -> Path:
    if explicit:
        if not explicit.is_file():
            fail(f"adb not found at {explicit}")
        return explicit
    for root in sdk_roots():
        for name in ("adb.exe", "adb"):
            candidate = root / "platform-tools" / name
            if candidate.is_file():
                return candidate
    found = shutil.which("adb")
    if found:
        return Path(found)
    fail("adb not found; pass --adb or set ANDROID_HOME/ANDROID_SDK_ROOT")


def find_aapt2(explicit: Path | None) -> Path | None:
    if explicit:
        return explicit if explicit.is_file() else None
    versions = []
    for root in sdk_roots():
        build_tools = root / "build-tools"
        if not build_tools.is_dir():
            continue
        for entry in build_tools.iterdir():
            tool = entry / "aapt2.exe"
            if not tool.is_file():
                tool = entry / "aapt2"
            if tool.is_file():
                versions.append((tuple(int(part) for part in re.findall(r"\d+", entry.name)), tool))
    return max(versions)[1] if versions else None


def run(command: list[str], timeout: int = 30) -> subprocess.CompletedProcess[str] | None:
    try:
        return subprocess.run(command, capture_output=True, text=True, timeout=timeout,
                              encoding="utf-8", errors="replace")
    except (OSError, subprocess.SubprocessError):
        return None


def list_devices(adb: Path) -> list[dict[str, str]]:
    result = run([str(adb), "devices", "-l"], timeout=30)
    if result is None or result.returncode != 0:
        detail = (result.stderr or "").strip() if result else "adb did not start"
        fail(f"adb devices failed: {detail or 'unknown error'}")
    devices = []
    for line in result.stdout.splitlines():
        line = line.strip()
        if not line or line.startswith("List of devices") or line.startswith("*"):
            continue
        fields = line.split()
        if len(fields) < 2:
            continue
        devices.append({"serial": fields[0], "state": fields[1]})
    return devices


def read_props(adb: Path, serial: str) -> dict[str, str]:
    result = run([str(adb), "-s", serial, "shell", "getprop"], timeout=30)
    if result is None or result.returncode != 0:
        return {}
    props: dict[str, str] = {}
    for line in result.stdout.splitlines():
        match = PROP.match(line.strip())
        if match:
            props[match.group(1)] = match.group(2).strip()
    return props


def classify(device: dict[str, str], props: dict[str, str], min_sdk: int) -> dict[str, object]:
    serial = device["serial"]
    abi = props.get("ro.product.cpu.abi", "")
    abilist = [part.strip() for part in props.get("ro.product.cpu.abilist", "").split(",") if part.strip()]
    bridge = props.get("ro.dalvik.vm.native.bridge", "")
    isa64 = props.get("ro.dalvik.vm.isa.arm64", "")
    # Some real devices spell the ISA as "arm64-v8a"; only x86 labels prove translation.
    translated_isa = isa64.lower() in ("x86", "x86_64")
    qemu = props.get("ro.kernel.qemu", "")
    emulator = qemu == "1" or serial.startswith("emulator-")
    try:
        sdk = int(props.get("ro.build.version.sdk", "0") or 0)
    except ValueError:
        sdk = 0
    entry: dict[str, object] = {
        "serial": serial,
        "state": device["state"],
        "model": props.get("ro.product.model", ""),
        "release": props.get("ro.build.version.release", ""),
        "sdk": sdk,
        "avd": props.get("ro.boot.qemu.avd_name", ""),
        "abi": abi,
        "abilist": abilist,
        "native_bridge": bridge,
        "isa_arm64": isa64,
        "emulator": emulator,
    }
    if device["state"] != "device":
        entry.update(kind="unusable", reason=f"adb state is {device['state']}")
    elif not props:
        entry.update(kind="unusable", reason="getprop returned no properties")
    elif ABI not in abilist:
        entry.update(kind="not-arm64", reason=f"device ABI list has no {ABI}")
    elif bridge in TRANSLATORS or translated_isa:
        entry.update(kind="translated",
                     reason=f"ARM64 runs through the native bridge {bridge or 'unknown'} "
                            f"(ro.dalvik.vm.isa.arm64={isa64 or 'unset'})")
    elif sdk < min_sdk:
        entry.update(kind="too-old", reason=f"API {sdk} is below minSdk {min_sdk}")
    elif emulator:
        entry.update(kind="emulator-arm64", reason="genuine ARM64 system image on an ARM64 host")
    else:
        entry.update(kind="hardware-arm64", reason="physical ARM64 device")
    return entry


def apk_identity(path: Path, aapt2: Path | None) -> dict[str, object]:
    if not path.is_file():
        return {"path": str(path), "ok": False, "error": "file not found"}
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    identity: dict[str, object] = {
        "path": str(path),
        "bytes": path.stat().st_size,
        "sha256": digest.hexdigest(),
        "aapt2": str(aapt2) if aapt2 else "",
        "ok": True,
    }
    if aapt2 is None:
        identity["ok"] = False
        identity["error_kind"] = "tool"
        identity["error"] = "aapt2 not found; pass --aapt2"
        return identity
    result = run([str(aapt2), "dump", "badging", str(path)], timeout=120)
    if result is None or result.returncode != 0:
        identity["ok"] = False
        identity["error_kind"] = "apk"
        identity["error"] = (result.stderr or "aapt2 failed").strip() if result else "aapt2 did not start"
        return identity
    package = re.search(r"package: name='([^']+)' versionCode='([^']*)' versionName='([^']*)'", result.stdout)
    native = re.search(r"native-code: (.*)", result.stdout)
    sdk = re.search(r"(?:minSdkVersion|sdkVersion):'(\d+)'", result.stdout)
    target = re.search(r"targetSdkVersion:'(\d+)'", result.stdout)
    if package:
        identity.update(package=package.group(1), version_code=package.group(2),
                        version_name=package.group(3))
    if sdk:
        identity["min_sdk"] = int(sdk.group(1))
    if target:
        identity["target_sdk"] = int(target.group(1))
    if native:
        identity["native_code"] = re.findall(r"'([^']+)'", native.group(1))
    else:
        identity["native_code"] = []
    if ABI not in identity["native_code"]:
        identity["ok"] = False
        identity["error_kind"] = "apk"
        identity["error"] = f"APK carries no {ABI} native code"
    return identity


def main() -> int:
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="Exit codes: 0 = ARM64 hardware or genuine ARM64 emulator, "
               "1 = blocked or failed APK identity. --apk none skips the APK check.")
    parser.add_argument("--adb", type=Path, help="Path to adb.exe (default: Android SDK)")
    parser.add_argument("--aapt2", type=Path, help="Path to aapt2.exe for the optional APK check")
    parser.add_argument("--apk", type=Path, help="APK to identify read-only; pass 'none' to skip")
    parser.add_argument("--min-sdk", type=int, default=26, help="Required Android API level (default 26)")
    parser.add_argument("--json", type=Path, help="Write the report here")
    args = parser.parse_args()

    adb = find_adb(args.adb)
    devices = list_devices(adb)
    report: dict[str, object] = {
        "adb": str(adb),
        "min_sdk": args.min_sdk,
        "devices": [],
    }
    print(f"ANDROID_ARM64_DEVICE_CHECK adb={adb}")

    for device in devices:
        entry = classify(device, read_props(adb, device["serial"]), args.min_sdk)
        report["devices"].append(entry)
        if entry["kind"] == "unusable":
            print(f"FAIL {entry['serial']}: {entry['reason']}")
            continue
        label = "PASS" if entry["kind"] in ("hardware-arm64", "emulator-arm64") else "INFO"
        detail = (f"model={entry['model'] or '?'} api={entry['sdk']} abi={entry['abi']} "
                  f"abi-list={','.join(entry['abilist']) or '?'} bridge={entry['native_bridge'] or '-'}")
        print(f"{label} {entry['serial']}: {entry['kind']} ({detail})")
        if entry["kind"] != "hardware-arm64":
            print(f"INFO {entry['serial']}: {entry['reason']}")

    apk_ok = True
    if args.apk and str(args.apk).lower() != "none":
        identity = apk_identity(args.apk, find_aapt2(args.aapt2))
        report["apk"] = identity
        apk_ok = bool(identity.get("ok"))
        if identity.get("ok"):
            print(f"PASS apk: {identity['package']} {identity['version_name']} "
                  f"({identity['version_code']}) minSdk={identity.get('min_sdk', '?')} "
                  f"targetSdk={identity.get('target_sdk', '?')} "
                  f"native={','.join(identity['native_code'])} {identity['bytes']} bytes "
                  f"sha256={str(identity['sha256']).upper()}")
        else:
            kind = "cannot verify APK" if identity.get("error_kind") == "tool" else "APK failed"
            print(f"FAIL apk: {kind}: {identity.get('error')} ({identity.get('path')})")

    hardware = [d for d in report["devices"] if d["kind"] == "hardware-arm64"]
    arm_emulators = [d for d in report["devices"] if d["kind"] == "emulator-arm64"]
    smoke = [d["serial"] for d in report["devices"] if d["kind"] == "translated"]
    report["smoke_only"] = smoke

    if not apk_ok:
        report["verdict"] = "ANDROID_ARM64_ACCEPTANCE_APK_FAILED"
        print("FAIL apk target: the APK identity check failed; do not run acceptance with this file")
        code = 1
    elif hardware:
        report["verdict"] = "ANDROID_ARM64_ACCEPTANCE_OK"
        print("PASS target: physical ARM64 device attached: " + ", ".join(d["serial"] for d in hardware))
        code = 0
    elif arm_emulators:
        report["verdict"] = "ANDROID_ARM64_ACCEPTANCE_EMULATOR_ONLY"
        print("PARTIAL target: only a genuine ARM64 emulator is attached: "
              + ", ".join(d["serial"] for d in arm_emulators))
        print("PARTIAL limits: virtual GPU and no thermal or driver evidence; LAN needs real devices.")
        code = 0
    else:
        report["verdict"] = "ANDROID_ARM64_ACCEPTANCE_BLOCKED"
        print("FAIL target: no physical ARM64 device and no genuine ARM64 emulator attached")
        if smoke:
            print("INFO smoke only (NDK translation, not an ARM64 acceptance run): " + ", ".join(smoke))
        else:
            print("INFO smoke only: no usable emulator either")
        print("INFO next: connect an ARM64 phone with USB debugging and rerun this check")
        code = 1

    report["exit_code"] = code
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(f"INFO report: {args.json}")

    print(report["verdict"])
    return code


if __name__ == "__main__":
    raise SystemExit(main())
