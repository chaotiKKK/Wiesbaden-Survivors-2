#!/usr/bin/env python3
"""Bump the release version in the files the release tooling reads.

Usage:
    python Tools/bump_release.py --version 1.1.72
    python Tools/bump_release.py --version 1.1.72 --store-version 89
    python Tools/bump_release.py --check

``--version`` updates the game version, the Play Store version code and the
matching constants in the Python tooling in one step:

* Config/DefaultGame.ini (ProjectVersion, Tag)
* Config/Android/AndroidEngine.ini (VersionDisplayName, StoreVersion)
* Tools/check_android_arm64_device.py (docstring, DEFAULT_VERSION,
  DEFAULT_VERSION_CODE)
* Tools/test_check_android_arm64_device.py (version fixtures, version code
  fixtures; the battery level 88 is left alone)
* Docs/Plan-Naechstes-Release.md (version references)

The What's New table in Source/WS2Gameplay/Private/WS2WhatsNew.cpp carries
release prose, so this tool does not edit it. ``--check`` verifies that the
top What's New entry and all version files agree, and that the plan names the
current release.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SEMVER = re.compile(r"^\d+\.\d+\.\d+$")

DEFAULT_GAME = "Config/DefaultGame.ini"
ANDROID_ENGINE = "Config/Android/AndroidEngine.ini"
ANDROID_CHECK = "Tools/check_android_arm64_device.py"
ANDROID_CHECK_TEST = "Tools/test_check_android_arm64_device.py"
WHATS_NEW = "Source/WS2Gameplay/Private/WS2WhatsNew.cpp"
PLAN = "Docs/Plan-Naechstes-Release.md"


class BumpError(RuntimeError):
    pass


def fail(message: str) -> None:
    raise BumpError(message)


def read_text(path: Path) -> str:
    if not path.is_file():
        fail("required file is missing: %s" % path)
    with open(path, "r", encoding="utf-8", newline="") as handle:
        return handle.read()


def write_text(path: Path, text: str) -> None:
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(text)


def sub_once(text: str, pattern: str, replacement: str, label: str) -> str:
    updated, count = re.subn(pattern, replacement, text, flags=re.M)
    if count != 1:
        fail("%s: expected one match, found %d" % (label, count))
    return updated


def version_tuple(version: str) -> tuple[int, int, int]:
    if not SEMVER.match(version):
        fail("version must look like 1.2.3, got %r" % version)
    return tuple(int(part) for part in version.split("."))  # type: ignore[return-value]


def read_state(root: Path) -> dict[str, str]:
    game = read_text(root / DEFAULT_GAME)
    android = read_text(root / ANDROID_ENGINE)
    check = read_text(root / ANDROID_CHECK)
    notes = read_text(root / WHATS_NEW)

    def grab(text: str, pattern: str, label: str) -> str:
        match = re.search(pattern, text, re.M)
        if not match:
            fail("cannot read %s" % label)
        return match.group(1)

    version = grab(game, r"^ProjectVersion=(\d+\.\d+\.\d+)[ \t]*\r?$", "ProjectVersion")
    tag = grab(game, r"^Tag=v?(\d+\.\d+\.\d+)[ \t]*\r?$", "DefaultGame Tag")
    display = grab(android, r"^VersionDisplayName=(\d+\.\d+\.\d+)[ \t]*\r?$",
                   "VersionDisplayName")
    store_code = grab(android, r"^StoreVersion=(\d+)[ \t]*\r?$", "StoreVersion")
    check_version = grab(check, r'^DEFAULT_VERSION = "(\d+\.\d+\.\d+)"[ \t]*\r?$',
                         "DEFAULT_VERSION")
    check_code = grab(check, r'^DEFAULT_VERSION_CODE = "(\d+)"[ \t]*\r?$',
                      "DEFAULT_VERSION_CODE")
    top_note = grab(notes, r'TEXT\("(\d+\.\d+\.\d+)"\)', "top What's New entry")
    plan = read_text(root / PLAN)
    plan_release = grab(plan, r"Release (\d+\.\d+\.\d+)", "release version in the plan")
    return {
        "version": version,
        "tag": tag,
        "display": display,
        "store_code": store_code,
        "check_version": check_version,
        "check_code": check_code,
        "top_note": top_note,
        "plan_release": plan_release,
    }


def check_sync(root: Path) -> dict[str, str]:
    state = read_state(root)
    version = state["version"]
    problems = []
    if state["tag"] != version:
        problems.append("DefaultGame Tag is v%s, expected v%s" % (state["tag"], version))
    if state["display"] != version:
        problems.append("Android VersionDisplayName is %s, expected %s"
                        % (state["display"], version))
    if state["check_version"] != version:
        problems.append("check_android DEFAULT_VERSION is %s, expected %s"
                        % (state["check_version"], version))
    if state["check_code"] != state["store_code"]:
        problems.append("check_android DEFAULT_VERSION_CODE is %s, StoreVersion is %s"
                        % (state["check_code"], state["store_code"]))
    if state["top_note"] != version:
        problems.append("top What's New entry is %s, expected %s"
                        % (state["top_note"], version))
    if state["plan_release"] != version:
        problems.append("Docs/Plan-Naechstes-Release.md names Release %s, expected %s"
                        % (state["plan_release"], version))
    plan = read_text(root / PLAN)
    if "Version %s" % version not in plan:
        problems.append("Docs/Plan-Naechstes-Release.md does not mention `Version %s`"
                        % version)
    test_text = read_text(root / ANDROID_CHECK_TEST)
    if version not in test_text:
        problems.append("%s does not mention version %s" % (ANDROID_CHECK_TEST, version))
    expected = "expected %s (%s)" % (version, state["store_code"])
    if expected not in test_text:
        problems.append("%s does not check `%s`" % (ANDROID_CHECK_TEST, expected))
    if problems:
        fail("; ".join(problems))
    return state


def bump(root: Path, version: str, store_version: str | None = None) -> dict[str, str]:
    version_tuple(version)
    old = read_state(root)
    old_version = old["version"]
    old_code = int(old["store_code"])
    if version_tuple(version) <= version_tuple(old_version):
        fail("new version %s must be greater than current version %s"
             % (version, old_version))
    if store_version is None:
        new_code = old_code + 1
    else:
        if not str(store_version).isdigit():
            fail("--store-version must be a whole number, got %r" % store_version)
        new_code = int(store_version)
        if new_code <= old_code:
            fail("new StoreVersion %d must be greater than current %d"
                 % (new_code, old_code))
    new_code_text = str(new_code)

    new_texts: dict[str, str] = {}

    game = read_text(root / DEFAULT_GAME)
    game = sub_once(game, r"^ProjectVersion=\d+\.\d+\.\d+", "ProjectVersion=" + version,
                    "DefaultGame ProjectVersion")
    game = sub_once(game, r"^Tag=v?\d+\.\d+\.\d+", "Tag=v" + version, "DefaultGame Tag")
    new_texts[DEFAULT_GAME] = game

    android = read_text(root / ANDROID_ENGINE)
    android = sub_once(android, r"^VersionDisplayName=\d+\.\d+\.\d+",
                       "VersionDisplayName=" + version, "Android VersionDisplayName")
    android = sub_once(android, r"^StoreVersion=\d+", "StoreVersion=" + new_code_text,
                       "Android StoreVersion")
    new_texts[ANDROID_ENGINE] = android

    check = read_text(root / ANDROID_CHECK)
    check = sub_once(check, r"published \d+\.\d+\.\d+ APK", "published %s APK" % version,
                     "check_android docstring version")
    check = sub_once(check, r'^DEFAULT_VERSION = "\d+\.\d+\.\d+"',
                     'DEFAULT_VERSION = "%s"' % version, "check_android DEFAULT_VERSION")
    check = sub_once(check, r'^DEFAULT_VERSION_CODE = "\d+"',
                     'DEFAULT_VERSION_CODE = "%s"' % new_code_text,
                     "check_android DEFAULT_VERSION_CODE")
    new_texts[ANDROID_CHECK] = check

    test_text = read_text(root / ANDROID_CHECK_TEST)
    old_code_text = str(old_code)
    test_text = sub_once(test_text, r"versionCode=%s\b" % re.escape(old_code_text),
                         "versionCode=" + new_code_text,
                         "test fixture versionCode")
    updated, count = re.subn(r"versionCode='%s'" % re.escape(old_code_text),
                             "versionCode='%s'" % new_code_text, test_text)
    if count != 2:
        fail("test fixture versionCode='%s': expected 2 matches, found %d"
             % (old_code_text, count))
    test_text = updated
    updated, count = re.subn(r'version_code"\], "%s"\)' % re.escape(old_code_text),
                             'version_code"], "%s")' % new_code_text, test_text)
    if count != 2:
        fail("test fixture version_code assertion: expected 2 matches, found %d" % count)
    test_text = updated
    test_text = sub_once(test_text, r"expected %s \(%s\)" % (re.escape(old_version),
                                                              re.escape(old_code_text)),
                         "expected %s (%s)" % (version, new_code_text),
                         "test fixture version mismatch message")
    if old_version not in test_text:
        fail("test fixture has no version %s to update" % old_version)
    test_text = test_text.replace(old_version, version)
    if old_version in test_text:
        fail("test fixture still contains version %s" % old_version)
    new_texts[ANDROID_CHECK_TEST] = test_text

    plan = read_text(root / PLAN)
    if old_version not in plan:
        fail("Docs/Plan-Naechstes-Release.md has no version %s to update" % old_version)
    new_texts[PLAN] = plan.replace(old_version, version)

    for relative, text in new_texts.items():
        write_text(root / relative, text)

    return {"old_version": old_version, "old_store_code": old_code_text,
            "version": version, "store_code": new_code_text,
            "files": sorted(new_texts)}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--version", help="new version, for example 1.1.72")
    parser.add_argument("--store-version", help="new Android version code (default: +1)")
    parser.add_argument("--check", action="store_true",
                        help="only verify that all version files agree")
    parser.add_argument("--root", default=str(ROOT), help="repository root (for tests)")
    args = parser.parse_args(argv)
    root = Path(args.root)
    try:
        if args.check:
            if args.version or args.store_version:
                fail("--check cannot be combined with --version or --store-version")
            state = check_sync(root)
            print("VERSION_SYNC_OK %s (%s)" % (state["version"], state["store_code"]))
            return 0
        if not args.version:
            fail("--version is required (or use --check)")
        result = bump(root, args.version, args.store_version)
    except BumpError as exc:
        print("BUMP_RELEASE_FAILED: %s" % exc, file=sys.stderr)
        return 1
    print("VERSION_BUMPED %s (%s) -> %s (%s)"
          % (result["old_version"], result["old_store_code"],
             result["version"], result["store_code"]))
    for relative in result["files"]:
        print("  updated %s" % relative)
    print("Next: add the %s entry to %s, update the release notes, README and handoff,"
          % (result["version"], WHATS_NEW))
    print("then run python Tools/bump_release.py --check.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
