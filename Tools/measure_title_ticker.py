"""Measure the title-menu dedication marquee in a release capture.

The band is opaque and flush with the bottom edge. Only pixels inside the
band that match the pale-cyan caption colour count as glyphs, so the artwork
above the band cannot be mistaken for text. A gap of zero between the lowest
glyph row and the bottom edge would mean the caption is clipped.
"""
import sys

from PIL import Image


def is_caption(p):
    r, g, b = p
    return 120 <= r <= 255 and 175 <= g <= 255 and 195 <= b <= 255


for path in sys.argv[1:]:
    im = Image.open(path).convert("RGB")
    w, h = im.size
    px = im.load()
    band_top = h
    for y in range(h - 1, max(0, h - 120), -1):
        edge = [px[x, y] for x in (1, 2, 3, 4)]
        if max(max(abs(a - b) for a, b in zip(p, edge[0])) for p in edge) > 2:
            break
        band_top = y
    glyphs = []
    for y in range(band_top, h):
        n = sum(1 for x in range(0, w) if is_caption(px[x, y]))
        if n > 3:
            glyphs.append((y, n))
    print(f"{path}: {w}x{h}  Band {band_top}..{h - 1} ({h - band_top} px)")
    if glyphs:
        top, bottom = glyphs[0][0], glyphs[-1][0]
        print(f"  Text {top}..{bottom} ({bottom - top + 1} px hoch)")
        print(f"  Luft oben {top - band_top} px, Luft unten {h - 1 - bottom} px")
        print("  letzte Zeilen:", ", ".join(f"{y}:{n}" for y, n in glyphs[-4:]))
    else:
        print("  keine Textpixel gefunden")
