"""Keep the cook working when the Zen cache volume is full.

Unreal's Zen server stores its cache (and its oplog) in the ``DataPath`` of
``[Zen.AutoLaunch]`` in ``BaseEngine.ini``:

    DataPath=%ENGINEVERSIONAGNOSTICINSTALLEDUSERDIR%Zen/Data

which is ``%LOCALAPPDATA%\\UnrealEngine\\Common\\Zen\\Data``.  The auto-launched
server runs with ``--gc-low-diskspace-threshold 2147483648`` (2 GiB); on a volume
below that it cannot establish the store and the cook dies with

    ZenStoreWriter.cpp Line 514 Failed to establish oplog
    ... Insufficient Storage (507)

A cook must not need a human to re-point a junction for that.  ``ZenServerInterface.cpp``
(``DetermineDataPath``) resolves the data path in this order:

1. ``-ZenDataPath=<path>`` on the invoked command line,
2. the ``UE-ZenSubprocessDataPath`` environment variable,
3. the ``Epic Games\\Zen\\DataPath`` registry value,
4. the ``UE-ZenDataPath`` environment variable,
5. the local DDC location (when it is outside the workspace),
6. the ``[Zen.AutoLaunch] DataPath`` config value.

This module measures the free space of the configured path - following any
junction to the real volume - and, only when that volume has too little room,
points the cook's Zen store at a directory that has room, using the
``UE-ZenDataPath`` override.  The variable is set for the build subprocess only:
the config, the registry and any existing junction stay exactly as they were, so
there is nothing to restore and no state outside the repository changes.  On a
machine with room the plan is empty and the cook runs exactly as before.

Usage (diagnostic; the release wrapper calls the same code):

    python Tools/ue_cache_plan.py
    python Tools/ue_cache_plan.py --min-free-gb 6
    python Tools/ue_cache_plan.py --zen-cache-dir D:/UECache/zen
"""
from __future__ import annotations

import argparse
import configparser
import contextlib
import os
import shutil
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, Iterator, List, Optional, Sequence

GIB = 1024 ** 3

ZEN_ENV_VAR = "UE-ZenDataPath"
ZEN_SUBPROCESS_ENV_VAR = "UE-ZenSubprocessDataPath"
# 2 GiB is the server's own low-disk threshold; require twice that so the store
# has room to write past the threshold before the GC has to react.
DEFAULT_MIN_FREE_BYTES = 4 * GIB
ZEN_SECTION = "Zen.AutoLaunch"
ZEN_KEY = "DataPath"

ROOT = Path(__file__).resolve().parent.parent
PROJECT = ROOT / "WiesbadenSurvivors2.uproject"
DEFAULT_CACHE_DIR = ROOT / "Build" / "ue-cache" / "zen"

# Path tokens Unreal expands in ``[Zen.AutoLaunch] DataPath``.
PATH_TOKENS = ("%ENGINEVERSIONAGNOSTICINSTALLEDUSERDIR%", "%ENGINEDIR%", "%GAMEDIR%")


class CachePathError(RuntimeError):
    """No volume with enough room: this needs a human decision."""


def installed_user_dir(env: Optional[Dict[str, str]] = None) -> Path:
    """``%ENGINEVERSIONAGNOSTICINSTALLEDUSERDIR%``: the per-user Unreal folder."""
    env = os.environ if env is None else env
    base = env.get("LOCALAPPDATA") or str(Path.home() / "AppData" / "Local")
    return Path(base) / "UnrealEngine" / "Common"


def expand_path_tokens(value: str, ue_root: Path, project: Path,
                       env: Optional[Dict[str, str]] = None) -> str:
    """Expand the path variables Unreal supports in the Zen DataPath."""
    env = os.environ if env is None else env
    replacements = {
        "%ENGINEVERSIONAGNOSTICINSTALLEDUSERDIR%": str(installed_user_dir(env)) + os.sep,
        "%ENGINEDIR%": str(Path(ue_root)) + os.sep,
        "%GAMEDIR%": str(Path(project).resolve().parent) + os.sep,
    }
    for token, replacement in replacements.items():
        value = value.replace(token, replacement)
    return os.path.expandvars(value)


def read_ini_value(ini_path: Path, section: str, key: str) -> Optional[str]:
    """Read one value without failing on the odd UE ini constructs."""
    parser = configparser.RawConfigParser(strict=False, interpolation=None)
    parser.optionxform = str  # UE keys are case-sensitive
    try:
        parser.read(str(ini_path), encoding="utf-8-sig")
    except (configparser.Error, OSError):
        return None
    for candidate in (section, section.lower()):
        if parser.has_section(candidate) and parser.has_option(candidate, key):
            return parser.get(candidate, key)
    # Case-insensitive fallback: UE section names are compared loosely.
    for candidate in parser.sections():
        if candidate.lower() == section.lower():
            for option in parser.options(candidate):
                if option.lower() == key.lower():
                    return parser.get(candidate, option)
    return None


def zen_data_path(ue_root: Path, project: Path = PROJECT,
                  env: Optional[Dict[str, str]] = None) -> Path:
    """The data path the cook would use without an override.

    The project's ``DefaultEngine.ini`` wins over the engine's ``BaseEngine.ini``,
    exactly as Unreal merges them; the engine default is the final fallback.
    """
    env = os.environ if env is None else env
    candidates = [
        Path(project).resolve().parent / "Config" / "DefaultEngine.ini",
        Path(ue_root) / "Engine" / "Config" / "BaseEngine.ini",
    ]
    for ini in candidates:
        value = read_ini_value(ini, ZEN_SECTION, ZEN_KEY)
        if value:
            expanded = expand_path_tokens(value.strip(), ue_root, project, env)
            if expanded:
                return Path(expanded)
    return installed_user_dir(env) / "Zen" / "Data"


def real_location(path: Path) -> Path:
    """Resolve junctions/symlinks so free space is measured on the real volume."""
    try:
        return Path(os.path.realpath(str(path)))
    except OSError:
        return Path(path)


def drive_of(path: Path) -> str:
    """Volume label for messages, e.g. ``E:`` on Windows."""
    anchor = Path(real_location(path)).anchor
    return anchor or str(path)


def free_bytes(path: Path) -> int:
    """Free space of the volume that holds ``path`` (existing or not yet)."""
    candidate = real_location(path)
    while not candidate.exists():
        parent = candidate.parent
        if parent == candidate:
            break
        candidate = parent
    try:
        return shutil.disk_usage(str(candidate)).free
    except OSError:
        return 0


def format_gib(value: int) -> str:
    return "%.1f GiB" % (value / GIB)


@dataclass(frozen=True)
class CachePlan:
    default_path: Path
    default_free_bytes: int
    min_free_bytes: int
    chosen_path: Optional[Path] = None
    chosen_free_bytes: int = 0
    reason: str = ""

    @property
    def overridden(self) -> bool:
        return self.chosen_path is not None

    def environment(self) -> Dict[str, str]:
        """The variables to set for the build subprocess (empty when unchanged)."""
        if self.chosen_path is None:
            return {}
        return {ZEN_ENV_VAR: str(self.chosen_path)}

    def lines(self) -> List[str]:
        lines = ["cache:  cook Zen store %s (%s, %s free)"
                 % (self.default_path, drive_of(self.default_path),
                    format_gib(self.default_free_bytes))]
        if self.chosen_path is not None:
            lines.append(
                "cache:  %s is below the %s this cook needs, so the cook uses %s "
                "(%s, %s free) via %s; config, registry and junctions stay untouched"
                % (drive_of(self.default_path), format_gib(self.min_free_bytes),
                   self.chosen_path, drive_of(self.chosen_path),
                   format_gib(self.chosen_free_bytes), ZEN_ENV_VAR))
        elif self.reason:
            lines.append("cache:  %s" % self.reason)
        return lines


def plan(ue_root: Path,
         project: Path = PROJECT,
         min_free_bytes: int = DEFAULT_MIN_FREE_BYTES,
         cache_dir: Optional[Path] = None,
         extra_candidates: Sequence[Path] = (),
         env: Optional[Dict[str, str]] = None) -> CachePlan:
    """Decide where this cook's Zen store lives.

    An explicit override (``--zen-cache-dir``, or an already-set
    ``UE-ZenDataPath``/``UE-ZenSubprocessDataPath``) is respected, never
    second-guessed: it is the operator's own choice.
    """
    env = dict(os.environ) if env is None else dict(env)
    default_path = zen_data_path(ue_root, project, env)
    default_free = free_bytes(default_path)

    explicit = cache_dir
    if explicit is not None:
        explicit = Path(explicit)
        explicit.mkdir(parents=True, exist_ok=True)
        return CachePlan(default_path, default_free, min_free_bytes, explicit,
                         free_bytes(explicit),
                         "explicit cache directory requested")

    if env.get(ZEN_SUBPROCESS_ENV_VAR):
        return CachePlan(default_path, default_free, min_free_bytes,
                         reason="%s is already set, leaving it alone"
                         % ZEN_SUBPROCESS_ENV_VAR)
    if env.get(ZEN_ENV_VAR):
        return CachePlan(default_path, default_free, min_free_bytes,
                         reason="%s is already set by the environment, leaving it alone"
                         % ZEN_ENV_VAR)

    if default_free >= min_free_bytes:
        return CachePlan(default_path, default_free, min_free_bytes,
                         reason="enough room, no override")

    candidates: List[Path] = [DEFAULT_CACHE_DIR] + [Path(p) for p in extra_candidates]
    candidates.append(installed_user_dir(env) / "Zen" / "Data-build")
    checked: List[str] = []
    for candidate in candidates:
        try:
            candidate.mkdir(parents=True, exist_ok=True)
        except OSError as exc:
            checked.append("%s (not writable: %s)" % (candidate, exc))
            continue
        space = free_bytes(candidate)
        if space >= min_free_bytes:
            return CachePlan(default_path, default_free, min_free_bytes,
                             candidate, space, "fallback selected")
        checked.append("%s (%s free)" % (candidate, format_gib(space)))

    raise CachePathError(
        "the Zen cache volume %s has %s free, below the %s a cook needs, and no "
        "fallback location has that much room: %s. Free space on %s (or on another "
        "volume) or pass --zen-cache-dir=<dir on a drive with room>; the release "
        "build will not silently cook with a store that cannot open."
        % (drive_of(default_path), format_gib(default_free),
           format_gib(min_free_bytes), "; ".join(checked) or "none found",
           drive_of(default_path)))


@contextlib.contextmanager
def applied(cache_plan: Optional[CachePlan]) -> Iterator[None]:
    """Set the override for the duration of the build subprocess only."""
    if cache_plan is None:
        yield
        return
    override = cache_plan.environment()
    saved = {key: os.environ.get(key) for key in override}
    os.environ.update(override)
    try:
        yield
    finally:
        for key, value in saved.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Show where a cook's Zen store will live on this machine.")
    parser.add_argument("--ue-root", default=None,
                        help="engine root; defaults to UE_ROOT or the Epic Games install")
    parser.add_argument("--min-free-gb", type=float,
                        default=DEFAULT_MIN_FREE_BYTES / GIB,
                        help="free space a cook needs on the cache volume (default: %(default)s)")
    parser.add_argument("--zen-cache-dir", default=None,
                        help="use exactly this directory for the cook's Zen store")
    args = parser.parse_args(argv)

    if args.ue_root:
        ue_root = Path(args.ue_root)
    elif os.environ.get("UE_ROOT"):
        ue_root = Path(os.environ["UE_ROOT"])
    else:
        ue_root = Path("C:/Program Files/Epic Games/UE_5.8")

    try:
        result = plan(ue_root, PROJECT, min_free_bytes=int(args.min_free_gb * GIB),
                      cache_dir=Path(args.zen_cache_dir) if args.zen_cache_dir else None)
    except CachePathError as exc:
        for line in ("FAIL  cache: %s" % exc,):
            print(line)
        return 1
    for line in result.lines():
        print(line)
    print("CACHE_PLAN_OK  override=%s" % (result.chosen_path or "none"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
