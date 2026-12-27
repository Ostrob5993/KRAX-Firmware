"""Renders the firmware screens on the PC from the generated 1-bit data.

It reads the same bitmap font (src/fonts/pixel_16.h) and the same logo
(src/logo/dragon.h) as the firmware and mirrors the layout of
src/display.cpp. Nothing is anti-aliased: 1 screen pixel = 1 image pixel.

Usage: python tools/render_screens.py [output_dir]
"""
import os
import re
import sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "screenshots")
W, H = 320, 170

HEADER_MID, HINT_Y, HINT_MID = 12, 148, 159
ROW_Y0, ROW_PITCH, BOX_H = 40, 24, 22
CELL_X, CELL_W, CELL_STEP, ARROW_X, ITEM_X = 6, 152, 156, 10, 27
STATUS_X, LABEL_RIGHT = 150, 276
BAR_X, BAR_PITCH, BAR_W, BAR_Y, BAR_H = 284, 6, 4, 7, 10
BOLT = [0x18, 0x30, 0x30, 0x60, 0x7C, 0x18, 0x30, 0x30, 0x60, 0x60, 0xC0]
BOLT_W, BOLT_H, BOLT_X, BOLT_Y = 7, 11, 311, 6


def read_glyphs():
    text = open(os.path.join(ROOT, "src", "fonts", "pixel_16.h"), encoding="utf-8").read()
    cap = int(re.search(r"#define PIXEL_CAP\s+(\d+)", text).group(1))
    space = int(re.search(r"#define PIXEL_SPACE\s+(\d+)", text).group(1))
    glyphs = [tuple(int(v) for v in g) for g in
              re.findall(r"\{(\d+), (\d+), (-?\d+), (-?\d+), (\d+), (\d+)\}", text)]
    bits = bytes(int(b, 16) for b in re.findall(r"0x([0-9A-F]{2})", text.split("pixelBits[")[1]))
    return cap, space, glyphs, bits


CAP, SPACE, GLYPHS, BITS = read_glyphs()


def read_logo():
    text = open(os.path.join(ROOT, "src", "logo", "dragon.h"), encoding="utf-8").read()
    w = int(re.search(r"DRAGON_W (\d+)", text).group(1))
    h = int(re.search(r"DRAGON_H (\d+)", text).group(1))
    bits = bytes(int(b, 16) for b in re.findall(r"0x([0-9A-F]{2})", text.split("_bits[")[1]))
    return w, h, bits


class Screen:
    def __init__(self):
        self.px = [0] * (W * H)

    def rect(self, x, y, w, h, c):
        for yy in range(max(0, y), min(H, y + h)):
            row = self.px[yy * W:(yy + 1) * W]
            for xx in range(max(0, x), min(W, x + w)):
                row[xx] = c
            self.px[yy * W:(yy + 1) * W] = row

    def bitmap(self, bits, bw, bh, x, y, c):
        rb = (bw + 7) >> 3
        for yy in range(bh):
            run = -1
            for xx in range(bw + 1):
                on = xx < bw and bits[yy * rb + (xx >> 3)] & (0x80 >> (xx & 7))
                if on and run < 0:
                    run = xx
                if not on and run >= 0:
                    self.rect(x + run, y + yy, xx - run, 1, c)
                    run = -1

    def text(self, s, x, baseline, c, scale=1):
        for ch in s:
            if ch == " ":
                x += SPACE * scale
                continue
            w, h, dx, top, adv, off = GLYPHS[ord(ch) - 32]
            rb = (w + 7) >> 3
            for gy in range(h):
                row = BITS[off + gy * rb: off + gy * rb + rb]
                run = -1
                for gx in range(w + 1):
                    on = gx < w and row[gx >> 3] & (0x80 >> (gx & 7))
                    if on and run < 0:
                        run = gx
                    if not on and run >= 0:
                        self.rect(x + dx + run * scale, baseline + (top + gy) * scale,
                                  (gx - run) * scale, scale, c)
                        run = -1
            x += adv * scale

    def text_w(self, s, scale=1):
        return sum(SPACE if ch == " " else GLYPHS[ord(ch) - 32][4] for ch in s) * scale

    def centered(self, s, cy, c, scale=1):
        self.text(s, (W - self.text_w(s, scale)) // 2, cy + CAP * scale // 2, c, scale)

    def status(self, sd, usb, charging, battery):
        self.rect(STATUS_X, 0, W - STATUS_X, 24, 0)
        right = LABEL_RIGHT
        base = HEADER_MID + CAP // 2
        if usb:
            self.text("USB", right - self.text_w("USB"), base, 1)
            right -= self.text_w("USB") + 8
        if sd:
            self.text("SD", right - self.text_w("SD"), base, 1)
        bars = min(4, (min(100, battery) + 12) // 25) if battery >= 0 else 0
        for i in range(4):
            x = BAR_X + i * BAR_PITCH
            self.rect(x, BAR_Y, BAR_W, BAR_H, 1)
            if i >= bars:
                self.rect(x + 1, BAR_Y + 1, BAR_W - 2, BAR_H - 2, 0)
        if charging:
            self.bitmap(bytes(BOLT), BOLT_W, BOLT_H, BOLT_X, BOLT_Y, 1)

    def header(self, title):
        self.text(title, 8, HEADER_MID + CAP // 2, 1)

    def footer(self, hint):
        self.rect(0, HINT_Y, W, H - HINT_Y, 1)
        self.text(hint, 8, HINT_MID + CAP // 2, 0)

    def save(self, path):
        img = Image.new("1", (W, H))
        img.putdata(self.px)
        img.save(path)


def cell_box(i, count, columns):
    rows = max(1, (count + 1) // 2) if columns == 2 else count
    col, row = (i // rows, i % rows) if columns == 2 else (0, i)
    return (CELL_X + col * CELL_STEP, CELL_W if columns == 2 else W - 2 * CELL_X,
            ROW_Y0 + row * ROW_PITCH - BOX_H // 2)


def menu(title, items, columns, hint, cursor, path, status):
    s = Screen()
    s.header(title)
    for i, item in enumerate(items):
        x, w, y = cell_box(i, len(items), columns)
        s.text(item, x + ITEM_X, y + BOX_H // 2 + CAP // 2, 1)
    s.status(*status)
    s.footer(hint)
    x, w, y = cell_box(cursor, len(items), columns)
    s.rect(x, y, w, BOX_H, 1)
    s.text(">", x + ARROW_X, y + BOX_H // 2 + CAP // 2, 0)
    s.text(items[cursor], x + ITEM_X, y + BOX_H // 2 + CAP // 2, 0)
    s.save(path)


os.makedirs(OUT, exist_ok=True)
menu("ROOT", ["WiFi"], 1, "Wheel=select  OK=open  2s=off", 0,
     os.path.join(OUT, "main-menu.png"), (True, True, False, 50))
menu("ROOT", ["WiFi", "Settings"], 1, "Wheel=select  OK=open  2s=off", 1,
     os.path.join(OUT, "main-menu-2.png"), (False, False, True, 100))

app = Screen()
app.header("WiFi")
app.text("No tool yet", 14, 48 + CAP // 2, 1)
app.status(True, False, False, 75)
app.footer("Top=back")
app.save(os.path.join(OUT, "no-tool.png"))

logo = Screen()
lw, lh, lbits = read_logo()
logo.bitmap(lbits, lw, lh, (W - lw) // 2, HINT_Y - lh - 4, 1)
logo.centered("Powering on...", HINT_MID, 1)
logo.save(os.path.join(OUT, "powering-on.png"))

off = Screen()
off.centered("Powering off...", H // 2, 1)
off.save(os.path.join(OUT, "powering-off.png"))
print("saved to", OUT)
