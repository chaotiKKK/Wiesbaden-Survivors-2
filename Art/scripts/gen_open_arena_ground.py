"""Bake quiet, arena-scale colour maps for the four remaining district floors."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


SIZE = 1024
OUTPUT = Path(__file__).resolve().parents[1] / "Textures" / "Arena" / "OpenGround"
NEROBERG_STONE_SOURCE = OUTPUT / "Sources" / "rock_weathered_10.png"
SURFACES = {
    # Width and height in Unreal centimetres, centre colour, rim colour, slab size.
    "rheinufer": (2100, 1350, (62, 72, 81), (99, 99, 91), (58, 38), 4915),
    "labor": (1600, 1600, (57, 72, 74), (83, 91, 87), (196, 184), 7127),
    "neroberg": (2200, 1700, (92, 83, 67), (110, 97, 74), (113, 62), 5931),
    "schlachthof": (1750, 1500, (71, 66, 67), (93, 79, 74), (72, 44), 8191),
}


def noise(rng, width, height):
    source = Image.fromarray(rng.integers(0, 256, (height, width), dtype=np.uint8))
    smooth = source.resize((SIZE, SIZE), Image.Resampling.BICUBIC)
    return np.asarray(smooth, dtype=np.float32) / 255.0 - 0.5


def stroke(distance, width, feather=1.6):
    return np.clip((width + feather - np.abs(distance)) / feather, 0.0, 1.0)


def stonework(rng, x, y, weather, slab_width, slab_height, stagger):
    across = y + weather * 2.4
    row = np.floor(across / slab_height).astype(np.int32)
    along = x + (row & 1) * slab_width * stagger + weather * 2.6
    col = np.floor(along / slab_width).astype(np.int32)
    tones = rng.uniform(-3.1, 3.1, (67, 67)).astype(np.float32)
    u = along % slab_width
    v = across % slab_height
    joint = np.minimum(np.minimum(u, slab_width - u), np.minimum(v, slab_height - v))
    mortar = np.clip((2.3 - joint) / 1.6, 0.0, 1.0)
    lip = np.maximum(stroke(u - 2.5, 0.2), stroke(v - 2.5, 0.2))
    return tones[row % 67, col % 67] - mortar * 6.8 + lip * 2.8


def bake_surface(arena, spec, output):
    width, height, face, rim, (slab_width, slab_height), seed = spec
    rng = np.random.default_rng(seed)
    x, y = np.meshgrid(
        (np.arange(SIZE, dtype=np.float32) + 0.5) * width / SIZE,
        (np.arange(SIZE, dtype=np.float32) + 0.5) * height / SIZE,
    )
    broad = noise(rng, 9, 7)
    weather = noise(rng, 43, 35)
    grit = noise(rng, 230, 211)
    boundary = np.minimum.reduce((x, width - x, y, height - y))
    toward_side_middle = np.where(
        np.minimum(y, height - y) < np.minimum(x, width - x),
        np.abs(x - width * 0.5),
        np.abs(y - height * 0.5),
    )
    side_detail = np.clip((toward_side_middle - 150.0) / 34.0, 0.0, 1.0)
    mottling = broad * 9.0 + weather * 5.2 + grit * 5.0
    joints = stonework(rng, x, y, weather, slab_width, slab_height, 0.0 if arena == "labor" else 0.5)
    canvas = np.asarray(face, dtype=np.float32) + (mottling + joints)[..., None]
    border = np.clip((142.0 - boundary) / 48.0, 0.0, 1.0) * (0.25 + 0.75 * side_detail)
    surround = np.asarray(rim, dtype=np.float32) + (mottling * 1.17 + joints)[..., None]
    canvas += (surround - canvas) * border[..., None]
    trim = stroke(boundary - 147.0, 0.85) * side_detail
    canvas += (trim * 10.0 - np.exp(-boundary / 79.0) * 11.0)[..., None]

    if arena == "labor":
        # Faded scrub lanes belong to the side bays, leaving the central epoxy quiet.
        scrub = stroke(toward_side_middle - 211.0, 2.9) * np.clip((194.0 - boundary) / 52.0, 0.0, 1.0)
        canvas += scrub[..., None] * np.array([14.0, 13.0, 6.0], dtype=np.float32)
    elif arena == "schlachthof":
        # Worn inset trolley tracks skirt the floors along the former work bays.
        rail = (stroke(boundary - 166.0, 1.6) + stroke(boundary - 181.0, 1.6)) * side_detail
        canvas -= (rail * 13.0)[..., None]
    elif arena == "rheinufer":
        drainage = stroke(boundary - 132.0, 1.4) * side_detail * (0.45 + 0.55 * np.sin(y * 0.18) ** 2)
        canvas -= (drainage * 11.0)[..., None]
    else:
        stone_inlay = stroke(boundary - 176.0, 1.8) * side_detail
        canvas += (stone_inlay * 8.0)[..., None]

    if arena == "neroberg":
        # Preserve the existing slab layout while adding a subtle CC0 stone
        # grain. Source provenance and checksums are recorded beside the image.
        with Image.open(NEROBERG_STONE_SOURCE) as stone_source:
            reduced = stone_source.convert("L").resize((SIZE, SIZE), Image.Resampling.LANCZOS)
        stone = np.asarray(reduced, dtype=np.float32).copy()
        stone -= stone.mean()
        canvas += (np.clip(stone, -35.0, 35.0) * 0.12)[..., None]

    pixels = np.rint(np.clip(canvas, 0.0, 255.0)).astype(np.uint8)
    Image.fromarray(pixels).save(output / f"T_WS2_{arena}.png", optimize=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=OUTPUT)
    output = parser.parse_args().out
    output.mkdir(parents=True, exist_ok=True)
    for arena, spec in SURFACES.items():
        bake_surface(arena, spec, output)


if __name__ == "__main__":
    main()
