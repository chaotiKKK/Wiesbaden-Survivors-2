"""Bake the Warmer Damm's top-down gravel, flagstone and lawn into one colour map."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


ARENA_X = 1950.0
ARENA_Y = 1450.0
PIXELS_X = 2048
PIXELS_Y = 1024


def octave(rng, nx, ny):
    samples = rng.integers(0, 256, (ny, nx), dtype=np.uint8)
    smooth = Image.fromarray(samples).resize((PIXELS_X, PIXELS_Y), Image.Resampling.BICUBIC)
    return np.asarray(smooth, dtype=np.float32) / 255.0 - 0.5


def coverage(distance, half_width, feather):
    return np.clip((half_width + feather - distance) / feather, 0.0, 1.0)


def blend(under, over, alpha):
    return under + (over - under) * alpha[..., None]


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
    grass_shade = (light * 9.0 + moss * 8.5 + grit * 6.0 + grain)[..., None]
    grass = np.array([53, 72, 59], dtype=np.float32) + grass_shade
    grass += np.array([4.0, 5.0, 1.5]) * ((x / ARENA_X - y / ARENA_Y) * 0.36)[..., None]

    axis = ARENA_Y * 0.5 + 36.0 * np.sin(x * (2.0 * np.pi / ARENA_X) - 0.28)
    promenade = np.abs(y - axis)
    loop_u = (x - 975.0) / 700.0
    loop_v = (y - 725.0) / 463.0
    loop = np.abs(np.sqrt(loop_u**2 + loop_v**2) - 1.0) * 480.0
    walkway = np.minimum(promenade - 122.0, loop - 38.0) + moss * 6.0
    verge = coverage(walkway, 12.0, 12.0)
    walk = coverage(walkway, 0.0, 4.0)
    gravel_variation = light * 7.0 + moss * 3.0 + grit * 9.0 + grain * 1.4
    gravel = np.array([89, 86, 70], dtype=np.float32) + gravel_variation[..., None]
    canvas = blend(grass, np.array([48, 57, 48], dtype=np.float32), verge * 0.72)
    canvas = blend(canvas, gravel, walk)

    # The stone terraces bracket the promenade. Their seam pattern is too
    # fine and subdued to read as a gameplay boundary.
    terrace_rim = np.minimum(
        np.maximum(np.abs(x - 230.0) - 104.0, np.abs(y - 752.0) - 142.0),
        np.maximum(np.abs(x - 1720.0) - 104.0, np.abs(y - 718.0) - 142.0),
    )
    rows = np.floor(y / 22.0)
    joint_along = (x + (rows % 2) * 29.0 + 0.5 * moss) % 58.0
    joint_across = (y + 0.4 * grit) % 22.0
    seam = (joint_along < 1.9) | (joint_across < 1.55)
    terrace_light = light * 8.0 + moss * 8.0 + grit * 6.0 - seam * 10.0
    stone = np.array([92, 91, 80], dtype=np.float32) + terrace_light[..., None]
    canvas = blend(canvas, stone, coverage(terrace_rim, 0.0, 3.0))
    canvas = blend(canvas, np.array([107, 104, 85]), coverage(np.abs(terrace_rim), 1.7, 1.1) * 0.74)

    # Broad diffused shade gives the corners depth without painting circular
    # markers or dark bands across the active lanes.
    edge = np.minimum.reduce([x, ARENA_X - x, y, ARENA_Y - y])
    shade = np.exp(-edge / 75.0) * 9.0
    for cx, cy, width, height in (
        (240, 174, 170, 170), (540, 1240, 170, 134),
        (1440, 224, 125, 155), (1740, 1280, 165, 128),
    ):
        shade += np.exp(-((x - cx) / width)**2 - ((y - cy) / height)**2) * (8.0 + moss * 3.0)
    canvas -= shade[..., None]

    image = Image.fromarray(np.rint(np.clip(canvas, 0, 255)).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    for px, py in zip(rng.integers(4, PIXELS_X - 4, 3200), rng.integers(4, PIXELS_Y - 4, 3200)):
        if not (3.0 < walkway[py, px] < 45.0 or (walkway[py, px] > 30.0 and moss[py, px] > 0.21)):
            continue
        tint = int(rng.integers(-5, 13))
        color = tuple(max(0, min(255, int(channel) + tint)) for channel in canvas[py, px])
        span = int(rng.integers(1, 4))
        draw.line((int(px), int(py), int(px) + span, int(py) + int(rng.integers(-1, 3))), fill=color)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build_ground(parser.parse_args().output)
