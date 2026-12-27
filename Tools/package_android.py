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
GAME_SETTINGS = "/Script/EngineSettings.GeneralProjectSettings"
RELEASE_PACKAGE = "de.wiesbadensurvivors.ws2"
QA_PACKAGE = RELEASE_PACKAGE + ".qa"
# Every published APK is signed with the debug certificate in
# %USERPROFILE%/.android/debug.keystore (CN=Android Debug). Android installs an
# update only over an app with the same signer, so a different keystore would
# pass the v2 check but break every in-app update and `adb install -r`.
# The release gates pin the certificate and fail closed on a mismatch.
RELEASE_SIGNER_SHA256 = "34ee8756d4504618438c34fdf9b5c16025b5abaf763abd5005a8859f9f91a1c9"
QA_DISPLAY_NAME = "Wiesbaden Survivors 2 (Test)"
FINGERPRINT = "android-build-fingerprint.json"
# Schema 2 splits the build fingerprint into two checksums:
#   code_sha256      runtime/package inputs only (Config except tooling-only
#                    files, Source, Plugins, the .uproject, Content, binary)
#   support_sha256   tools, tests, docs, CI workflows and tooling-only Config
#                    files; a drift here never requires a package rebuild
FINGERPRINT_SCHEMA = 2
# Test/tool-only Config files never enter the cooked APK, the Shipping binary
# or the staged Windows package.  Changing one of these files changes only the
# support fingerprint.
TOOLING_CONFIG_FILES = (
    "Config/WS2MarkerPalettePolicy.json",
    "Config/WS2DocFactsPolicy.json",
)
SUPPORT_ROOTS = (
    ("Tools", (".py", ".ps1", ".cmd", ".md")),
    ("Docs", (".md",)),
    (".github", (".yml", ".yaml")),
)
SUPPORT_FILES = ("README.md", "AGENTS.md", "HANDOFF.md")
VERSION_PATTERN = re.compile(r"[0-9]+\.[0-9]+\.[0-9]+(?:[-+][0-9A-Za-z.-]+)?")
# The in-game APK installer ships with the release after 1.1.12. Older
# artifacts stay verifiable without the provider and install permission.
INSTALLER_MIN_VERSION = (1, 1, 13)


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


def android_version_contract(project: Path) -> tuple[str, str]:
    """Return the project version and Android store code, requiring them to agree."""
    android = configparser.ConfigParser(interpolation=None, strict=False)
    with (project.parent / "Config/Android/AndroidEngine.ini").open(encoding="utf-8-sig") as stream:
        android.read_file(stream)
    game = configparser.ConfigParser(interpolation=None, strict=False)
    with (project.parent / "Config/DefaultGame.ini").open(encoding="utf-8-sig") as stream:
        game.read_file(stream)
    version = game.get(GAME_SETTINGS, "ProjectVersion", fallback="").strip()
    display = android.get(ANDROID_SETTINGS, "VersionDisplayName", fallback="").strip()
    code = android.get(ANDROID_SETTINGS, "StoreVersion", fallback="").strip()
    if (VERSION_PATTERN.fullmatch(version) is None or version != display
            or not code.isdecimal() or int(code) < 1):
        raise ValueError(
            f"Inconsistent Android version: project {version!r}, display {display!r}, store {code!r}"
        )
    return version, code


def installer_required(version: str, override: bool | None = None) -> bool:
    """True when this release must carry the in-game APK installer.

    The default starts with 1.1.13 so 1.1.12 artifacts stay verifiable without
    a FileProvider. An explicit override lets an audit force or skip the gate.
    """
    if override is not None:
        return override
    numbers = [int(part) for part in re.findall(r"[0-9]+", version)]
    return len(numbers) >= 3 and tuple(numbers[:3]) >= INSTALLER_MIN_VERSION


def android_sdk_contract(project: Path) -> tuple[str, str]:
    config = configparser.ConfigParser(interpolation=None, strict=False)
    with (project.parent / "Config/Android/AndroidEngine.ini").open(encoding="utf-8-sig") as stream:
        config.read_file(stream)
    minimum = config.get(ANDROID_SETTINGS, "MinSDKVersion", fallback="").strip()
    target = config.get(ANDROID_SETTINGS, "TargetSDKVersion", fallback="").strip()
    if not minimum.isdecimal() or not target.isdecimal():
        raise ValueError(f"Expected numeric MinSDKVersion/TargetSDKVersion in {project.parent}/Config/Android/AndroidEngine.ini")
    return minimum, target


def sha256_file(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def tree_sha256(root: Path, base: Path) -> str:
    digest = hashlib.sha256()
    if not base.is_dir():
        return digest.hexdigest()
    for path in sorted(base.rglob("*")):
        if not path.is_file():
            continue
        digest.update(path.relative_to(root).as_posix().encode("utf-8"))
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
    return digest.hexdigest()


def engine_version(engine: Path) -> str:
    try:
        data = json.loads((engine / "Engine/Build/Build.version").read_text(encoding="utf-8-sig"))
        return f"{data['MajorVersion']}.{data['MinorVersion']}.{data['PatchVersion']}"
    except (OSError, KeyError, TypeError, ValueError, json.JSONDecodeError):
        return ""


def ndk_revision(ndk: Path) -> str:
    try:
        properties = (ndk / "source.properties").read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""
    match = re.search(r"^Pkg\.Revision\s*=\s*(\S+)", properties, re.MULTILINE)
    return match.group(1) if match else ""


RUNTIME_FOLDERS = ("Config", "Source", "Plugins")
RUNTIME_KEYS = (
    "version", "version_code", "architecture", "package", "texture_format",
    "configuration", "engine_version", "sdk", "ndk_version", "jdk",
    "code_sha256", "content_sha256", "content_mtime_ns", "binary_sha256",
    "binary_mtime_ns",
)


def runtime_code_files(root: Path) -> list[Path]:
    """Files that enter the cook/binary; tooling-only Config files are excluded."""
    excluded = {(root / relative).resolve() for relative in TOOLING_CONFIG_FILES}
    files: list[Path] = []
    for folder in RUNTIME_FOLDERS:
        base = root / folder
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.is_file() and path.resolve() not in excluded:
                files.append(path)
    return files


def support_source_files(root: Path) -> list[Path]:
    """Tools, tests, docs, CI workflows and tooling-only Config files."""
    files: list[Path] = []
    for folder, suffixes in SUPPORT_ROOTS:
        base = root / folder
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix.lower() not in suffixes:
                continue
            if "__pycache__" in path.parts:
                continue
            files.append(path)
    for relative in SUPPORT_FILES + TOOLING_CONFIG_FILES:
        path = root / relative
        if path.is_file():
            files.append(path)
    return sorted(set(files))


def runtime_code_sha256(project: Path) -> str:
    """Hash every runtime/package input (Config without tooling files, Source, Plugins, .uproject)."""
    root = project.parent
    digest = hashlib.sha256()
    for path in runtime_code_files(root):
        digest.update(path.relative_to(root).as_posix().encode("utf-8"))
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
    digest.update(project.name.encode("utf-8"))
    with project.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def support_sha256(root: Path) -> str:
    """Hash tools, tests, docs, CI workflows and tooling-only Config files."""
    digest = hashlib.sha256()
    for path in support_source_files(root):
        digest.update(path.relative_to(root).as_posix().encode("utf-8"))
        digest.update(b"\0")
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        digest.update(b"\0")
    return digest.hexdigest()


def legacy_code_sha256(project: Path) -> str:
    """Schema-1 code hash: all files below Config, Source and Plugins plus the .uproject."""
    root = project.parent
    digest = hashlib.sha256()
    for folder in RUNTIME_FOLDERS:
        base = root / folder
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file():
                continue
            digest.update(path.relative_to(root).as_posix().encode("utf-8"))
            with path.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(chunk)
    digest.update(project.name.encode("utf-8"))
    with project.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def android_input_fingerprint(project: Path, architecture: str, version: str, version_code: str,
                             package_name: str, texture_format: str, configuration: str,
                             engine: Path, sdk: Path, ndk: Path, java: Path) -> dict:
    """Describe the exact runtime/package state plus a separate tooling/docs checksum."""
    root = project.parent
    content = root / "Content"
    content_mtime = max((path.stat().st_mtime_ns for path in content.rglob("*")
                         if path.is_file()), default=0) if content.is_dir() else 0
    binary = root / f"Binaries/Android/WiesbadenSurvivors2-Android-Shipping-{architecture}.so"
    return {
        "fingerprint_schema": FINGERPRINT_SCHEMA,
        "version": version, "version_code": version_code, "architecture": architecture,
        "package": package_name, "texture_format": texture_format,
        "configuration": configuration, "engine_version": engine_version(engine),
        "sdk": str(sdk), "ndk_version": ndk_revision(ndk), "jdk": str(java),
        "code_sha256": runtime_code_sha256(project),
        "support_sha256": support_sha256(root),
        "content_sha256": tree_sha256(root, content),
        "content_mtime_ns": content_mtime,
        "binary_sha256": sha256_file(binary) if binary.is_file() else "",
        "binary_mtime_ns": binary.stat().st_mtime_ns if binary.is_file() else 0,
    }


def compare_fingerprints(recorded: dict, expected: dict, project: Path | None = None) -> dict:
    """Split drift into runtime/package changes and tooling/docs-only changes.

    Schema-1 fingerprints (no ``fingerprint_schema``) are still accepted: their
    ``code_sha256`` is compared with the legacy full hash.  They carry no
    support checksum, so no support drift is reported for them.
    """
    schema = int(recorded.get("fingerprint_schema") or 1)
    legacy = schema < FINGERPRINT_SCHEMA
    reference = dict(expected)
    if legacy:
        if project is None:
            raise ValueError("legacy fingerprint comparison needs the project path")
        reference["code_sha256"] = legacy_code_sha256(project)
    runtime = [(key, recorded.get(key), reference.get(key))
               for key in RUNTIME_KEYS if recorded.get(key) != reference.get(key)]
    support: list[tuple[str, object, object]] = []
    if not legacy:
        if recorded.get("support_sha256") != expected.get("support_sha256"):
            support.append(("support_sha256", recorded.get("support_sha256"),
                            expected.get("support_sha256")))
    return {"runtime": runtime, "support": support, "legacy": legacy}


def fingerprint_drift(output: Path, expected: dict,
                      project: Path | None = None) -> dict | None:
    """Return compare_fingerprints for the recorded output fingerprint, or None."""
    path = output / FINGERPRINT
    if not path.is_file():
        return None
    try:
        recorded = json.loads(path.read_text(encoding="utf-8"))
        return compare_fingerprints(recorded, expected, project=project)
    except (OSError, ValueError, json.JSONDecodeError):
        return None


def runtime_difference_text(differences: list[tuple[str, object, object]]) -> str:
    return ", ".join(key for key, _, _ in differences)


def fingerprint_problems(output: Path, expected: dict, project: Path | None = None) -> list[str]:
    """Return only runtime/package problems; a support drift never blocks --skip-build."""
    path = output / FINGERPRINT
    if not path.is_file():
        return [f"missing {path}; run a full build before using --skip-build or --skip-cook"]
    try:
        recorded = json.loads(path.read_text(encoding="utf-8"))
        drift = compare_fingerprints(recorded, expected, project=project)
    except (OSError, ValueError, json.JSONDecodeError) as error:
        return [f"invalid {path}: {error}"]
    return [f"{path} differs in {key}: {old!r} != {new!r}"
            for key, old, new in drift["runtime"]]


def write_fingerprint(output: Path, fingerprint: dict) -> Path:
    path = output / FINGERPRINT
    path.write_text(json.dumps(fingerprint, indent=2) + "\n", encoding="utf-8")
    return path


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
    # Unreal's generated AFS task calls plain `gradlew.bat`; Windows refuses to
    # resolve executables from the current directory while this variable is set.
    previous_cwd_exe = os.environ.pop("NoDefaultCurrentDirectoryInExePath", None)
    os.environ.update({key: str(value) for key, value in variables.items()})
    try:
        yield
    finally:
        for key, value in previous.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value
        if previous_cwd_exe is not None:
            os.environ["NoDefaultCurrentDirectoryInExePath"] = previous_cwd_exe


def manifest_provider_block(xml: str, class_name: str) -> str:
    """Return the aapt2 xmltree block for the provider with this class."""
    lines = xml.splitlines()
    for index, line in enumerate(lines):
        if "E: provider" not in line:
            continue
        indent = len(line) - len(line.lstrip())
        block = [line]
        for follow in lines[index + 1:]:
            stripped = follow.lstrip()
            if stripped.startswith("E: ") and len(follow) - len(stripped) <= indent:
                break
            block.append(follow)
        text = "\n".join(block)
        if class_name in text:
            return text
    return ""


def apk_signer_digests(output: str) -> list[str]:
    """Return every signer certificate SHA-256 from `apksigner --print-certs` output."""
    return [digest.lower() for digest in re.findall(
        r"^Signer #\d+ certificate SHA-256 digest: ([0-9a-fA-F]{64})\s*$", output, re.MULTILINE)]


def default_debug_keystore() -> Path:
    return Path(os.environ.get("USERPROFILE") or str(Path.home())) / ".android" / "debug.keystore"


def keystore_signer_sha256(keystore: Path, keytool: Path) -> str:
    """Check the debug keystore before a long build and return the pinned digest."""
    if not keystore.is_file():
        raise RuntimeError(f"Android signing keystore is missing: {keystore}")
    result = subprocess.run(
        [str(keytool), "-J-Duser.language=en", "-list", "-v", "-keystore", str(keystore),
         "-storepass", "android"],
        check=True, capture_output=True, text=True)
    digests = [digest.replace(":", "").lower() for digest in re.findall(
        r"^\s*(?:SHA256|SHA-256):\s*((?:[0-9A-Fa-f]{2}:){31}[0-9A-Fa-f]{2})\s*$", result.stdout,
        re.MULTILINE)]
    if RELEASE_SIGNER_SHA256 not in digests:
        found = ", ".join(digests) or "none"
        raise RuntimeError(
            f"Android signing keystore {keystore} does not carry the release certificate "
            f"{RELEASE_SIGNER_SHA256} (found: {found}); existing installations could not install this update")
    return RELEASE_SIGNER_SHA256


def verify_apk(apk: Path, aapt: Path, signer: Path, java: Path, architecture: str, *,
               expected_package: str = RELEASE_PACKAGE, expected_version: str | None = None,
               expected_version_code: str | None = None, expected_min_sdk: str | None = None,
               expected_target_sdk: str | None = None, staged_paks: Path | None = None,
               require_v2: bool = False, require_installer: bool = False,
               expected_signer_sha256: str | None = None) -> dict:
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
            entries = cooked.infolist()
            if not any("/content/paks/" in entry.filename.lower()
                       and entry.filename.lower().endswith(".pak") and entry.file_size > 0
                       for entry in entries):
                raise RuntimeError("The embedded game data contains no cooked content package")
            if staged_paks is not None:
                for suffix in (".pak", ".ucas", ".utoc"):
                    matches = [entry for entry in entries
                               if Path(entry.filename).name.lower().startswith("wiesbadensurvivors2")
                               and Path(entry.filename).name.lower().endswith(suffix)]
                    if len(matches) != 1:
                        raise RuntimeError(
                            f"Expected one embedded WiesbadenSurvivors2 {suffix}, found {len(matches)}"
                        )
                    entry = matches[0]
                    staged = staged_paks / Path(entry.filename).name
                    if not staged.is_file():
                        raise RuntimeError(f"The staged Android cook is missing {staged.name}")
                    with cooked.open(entry) as stream:
                        embedded_hash = hashlib.file_digest(stream, "sha256").hexdigest()
                    with staged.open("rb") as stream:
                        staged_hash = hashlib.file_digest(stream, "sha256").hexdigest()
                    if embedded_hash != staged_hash:
                        raise RuntimeError(f"Embedded {entry.filename} differs from the staged Android cook")
    signed = subprocess.run(
        [str(java / "bin/java.exe"), "-jar", str(signer), "verify", "--verbose", "--print-certs", str(apk)],
        check=True, capture_output=True, text=True,
    )
    if require_v2 and "Verified using v2 scheme (APK Signature Scheme v2): true" not in signed.stdout:
        raise RuntimeError("The Android APK is not signed with APK Signature Scheme v2")
    signer_digests = apk_signer_digests(signed.stdout)
    if expected_signer_sha256 is not None:
        if len(signer_digests) != 1:
            raise RuntimeError(f"Expected exactly one APK signer certificate, found {len(signer_digests)}")
        if signer_digests[0] != expected_signer_sha256.lower():
            raise RuntimeError(
                f"The Android APK signer certificate is {signer_digests[0]}, expected "
                f"{expected_signer_sha256.lower()}; existing installations could not install this update")
    manifest = subprocess.run(
        [str(aapt), "dump", "badging", str(apk)], check=True, capture_output=True, text=True,
    ).stdout
    permissions = set(re.findall(r"^uses-permission: name='([^']+)'", manifest, re.MULTILINE))
    for permission in ("android.permission.INTERNET", "android.permission.CHANGE_WIFI_MULTICAST_STATE"):
        if permission not in permissions:
            raise RuntimeError(f"Missing Android LAN permission {permission}")
    if require_installer and "android.permission.REQUEST_INSTALL_PACKAGES" not in permissions:
        raise RuntimeError("Missing Android update-install permission android.permission.REQUEST_INSTALL_PACKAGES")
    package = re.search(r"^package: name='([^']+)' versionCode='([^']+)' versionName='([^']+)'",
                        manifest, re.MULTILINE)
    if not package or package[1] != expected_package or "launchable-activity:" not in manifest:
        raise RuntimeError(f"Unexpected launchable Android application identity (expected {expected_package})")
    if expected_version is not None and package[3] != expected_version:
        raise RuntimeError(f"Android APK reports {package[3]}, expected version {expected_version}")
    if expected_version_code is not None and package[2] != expected_version_code:
        raise RuntimeError(f"Android APK reports version code {package[2]}, expected {expected_version_code}")
    minimum = re.search(r"^minSdkVersion:'([0-9]+)'", manifest, re.MULTILINE)
    if expected_min_sdk is not None and (minimum is None or minimum.group(1) != expected_min_sdk):
        raise RuntimeError(f"Android APK reports minSdkVersion {minimum.group(1) if minimum else 'missing'}, "
                           f"expected {expected_min_sdk}")
    target = re.search(r"^targetSdkVersion:'([0-9]+)'", manifest, re.MULTILINE)
    if expected_target_sdk is not None and (target is None or target.group(1) != expected_target_sdk):
        raise RuntimeError(f"Android APK reports targetSdkVersion {target.group(1) if target else 'missing'}, "
                           f"expected {expected_target_sdk}")
    if require_installer or expected_package == QA_PACKAGE:
        xml = subprocess.run(
            [str(aapt), "dump", "xmltree", "--file", "AndroidManifest.xml", str(apk)],
            check=True, capture_output=True, text=True,
        ).stdout
    if require_installer:
        authority = f"{expected_package}.ws2update"
        authorities = set(re.findall(r':authorities\([^)]*\)="([^"]+)"', xml))
        if authority not in authorities:
            raise RuntimeError(f"Missing Android update FileProvider authority {authority}")
        provider = manifest_provider_block(xml, "androidx.core.content.FileProvider")
        if not provider:
            raise RuntimeError("The Android update FileProvider is not androidx.core.content.FileProvider")
        if f':authorities(0x01010018)="{authority}"' not in provider:
            raise RuntimeError(f"Missing Android update FileProvider authority {authority} in its provider block")
        if not re.search(r":exported\([^)]*\)=false", provider):
            raise RuntimeError("The Android update FileProvider must be exported=false")
        if not re.search(r":grantUriPermissions\([^)]*\)=true", provider):
            raise RuntimeError("The Android update FileProvider must grant temporary URI permissions")
        if "android.support.FILE_PROVIDER_PATHS" not in provider:
            raise RuntimeError("The Android update FileProvider has no FILE_PROVIDER_PATHS metadata")
    if expected_package == QA_PACKAGE:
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
        "signer_sha256": signer_digests[0] if len(signer_digests) == 1 else None,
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
    parser.add_argument("--skip-build", action="store_true", help="Stage existing Android binaries; retry after a passed build")
    parser.add_argument("--skip-cook", action="store_true", help="Stage the existing Android cook; retry after a passed cook")
    parser.add_argument("--android-qa", action="store_true", help="Build the isolated side-by-side Android test app")
    parser.add_argument("--package", default=RELEASE_PACKAGE,
                        help="Expected Android application id; the mod product uses its own so both install side by side")
    args = parser.parse_args()

    project = args.project.resolve(strict=True)
    expected_package = QA_PACKAGE if args.android_qa else args.package.strip()
    if not re.fullmatch(r"[a-z][a-z0-9_]*(\.[a-z0-9_]+)+", expected_package):
        parser.exit(1, f"Invalid Android package name: {expected_package!r}\n")
    try:
        validate_android_project(project, expected_package)
        expected_version, expected_code = android_version_contract(project)
        expected_min_sdk, expected_target_sdk = android_sdk_contract(project)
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
    project_binaries = [project.parent / "Binaries/Android" / f"WiesbadenSurvivors2-Android-Shipping-{arch}.so"
                        for arch in architectures]
    required = (
        sdk / "platforms" / versions["platforms"] / "android.jar",
        sdk / "cmake" / versions["cmake"] / "bin/cmake.exe",
        sdk / "platform-tools/adb.exe", aapt, signer,
        ndk / "toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe", *engine_binaries,
    )
    missing = [str(path) for path in required if not path.is_file()]
    if args.skip_build:
        missing.extend(str(path) for path in project_binaries if not path.is_file())
    if args.skip_cook:
        cook_dir = project.parent / "Saved/Cooked" / f"Android_{args.texture_format}"
        # UAT stages the paks from this project store; the store, not a pak
        # directory, is the reusable cook input.
        cooked_inputs = (cook_dir / "ue.projectstore",)
        missing.extend(str(path) for path in cooked_inputs if not path.exists())
        manifest = cook_dir / "zenfs.manifest"
        if manifest.is_file():
            server = re.search(r"^ServerRoot=(.+)$", manifest.read_text(encoding="utf-8", errors="replace"),
                               re.MULTILINE)
            if server and Path(server.group(1).strip()).resolve() != ue.resolve():
                missing.append(f"{manifest} targets {server.group(1).strip()}, expected {ue}")
    fingerprint = android_input_fingerprint(project, args.architecture, expected_version, expected_code,
                                            expected_package, args.texture_format, args.configuration,
                                            ue, sdk, ndk, java)
    if args.skip_build or args.skip_cook:
        missing.extend(fingerprint_problems(output, fingerprint, project=project))
        drift = fingerprint_drift(output, fingerprint, project=project)
        if drift and not drift["runtime"] and drift["support"]:
            print("NOTE  support fingerprint drifted (%s); tools/tests/docs changed, "
                  "no package rebuild needed" % runtime_difference_text(drift["support"]))
    if java is None or not is_jdk_21(java):
        missing.append("Set --java or JAVA_HOME to an installed JDK 21")
    elif not args.skip_build:
        keytool = java / "bin" / ("keytool.exe" if os.name == "nt" else "keytool")
        try:
            keystore_signer_sha256(default_debug_keystore(), keytool)
        except (OSError, subprocess.CalledProcessError, RuntimeError) as error:
            missing.append(f"Android signing keystore: {error}")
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
            "expected_package": expected_package, "expected_version": expected_version,
            "expected_version_code": expected_code, "expected_min_sdk": expected_min_sdk,
            "expected_target_sdk": expected_target_sdk,
            "free_bytes": disk, "blocking_prerequisites": missing}
    print(json.dumps(plan, ensure_ascii=False, indent=2))
    if missing or args.check:
        return int(bool(missing))

    # The output directory also holds the previous build log and package
    # receipt; a rebuild must reuse it instead of failing on FileExistsError.
    output.mkdir(parents=True, exist_ok=True)
    cache = ue_cache_plan.plan(ue, project, cache_dir=cache_dir)
    archive = output / "archive"
    # Android deployment resolves the OBB from the project's default staging directory.
    command = [str(ue / RUN_UAT), "BuildCookRun", f"-project={project}", "-noP4",
               "-platform=Android", f"-clientarchitecture={'+'.join(architectures)}",
               f"-clientconfig={args.configuration}", f"-cookflavor={args.texture_format}"]
    command.append("-skipbuild" if args.skip_build else "-build")
    command.append("-skipcook" if args.skip_cook else "-cook")
    command += ["-stage", "-pak", "-package", "-archive", f"-archivedirectory={archive}",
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
        staged_paks = project.parent / "Saved/StagedBuilds" / f"Android_{args.texture_format}" / "WiesbadenSurvivors2/Content/Paks"
        package = verify_apk(source, aapt, signer, java, arch, expected_package=expected_package,
                             expected_version=expected_version, expected_version_code=expected_code,
                             expected_min_sdk=expected_min_sdk, expected_target_sdk=expected_target_sdk,
                             staged_paks=staged_paks, require_v2=True, require_installer=True,
                             expected_signer_sha256=RELEASE_SIGNER_SHA256)
        destination = output / f"WiesbadenSurvivors2-Android-{arch}.apk"
        package["apk"] = str(destination)
        verified.append((source, destination, package))
    for source, destination, _ in verified:
        destination.unlink(missing_ok=True)
        source.rename(destination)
        print(f"Android package verified: {destination}")
    files = [package for _, _, package in verified]
    details = files[0] if len(files) == 1 else {"packages": files}
    (output / "android-package.json").write_text(json.dumps({**plan, **details}, indent=2) + "\n", encoding="utf-8")
    final_fingerprint = android_input_fingerprint(project, args.architecture, expected_version, expected_code,
                                                  expected_package, args.texture_format, args.configuration,
                                                  ue, sdk, ndk, java)
    write_fingerprint(output, final_fingerprint)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
