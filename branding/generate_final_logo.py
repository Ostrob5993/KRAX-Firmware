"""KRAX final logo: pixel-art K with neon green outline, glow, dotted pixel ring."""
import os
import math
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageEnhance

OUT = os.path.dirname(os.path.abspath(__file__))
SZN = 1024
BG = (0, 0, 0)
GREEN = (0, 214, 0)
GREEN_BRIGHT = (0, 236, 0)
WHITE = (255, 255, 255)

# Grid geometry for the K glyph
GW, GH = 24, 22
CELL = 17
OX = (SZN - GW * CELL) // 2
OY = (SZN - GH * CELL) // 2 - 8


def inside_k(x, y):
    """Cell-center test in grid coordinates (x right, y down)."""
    # Stem
    if 5 <= x <= 10 and 0 <= y <= 22:
        return True
    # Left serifs (top / bottom)
    if 1 <= x <= 12 and (y <= 2 or y >= 20):
        return True
    # Right serifs (top / bottom)
    if 15 <= x <= 23 and (y <= 2 or y >= 20):
        return True
    # Upper diagonal band
    if 1.2 <= y <= 11.6:
        line_x = 19.5 - (y - 1.2) * (8.0 / 10.3)
        if abs(x - line_x) <= 3.0:
            return True
    # Lower diagonal band
    if 11.0 <= y <= 20.8:
        line_x = 11.5 + (y - 11.5) * (8.5 / 9.3)
        if abs(x - line_x) <= 3.0:
            return True
    return False


def k_cells():
    white = set()
    for r in range(GH):
        for c in range(GW):
            if inside_k(c + 0.5, r + 0.5):
                white.add((c, r))
    border = set()
    for (c, r) in white:
        for dc in (-1, 0, 1):
            for dr in (-1, 0, 1):
                if dc == 0 and dr == 0:
                    continue
                cc, rr = c + dc, r + dr
                if 0 <= cc < GW and 0 <= rr < GH and (cc, rr) not in white:
                    border.add((cc, rr))
    return white, border


def px(c):
    return OX + c * CELL


def py(r):
    return OY + r * CELL


def draw_dot_ring(d, cx, cy, radius, color, size=5, step_deg=1.5):
    """Dotted pixel circle with dash gaps; diagonal arcs brighter."""
    ang = 0.0
    while ang < 360.0:
        a_eff = (ang + 45.0) % 360.0
        on = (a_eff % 150.0) < 122.0
        if on:
            r = math.radians(ang)
            x = cx + radius * math.cos(r)
            y = cy + radius * math.sin(r)
            # brighter on diagonal quadrants
            diag = (a_eff % 90.0) < 26.0 or (a_eff % 90.0) > 64.0
            col = GREEN_BRIGHT if diag else color
            d.rectangle((x - size / 2, y - size / 2, x + size / 2, y + size / 2), fill=col)
        ang += step_deg


def dotted_line_h(d, x0, x1, y, color, size=6, step=14, dash=8, gap=9):
    x = x0
    while x <= x1:
        seg_end = min(x + dash, x1)
        xx = x
        while xx <= seg_end:
            d.rectangle((xx - size / 2, y - size / 2, xx + size / 2, y + size / 2), fill=color)
            xx += step / 2
        x += dash + gap


def dotted_line_v(d, x, y0, y1, color, size=6, step=14, dash=8, gap=9):
    y = y0
    while y <= y1:
        seg_end = min(y + dash, y1)
        yy = y
        while yy <= seg_end:
            d.rectangle((x - size / 2, yy - size / 2, x + size / 2, yy + size / 2), fill=color)
            yy += step / 2
        y += dash + gap


def main():
    white, border = k_cells()

    # ---------------- Layer 1: scene (ring, crosshairs, squares) ----------------
    scene = Image.new("RGB", (SZN, SZN), BG)
    d = ImageDraw.Draw(scene)
    cx, cy = SZN // 2, SZN // 2 - 8

    draw_dot_ring(d, cx, cy, 282, (0, 110, 0), size=5)

    # Crosshair ticks (top, bottom, left, right)
    dotted_line_v(d, cx, cy - 332, cy - 250, GREEN_BRIGHT, size=7)
    dotted_line_h(d, cx - 115, cx - 58, cy - 298, GREEN_BRIGHT, size=7)
    dotted_line_h(d, cx + 58, cx + 115, cy - 298, GREEN_BRIGHT, size=7)

    dotted_line_v(d, cx, cy + 250, cy + 332, GREEN_BRIGHT, size=7)
    dotted_line_h(d, cx - 115, cx - 58, cy + 298, GREEN_BRIGHT, size=7)
    dotted_line_h(d, cx + 58, cx + 115, cy + 298, GREEN_BRIGHT, size=7)

    dotted_line_h(d, cx - 332, cx - 250, cy, GREEN_BRIGHT, size=7)
    dotted_line_v(d, cx - 298, cy - 115, cy - 58, GREEN_BRIGHT, size=7)
    dotted_line_v(d, cx - 298, cy + 58, cy + 115, GREEN_BRIGHT, size=7)

    dotted_line_h(d, cx + 250, cx + 332, cy, GREEN_BRIGHT, size=7)
    dotted_line_v(d, cx + 298, cy - 115, cy - 58, GREEN_BRIGHT, size=7)
    dotted_line_v(d, cx + 298, cy + 58, cy + 115, GREEN_BRIGHT, size=7)

    # Scattered pixel squares (layout inspired by the reference)
    squares = [
        (cx - 255, cy - 150, 16), (cx + 255, cy - 150, 16),
        (cx - 220, cy - 60, 14), (cx + 240, cy - 90, 12),
        (cx - 200, cy + 120, 12), (cx - 140, cy + 205, 16),
        (cx + 140, cy + 210, 12), (cx + 225, cy + 140, 18),
        (cx + 250, cy + 40, 10), (cx + 235, cy - 35, 11),
        (cx - 260, cy + 60, 11), (cx - 300, cy - 20, 8),
        (cx + 240, cy - 225, 10), (cx - 250, cy - 215, 10),
        (cx + 70, cy - 245, 8), (cx - 90, cy - 240, 8),
        (cx + 185, cy + 250, 8), (cx - 205, cy + 250, 8),
    ]
    for (x, y, s) in squares:
        d.rectangle((x - s / 2, y - s / 2, x + s / 2, y + s / 2), fill=GREEN_BRIGHT)

    # Faint horizontal scan streaks
    for yy in (cy - 168, cy - 112, cy + 105, cy + 165):
        d.line((cx - 380, yy, cx + 380, yy), fill=(0, 38, 0), width=2)

    # ---------------- Layer 2: K glyph + silhouette mask ----------------
    k_layer = Image.new("RGB", (SZN, SZN), BG)
    kd = ImageDraw.Draw(k_layer)
    sil = Image.new("L", (SZN, SZN), 0)
    sd = ImageDraw.Draw(sil)
    for (c, r) in border:
        box = (px(c), py(r), px(c) + CELL - 1, py(r) + CELL - 1)
        kd.rectangle(box, fill=GREEN)
        sd.rectangle(box, fill=255)
    for (c, r) in white:
        box = (px(c), py(r), px(c) + CELL - 1, py(r) + CELL - 1)
        kd.rectangle(box, fill=WHITE)
        sd.rectangle(box, fill=255)

    # ---------------- Glows ----------------
    # Wide green halo from the K silhouette only
    halo_src = Image.composite(Image.new("RGB", (SZN, SZN), (0, 150, 0)),
                               Image.new("RGB", (SZN, SZN), BG), sil)
    halo = halo_src.filter(ImageFilter.GaussianBlur(42))
    halo = ImageEnhance.Brightness(halo).enhance(1.35)

    # Tight bright rim
    rim_src = Image.composite(Image.new("RGB", (SZN, SZN), GREEN_BRIGHT),
                              Image.new("RGB", (SZN, SZN), BG), sil)
    rim = rim_src.filter(ImageFilter.GaussianBlur(7))
    rim = ImageEnhance.Brightness(rim).enhance(0.55)

    # Scene glow (ring/dots)
    scene_glow = scene.filter(ImageFilter.GaussianBlur(5))
    scene_glow = ImageEnhance.Brightness(scene_glow).enhance(0.45)

    out = ImageChops.add(ImageChops.add(scene, scene_glow), ImageChops.add(halo, rim))
    # Paste crisp K on top
    out.paste(k_layer, mask=sil)

    path = os.path.join(OUT, "logo-final.png")
    out.save(path)
    print("saved", path)


if __name__ == "__main__":
    main()
