#!/usr/bin/env python3
"""Shared hashing, PNG and build metadata helpers for WS2 evidence manifests."""

from __future__ import annotations

import hashlib
import struct
import subprocess
from pathlib import Path

EXPECTED_WIDTH = 1280
EXPECTED_HEIGHT = 720


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def png_size(path: Path) -> tuple[int, int]:
    data = path.read_bytes()
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"not a PNG: {path}")
    width, height = struct.unpack(">II", data[16:24])
    return int(width), int(height)


def git_value(root: Path, *args: str) -> str:
    try:
        out = subprocess.run(
            ["git", *args], cwd=root, capture_output=True, text=True, check=False, timeout=30
        )
        return out.stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return ""


def read_project_version(root: Path) -> str:
    ini = root / "Config" / "DefaultGame.ini"
    if not ini.exists():
        return ""
    for line in ini.read_text(encoding="utf-8", errors="replace").splitlines():
        if line.strip().startswith("ProjectVersion="):
            return line.split("=", 1)[1].strip()
    return ""


def image_entry(root: Path, path: Path, role: str) -> dict:
    width, height = png_size(path)
    return {
        "role": role,
        "path": path.relative_to(root).as_posix(),
        "sha256": sha256_file(path),
        "bytes": path.stat().st_size,
        "width": width,
        "height": height,
    }
