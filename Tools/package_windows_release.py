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
"""

import argparse
import hashlib
import re
import shutil
import sys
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
    prefix = RELEASE_NAME + "/"
    # Fixed timestamps for the generated entries make repeated packaging of the
    # same staged build byte-identical.  Payload entries keep their source mtime.
    stamp = (1980, 1, 1, 0, 0, 0)
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        # Explicit directory entries keep Info-ZIP from mistaking
        # ``Windows/WiesbadenSurvivors2`` for the adjacent ``...Survivors2.exe``.
        for directory in archive_directories(files):
            name = prefix + directory + ("/" if directory else "")
            info = zipfile.ZipInfo(name, date_time=stamp)
            info.external_attr = (0o40755 << 16) | 0x10
            info.compress_type = zipfile.ZIP_STORED
            archive.writestr(info, b"")
        for name in files:
            if name in RUNTIME_HELPERS:
                # Tracked helpers are copied in on every package run.  Use a
                # fixed ZIP timestamp so their checkout/copy mtime cannot make
                # the archive non-reproducible.
                info = zipfile.ZipInfo(prefix + name, date_time=stamp)
                info.external_attr = 0o100644 << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                archive.writestr(info, (release / name).read_bytes())
            else:
                archive.write(release / name, prefix + name)
        info = zipfile.ZipInfo(prefix + manifest_name, date_time=stamp)
        info.external_attr = 0o100644 << 16
        info.compress_type = zipfile.ZIP_DEFLATED
        archive.writestr(info, manifest)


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
        return len(files), sum(info.file_size for info in archive.infolist()), path.stat().st_size


def archive_paths(dist):
    return (
        dist / ("WiesbadenSurvivors2-%s.zip" % VERSION),
        dist / ("WiesbadenSurvivors2-%s-debug-symbols.zip" % VERSION),
        dist / ("WiesbadenSurvivors2-%s-engine-extras.zip" % VERSION),
    )


def write_outer_sha(path, archives):
    lines = ["%s *%s" % (sha256_file(item).upper(), item.name) for item in archives]
    # Force LF: a CRLF checksum file makes ``sha256sum -c`` look for ``*.zip\r``
    # on Windows shells that do not strip the carriage return.
    with path.open("w", encoding="ascii", newline="\n") as handle:
        handle.write("\n".join(lines) + "\n")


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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--release-dir", type=Path, default=DEFAULT_RELEASE)
    parser.add_argument("--dist-dir", type=Path, default=DEFAULT_DIST)
    parser.add_argument("--verify", action="store_true", help="verify existing archives only")
    args = parser.parse_args()

    release = args.release_dir.resolve()
    dist = args.dist_dir.resolve()
    if not (release / "Windows").is_dir():
        raise SystemExit("staged release not found: %s" % release)

    sync_runtime_helpers(release)
    # Keep the staged folder's own manifest complete as well, so a direct
    # ``sha256sum -c SHA256SUMS.txt`` there also covers the LAN helpers.
    with (release / RUNTIME_MANIFEST).open("w", encoding="utf-8", newline="\n") as handle:
        handle.write(manifest_text(release, payload_files(release)))
    runtime, debug, extras = split_payload(release)
    main_zip, debug_zip, engine_zip = archive_paths(dist)
    archives = (main_zip, debug_zip, engine_zip)
    if args.verify:
        results = [
            verify_archive(main_zip, release, runtime, RUNTIME_MANIFEST),
            verify_archive(debug_zip, release, debug, DEBUG_MANIFEST),
            verify_archive(engine_zip, release, extras, ENGINE_MANIFEST),
        ]
        verify_outer_sha(dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION), archives)
        for archive, (count, raw, packed) in zip(archives, results):
            print("PASS  %s  files=%d raw=%s zip=%s" % (archive.name, count, human(raw), human(packed)))
        print("PASS  %s" % (dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION)).name)
        return 0

    dist.mkdir(parents=True, exist_ok=True)
    write_archive(main_zip, release, runtime, RUNTIME_MANIFEST, manifest_text(release, runtime))
    write_archive(debug_zip, release, debug, DEBUG_MANIFEST, manifest_text(release, debug))
    write_archive(engine_zip, release, extras, ENGINE_MANIFEST, manifest_text(release, extras))
    outer = dist / ("WiesbadenSurvivors2-%s.sha256" % VERSION)
    write_outer_sha(outer, archives)

    for archive, files in zip(archives, (runtime, debug, extras)):
        print("WROTE %s  files=%d  zip=%s" % (archive.name, len(files), human(archive.stat().st_size)))
    print("WROTE %s" % outer.name)
    print("main payload: %d files (%s), split: %d debug + %d engine extras"
          % (len(runtime), human(sum((release / name).stat().st_size for name in runtime)),
             len(debug), len(extras)))
    print("verify with: python Tools/package_windows_release.py --verify")
    return 0


def human(size):
    return "%.1f MiB" % (size / (1024.0 * 1024.0))


if __name__ == "__main__":
    sys.exit(main())
