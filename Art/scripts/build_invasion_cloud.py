"""Build the soft, tile-free cloud sprites shared by the arena and title."""

from pathlib import Path
from random import Random

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
WIDTH, HEIGHT = 512, 256
random = Random(23107)
shapes = Image.new("L", (WIDTH, HEIGHT))
brush = ImageDraw.Draw(shapes)
for _ in range(82):
    x = random.gauss(256, 91)
    y = random.gauss(126, 37)
    radius = random.uniform(11, 42)
    brush.ellipse((x - radius * 1.77, y - radius * .62, x + radius * 1.77, y + radius * .62),
                  fill=random.randint(55, 205))
wisps = shapes.filter(ImageFilter.GaussianBlur(10))
edge = Image.new("L", (WIDTH, HEIGHT))
ImageDraw.Draw(edge).ellipse((2, 5, WIDTH - 2, HEIGHT - 5), fill=255)
mask = ImageChops.multiply(wisps, edge.filter(ImageFilter.GaussianBlur(15)))
rgb = Image.new("RGBA", (WIDTH, HEIGHT), (255, 255, 255))
rgb.putalpha(mask)
rgb.save(ROOT / "Content/Data/InvasionCloud.png", optimize=True)
