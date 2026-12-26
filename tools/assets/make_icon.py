#!/usr/bin/env python3
"""Generate the Blackbox app icon (Graphite Glass identity).

Draws the brand mark: graphite glass tile, one accent gradient orb with a
glass highlight, and the omnibox 'S' glow. Output: PNG sizes for Linux,
plus a multi-size Windows .ico. Pure Pillow, no network."""
from PIL import Image, ImageDraw
import os

OUT_DIR = os.path.join(os.path.dirname(__file__), '..', '..', 'browser', 'build-res', 'icons')

BG_TOP = (18, 21, 29)      # #12151D graphite
BG_BOT = (27, 39, 64)      # deep blue tint
ACCENT_A = (61, 127, 255)  # #3D7FFF
ACCENT_B = (139, 92, 255)  # #8B5CFF
TEXT = (242, 244, 248)     # #F2F4F8


def rounded_gradient(size, radius_frac=0.22):
    s = size
    img = Image.new('RGBA', (s, s), (0, 0, 0, 0))
    grad = Image.new('RGBA', (s, s))
    px = grad.load()
    for y in range(s):
        t = y / max(s - 1, 1)
        r = int(BG_TOP[0] + (BG_BOT[0] - BG_TOP[0]) * t)
        g = int(BG_TOP[1] + (BG_BOT[1] - BG_TOP[1]) * t)
        b = int(BG_TOP[2] + (BG_BOT[2] - BG_TOP[2]) * t)
        for x in range(s):
            px[x, y] = (r, g, b, 255)
    mask = Image.new('L', (s, s), 0)
    d = ImageDraw.Draw(mask)
    d.rounded_rectangle([0, 0, s - 1, s - 1], radius=int(s * radius_frac), fill=255)
    img.paste(grad, (0, 0), mask)
    return img


def accent_orb(img, s):
    """One big gradient orb, lower-left, with a glass highlight — the brand dot."""
    orb = Image.new('RGBA', (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(orb)
    cx, cy, r = int(s * 0.40), int(s * 0.58), int(s * 0.26)
    steps = 180
    for i in range(steps):
        t = i / steps
        x0 = cx - r + t * 2 * r
        w = max(1, int(2 * (r ** 2 - (x0 - cx) ** 2) ** 0.5)) if abs(x0 - cx) < r else 1
        col = tuple(int(ACCENT_A[k] + (ACCENT_B[k] - ACCENT_A[k]) * t) for k in range(3))
        d.ellipse([x0 - w / 2, cy - w / 2, x0 + w / 2, cy + w / 2], fill=col + (255,))
    hl = Image.new('RGBA', (s, s), (0, 0, 0, 0))
    dh = ImageDraw.Draw(hl)
    dh.ellipse([cx - r * 0.62, cy - r * 0.72, cx + r * 0.1, cy - r * 0.05], fill=(255, 255, 255, 90))
    orb = Image.alpha_composite(orb, hl)
    return Image.alpha_composite(img, orb)


def magnifier(img, s):
    """A crisp white magnifier — the 'search' in Blackbox."""
    d = ImageDraw.Draw(img)
    cx, cy, r = int(s * 0.52), int(s * 0.46), int(s * 0.17)
    w = max(3, int(s * 0.055))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=TEXT + (255,), width=w)
    hx, hy = cx + int(r * 0.74), cy + int(r * 0.74)
    d.line([cx + int(r * 0.72), cy + int(r * 0.72), hx + int(s * 0.10), hy + int(s * 0.10)],
           fill=TEXT + (255,), width=w)
    d.line([cx + int(r * 0.72), cy + int(r * 0.72), hx + int(s * 0.10), hy + int(s * 0.10)],
           fill=TEXT + (255,), width=w)
    return img


def make(size):
    img = rounded_gradient(size)
    img = accent_orb(img, size)
    img = magnifier(img, size)
    return img


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    base = make(512)
    sizes = [512, 256, 128, 64, 48, 32, 16]
    pngs = {}
    for sz in sizes:
        p = os.path.join(OUT_DIR, f'icon-{sz}.png' if sz != 512 else 'icon.png')
        base.resize((sz, sz), Image.LANCZOS).save(p)
        pngs[sz] = p
        print('wrote', p)
    ico = os.path.join(OUT_DIR, 'icon.ico')
    base.save(ico, sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    print('wrote', ico)


if __name__ == '__main__':
    main()
