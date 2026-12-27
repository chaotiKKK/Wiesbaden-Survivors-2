"""Build the downloadable Windows archives from the staged Shipping release.

The staged folder keeps every file produced by ``BuildCookRun``.  The runtime
archive is the small download players need; the PDB, the SlateDebug fonts and
the optional engine DLLs are moved into separate archives.

Outputs (next to the staged folder in ``Dist``):

    WiesbadenSurvivors2-0.2.0-LevelUpProof.zip
        Runtime payload + LAN helpers + ``SHA256SUMS.txt`` (covers only this payload).
    WiesbadenSurvivors2-0.2.0-LevelUpProof-debug-symbols.zip
        PDB + SlateDebug fonts + ``SHA256SUMS-debug-symbols.txt``.
    WiesbadenSurvivors2-0.2.0-LevelUpProof-engine-extras.zip
        Optional engine DLLs + ``SHA256SUMS-engine-extras.txt``.
    WiesbadenSurvivors2-0.2.0-LevelUpProof.sha256
        SHA-256 of the three archives.

All archives use the same root folder, so the optional ones can be extracted
over the runtime folder without replacing its ``SHA256SUMS.txt``.

Usage:

    python Tools/package_windows_release.py
    python Tools/package_windows_release.py --verify
    python Tools/package_windows_release.py --check-docs
    python Tools/package_windows_release.py --check-reproducible

Verification modes (they never modify the archives):

* ``--verify`` checks the staged ``SHA256SUMS.txt`` against every staged
  payload file (33 on the current build), then every archive's own manifest,
  every payload hash and the outer ``.sha256``.
* ``--check-docs`` compares the ``DIST_ARTIFACTS`` table (SHA-256 and byte size
  of all three archives and the outer ``.sha256``) documented in README.md,
  AGENTS.md and Docs/LAN_VALIDATION_RUNBOOK.md with the real ``Dist`` files,
  and every inline ``Dist/<file> — <bytes> bytes, SHA-256 <hash>`` claim in
  those documents (the README release run) against the same files.
* ``--check-reproducible`` copies the staged release to another path, changes
  every mtime and repacks it, then requires the same archive hashes as ``Dist``.

For a tag-driven build whose staged folder and archives use the tag version:

    python Tools/package_windows_release.py \
        --release-dir Dist/Release-0.2.0 \
        --release-name Release-0.2.0 \
        --version 0.2.0
"""

import argparse
import configparser
import json
import hashlib
import os
import re
import shutil
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_RELEASE = ROOT / "Dist" / "Release-0.2.0-LevelUpProof"
DEFAULT_DIST = ROOT / "Dist"
RELEASE_NAME = "Release-0.2.0-LevelUpProof"
VERSION = "0.2.0-LevelUpProof"
RUNTIME_MANIFEST = "SHA256SUMS.txt"
DEBUG_MANIFEST = "SHA256SUMS-debug-symbols.txt"
ENGINE_MANIFEST = "SHA256SUMS-engine-extras.txt"
RUNTIME_HELPER_DIR = ROOT / "Packaging" / "Runtime"
RUNTIME_HELPERS = ("LAN_README.txt", "LAN_Setup.ps1", "LAN_Play.ps1")

# Optional engine components.  None of these is needed by the arena or LAN
# path: the D3D12 debug layer is a development aid, DirectML/onnxruntime are
# the NNE inference runtime, Aftermath is NVIDIA crash-dump support, msquic is
# HTTP/3 transport, and dbghelp is a symbol helper (Windows has its own).
ENGINE_EXTRAS = (
    "Windows/WiesbadenSurvivors2/Binaries/Win64/D3D12/x64/d3d12SDKLayers.dll",
    "Windows/WiesbadenSurvivors2/Binaries/Win64/DML/x64/DirectML.dll",
    "Windows/Engine/Plugins/NNE/NNERuntimeORT/Binaries/ThirdParty/Onnxruntime/Win64/onnxruntime.dll",
    "Windows/Engine/Binaries/ThirdParty/NVIDIA/NVaftermath/Win64/GFSDK_Aftermath_Lib.x64.dll",
    "Windows/Engine/Binaries/ThirdParty/MsQuic/v220/win64/msquic.dll",
    "Windows/Engine/Binaries/ThirdParty/DbgHelp/dbghelp.dll",
)

MANIFEST_LINE = re.compile(r"^([0-9a-fA-F]{64}) \*(.+)$")


def sha256_file(path):
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sync_runtime_helpers(release):
    """Copy the tracked LAN helpers into the staging root before packaging."""
    for name in RUNTIME_HELPERS:
        source = RUNTIME_HELPER_DIR / name
        if not source.is_file():
            raise SystemExit("runtime helper missing: %s" % source)
        shutil.copyfile(source, release / name)


def payload_files(release):
    """Every staged payload file, relative to the release root, sorted."""
    files = []
    for path in release.rglob("*"):
        if not path.is_file():
            continue
        relative = path.relative_to(release).as_posix()
        if relative.startswith("SHA256SUMS"):
            continue
        files.append(relative)
    return sorted(files)


def debug_files(release):
    """The PDB and SlateDebug files listed in the staged debug manifest."""
    manifest = release / "Windows" / "Manifest_DebugFiles_Win64.txt"
    if not manifest.is_file():
        raise SystemExit("debug manifest missing: %s" % manifest)
    files = []
    for line in manifest.read_text(encoding="utf-8-sig").splitlines():
        columns = line.split("\t", 1)
        if not columns or not columns[0].strip():
            continue
        relative = columns[0].strip().replace("\\", "/")
        if relative.startswith("/") or ".." in relative.split("/"):
            raise SystemExit("unsafe path in debug manifest: %s" % relative)
        files.append("Windows/" + relative)
    return sorted(files)


def split_payload(release):
    """Return (runtime, debug, engine_extras), checking the split is complete."""
    available = set(payload_files(release))
    debug = debug_files(release)
    extras = list(ENGINE_EXTRAS)
    split = debug + extras

    duplicates = sorted({name for name in split if split.count(name) > 1})
    if duplicates:
        raise SystemExit("file listed twice in split sets: %s" % ", ".join(duplicates))
    missing = [name for name in split if name not in available]
    if missing:
        raise SystemExit("split file missing from release: %s" % ", ".join(missing))
    runtime = sorted(available - set(split))
    if not runtime:
        raise SystemExit("runtime payload is empty")
    return runtime, debug, extras


def manifest_text(release, files):
    lines = ["%s *%s" % (sha256_file(release / name), name) for name in sorted(files)]
    return "\n".join(lines) + "\n"


def archive_directories(files):
    """Every parent directory of the payload, including the release root."""
    directories = {""}
    for name in files:
        parts = name.split("/")[:-1]
        for index in range(1, len(parts) + 1):
            directories.add("/".join(parts[:index]))
    return sorted(directories, key=lambda item: (item.count("/"), item))


def write_archive(path, release, files, manifest_name, manifest):
    """Write one archive whose bytes depend only on payload names and content.

    Reproducibility rules for every entry, including the payload that used to be
    copied with ``ZipFile.write``:

    * fixed timestamp (the ZIP epoch) instead of the source mtime,
    * normalised Unix attributes (``0644`` files, ``0755`` directories) and
      ``create_system`` 3, so neither the host OS nor the checkout mode leaks in,
    * one explicit compression method and level per entry,
    * fully sorted entry order (directories by depth then name, files by name).

    Two runs over an unchanged staged build therefore produce byte-identical
    archives, which keeps the documented SHA-256 values stable.
    """
    prefix = RELEASE_NAME + "/"
    stamp = (1980, 1, 1, 0, 0, 0)
    ordered = sorted(files)
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        # Explicit directory entries keep Info-ZIP from mistaking
        # ``Windows/WiesbadenSurvivors2`` for the adjacent ``...Survivors2.exe``.
        for directory in archive_directories(ordered):
            name = prefix + directory + ("/" if directory else "")
            info = zipfile.ZipInfo(name, date_time=stamp)
            info.create_system = 3
            info.external_attr = (0o40755 << 16) | 0x10
            info.compress_type = zipfile.ZIP_STORED
            archive.writestr(info, b"")
        for name in ordered:
            info = zipfile.ZipInfo(prefix + name, date_time=stamp)
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, (release / name).read_bytes(), compresslevel=9)
        info = zipfile.ZipInfo(prefix + manifest_name, date_time=stamp)
        info.create_system = 3
        info.external_attr = 0o100644 << 16
        info.compress_type = zipfile.ZIP_DEFLATED
        archive.writestr(info, manifest, compresslevel=9)


def read_manifest(archive, manifest_name):
    entries = {}
    name = "%s/%s" % (RELEASE_NAME, manifest_name)
    try:
        text = archive.read(name).decode("utf-8")
    except KeyError:
        raise SystemExit("%s is missing %s" % (archive.filename, name))
    for line in text.splitlines():
        if not line.strip():
            continue
        match = MANIFEST_LINE.match(line)
        if not match:
            raise SystemExit("%s: malformed manifest line: %r" % (archive.filename, line))
        digest, relative = match.groups()
        if relative in entries:
            raise SystemExit("%s: duplicate manifest entry: %s" % (archive.filename, relative))
        entries[relative] = digest.lower()
    return entries


def verify_archive(path, release, files, manifest_name):
    if not path.is_file():
        raise SystemExit("archive missing: %s" % path)
    with zipfile.ZipFile(path) as archive:
        broken = archive.testzip()
        if broken:
            raise SystemExit("%s: corrupt member %s" % (path.name, broken))
        names = archive.namelist()
        if len(names) != len(set(names)):
            raise SystemExit("%s: duplicate ZIP entries" % path.name)
        for name in names:
            if name.startswith("/") or ".." in name.split("/"):
                raise SystemExit("%s: unsafe ZIP entry %s" % (path.name, name))
        prefix = RELEASE_NAME + "/"
        outside = sorted(name for name in names if not name.startswith(prefix))
        if outside:
            raise SystemExit("%s: entries outside %s: %s" % (path.name, prefix, outside))
        required_dirs = {
            prefix + directory + ("/" if directory else "")
            for directory in archive_directories(files)
        }
        present_dirs = {name for name in names if name.endswith("/")}
        missing_dirs = sorted(required_dirs - present_dirs)
        if missing_dirs:
            raise SystemExit("%s: missing directory entries: %s" % (path.name, missing_dirs))
        manifest_entry = prefix + manifest_name
        payload = {
            name[len(prefix):]
            for name in names
            if name != manifest_entry and not name.endswith("/")
        }
        expected = set(files)
        if payload != expected:
            missing = sorted(expected - payload)
            extra = sorted(payload - expected)
            raise SystemExit(
                "%s payload mismatch: missing=%s extra=%s"
                % (path.name, missing, extra)
            )
        entries = read_manifest(archive, manifest_name)
        if set(entries) != expected:
            raise SystemExit(
                "%s manifest mismatch: missing=%s extra=%s"
                % (path.name, sorted(expected - set(entries)), sorted(set(entries) - expected))
            )
        for relative, digest in entries.items():
            actual = hashlib.sha256()
            with archive.open(prefix + relative) as handle:
                for chunk in iter(lambda: handle.read(1024 * 1024), b""):
                    actual.update(chunk)
            if actual.hexdigest() != digest:
                raise SystemExit("%s: hash mismatch for %s" % (path.name, relative))
        # The manifest alone cannot prove that the archive belongs to the
        # staging folder named on the command line: an old archive and an old
        # staging folder would validate against each other.  Every member has
        # to match the staged file byte for byte as well.
        if release is not None:
            staged_release = Path(release)
            for relative, digest in entries.items():
                staged = staged_release / relative
                if not staged.is_file():
                    raise SystemExit("%s: staged file missing for %s" % (path.name, relative))
                if sha256_file(staged) != digest:
                    raise SystemExit("%s: staged hash mismatch for %s" % (path.name, relative))
        return len(files), sum(info.file_size for info in archive.infolist()), path.stat().st_size


def archive_paths(dist, version=None):
    version = VERSION if version is None else version
    return (
        dist / ("WiesbadenSurvivors2-%s.zip" % version),
        dist / ("WiesbadenSurvivors2-%s-debug-symbols.zip" % version),
        dist / ("WiesbadenSurvivors2-%s-engine-extras.zip" % version),
    )


def outer_sha_text(entries):
    """Format outer checksum lines (name, digest) with LF line endings."""
    return "".join("%s *%s\n" % (digest.upper(), name) for name, digest in entries)


def write_outer_sha(path, archives):
    entries = [(item.name, sha256_file(item)) for item in archives]
    # Force LF: a CRLF checksum file makes ``sha256sum -c`` look for ``*.zip\r``
    # on Windows shells that do not strip the carriage return.
    with path.open("w", encoding="ascii", newline="\n") as handle:
        handle.write(outer_sha_text(entries))


def verify_outer_sha(path, archives):
    if not path.is_file():
        raise SystemExit("outer checksum missing: %s" % path)
    lines = [line for line in path.read_text(encoding="ascii").splitlines() if line.strip()]
    expected = {
        item.name: sha256_file(item).lower()
        for item in archives
    }
    if len(lines) != len(archives):
        raise SystemExit("%s: expected %d lines, found %d" % (path.name, len(archives), len(lines)))
    seen = set()
    for line in lines:
        match = MANIFEST_LINE.match(line)
        if not match:
            raise SystemExit("%s: malformed line: %r" % (path.name, line))
        digest, name = match.groups()
        if name not in expected:
            raise SystemExit("%s: unexpected archive %s" % (path.name, name))
        if name in seen:
            raise SystemExit("%s: duplicate archive %s" % (path.name, name))
        seen.add(name)
        if digest.lower() != expected[name]:
            raise SystemExit("%s: hash mismatch for %s" % (path.name, name))
    if seen != set(expected):
        raise SystemExit("%s: missing archives %s" % (path.name, sorted(set(expected) - seen)))


def verify_staged_manifest(release):
    """Require the staged manifest to cover every staged payload file exactly."""
    release = Path(release)
    path = release / RUNTIME_MANIFEST
    if not path.is_file():
        raise SystemExit("staged manifest missing: %s (run the packager without --verify)" % path)
    entries = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        match = MANIFEST_LINE.match(line)
        if not match:
            raise SystemExit("%s: malformed manifest line: %r" % (path, line))
        digest, name = match.groups()
        if name in entries:
            raise SystemExit("%s: duplicate manifest entry: %s" % (path, name))
        entries[name] = digest.lower()
    files = payload_files(release)
    missing = sorted(set(files) - set(entries))
    extra = sorted(set(entries) - set(files))
    if missing or extra:
        raise SystemExit(
            "%s does not cover the staged payload: missing=%s extra=%s"
            % (path, missing, extra))
    for name, digest in entries.items():
        if sha256_file(release / name) != digest:
            raise SystemExit("%s: hash mismatch for %s" % (path, name))
    return len(files)


def complete_release_version(dist, version):
    """True when ``Dist`` holds all four archives for ``version``."""
    return all(path.is_file() for path in
               archive_paths(dist, version) + (dist / ("WiesbadenSurvivors2-%s.sha256" % version),))


def configured_project_version():
    """``ProjectVersion`` from Config/DefaultGame.ini, or None."""
    parser = configparser.RawConfigParser(strict=False, interpolation=None)
    try:
        parser.read(str(ROOT / "Config" / "DefaultGame.ini"), encoding="utf-8-sig")
    except (configparser.Error, OSError):
        return None
    # UE sections keep their leading slash; compare loosely so a formatting
    # change in the ini cannot silently disable the lookup.
    for section in parser.sections():
        if section.lstrip("/").lower() != "script/enginesettings.generalprojectsettings":
            continue
        for option in parser.options(section):
            if option.lower() == "projectversion":
                return parser.get(section, option).strip() or None
    return None


def newest_packaged_version(dist=None):
    """Version the docs describe: the configured one, else the newest complete release."""
    dist = Path(dist) if dist else DEFAULT_DIST
    configured = configured_project_version()
    if configured and complete_release_version(dist, configured):
        return configured
    prefix, suffix = "WiesbadenSurvivors2-", ".zip"
    newest = None
    for main in dist.glob(prefix + "*" + suffix):
        name = main.name
        if "-debug-symbols" in name or "-engine-extras" in name:
            continue
        version = name[len(prefix):-len(suffix)]
        if not version or not complete_release_version(dist, version):
            continue
        if newest is None or main.stat().st_mtime > newest[1]:
            newest = (version, main.stat().st_mtime)
    return newest[0] if newest else None


def dist_artifact_files(dist=None):
    dist = Path(dist) if dist else DEFAULT_DIST
    return list(archive_paths(dist)) + [dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION)]


DOC_ARTIFACT_BEGIN = "<!-- DIST_ARTIFACTS:BEGIN -->"
DOC_ARTIFACT_END = "<!-- DIST_ARTIFACTS:END -->"
DOCUMENTED_FILES = ("README.md", "AGENTS.md", "Docs/LAN_VALIDATION_RUNBOOK.md")
# Release notes repeat the archive hashes for the tester.  A version listed here
# must ship its notes: a missing file fails the gate instead of being skipped.
RELEASE_NOTES = {"0.6.0-Beta1": "Docs/Release-0.6.0-Beta1.md"}


def release_notes_for(version):
    """Documented files that become mandatory for one release version."""
    name = RELEASE_NOTES.get(version)
    return (ROOT / name,) if name else ()


def documented_artifacts(path):
    """Parse the machine-checked DIST_ARTIFACTS block of one document."""
    text = Path(path).read_text(encoding="utf-8")
    if text.count(DOC_ARTIFACT_BEGIN) != 1 or text.count(DOC_ARTIFACT_END) != 1:
        raise ValueError("%s: expected exactly one %s ... %s block"
                         % (path, DOC_ARTIFACT_BEGIN, DOC_ARTIFACT_END))
    block = text.split(DOC_ARTIFACT_BEGIN, 1)[1].split(DOC_ARTIFACT_END, 1)[0]
    entries = {}
    for raw in block.splitlines():
        line = raw.strip()
        if not line or line.startswith("```"):
            continue
        line = line.strip("`")
        match = re.match(r"^([0-9A-Fa-f]{64})\s+(\d+)\s+(\S+)$", line)
        if not match:
            raise ValueError("%s: malformed DIST_ARTIFACTS line: %r" % (path, line))
        digest, size, name = match.groups()
        if name in entries:
            raise ValueError("%s: duplicate DIST_ARTIFACTS entry: %s" % (path, name))
        entries[name] = (digest.lower(), int(size))
    if not entries:
        raise ValueError("%s: DIST_ARTIFACTS block is empty" % path)
    return entries


INLINE_CLAIM = re.compile(
    r"`Dist/(?P<name>[^`/\s]+)`\s*[\u2014\u2013-]\s*(?P<size>\d{1,3}(?:,\d{3})*|\d+)"
    r"\s+bytes,\s*SHA-?256\s*`(?P<digest>[0-9A-Fa-f]{64})`"
)


def documented_inline_claims(path):
    """Parse ``Dist/<file> — <bytes> bytes, SHA-256 <hash>`` claims in one document.

    The release-run section quotes artifact hashes outside the machine-checked
    block; each such claim must name a real Dist file with the documented size
    and hash.  The same artifact may be quoted twice with equal values, but two
    different claims for one artifact are ambiguous and rejected.
    """
    entries = {}
    for number, line in enumerate(Path(path).read_text(encoding="utf-8").splitlines(), 1):
        for match in INLINE_CLAIM.finditer(line):
            name = match.group("name")
            claim = (match.group("digest").lower(), int(match.group("size").replace(",", "")))
            if name in entries and entries[name] != claim:
                raise ValueError("%s:%d: conflicting inline claims for %s" % (path, number, name))
            entries[name] = claim
    return entries


def load_release_asset_manifest(path):
    """Read GitHub release asset metadata into name -> (sha256, size).

    Accepts the raw GitHub release JSON (``assets`` list with ``digest`` and
    ``size``) or a simple mapping with ``sha256``/``digest`` and ``size``.
    """
    try:
        data = json.loads(Path(path).read_text(encoding="utf-8-sig"))
    except (OSError, ValueError) as error:
        raise ValueError("cannot read release asset manifest %s: %s" % (path, error))
    entries = {}
    if isinstance(data, dict) and isinstance(data.get("assets"), list):
        for item in data["assets"]:
            if not isinstance(item, dict):
                raise ValueError("release asset manifest has a non-object asset")
            name = item.get("name")
            digest = str(item.get("digest") or "")
            size = item.get("size")
            if digest.lower().startswith("sha256:"):
                digest = digest.split(":", 1)[1]
            if not isinstance(name, str) or not re.fullmatch(r"[0-9A-Fa-f]{64}", digest):
                raise ValueError("release asset manifest has an invalid asset %r" % (name,))
            if not isinstance(size, int) or size < 0:
                raise ValueError("release asset manifest has an invalid size for %r" % (name,))
            entries[name] = (digest.lower(), size)
        return entries
    if isinstance(data, dict):
        for name, item in data.items():
            if not isinstance(item, dict):
                raise ValueError("release asset manifest has an invalid entry %r" % (name,))
            digest = str(item.get("sha256") or item.get("digest") or "")
            if digest.lower().startswith("sha256:"):
                digest = digest.split(":", 1)[1]
            size = item.get("size")
            if not re.fullmatch(r"[0-9A-Fa-f]{64}", digest) or not isinstance(size, int) or size < 0:
                raise ValueError("release asset manifest has an invalid entry %r" % (name,))
            entries[name] = (digest.lower(), size)
        return entries
    raise ValueError("release asset manifest has an unsupported shape")


def manifest_artifact_entries(manifest):
    """Map documented Dist names onto release asset metadata; returns (actual, problems)."""
    required = [item.name for item in dist_artifact_files()]
    actual = {}
    problems = []
    for name in required:
        if name in manifest:
            actual[name] = manifest[name]
            continue
        windows = manifest.get("WiesbadenSurvivors2-%s-Windows-x64.zip" % VERSION)
        if name == "WiesbadenSurvivors2-%s.zip" % VERSION and windows:
            actual[name] = windows
            continue
        debug = manifest.get("WiesbadenSurvivors2-%s-debug-symbols.zip" % VERSION)
        engine = manifest.get("WiesbadenSurvivors2-%s-engine-extras.zip" % VERSION)
        if name == "WiesbadenSurvivors2-%s.sha256" % VERSION and windows and debug and engine:
            raw = outer_sha_text([
                ("WiesbadenSurvivors2-%s.zip" % VERSION, windows[0]),
                ("WiesbadenSurvivors2-%s-debug-symbols.zip" % VERSION, debug[0]),
                ("WiesbadenSurvivors2-%s-engine-extras.zip" % VERSION, engine[0]),
            ]).encode("ascii")
            actual[name] = (hashlib.sha256(raw).hexdigest(), len(raw))
            continue
        problems.append("artifact missing in release manifest: %s" % name)
    return actual, problems


def check_documented_artifacts(documents=None, dist=None, asset_manifest=None):
    """Every documented hash/size must match the real artifact; returns problems."""
    dist = Path(dist) if dist else DEFAULT_DIST
    if documents:
        documents = [Path(item) for item in documents]
    else:
        documents = [ROOT / name for name in DOCUMENTED_FILES]
        documents += list(release_notes_for(VERSION))
    if asset_manifest is None:
        asset_manifest = os.environ.get("WS2_DOC_ARTIFACT_MANIFEST")
    problems = []
    if asset_manifest:
        try:
            manifest = load_release_asset_manifest(asset_manifest)
        except ValueError as error:
            return [str(error)]
        actual, manifest_problems = manifest_artifact_entries(manifest)
        problems.extend(manifest_problems)
        if problems:
            return problems
    else:
        artifacts = dist_artifact_files(dist)
        actual = {}
        for artifact in artifacts:
            if not artifact.is_file():
                problems.append("artifact missing in Dist: %s (package it first)" % artifact)
                continue
            actual[artifact.name] = (sha256_file(artifact), artifact.stat().st_size)
        if problems:
            return problems
    for document in documents:
        try:
            entries = documented_artifacts(document)
        except (OSError, ValueError) as error:
            problems.append(str(error))
            continue
        missing = sorted(set(actual) - set(entries))
        extra = sorted(set(entries) - set(actual))
        if missing:
            problems.append("%s: missing documented artifacts: %s"
                            % (document, ", ".join(missing)))
        if extra:
            problems.append("%s: documents unknown artifacts: %s"
                            % (document, ", ".join(extra)))
        for name in sorted(set(actual) & set(entries)):
            digest, size = entries[name]
            real_digest, real_size = actual[name]
            if digest != real_digest:
                problems.append("%s: hash mismatch for %s: documented %s, actual %s"
                                % (document, name, digest.upper(), real_digest.upper()))
            if size != real_size:
                problems.append("%s: byte size mismatch for %s: documented %d, actual %d"
                                % (document, name, size, real_size))
        try:
            claims = documented_inline_claims(document)
        except (OSError, ValueError) as error:
            problems.append(str(error))
            continue
        for name in sorted(claims):
            digest, size = claims[name]
            if name not in entries:
                problems.append("%s: inline claim for %s is not in the DIST_ARTIFACTS block"
                                % (document, name))
                continue
            real_digest, real_size = actual[name]
            if digest != real_digest:
                problems.append("%s: inline hash mismatch for %s: documented %s, actual %s"
                                % (document, name, digest.upper(), real_digest.upper()))
            if size != real_size:
                problems.append("%s: inline byte size mismatch for %s: documented %d, actual %d"
                                % (document, name, size, real_size))
    return problems


def check_reproducible(release, dist):
    """Repack a drifted copy at another path and require identical hashes."""
    release = Path(release)
    dist = Path(dist)
    reference = dist_artifact_files(dist)
    missing = [item.name for item in reference if not item.is_file()]
    if missing:
        raise SystemExit("package the release first; missing in Dist: %s" % ", ".join(missing))
    with tempfile.TemporaryDirectory(prefix="ws2-repack-") as temp:
        copy = Path(temp) / "copy" / RELEASE_NAME
        shutil.copytree(release, copy)
        drifted = 1234567890
        for path in copy.rglob("*"):
            if path.is_file():
                os.utime(path, (drifted, drifted))
        out = Path(temp) / "dist"
        out.mkdir()
        package_release(copy, out)
        problems = []
        for rebuilt in dist_artifact_files(out):
            expected = dist / rebuilt.name
            if not expected.is_file():
                problems.append("reference artifact missing: %s" % expected)
                continue
            rebuilt_hash = sha256_file(rebuilt)
            expected_hash = sha256_file(expected)
            matched = True
            if rebuilt_hash != expected_hash:
                matched = False
                problems.append("%s: repacked hash %s differs from Dist %s (source mtimes changed)"
                                % (rebuilt.name, rebuilt_hash.upper(), expected_hash.upper()))
            if rebuilt.stat().st_size != expected.stat().st_size:
                matched = False
                problems.append("%s: repacked size %d differs from Dist %d"
                                % (rebuilt.name, rebuilt.stat().st_size, expected.stat().st_size))
            if matched:
                print("PASS  reproducible  %s" % rebuilt.name)
        if problems:
            for problem in problems:
                print("REPRODUCIBLE_FAILED: %s" % problem, file=sys.stderr)
            return 1
    print("REPRODUCIBLE_OK source=%s (copy at another path, all mtimes changed)" % release)
    return 0


def package_release(release, dist):
    """Write the staged manifest, the three deterministic archives and the outer sha."""
    release = Path(release)
    dist = Path(dist)
    if not (release / "Windows").is_dir():
        raise SystemExit("staged release not found: %s" % release)
    sync_runtime_helpers(release)
    # Keep the staged folder's own manifest complete as well, so a direct
    # ``sha256sum -c SHA256SUMS.txt`` there also covers the LAN helpers.
    with (release / RUNTIME_MANIFEST).open("w", encoding="utf-8", newline="\n") as handle:
        handle.write(manifest_text(release, payload_files(release)))
    runtime, debug, extras = split_payload(release)
    archives = archive_paths(dist)
    dist.mkdir(parents=True, exist_ok=True)
    for archive, files, name in zip(
            archives, (runtime, debug, extras),
            (RUNTIME_MANIFEST, DEBUG_MANIFEST, ENGINE_MANIFEST)):
        write_archive(archive, release, files, name, manifest_text(release, files))
    outer = dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION)
    write_outer_sha(outer, archives)
    return runtime, debug, extras, archives, outer


def local_staging_override(path=None):
    """Return the staging path from Tools/release_paths.local.json, if present.

    The file stays untracked (see .gitignore); it lets the gates run without
    arguments on a machine whose staged build lives outside the repository.
    """
    path = Path(path) if path is not None else Path(__file__).resolve().parent / "release_paths.local.json"
    if not path.is_file():
        return None
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        raise SystemExit("cannot read %s: %s" % (path, exc))
    staging = data.get("staging") if isinstance(data, dict) else None
    if staging is not None and not isinstance(staging, str):
        raise SystemExit("%s: 'staging' must be a path string" % path)
    if isinstance(staging, str) and not staging.strip():
        return None
    return staging or None


def main():
    global RELEASE_NAME, VERSION
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--release-dir", type=Path, default=None,
                        help="staged release folder; defaults to Dist/Release-<version>, then "
                             "to 'staging' in Tools/release_paths.local.json when that "
                             "untracked file exists")
    parser.add_argument("--dist-dir", type=Path, default=DEFAULT_DIST)
    parser.add_argument("--release-name", default=None,
                        help="ZIP root folder (default: Release-<version>)")
    parser.add_argument("--version", default=None,
                        help="archive version suffix; --check-docs infers the newest "
                             "complete release in Dist when it is omitted (default: %s)" % VERSION)
    parser.add_argument("--verify", action="store_true", help="verify existing archives only")
    parser.add_argument("--check-docs", action="store_true",
                        help="compare the documented DIST_ARTIFACTS hashes/sizes and inline "
                             "Dist hash claims in README.md, AGENTS.md and "
                             "Docs/LAN_VALIDATION_RUNBOOK.md with Dist")
    parser.add_argument("--asset-manifest", default=os.environ.get("WS2_DOC_ARTIFACT_MANIFEST"),
                        help="GitHub release asset metadata JSON to verify the docs against "
                             "instead of local Dist files (default: WS2_DOC_ARTIFACT_MANIFEST)")
    parser.add_argument("--check-reproducible", action="store_true",
                        help="repack a copy of the staged release at another path with changed "
                             "mtimes and require the same archive hashes as Dist")
    args = parser.parse_args()

    # Every mode describes the release Dist actually holds.  A bare
    # ``--verify`` or ``--check-reproducible`` must never silently keep checking
    # an older hard-coded version, and a default staging path that belongs to a
    # different version has to fail loudly instead of reporting a false green.
    if args.version is not None:
        VERSION = args.version.strip()
    else:
        VERSION = newest_packaged_version() or VERSION
    RELEASE_NAME = (args.release_name or "Release-%s" % VERSION).strip()
    if not re.fullmatch(r"[A-Za-z0-9._-]+", RELEASE_NAME):
        parser.error("--release-name must be a single safe path component")
    if not re.fullmatch(r"[A-Za-z0-9._-]+", VERSION):
        parser.error("--version must contain only letters, digits, dot, underscore or hyphen")

    if args.check_docs:
        documents = [ROOT / name for name in DOCUMENTED_FILES]
        documents += list(release_notes_for(VERSION))
        problems = check_documented_artifacts(documents=documents, asset_manifest=args.asset_manifest)
        if problems:
            for problem in problems:
                print("DOC_ARTIFACTS_FAILED: %s" % problem, file=sys.stderr)
            return 1
        claims = sum(len(documented_inline_claims(document)) for document in documents)
        source = ("release asset manifest" if args.asset_manifest else "Dist")
        print("PASS  docs  %d %s artifacts match %s; %d inline claims match"
              % (len(dist_artifact_files()), source, ", ".join(str(document.relative_to(ROOT))
                                                        for document in documents), claims))
        print("DOC_ARTIFACTS_OK")
        return 0

    staging = (args.release_dir or os.environ.get("WS2_RELEASE_DIR")
               or local_staging_override() or (DEFAULT_DIST / RELEASE_NAME))
    release = Path(staging).resolve()
    dist = args.dist_dir.resolve()
    if not (release / "Windows").is_dir():
        raise SystemExit("staged release %s not found (%s); pass --release-dir, set "
                         "WS2_RELEASE_DIR, or write Tools/release_paths.local.json for the "
                         "staging of version %s" % (RELEASE_NAME, release, VERSION))
    if release.name != RELEASE_NAME:
        raise SystemExit("staged release %s does not belong to version %s (expected folder %s); "
                         "pass --release-name/--version for the release Dist holds"
                         % (release, VERSION, RELEASE_NAME))

    if args.verify:
        staged = verify_staged_manifest(release)
        runtime, debug, extras = split_payload(release)
        archives = archive_paths(dist)
        results = [
            verify_archive(archives[0], release, runtime, RUNTIME_MANIFEST),
            verify_archive(archives[1], release, debug, DEBUG_MANIFEST),
            verify_archive(archives[2], release, extras, ENGINE_MANIFEST),
        ]
        verify_outer_sha(dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION), archives)
        print("PASS  staged manifest  files=%d" % staged)
        for archive, (count, raw, packed) in zip(archives, results):
            print("PASS  %s  files=%d raw=%s zip=%s" % (archive.name, count, human(raw), human(packed)))
        print("PASS  %s" % (dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION)).name)
        return 0

    if args.check_reproducible:
        return check_reproducible(release, dist)

    runtime, debug, extras, archives, outer = package_release(release, dist)
    for archive, files in zip(archives, (runtime, debug, extras)):
        print("WROTE %s  files=%d  zip=%s" % (archive.name, len(files), human(archive.stat().st_size)))
    print("WROTE %s" % outer.name)
    print("main payload: %d files (%s), split: %d debug + %d engine extras"
          % (len(runtime), human(sum((release / name).stat().st_size for name in runtime)),
             len(debug), len(extras)))
    print("verify with: python Tools/package_windows_release.py --verify")
    print("check docs: python Tools/package_windows_release.py --check-docs")
    return 0


def human(size):
    return "%.1f MiB" % (size / (1024.0 * 1024.0))


if __name__ == "__main__":
    sys.exit(main())
