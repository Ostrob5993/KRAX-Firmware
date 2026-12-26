"""Generate KRAX logo concepts (6 'K' marks) with Pillow."""
import os
import math
import random
from PIL import Image, ImageDraw, ImageFilter, ImageChops, ImageFont

OUT = os.path.dirname(os.path.abspath(__file__))
SZN = 800
BG = (11, 13, 16)
NEON = (0, 229, 160)
NEON_DIM = (0, 120, 90)
CYAN = (5, 217, 232)
MAG = (255, 42, 109)
WHITE = (236, 255, 248)
FONT_B = r"C:\Windows\Fonts\consolab.ttf"

random.seed(7)


def canvas():
    return Image.new("RGB", (SZN, SZN), BG)


def glow(img, layer, blur=26, strength=0.8):
    g = layer.filter(ImageFilter.GaussianBlur(blur))
    g = Image.eval(g, lambda v: int(v * strength))
    return ImageChops.add(img, g)


def K_polygons():
    # Bold geometric K (stem + two slanted arms)
    stem = [(205, 170), (330, 170), (330, 630), (205, 630)]
    upper = [(330, 360), (330, 482), (640, 170), (515, 170)]
    lower = [(330, 318), (330, 440), (515, 630), (640, 630)]
    return [stem, upper, lower]


def fill_polys(d, polys, color):
    for p in polys:
        d.polygon(p, fill=color)


def logo_wave():
    """K whose arms are radio/signal waves emanating from the center."""
    img = canvas()
    lay = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    d = ImageDraw.Draw(lay)
    # Stem
    d.rounded_rectangle((200, 165, 320, 635), radius=18, fill=NEON)
    # Signal waves: 3 concentric arcs on the right of the stem
    cx, cy = 330, 400
    for i, r in enumerate([170, 290, 410]):
        col = NEON if i == 0 else (0, 200, 140) if i == 1 else (0, 150, 110)
        d.arc((cx - r, cy - r, cx + r, cy + r), start=-42, end=42, fill=col, width=64 - i * 8)
    # small dot at wave origin
    d.ellipse((cx - 26, cy - 26, cx + 26, cy + 26), fill=WHITE)
    # cut waves behind stem zone with bg? arcs start at cx so fine
    img = glow(img, lay, blur=24, strength=0.7)
    img.paste(lay, mask=lay.convert("L"))
    return img, "WAVE K"


def logo_hex():
    """Geometric K inside a neon hexagon frame with cut corners."""
    img = canvas()
    lay = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    d = ImageDraw.Draw(lay)
    cx, cy, R = 400, 400, 330
    pts = [(cx + R * math.cos(math.radians(a)), cy + R * math.sin(math.radians(a)))
           for a in range(30, 390, 60)]
    d.polygon(pts, outline=NEON, width=14)
    d.line(pts + [pts[0]], fill=NEON, width=14, joint="curve")
    # Inner K smaller
    k = [(280, 245), (365, 245), (365, 555), (280, 555)]
    ua = [(365, 390), (365, 478), (575, 245), (490, 245)]
    la = [(365, 322), (365, 410), (490, 555), (575, 555)]
    for p in (k, ua, la):
        d.polygon(p, fill=NEON)
    # corner accent dots
    for x, y in pts:
        d.ellipse((x - 10, y - 10, x + 10, y + 10), fill=CYAN)
    img = glow(img, lay, blur=22, strength=0.65)
    img.paste(lay, mask=lay.convert("L"))
    return img, "HEX K"


def logo_bolt():
    """K with a lightning-bolt upper arm (sharp, aggressive)."""
    img = canvas()
    lay = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    d = ImageDraw.Draw(lay)
    stem = [(200, 165), (320, 165), (320, 635), (200, 635)]
    d.polygon(stem, fill=WHITE)
    # Lower leg (classic slanted)
    d.polygon([(320, 330), (320, 460), (500, 635), (640, 635)], fill=WHITE)
    # Upper arm as lightning bolt
    bolt = [(330, 470), (430, 340), (495, 400), (640, 165),
            (520, 165), (440, 320), (380, 262), (300, 392)]
    d.polygon(bolt, fill=NEON)
    # electric sparks
    for _ in range(10):
        x = random.randint(560, 720)
        y = random.randint(200, 520)
        d.line((x, y, x + random.randint(-30, 30), y + random.randint(20, 60)), fill=CYAN, width=4)
    img = glow(img, lay, blur=24, strength=0.6)
    img.paste(lay, mask=lay.convert("L"))
    return img, "BOLT K"


def logo_pixel():
    """K built from terminal/pixel blocks with a blinking cursor."""
    img = canvas()
    lay = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    d = ImageDraw.Draw(lay)
    # 9x9 grid glyph of K using pixel blocks
    grid = [
        "XX......XX",
        "XX.....XX.",
        "XX....XX..",
        "XX...XX...",
        "XX..XX....",
        "XXXXX.....",
        "XX..XX....",
        "XX...XX...",
        "XX....XX..",
    ]
    cell = 58
    ox, oy = 185, 190
    for r, row in enumerate(grid):
        for c, ch in enumerate(row):
            if ch == "X":
                x0 = ox + c * cell
                y0 = oy + r * cell
                d.rectangle((x0, y0, x0 + cell - 8, y0 + cell - 8), fill=NEON)
    # cursor block
    d.rectangle((ox + 11 * cell + 10, oy + 8 * cell, ox + 11 * cell + 10 + cell - 14, oy + 9 * cell - 8), fill=WHITE)
    img = glow(img, lay, blur=20, strength=0.55)
    img.paste(lay, mask=lay.convert("L"))
    return img, "PIXEL K"


def logo_circuit():
    """Circuit-board K: arms extend into traces ending on round pads."""
    img = canvas()
    lay = Image.new("RGB", (SZN, SZN), (0, 0, 0))
    d = ImageDraw.Draw(lay)
    fill_polys(d, K_polygons(), NEON)
    # traces
    traces = [
        [(330, 230), (620, 230), (700, 150)],
        [(330, 570), (620, 570), (700, 650)],
        [(265, 630), (265, 700), (330, 700)],
        [(265, 170), (265, 100), (200, 100)],
    ]
    for t in traces:
        d.line(t, fill=CYAN, width=10, joint="curve")
    pads = [(700, 150), (700, 650), (330, 700), (200, 100), (620, 230), (620, 570)]
    for (x, y) in pads:
        d.ellipse((x - 20, y - 20, x + 20, y + 20), fill=BG, outline=CYAN, width=8)
        d.ellipse((x - 7, y - 7, x + 7, y + 7), fill=WHITE)
    img = glow(img, lay, blur=20, strength=0.55)
    img.paste(lay, mask=lay.convert("L"))
    return img, "CIRCUIT K"


def logo_glitch():
    """Glitch K: RGB split slices, punk style."""
    img = canvas()
    kf = ImageFont.truetype(FONT_B, 520)
    def layer(color, dx=0, dy=0):
        im = Image.new("RGB", (SZN, SZN), (0, 0, 0))
        ImageDraw.Draw(im).text((SZN // 2 + dx, SZN // 2 - 20 + dy), "K", font=kf, fill=color, anchor="mm")
        return im
    out = ImageChops.add(layer(CYAN, -10), layer(MAG, 10))
    out = ImageChops.add(out, layer(WHITE))
    for _ in range(10):
        y = random.randint(120, 660)
        h = random.randint(8, 34)
        dx = random.choice([-1, 1]) * random.randint(18, 70)
        band = out.crop((0, y, SZN, y + h))
        out.paste(Image.new("RGB", (SZN, h), (0, 0, 0)), (0, y))
        out.paste(band, (dx, y))
    d = ImageDraw.Draw(out)
    for _ in range(14):
        x = random.randint(60, 740)
        y = random.randint(60, 740)
        w = random.randint(20, 110)
        d.rectangle((x, y, x + w, y + 4), fill=random.choice([CYAN, MAG, (255, 233, 99)]))
    img = ImageChops.add(img, out)
    return img, "GLITCH K"


def contact_sheet(logos):
    cols, rows = 3, 2
    tw, th = 500, 540
    sheet = Image.new("RGB", (cols * tw, rows * th), (5, 6, 8))
    d = ImageDraw.Draw(sheet)
    f = ImageFont.truetype(FONT_B, 24)
    for i, (img, name) in enumerate(logos):
        r, c = divmod(i, cols)
        thumb = img.resize((470, 470), Image.LANCZOS)
        x = c * tw + 15
        y = r * th + 10
        sheet.paste(thumb, (x, y))
        d.rectangle((x - 1, y - 1, x + 470, y + 470), outline=(30, 45, 40), width=1)
        d.text((x + 235, y + 500), name, font=f, fill=NEON, anchor="mm")
    sheet.save(os.path.join(OUT, "logo-concepts.png"))
    print("saved logo-concepts.png")


def main():
    concepts = [logo_wave(), logo_hex(), logo_bolt(), logo_pixel(), logo_circuit(), logo_glitch()]
    names = ["logo-01-wave.png", "logo-02-hex.png", "logo-03-bolt.png",
             "logo-04-pixel.png", "logo-05-circuit.png", "logo-06-glitch.png"]
    for (img, _), name in zip(concepts, names):
        img.save(os.path.join(OUT, name))
        print("saved", name)
    contact_sheet(concepts)


if __name__ == "__main__":
    main()
