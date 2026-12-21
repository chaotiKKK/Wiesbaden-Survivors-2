#!/usr/bin/env python3
"""Measure the Android download and enforce its size budget.

The Android APK is the download every player waits for. This tool splits the
versioned APK into its parts (embedded game data, native library, dex, rest),
splits the embedded game data into cooked asset folders when UnrealPak is
available, and fails when the APK grows beyond APK_BUDGET_BYTES.  Published
releases up to 1.1.54 keep their historical 350 MB budget; local --android-dir
builds and newer releases use the current 285 MB budget.

The check is read-only. It resolves the APK through the Android receipt
(``Dist/Android-<version>/android-package.json``) the same way
``check_android_release.py`` does.
"""

from __future__ import annotations

import argparse
import io
import json
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_DIST = ROOT / "Dist"
ARCHES = {"arm64-v8a": "arm64", "x86_64": "x64"}

# The published 1.1.54 APK is 323.310.655 bytes.  Rank 5 shrinks the local
# 1.1.54 build to 262.033.727 bytes (Meshy maps and fused textures at 1024,
# music at BINKA quality 40).  285 MB keeps about 23 MB headroom for one small
# content pack but stops a release that adds large audio or textures silently.
APK_BUDGET_BYTES = 285_000_000
APK_WARN_BYTES = 275_000_000
# Published releases stay accepted at the budget they shipped with.  Every
# version up to and including the immutable 1.1.54 APK (323.310.655 bytes)
# predates rank 5; a local --android-dir build and every newer release use the
# tighter budget above.
LEGACY_BUDGET = (350_000_000, 335_000_000)
LEGACY_LAST_VERSION = (1, 1, 54)


def _version_key(version: str) -> tuple[int, ...] | None:
    """Numeric version tuple (1.1.54 -> (1, 1, 54)); suffix letters are ignored."""
    parts = []
    for piece in str(version).split("."):
        match = re.match(r"^(\d+)", piece)
        if match is None:
            return None
        parts.append(int(match.group(1)))
    return tuple(parts) if parts else None


def budget_for_version(version: str, local_build: bool = False) -> tuple[int, int]:
    """Budget and warning threshold for a receipt version.

    Published versions up to and including 1.1.54 keep the historical
    350.000.000 / 335.000.000 byte limits; newer versions use the current
    285.000.000 / 275.000.000 budget.  An explicit --android-dir is a fresh
    local build and always uses the current budget, even when its test version
    equals a published release.  Unparseable version strings use the current
    budget.
    """
    if not local_build:
        key = _version_key(version)
        if key is not None and key <= LEGACY_LAST_VERSION:
            return LEGACY_BUDGET
    return APK_BUDGET_BYTES, APK_WARN_BYTES

OBB_ENTRY = "assets/main.obb.png"
UNREAL_PAK_CANDIDATES = (
    "D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealPak.exe",
    "C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealPak.exe",
)
LIST_LINE = re.compile(
    r'Display: "(?P<name>.*?)" offset: \d+, size: (?P<size>\d+) bytes, '
    r'hash: [0-9a-fA-F]+, compression: (?P<compression>\w+)'
)


def mb(number: int) -> str:
    """Decimal megabytes with an apostrophe thousands separator."""
    return ("%.1f" % (number / 1_000_000.0)).replace(".", ",")


def human(number: int) -> str:
    return "{:,}".format(number).replace(",", ".")


def resolve_apk(dist: Path, version: str | None = None,
                android_dir: Path | None = None) -> tuple[Path, dict]:
    """Find the packaged APK and its receipt.

    release_all runs this gate right after package_android.py, before the
    versioned upload name exists in Dist. The packaged APK therefore lives next
    to its receipt in the Android output directory; a versioned copy in Dist is
    accepted as well.
    """
    dist = Path(dist)
    if android_dir is not None:
        android_dir = Path(android_dir)
        receipt_path = android_dir / "android-package.json"
        if not receipt_path.is_file():
            raise SystemExit("DOWNLOAD_SIZE_FAILED: no Android receipt in %s" % android_dir)
    else:
        receipts = sorted(dist.glob("Android-*/android-package.json"),
                          key=lambda path: path.stat().st_mtime, reverse=True)
        if not receipts:
            raise SystemExit("DOWNLOAD_SIZE_FAILED: no Android receipt below %s" % dist)
        receipt_path = receipts[0]
        if version:
            receipt_path = next((path for path in receipts
                                 if path.parent.name == "Android-%s" % version), None)
            if receipt_path is None:
                raise SystemExit("DOWNLOAD_SIZE_FAILED: no Android receipt for version %s" % version)
    receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
    if version and str(receipt.get("version")) != str(version):
        raise SystemExit("DOWNLOAD_SIZE_FAILED: receipt %s names version %s, expected %s"
                         % (receipt_path, receipt.get("version"), version))
    arch = ARCHES.get(str(receipt.get("abi", "")))
    if arch is None:
        raise SystemExit("DOWNLOAD_SIZE_FAILED: unsupported ABI %r" % receipt.get("abi"))
    versioned = dist / ("WiesbadenSurvivors2-%s-Android-%s.apk" % (receipt["version"], arch))
    packaged = receipt_path.parent / ("WiesbadenSurvivors2-Android-%s.apk" % arch)
    # An explicit --android-dir is a local test build.  It must be measured
    # from that directory even when Dist holds a published APK of the same
    # version (rank 5 shrinks 1.1.54 before a new version is cut).
    if android_dir is not None and packaged.is_file():
        apk = packaged
    else:
        apk = versioned if versioned.is_file() else packaged
    if not apk.is_file():
        raise SystemExit("DOWNLOAD_SIZE_FAILED: missing APK %s (or %s)" % (versioned, packaged))
    if apk.stat().st_size != int(receipt["bytes"]):
        raise SystemExit("DOWNLOAD_SIZE_FAILED: %s is %d bytes, receipt says %s"
                         % (apk, apk.stat().st_size, receipt["bytes"]))
    return apk, receipt


def container_group(name: str) -> str:
    if name == OBB_ENTRY:
        return "embedded_game_data"
    if name.lower().endswith("libunreal.so"):
        return "unreal_library"
    if name.startswith("lib/"):
        return "other_native_libs"
    if re.fullmatch(r"classes\d*\.dex", name):
        return "dex"
    if name == "resources.arsc" or name.startswith("res/"):
        return "resources"
    return "other"


def apk_breakdown(apk: Path) -> dict:
    """Outer APK entries, grouped parts, and the embedded game data listing."""
    with zipfile.ZipFile(apk) as bundle:
        outer = [{"name": info.filename, "compressed": info.compress_size,
                  "raw": info.file_size, "group": container_group(info.filename)}
                 for info in bundle.infolist() if not info.is_dir()]
        parts: dict[str, dict[str, int]] = {}
        for entry in outer:
            slot = parts.setdefault(entry["group"], {"compressed": 0, "raw": 0})
            slot["compressed"] += entry["compressed"]
            slot["raw"] += entry["raw"]
        inner = []
        obb_bytes = 0
        if OBB_ENTRY in bundle.namelist():
            info = bundle.getinfo(OBB_ENTRY)
            obb_bytes = info.file_size
            data = bundle.read(OBB_ENTRY) if info.file_size <= 400_000_000 else b""
            try:
                with zipfile.ZipFile(io.BytesIO(data)) as cooked:
                    inner = [{"name": item.filename, "bytes": item.file_size}
                             for item in cooked.infolist() if not item.is_dir()]
            except zipfile.BadZipFile:
                inner = []
    return {"outer": outer, "parts": parts, "inner": inner, "obb_bytes": obb_bytes}


def find_unreal_pak(explicit: str | None = None) -> Path | None:
    choices = []
    if explicit:
        choices.append(explicit)
    for variable in ("WS2_UE_ROOT", "UE_ROOT"):
        value = __import__("os").environ.get(variable)
        if value:
            choices.append(str(Path(value) / "Engine/Binaries/Win64/UnrealPak.exe"))
    choices.extend(UNREAL_PAK_CANDIDATES)
    for choice in choices:
        if Path(choice).is_file():
            return Path(choice)
    return None


def staged_utoc(project: Path, receipt: dict) -> Path | None:
    texture = str(receipt.get("texture_format", ""))
    paks = Path(project) / "Saved/StagedBuilds" / ("Android_%s" % texture) / \
        "WiesbadenSurvivors2/Content/Paks"
    if not paks.is_dir():
        return None
    matches = sorted(paks.glob("WiesbadenSurvivors2*.utoc"))
    return matches[0] if matches else None


def extract_utoc(apk: Path, target_dir: Path) -> Path | None:
    """Copy the embedded .utoc out of the APK's game data for a read-only listing."""
    with zipfile.ZipFile(apk) as bundle:
        with bundle.open(OBB_ENTRY) as embedded:
            raw = embedded.read()
    try:
        with zipfile.ZipFile(io.BytesIO(raw)) as cooked:
            match = next((item for item in cooked.infolist()
                          if item.filename.lower().endswith(".utoc")
                          and "wiesbadensurvivors2" in Path(item.filename).name.lower()), None)
            if match is None:
                return None
            target = target_dir / Path(match.filename).name
            target.write_bytes(cooked.read(match))
            return target
    except zipfile.BadZipFile:
        return None


def parse_content_listing(text: str) -> list[dict]:
    entries = []
    for line in text.splitlines():
        match = LIST_LINE.search(line)
        if match:
            entries.append({"name": match.group("name"), "bytes": int(match.group("size")),
                            "compression": match.group("compression")})
    return entries


def content_group(name: str) -> str:
    path = name.lstrip("./")
    if path.startswith("WiesbadenSurvivors2/Content/Art/"):
        rest = path[len("WiesbadenSurvivors2/Content/Art/"):].split("/")
        return "Art/" + "/".join(rest[:2]) if len(rest) >= 2 else "Art/" + rest[0]
    if path.startswith("WiesbadenSurvivors2/Content/"):
        parts = path.split("/")
        return "Content/" + (parts[2] if len(parts) > 2 else parts[-1])
    if path.startswith("Engine/"):
        parts = path.split("/")
        return "Engine/" + "/".join(parts[1:3])
    if path.startswith("<"):
        return "shader_code"
    return "other"


def group_content(entries: list[dict]) -> dict[str, dict[str, int]]:
    groups: dict[str, dict[str, int]] = {}
    for entry in entries:
        slot = groups.setdefault(content_group(entry["name"]), {"bytes": 0, "stored": 0})
        slot["bytes"] += entry["bytes"]
        if entry["compression"] == "None":
            slot["stored"] += entry["bytes"]
    return groups


def list_content(utoc: Path, unreal_pak: Path, timeout: float = 180.0) -> list[dict]:
    completed = subprocess.run([str(unreal_pak), str(utoc), "-List"],
                               capture_output=True, text=True, timeout=timeout)
    return parse_content_listing(completed.stdout + completed.stderr)


def evaluate(size: int, budget: int = APK_BUDGET_BYTES, warn: int = APK_WARN_BYTES) -> str:
    if size > budget:
        return "fail"
    if size >= warn:
        return "warn"
    return "ok"


def build_report(version: str, apk: Path, receipt: dict, content_entries: list[dict] | None,
                 budget: int = APK_BUDGET_BYTES, warn: int = APK_WARN_BYTES) -> dict:
    breakdown = apk_breakdown(apk)
    report = {
        "version": version,
        "apk": str(apk),
        "bytes": apk.stat().st_size,
        "budget_bytes": budget,
        "warn_bytes": warn,
        "status": evaluate(apk.stat().st_size, budget, warn),
        "parts": breakdown["parts"],
        "embedded": breakdown["inner"],
        "content_groups": group_content(content_entries) if content_entries else {},
    }
    return report


def print_report(report: dict, top: int = 10) -> None:
    size = report["bytes"]
    budget = report["budget_bytes"]
    print("DOWNLOAD %s  Android  %s bytes (%s MB)  budget %s bytes (%s MB)  headroom %s MB"
          % (report["version"], human(size), mb(size), human(budget), mb(budget),
             mb(max(0, budget - size))))
    print("  APK container:")
    for group in sorted(report["parts"], key=lambda key: -report["parts"][key]["compressed"]):
        slot = report["parts"][group]
        print("    %-18s %14s bytes (%7s MB)  raw %s bytes"
              % (group, human(slot["compressed"]), mb(slot["compressed"]), human(slot["raw"])))
    embedded = sorted(report["embedded"], key=lambda item: -item["bytes"])
    if embedded:
        print("  embedded game data (%d entries):" % len(embedded))
        for item in embedded[:6]:
            print("    %14s bytes (%7s MB)  %s"
                  % (human(item["bytes"]), mb(item["bytes"]), item["name"]))
    groups = report.get("content_groups") or {}
    if groups:
        print("  cooked content by folder (from utoc listing):")
        for name in sorted(groups, key=lambda key: -groups[key]["bytes"])[:top]:
            slot = groups[name]
            print("    %7s MB  stored %7s MB  %s" % (mb(slot["bytes"]), mb(slot["stored"]), name))
    else:
        print("  cooked content: not listed (no UnrealPak or no utoc found)")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", help="release version; defaults to the newest Android receipt")
    parser.add_argument("--dist", type=Path, default=DEFAULT_DIST, help="Dist root")
    parser.add_argument("--android-dir", type=Path, default=None,
                        help="packaged Android output directory with android-package.json and the APK")
    parser.add_argument("--max-apk-mb", type=float, default=None,
                        help="override the budget in decimal megabytes")
    parser.add_argument("--unreal-pak", default=None, help="path to UnrealPak.exe for the content listing")
    parser.add_argument("--skip-content", action="store_true", help="do not split the cooked content")
    parser.add_argument("--json-out", type=Path, default=None, help="write the full report as JSON")
    parser.add_argument("--top", type=int, default=10, help="how many content folders to print")
    args = parser.parse_args(argv)

    if args.max_apk_mb is not None and args.max_apk_mb <= 0:
        raise SystemExit("DOWNLOAD_SIZE_FAILED: --max-apk-mb must be positive")

    apk, receipt = resolve_apk(args.dist, args.version, args.android_dir)
    version = str(receipt["version"])
    budget, warn = budget_for_version(version, local_build=args.android_dir is not None)
    if args.max_apk_mb is not None:
        budget = int(args.max_apk_mb * 1_000_000)
    content_entries: list[dict] | None = None
    if not args.skip_content:
        unreal_pak = find_unreal_pak(args.unreal_pak)
        utoc = staged_utoc(ROOT, receipt)
        temporary: tempfile.TemporaryDirectory | None = None
        try:
            if utoc is None:
                temporary = tempfile.TemporaryDirectory(prefix="ws2_utoc_")
                utoc = extract_utoc(apk, Path(temporary.name))
            if unreal_pak is None or utoc is None:
                print("NOTE  content listing skipped (unreal_pak=%s utoc=%s)"
                      % (unreal_pak is not None, utoc is not None))
            else:
                content_entries = list_content(utoc, unreal_pak)
                if not content_entries:
                    print("NOTE  content listing returned no entries for %s" % utoc)
        finally:
            if temporary is not None:
                temporary.cleanup()

    report = build_report(version, apk, receipt, content_entries, budget, warn)
    report["status"] = evaluate(report["bytes"], budget, warn)
    print_report(report, top=max(1, args.top))
    if args.json_out is not None:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")

    headroom = budget - report["bytes"]
    if report["status"] == "fail":
        print("DOWNLOAD_SIZE_OVER_BUDGET %s apk_bytes=%d budget_bytes=%d over_bytes=%d"
              % (version, report["bytes"], budget, -headroom), file=sys.stderr)
        return 1
    print("DOWNLOAD_SIZE_%s %s apk_bytes=%d budget_bytes=%d headroom_bytes=%d"
          % (report["status"].upper(), version, report["bytes"], budget, headroom))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
