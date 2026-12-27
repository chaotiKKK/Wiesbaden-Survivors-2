#!/usr/bin/env python3
"""One source for release sizes, hashes and check values in the documents.

The tracked build manifest ``Docs/Release/v<version>/manifest.json`` holds the
artifact sizes/SHA-256 values and the check values (download budget, Python
test count, delta, update simulation).  ``--sync`` renders two generated
blocks into the release documents:

* ``DIST_ARTIFACTS`` (README.md, AGENTS.md, Docs/LAN_VALIDATION_RUNBOOK.md),
  the block the existing ``package_windows_release.py --check-docs`` gate reads.
* ``RELEASE_VALUES`` (README.md, AGENTS.md, HANDOFF.md,
  Docs/Release-<version>.md, Docs/LAN_VALIDATION_RUNBOOK.md), a compact summary
  with artifact sizes/hashes, the Android table row and the check values.

``--check-docs`` verifies the manifest against the real ``Dist`` files (or a
published GitHub release asset manifest via ``WS2_DOC_ARTIFACT_MANIFEST``),
compares every generated block with the manifest and checks that the release
notes ``Docs/Release/v<version>/NOTIZEN.md`` quote the same artifact values.
Published release notes are never rewritten so the release body stays
byte-identical.

Usage:
    python Tools/release_docs.py --build-manifest --version 1.1.74
    python Tools/release_docs.py --sync --version 1.1.74
    python Tools/release_docs.py --check-docs --version 1.1.74
"""
from __future__ import annotations

import argparse
import configparser
import hashlib
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / "Tools") not in sys.path:
    sys.path.insert(0, str(ROOT / "Tools"))

import check_download_size  # noqa: E402
import package_windows_release as packaging  # noqa: E402
import release_all  # noqa: E402

DEFAULT_DIST = ROOT / "Dist"
PRODUCT = "WiesbadenSurvivors2"
MANIFEST_SCHEMA = 1
VALUE_BEGIN = "<!-- RELEASE_VALUES:BEGIN -->"
VALUE_END = "<!-- RELEASE_VALUES:END -->"
DIST_BEGIN = packaging.DOC_ARTIFACT_BEGIN
DIST_END = packaging.DOC_ARTIFACT_END
SUMMARY_DOCUMENTS = (
    "README.md",
    "AGENTS.md",
    "HANDOFF.md",
    "Docs/Release-{version}.md",
    "Docs/LAN_VALIDATION_RUNBOOK.md",
)
DIST_DOCUMENTS = ("README.md", "AGENTS.md", "Docs/LAN_VALIDATION_RUNBOOK.md")
MANIFEST = "Docs/Release/v{version}/manifest.json"
NOTES = "Docs/Release/v{version}/NOTIZEN.md"
HEX64 = re.compile(r"^[0-9a-f]{64}$")


class ReleaseDocsError(RuntimeError):
    pass


def manifest_path(version: str, root: Path = ROOT) -> Path:
    return root / MANIFEST.format(version=version)


def notes_path(version: str, root: Path = ROOT) -> Path:
    return root / NOTES.format(version=version)


def document_path(name: str, version: str, root: Path = ROOT) -> Path:
    return root / name.format(version=version)


def sha256_file(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def format_bytes(value: int) -> str:
    return f"{int(value):,}".replace(",", ".")


def required_artifact_names(version: str, delta_from: str | None) -> list[str]:
    names = [
        f"{PRODUCT}-{version}.zip",
        f"{PRODUCT}-{version}-debug-symbols.zip",
        f"{PRODUCT}-{version}-engine-extras.zip",
        f"{PRODUCT}-{version}.sha256",
        f"{PRODUCT}-{version}-Windows-x64.zip",
        f"{PRODUCT}-{version}-Android-arm64.apk",
        "SHA256SUMS.txt",
    ]
    if delta_from:
        names.append(f"{PRODUCT}-{delta_from}-to-{version}-Windows-x64-delta.zip")
    return names


def artifact_entries(manifest: dict) -> dict[str, dict]:
    artifacts = manifest.get("artifacts")
    if not isinstance(artifacts, dict) or not artifacts:
        raise ReleaseDocsError("manifest has no artifacts mapping")
    for name, entry in artifacts.items():
        if not isinstance(entry, dict):
            raise ReleaseDocsError(f"manifest artifact {name!r} is not an object")
        digest = str(entry.get("sha256", "")).lower()
        size = entry.get("bytes")
        if not HEX64.fullmatch(digest) or not isinstance(size, int) or size < 0:
            raise ReleaseDocsError(f"manifest artifact {name!r} needs bytes and a 64-hex sha256")
    return artifacts


def load_manifest(version: str, root: Path = ROOT) -> dict:
    path = manifest_path(version, root)
    try:
        manifest = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as error:
        raise ReleaseDocsError(f"cannot read build manifest {path}: {error}") from error
    if not isinstance(manifest, dict):
        raise ReleaseDocsError(f"build manifest {path} is not an object")
    if manifest.get("schema") != MANIFEST_SCHEMA:
        raise ReleaseDocsError(f"build manifest {path} has schema {manifest.get('schema')!r}, "
                               f"expected {MANIFEST_SCHEMA}")
    if str(manifest.get("version")) != version:
        raise ReleaseDocsError(f"build manifest {path} names version {manifest.get('version')!r}, "
                               f"expected {version}")
    checks = manifest.get("checks")
    if not isinstance(checks, dict):
        raise ReleaseDocsError(f"build manifest {path} has no checks mapping")
    artifacts = artifact_entries(manifest)
    expected = required_artifact_names(version, str(checks.get("delta_from") or ""))
    missing = sorted(set(expected) - set(artifacts))
    extra = sorted(set(artifacts) - set(expected))
    if missing or extra:
        raise ReleaseDocsError(f"build manifest {path} artifact set differs: "
                               f"missing={missing} extra={extra}")
    return manifest


def manifest_artifact(manifest: dict, name: str) -> dict:
    artifacts = artifact_entries(manifest)
    if name not in artifacts:
        raise ReleaseDocsError(f"build manifest does not name artifact {name}")
    return artifacts[name]


def render_dist_block(manifest: dict) -> str:
    """Render the legacy ``DIST_ARTIFACTS`` block (archives plus the outer ``.sha256``).

    ``package_windows_release.py --check-docs`` requires exactly the files from
    its ``dist_artifact_files`` (Windows ZIP, debug symbols, engine extras and
    the outer ``.sha256``).  The broader value list lives in ``RELEASE_VALUES``.
    """
    version = manifest["version"]
    names = [
        f"{PRODUCT}-{version}.zip",
        f"{PRODUCT}-{version}-debug-symbols.zip",
        f"{PRODUCT}-{version}-engine-extras.zip",
        f"{PRODUCT}-{version}.sha256",
    ]
    lines = []
    for name in names:
        entry = manifest_artifact(manifest, name)
        lines.append(f"{entry['sha256']}{entry['bytes']:>12}  {name}")
    return "```text\n" + "\n".join(lines) + "\n```"


def render_values_block(manifest: dict) -> str:
    version = manifest["version"]
    artifacts = artifact_entries(manifest)
    checks = manifest.get("checks") or {}
    zip_name = f"{PRODUCT}-{version}.zip"
    windows_name = f"{PRODUCT}-{version}-Windows-x64.zip"
    apk_name = f"{PRODUCT}-{version}-Android-arm64.apk"
    debug_name = f"{PRODUCT}-{version}-debug-symbols.zip"
    engine_name = f"{PRODUCT}-{version}-engine-extras.zip"
    outer_name = f"{PRODUCT}-{version}.sha256"
    delta_names = [name for name in artifacts if name.endswith("-Windows-x64-delta.zip")]
    delta_name = delta_names[0] if delta_names else None

    def artifact_line(label: str, name: str) -> str:
        entry = manifest_artifact(manifest, name)
        return f"- {label}: {format_bytes(entry['bytes'])} Bytes, SHA-256 `{entry['sha256']}`"

    lines = [
        artifact_line("Windows-ZIP", zip_name),
        artifact_line("Android-APK", apk_name),
    ]
    if delta_name:
        delta_from = checks.get("delta_from", "?")
        lines.append(artifact_line(f"Delta {delta_from} → {version}", delta_name))
    lines.append(artifact_line("Debug-Symbole", debug_name))
    lines.append(artifact_line("Engine-Extras", engine_name))
    lines.append(artifact_line("Äußere `.sha256`", outer_name))
    if "SHA256SUMS.txt" in artifacts:
        lines.append(artifact_line("`SHA256SUMS.txt`", "SHA256SUMS.txt"))
    if "simulation_bytes" in checks and "simulation_entries" in checks:
        lines.append(
            f"- Update-Simulation: {format_bytes(checks['simulation_bytes'])} Bytes, "
            f"{checks['simulation_entries']} Einträge"
        )
    check_parts = []
    for label, key in (("Download-Budget", "budget_bytes"), ("APK", "apk_bytes"),
                       ("Luft", "headroom_bytes")):
        if key in checks:
            check_parts.append(f"{label} {format_bytes(checks[key])} Bytes")
    if "python_tests_ok" in checks:
        skipped = int(checks.get("python_tests_skipped", 0))
        check_parts.append(f"Python-Tests {checks['python_tests_ok']} OK ({skipped} Skip)")
    if "delta_changed" in checks and "delta_removed" in checks:
        check_parts.append(f"Delta {checks['delta_changed']} geändert / {checks['delta_removed']} entfernt")
    if check_parts:
        lines.append("- Prüfwerte: " + ", ".join(check_parts))
    details = [f"Version {version}"]
    if "store_version" in checks:
        details.append(f"Android-Versionscode {checks['store_version']}")
    if "package" in checks:
        details.append(f"Paket `{checks['package']}`")
    if "min_sdk" in checks:
        details.append(f"minSdk {checks['min_sdk']}")
    if "target_sdk" in checks:
        details.append(f"targetSdk {checks['target_sdk']}")
    if "abi" in checks:
        details.append(f"`{checks['abi']}`")
    lines.append("- " + " · ".join(details))
    lines.append("")
    lines.append("| Artefakt | Bytes | SHA-256 |")
    lines.append("| --- | ---: | --- |")
    for name in (windows_name, apk_name):
        entry = manifest_artifact(manifest, name)
        lines.append(f"| `{name}` | {format_bytes(entry['bytes'])} | `{entry['sha256']}` |")
    return "\n".join(lines)


def replace_block(text: str, begin: str, end: str, content: str, label: str) -> str:
    if text.count(begin) != 1 or text.count(end) != 1:
        raise ReleaseDocsError(f"{label}: expected exactly one {begin} ... {end} block")
    before, rest = text.split(begin, 1)
    _, after = rest.split(end, 1)
    return before + begin + "\n" + content.strip("\n") + "\n" + end + after


def render_document(name: str, version: str, manifest: dict, root: Path = ROOT) -> str:
    path = document_path(name, version, root)
    try:
        text = path.read_text(encoding="utf-8-sig")
    except OSError as error:
        raise ReleaseDocsError(f"cannot read document {path}: {error}") from error
    if name in DIST_DOCUMENTS:
        text = replace_block(text, DIST_BEGIN, DIST_END, render_dist_block(manifest),
                             f"{path} DIST_ARTIFACTS")
    if name in SUMMARY_DOCUMENTS:
        text = replace_block(text, VALUE_BEGIN, VALUE_END, render_values_block(manifest),
                             f"{path} RELEASE_VALUES")
    return text


def sync(version: str, root: Path = ROOT, manifest: dict | None = None) -> list[str]:
    manifest = manifest or load_manifest(version, root)
    names = []
    for name in SUMMARY_DOCUMENTS:
        if name not in names:
            names.append(name)
    for name in DIST_DOCUMENTS:
        if name not in names:
            names.append(name)
    changed = []
    for name in names:
        path = document_path(name, version, root)
        rendered = render_document(name, version, manifest, root)
        try:
            current = path.read_text(encoding="utf-8-sig")
        except OSError as error:
            raise ReleaseDocsError(f"cannot read document {path}: {error}") from error
        if rendered != current:
            path.write_text(rendered, encoding="utf-8", newline="")
            changed.append(name.format(version=version))
    return changed


def _asset_manifest_view(version: str, manifest: dict, asset_path: Path) -> tuple[dict, list[str]]:
    try:
        published = packaging.load_release_asset_manifest(asset_path)
    except ValueError as error:
        return {}, [str(error)]
    problems: list[str] = []
    actual: dict[str, tuple[str, int]] = {}
    checks = manifest.get("checks") or {}
    required = required_artifact_names(version, str(checks.get("delta_from") or ""))
    windows = published.get(f"{PRODUCT}-{version}-Windows-x64.zip")
    debug = published.get(f"{PRODUCT}-{version}-debug-symbols.zip")
    engine = published.get(f"{PRODUCT}-{version}-engine-extras.zip")
    for name in required:
        if name in published:
            actual[name] = published[name]
        elif name == f"{PRODUCT}-{version}.zip" and windows:
            actual[name] = windows
        elif name == f"{PRODUCT}-{version}.sha256" and windows and debug and engine:
            raw = packaging.outer_sha_text([
                (f"{PRODUCT}-{version}.zip", windows[0]),
                (f"{PRODUCT}-{version}-debug-symbols.zip", debug[0]),
                (f"{PRODUCT}-{version}-engine-extras.zip", engine[0]),
            ]).encode("ascii")
            actual[name] = (hashlib.sha256(raw).hexdigest(), len(raw))
        else:
            problems.append(f"artifact missing in release asset manifest: {name}")
    return actual, problems


def _dist_view(version: str, manifest: dict, dist: Path) -> tuple[dict, list[str]]:
    problems: list[str] = []
    actual: dict[str, tuple[str, int]] = {}
    checks = manifest.get("checks") or {}
    for name in required_artifact_names(version, str(checks.get("delta_from") or "")):
        path = dist / name
        if not path.is_file():
            problems.append(f"artifact missing in Dist: {path}")
            continue
        actual[name] = (sha256_file(path), path.stat().st_size)
    return actual, problems


def verify_manifest_against_assets(manifest: dict, *, dist: Path | None = None,
                                   asset_manifest: Path | None = None) -> list[str]:
    version = manifest["version"]
    if asset_manifest is not None:
        actual, problems = _asset_manifest_view(version, manifest, Path(asset_manifest))
        source = f"release asset manifest {asset_manifest}"
    else:
        dist = Path(dist) if dist else DEFAULT_DIST
        actual, problems = _dist_view(version, manifest, dist)
        source = f"Dist {dist}"
    if problems:
        return problems
    for name, entry in artifact_entries(manifest).items():
        if name not in actual:
            continue
        digest, size = actual[name]
        if digest != entry["sha256"]:
            problems.append(f"{source}: hash mismatch for {name}: manifest {entry['sha256']} "
                            f"actual {digest}")
        if size != int(entry["bytes"]):
            problems.append(f"{source}: byte size mismatch for {name}: manifest {entry['bytes']} "
                            f"actual {size}")
    return problems


def _check_notes(version: str, manifest: dict, root: Path) -> list[str]:
    path = notes_path(version, root)
    if not path.is_file():
        return [f"release notes are missing: {path}"]
    text = path.read_text(encoding="utf-8-sig")
    lowered = text.lower()
    artifacts = artifact_entries(manifest)
    checks = manifest.get("checks") or {}
    problems = []
    requirements = [
        (f"{PRODUCT}-{version}.zip", "Windows-ZIP"),
        (f"{PRODUCT}-{version}-Android-arm64.apk", "Android-APK"),
    ]
    for name, label in requirements:
        entry = artifacts[name]
        if entry["sha256"] not in lowered:
            problems.append(f"{path}: {label} SHA-256 {entry['sha256']} is not quoted")
        if format_bytes(entry["bytes"]) not in text:
            problems.append(f"{path}: {label} byte size {format_bytes(entry['bytes'])} is not quoted")
    for name, label in ((f"{PRODUCT}-{version}-debug-symbols.zip", "Debug-Symbole"),
                        (f"{PRODUCT}-{version}-engine-extras.zip", "Engine-Extras")):
        if name in artifacts and format_bytes(artifacts[name]["bytes"]) not in text:
            problems.append(f"{path}: {label} byte size {format_bytes(artifacts[name]['bytes'])} "
                            "is not quoted")
    if "delta_bytes" in checks and format_bytes(checks["delta_bytes"]) not in text:
        problems.append(f"{path}: delta byte size {format_bytes(checks['delta_bytes'])} is not quoted")
    if "simulation_bytes" in checks and format_bytes(checks["simulation_bytes"]) not in text:
        problems.append(f"{path}: simulation byte size {format_bytes(checks['simulation_bytes'])} "
                        "is not quoted")
    if "simulation_entries" in checks and f"{checks['simulation_entries']} Einträge" not in text:
        problems.append(f"{path}: simulation entry count {checks['simulation_entries']} is not quoted")
    if "python_tests_ok" in checks and str(checks["python_tests_ok"]) not in text:
        problems.append(f"{path}: Python test count {checks['python_tests_ok']} is not quoted")
    if re.search(rf"(?<![0-9.]){re.escape(version)}(?![0-9.])", text) is None:
        problems.append(f"{path}: release version {version} is not named")
    return problems


def check_docs(version: str, root: Path = ROOT, *, dist: Path | None = None,
               asset_manifest: Path | None = None) -> list[str]:
    try:
        manifest = load_manifest(version, root)
    except ReleaseDocsError as error:
        return [str(error)]
    if asset_manifest is None:
        env_manifest = os.environ.get("WS2_DOC_ARTIFACT_MANIFEST")
        if env_manifest:
            asset_manifest = Path(env_manifest)
    if dist is None:
        dist = root / "Dist"
    problems = verify_manifest_against_assets(manifest, dist=dist, asset_manifest=asset_manifest)
    if problems:
        return problems
    dist_block = render_dist_block(manifest)
    values_block = render_values_block(manifest)
    for name in SUMMARY_DOCUMENTS:
        path = document_path(name, version, root)
        if not path.is_file():
            problems.append(f"document is missing: {path}")
            continue
        text = path.read_text(encoding="utf-8-sig")
        label = str(path.relative_to(root)).replace("\\", "/")
        try:
            if name in DIST_DOCUMENTS:
                expected_dist = render_document(name, version, manifest, root)
                # Compare the generated DIST block exactly.
                if dist_block not in expected_dist or text.count(DIST_BEGIN) != 1:
                    problems.append(f"{label}: missing or duplicate {DIST_BEGIN} block")
                else:
                    current = text.split(DIST_BEGIN, 1)[1].split(DIST_END, 1)[0]
                    if current.strip("\n") != dist_block.strip("\n"):
                        problems.append(f"{label}: DIST_ARTIFACTS block differs from {MANIFEST.format(version=version)}")
            if text.count(VALUE_BEGIN) != 1 or text.count(VALUE_END) != 1:
                problems.append(f"{label}: expected exactly one {VALUE_BEGIN} ... {VALUE_END} block")
            else:
                current = text.split(VALUE_BEGIN, 1)[1].split(VALUE_END, 1)[0]
                if current.strip("\n") != values_block.strip("\n"):
                    problems.append(f"{label}: RELEASE_VALUES block differs from {MANIFEST.format(version=version)}")
        except ReleaseDocsError as error:
            problems.append(str(error))
    problems.extend(_check_notes(version, manifest, root))
    return problems


def _parse_android_ini(root: Path) -> dict:
    path = root / "Config/Android/AndroidEngine.ini"
    parser = configparser.ConfigParser(interpolation=None, strict=False)
    with path.open(encoding="utf-8-sig") as stream:
        parser.read_file(stream)
    section = "/Script/AndroidRuntimeSettings.AndroidRuntimeSettings"
    try:
        return {
            "store_version": parser.get(section, "StoreVersion").strip(),
            "package": parser.get(section, "PackageName").strip(),
            "min_sdk": int(parser.get(section, "MinSDKVersion").strip()),
            "target_sdk": int(parser.get(section, "TargetSDKVersion").strip()),
        }
    except (configparser.Error, ValueError) as error:
        raise ReleaseDocsError(f"cannot read Android settings from {path}: {error}") from error


def _parse_local_log(text: str, label: str) -> dict:
    delta = re.search(r"PASS\s+delta\s+(\S+)\s+\((\d+) changed, (\d+) removed", text)
    simulation = re.search(r"PASS verify sha256 [0-9a-fA-F]+ size (\d+)", text)
    entries = re.search(r"PASS install (\d+) entries unpacked", text)
    if delta is None or simulation is None or entries is None:
        raise ReleaseDocsError(
            f"{label}: cannot extract delta/update-simulation values "
            "(expected PASS delta ..., PASS verify sha256 ... size ..., PASS install ... entries)"
        )
    delta_name = delta.group(1)
    delta_from = re.search(rf"{re.escape(PRODUCT)}-([0-9.]+)-to-", delta_name)
    if delta_from is None:
        raise ReleaseDocsError(f"{label}: cannot read the delta base version from {delta_name}")
    return {
        "delta_from": delta_from.group(1),
        "delta_changed": int(delta.group(2)),
        "delta_removed": int(delta.group(3)),
        "simulation_bytes": int(simulation.group(1)),
        "simulation_entries": int(entries.group(1)),
    }


def _parse_unittest_log(text: str, label: str) -> dict:
    ran = re.search(r"Ran (\d+) tests?", text)
    status = re.search(r"^OK(?: \(skipped=(\d+)\))?\s*$", text, re.MULTILINE)
    if ran is None or status is None:
        raise ReleaseDocsError(f"{label}: cannot extract the Python test count and skip count")
    return {
        "python_tests_ok": int(ran.group(1)),
        "python_tests_skipped": int(status.group(1) or 0),
    }


def build_manifest(version: str, root: Path = ROOT, *, dist: Path | None = None,
                   local_log: Path | None = None, unittest_log: Path | None = None) -> dict:
    dist = Path(dist) if dist else root / "Dist"
    local_log = Path(local_log) if local_log else root / "Build" / f"release_all_{version}_local.log"
    unittest_log = Path(unittest_log) if unittest_log else root / "Build" / f"unittest_{version}.log"
    for path, label in ((local_log, "release log"), (unittest_log, "unittest log")):
        if not path.is_file():
            raise ReleaseDocsError(f"{label} is missing: {path}")
    checks = _parse_android_ini(root)
    checks.update(_parse_local_log(local_log.read_text(encoding="utf-8", errors="replace"),
                                   str(local_log)))
    checks.update(_parse_unittest_log(unittest_log.read_text(encoding="utf-8", errors="replace"),
                                      str(unittest_log)))
    receipt = dist / f"Android-{version}" / "android-package.json"
    abi = "arm64-v8a"
    if receipt.is_file():
        try:
            abi = str(json.loads(receipt.read_text(encoding="utf-8")).get("abi") or abi)
        except (OSError, json.JSONDecodeError) as error:
            raise ReleaseDocsError(f"cannot read Android receipt {receipt}: {error}") from error
    checks["abi"] = abi
    names = required_artifact_names(version, checks["delta_from"])
    artifacts: dict[str, dict] = {}
    problems = []
    for name in names:
        path = dist / name
        if not path.is_file():
            problems.append(f"artifact missing in Dist: {path}")
            continue
        artifacts[name] = {"bytes": path.stat().st_size, "sha256": sha256_file(path)}
    if problems:
        raise ReleaseDocsError("; ".join(problems))
    apk_bytes = int(artifacts[f"{PRODUCT}-{version}-Android-arm64.apk"]["bytes"])
    budget, _warn = check_download_size.budget_for_version(version)
    checks["apk_bytes"] = apk_bytes
    checks["budget_bytes"] = int(budget)
    checks["headroom_bytes"] = int(budget) - apk_bytes
    checks["assets"] = len(release_all.network_asset_names(version)) + 1
    delta_name = f"{PRODUCT}-{checks['delta_from']}-to-{version}-Windows-x64-delta.zip"
    checks["delta_bytes"] = int(artifacts[delta_name]["bytes"])
    ordered_checks = {
        "store_version": checks["store_version"],
        "package": checks["package"],
        "min_sdk": checks["min_sdk"],
        "target_sdk": checks["target_sdk"],
        "abi": checks["abi"],
        "assets": checks["assets"],
        "apk_bytes": checks["apk_bytes"],
        "budget_bytes": checks["budget_bytes"],
        "headroom_bytes": checks["headroom_bytes"],
        "python_tests_ok": checks["python_tests_ok"],
        "python_tests_skipped": checks["python_tests_skipped"],
        "delta_from": checks["delta_from"],
        "delta_changed": checks["delta_changed"],
        "delta_removed": checks["delta_removed"],
        "delta_bytes": checks["delta_bytes"],
        "simulation_bytes": checks["simulation_bytes"],
        "simulation_entries": checks["simulation_entries"],
    }
    return {
        "schema": MANIFEST_SCHEMA,
        "version": version,
        "artifacts": {name: artifacts[name] for name in names},
        "checks": ordered_checks,
    }


def write_manifest(version: str, root: Path = ROOT, manifest: dict | None = None,
                   **kwargs) -> Path:
    manifest = manifest or build_manifest(version, root=root, **kwargs)
    path = manifest_path(version, root)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n",
                    encoding="utf-8", newline="\n")
    return path


def default_version(root: Path = ROOT) -> str:
    parser = configparser.RawConfigParser(strict=False, interpolation=None)
    parser.read(str(root / "Config" / "DefaultGame.ini"), encoding="utf-8-sig")
    for section in parser.sections():
        if section.lstrip("/").lower() == "script/enginesettings.generalprojectsettings":
            for option in parser.options(section):
                if option.lower() == "projectversion":
                    return parser.get(section, option).strip()
    raise ReleaseDocsError("ProjectVersion missing in Config/DefaultGame.ini")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--version", default=None, help="release version (default: ProjectVersion)")
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root (for tests)")
    parser.add_argument("--dist", type=Path, default=None, help="Dist folder for --build-manifest/--check-docs")
    parser.add_argument("--asset-manifest", type=Path, default=None,
                        help="published release assets JSON (default: WS2_DOC_ARTIFACT_MANIFEST)")
    parser.add_argument("--local-log", type=Path, default=None,
                        help="release_all local log for --build-manifest")
    parser.add_argument("--unittest-log", type=Path, default=None,
                        help="unittest log for --build-manifest")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--build-manifest", action="store_true",
                      help="write Docs/Release/v<version>/manifest.json from Dist and the build logs")
    mode.add_argument("--sync", action="store_true",
                      help="render the generated blocks in all release documents from the manifest")
    mode.add_argument("--check-docs", action="store_true",
                      help="verify manifest, generated blocks and release notes")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    try:
        version = (args.version or default_version(root)).strip()
        if args.build_manifest:
            path = write_manifest(version, root=root, dist=args.dist, local_log=args.local_log,
                                  unittest_log=args.unittest_log)
            print(f"RELEASE_MANIFEST_WROTE {path}")
            return 0
        if args.sync:
            changed = sync(version, root=root)
            for name in changed:
                print(f"UPDATED {name}")
            print(f"RELEASE_DOCS_SYNCED version={version} updated={len(changed)}")
            return 0
        problems = check_docs(version, root=root, dist=args.dist,
                              asset_manifest=args.asset_manifest)
    except ReleaseDocsError as error:
        print(f"RELEASE_DOCS_FAILED: {error}", file=sys.stderr)
        return 1
    if problems:
        for problem in problems:
            print(f"RELEASE_DOCS_FAILED: {problem}", file=sys.stderr)
        return 1
    manifest = load_manifest(version, root)
    print(f"RELEASE_DOCS_OK version={version} artifacts={len(manifest['artifacts'])} "
          f"documents={len(SUMMARY_DOCUMENTS)} notes={NOTES.format(version=version)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
