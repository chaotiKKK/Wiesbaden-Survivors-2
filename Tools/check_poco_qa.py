"""Read-only QA-pair receipt and installed-package preservation sub-check.

This is NOT the full Android ARM64 acceptance gate. It verifies a Windows/
Android-QA receipt, the QA package version code and the installed APK hashes of
the stable and QA packages. It does not verify the stable app's installed
versionName/versionCode, start it, observe its foreground activity or check
logcat for crashes/ANRs. Use ``Tools/check_android_arm64_device.py`` for the
full physical ARM64 acceptance run.
"""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

from package_android import QA_PACKAGE, RELEASE_PACKAGE


SHA256 = re.compile(r"[0-9a-f]{64}")
INSTALLED_APK = re.compile(r"/data/app/(?:[A-Za-z0-9_.~+=-]+/)+base\.apk")


def verify_artifacts(receipt: Path, version: str, version_code: str) -> dict:
    report = json.loads(receipt.read_text(encoding="utf-8-sig"))
    android = report["android"]
    engine = report["verification_engine"]
    if report["version"] != version or android["version"] != version:
        raise RuntimeError(f"Expected a {version} Windows/Android pair")
    if android["package"] != QA_PACKAGE or str(android["version_code"]) != version_code:
        raise RuntimeError(f"Expected Android package {QA_PACKAGE} with version code {version_code}")
    if (engine["MajorVersion"], engine["MinorVersion"]) != (5, 9):
        raise RuntimeError("Expected an Unreal Engine 5.9 package verification receipt")

    evidence = {"version": version, "version_code": version_code, "package": QA_PACKAGE, "engine": engine}
    for key, path_field in (("windows", "archive"), ("android", "apk")):
        artifact = report[key]
        path = (receipt.parent / artifact[path_field]).resolve(strict=True)
        with path.open("rb") as contents:
            digest = hashlib.file_digest(contents, "sha256").hexdigest()
        if digest != artifact["sha256"].lower():
            raise RuntimeError(f"{key} SHA-256 differs from the verified pair receipt: {path}")
        evidence[key] = {"path": str(path), "sha256": digest}
    return evidence


def package_hash(adb: Path, serial: str, package: str) -> str | None:
    prefix = [str(adb), "-s", serial, "shell"]
    result = subprocess.run([*prefix, "pm", "path", package], capture_output=True, text=True, timeout=30)
    lines = result.stdout.splitlines()
    if not lines and not result.stderr.strip() and result.returncode in (0, 1):
        return None
    if result.returncode != 0 or len(lines) != 1 or not lines[0].startswith("package:"):
        raise RuntimeError(f"Could not resolve a single installed APK for {package}")
    apk = lines[0].removeprefix("package:").strip()
    if not INSTALLED_APK.fullmatch(apk):
        raise RuntimeError(f"Unexpected installed APK path for {package}")
    result = subprocess.run([*prefix, "sha256sum", apk], check=True, capture_output=True, text=True, timeout=60)
    fields = result.stdout.lower().split()
    if not fields or not SHA256.fullmatch(fields[0]):
        raise RuntimeError(f"Could not read the installed APK SHA-256 for {package}")
    return fields[0]


def check_installation(adb: Path, serial: str, stable_sha: str, qa_sha: str, candidate_state: str) -> dict:
    stable = package_hash(adb, serial, RELEASE_PACKAGE)
    if stable != stable_sha:
        raise RuntimeError("Installed stable APK does not match the provided stable SHA-256")
    candidate = package_hash(adb, serial, QA_PACKAGE)
    expected = qa_sha if candidate_state == "present" else None
    if candidate != expected:
        raise RuntimeError(f"Installed QA APK does not satisfy expected state: {candidate_state}")
    return {"serial": serial, "stable_sha256": stable, "qa_sha256": candidate}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--receipt", type=Path, required=True)
    parser.add_argument("--version", default="0.5.3")
    parser.add_argument("--version-code", default="11")
    parser.add_argument("--adb", type=Path, help="Optional path to adb.exe for read-only installed APK checks")
    parser.add_argument("--serial", help="Exact Android device selector for the installed APK check")
    parser.add_argument("--stable-sha256", help="Known SHA-256 of the stable APK to preserve")
    parser.add_argument("--candidate-state", choices=("absent", "present"))
    args = parser.parse_args()
    phone_args = (args.adb, args.serial, args.stable_sha256, args.candidate_state)
    if any(phone_args) and not all(phone_args):
        parser.error("The optional device check requires --adb, --serial, --stable-sha256 and --candidate-state")
    if args.stable_sha256 and not SHA256.fullmatch(args.stable_sha256.lower()):
        parser.error("--stable-sha256 must have 64 hexadecimal digits")
    try:
        evidence = verify_artifacts(args.receipt, args.version, args.version_code)
        if args.adb:
            evidence["device"] = check_installation(args.adb, args.serial, args.stable_sha256.lower(),
                                                    evidence["android"]["sha256"], args.candidate_state)
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(1, f"QA preflight failed: {error}\n")
    print(json.dumps(evidence, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
