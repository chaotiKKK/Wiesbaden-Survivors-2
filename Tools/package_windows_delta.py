"""Build a deterministic Windows delta archive between two staged releases.

The delta contains only new or changed runtime payload files plus removed-file
records in ``WS2_DELTA.json``.  Full-package consumers keep working unchanged;
the update service picks the delta when the installed base version matches and
the delta is smaller than the full archive.

The archive name for a GitHub release asset is::

    WiesbadenSurvivors2-<base>-to-<target>-Windows-x64-delta.zip

The delta is applied to an extracted release folder (the folder that holds
``Windows`` and ``SHA256SUMS.txt``) by ``Apply-WS2Update.ps1``, which the update
service writes next to the verified download.

Usage::

    python Tools/package_windows_delta.py \
        --base Dist/Release-1.1.43 --target Dist/Release-1.1.44 \
        --from 1.1.43 --to 1.1.44 \
        --output Dist/WiesbadenSurvivors2-1.1.43-to-1.1.44-Windows-x64-delta.zip
"""

import argparse
import hashlib
import json
import os
import re
import sys
import tempfile
import zipfile
from pathlib import Path

FORMAT = "ws2-delta-1"
MANIFEST_NAME = "WS2_DELTA.json"
VERSION_RE = re.compile(r"^[0-9A-Za-z._-]+$")
FIXED_STAMP = (1980, 1, 1, 0, 0, 0)


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def delta_asset_name(base_version, target_version):
    return "WiesbadenSurvivors2-%s-to-%s-Windows-x64-delta.zip" % (base_version, target_version)


def runtime_files(release):
    """Runtime payload names (without the runtime manifest), sorted.

    Real staged releases use the same split as the Windows packager, so PDBs,
    debug symbols and optional engine extras never enter a runtime delta. A
    runtime-only folder extracted from a published ZIP carries the debug
    manifest but not the split files, so only files that actually exist are
    filtered instead of requiring the full split.
    """
    release = Path(release)
    if (release / "Windows" / "Manifest_DebugFiles_Win64.txt").is_file():
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        import package_windows_release as release_pkg

        available = set(release_pkg.payload_files(release))
        split = set(release_pkg.debug_files(release)) | set(release_pkg.ENGINE_EXTRAS)
        runtime = sorted(available - split)
        if not runtime:
            raise SystemExit("runtime payload is empty: %s" % release)
        return runtime
    files = []
    for path in release.rglob("*"):
        if not path.is_file():
            continue
        relative = path.relative_to(release).as_posix()
        if relative.startswith("SHA256SUMS"):
            continue
        if any(part.lower() == "saved" for part in relative.split("/")):
            continue
        files.append(relative)
    return sorted(files)


def manifest_bytes(release, files):
    lines = [
        "%s *%s" % (sha256_file(Path(release) / name), name)
        for name in sorted(files)
    ]
    return ("\n".join(lines) + ("\n" if lines else "")).encode("utf-8")


def snapshot(release):
    """Map every runtime install-relative path to (bytes, digest, size)."""
    release = Path(release)
    if not (release / "Windows").is_dir():
        raise SystemExit("release folder has no Windows payload: %s" % release)
    files = runtime_files(release)
    if not files:
        raise SystemExit("runtime payload is empty: %s" % release)
    entries = {}
    for name in files:
        data = (release / name).read_bytes()
        entries[name] = (data, sha256_bytes(data), len(data))
    manifest = manifest_bytes(release, files)
    entries["SHA256SUMS.txt"] = (manifest, sha256_bytes(manifest), len(manifest))
    return entries


def build_manifest(base_release, target_release, base_version, target_version):
    if not VERSION_RE.fullmatch(base_version) or not VERSION_RE.fullmatch(target_version):
        raise SystemExit("invalid version string")
    if base_version == target_version:
        raise SystemExit("base and target versions must differ")
    base = snapshot(base_release)
    target = snapshot(target_release)
    changed = []
    removed = []
    for name in sorted(set(base) | set(target)):
        before = base.get(name)
        after = target.get(name)
        if after is None:
            removed.append({"path": name, "sha256": before[1], "size": before[2]})
        elif before is None:
            changed.append({"path": name, "base_sha256": None, "sha256": after[1], "size": after[2]})
        elif before[1] != after[1]:
            changed.append({"path": name, "base_sha256": before[1], "sha256": after[1], "size": after[2]})
    if not changed and not removed:
        raise SystemExit("releases have identical runtime payloads")
    manifest = {
        "format": FORMAT,
        "base_version": base_version,
        "target_version": target_version,
        "asset_name": delta_asset_name(base_version, target_version),
        "files": changed,
        "removed": removed,
    }
    return manifest, target


def build_delta(base_release, target_release, base_version, target_version, output):
    manifest, target = build_manifest(base_release, target_release, base_version, target_version)
    output = Path(output)
    output.parent.mkdir(parents=True, exist_ok=True)
    manifest_data = (json.dumps(manifest, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode("utf-8")
    entries = [(entry["path"], target[entry["path"]][0]) for entry in manifest["files"]]
    entries.append((MANIFEST_NAME, manifest_data))
    entries.sort(key=lambda item: item[0])
    handle, temporary = tempfile.mkstemp(prefix=output.name + ".", suffix=".tmp", dir=str(output.parent))
    os.close(handle)
    try:
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            for name, data in entries:
                info = zipfile.ZipInfo(name, date_time=FIXED_STAMP)
                info.create_system = 3
                info.external_attr = 0o100644 << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                archive.writestr(info, data, compresslevel=9)
        os.replace(temporary, output)
    except BaseException:
        try:
            os.unlink(temporary)
        except OSError:
            pass
        raise
    return {
        "path": output,
        "size": output.stat().st_size,
        "sha256": sha256_file(output),
        "files": len(manifest["files"]),
        "removed": len(manifest["removed"]),
        "manifest": manifest,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--base", required=True, help="staged/base release folder")
    parser.add_argument("--target", required=True, help="staged/target release folder")
    parser.add_argument("--from", dest="base_version", required=True, help="installed base version")
    parser.add_argument("--to", dest="target_version", required=True, help="target release version")
    parser.add_argument("--output", required=True, help="delta zip to write")
    args = parser.parse_args(argv)
    result = build_delta(args.base, args.target, args.base_version, args.target_version, args.output)
    print("DELTA_WRITTEN path=%s base=%s target=%s files=%d removed=%d bytes=%d sha256=%s" % (
        result["path"], args.base_version, args.target_version, result["files"],
        result["removed"], result["size"], result["sha256"]))
    print("ASSET_NAME %s" % delta_asset_name(args.base_version, args.target_version))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
