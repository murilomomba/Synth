#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# AURA Keys: draws the power-on picture assets/aura-splash.png (the family icon: dotted ring, disc, white A, amber wave).
import math, pathlib
from PIL import Image, ImageDraw, ImageFont
root = pathlib.Path(__file__).resolve().parent.parent
S = 4; W = 240 * S
im = Image.new("RGB", (W, W), (20, 16, 13))
d = ImageDraw.Draw(im)
for y in range(W):                                   # a soft vertical gradient
    k = y / W
    d.line([(0, y), (W, y)], fill=(int(22 + 8 * (1 - k)), int(17 + 6 * (1 - k)), int(14 + 4 * (1 - k))))
cx, cy, sc = W // 2, 100 * S, 0.46 * S               # the icon's 512 units -> pixels
def P(x, y): return (cx + (x - 256) * sc, cy + (y - 256) * sc)
for i in range(52):                                  # the dotted ring (open at the bottom)
    a = math.radians(135 + i * (270 / 51.0) - 90 + 90)
    px, py = P(256 + 178 * math.cos(a), 256 + 178 * math.sin(a))
    r = 5 * sc
    d.ellipse([px - r, py - r, px + r, py + r], fill=(74, 62, 52))
r = 150 * sc
d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(42, 34, 28), outline=(62, 51, 42), width=int(4 * sc))
d.line([P(176, 342), P(256, 150), P(336, 342)], fill=(240, 232, 216), width=int(30 * sc), joint="curve")
wave = []
for t in range(0, 101):                              # the amber wave across the A
    u = t / 100.0
    x = 205 + 85 * u
    y = 280 - 28 * math.sin(u * math.pi * 2) * (1 if u < 1 else 0)
    wave.append(P(x, y))
d.line(wave, fill=(194, 96, 76), width=int(13 * sc), joint="curve")
r = 11 * sc; px, py = P(256, 70)
d.ellipse([px - r, py - r, px + r, py + r], fill=(194, 96, 76))
F = "assets/fonts/InterTight[wght].ttf"
f1 = ImageFont.truetype(str(root / F), 40 * S); f1.set_variation_by_axes([800])
f2 = ImageFont.truetype(str(root / F), 15 * S); f2.set_variation_by_axes([600])
f3 = ImageFont.truetype(str(root / F), 9 * S); f3.set_variation_by_axes([500])
def ctext(y, t, f, col, sp=0):
    w = sum(d.textlength(c, font=f) + sp for c in t) - sp
    x = W / 2 - w / 2
    for c in t:
        d.text((x, y), c, font=f, fill=col); x += d.textlength(c, font=f) + sp
ctext(172 * S, "AURA", f1, (240, 232, 216), 6 * S)
ctext(207 * S, "KEYS", f2, (194, 96, 76), 8 * S)
im.resize((240, 240), Image.LANCZOS).save(root / "assets" / "aura-splash.png")
print("ok")
