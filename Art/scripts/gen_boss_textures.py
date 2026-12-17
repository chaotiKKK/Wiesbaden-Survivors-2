"""Procedural base and glow textures for the eight arena bosses.

python Art/scripts/gen_boss_textures.py

Every boss gets its own tileable 512x512 base plate texture (shape motif,
boss colour, wear) and a matching glow texture (accent seams and core spots).
Tools/import_boss_textures.py imports both into /Game/Art/Bosses/Textures and
M_WS2BossSurface samples them on the instanced boss meshes.
"""
from __future__ import annotations

import colorsys
import hashlib
import json
import math
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "Content" / "Data" / "bosses.json"
EXPORT = ROOT / "Art" / "Export" / "Bosses"
OUT = ROOT / "Art" / "Textures" / "Bosses"
SIZE = 512

ACCENTS = {
    "kurhaus": "#ffe27a",
    "nerobahn": "#5dff9b",
    "kochbrunnen": "#ff8a3d",
    "rogueki": "#ff2e88",
    "bergbahn": "#7fe0a8",
    "sirenkollektiv": "#ff5ce0",
    "thermalquelle": "#ff9a3d",
    "marktturm": "#c7a6ff",
}
SHAPES = {
    "kurhaus": "brick",
    "nerobahn": "worm",
    "kochbrunnen": "hex",
    "rogueki": "prism",
    "bergbahn": "gear",
    "sirenkollektiv": "wave",
    "thermalquelle": "star",
    "marktturm": "cross",
}


def hex_rgb(value: str, fallback: str) -> tuple[float, float, float]:
    text = (value or fallback).strip().lstrip("#")
    if len(text) < 6:
        text = fallback.lstrip("#")
    return tuple(int(text[i:i + 2], 16) / 255.0 for i in (0, 2, 4))


def new_mask() -> tuple[Image.Image, ImageDraw.ImageDraw]:
    image = Image.new("L", (SIZE, SIZE), 0)
    return image, ImageDraw.Draw(image)


def draw_seams(shape: str, rng: np.random.Generator) -> tuple[Image.Image, Image.Image]:
    """Returns (seam mask, highlight mask) for the boss shape motif."""
    seam, d = new_mask()
    light, h = new_mask()
    if shape == "brick":
        row = 64
        for y in range(0, SIZE, row):
            d.line([(0, y), (SIZE, y)], fill=235, width=5)
            offset = (y // row % 2) * 64
            for x in range(-offset, SIZE + 128, 128):
                d.line([(x, y), (x, y + row)], fill=225, width=5)
                h.ellipse([x - 5, y - 5, x + 5, y + 5], fill=220)
                h.ellipse([x + 59, y + 27, x + 69, y + 37], fill=150)
    elif shape == "worm":
        step = 48
        for y in range(-step, SIZE + step, step):
            for x in range(-64, SIZE + 128, 96):
                ox = x + ((y // step) % 2) * 48
                d.arc([ox, y, ox + 96, y + step * 2], 200, 340, fill=230, width=5)
                h.arc([ox + 8, y + 5, ox + 88, y + step * 2 - 8], 215, 325, fill=140, width=2)
        for y in range(0, SIZE, step):
            d.line([(0, y), (SIZE, y)], fill=90, width=2)
    elif shape == "hex":
        r = 44.0
        w = math.sqrt(3.0) * r
        for row in range(-1, int(SIZE / (r * 1.5)) + 2):
            cy = row * r * 1.5
            for col in range(-1, int(SIZE / w) + 2):
                cx = col * w + (w / 2 if row % 2 else 0)
                pts = [(cx + r * math.cos(math.radians(60 * i)), cy + r * math.sin(math.radians(60 * i)))
                       for i in range(6)]
                d.polygon(pts, outline=225, width=4)
                h.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], fill=170)
    elif shape == "prism":
        step = 96
        for i in range(-SIZE, SIZE * 2, step):
            d.line([(i, 0), (i + SIZE, SIZE)], fill=215, width=4)
            d.line([(i, SIZE), (i + SIZE, 0)], fill=150, width=3)
        for _ in range(28):
            x = int(rng.integers(16, SIZE - 16))
            y = int(rng.integers(16, SIZE - 16))
            s = int(rng.integers(4, 9))
            h.polygon([(x, y - s), (x + s, y), (x, y + s), (x - s, y)], fill=210)
    elif shape == "gear":
        cx = cy = SIZE // 2
        for radius, width in ((60, 6), (128, 5), (196, 4), (250, 3)):
            d.ellipse([cx - radius, cy - radius, cx + radius, cy + radius], outline=225, width=width)
        for i in range(36):
            a = math.radians(i * 10)
            inner = 196 if i % 2 else 128
            d.line([(cx + math.cos(a) * inner, cy + math.sin(a) * inner),
                    (cx + math.cos(a) * 250, cy + math.sin(a) * 250)], fill=190, width=4)
            if i % 3 == 0:
                h.line([(cx + math.cos(a) * 60, cy + math.sin(a) * 60),
                        (cx + math.cos(a) * 250, cy + math.sin(a) * 250)], fill=140, width=2)
        h.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], fill=190)
    elif shape == "wave":
        for band in range(8):
            base = band * 64 + 32
            pts = []
            for x in range(0, SIZE + 8, 8):
                y = base + math.sin(x / SIZE * math.tau * 2 + band * 0.9) * 18
                pts.append((x, y))
            d.line(pts, fill=225, width=5)
            hp = [(x, y - 7) for x, y in pts]
            h.line(hp, fill=120, width=2)
        for _ in range(26):
            x = int(rng.integers(12, SIZE - 12))
            y = int(rng.integers(12, SIZE - 12))
            d.ellipse([x - 5, y - 5, x + 5, y + 5], fill=180)
    elif shape == "star":
        cx = cy = SIZE // 2
        for i in range(16):
            a = math.radians(i * 22.5)
            length = 250 if i % 2 == 0 else 150
            d.line([(cx, cy), (cx + math.cos(a) * length, cy + math.sin(a) * length)], fill=220, width=5)
            if i % 2 == 0:
                h.line([(cx + math.cos(a) * 50, cy + math.sin(a) * 50),
                        (cx + math.cos(a) * 220, cy + math.sin(a) * 220)], fill=150, width=3)
        for radius in (56, 118, 184):
            d.ellipse([cx - radius, cy - radius, cx + radius, cy + radius], outline=200, width=4)
        h.ellipse([cx - 30, cy - 30, cx + 30, cy + 30], fill=230)
    else:  # cross
        step = 128
        for gy in range(0, SIZE, step):
            for gx in range(0, SIZE, step):
                ox = gx + (step // 2 if (gy // step) % 2 else 0)
                d.rectangle([ox + 8, gy + 8, ox + step - 8, gy + step - 8], outline=220, width=4)
                cx, cy = ox + step // 2, gy + step // 2
                arm, thick = 30, 9
                d.rectangle([cx - arm, cy - thick, cx + arm, cy + thick], fill=190)
                d.rectangle([cx - thick, cy - arm, cx + thick, cy + arm], fill=190)
                h.ellipse([cx - 8, cy - 8, cx + 8, cy + 8], fill=220)
    return seam, light


def build_textures(boss_id: str, color_hex: str, accent_hex: str, seed: int):
    rng = np.random.default_rng(seed)
    shape = SHAPES.get(boss_id, "cross")
    seam, light = draw_seams(shape, rng)
    seam_f = np.asarray(seam.filter(ImageFilter.GaussianBlur(1.4)), dtype=np.float32) / 255.0
    light_f = np.asarray(light.filter(ImageFilter.GaussianBlur(0.8)), dtype=np.float32) / 255.0

    # Low-frequency panel variation + fine grain, both tileable enough for the
    # repeating primitive UVs of the boss meshes.
    coarse = rng.normal(0.0, 1.0, (16, 16)).astype(np.float32)
    coarse_img = Image.fromarray(np.uint8(np.clip(coarse * 38 + 128, 0, 255))).resize((SIZE, SIZE), Image.BICUBIC)
    coarse_f = (np.asarray(coarse_img, dtype=np.float32) - 128.0) / 128.0
    grain = rng.normal(0.0, 1.0, (SIZE, SIZE)).astype(np.float32)

    base_rgb = np.array(hex_rgb(color_hex, "#f4c25a"), dtype=np.float32)
    accent_rgb = np.array(hex_rgb(accent_hex, "#ffe27a"), dtype=np.float32)

    # Plate: boss colour pulled toward dark steel, worn by panel variation and
    # grain, recessed along the motif seams.
    steel = np.array([0.15, 0.17, 0.21], dtype=np.float32)
    plate = base_rgb[None, None, :] * 0.62 + steel[None, None, :] * 0.55
    shade = (0.86 + 0.30 * coarse_f + 0.10 * grain)[..., None]
    base = plate * shade
    base *= (1.0 - 0.62 * seam_f)[..., None]
    base += (accent_rgb * 0.55)[None, None, :] * light_f[..., None]
    base += 0.05 * base_rgb[None, None, :] * np.clip(grain - 0.6, 0.0, 1.0)[..., None]
    base = np.clip(base, 0.0, 1.0)
    base_img = Image.fromarray(np.uint8(base * 255.0 + 0.5), "RGB")

    # Glow: accent seams with a soft halo and small pulsing hot spots.
    halo = np.asarray(seam.filter(ImageFilter.GaussianBlur(5.0)), dtype=np.float32) / 255.0
    glow = (seam_f * 0.85 + halo * 0.45 + light_f * 0.55)[..., None] * accent_rgb[None, None, :]
    glow += (accent_rgb * 0.22)[None, None, :] * np.clip(grain * 0.5 + 0.3, 0.0, 1.0)[..., None] * halo[..., None]
    glow = np.clip(glow, 0.0, 1.0)
    glow_img = Image.fromarray(np.uint8(glow * 255.0 + 0.5), "RGB")
    return base_img, glow_img


def main() -> int:
    bosses = json.loads(DATA.read_text(encoding="utf-8"))
    manifest_path = EXPORT / "boss_manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8")) if manifest_path.is_file() else {"bosses": []}
    assets = {entry.get("id"): entry.get("asset") for entry in manifest.get("bosses", [])}
    OUT.mkdir(parents=True, exist_ok=True)
    textures = []
    for index, boss in enumerate(bosses):
        boss_id = boss["id"]
        asset = assets.get(boss_id) or ("SM_Boss_" + "".join(p.title() for p in boss_id.split("-")))
        suffix = asset[len("SM_Boss_"):] if asset.startswith("SM_Boss_") else asset
        accent = ACCENTS.get(boss_id, "#ffe27a")
        color = boss.get("col", "#f4c25a")
        base_img, glow_img = build_textures(boss_id, color, accent, 1984 + index * 97)
        for kind, image in (("Base", base_img), ("Glow", glow_img)):
            name = f"T_Boss_{suffix}_{kind}"
            path = OUT / f"{name}.png"
            image.save(path, "PNG", optimize=True)
            data = path.read_bytes()
            textures.append({
                "id": f"{boss_id}_{kind.lower()}",
                "boss": boss_id,
                "kind": kind,
                "asset": name,
                "png": str(path.relative_to(ROOT)).replace("\\", "/"),
                "bytes": len(data),
                "sha256": hashlib.sha256(data).hexdigest(),
            })
            print(f"[gen_boss_textures] {boss_id} {kind}: {path.name} {len(data)} bytes")
    out = EXPORT / "boss_texture_manifest.json"
    out.write_text(json.dumps({"size": SIZE, "textures": textures}, indent=2) + "\n", encoding="utf-8")
    print(f"[gen_boss_textures] {len(textures)} textures -> {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
