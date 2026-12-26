"""Generate a TFT_eSPI VLW smooth font (ASCII 32..126) as a C header.

This reproduces the VLW layout expected by TFT_eSPI::loadFont(const uint8_t[]),
using FreeType (Pillow) for anti-aliased glyph bitmaps and metrics.

Usage:
    python tools/make_vlw_font.py <font.ttf> <pixel_size> <out.h> <symbol> [--name NAME]
"""
import argparse
import os
import struct
from PIL import Image, ImageDraw, ImageFont

FIRST_CHAR = 32
LAST_CHAR = 126
EM_PAD = 2


def build_vlw(ttf_path, size, family_name):
    font = ImageFont.truetype(ttf_path, size)
    try:
        # Variable fonts (e.g. Inter): use the Regular 400 instance.
        font.set_variation_by_name("Regular")
    except Exception:
        pass
    ascent, descent = font.getmetrics()

    glyphs = []
    for code in range(FIRST_CHAR, LAST_CHAR + 1):
        ch = chr(code)
        advance = int(round(font.getlength(ch)))

        # Render on a generous canvas, baseline at (pad, pad), then crop ink.
        pad = size * 2 + 16
        canvas = Image.new("L", (pad * 2, pad * 2), 0)
        draw = ImageDraw.Draw(canvas)
        draw.text((pad, pad), ch, font=font, fill=255, anchor="ls")
        box = canvas.getbbox()
        if box is None:
            # Space or invisible glyph: no bitmap, advance only.
            glyphs.append({
                "code": code, "advance": advance,
                "gdY": 0, "gdX": 0, "width": 0, "height": 0, "bitmap": b"",
            })
            continue

        x0, y0, x1, y1 = box
        crop = canvas.crop(box)
        w, h = crop.size
        gdX = x0 - pad
        gdY = pad - y0  # distance from baseline up to bitmap top
        glyphs.append({
            "code": code, "advance": advance,
            "gdY": gdY, "gdX": gdX, "width": w, "height": h,
            "bitmap": crop.tobytes(),
        })

    # Make sure the header metrics cover every glyph.
    for g in glyphs:
        if g["height"] > 0:
            ascent = max(ascent, g["gdY"])
            descent = max(descent, g["height"] - g["gdY"])

    out = bytearray()
    out += struct.pack(">6I", len(glyphs), 11, size, 0, ascent, descent)
    for g in glyphs:
        # Signed fields are stored as 32-bit two's complement.
        out += struct.pack(">7I", g["code"], g["height"], g["width"],
                           g["advance"], g["gdY"] & 0xFFFFFFFF,
                           g["gdX"] & 0xFFFFFFFF, 0)
    for g in glyphs:
        out += g["bitmap"]

    name = family_name.encode("utf-8")
    ps_name = family_name.replace(" ", "").encode("utf-8")
    out += bytes([len(name)]) + name
    out += bytes([len(ps_name)]) + ps_name + bytes([1])  # 1 = anti-aliased

    return bytes(out), glyphs, ascent, descent


def write_header(path, symbol, vlw, size, source_name):
    guard = "ABYSS_FONT_" + symbol.upper() + "_H"
    lines = [
        "// Generated file - do not edit by hand.",
        f"// {source_name}, {size} px, ASCII 32..126, TFT_eSPI VLW smooth font.",
        "// Font license: see OFL.txt in this folder.",
        "#pragma once",
        "#include <stdint.h>",
        "",
        f"static const uint8_t {symbol}[] PROGMEM = {{",
    ]
    for i in range(0, len(vlw), 16):
        chunk = ",".join(f"0x{b:02X}" for b in vlw[i:i + 16])
        lines.append(f"  {chunk},")
    lines.append("};")
    lines.append("")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("ttf")
    ap.add_argument("size", type=int)
    ap.add_argument("out")
    ap.add_argument("symbol")
    ap.add_argument("--name", default="Open Sans")
    args = ap.parse_args()

    vlw, glyphs, ascent, descent = build_vlw(args.ttf, args.size, args.name)
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    write_header(args.out, args.symbol, vlw, args.size, os.path.basename(args.ttf))

    bitmap_bytes = sum(len(g["bitmap"]) for g in glyphs)
    space_w = (ascent + descent) * 2 // 7
    print(f"{os.path.basename(args.out)}: {len(vlw)} bytes "
          f"({len(glyphs)} glyphs, {bitmap_bytes} bitmap bytes), "
          f"ascent={ascent} descent={descent} spaceWidth={space_w}")


if __name__ == "__main__":
    main()
