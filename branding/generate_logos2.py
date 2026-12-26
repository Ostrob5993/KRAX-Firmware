"""Smooth, crisp KRAX logo concepts (stroke-based vector look, 4x supersampling)."""
import os
import math
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageFont

OUT = os.path.dirname(os.path.abspath(__file__))
SZN = 800
S = 4  # supersampling factor
BIG = SZN * S
BG = (11, 13, 16)
NEON = (0, 229, 160, 255)
CYAN = (5, 217, 232, 255)
MINT = (140, 255, 220, 255)
DARK = (9, 12, 14, 255)
WHITE = (240, 255, 250, 255)
FONT_B = r"C:\Windows\Fonts\consolab.ttf"

TILE_W, TILE_H = 500, 540
FONT = ImageFont.truetype(FONT_B, 24)


def new_layer():
    return Image.new("RGBA", (BIG, BIG), (0, 0, 0, 0))


def fix_alpha(img):
    return img


def stroke(d, pts, color, w, caps=True):
    pts_s = [(x * S, y * S) for x, y in pts]
    d.line(pts_s, fill=color, width=int(w * S), joint="curve")
    if caps:
        r = w * S / 2.0
        for (x, y) in (pts_s[0], pts_s[-1]):
            d.ellipse((x - r, y - r, x + r, y + r), fill=color)


def finish(lay, glow_strength=0.45, blur=22):
    small = lay.resize((SZN, SZN), Image.LANCZOS)
    rgb = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    rgb.paste(small, mask=small.split()[3])
    g = rgb.filter(ImageFilter.GaussianBlur(blur))
    g = Image.eval(g, lambda v: int(v * glow_strength))
    base = Image.new("RGB", (SZN, SZN), BG)
    base = Image.alpha_composite(base.convert("RGBA"), small).convert("RGB")
    return ImageChops.add(base, g)


def draw_K(d, color, cx=330, cy=400, h=330, w=72, spread=230, cap=True):
    """Stroke K: stem + two diagonal arms, round caps."""
    top = cy - h
    bot = cy + h
    stroke(d, [(cx, top), (cx, bot)], color, w, cap)
    mid = cy + 6
    stroke(d, [(cx, mid), (cx + spread, top + 20)], color, w, cap)
    stroke(d, [(cx, mid), (cx + spread, bot - 20)], color, w, cap)


# ---------------------------------------------------------------------------
# 1. RING K
# ---------------------------------------------------------------------------
def logo_ring():
    lay = new_layer()
    d = ImageDraw.Draw(lay)
    c = SZN // 2
    r = 300
    d.ellipse(((c - r) * S, (c - r) * S, (c + r) * S, (c + r) * S),
              outline=(0, 150, 110, 255), width=10 * S)
    draw_K(d, NEON, cx=320, cy=400, h=215, w=74, spread=215)
    # cyan accent dots at arm tips
    for (x, y) in [(320 + 215, 185), (320 + 215, 615)]:
        rr = 15 * S
        d.ellipse((x * S - rr, y * S - rr, x * S + rr, y * S + rr), fill=CYAN)
    return finish(lay), "RING K"


# ---------------------------------------------------------------------------
# 2. TILE K (app icon, K cut out of a smooth gradient tile)
# ---------------------------------------------------------------------------
def logo_tile():
    lay = new_layer()
    d = ImageDraw.Draw(lay)
    # rounded square neon tile
    box = (150 * S, 150 * S, 650 * S, 650 * S)
    d.rounded_rectangle(box, radius=150 * S, fill=NEON)
    # cut-out K in dark
    draw_K(d, DARK, cx=320, cy=400, h=175, w=64, spread=170)
    # subtle inner ring
    d.rounded_rectangle((165 * S, 165 * S, 635 * S, 635 * S), radius=136 * S,
                        outline=(0, 190, 135, 255), width=4 * S)
    img = lay.resize((SZN, SZN), Image.LANCZOS)
    base = Image.new("RGB", (SZN, SZN), BG)
    return Image.alpha_composite(base.convert("RGBA"), img).convert("RGB"), "TILE K"


# ---------------------------------------------------------------------------
# 3. WAVE ARM K (smooth signal arc instead of upper arm)
# ---------------------------------------------------------------------------
def logo_wave():
    lay = new_layer()
    d = ImageDraw.Draw(lay)
    cx, cy = 300, 400
    stroke(d, [(cx, cy - 235), (cx, cy + 235)], WHITE, 74)
    # lower arm straight
    stroke(d, [(cx, cy + 10), (cx + 215, cy + 225)], NEON, 74)
    # upper arm = quarter circle arc (signal wave)
    r_inner, r_outer = 100, 330
    cxa, cya = cx + 40, cy + 10
    # arc from -90deg to 0deg => upper-right quadrant
    stroke_arc = Image.new("RGBA", (BIG, BIG), (0, 0, 0, 0))
    sd = ImageDraw.Draw(stroke_arc)
    rm = 215
    bbox = ((cxa - rm) * S, (cya - rm) * S, (cxa + rm) * S, (cya + rm) * S)
    sd.arc(bbox, start=-90, end=0, fill=NEON, width=72 * S)
    # round caps for arc ends
    for ang in (-90, 0):
        a = math.radians(ang)
        ex, ey = cxa + rm * math.cos(a), cya + rm * math.sin(a)
        rr = 36 * S
        sd.ellipse((ex * S - rr, ey * S - rr, ex * S + rr, ey * S + rr), fill=NEON)
    lay = Image.alpha_composite(lay, stroke_arc)
    # small wave dot at arc center
    d = ImageDraw.Draw(lay)
    rr = 24 * S
    d.ellipse((cxa * S - rr, cya * S - rr, cxa * S + rr, cya * S + rr), fill=CYAN)
    return finish(lay), "WAVE K"


# ---------------------------------------------------------------------------
# 4. ORBIT K (clean K + thin tilted orbit ring)
# ---------------------------------------------------------------------------
def logo_orbit():
    lay = new_layer()
    d = ImageDraw.Draw(lay)
    # orbit ring (ellipse tilted) drawn manually as rotated ellipse polygon
    cx, cy = SZN // 2, SZN // 2
    rx, ry, ang = 330, 120, math.radians(-28)
    pts = []
    for i in range(181):
        t = 2 * math.pi * i / 180.0
        x = rx * math.cos(t)
        y = ry * math.sin(t)
        xr = x * math.cos(ang) - y * math.sin(ang) + cx
        yr = x * math.sin(ang) + y * math.cos(ang) + cy
        pts.append((xr * S, yr * S))
    d.line(pts, fill=CYAN, width=8 * S, joint="curve")
    # planet dot on orbit
    px, py = pts[150]
    rr = 14 * S
    d.ellipse((px - rr, py - rr, px + rr, py + rr), fill=WHITE)
    # bold K
    draw_K(d, NEON, cx=330, cy=400, h=225, w=86, spread=205)
    # junction accent
    rr = 20 * S
    d.ellipse(((330 - 20) * S, (406 - 20) * S, (330 + 20) * S, (406 + 20) * S), fill=CYAN)
    return finish(lay), "ORBIT K"


# ---------------------------------------------------------------------------
# 5. CIRCLE NEGATIVE K (solid smooth disc, K cut out)
# ---------------------------------------------------------------------------
def logo_disc():
    lay = new_layer()
    d = ImageDraw.Draw(lay)
    c = SZN // 2
    r = 280
    d.ellipse(((c - r) * S, (c - r) * S, (c + r) * S, (c + r) * S), fill=NEON)
    # cut-out K
    draw_K(d, DARK, cx=320, cy=400, h=165, w=70, spread=165)
    # outer thin ring
    r2 = 320
    d.ellipse(((c - r2) * S, (c - r2) * S, (c + r2) * S, (c + r2) * S),
              outline=(0, 170, 125, 255), width=6 * S)
    return finish(lay), "DISC K"


# ---------------------------------------------------------------------------
# 6. GRADIENT K (smooth neon -> cyan gradient on strokes, pure mark)
# ---------------------------------------------------------------------------
def logo_gradient():
    lay = new_layer()
    d = ImageDraw.Draw(lay)
    draw_K(d, (255, 255, 255, 255), cx=320, cy=400, h=235, w=88, spread=220)
    # gradient fill masked by the drawn shape
    mask = lay.split()[3]
    grad = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    gd = ImageDraw.Draw(grad)
    for y in range(SZN):
        t = y / (SZN - 1)
        col = (int(0 + 5 * t), int(229 + (217 - 229) * t), int(160 + (232 - 160) * t))
        gd.line((0, y, SZN, y), fill=col)
    grad_rgba = grad.convert("RGBA")
    grad_rgba.putalpha(mask.resize((SZN, SZN), Image.LANCZOS))
    base = Image.new("RGB", (SZN, SZN), BG)
    img = Image.alpha_composite(base.convert("RGBA"), grad_rgba).convert("RGB")
    rgb = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    rgb.paste(grad, mask=mask.resize((SZN, SZN), Image.LANCZOS))
    g = rgb.filter(ImageFilter.GaussianBlur(26))
    g = Image.eval(g, lambda v: int(v * 0.5))
    return ImageChops.add(img, g), "GRADIENT K"


def contact_sheet(logos):
    cols, rows = 3, 2
    sheet = Image.new("RGB", (cols * TILE_W, rows * TILE_H), (5, 6, 8))
    d = ImageDraw.Draw(sheet)
    for i, (img, name) in enumerate(logos):
        r, c = divmod(i, cols)
        thumb = img.resize((470, 470), Image.LANCZOS)
        x = c * TILE_W + 15
        y = r * TILE_H + 10
        sheet.paste(thumb, (x, y))
        d.rectangle((x - 1, y - 1, x + 470, y + 470), outline=(30, 45, 40), width=1)
        d.text((x + 235, y + 500), name, font=FONT, fill=(0, 229, 160), anchor="mm")
    sheet.save(os.path.join(OUT, "logo-concepts-2.png"))
    print("saved logo-concepts-2.png")


def main():
    concepts = [logo_ring(), logo_tile(), logo_wave(), logo_orbit(), logo_disc(), logo_gradient()]
    names = ["logo2-01-ring.png", "logo2-02-tile.png", "logo2-03-wave.png",
             "logo2-04-orbit.png", "logo2-05-disc.png", "logo2-06-gradient.png"]
    for (img, _), name in zip(concepts, names):
        img.save(os.path.join(OUT, name))
        print("saved", name)
    contact_sheet(concepts)


if __name__ == "__main__":
    main()
