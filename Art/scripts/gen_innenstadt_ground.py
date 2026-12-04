"""Bake the Innenstadt's basalt streets and stone court into a top-down colour map."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


ARENA_WIDTH = 1700.0
ARENA_HEIGHT = 1400.0
TEXTURE_SIZE = 2048
DEFAULT_OUTPUT = (
    Path(__file__).resolve().parents[1]
    / "Textures" / "Arena" / "Innenstadt" / "T_WS2InnenstadtGround.png"
)


def noise(rng, columns, rows):
    samples = rng.integers(0, 256, (rows, columns), dtype=np.uint8)
    field = Image.fromarray(samples).resize((TEXTURE_SIZE, TEXTURE_SIZE), Image.Resampling.BICUBIC)
    return np.asarray(field, dtype=np.float32) / 255.0 - 0.5


def coverage(distance, feather):
    return np.clip(0.5 - distance / feather, 0.0, 1.0)


def stripe(distance, half_width, feather=1.6):
    return coverage(np.abs(distance) - half_width, feather)


def lay_color(canvas, color, mask):
    canvas += (np.asarray(color, dtype=np.float32) - canvas) * mask[..., None]


def flagstones(rng, x, y, weather, grit, width, length):
    rows = np.floor((y + weather * 2.8) / length).astype(np.int32)
    staggered_x = x + (rows & 1) * (width * 0.52) + weather * 3.6
    columns = np.floor(staggered_x / width).astype(np.int32)
    tones = rng.uniform(-5.0, 5.0, (51, 67)).astype(np.float32)
    variation = tones[rows % 51, columns % 67]

    local_x = staggered_x % width
    local_y = (y + weather * 2.8) % length
    joint = np.minimum(np.minimum(local_x, width - local_x), np.minimum(local_y, length - local_y))
    mortar = coverage(joint - 1.05 - grit * 0.9, 1.65)
    light_edge = np.maximum(coverage(local_x - 2.4, 1.7), coverage(local_y - 2.4, 1.7)) - mortar
    return variation - mortar * 8.0 + light_edge * 4.0


def dress_streets(canvas, x, y):
    # Lanes track the gaps associated with the procedurally placed building rows.
    cross = np.minimum(np.abs(x - 850.0) - 66.0, np.abs(y - 700.0) - 49.0)
    side_streets = np.minimum(np.abs(x - 495.0), np.abs(x - 1205.0)) - 26.0
    cross_streets = np.minimum(np.abs(y - 420.0), np.abs(y - 980.0)) - 20.0
    lanes = np.minimum(cross, np.minimum(side_streets, cross_streets))
    lay_color(canvas, (42, 48, 56), coverage(lanes, 7.0) * 0.73)
    lay_color(canvas, (62, 65, 69), stripe(lanes - 7.0, 2.5) * 0.32)
    lay_color(canvas, (31, 37, 45), stripe(lanes - 2.0, 1.5) * 0.45)

    edge = np.minimum(np.minimum(x, ARENA_WIDTH - x), np.minimum(y, ARENA_HEIGHT - y))
    lay_color(canvas, (55, 59, 62), stripe(edge - 86.0, 4.5) * 0.63)
    lay_color(canvas, (32, 38, 45), stripe(edge - 91.0, 1.4) * 0.55)
    canvas -= (np.exp(-edge / 79.0) * 8.0)[..., None]


def dress_court(canvas, x, y):
    center_x = x - 850.0
    center_y = y - 700.0
    u = np.abs(center_x)
    v = np.abs(center_y)
    surround = np.maximum(np.maximum(u - 227.0, v - 187.0), (u + v - 330.0) * 0.707107)
    lay_color(canvas, (52, 55, 61), coverage(surround, 3.0))
    lay_color(canvas, (39, 43, 49), stripe(surround + 0.0, 3.0) * 0.8)
    lay_color(canvas, (72, 71, 65), stripe(surround + 10.0, 4.3) * 0.81)
    lay_color(canvas, (63, 64, 61), stripe(surround + 23.0, 1.4) * 0.66)

    # Octagonal stone intarsia, assembled from two squares and inset facets.
    peak = np.minimum(np.maximum(u, v) - 67.0, (u + v) * 0.707107 - 67.0)
    angle = np.arctan2(center_y, center_x)
    alternate = np.cos(angle * 4.0) >= 0.0
    inlay = coverage(peak, 2.7)
    lay_color(canvas, (63, 64, 61), inlay)
    lay_color(canvas, (71, 69, 63), inlay * alternate)
    lay_color(canvas, (84, 79, 69), stripe(peak + 3.7, 1.8) * 0.85)
    lay_color(canvas, (55, 58, 60), coverage(u + v - 49.0, 2.3))
    lay_color(canvas, (74, 72, 64), stripe((u + v - 49.0) * 0.707107, 1.5) * 0.82)
    lay_color(canvas, (66, 66, 62), coverage(u + v - 17.0, 2.5))


def build_ground(output):
    rng = np.random.default_rng(90714)
    x = (np.arange(TEXTURE_SIZE, dtype=np.float32)[None, :] + 0.5) * ARENA_WIDTH / TEXTURE_SIZE
    y = (np.arange(TEXTURE_SIZE, dtype=np.float32)[:, None] + 0.5) * ARENA_HEIGHT / TEXTURE_SIZE
    shade = noise(rng, 9, 7)
    weather = noise(rng, 61, 43)
    grit = noise(rng, 218, 179)

    canvas = np.empty((TEXTURE_SIZE, TEXTURE_SIZE, 3), dtype=np.float32)
    canvas[...] = (41, 47, 55)
    dress_streets(canvas, x, y)
    dress_court(canvas, x, y)

    stones = flagstones(rng, x, y, weather, grit, width=81.0, length=47.0)
    grain = rng.normal(0.0, 0.72, stones.shape).astype(np.float32)
    patina = shade * 10.0 + weather * 9.0 + grit * 8.0 + stones + grain
    canvas += patina[..., None]

    image = Image.fromarray(np.rint(np.clip(canvas, 0.0, 255.0)).astype(np.uint8))
    output.parent.mkdir(exist_ok=True, parents=True)
    image.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path, default=DEFAULT_OUTPUT)
    build_ground(parser.parse_args().output)
