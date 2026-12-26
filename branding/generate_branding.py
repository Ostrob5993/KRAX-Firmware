"""Generate KRAX - Firmware branding banners (5 themes) with Pillow."""
import os
import random
import math
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops

W, H = 1280, 640
OUT = os.path.dirname(os.path.abspath(__file__))
random.seed(42)

F_CONSOLA_B = r"C:\Windows\Fonts\consolab.ttf"
F_CONSOLA = r"C:\Windows\Fonts\consola.ttf"
F_IMPACT = r"C:\Windows\Fonts\impact.ttf"
F_ARIAL_B = r"C:\Windows\Fonts\arialbd.ttf"


def font(path, size):
    return ImageFont.truetype(path, size)


def glow_text(base, text, center, fnt, fill, blur=24, strength=0.9, anchor="mm"):
    layer = Image.new("RGB", base.size, (0, 0, 0))
    ImageDraw.Draw(layer).text(center, text, font=fnt, fill=fill, anchor=anchor)
    glow = layer.filter(ImageFilter.GaussianBlur(blur))
    glow = Image.eval(glow, lambda v: int(v * strength))
    out = ImageChops.add(base, glow)
    ImageDraw.Draw(out).text(center, text, font=fnt, fill=fill, anchor=anchor)
    return out


def text_layer(size, text, center, fnt, color, dx=0, dy=0):
    img = Image.new("RGB", size, (0, 0, 0))
    ImageDraw.Draw(img).text((center[0] + dx, center[1] + dy), text, font=fnt, fill=color, anchor="mm")
    return img


def scanlines(img, alpha=26, step=4, color=(0, 0, 0)):
    ov = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(ov)
    for y in range(0, img.size[1], step):
        d.line((0, y, img.size[0], y), fill=(*color, alpha))
    return Image.alpha_composite(img.convert("RGBA"), ov).convert("RGB")


# ---------------------------------------------------------------------------
# 1. Neon Terminal
# ---------------------------------------------------------------------------
def neon_terminal():
    img = Image.new("RGB", (W, H), (11, 13, 16))
    d = ImageDraw.Draw(img)
    for x in range(40, W, 40):
        for y in range(40, H, 40):
            d.point((x, y), fill=(18, 48, 40))

    # Terminal window frame
    d.rounded_rectangle((56, 44, W - 56, H - 44), radius=16, outline=(0, 229, 160), width=2)
    d.line((56, 96, W - 56, 96), fill=(0, 229, 160), width=2)
    for i, c in enumerate([(255, 95, 86), (255, 189, 46), (39, 201, 63)]):
        d.ellipse((82 + i * 34, 60, 102 + i * 34, 80), fill=c)
    d.text((196, 70), "krax@t-embed: ~", font=font(F_CONSOLA_B, 22), fill=(110, 170, 150), anchor="lm")

    d.text((96, 132), "$ ./krax --beta", font=font(F_CONSOLA_B, 24), fill=(0, 229, 160), anchor="lm")
    d.text((96, 166), "> offensive wireless toolkit loaded", font=font(F_CONSOLA, 18), fill=(90, 130, 120), anchor="lm")

    img = glow_text(img, "KRAX", (W // 2, 320), font(F_CONSOLA_B, 250), (0, 229, 160), blur=28, strength=0.85)
    d = ImageDraw.Draw(img)
    d.text((W // 2, 480), "F I R M W A R E", font=font(F_CONSOLA_B, 44), fill=(230, 255, 246), anchor="mm")
    d.text((W // 2, 545), "wifi . sub-ghz . 2.4ghz . ir . nfc   //   v0.2-beta",
           font=font(F_CONSOLA, 19), fill=(0, 229, 160), anchor="mm")
    d.text((W // 2, 580), "[ ready ]", font=font(F_CONSOLA_B, 17), fill=(110, 170, 150), anchor="mm")
    return scanlines(img, alpha=18)


# ---------------------------------------------------------------------------
# 2. Blood Ops
# ---------------------------------------------------------------------------
def hazard_band(d, y0, y1, c1=(220, 30, 30), c2=(10, 10, 10), step=44):
    d.rectangle((0, y0, W, y1), fill=c2)
    h = y1 - y0
    for x in range(-h, W + step, step):
        d.polygon([(x, y1), (x + h, y0), (x + h + step // 2, y0), (x + step // 2, y1)], fill=c1)


def blood_ops():
    img = Image.new("RGB", (W, H), (6, 6, 7))
    d = ImageDraw.Draw(img)

    # Vignette-ish red fog
    fog = Image.new("RGB", (W, H), (0, 0, 0))
    fd = ImageDraw.Draw(fog)
    fd.ellipse((W // 2 - 420, 170, W // 2 + 420, 470), fill=(120, 8, 8))
    fog = fog.filter(ImageFilter.GaussianBlur(90))
    img = ImageChops.add(img, fog)
    d = ImageDraw.Draw(img)

    hazard_band(d, 0, 26)
    hazard_band(d, H - 26, H)

    # Reticle
    cx, cy = W // 2, 300
    d.ellipse((cx - 285, cy - 230, cx + 285, cy + 230), outline=(200, 25, 25), width=3)
    for ang in range(0, 360, 90):
        a = math.radians(ang)
        d.line((cx + math.cos(a) * 255, cy + math.sin(a) * 205,
                cx + math.cos(a) * 315, cy + math.sin(a) * 255), fill=(200, 25, 25), width=4)
    d.line((cx - 330, cy, cx - 250, cy), fill=(230, 40, 40), width=4)
    d.line((cx + 250, cy, cx + 330, cy), fill=(230, 40, 40), width=4)

    # Blood splatters
    for _ in range(70):
        x = random.randint(180, W - 180)
        y = random.randint(390, 470)
        r = random.choice([2, 2, 3, 4, 6])
        d.ellipse((x - r, y - r, x + r, y + r), fill=(150, 12, 12))

    img = glow_text(img, "KRAX", (cx, cy - 10), font(F_IMPACT, 300), (255, 255, 255), blur=26, strength=0.0)
    # red shadow then white text
    img2 = text_layer((W, H), "KRAX", (cx, cy - 10), font(F_IMPACT, 300), (190, 15, 15), dx=10, dy=10)
    img = ImageChops.add(img, img2)
    d = ImageDraw.Draw(img)
    d.text((cx, cy - 10), "KRAX", font=font(F_IMPACT, 300), fill=(245, 240, 235), anchor="mm")
    # stencil cuts across KRAX
    for yy in (cy - 78, cy + 34):
        d.rectangle((cx - 400, yy, cx + 400, yy + 7), fill=(6, 6, 7))

    d.text((cx, 470), "F I R M W A R E", font=font(F_IMPACT, 64), fill=(230, 30, 30), anchor="mm")
    d.text((cx, 548), "OFFENSIVE WIRELESS TOOLKIT", font=font(F_CONSOLA_B, 24), fill=(210, 205, 200), anchor="mm")
    d.text((cx, 590), "// NO MERCY //", font=font(F_CONSOLA_B, 18), fill=(200, 25, 25), anchor="mm")
    return scanlines(img, alpha=20)


# ---------------------------------------------------------------------------
# 3. Glitch Punk
# ---------------------------------------------------------------------------
def glitch_punk():
    base = Image.new("RGB", (W, H), (7, 7, 14))
    cx, cy = W // 2, 300
    f = font(F_CONSOLA_B, 250)
    cyan = text_layer((W, H), "KRAX", (cx, cy), f, (0, 200, 220), dx=-9)
    mag = text_layer((W, H), "KRAX", (cx, cy), f, (220, 30, 100), dx=9)
    white = text_layer((W, H), "KRAX", (cx, cy), f, (235, 235, 245))
    out = ImageChops.add(base, cyan)
    out = ImageChops.add(out, mag)
    out = ImageChops.add(out, white)

    # Glitch slices: shift horizontal bands randomly
    bgcol = (7, 7, 14)
    for _ in range(16):
        y = random.randint(170, 430)
        h = random.randint(4, 26)
        dx = random.choice([-1, 1]) * random.randint(12, 70)
        band = out.crop((0, y, W, y + h))
        out.paste(Image.new("RGB", (W, h), bgcol), (0, y))
        out.paste(band, (dx, y))

    d = ImageDraw.Draw(out)
    # Glitch blocks
    for _ in range(26):
        x = random.randint(0, W)
        y = random.randint(0, H)
        w = random.randint(10, 90)
        h = random.randint(2, 6)
        c = random.choice([(0, 217, 232), (255, 42, 109), (255, 233, 99)])
        d.rectangle((x, y, x + w, y + h), fill=c)

    # FIRMWARE with RGB split
    f2 = font(F_CONSOLA_B, 48)
    lay_c = text_layer((W, H), "F I R M W A R E", (cx, 492), f2, (0, 217, 232), dx=-4)
    lay_m = text_layer((W, H), "F I R M W A R E", (cx, 492), f2, (255, 42, 109), dx=4)
    lay_w = text_layer((W, H), "F I R M W A R E", (cx, 492), f2, (240, 240, 250))
    for lay in (lay_c, lay_m, lay_w):
        out = ImageChops.add(out, lay)
    d = ImageDraw.Draw(out)
    d.text((cx, 556), "> system failure is a feature_", font=font(F_CONSOLA_B, 22), fill=(255, 233, 99), anchor="mm")
    d.text((cx, 596), "v0.2-beta // wifi toolkit", font=font(F_CONSOLA, 17), fill=(120, 120, 150), anchor="mm")
    return scanlines(out, alpha=22)


# ---------------------------------------------------------------------------
# 4. Synthwave
# ---------------------------------------------------------------------------
def synthwave():
    img = Image.new("RGB", (W, H), (10, 2, 25))
    horizon = 470
    d = ImageDraw.Draw(img)
    # Sky gradient
    top = (13, 2, 33)
    mid = (120, 20, 110)
    bot = (255, 110, 160)
    for y in range(horizon):
        t = y / horizon
        if t < 0.62:
            u = t / 0.62
            c = tuple(int(top[i] + (mid[i] - top[i]) * u) for i in range(3))
        else:
            u = (t - 0.62) / 0.38
            c = tuple(int(mid[i] + (bot[i] - mid[i]) * u) for i in range(3))
        d.line((0, y, W, y), fill=c)

    # Sun with stripes
    sx, sy, sr = W // 2, 385, 165
    sun = Image.new("RGB", (W, H), (0, 0, 0))
    sd = ImageDraw.Draw(sun)
    sd.ellipse((sx - sr, sy - sr, sx + sr, sy + sr), fill=(255, 255, 255))
    grad = Image.new("RGB", (W, H), (0, 0, 0))
    gd = ImageDraw.Draw(grad)
    for y in range(sy - sr, sy + sr + 1):
        t = (y - (sy - sr)) / (2 * sr)
        c = (int(255), int(225 - 130 * t), int(90 + 80 * t))
        gd.line((0, y, W, y), fill=c)
    img = Image.composite(grad, img, sun.convert("L"))
    d = ImageDraw.Draw(img)
    # Sun stripe gaps (use sky color at that row)
    for i, yy in enumerate(range(sy + 10, sy + sr, 26)):
        y = yy
        t = y / horizon
        if t < 0.62:
            u = t / 0.62
            c = tuple(int(top[k] + (mid[k] - top[k]) * u) for k in range(3))
        else:
            u = (t - 0.62) / 0.38
            c = tuple(int(mid[k] + (bot[k] - mid[k]) * u) for k in range(3))
        d.rectangle((sx - sr, y, sx + sr, y + 5 + i * 1), fill=c)

    # Ground
    d.rectangle((0, horizon, W, H), fill=(14, 3, 30))

    # Mountains
    d.polygon([(0, horizon), (140, 330), (300, horizon)], fill=(22, 5, 45))
    d.polygon([(220, horizon), (400, 380), (540, horizon)], fill=(18, 4, 38))
    d.polygon([(W, horizon), (W - 150, 340), (W - 320, horizon)], fill=(22, 5, 45))
    d.polygon([(W - 260, horizon), (W - 430, 385), (W - 560, horizon)], fill=(18, 4, 38))

    # Perspective grid
    grid_c = (5, 217, 232)
    grid_m = (255, 42, 160)
    d.line((0, horizon, W, horizon), fill=grid_m, width=3)
    vx, vy = W // 2, horizon
    for k in range(1, 16):
        t = k / 15.0
        y = vy + int((H - vy) * (t ** 1.9))
        d.line((0, y, W, y), fill=grid_c, width=2)
    for k in range(-10, 11):
        bx = vx + k * 128
        d.line((vx, vy, bx, H), fill=grid_c, width=2)

    # KRAX title with gradient + cyan glow
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    fbig = font(F_IMPACT, 290)
    md.text((W // 2, 200), "KRAX", font=fbig, fill=255, anchor="mm")
    tgrad = Image.new("RGB", (W, H), (0, 0, 0))
    tg = ImageDraw.Draw(tgrad)
    for y in range(40, 360):
        t = (y - 40) / 320.0
        c = (int(255 - 10 * t), int(240 - 170 * t), int(255 - 60 * t))
        tg.line((0, y, W, y), fill=c)
    glow = Image.new("RGB", (W, H), (0, 0, 0))
    glow.paste((5, 217, 232), mask=mask)
    glow = glow.filter(ImageFilter.GaussianBlur(22))
    glow = Image.eval(glow, lambda v: int(v * 0.8))
    img = ImageChops.add(img, glow)
    # offset shadow magenta
    sh = Image.new("RGB", (W, H), (0, 0, 0))
    sh.paste((255, 42, 160), mask=ImageChops.offset(mask, 7, 8))
    img = ImageChops.add(img, sh)
    img.paste(tgrad, mask=mask)

    d = ImageDraw.Draw(img)
    d.text((W // 2, 352), "F I R M W A R E", font=font(F_IMPACT, 58), fill=(5, 217, 232), anchor="mm")
    d.text((W // 2, 590), "H A C K   T H E   A I R W A V E S", font=font(F_CONSOLA_B, 20), fill=(255, 255, 255), anchor="mm")
    return img


# ---------------------------------------------------------------------------
# 5. Ghost Mono
# ---------------------------------------------------------------------------
def ghost_mono():
    img = Image.new("RGB", (W, H), (5, 9, 6))
    d = ImageDraw.Draw(img)
    g = (51, 255, 51)
    # corner brackets
    L = 42
    m = 44
    for (x0, y0, x1, y1) in [(m, m, m + L, m), (m, m, m, m + L),
                             (W - m, m, W - m - L, m), (W - m, m, W - m, m + L),
                             (m, H - m, m + L, H - m), (m, H - m, m, H - m - L),
                             (W - m, H - m, W - m - L, H - m), (W - m, H - m, W - m, H - m - L)]:
        d.line((x0, y0, x1, y1), fill=g, width=2)

    d.text((m + 14, m + 26), "[ KRAX // tty0 ]", font=font(F_CONSOLA, 18), fill=(70, 140, 80), anchor="lm")
    d.text((W - m - 14, m + 26), "uptime 00:00:42", font=font(F_CONSOLA, 18), fill=(70, 140, 80), anchor="rm")

    img = glow_text(img, "KRAX", (W // 2, 285), font(F_CONSOLA_B, 250), g, blur=26, strength=0.55)
    d = ImageDraw.Draw(img)
    d.text((W // 2, 452), "- F I R M W A R E -", font=font(F_CONSOLA_B, 42), fill=(210, 255, 210), anchor="mm")

    # ASCII skull on the right
    skull = [
        "  .---------.  ",
        " /  o     o  \\ ",
        "|      ^      |",
        " \\   .---.   / ",
        "  '--|_|_|--'  ",
    ]
    fsk = font(F_CONSOLA_B, 22)
    for i, line in enumerate(skull):
        d.text((1030, 170 + i * 26), line, font=fsk, fill=(40, 120, 50), anchor="lm")

    # Terminal lines bottom-left
    lines = [
        "$ krax --status",
        "  wifi   : ready",
        "  radios : cc1101 nrf24 ir nfc",
        "  log    : /krax.log",
    ]
    for i, line in enumerate(lines):
        col = g if i == 0 else (70, 150, 85)
        d.text((m + 20, 490 + i * 26), line, font=font(F_CONSOLA, 20), fill=col, anchor="lm")
    d.rectangle((m + 20 + 14, 490 + 4 * 26 - 12, m + 20 + 14 + 12, 490 + 4 * 26 + 10), fill=g)

    d.text((W - m - 14, H - m - 22), "no cloud. no noise. just signal.", font=font(F_CONSOLA, 17),
           fill=(55, 110, 65), anchor="rm")
    return scanlines(img, alpha=24)


def main():
    themes = [
        ("01-neon-terminal.png", neon_terminal),
        ("02-blood-ops.png", blood_ops),
        ("03-glitch-punk.png", glitch_punk),
        ("04-synthwave.png", synthwave),
        ("05-ghost-mono.png", ghost_mono),
    ]
    for name, fn in themes:
        img = fn()
        path = os.path.join(OUT, name)
        img.save(path)
        print("saved", path, img.size)


if __name__ == "__main__":
    main()
