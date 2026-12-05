"""Build or verify a Windows x64 and Android ARM64 test package pair."""

from __future__ import annotations

import argparse
import configparser
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

import package_android
import package_windows_release as windows
from release_build import BUILD_VERSION, PROJECT, find_ue_root


ROOT = PROJECT.parent
GAME_SETTINGS = "/Script/EngineSettings.GeneralProjectSettings"
ANDROID_SETTINGS = package_android.ANDROID_SETTINGS
WINDOWS_PAK_FOLDER = "Windows/WiesbadenSurvivors2/Content/Paks/"
RUNTIME_ROOT = "WiesbadenSurvivors2"


def ini_value(path: Path, section: str, key: str) -> str:
    ini = configparser.ConfigParser(interpolation=None, strict=False)
    with path.open(encoding="utf-8-sig") as stream:
        ini.read_file(stream)
    return ini[section][key]


def version_contract(root: Path) -> tuple[str, str]:
    windows_version = ini_value(root / "Config/DefaultGame.ini", GAME_SETTINGS, "ProjectVersion")
    android = root / "Config/Android/AndroidEngine.ini"
    android_version = ini_value(android, ANDROID_SETTINGS, "VersionDisplayName")
    android_code = ini_value(android, ANDROID_SETTINGS, "StoreVersion")
    if (re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", windows_version) is None
            or windows_version != android_version or not android_code.isdecimal() or int(android_code) < 1):
        raise ValueError(f"Inconsistent test versions: Windows {windows_version}, Android {android_version} ({android_code}).")
    return windows_version, android_code


def input_snapshot(root: Path) -> dict[str, str]:
    files = [root / PROJECT.name]
    for folder in ("Config", "Source", "Content", "Packaging/Runtime", "Plugins", "Tools"):
        files.extend(path for path in (root / folder).rglob("*") if path.is_file()
                     and not {"Binaries", "Intermediate", "Saved", "__pycache__"}.intersection(path.relative_to(root).parts))
    return {path.relative_to(root).as_posix(): windows.sha256_file(path) for path in sorted(files)}


def run_tool(name: str, args: list[str]) -> None:
    subprocess.run([sys.executable, "-B", str(ROOT / "Tools" / name), *args], cwd=ROOT, check=True)


def build_packages(out: Path, engine: Path, version: str, cache_root: Path, *,
                   android_qa: bool = False) -> tuple[Path, Path]:
    before = input_snapshot(ROOT)
    android_out = out / "Android"
    android_args = ["--ue-root", str(engine), "--out", str(android_out), "--zen-cache", str(cache_root / "Android")]
    if android_qa:
        android_args.append("--android-qa")
    run_tool("package_android.py", ["--check", *android_args])
    run_tool("package_android.py", android_args)

    dist = out / "WindowsStage"
    run_tool("release_build.py", ["--ue-root", str(engine), "--version", version, "--dist", str(dist),
                                 "--step", "buildcookrun", "--zen-cache-dir", str(cache_root / "Windows")])
    after = input_snapshot(ROOT)
    if after != before:
        raise RuntimeError("The package inputs changed during the Windows and Android builds.")
    (out / "package-inputs.json").write_text(json.dumps(after, indent=2) + "\n", encoding="utf-8")

    stage = dist / f"Release-{version}"
    windows.sync_runtime_helpers(stage)
    runtime, _, _ = windows.split_payload(stage)
    archive = out / f"WiesbadenSurvivors2-{version}-Windows-x64.zip"
    windows.write_archive(archive, stage, runtime, windows.RUNTIME_MANIFEST, windows.manifest_text(stage, runtime))
    return archive, android_out / "WiesbadenSurvivors2-Android-arm64.apk"


def single_file(entries: list[str], prefix: str, suffix: str) -> str:
    candidates = [name for name in entries if name.startswith(prefix) and name.endswith(suffix)]
    if len(candidates) != 1:
        raise RuntimeError(f"Expected one {suffix} under {prefix}, found {len(candidates)}.")
    return candidates[0]


def verify_android(apk: Path, engine: Path, version: str, android_code: str, *,
                   expected_package: str = package_android.RELEASE_PACKAGE) -> dict:
    versions = json.loads((engine / "Engine/Config/Android/Android_SDK.json").read_text(encoding="utf-8-sig"))
    sdk = Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
               or Path(os.environ["LOCALAPPDATA"]) / "Android/Sdk")
    tools = sdk / "build-tools" / versions["build-tools"]
    java = package_android.find_java_home(None)
    if java is None or not package_android.is_jdk_21(java):
        raise RuntimeError("A JDK 21 is required to verify the Android APK signature.")
    result = package_android.verify_apk(apk, tools / "aapt2.exe", tools / "lib/apksigner.jar", java, "arm64",
                                        expected_package=expected_package)
    if result["version"] != version or result["version_code"] != android_code:
        raise RuntimeError(f"The Android APK reports {result['version']} ({result['version_code']}), "
                           f"expected {version} ({android_code}).")
    return result


def read_cooked_files(engine: Path, pak: Path, out: Path, filter_path: str) -> None:
    pak_tool = engine / "Engine/Binaries/Win64/UnrealPak.exe"
    out.mkdir()
    with out.with_suffix(".log").open("wb") as stream:
        subprocess.run([str(pak_tool), str(pak), "-Extract", str(out), f"-Filter={filter_path}"],
                       stdin=subprocess.DEVNULL, stdout=stream, stderr=subprocess.STDOUT,
                       creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0), check=True, timeout=120)


def data_files(folder: Path) -> dict[str, str]:
    if not (folder / "arenas.json").is_file() or not (folder / "weapons.json").is_file():
        raise FileNotFoundError(f"Expected the WiesbadenSurvivors2 game data in {folder}.")
    return {path.relative_to(folder).as_posix(): windows.sha256_file(path)
            for path in sorted(folder.rglob("*")) if path.is_file()}


def cooked_data(engine: Path, pak: Path, out: Path) -> dict[str, str]:
    read_cooked_files(engine, pak, out, "*WiesbadenSurvivors2/Content/Data/*")
    return data_files(out / "WiesbadenSurvivors2/Content/Data")


def assert_same_data(kind: str, expected: dict[str, str], actual: dict[str, str]) -> None:
    different = sorted(name for name in expected.keys() | actual.keys() if expected.get(name) != actual.get(name))
    if different:
        raise RuntimeError(f"{kind} game data differs from this project: {', '.join(different)}")


def verify_pair(archive: Path, apk: Path, engine: Path, version: str, code: str, out: Path, *,
                expected_package: str = package_android.RELEASE_PACKAGE) -> dict:
    with zipfile.ZipFile(archive) as windows_zip:
        entries = windows.read_manifest(windows_zip, windows.RUNTIME_MANIFEST)
    launched_exe = "Windows/WiesbadenSurvivors2/Binaries/Win64/WiesbadenSurvivors2-Win64-Shipping.exe"
    required = {launched_exe, "Windows/WiesbadenSurvivors2.exe", *windows.RUNTIME_HELPERS}
    if not required <= entries.keys():
        raise RuntimeError(f"Windows runtime is missing files: {', '.join(sorted(required - entries.keys()))}.")
    count, _, size = windows.verify_archive(archive, ROOT, sorted(entries), windows.RUNTIME_MANIFEST)
    android = verify_android(apk, engine, version, code, expected_package=expected_package)
    expected = data_files(ROOT / "Content/Data")
    with tempfile.TemporaryDirectory(prefix="ws2-paired-data-", dir=out) as temporary:
        temp = Path(temporary)
        windows_pak = temp / "windows.pak"
        android_pak = temp / "android.pak"
        with zipfile.ZipFile(archive) as bundle:
            prefix = f"{RUNTIME_ROOT}/{WINDOWS_PAK_FOLDER}"
            path = single_file(bundle.namelist(), prefix, ".pak")
            with bundle.open(path) as source, windows_pak.open("wb") as target:
                shutil.copyfileobj(source, target, 1024 * 1024)
        with zipfile.ZipFile(apk) as bundle, bundle.open("assets/main.obb.png") as obb:
            with zipfile.ZipFile(obb) as cooked:
                candidates = [name for name in cooked.namelist() if "/content/paks/" in name.lower()]
                path = single_file(candidates, "", ".pak")
                with cooked.open(path) as source, android_pak.open("wb") as target:
                    shutil.copyfileobj(source, target, 1024 * 1024)
        assert_same_data("Windows", expected, cooked_data(engine, windows_pak, temp / "windows-data"))
        assert_same_data("Android", expected, cooked_data(engine, android_pak, temp / "android-data"))
        config = temp / "windows-config"
        read_cooked_files(engine, windows_pak, config, "*WiesbadenSurvivors2/Config/DefaultGame.ini")
        cooked_ini = config / "WiesbadenSurvivors2/Config/DefaultGame.ini"
        if ini_value(cooked_ini, GAME_SETTINGS, "ProjectVersion") != version:
            raise RuntimeError(f"The Windows package must report project version {version}.")

    return {
        "version": version,
        "verification_engine": json.loads((engine / BUILD_VERSION).read_text(encoding="utf-8-sig")),
        "windows": {"archive": str(archive), "sha256": windows.sha256_file(archive), "bytes": size,
                    "files": count, "shipping_binary_sha256": entries[launched_exe]},
        "android": android,
        "shared_game_data_sha256": expected,
        "runtime_lan_verified": False,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="New directory for packages or verification evidence")
    parser.add_argument("--ue-root", help="Engine installation for this project's EngineAssociation")
    parser.add_argument("--zen-cache-dir", type=Path, help="Parent of the platform-specific Zen cache folders")
    parser.add_argument("--check", action="store_true", help="Check project, engine and Android tooling without building")
    parser.add_argument("--android-qa", action="store_true", help="Build or verify the isolated side-by-side Android test app")
    parser.add_argument("--verify-windows-zip", type=Path, help="Existing Windows ZIP to verify")
    parser.add_argument("--verify-android-apk", type=Path, help="Existing Android APK to verify")
    args = parser.parse_args()
    if bool(args.verify_windows_zip) != bool(args.verify_android_apk) or (args.check and args.verify_windows_zip):
        parser.error("Pass both existing packages for verification, or use --check before building.")
    try:
        expected_package = package_android.QA_PACKAGE if args.android_qa else package_android.RELEASE_PACKAGE
        package_android.validate_android_project(PROJECT, expected_package)
        version, code = version_contract(ROOT)
        engine = find_ue_root(args.ue_root)
        out = args.out.resolve()
        cache_root = (args.zen_cache_dir or out.parent / "WS2-LAN-Zen").resolve()
        if out.exists():
            raise FileExistsError(out)
        if args.check:
            android_args = ["--check", "--ue-root", str(engine), "--out", str(out / "Android"),
                            "--zen-cache", str(cache_root / "Android")]
            if args.android_qa:
                android_args.append("--android-qa")
            run_tool("package_android.py", android_args)
            print(f"LAN_PAIR_PREFLIGHT_OK {version}")
            return 0
        out.mkdir(parents=True)
        windows.RELEASE_NAME = RUNTIME_ROOT
        if args.verify_windows_zip:
            archive, apk = args.verify_windows_zip.resolve(strict=True), args.verify_android_apk.resolve(strict=True)
        else:
            archive, apk = build_packages(out, engine, version, cache_root, android_qa=args.android_qa)
        receipt = verify_pair(archive, apk, engine, version, code, out, expected_package=expected_package)
        if not args.verify_windows_zip:
            for file, kind in ((archive, "windows"), (apk, "android")):
                file.with_name(file.name + ".sha256").write_text(
                    f"{receipt[kind]['sha256']} *{file.name}\n", encoding="ascii", newline="\n")
        evidence = out / "paired-package-verification.json"
        evidence.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        print(f"LAN_PAIR_VERIFIED {version} data={len(receipt['shared_game_data_sha256'])}: {evidence}")
        return 0
    except (OSError, ValueError, KeyError, configparser.Error, RuntimeError,
            subprocess.SubprocessError, zipfile.BadZipFile) as error:
        parser.exit(1, f"Could not verify the LAN test package pair: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
