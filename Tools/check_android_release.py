"""Check the versioned Android APK, its receipt, sidecar and release documents."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from pathlib import Path

import package_android
import check_download_size


ROOT = Path(__file__).resolve().parent.parent
DEFAULT_DIST = ROOT / "Dist"
ARCHES = {"arm64-v8a": "arm64", "x86_64": "x64"}


def sha256_file(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def fail(message: str) -> None:
    print(f"ANDROID_ARTIFACT_FAILED: {message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dist", type=Path, default=DEFAULT_DIST)
    parser.add_argument("--version", help="Release version; defaults to the newest Android receipt")
    parser.add_argument("--require-installer", action=argparse.BooleanOptionalAction, default=None,
                        help="Require REQUEST_INSTALL_PACKAGES and the FileProvider authority; "
                             "default: on from 1.1.13, off for older releases")
    args = parser.parse_args()

    dist = args.dist.resolve()
    receipts = sorted(dist.glob("Android-*/android-package.json"),
                      key=lambda path: path.stat().st_mtime, reverse=True)
    if not receipts:
        fail(f"no Android receipt below {dist}")
    receipt_path = next((path for path in receipts
                         if path.parent.name == f"Android-{args.version}"), receipts[0])
    if args.version and receipt_path.parent.name != f"Android-{args.version}":
        fail(f"no Android receipt for version {args.version}")
    try:
        receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
        version = str(receipt["version"])
        digest = str(receipt["sha256"]).lower()
        size = int(receipt["bytes"])
        abi = str(receipt["abi"])
    except (KeyError, TypeError, ValueError, json.JSONDecodeError) as error:
        fail(f"invalid receipt {receipt_path}: {error}")
    if args.version and version != args.version:
        fail(f"receipt {receipt_path} names version {version}, expected {args.version}")
    if receipt_path.parent.name != f"Android-{version}":
        fail(f"receipt folder {receipt_path.parent} does not match version {version}")
    arch = ARCHES.get(abi)
    if arch is None:
        fail(f"unsupported ABI {abi!r} in {receipt_path}")
    if not re.fullmatch(r"[0-9]+", str(receipt.get("version_code", ""))):
        fail(f"receipt {receipt_path} has no numeric version_code")
    recorded_signer = str(receipt.get("signer_sha256") or "").strip().lower()
    if recorded_signer and recorded_signer != package_android.RELEASE_SIGNER_SHA256:
        fail(f"receipt {receipt_path} names signer {recorded_signer}, "
             f"expected {package_android.RELEASE_SIGNER_SHA256}")

    project = Path(str(receipt.get("project", "")))
    engine = Path(str(receipt.get("engine", "")))
    texture = str(receipt.get("texture_format", ""))
    package_name = str(receipt.get("package", ""))
    if not project.is_file() or not engine.is_dir() or not texture or not package_name:
        fail(f"receipt {receipt_path} does not name its project, engine, texture format and package")
    apk = dist / f"WiesbadenSurvivors2-{version}-Android-{arch}.apk"
    if not apk.is_file():
        fail(f"missing versioned APK {apk}")
    for candidate in (apk, receipt_path.parent / f"WiesbadenSurvivors2-Android-{arch}.apk"):
        if not candidate.is_file():
            fail(f"missing Android package {candidate}")
        if candidate.stat().st_size != size:
            fail(f"{candidate} is {candidate.stat().st_size} bytes, receipt says {size}")
        if sha256_file(candidate) != digest:
            fail(f"{candidate} does not match the receipt SHA-256")
    budget, warn = check_download_size.budget_for_version(version)
    download_status = check_download_size.evaluate(size, budget, warn)
    if download_status == "fail":
        fail(f"Android download {size} bytes exceeds the budget of "
             f"{budget} bytes; shrink the package or "
             f"raise the budget in Tools/check_download_size.py on purpose")
    print(f"DOWNLOAD_SIZE {'WARN' if download_status == 'warn' else 'OK'} {version} "
          f"apk_bytes={size} budget_bytes={budget}")

    sidecar = apk.with_name(apk.name + ".sha256")
    if not sidecar.is_file():
        fail(f"missing checksum sidecar {sidecar}")
    parts = sidecar.read_text(encoding="ascii").split()
    if len(parts) != 2 or parts[0].lower() != digest or parts[1].lstrip("*") != apk.name:
        fail(f"{sidecar} does not match {apk.name}")

    expected_fingerprint = package_android.android_input_fingerprint(
        project, str(receipt.get("architecture", arch)), version, str(receipt["version_code"]),
        package_name, texture, str(receipt.get("configuration", "")), engine,
        Path(str(receipt.get("sdk", ""))), Path(str(receipt.get("ndk", ""))),
        Path(str(receipt.get("jdk", ""))),
    )
    fingerprint_path = receipt_path.parent / package_android.FINGERPRINT
    if not fingerprint_path.is_file():
        fail(f"missing build fingerprint {fingerprint_path}")
    try:
        recorded_fingerprint = json.loads(fingerprint_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        fail(f"invalid build fingerprint {fingerprint_path}: {error}")
    try:
        drift = package_android.compare_fingerprints(recorded_fingerprint, expected_fingerprint,
                                                     project=project)
    except (ValueError, OSError) as error:
        fail(f"cannot compare build fingerprint {fingerprint_path}: {error}")
    if drift["runtime"]:
        changed = package_android.runtime_difference_text(drift["runtime"])
        fail(f"{fingerprint_path} does not match the current source/cook state: {changed}")
    if drift["support"]:
        keys = package_android.runtime_difference_text(drift["support"])
        print(f"TOOLING_FINGERPRINT_DRIFT {version} {keys} "
              f"recorded={str(recorded_fingerprint.get('support_sha256'))[:12]} "
              f"current={str(expected_fingerprint.get('support_sha256'))[:12]} "
              "(tools/tests/docs changed; package rebuild not required)")
    elif drift["legacy"]:
        print(f"PACKAGE_FINGERPRINT_OK {version} code_sha256={expected_fingerprint['code_sha256'][:12]} "
              "(legacy schema; package files unchanged)")
    else:
        print(f"PACKAGE_FINGERPRINT_OK {version} code_sha256={expected_fingerprint['code_sha256']} "
              f"support_sha256={expected_fingerprint['support_sha256']}")

    sdk = Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
               or Path(os.environ["LOCALAPPDATA"]) / "Android/Sdk")
    try:
        sdk_versions = json.loads((engine / "Engine/Config/Android/Android_SDK.json").read_text(
            encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read Android SDK versions from {engine}: {error}")
    tools = sdk / "build-tools" / sdk_versions["build-tools"]
    java = package_android.find_java_home(None)
    if java is None:
        fail("JDK 21 is required to verify the Android APK identity")
    staged_paks = project.parent / "Saved/StagedBuilds" / f"Android_{texture}" / "WiesbadenSurvivors2/Content/Paks"
    expected_min_sdk, expected_target_sdk = package_android.android_sdk_contract(project)
    require_installer = package_android.installer_required(version, args.require_installer)
    print(f"ANDROID_INSTALLER_GATE {'on' if require_installer else 'off'} version={version}")
    package_android.verify_apk(
        apk, tools / "aapt2.exe", tools / "lib/apksigner.jar", java, arch,
        expected_package=package_name, expected_version=version,
        expected_version_code=str(receipt["version_code"]), expected_min_sdk=expected_min_sdk,
        expected_target_sdk=expected_target_sdk, staged_paks=staged_paks, require_v2=True,
        require_installer=require_installer,
        expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256,
    )

    documents = [ROOT / "README.md", ROOT / "HANDOFF.md", ROOT / f"Docs/Release-{version}.md"]
    formatted_size = f"{size:,}".replace(",", ".")
    for document in documents:
        if not document.is_file():
            fail(f"missing release document {document}")
        text = document.read_text(encoding="utf-8")
        if digest.upper() not in text.upper():
            fail(f"{document} does not name the Android SHA-256")
        if document.name.startswith("Release-"):
            if formatted_size not in text:
                fail(f"{document} does not name the Android byte size {formatted_size}")
            row = re.search(
                rf"`{re.escape(apk.name)}`\s*\|\s*{re.escape(formatted_size)}\s*\|\s*`([0-9A-Fa-f]{{64}})`",
                text,
            )
            if row is None or row.group(1).lower() != digest:
                fail(f"{document} has no matching Android artifact table row for {apk.name}")
            for needle in (f"Versionscode {receipt['version_code']}", package_name,
                           f"minSdk {expected_min_sdk}", f"targetSdk {expected_target_sdk}"):
                if needle not in text:
                    fail(f"{document} does not state {needle}")

    print(f"ANDROID_ARTIFACT_OK {version} {abi} {size} {digest.upper()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
