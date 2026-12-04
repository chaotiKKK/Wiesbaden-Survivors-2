"""Bake the Kurpark's limestone court, setts, gravel and lawns in arena space."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


WIDTH, HEIGHT = 1900.0, 1500.0
PIXELS = 2048


def field(rng, columns, rows):
    lattice = rng.integers(0, 256, (rows, columns), dtype=np.uint8)
    return np.asarray(
        Image.fromarray(lattice).resize((PIXELS, PIXELS), Image.Resampling.BICUBIC),
        dtype=np.float32,
    ) / 255.0 - 0.5


def coverage(distance, feather=3.0):
    return np.clip(0.5 - distance / feather, 0.0, 1.0)


def lay(canvas, color, mask):
    canvas += (np.asarray(color, dtype=np.float32) - canvas) * mask[..., None]


def distance_to_stone_edges(x, y, width, height, chip):
    row = np.floor(y / height)
    local_x = (x + (row % 2) * width * 0.5 + chip) % width
    local_y = y % height
    return np.minimum.reduce((local_x, width - local_x, local_y, height - local_y))


def courtyard(rng, x, y, cloud, wear, chip, grit):
    u, v = x - WIDTH * 0.5, y - HEIGHT * 0.5
    radius = np.hypot(u, v)
    edge = np.minimum.reduce((x, WIDTH - x, y, HEIGHT - y))
    angle = np.arctan2(v, u)
    court = np.maximum.reduce((np.abs(u) - 340.0, np.abs(v) - 322.0,
                               (np.abs(u) + np.abs(v) - 508.0) * 0.707107))
    loop = (np.hypot(u / 728.0, v / 538.0) - 1.0) * 523.0
    crossing = np.minimum(np.abs(v) - 77.0, np.abs(u) - 56.0)
    gravel_edge = np.minimum(np.abs(loop) - 40.0, crossing)

    turf = np.array([43.0, 57.0, 48.0], dtype=np.float32)
    canvas = turf + (cloud * 14.0 + wear * 10.0 + chip * 8.0 + grit * 5.2)[..., None]
    lay(canvas, (35, 44, 37), coverage(gravel_edge - 7.0, 16.0) * 0.52)
    gravel = np.array([66, 66, 60]) + (cloud * 11.0 + wear * 10.0
             + chip * 12.0 + grit * 14.0)[..., None]
    lay(canvas, gravel, coverage(gravel_edge, 5.0))

    # Narrow stone setts tie the open walks into the saddle of the court.
    foot_edge = np.abs(gravel_edge - 0.6)
    sett = np.array([81, 79, 67]) + (chip * 12.0 + grit * 8.0)[..., None]
    lay(canvas, sett, coverage(foot_edge - 4.0, 3.2) * 0.78)
    lay(canvas, (48, 51, 45), coverage(np.abs(gravel_edge - 5.0) - 1.0, 2.0) * 0.64)

    # Uneven joints and chamfered sandstone edges read from the match camera.
    ux = (u + v) * 0.707107 + wear * 2.7
    uy = (v - u) * 0.707107 + wear * 2.1
    joints = distance_to_stone_edges(ux, uy, 56.0, 38.0, chip * 2.0)
    tile_rows = np.floor(uy / 38.0).astype(np.int32)
    tile_cols = np.floor((ux + (tile_rows % 2) * 28.0) / 56.0).astype(np.int32)
    slab = rng.uniform(-5.5, 6.5, (53, 53)).astype(np.float32)
    face = np.array([80, 77, 66]) + (slab[tile_rows % 53, tile_cols % 53] + cloud * 12.0
           + wear * 11.0 + chip * 8.2 + grit * 6.4)[..., None]
    face -= (coverage(joints - 1.4, 2.1) * 11.5)[..., None]
    face += (coverage(np.abs(joints - 2.8) - 0.7, 1.6) * 3.6)[..., None]
    lay(canvas, (44, 48, 44), coverage(court - 9.0, 8.0) * 0.76)
    lay(canvas, face, coverage(court, 3.4))
    lay(canvas, (104, 93, 73), coverage(np.abs(court + 5.0) - 3.2, 2.6) * 0.74)
    lay(canvas, (91, 83, 68), coverage(np.abs(court + 20.0) - 1.7, 2.0) * 0.64)

    # Solid inlaid stone, with enough edge feather to stay in the background.
    chevron = np.cos(angle * 8.0)
    inset = radius - (126.0 + 29.0 * chevron)
    tessera = np.array([69, 74, 66]) + (wear * 9.0 + chip * 6.0 + grit * 5.0)[..., None]
    lay(canvas, tessera, coverage(inset, 4.0) * 0.9)
    lay(canvas, (105, 93, 72), coverage(np.abs(inset) - 2.6, 2.5) * 0.76)
    lay(canvas, (96, 89, 73), coverage(np.abs(radius - 173.0) - 1.8, 2.0) * 0.72)
    lay(canvas, (58, 65, 60), coverage(np.abs(radius - 179.0) - 1.25, 2.0) * 0.61)
    lay(canvas, (87, 79, 63), coverage(radius - 29.0, 2.7) * 0.78)

    # Raised verge footprints and warm light pools give the park a coherent scale.
    shadow = np.exp(-edge / 74.0) * 8.8
    pools = np.zeros_like(x)
    for light_x in np.linspace(WIDTH / 6.0, WIDTH * 5.0 / 6.0, 5):
        for light_y in (121.0, HEIGHT - 121.0):
            pools += np.exp(-((x - light_x) / 95.0) ** 2 - ((y - light_y) / 76.0) ** 2)
    for cx, cy, sx, sy in ((238, 230, 126, 128), (1524, 264, 118, 113),
                           (303, 1252, 119, 111), (1625, 1237, 142, 135)):
        shadow += np.exp(-((x - cx) / sx) ** 2 - ((y - cy) / sy) ** 2) * (8.0 + wear * 5.0)
    canvas -= shadow[..., None]
    canvas += pools[..., None] * np.array([22.0, 13.0, 3.5])
    return canvas, gravel_edge, court


def build(output):
    rng = np.random.default_rng(1907)
    x, y = np.meshgrid((np.arange(PIXELS, dtype=np.float32) + 0.5) * WIDTH / PIXELS,
                       (np.arange(PIXELS, dtype=np.float32) + 0.5) * HEIGHT / PIXELS)
    cloud, wear, chip, grit = (field(rng, a, b) for a, b in ((11, 9), (33, 27), (104, 83), (368, 289)))
    canvas, gravel, court = courtyard(rng, x, y, cloud, wear, chip, grit)
    image = Image.fromarray(np.round(np.clip(canvas, 0, 255)).astype(np.uint8))
    draw = ImageDraw.Draw(image)
    for px, py in zip(rng.integers(4, PIXELS - 4, 5800), rng.integers(4, PIXELS - 4, 5800)):
        if court[py, px] < 4.0 or not 6.0 < gravel[py, px] < 31.0:
            continue
        shade = np.clip(canvas[py, px] + rng.integers(-8, 16), 0, 255)
        draw.line((int(px), int(py), int(px) + int(rng.integers(-2, 3)), int(py) - 2),
                  fill=tuple(map(int, shade)))
    output.parent.mkdir(parents=True, exist_ok=True)
    image.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    build(parser.parse_args().output)
