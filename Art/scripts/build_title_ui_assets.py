"""Generate the title-screen UI textures: bright button frame, menu panel,
pixel cloud and 90s sunset sun.

The button and panel are 9-slice friendly: keep the outer 56 px as the frame.
"""

from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT.parent / "Content" / "Data" / "UI"
OUTPUT.mkdir(parents=True, exist_ok=True)


def octagon(size: tuple[int, int], cut: int) -> list[tuple[int, int]]:
    w, h = size
    return [
        (cut, 0), (w - cut, 0), (w - 1, cut), (w - 1, h - cut - 1),
        (w - cut - 1, h - 1), (cut, h - 1), (0, h - cut - 1), (0, cut),
    ]


def vertical_gradient(size: tuple[int, int], top: tuple[int, int, int, int],
                      bottom: tuple[int, int, int, int]) -> Image.Image:
    w, h = size
    image = Image.new("RGBA", size)
    pixels = image.load()
    for y in range(h):
        t = y / max(1, h - 1)
        color = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(4))
        for x in range(w):
            pixels[x, y] = color
    return image


def add_scanlines(image: Image.Image, alpha: int = 24) -> None:
    pixels = image.load()
    w, h = image.size
    for y in range(0, h, 4):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            if a:
                pixels[x, y] = (min(255, r + 18), min(255, g + 34), min(255, b + 44), a)


def build_button() -> None:
    w, h = 512, 160
    scale = 2
    canvas = Image.new("RGBA", (w * scale, h * scale), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)
    shape = octagon((w * scale, h * scale), 26 * scale)

    # Outer neon glow, then the dark body and the bright double frame.
    draw.polygon(shape, fill=(4, 18, 38, 248))
    fill = vertical_gradient((w * scale, h * scale), (22, 62, 100, 250), (6, 20, 44, 252))
    mask = Image.new("L", fill.size, 0)
    ImageDraw.Draw(mask).polygon(shape, fill=255)
    canvas = Image.composite(fill, canvas, mask)
    draw = ImageDraw.Draw(canvas)

    # Chunky cyan outer frame and magenta inner pinstripe.
    draw.line(shape + [shape[0]], fill=(150, 250, 255, 255), width=10 * scale, joint="curve")
    draw.line(shape + [shape[0]], fill=(44, 170, 220, 255), width=5 * scale, joint="curve")
    inner = octagon((w * scale - 30 * scale, h * scale - 30 * scale), 18 * scale)
    inner = [(x + 15 * scale, y + 15 * scale) for x, y in inner]
    draw.line(inner + [inner[0]], fill=(255, 70, 190, 235), width=3 * scale, joint="curve")
    draw.line(inner + [inner[0]], fill=(255, 240, 150, 180), width=1 * scale, joint="curve")

    # Top highlight and bottom shade give the frame a 16-bit bevel.
    draw.line([(54 * scale, 12 * scale), ((w - 54) * scale, 12 * scale)],
              fill=(220, 255, 255, 220), width=3 * scale)
    draw.line([(54 * scale, (h - 12) * scale), ((w - 54) * scale, (h - 12) * scale)],
              fill=(0, 90, 140, 220), width=4 * scale)

    # Corner rivets.
    for cx, cy in ((28, 28), (w - 28, 28), (28, h - 28), (w - 28, h - 28)):
        draw.rectangle([(cx - 5) * scale, (cy - 5) * scale, (cx + 5) * scale, (cy + 5) * scale],
                       fill=(255, 245, 170, 255), outline=(255, 60, 180, 255), width=2 * scale)

    add_scanlines(canvas, 20)
    canvas = canvas.resize((w, h), Image.Resampling.LANCZOS)
    canvas.save(OUTPUT / "WS2_TitleButton.png")


def build_panel() -> None:
    w, h = 512, 512
    scale = 2
    canvas = Image.new("RGBA", (w * scale, h * scale), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)
    shape = octagon((w * scale, h * scale), 22 * scale)
    draw.polygon(shape, fill=(3, 12, 28, 222))
    fill = vertical_gradient((w * scale, h * scale), (8, 28, 52, 232), (3, 10, 24, 238))
    mask = Image.new("L", fill.size, 0)
    ImageDraw.Draw(mask).polygon(shape, fill=255)
    canvas = Image.composite(fill, canvas, mask)
    draw = ImageDraw.Draw(canvas)

    # Double border and corner brackets.
    draw.line(shape + [shape[0]], fill=(70, 220, 245, 235), width=7 * scale, joint="curve")
    draw.line(shape + [shape[0]], fill=(255, 245, 160, 190), width=2 * scale, joint="curve")
    inner = octagon((w * scale - 34 * scale, h * scale - 34 * scale), 16 * scale)
    inner = [(x + 17 * scale, y + 17 * scale) for x, y in inner]
    draw.line(inner + [inner[0]], fill=(255, 70, 190, 150), width=2 * scale, joint="curve")

    # Pixel grid faintly visible through the panel.
    for x in range(32, w - 24, 32):
        draw.line([(x * scale, 30 * scale), (x * scale, (h - 30) * scale)],
                  fill=(80, 190, 230, 20), width=scale)
    for y in range(32, h - 24, 32):
        draw.line([(30 * scale, y * scale), ((w - 30) * scale, y * scale)],
                  fill=(80, 190, 230, 20), width=scale)

    # Bright corner brackets.
    arm = 42
    for cx, cy, dx, dy in ((18, 18, 1, 1), (w - 18, 18, -1, 1),
                           (18, h - 18, 1, -1), (w - 18, h - 18, -1, -1)):
        draw.line([((cx + dx * arm) * scale, cy * scale), (cx * scale, cy * scale),
                   (cx * scale, (cy + dy * arm) * scale)],
                  fill=(255, 245, 160, 255), width=4 * scale)

    add_scanlines(canvas, 18)
    canvas = canvas.resize((w, h), Image.Resampling.LANCZOS)
    canvas.save(OUTPUT / "WS2_MenuPanel.png")


def build_cloud() -> None:
    # Draw at 64x32, then upscale without smoothing for a true pixel silhouette.
    w, h = 64, 32
    image = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    puffs = (
        (8, 20, 12), (18, 16, 14), (30, 14, 16), (42, 18, 13), (52, 21, 10),
        (24, 22, 12), (40, 23, 12), (14, 24, 9), (50, 25, 8),
    )
    for cx, cy, radius in puffs:
        draw.ellipse((cx - radius, cy - radius // 2, cx + radius, cy + radius // 2),
                     fill=(238, 250, 255, 235))
    # Flatten the bottom and add blue undersides.
    draw.rectangle((6, 21, 58, 27), fill=(238, 250, 255, 240))
    for cx, cy, radius in puffs:
        draw.ellipse((cx - radius, cy + 1 - radius // 3, cx + radius, cy + 4 + radius // 3),
                     fill=(150, 215, 245, 120))
    draw.rectangle((8, 26, 56, 29), fill=(110, 185, 230, 110))
    # Cut the hard rectangular base into a pixel-stepped edge.
    pixels = image.load()
    for x in range(w):
        for y in range(h):
            if y > 28 or (y == 28 and (x < 12 or x > 52)):
                pixels[x, y] = (0, 0, 0, 0)
    image = image.resize((512, 256), Image.Resampling.NEAREST)
    image.save(OUTPUT / "WS2_CloudPuff.png")


def build_sun() -> None:
    size = 256
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    pixels = image.load()
    cx = cy = size // 2
    radius = 118
    for y in range(size):
        dy = y - cy
        if abs(dy) > radius:
            continue
        half = int((radius * radius - dy * dy) ** 0.5)
        # SNES sunset stripes: full circle at the top, gaps toward the bottom.
        if dy > 10 and (y // 8) % 2 == 0:
            continue
        t = (dy + radius) / (2 * radius)
        r = int(255 - 10 * t)
        g = int(236 - 96 * t)
        b = int(130 - 30 * t)
        for x in range(cx - half, cx + half):
            pixels[x, y] = (r, g, b, 255)
    image.save(OUTPUT / "WS2_Sun.png")


def main() -> None:
    build_button()
    build_panel()
    build_cloud()
    build_sun()
    print(f"wrote UI textures to {OUTPUT}")


if __name__ == "__main__":
    main()
