#!/usr/bin/env python3
"""Readability check for the party marks on the field.

The field badge is the imported mark on a flat plate on the arena floor. The
mark texture keeps its alpha, so the plate is what decides whether a dark mark
(CDU, SPD) stays visible from the top-down camera. This script decodes the
cleared originals in Mods/Brandmauer/Assets/Logos, measures the mean luminance
of their opaque pixels, and checks the plate value from
Content/Data/brandmauer_factions.json against it.

It does not start Unreal and it does not render anything. Exit code 0 = every
mark has enough value contrast for its plate.
"""
from __future__ import annotations

import json
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LOGOS = ROOT / "Mods" / "Brandmauer" / "Assets" / "Logos"
DATA = ROOT / "Content" / "Data" / "brandmauer_factions.json"

# A mark and its plate must differ by at least this much mean luminance
# (0..255). Chosen for the arena camera: bodies are about thirty pixels wide, so
# a smaller gap reads as one grey patch on a phone screen.
MIN_CONTRAST = 60
# Below this share of opaque pixels a mark is a stub, not a wordmark.
MIN_INK_SHARE = 0.05

errors: list[str] = []


def decode_png(path: Path):
    """Return (width, height, pixels) for an 8-bit RGB/RGBA PNG."""
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    pos = 8
    width = height = depth = color_type = 0
    idat = bytearray()
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos:pos + 4])[0]
        kind = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            width, height, depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif kind == b"IDAT":
            idat += chunk
        elif kind == b"IEND":
            break
        pos += 12 + length
    if depth != 8 or color_type not in (2, 6):
        raise ValueError(f"unsupported PNG depth={depth} colour type={color_type}")
    channels = 4 if color_type == 6 else 3
    stride = width * channels
    raw = zlib.decompress(bytes(idat))
    out = bytearray()
    previous = bytearray(stride)
    cursor = 0
    for _ in range(height):
        filter_type = raw[cursor]
        cursor += 1
        line = bytearray(raw[cursor:cursor + stride])
        cursor += stride
        if filter_type == 1:
            for x in range(channels, stride):
                line[x] = (line[x] + line[x - channels]) & 0xFF
        elif filter_type == 2:
            for x in range(stride):
                line[x] = (line[x] + previous[x]) & 0xFF
        elif filter_type == 3:
            for x in range(stride):
                left = line[x - channels] if x >= channels else 0
                line[x] = (line[x] + ((left + previous[x]) >> 1)) & 0xFF
        elif filter_type == 4:
            for x in range(stride):
                left = line[x - channels] if x >= channels else 0
                up = previous[x]
                corner = previous[x - channels] if x >= channels else 0
                estimate = left + up - corner
                pa, pb, pc = abs(estimate - left), abs(estimate - up), abs(estimate - corner)
                nearest = left if (pa <= pb and pa <= pc) else (up if pb <= pc else corner)
                line[x] = (line[x] + nearest) & 0xFF
        elif filter_type != 0:
            raise ValueError(f"unsupported PNG filter {filter_type}")
        out += line
        previous = line
    return width, height, channels, bytes(out)


def measure(path: Path):
    width, height, channels, pixels = decode_png(path)
    total = width * height
    ink = 0
    luminance = 0.0
    for index in range(0, len(pixels), channels):
        alpha = pixels[index + 3] if channels == 4 else 255
        if alpha <= 16:
            continue
        ink += 1
        luminance += (0.2126 * pixels[index] + 0.7152 * pixels[index + 1]
                      + 0.0722 * pixels[index + 2])
    return {
        "width": width,
        "height": height,
        "ink_share": ink / total if total else 0.0,
        "luminance": luminance / ink if ink else 0.0,
    }


def hex_luminance(value: str) -> float:
    text = value.strip().lstrip("#")
    if len(text) != 6:
        raise ValueError(f"bad hex colour {value}")
    r, g, b = (int(text[i:i + 2], 16) for i in (0, 2, 4))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def main() -> int:
    factions = json.loads(DATA.read_text(encoding="utf-8"))["factions"]
    print("Brandmauer field logo contrast")
    for faction in factions:
        name = faction["id"]
        logo_name = faction.get("logo", "")
        plate = faction.get("plate", "")
        mark_path = LOGOS / f"{logo_name}.png"
        if not mark_path.is_file():
            errors.append(f"{name}: source mark {mark_path.name} is missing")
            continue
        if len(plate) != 7 or not plate.startswith("#"):
            errors.append(f"{name}: plate is not #RRGGBB ({plate})")
            continue
        measured = measure(mark_path)
        plate_luminance = hex_luminance(plate)
        contrast = abs(plate_luminance - measured["luminance"])
        print(f"  {name:7s} mark={logo_name:8s} {measured['width']}x{measured['height']} "
              f"ink={measured['ink_share'] * 100:5.1f}% markLum={measured['luminance']:5.1f} "
              f"plate={plate} plateLum={plate_luminance:5.1f} contrast={contrast:5.1f}")
        if measured["width"] != measured["height"] * 2:
            errors.append(f"{name}: mark is not 2:1 ({measured['width']}x{measured['height']})")
        if measured["ink_share"] < MIN_INK_SHARE:
            errors.append(f"{name}: mark has only {measured['ink_share'] * 100:.1f}% ink")
        if contrast < MIN_CONTRAST:
            errors.append(f"{name}: mark/plate contrast {contrast:.1f} < {MIN_CONTRAST}")
    if errors:
        print("\nFAILED:")
        for error in errors:
            print(f"  - {error}")
        return 1
    print(f"\nOK: every mark clears {MIN_CONTRAST} luminance against its plate")
    return 0


if __name__ == "__main__":
    sys.exit(main())
