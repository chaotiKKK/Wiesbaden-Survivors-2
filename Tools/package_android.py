"""Build and verify a single sideloadable Unreal Android APK for LAN co-op."""

from __future__ import annotations

import argparse
import configparser
import contextlib
import hashlib
import json
import os
import re
import shutil
import subprocess
import zipfile
from pathlib import Path

import ue_cache_plan
import unreal_step
from release_build import PROJECT, RUN_UAT, find_ue_root


ABIS = {"arm64": "arm64-v8a", "x64": "x86_64"}
ARCHITECTURES = {"arm64": ("arm64",), "x64": ("x64",), "both": ("arm64", "x64")}
ANDROID_SETTINGS = "/Script/AndroidRuntimeSettings.AndroidRuntimeSettings"
RELEASE_PACKAGE = "de.wiesbadensurvivors.ws2"
QA_PACKAGE = RELEASE_PACKAGE + ".qa"
QA_DISPLAY_NAME = "Wiesbaden Survivors 2 (Test)"


def validate_android_project(project: Path, expected_package: str) -> None:
    path = project.parent / "Config/Android/AndroidEngine.ini"
    config = configparser.ConfigParser(interpolation=None, strict=False)
    with path.open(encoding="utf-8-sig") as stream:
        config.read_file(stream)
    if config.get(ANDROID_SETTINGS, "PackageName", fallback="") != expected_package:
        raise ValueError(f"Expected PackageName={expected_package} in {path}")
    if expected_package == QA_PACKAGE:
        if config.get(ANDROID_SETTINGS, "bUseExternalFilesDir", fallback="").lower() != "true":
            raise ValueError(f"Android QA requires bUseExternalFilesDir=true in {path}")
        if config.get(ANDROID_SETTINGS, "ApplicationDisplayName", fallback="") != QA_DISPLAY_NAME:
            raise ValueError(f"Expected ApplicationDisplayName={QA_DISPLAY_NAME} in {path}")


def is_jdk_21(java: Path) -> bool:
    release = java / "release"
    return (java / "bin/java.exe").is_file() and release.is_file() and bool(re.search(
        r'^JAVA_VERSION="21(?:[."]|$)', release.read_text(encoding="utf-8"), re.MULTILINE,
    ))


def find_java_home(configured: Path | None) -> Path | None:
    if configured or os.environ.get("JAVA_HOME"):
        return (configured or Path(os.environ["JAVA_HOME"])).resolve()
    java_binary = shutil.which("java.exe")
    if java_binary:
        java = Path(java_binary).resolve().parent.parent
        if is_jdk_21(java):
            return java
    adoptium = Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "Eclipse Adoptium"
    return next((path.resolve() for path in adoptium.glob("jdk-21*") if is_jdk_21(path)), None)


@contextlib.contextmanager
def android_environment(sdk: Path, ndk: Path, java: Path):
    variables = {"ANDROID_HOME": sdk, "ANDROID_SDK_ROOT": sdk, "NDKROOT": ndk, "JAVA_HOME": java}
    previous = {key: os.environ.get(key) for key in variables}
    os.environ.update({key: str(value) for key, value in variables.items()})
    try:
        yield
    finally:
        for key, value in previous.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value


def verify_apk(apk: Path, aapt: Path, signer: Path, java: Path, architecture: str, *,
               expected_package: str = RELEASE_PACKAGE) -> dict:
    abi = ABIS[architecture]
    with zipfile.ZipFile(apk) as bundle:
        names = set(bundle.namelist())
        native_library = f"lib/{abi}/libUnreal.so"
        if native_library not in names:
            raise RuntimeError(f"Missing native game library {native_library}")
        game_data = "assets/main.obb.png"
        if game_data not in names:
            raise RuntimeError("The Android package does not embed its cooked game data")
        with bundle.open(game_data) as embedded, zipfile.ZipFile(embedded) as cooked:
            if not any("/content/paks/" in entry.filename.lower()
                       and entry.filename.lower().endswith(".pak") and entry.file_size > 0
                       for entry in cooked.infolist()):
                raise RuntimeError("The embedded game data contains no cooked content package")
    signed = subprocess.run(
        [str(java / "bin/java.exe"), "-jar", str(signer), "verify", "--verbose", str(apk)],
        check=True, capture_output=True, text=True,
    )
    manifest = subprocess.run(
        [str(aapt), "dump", "badging", str(apk)], check=True, capture_output=True, text=True,
    ).stdout
    permissions = set(re.findall(r"^uses-permission: name='([^']+)'", manifest, re.MULTILINE))
    for permission in ("android.permission.INTERNET", "android.permission.CHANGE_WIFI_MULTICAST_STATE"):
        if permission not in permissions:
            raise RuntimeError(f"Missing Android LAN permission {permission}")
    package = re.search(r"^package: name='([^']+)' versionCode='([^']+)' versionName='([^']+)'",
                        manifest, re.MULTILINE)
    if not package or package[1] != expected_package or "launchable-activity:" not in manifest:
        raise RuntimeError(f"Unexpected launchable Android application identity (expected {expected_package})")
    if expected_package == QA_PACKAGE:
        xml = subprocess.run(
            [str(aapt), "dump", "xmltree", "--file", "AndroidManifest.xml", str(apk)],
            check=True, capture_output=True, text=True,
        ).stdout
        storage = re.findall(
            r'(?m)^\s*A: [^\n]*:name\([^)]*\)="com\.epicgames\.unreal\.GameActivity\.bUseExternalFilesDir"'
            r'[^\n]*\n\s*A: [^\n]*:value\([^)]*\)=(\S+)', xml,
        )
        if storage != ["true"]:
            raise RuntimeError("Android QA APK requires bUseExternalFilesDir=true in its manifest")
    with apk.open("rb") as stream:
        checksum = hashlib.file_digest(stream, "sha256").hexdigest()
    return {
        "apk": str(apk), "sha256": checksum, "bytes": apk.stat().st_size,
        "package": package[1], "version_code": package[2], "version": package[3],
        "abi": abi, "permissions": sorted(permissions),
        "embedded_game_data": True, "signature": signed.stdout.strip(),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="New directory for the APK, archive and build log")
    parser.add_argument("--project", type=Path, default=PROJECT)
    parser.add_argument("--ue-root")
    parser.add_argument("--sdk", type=Path)
    parser.add_argument("--java", type=Path)
    parser.add_argument("--architecture", choices=ARCHITECTURES, default="arm64")
    parser.add_argument("--configuration", choices=("Shipping", "Development"), default="Shipping")
    parser.add_argument("--texture-format", choices=("ETC2", "ASTC"), default="ETC2")
    parser.add_argument("--zen-cache", type=Path, help="Writable Zen cache directory on the build volume")
    parser.add_argument("--check", action="store_true", help="Inspect prerequisites without starting Unreal")
    parser.add_argument("--android-qa", action="store_true", help="Build the isolated side-by-side Android test app")
    args = parser.parse_args()

    project = args.project.resolve(strict=True)
    expected_package = QA_PACKAGE if args.android_qa else RELEASE_PACKAGE
    try:
        validate_android_project(project, expected_package)
    except (OSError, configparser.Error, ValueError) as error:
        parser.exit(1, f"Could not validate Android package configuration: {error}\n")
    ue = find_ue_root(args.ue_root, project=project)
    output = args.out.resolve()
    versions = json.loads((ue / "Engine/Config/Android/Android_SDK.json").read_text(encoding="utf-8-sig"))
    sdk = (args.sdk or Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
                           or Path(os.environ["LOCALAPPDATA"]) / "Android/Sdk")).resolve()
    java = find_java_home(args.java)
    ndk = sdk / "ndk" / versions["ndk"]
    tools = sdk / "build-tools" / versions["build-tools"]
    aapt = tools / "aapt2.exe"
    signer = tools / "lib/apksigner.jar"
    architectures = ARCHITECTURES[args.architecture]
    engine_binaries = [ue / "Engine/Binaries/Android" / f"UnrealGame-Android-Shipping-{arch}.so"
                       for arch in architectures]
    required = (
        sdk / "platforms" / versions["platforms"] / "android.jar",
        sdk / "cmake" / versions["cmake"] / "bin/cmake.exe",
        sdk / "platform-tools/adb.exe", aapt, signer,
        ndk / "toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe", *engine_binaries,
    )
    missing = [str(path) for path in required if not path.is_file()]
    if java is None or not is_jdk_21(java):
        missing.append("Set --java or JAVA_HOME to an installed JDK 21")
    cache_dir = (args.zen_cache or output.parent / "WS2-Android-Zen").resolve()
    disk = {str(path): ue_cache_plan.free_bytes(path) for path in (project.parent, output, cache_dir)}
    minimum_native_bytes = sum(binary.stat().st_size for binary in engine_binaries if binary.is_file())
    for path in (project.parent, output):
        if disk[str(path)] < minimum_native_bytes:
            missing.append(f"Insufficient disk space for Android native output on {path}")
    if disk[str(cache_dir)] < ue_cache_plan.DEFAULT_MIN_FREE_BYTES:
        missing.append(f"Zen cache needs {ue_cache_plan.format_gib(ue_cache_plan.DEFAULT_MIN_FREE_BYTES)} free on {cache_dir}")
    plan = {"engine": str(ue), "project": str(project), "sdk": str(sdk), "ndk": str(ndk), "jdk": str(java) if java else None,
            "architecture": args.architecture, "configuration": args.configuration, "texture_format": args.texture_format,
            "expected_package": expected_package,
            "free_bytes": disk, "blocking_prerequisites": missing}
    print(json.dumps(plan, ensure_ascii=False, indent=2))
    if missing or args.check:
        return int(bool(missing))

    output.mkdir(parents=True)
    cache = ue_cache_plan.plan(ue, project, cache_dir=cache_dir)
    archive = output / "archive"
    # Android deployment resolves the OBB from the project's default staging directory.
    command = [str(ue / RUN_UAT), "BuildCookRun", f"-project={project}", "-noP4",
               "-platform=Android", f"-clientarchitecture={'+'.join(architectures)}",
               f"-clientconfig={args.configuration}", f"-cookflavor={args.texture_format}",
               "-build", "-cook", "-stage", "-pak", "-package", "-archive",
               f"-archivedirectory={archive}",
               "-unattended", "-utf8output"]
    with android_environment(sdk, ndk, java), ue_cache_plan.applied(cache):
        result = unreal_step.run_step(command, output / "android-build.log")
    print(unreal_step.format_result("Android BuildCookRun", result))
    if result.status != "passed":
        return 1
    packages = [apk for apk in archive.rglob("*.apk") if not apk.name.startswith("AFS_")]
    if len(packages) != len(architectures):
        raise RuntimeError(f"Expected {len(architectures)} archived game APKs, found {len(packages)}")
    verified = []
    for arch in architectures:
        matches = packages if len(architectures) == 1 else [apk for apk in packages if apk.stem.endswith(f"-{arch}")]
        if len(matches) != 1:
            raise RuntimeError(f"Expected exactly one packaged Android executable for {arch}")
        source = matches[0]
        package = verify_apk(source, aapt, signer, java, arch, expected_package=expected_package)
        destination = output / f"WiesbadenSurvivors2-Android-{arch}.apk"
        package["apk"] = str(destination)
        verified.append((source, destination, package))
    for source, destination, _ in verified:
        source.rename(destination)
        print(f"Android package verified: {destination}")
    files = [package for _, _, package in verified]
    details = files[0] if len(files) == 1 else {"packages": files}
    (output / "android-package.json").write_text(json.dumps({**plan, **details}, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
