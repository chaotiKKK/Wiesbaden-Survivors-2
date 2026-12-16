"""Build the WS2 display typeface: a chunky, italic 5x7 pixel font.

The font is a real TTF so Slate can use it for headings and buttons.  It is
deliberately blocky and slightly slanted, like a 16-bit console title screen.
Umlauts carry two pixels in the top row.  Lowercase maps to the uppercase
glyphs so every label has the same silhouette.
"""

from __future__ import annotations

from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT.parent / "Content" / "Data" / "Fonts" / "WS2NeonRidge.ttf"
PIXEL = 100
SLANT = 0.14
ASCENT = 800

GLYPHS = {
    "A": (
        ".###.",
        "#...#",
        "#...#",
        "#####",
        "#...#",
        "#...#",
        "#...#",
    ),
    "B": (
        "####.",
        "#...#",
        "#...#",
        "####.",
        "#...#",
        "#...#",
        "####.",
    ),
    "C": (
        ".####",
        "#....",
        "#....",
        "#....",
        "#....",
        "#....",
        ".####",
    ),
    "D": (
        "####.",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "####.",
    ),
    "E": (
        "#####",
        "#....",
        "#....",
        "####.",
        "#....",
        "#....",
        "#####",
    ),
    "F": (
        "#####",
        "#....",
        "#....",
        "####.",
        "#....",
        "#....",
        "#....",
    ),
    "G": (
        ".####",
        "#....",
        "#....",
        "#.###",
        "#...#",
        "#...#",
        ".####",
    ),
    "H": (
        "#...#",
        "#...#",
        "#...#",
        "#####",
        "#...#",
        "#...#",
        "#...#",
    ),
    "I": (
        "#####",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "#####",
    ),
    "J": (
        "..###",
        "...#.",
        "...#.",
        "...#.",
        "...#.",
        "#..#.",
        ".##..",
    ),
    "K": (
        "#...#",
        "#..#.",
        "#.#..",
        "##...",
        "#.#..",
        "#..#.",
        "#...#",
    ),
    "L": (
        "#....",
        "#....",
        "#....",
        "#....",
        "#....",
        "#....",
        "#####",
    ),
    "M": (
        "#...#",
        "##.##",
        "#.#.#",
        "#.#.#",
        "#...#",
        "#...#",
        "#...#",
    ),
    "N": (
        "#...#",
        "##..#",
        "#.#.#",
        "#.#.#",
        "#..##",
        "#...#",
        "#...#",
    ),
    "O": (
        ".###.",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        ".###.",
    ),
    "P": (
        "####.",
        "#...#",
        "#...#",
        "####.",
        "#....",
        "#....",
        "#....",
    ),
    "Q": (
        ".###.",
        "#...#",
        "#...#",
        "#...#",
        "#.#.#",
        "#..#.",
        ".##.#",
    ),
    "R": (
        "####.",
        "#...#",
        "#...#",
        "####.",
        "#.#..",
        "#..#.",
        "#...#",
    ),
    "S": (
        ".####",
        "#....",
        "#....",
        ".###.",
        "....#",
        "....#",
        "####.",
    ),
    "T": (
        "#####",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
    ),
    "U": (
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        ".###.",
    ),
    "V": (
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        ".#.#.",
        "..#..",
    ),
    "W": (
        "#...#",
        "#...#",
        "#...#",
        "#.#.#",
        "#.#.#",
        "##.##",
        "#...#",
    ),
    "X": (
        "#...#",
        "#...#",
        ".#.#.",
        "..#..",
        ".#.#.",
        "#...#",
        "#...#",
    ),
    "Y": (
        "#...#",
        "#...#",
        ".#.#.",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
    ),
    "Z": (
        "#####",
        "....#",
        "...#.",
        "..#..",
        ".#...",
        "#....",
        "#####",
    ),
    "0": (
        ".###.",
        "#...#",
        "#..##",
        "#.#.#",
        "##..#",
        "#...#",
        ".###.",
    ),
    "1": (
        "..#..",
        ".##..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        ".###.",
    ),
    "2": (
        ".###.",
        "#...#",
        "....#",
        "...#.",
        "..#..",
        ".#...",
        "#####",
    ),
    "3": (
        "####.",
        "....#",
        "....#",
        ".###.",
        "....#",
        "....#",
        "####.",
    ),
    "4": (
        "...#.",
        "..##.",
        ".#.#.",
        "#..#.",
        "#####",
        "...#.",
        "...#.",
    ),
    "5": (
        "#####",
        "#....",
        "####.",
        "....#",
        "....#",
        "#...#",
        ".###.",
    ),
    "6": (
        ".###.",
        "#....",
        "#....",
        "####.",
        "#...#",
        "#...#",
        ".###.",
    ),
    "7": (
        "#####",
        "....#",
        "...#.",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
    ),
    "8": (
        ".###.",
        "#...#",
        "#...#",
        ".###.",
        "#...#",
        "#...#",
        ".###.",
    ),
    "9": (
        ".###.",
        "#...#",
        "#...#",
        ".####",
        "....#",
        "....#",
        ".###.",
    ),
    "space": (
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
    ),
    ".": (
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
        ".##..",
        ".##..",
    ),
    ",": (
        ".....",
        ".....",
        ".....",
        ".....",
        ".##..",
        ".##..",
        ".#...",
    ),
    ":": (
        ".....",
        ".##..",
        ".##..",
        ".....",
        ".##..",
        ".##..",
        ".....",
    ),
    ";": (
        ".....",
        ".##..",
        ".##..",
        ".....",
        ".##..",
        ".##..",
        ".#...",
    ),
    "!": (
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        ".....",
        "..#..",
    ),
    "?": (
        ".###.",
        "#...#",
        "....#",
        "...#.",
        "..#..",
        ".....",
        "..#..",
    ),
    "-": (
        ".....",
        ".....",
        ".....",
        "#####",
        ".....",
        ".....",
        ".....",
    ),
    "/": (
        "....#",
        "...#.",
        "...#.",
        "..#..",
        ".#...",
        ".#...",
        "#....",
    ),
    "&": (
        ".##..",
        "#..#.",
        "#.#..",
        ".#...",
        "#.#.#",
        "#..#.",
        ".##.#",
    ),
    "+": (
        ".....",
        "..#..",
        "..#..",
        "#####",
        "..#..",
        "..#..",
        ".....",
    ),
    "(": (
        "...#.",
        "..#..",
        ".#...",
        ".#...",
        ".#...",
        "..#..",
        "...#.",
    ),
    ")": (
        ".#...",
        "..#..",
        "...#.",
        "...#.",
        "...#.",
        "..#..",
        ".#...",
    ),
    "'": (
        "..#..",
        "..#..",
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
    ),
    "Ä": (
        ".#.#.",
        ".###.",
        "#...#",
        "#...#",
        "#####",
        "#...#",
        "#...#",
        "#...#",
    ),
    "Ö": (
        ".#.#.",
        ".###.",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        ".###.",
    ),
    "Ü": (
        ".#.#.",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        "#...#",
        ".###.",
    ),
    '"': (
        ".#.#.",
        ".#.#.",
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
    ),
    "·": (
        ".....",
        ".....",
        ".....",
        "..#..",
        ".....",
        ".....",
        ".....",
    ),
    "…": (
        ".....",
        ".....",
        ".....",
        ".....",
        "#.#.#",
        ".....",
        ".....",
    ),
    "%": (
        "##..#",
        "##.#.",
        "...#.",
        "..#..",
        ".#...",
        "#.##.",
        "#.##.",
    ),
    "[": (
        "..###",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..###",
    ),
    "]": (
        "###..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "..#..",
        "###..",
    ),
    "€": (
        "..###",
        ".#...",
        ".#...",
        "####.",
        ".#...",
        ".#...",
        "..###",
    ),
    "–": (
        ".....",
        ".....",
        ".....",
        ".###.",
        ".....",
        ".....",
        ".....",
    ),
    "—": (
        ".....",
        ".....",
        ".....",
        "#####",
        ".....",
        ".....",
        ".....",
    ),
    "„": (
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
        ".#.#.",
        ".#.#.",
    ),
    "“": (
        ".#.#.",
        ".#.#.",
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
    ),
    "”": (
        ".#.#.",
        ".#.#.",
        ".....",
        ".....",
        ".....",
        ".....",
        ".....",
    ),
    "•": (
        ".....",
        ".....",
        "..#..",
        ".###.",
        "..#..",
        ".....",
        ".....",
    ),
    "▶": (
        "#....",
        "##...",
        "###..",
        "####.",
        "###..",
        "##...",
        "#....",
    ),
    "◀": (
        "....#",
        "...##",
        "..###",
        ".####",
        "..###",
        "...##",
        "....#",
    ),
    "✦": (
        ".....",
        "..#..",
        ".###.",
        "#####",
        ".###.",
        "..#..",
        ".....",
    ),
}


GLYPH_NAMES = {
    "…": "ellipsis",
    "€": "Euro",
    "–": "endash",
    "—": "emdash",
    "„": "quotedblbase",
    "“": "quoteleft",
    "”": "quoteright",
    "•": "bullet",
    "▶": "triangleright",
    "◀": "triangleleft",
    "✦": "star4",
}


def runs_for(pattern: tuple[str, ...]):
    """Merge horizontal runs over consecutive rows into rectangles."""
    active: dict[tuple[int, int], int] = {}
    rectangles: list[tuple[int, int, int, int]] = []
    for row, line in enumerate(pattern):
        runs: set[tuple[int, int]] = set()
        column = 0
        while column < len(line):
            if line[column] != "#":
                column += 1
                continue
            start = column
            while column < len(line) and line[column] == "#":
                column += 1
            runs.add((start, column))
        for key in list(active):
            if key not in runs:
                rectangles.append((key[0], key[1], active.pop(key), row))
        for key in runs:
            if key not in active:
                active[key] = row
    for key, start_row in active.items():
        rectangles.append((key[0], key[1], start_row, len(pattern)))
    return rectangles


def glyph_from_pattern(pattern: tuple[str, ...]):
    if len(pattern) == 7:
        pattern = (".....",) + pattern
    if len(pattern) != 8 or any(len(row) != 5 for row in pattern):
        raise ValueError(f"Bad glyph pattern: {pattern}")
    pen = TTGlyphPen(None)
    for x0, x1, row0, row1 in runs_for(pattern):
        y_top = ASCENT - row0 * PIXEL
        y_bottom = ASCENT - row1 * PIXEL
        left = x0 * PIXEL
        right = x1 * PIXEL
        points = [
            (left + SLANT * y_top, y_top),
            (left + SLANT * y_bottom, y_bottom),
            (right + SLANT * y_bottom, y_bottom),
            (right + SLANT * y_top, y_top),
        ]
        pen.moveTo(points[0])
        for point in points[1:]:
            pen.lineTo(point)
        pen.closePath()
    return pen.glyph()


def main():
    glyph_order = [".notdef"] + [GLYPH_NAMES.get(name, name) for name in GLYPHS]
    glyphs = {".notdef": TTGlyphPen(None).glyph()}
    metrics = {".notdef": (600, 0), "space": (300, 0)}
    for name, pattern in GLYPHS.items():
        glyph_name = GLYPH_NAMES.get(name, name)
        glyphs[glyph_name] = glyph_from_pattern(pattern)
        metrics[glyph_name] = (600, 0) if name != "space" else (300, 0)

    cmap = {0x20: "space"}
    for code in range(ord("A"), ord("Z") + 1):
        cmap[code] = chr(code)
    for code in range(ord("a"), ord("z") + 1):
        cmap[code] = chr(code).upper()
    for code in range(ord("0"), ord("9") + 1):
        cmap[code] = chr(code)
    for char in ".,:;!?- /&+()'\"·…%[]€–—„“”•▶◀✦":
        if char != " " and char in GLYPHS:
            cmap[ord(char)] = GLYPH_NAMES.get(char, char)
    cmap.update({0xC4: "Ä", 0xD6: "Ö", 0xDC: "Ü", 0xE4: "Ä", 0xF6: "Ö", 0xFC: "Ü", 0xDF: "S"})

    builder = FontBuilder(1000, isTTF=True)
    builder.setupGlyphOrder(glyph_order)
    builder.setupCharacterMap(cmap)
    builder.setupGlyf(glyphs)
    builder.setupHorizontalMetrics(metrics)
    builder.setupHorizontalHeader(ascent=ASCENT, descent=-200)
    builder.setupNameTable({
        "familyName": "WS2 Neon Ridge",
        "styleName": "Regular",
        "uniqueFontIdentifier": "WS2NeonRidge-Regular",
        "fullName": "WS2 Neon Ridge Regular",
        "psName": "WS2NeonRidge-Regular",
        "version": "Version 1.0",
    })
    builder.setupOS2(sTypoAscender=ASCENT, sTypoDescender=-200, usWinAscent=900, usWinDescent=200)
    builder.setupPost()
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    builder.save(str(OUTPUT))
    print(f"wrote {OUTPUT} ({OUTPUT.stat().st_size} bytes, {len(GLYPHS)} glyphs)")


if __name__ == "__main__":
    main()
