"""Format, path, naming and unit rules for the headless Unreal asset importers.

This module holds the parts of the import pipeline that do not need the editor,
so they can be unit-tested without starting Unreal: which source formats are
accepted, which `/Game/...` folder a file lands in, the import scale per format
and the LOD/naming conventions.

`Tools/import_assets.py` (FBX + glTF), `Tools/import_lods.py` and
`Tools/import_lod_chains.py` (FBX only) run this module inside the editor.
"""
from __future__ import annotations

import os
import re
from typing import Dict, List, Optional

# Format tag per file extension. FBX goes through FbxImportUI, glTF (GLB or
# .gltf + .bin) through Interchange's glTF translator.
SUPPORTED_EXTENSIONS: Dict[str, str] = {
    ".fbx": "fbx",
    ".glb": "gltf",
    ".gltf": "gltf",
}

# glTF stores lengths in metres (1 unit = 1 m); Unreal works in centimetres.
# Interchange's glTF translator applies this 100x conversion during import, so
# the number below is the expected factor, not something to multiply by hand.
GLTF_UNIT_SCALE = 100.0
IMPORT_SCALE: Dict[str, float] = {"fbx": 1.0, "gltf": GLTF_UNIT_SCALE}

# Meshes are named SM_<Name>; LOD levels ship as separate files SM_<Name>_LOD<n>.
MESH_NAME_PATTERN = re.compile(r"^SM_[A-Za-z0-9]+(?:[_.][A-Za-z0-9]+)*$")
LOD_PATTERN = re.compile(r"^(?P<base>.+?)_LOD(?P<level>\d+)$", re.IGNORECASE)

# A glTF mesh whose largest side arrives below this many centimetres was almost
# certainly imported without the metre -> centimetre conversion.
MIN_PLAUSIBLE_EXTENT_CM = 10.0

GAME_ROOT = "/Game/Art"


def normalize_path(path: str) -> str:
    """Slash-separated path, the form used in reports and Unreal asset paths."""
    return path.replace("\\", "/")


def source_format(path: str) -> Optional[str]:
    """`"fbx"`, `"gltf"` or None when the extension is not a supported mesh."""
    return SUPPORTED_EXTENSIONS.get(os.path.splitext(path)[1].lower())


def supported_extensions() -> List[str]:
    return sorted(SUPPORTED_EXTENSIONS)


def import_scale(path: str) -> float:
    """Expected source-unit -> Unreal-unit factor for a source file."""
    fmt = source_format(path)
    return IMPORT_SCALE.get(fmt or "", 1.0)


def split_name(path: str) -> tuple:
    """(base asset name, LOD level) for a mesh file; LOD level 0 is the base."""
    stem = os.path.splitext(os.path.basename(normalize_path(path)))[0]
    match = LOD_PATTERN.match(stem)
    if not match:
        return stem, 0
    return match.group("base"), int(match.group("level"))


def is_lod_file(path: str) -> bool:
    return LOD_PATTERN.match(os.path.splitext(os.path.basename(normalize_path(path)))[0]) is not None


def destination_for(relative_dir: str) -> str:
    """`Art/Export/<relative_dir>` -> `/Game/Art/<relative_dir>`."""
    relative = normalize_path(relative_dir).strip("/")
    if relative in ("", "."):
        return GAME_ROOT
    return f"{GAME_ROOT}/{relative}"


def destination_for_source(export_root: str, source: str) -> str:
    """Folder the given source file is imported into."""
    relative_dir = os.path.dirname(os.path.relpath(source, export_root))
    return destination_for(relative_dir)


def name_warnings(path: str) -> List[str]:
    """Naming-convention problems that a reviewer must fix at the source."""
    base, level = split_name(path)
    stem = os.path.splitext(os.path.basename(normalize_path(path)))[0]
    warnings: List[str] = []
    if not MESH_NAME_PATTERN.match(base):
        warnings.append(f"{stem}: name '{base}' is not SM_<Name>")
    if level and stem != f"{base}_LOD{level}":
        warnings.append(f"{stem}: LOD file name is not {base}_LOD{level}")
    return warnings


def scale_warnings(source_format_tag: str, extent_cm: List[float]) -> List[str]:
    """Warn when an imported mesh is implausibly small for its source unit."""
    if not extent_cm:
        return []
    largest = max(extent_cm)
    if source_format_tag == "gltf" and 0.0 < largest < MIN_PLAUSIBLE_EXTENT_CM:
        return [
            f"imported extent {largest:.2f} cm is below {MIN_PLAUSIBLE_EXTENT_CM:.0f} cm: "
            f"the glTF metre -> centimetre conversion (x{GLTF_UNIT_SCALE:.0f}) did not happen"
        ]
    return []


def iter_importable(export_root: str, lod_only: bool = False,
                    base_only: bool = False) -> List[dict]:
    """Every supported mesh below `export_root`, sorted by path.

    Each entry carries the source path, the path relative to the export root,
    the destination folder, the format tag, the base asset name, the LOD level
    and the expected import scale.
    """
    entries: List[dict] = []
    for root, dirs, files in os.walk(export_root):
        dirs.sort()
        for name in sorted(files):
            fmt = source_format(name)
            if fmt is None:
                continue
            path = os.path.join(root, name)
            if lod_only and not is_lod_file(path):
                continue
            if base_only and is_lod_file(path):
                continue
            base, level = split_name(path)
            entries.append({
                "source": normalize_path(path),
                "relative": normalize_path(os.path.relpath(path, export_root)),
                "destination": destination_for_source(export_root, path),
                "format": fmt,
                "assetName": base,
                "lodLevel": level,
                "importScale": IMPORT_SCALE[fmt],
                "warnings": name_warnings(path),
            })
    return entries
