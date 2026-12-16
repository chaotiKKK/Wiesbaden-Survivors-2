"""Create bright, high-resolution arena floors from the authored colour maps.

The arena floors are unlit, so the texture itself carries all readability.
This pass lifts the shadows, keeps the material pattern, and writes every map
at 2048 px on its long edge.  The originals stay untouched under
``Art/Textures/Arena``; the game imports the ``Bright`` copies.
"""

from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Textures" / "Arena"
OUTPUT = SOURCE / "Bright"

# name, source, output size, target mean luminance, tint
FLOORS = (
    ("Innenstadt", "Innenstadt/T_WS2InnenstadtGround.png", (2048, 2048), 0.494, (1.02, 1.03, 1.06)),
    ("Kurpark", "Kurpark/T_WS2KurparkCourtyard.png", (2048, 2048), 0.486, (1.03, 1.05, 1.00)),
    ("Warmerdamm", "Warmerdamm/T_WS2WarmerdammGround.png", (2048, 1024), 0.518, (1.07, 1.05, 0.98)),
    ("Rheinufer", "OpenGround/T_WS2_rheinufer.png", (2048, 2048), 0.502, (1.00, 1.04, 1.10)),
    ("Labor", "OpenGround/T_WS2_labor.png", (2048, 2048), 0.494, (0.98, 1.06, 1.06)),
    ("Neroberg", "OpenGround/T_WS2_neroberg.png", (2048, 2048), 0.525, (1.09, 1.04, 0.96)),
    ("Schlachthof", "OpenGround/T_WS2_schlachthof.png", (2048, 2048), 0.502, (1.08, 1.01, 0.99)),
)


def luminance(rgb: np.ndarray) -> np.ndarray:
    return rgb[..., 0] * 0.2126 + rgb[..., 1] * 0.7152 + rgb[..., 2] * 0.0722


def brighten(image: Image.Image, size: tuple[int, int], target: float, tint: tuple[float, float, float]) -> Image.Image:
    image = image.convert("RGB")
    if image.size != size:
        image = image.resize(size, Image.Resampling.LANCZOS)
    rgb = np.asarray(image, dtype=np.float32) / 255.0

    # Lift the mid-tones and shadows without flattening the stone joints.
    rgb = np.power(np.clip(rgb, 0.0, 1.0), 0.72)
    lum = luminance(rgb)[..., None]
    rgb = lum + (rgb - lum) * 1.14

    # Normalise the average brightness so every arena reads at the same level.
    current = float(luminance(rgb).mean())
    rgb *= target / max(current, 1e-6)
    rgb *= np.asarray(tint, dtype=np.float32)

    # Soft highlight roll-off keeps the brightest grout lines from clipping.
    rgb = np.where(rgb > 0.82, 0.82 + (1.0 - np.exp(-(rgb - 0.82) * 5.0)) * 0.18, rgb)
    rgb = np.clip(rgb, 0.0, 1.0)
    return Image.fromarray(np.rint(rgb * 255.0).astype(np.uint8))


def contact_sheet(images: list[tuple[str, Image.Image]], output: Path) -> None:
    thumb = 420
    sheet = Image.new("RGB", (thumb * 4, (thumb + 28) * 2), (18, 20, 26))
    draw = ImageDraw.Draw(sheet)
    for index, (name, image) in enumerate(images):
        preview = image.copy()
        preview.thumbnail((thumb, thumb), Image.Resampling.LANCZOS)
        x = (index % 4) * thumb
        y = (index // 4) * (thumb + 28)
        sheet.paste(preview, (x, y))
        draw.text((x + 6, y + thumb + 6), name, fill=(240, 244, 248))
    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output, quality=90)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--contact-sheet", type=Path, default=ROOT.parent / "Build" / "ground_contact_after.jpg")
    args = parser.parse_args()

    rendered: list[tuple[str, Image.Image]] = []
    for name, relative, size, target, tint in FLOORS:
        source = SOURCE / relative
        if not source.is_file():
            raise FileNotFoundError(source)
        before = Image.open(source).convert("RGB")
        after = brighten(before, size, target, tint)
        destination = OUTPUT / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        after.save(destination, optimize=True)
        before_mean = float(luminance(np.asarray(before, dtype=np.float32) / 255.0).mean() * 255.0)
        after_mean = float(luminance(np.asarray(after, dtype=np.float32) / 255.0).mean() * 255.0)
        print(f"{name:12s} {before.size[0]}x{before.size[1]} -> {after.size[0]}x{after.size[1]}  "
              f"mean {before_mean:5.1f} -> {after_mean:5.1f}  {destination}")
        rendered.append((name, after))

    contact_sheet(rendered, args.contact_sheet)
    print(f"contact sheet: {args.contact_sheet}")


if __name__ == "__main__":
    main()
