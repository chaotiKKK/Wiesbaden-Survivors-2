"""Build and validate the four-row weapon-effects sprite sheet."""

import argparse
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


ART = Path(__file__).resolve().parent.parent
DEFAULT_ATLAS = ART / "Textures/Weapons/T_WS2WeaponFxAtlas.png"
ROWS = ("muzzle", "impact", "fluid", "shockwave")
CELL_SIZE = 128
GUTTER = 8
SUPERSAMPLE = 3


def mask_band(distance, inner, outer):
    t = np.clip((distance - inner) / (outer - inner), 0.0, 1.0)
    return 1.0 - t * t * (3.0 - 2.0 * t)


def ellipse(x, y, at, size, brightness=1.0):
    distance = np.hypot((x - at[0]) / size[0], (y - at[1]) / size[1])
    return brightness * mask_band(distance, 0.26, 1.0)


def streak(x, y, start, end, wide, narrow, brightness=1.0):
    dx, dy = end[0] - start[0], end[1] - start[1]
    t = np.clip(((x - start[0]) * dx + (y - start[1]) * dy) / (dx * dx + dy * dy), 0.0, 1.0)
    distance = np.hypot(x - start[0] - t * dx, y - start[1] - t * dy)
    radius = wide + t * (narrow - wide)
    return brightness * mask_band(distance / radius, 0.32, 1.0)


def pole(angle, radius):
    return radius * math.cos(angle), radius * math.sin(angle)


def blend(parts):
    return 1.0 - np.prod(1.0 - np.stack(parts), axis=0)


def ribbon(x, y, points, widths, brightness):
    """Join tapered streaks without bright seams at the bends."""
    return np.maximum.reduce([
        streak(x, y, start, end, wide, narrow, brightness)
        for start, end, wide, narrow in zip(points, points[1:], widths, widths[1:])
    ])


def heat_texture(x, y, seed):
    # The low-amplitude field breaks perfectly smooth halos while retaining a readable core.
    return 0.79 + 0.21 * (
        0.46 * np.sin(x * 29.0 + y * 17.0 + seed) ** 2
        + 0.34 * np.sin(x * 43.0 - y * 53.0) ** 2
        + 0.20 * np.sin(x * 82.0 + y * 31.0 - seed) ** 2
    )


def muzzle(x, y, frame):
    # A fixed ignition point, a bright forward jet and staggered hot filaments.
    opening = (0.66, 0.78, 0.82, 0.83)[frame]
    power = (1.0, 0.89, 0.62, 0.37)[frame]
    pivot = (-0.055, 0.0)
    centers = (pivot, (0.14, 0.011), (opening * 0.65, -0.024), (opening, -0.053))
    plume = ribbon(x, y, centers, (0.15, 0.119, 0.082, 0.017), 0.68 * power)
    parts = [
        ellipse(x, y, (0.11, 0.012), (0.34 + 0.024 * frame, 0.21 + 0.03 * frame),
                0.36 * power) * heat_texture(x, y, frame * 0.6),
        plume * heat_texture(x, y, 0.4 * frame),
        ellipse(x, y, pivot, (0.13, 0.071), (0.98, 0.86, 0.41, 0.11)[frame]),
        ribbon(x, y, centers, (0.070, 0.060, 0.026, 0.006), power),
    ]
    for angle, extent, bend, weight in ((-0.39, 0.91, -0.22, 0.89), (0.53, 0.73, 0.03, 0.78),
                                        (-1.03, 0.60, -0.27, 0.53), (1.13, 0.37, 0.28, 0.62)):
        base = pole(angle, 0.02 + frame * 0.065)
        middle = pole(angle, opening * extent * 0.51)
        head = pole(angle + bend, opening * extent)
        parts.append(ribbon(x, y, (base, middle, head), (0.047 - frame * 0.006, 0.028, 0.009),
                            power * weight))
        if frame > 0:
            chip = pole(angle + bend * 0.9, opening * extent + 0.04)
            parts.append(ellipse(x, y, chip, (0.021, 0.014), power * 0.69))
    return blend(parts)


def impact(x, y, frame):
    # The contact stays fixed while asymmetrical coals arc and cool outwards.
    opening = (0.37, 0.58, 0.72, 0.81)[frame]
    power = (1.0, 0.93, 0.71, 0.43)[frame]
    parts = [
        ellipse(x, y, (0.0, 0.0), (0.11, 0.082), (0.98, 0.72, 0.35, 0.13)[frame]),
        ellipse(x, y, (0.06, 0.02), (0.25, 0.18), 0.39 * power) * heat_texture(x, y, 1.2),
    ]
    arms = ((-2.78, 0.52, -0.19), (-1.62, 0.66, 0.14), (-0.72, 0.83, -0.10),
            (-0.26, 1.00, 0.09), (0.38, 0.64, 0.12), (1.08, 0.87, 0.27), (2.04, 0.51, 0.17))
    for index, (angle, reach, curve) in enumerate(arms):
        bend = curve * (0.65 + 0.18 * frame)
        head = pole(angle + bend, opening * reach)
        middle = pole(angle + bend * 0.3, opening * reach * 0.65)
        base = pole(angle, (0.027, 0.11, 0.27, 0.45)[frame] * reach)
        parts.append(ribbon(x, y, (base, middle, head),
                            (0.033 - 0.004 * frame, 0.025, 0.009),
                            power * (0.93 - 0.09 * (index % 3))))
        if frame > 0 and index % 3 != 1:
            at = pole(angle + bend * 0.92, opening * reach + 0.038)
            parts.append(ellipse(x, y, at, (0.023, 0.016), power * 0.76))
    return blend(parts)


def fluid(x, y, frame):
    # A directional liquid crown breaks into long tongues and separate drops.
    power = (0.90, 1.0, 0.76, 0.51)[frame]
    radius = (0.23, 0.38, 0.53, 0.66)[frame]
    wide_y = y / 0.87
    distance = np.hypot(x + 0.045, wide_y)
    theta = np.arctan2(wide_y, x + 0.045)
    edge = radius + np.sin(theta * 10.0 + 0.37 * frame) * (0.017 + frame * 0.004)
    thickness = 0.080 - 0.011 * frame
    mouth = mask_band(np.abs(theta), 0.78, 1.42)
    parts = [
        power * mouth * mask_band(distance - edge + thickness * 0.64, 0.0, thickness * 0.44)
        * mask_band(edge - distance, thickness * 0.32, thickness * 1.45)
        * heat_texture(x, y, 0.34 * frame),
        0.85 * power * mouth * mask_band(np.abs(distance - edge), 0.012, thickness * 0.55),
        0.34 * power * mouth * mask_band(np.abs(distance - edge + thickness * 1.41), 0.008, 0.030),
        ellipse(x, y, (0.0, 0.0), (0.22 - 0.024 * frame, 0.13),
                (0.78, 0.56, 0.32, 0.15)[frame]),
    ]
    for index, angle in enumerate((-1.12, -0.68, -0.29, 0.18, 0.55, 0.94, 1.29)):
        reach = radius + (0.061, 0.082, 0.115)[index % 3]
        start = pole(angle, radius - 0.08 + max(0, frame - 1) * 0.042)
        middle = pole(angle + 0.012 * frame, reach - 0.04)
        end = pole(angle + 0.045 * frame, reach)
        parts.append(ribbon(x, y, (start, middle, end), (0.036 - 0.003 * frame, 0.029, 0.011), power * 0.86))
        if frame > 0:
            at = pole(angle + 0.073, reach + 0.041 + 0.01 * frame)
            parts.append(ellipse(x, y, at, (0.036, 0.024), power * 0.49))
            parts.append(ellipse(x, y, (at[0] + 0.007, at[1] - 0.004), (0.016, 0.011), power * 0.79))
    return blend(parts)


def shockwave(x, y, frame):
    radius = (0.25, 0.43, 0.63, 0.79)[frame]
    power = (0.94, 0.89, 0.74, 0.53)[frame]
    angle = np.arctan2(y, x)
    distance = np.hypot(x, y)
    outline = radius + 0.010 * np.cos(angle * 5.0 + frame * 0.32) + 0.007 * np.sin(angle * 9.0)
    wave = mask_band(np.abs(distance - outline), 0.007, 0.036 - frame * 0.004)
    segments = 0.44 + 0.56 * mask_band(np.abs(np.sin(angle * 5.0 + 0.26 * frame)), 0.39, 0.93)
    halo = mask_band(np.abs(distance - (outline - 0.018)), 0.022, 0.085 - frame * 0.006)
    parts = [halo * segments * power * 0.33, wave * segments * power,
             ellipse(x, y, (0.0, 0.0), (0.16, 0.16), (0.68, 0.31, 0.12, 0.0)[frame])]
    if frame > 0:
        aftershock = mask_band(np.abs(distance - (radius - 0.11)), 0.009, 0.029)
        aftershock *= mask_band(np.abs(np.sin(angle * 4.0 + 0.21 * frame)), 0.48, 0.98)
        parts.append(aftershock * power * 0.49)
    return blend(parts)


def build_atlas():
    resolution = CELL_SIZE * SUPERSAMPLE
    axis = (np.arange(resolution, dtype=float) + 0.5) / resolution * 2.0 - 1.0
    x, y = np.meshgrid(axis, axis)
    tiles = []
    for effect in (muzzle, impact, fluid, shockwave):
        frames = []
        for frame in range(4):
            mask = effect(x, y, frame)
            # Area reduction supplies subpixel coverage without filter spill across cells.
            mask = mask.reshape(CELL_SIZE, SUPERSAMPLE, CELL_SIZE, SUPERSAMPLE).mean(axis=(1, 3))
            mask[:GUTTER] = mask[-GUTTER:] = mask[:, :GUTTER] = mask[:, -GUTTER:] = 0.0
            frames.append(np.rint(np.clip(mask, 0.0, 1.0) * 255.0).astype(np.uint8))
        tiles.append(np.concatenate(frames, axis=1))
    grayscale = np.concatenate(tiles, axis=0)
    return Image.fromarray(np.repeat(grayscale[:, :, None], 4, axis=2))


def validate(image):
    assert image.mode == "RGBA" and image.size == (512, 512), "Expected a 512 × 512 RGBA atlas"
    data = np.asarray(image)
    assert np.all(data == data[:, :, :1]), "Grey emission and alpha differ"
    report = {}
    for row, name in enumerate(ROWS):
        stats = []
        previous = None
        for frame in range(4):
            cell = data[row * CELL_SIZE:(row + 1) * CELL_SIZE, frame * CELL_SIZE:(frame + 1) * CELL_SIZE, 0]
            assert not any(np.any(edge) for edge in (cell[:GUTTER], cell[-GUTTER:], cell[:, :GUTTER], cell[:, -GUTTER:])), \
                f"Sprite bleed at {name}/{frame}"
            bright = int(np.count_nonzero(cell >= 36))
            peak_y, peak_x = np.unravel_index(np.argmax(cell), cell.shape)
            peak = int(cell[peak_y, peak_x])
            changed = int(np.count_nonzero(cell != previous)) if previous is not None else None
            assert bright >= 35 and peak >= 80, f"Insufficient sprite signal at {name}/{frame}"
            assert changed is None or changed >= 90, f"Duplicated frame at {name}/{frame}"
            stats.append({"frame": frame, "bright_pixels": bright, "peak": peak,
                          "peak_cell_xy": [int(peak_x), int(peak_y)], "changed_pixels": changed})
            previous = cell
        report[name] = stats
    return report


def preview(image, path):
    sheet = Image.new("RGB", (584, 560), "#141c29")
    draw = ImageDraw.Draw(sheet)
    for row, name in enumerate(ROWS):
        draw.text((8, row * CELL_SIZE + 43), name, fill="#d4e2eb")
        for frame in range(4):
            origin = (frame * CELL_SIZE + 72, row * CELL_SIZE + 24)
            local = (frame * CELL_SIZE, row * CELL_SIZE)
            pixel_mask = image.crop((*local, local[0] + CELL_SIZE, local[1] + CELL_SIZE)).getchannel("R")
            transparent = Image.new("RGB", (CELL_SIZE, CELL_SIZE), ("#d9a760", "#f9c773", "#66dfe9", "#aaa4ff")[row])
            sheet.paste(transparent, origin, pixel_mask)
            if row == 0:
                draw.text((origin[0] + 58, 6), str(frame), fill="#d4e2eb")
    path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, default=DEFAULT_ATLAS)
    parser.add_argument("--verify", action="store_true", help="Compare the on-disk atlas to a fresh deterministic build")
    parser.add_argument("--preview", type=Path)
    args = parser.parse_args()
    image = build_atlas()
    report = validate(image)
    if args.verify:
        with Image.open(args.out) as saved:
            assert saved.mode == image.mode and saved.size == image.size, "Saved atlas format varies"
            assert saved.tobytes() == image.tobytes(), "Saved atlas differs from deterministic production"
    else:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        image.save(args.out, optimize=True)
    if args.preview:
        preview(image, args.preview)
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
