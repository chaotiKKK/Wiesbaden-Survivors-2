"""Bake the Warmer Damm's dusk-coloured gravel, sandstone and lawn into one map."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


ARENA_X = 1950.0
ARENA_Y = 1450.0
PIXELS_X = 2048
PIXELS_Y = 1024
GRASS_SOURCE = (
    Path(__file__).resolve().parents[1]
    / "Textures" / "Arena" / "Warmerdamm" / "Sources"
    / "DirtyGrassSeamless_COLOR.jpg"
)


def octave(rng, nx, ny):
    samples = rng.integers(0, 256, (ny, nx), dtype=np.uint8)
    smooth = Image.fromarray(samples).resize((PIXELS_X, PIXELS_Y), Image.Resampling.BICUBIC)
    return np.asarray(smooth, dtype=np.float32) / 255.0 - 0.5


def coverage(distance, half_width, feather):
    return np.clip((half_width + feather - distance) / feather, 0.0, 1.0)


def blend(under, over, alpha):
    return under + (over - under) * alpha[..., None]


def lantern_light(x, y, moss):
    # Match the open arena's entrance lamps. The north-west slot holds the wayfinder.
    setback = 104.0
    along = 224.0
    mid_x, mid_y = ARENA_X / 2.0, ARENA_Y / 2.0
    lamp_centers = (
        (mid_x + along, setback),
        (mid_x - along, ARENA_Y - setback),
        (mid_x + along, ARENA_Y - setback),
        (setback, mid_y - along),
        (setback, mid_y + along),
        (ARENA_X - setback, mid_y - along),
        (ARENA_X - setback, mid_y + along),
    )
    spill = np.zeros_like(x)
    for cx, cy in lamp_centers:
        # A gentle inward lean keeps direct light on the approach and verge.
        center_x = cx + (mid_x - cx) * 0.035
        center_y = cy + (mid_y - cy) * 0.035
        distance = ((x - center_x) / 86.0)**2 + ((y - center_y) / 101.0)**2
        spill = np.maximum(spill, np.exp(-0.88 * distance))
    return (spill * (0.92 + 0.12 * moss))[..., None] * [31.0, 21.0, 7.0]


def build_ground(output):
    rng = np.random.default_rng(1934)
    x, y = np.meshgrid(
        (np.arange(PIXELS_X, dtype=np.float32) + 0.5) * ARENA_X / PIXELS_X,
        (np.arange(PIXELS_Y, dtype=np.float32) + 0.5) * ARENA_Y / PIXELS_Y,
    )
    light = octave(rng, 9, 7)
    moss = octave(rng, 38, 29)
    grit = octave(rng, 192, 132)
    grain = rng.normal(0.0, 0.9, x.shape).astype(np.float32)
    turf = octave(rng, 63, 53)
    clover = octave(rng, 142, 106)
    pebbles = octave(rng, 359, 277)
    grass_shade = light * 10.0 + moss * 13.0 + turf * 16.0 + grit * 11.0 + grain * 1.4
    grass = np.array([55, 75, 58], dtype=np.float32) + grass_shade[..., None]
    grass += np.clip(turf * 1.45 + clover * 0.70, 0.0, 0.70)[..., None] * [10.0, 6.0, -4.0]

    # Detail stays inside the existing grass region. The tiled CC0 photograph
    # contributes fine variation while the authored palette keeps combat legible.
    with Image.open(GRASS_SOURCE) as source:
        detail = np.asarray(source.convert("RGB").resize((512, 512), Image.Resampling.LANCZOS),
                            dtype=np.float32)
    detail -= detail.mean(axis=(0, 1), keepdims=True)
    detail = np.tile(detail, (2, 4, 1))
    grass += np.clip(detail, -52.0, 52.0) * np.array([0.19, 0.22, 0.16], dtype=np.float32)

    axis = ARENA_Y * 0.5 + 36.0 * np.sin(x * (2.0 * np.pi / ARENA_X) - 0.28)
    promenade = np.abs(y - axis)
    loop_u = (x - 975.0) / 700.0
    loop_v = (y - 725.0) / 463.0
    loop = np.abs(np.sqrt(loop_u**2 + loop_v**2) - 1.0) * 480.0
    promenade_edge = promenade - 122.0
    loop_edge = loop - 38.0
    walkway = np.minimum(promenade_edge, loop_edge) + moss * 6.0
    edge_detail = walkway + turf * 5.0 + grit * 4.0
    verge = coverage(edge_detail, 8.0, 16.0)
    walk = coverage(edge_detail, 0.0, 4.0)
    compacted = np.clip(-walkway / 30.0, 0.0, 1.0)
    gravel_variation = light * 13.0 + turf * 10.0 + grit * 13.0 + grain * 1.95
    gravel_variation += pebbles * (21.0 - compacted * 11.0)
    gravel = np.array([90, 84, 70], dtype=np.float32) + gravel_variation[..., None]
    gravel += compacted[..., None] * [6.0, 5.0, 3.0]
    verge_color = np.array([54, 59, 45], dtype=np.float32) + (turf * 16.0 + clover * 8.0)[..., None]
    canvas = blend(grass, verge_color, verge * 0.76)
    canvas = blend(canvas, gravel, walk)

    # Lay the stone just outside the existing gravel. The loop courses turn with the path.
    course = np.where(promenade_edge < loop_edge, x, np.arctan2(loop_v, loop_u) * 510.0)
    course += moss * 2.0 + grit
    course_joint = np.abs(course % 31.0 - 15.5)
    edge_stone = coverage(np.abs(edge_detail - 6.0), 4.0, 2.5)
    laid_stone = np.array([105, 97, 77], dtype=np.float32) + (
        light * 14.0 + grit * 13.0 - coverage(course_joint, 0.9, 1.1) * 23.0
    )[..., None]
    contact = coverage(np.abs(edge_detail - 12.0), 2.6, 3.0)
    canvas -= contact[..., None] * [12.0, 13.0, 11.0]
    canvas = blend(canvas, laid_stone, edge_stone * 0.80)

    # The stone terraces bracket the promenade. Their seam pattern is too
    # fine and subdued to read as a gameplay boundary.
    terrace_rim = np.minimum(
        np.maximum(np.abs(x - 230.0) - 104.0, np.abs(y - 752.0) - 142.0),
        np.maximum(np.abs(x - 1720.0) - 104.0, np.abs(y - 718.0) - 142.0),
    )
    row_y = y + grit * 0.75
    rows = np.floor(row_y / 22.0).astype(np.int32)
    slab_x = x + (rows % 2) * 29.0 + moss * 1.05
    columns = np.floor(slab_x / 58.0).astype(np.int32)
    joints = np.minimum(slab_x % 58.0, row_y % 22.0)
    slab_palette = rng.uniform(-9.0, 9.0, (68, 36)).astype(np.float32)
    slab_tone = slab_palette[rows, columns]
    recessed_joint = np.clip((2.3 - joints) / 2.3, 0.0, 1.0)
    worn_bevel = np.clip(1.0 - np.abs(joints - 2.6) / 1.1, 0.0, 1.0)
    terrace_light = light * 13.0 + moss * 13.0 + grit * 8.0 + grain + slab_tone
    terrace_light += worn_bevel * 8.0 - recessed_joint * 21.0
    stone = np.array([103, 98, 83], dtype=np.float32) + terrace_light[..., None]
    canvas = blend(canvas, stone, coverage(terrace_rim + grit * 1.2, 0.0, 3.0))
    curb = np.array([113, 106, 88], dtype=np.float32) + (grit * 10.0 + light * 11.0)[..., None]
    canvas = blend(canvas, curb, coverage(np.abs(terrace_rim), 1.8, 1.1) * 0.78)

    # Broad diffused shade gives the corners depth without painting circular
    # markers or dark bands across the active lanes.
    edge = np.minimum.reduce([x, ARENA_X - x, y, ARENA_Y - y])
    shade = np.exp(-edge / 75.0) * 9.0
    for cx, cy, width, height in (
        (240, 174, 170, 170), (540, 1240, 170, 134),
        (1440, 224, 125, 155), (1740, 1280, 165, 128),
    ):
        shade += np.exp(-((x - cx) / width)**2 - ((y - cy) / height)**2) * (8.0 + moss * 3.0)
    canvas += lantern_light(x, y, moss) - shade[..., None]

    image = Image.fromarray(np.rint(np.clip(canvas, 0, 255)).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    for px, py in zip(rng.integers(4, PIXELS_X - 4, 6200), rng.integers(4, PIXELS_Y - 4, 6200)):
        if terrace_rim[py, px] <= 0.0 or walkway[py, px] < 1.0:
            continue
        if walkway[py, px] > 30.0 and clover[py, px] < 0.13:
            continue
        tint = int(rng.integers(-8, 18))
        color = tuple(max(0, min(255, int(channel) + tint)) for channel in canvas[py, px])
        dx = int(rng.integers(-2, 4))
        dy = int(rng.integers(-2, 3))
        draw.line((int(px), int(py), int(px) + dx, int(py) + dy), fill=color)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build_ground(parser.parse_args().output)
