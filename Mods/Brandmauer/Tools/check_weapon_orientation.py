#!/usr/bin/env python3
"""Check that a prepared Brandmauer weapon GLB points its muzzle to +X.

The game derives the muzzle from Box.Max.X, so a reversed mesh would put the
flash at the stock. This check reads the GLB positions directly: X must be the
longest axis, and the front (+X) band must be much narrower than the rear (-X)
stock band. Run:

    python Mods/Brandmauer/Tools/check_weapon_orientation.py
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
DEFAULT_GLB = ROOT / "Mods/Brandmauer/Assets/Meshy/SM_WS2Starter_brandmauer_ordnungsgewehr.glb"


def load_positions(path: Path):
    blob = path.read_bytes()
    if blob[:4] != b"glTF":
        raise ValueError("not a binary GLB: %s" % path)
    offset = 12
    document = None
    binary = None
    while offset < len(blob):
        length, kind = struct.unpack_from("<II", blob, offset)
        offset += 8
        chunk = blob[offset:offset + length]
        offset += length
        if kind == 0x4E4F534A:
            document = json.loads(chunk.decode("utf-8"))
        elif kind == 0x004E4942:
            binary = chunk
    if document is None or binary is None:
        raise ValueError("GLB has no JSON or BIN chunk")
    points = []
    for mesh in document.get("meshes", []):
        for prim in mesh.get("primitives", []):
            acc = document["accessors"][prim["attributes"]["POSITION"]]
            view = document["bufferViews"][acc["bufferView"]]
            start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
            stride = view.get("byteStride", 12)
            for index in range(acc["count"]):
                points.append(struct.unpack_from("<fff", binary, start + index * stride))
    if not points:
        raise ValueError("GLB has no POSITION vertices")
    return points


def span(points, axis: int) -> float:
    values = [point[axis] for point in points]
    return max(values) - min(values)


def cross_section(points) -> float:
    return max(span(points, 1), span(points, 2))


def check(points):
    errors = []
    xs = [point[0] for point in points]
    ys = [point[1] for point in points]
    zs = [point[2] for point in points]
    size = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
    if not (size[0] > size[1] * 1.25 and size[0] > size[2] * 1.25):
        errors.append("X is not the longest axis: size=(%.4f, %.4f, %.4f)" % size)
    band = max(size[0] * 0.08, 0.02)
    tip = [point for point in points if point[0] >= max(xs) - band]
    rear = [point for point in points if point[0] <= min(xs) + band]
    tip_cs = cross_section(tip) if tip else 0.0
    rear_cs = cross_section(rear) if rear else 0.0
    if not (tip_cs > 0.0 and rear_cs > 0.0 and tip_cs < rear_cs * 0.6):
        errors.append("+X end is not the narrow barrel: tip_cross=%.4f rear_cross=%.4f" % (tip_cs, rear_cs))
    return errors, {"size": size, "tipCross": tip_cs, "rearCross": rear_cs, "vertices": len(points)}


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--glb", type=Path, default=DEFAULT_GLB)
    args = parser.parse_args(argv)
    try:
        points = load_positions(args.glb)
        errors, info = check(points)
    except Exception as error:  # noqa: BLE001 - CLI reports failure
        print("WEAPON_ORIENTATION_FAIL %s" % error)
        return 1
    if errors:
        print("WEAPON_ORIENTATION_FAIL glb=%s" % args.glb)
        for error in errors:
            print(" - %s" % error)
        return 1
    print("WEAPON_ORIENTATION_OK glb=%s vertices=%d size=(%.4f, %.4f, %.4f) tip_cross=%.4f rear_cross=%.4f" % (
        args.glb, info["vertices"], *info["size"], info["tipCross"], info["rearCross"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
