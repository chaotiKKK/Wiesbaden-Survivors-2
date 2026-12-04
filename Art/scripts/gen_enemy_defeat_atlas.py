"""Generate linear masks for the enemy defeat material's 4 x 4 flipbook."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


CELL = 128
GUTTER = 8
COORD = (np.arange(CELL, dtype=np.float32) + 0.5 - CELL / 2) / (CELL / 2 - GUTTER)
X, Y = np.meshgrid(COORD, COORD)
DIST = np.hypot(X, Y)
ANGLE = np.arctan2(Y, X)


def smooth(start, end, value):
    t = np.clip((value - start) / (end - start), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def noise(seed, cells):
    rng = np.random.default_rng(seed)
    pixels = rng.integers(30, 226, (cells, cells), dtype=np.uint8)
    enlarged = Image.fromarray(pixels).resize((CELL, CELL), Image.Resampling.BICUBIC)
    return np.asarray(enlarged, dtype=np.float32) / 255.0


def core(t):
    shape = np.exp(-(DIST / (0.32 - 0.09 * t)) ** 2) * 0.80
    arms = 0.24 * np.cos(3.0 * ANGLE + 0.65) ** 8
    return shape + arms * np.exp(-(DIST / (0.71 - 0.18 * t)) ** 2) * smooth(0.06, 0.18, DIST)


def dust(t):
    field = np.zeros_like(DIST)
    for angle, excursion, spread in ((0.6, 0.29, 0.50), (2.1, 0.27, 0.52), (3.8, 0.29, 0.43), (5.0, 0.31, 0.43)):
        px = np.cos(angle + t * 0.50) * excursion
        py = np.sin(angle + t * 0.50) * excursion
        lobe = np.hypot(X - px, Y - py) / spread
        field += 0.52 * np.exp(-2.1 * lobe ** 2)
    erosion = noise(302, 8) * 0.57 + noise(99, 19) * 0.28 + noise(607, 33) * 0.15
    return smooth(0.08 + 0.12 * t, 0.66, field * (0.58 + erosion * 0.87)) * (0.82 - 0.18 * t)


def pressure(t):
    ripple = np.sin(7.0 * ANGLE + 1.1) * 0.019 + np.sin(17.0 * ANGLE - 0.4) * 0.018
    radius = 0.72 + 0.09 * t + ripple
    peak = np.exp(-((DIST - radius) / (0.044 - 0.023 * t)) ** 2)
    inside = np.exp(-((DIST - radius + 0.055) / 0.065) ** 2) * 0.25
    gaps = smooth(-0.88, 0.13, np.cos(5.0 * ANGLE) * 0.68 + np.sin(11.0 * ANGLE) * 0.32)
    return (peak + inside) * gaps * (0.84 - 0.24 * t)


def spark(t):
    head = 0.26 + 0.1 * t
    to_head = np.maximum(0.0, head - X)
    width = np.clip(0.14 - to_head * 0.12, 0.02, 0.14)
    tail = np.exp(-(Y / width) ** 2) * np.exp(-to_head * (1.7 + t))
    tail *= 1.0 - smooth(head, head + 0.24, X)
    glow = 0.44 * np.exp(-(((X - head) / 0.19) ** 2 + (Y / 0.27) ** 2))
    return tail + glow


def build():
    atlas = np.zeros((CELL * 4, CELL * 4, 4), dtype=np.uint8)
    atlas[:, :, 3] = 255
    outer_fade = 1.0 - smooth(0.80, 1.0, np.maximum(np.abs(X), np.abs(Y)))
    for row, render in enumerate((core, dust, pressure, spark)):
        for frame in range(4):
            mask = np.rint(np.clip(render(frame / 3.0) * outer_fade, 0.0, 1.0) * 255).astype(np.uint8)
            atlas[row * CELL:(row + 1) * CELL, frame * CELL:(frame + 1) * CELL, :3] = mask[:, :, None]
    return Image.fromarray(atlas)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    build().save(args.output, optimize=True)


if __name__ == "__main__":
    main()
