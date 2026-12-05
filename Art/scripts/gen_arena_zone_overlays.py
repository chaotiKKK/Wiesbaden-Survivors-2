"""Reproduce the two straight-alpha, world-space Arena zone fills."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


SIZE = 512
DEFAULT_OUTPUT = Path(__file__).resolve().parents[1] / "Textures" / "Arena" / "Zones"


def field(rng, columns, rows):
    lattice = rng.integers(0, 256, (rows, columns), dtype=np.uint8)
    return np.asarray(
        Image.fromarray(lattice).resize((SIZE, SIZE), Image.Resampling.BICUBIC),
        dtype=np.float32,
    ) / 255.0


def smoothstep(low, high, value):
    t = np.clip((value - low) / (high - low), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def noise_fields(rng):
    return (field(rng, width, height) for width, height in ((8, 8), (18, 19), (37, 39)))


def poison(x, y, radius):
    rng = np.random.default_rng(12843)
    cloud, grain, detail = noise_fields(rng)
    pockets = smoothstep(0.35, 0.78, cloud * 0.59 + grain * 0.30 + detail * 0.11)
    drift = np.sin((x * 0.69 + y * 0.49) * 16.0 + cloud * 6.0 + grain * 1.9)
    wisps = smoothstep(0.49, 0.97, drift) * pockets
    teal_variance = (cloud - 0.5) * 0.33 + (grain - 0.5) * 0.18
    color = (np.array((151, 172, 70), dtype=np.float32)
             + teal_variance[..., None] * np.array((48, 47, 42))
             + wisps[..., None] * np.array((24, 21, 12)))
    shoulder = np.exp(-((radius - 0.884) / 0.076) ** 2)
    alpha = 0.053 + 0.057 * pockets + 0.053 * wisps + shoulder * (0.058 + 0.049 * grain)
    return color, alpha


def speed(x, y, radius):
    rng = np.random.default_rng(29401)
    cloud, ripple, grain = noise_fields(rng)
    cross = y * 0.91 - x * 0.26
    along = x * 0.91 + y * 0.26
    carrier = cross * 28.0 + np.sin(along * 5.6 + cloud * 2.0) * 0.81
    broad = (0.5 + 0.5 * np.sin(carrier * 0.49 + ripple * 1.2)) ** 3
    thread = smoothstep(0.50, 0.99, np.sin(carrier + cloud)) * (0.24 + 0.76 * cloud)
    variation = (cloud - 0.5) * 0.42 + (grain - 0.5) * 0.14
    color = (np.array((71, 145, 170), dtype=np.float32)
             + variation[..., None] * np.array((35, 50, 52))
             + thread[..., None] * np.array((24, 21, 20)))
    shoulder = np.exp(-((radius - 0.886) / 0.082) ** 2)
    alpha = 0.055 + 0.024 * broad + 0.055 * thread + shoulder * (0.070 + 0.030 * ripple)
    return color, alpha


def write_overlay(path, design):
    axis = (np.arange(SIZE, dtype=np.float32) + 0.5) * (2.0 / SIZE) - 1.0
    x, y = np.meshgrid(axis, axis)
    radius = np.hypot(x, y)
    color, alpha = design(x, y, radius)
    alpha *= 1.0 - smoothstep(0.940, 0.996, radius)
    # Keep RGB independent of alpha, including under the feather and beyond
    # the circle. Filtering then never introduces a black premultiplied halo.
    rgba = np.concatenate((color, (alpha * 255.0)[..., None]), axis=2)
    pixels = np.rint(np.clip(rgba, 0, 255)).astype(np.uint8)
    assert not np.any(pixels[radius >= 1.0, 3])
    Image.fromarray(pixels).save(path, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUTPUT)
    output = parser.parse_args().out
    output.mkdir(parents=True, exist_ok=True)
    for label, generator in (("Poison", poison), ("Speed", speed)):
        write_overlay(output / f"T_WS2{label}Overlay.png", generator)
