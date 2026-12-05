#!/usr/bin/env python3
# Usage: python3 sprite2h.py image.png name [size]
# Makes name.h (RGB565 array for the ESP32) and name_preview.png (what the screen will show).
import re
import sys
from PIL import Image, ImageChops, ImageDraw

KEY = 0xF81F  # this value means "transparent" in the array
BG = (230, 220, 250)  # lavender, only used by the preview


def to565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def convert(src, name, size):
    img = Image.open(src).convert("RGB")

    # fill the outside white from the 4 corners; white inside the art is left alone
    filled = img.copy()
    mark = (1, 2, 3)
    w, h = img.size
    for corner in [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]:
        ImageDraw.floodfill(filled, corner, mark, thresh=30)
    # pixels the fill changed are background: 0 = transparent, 255 = keep
    mask = ImageChops.difference(img, filled).convert("L").point(lambda v: 0 if v else 255)

    # shrink to fit size x size, keep proportions, centre it
    img.thumbnail((size, size), Image.LANCZOS)
    mask = mask.resize(img.size, Image.LANCZOS).point(lambda v: 255 if v > 127 else 0)
    canvas = Image.new("RGB", (size, size), (255, 255, 255))
    mcanvas = Image.new("L", (size, size), 0)
    pos = ((size - img.width) // 2, (size - img.height) // 2)
    canvas.paste(img, pos)
    mcanvas.paste(mask, pos)

    cp, mp = canvas.load(), mcanvas.load()
    vals = []
    for y in range(size):
        for x in range(size):
            if mp[x, y] == 0:
                v = KEY
            else:
                v = to565(*cp[x, y])
                if v == KEY:  # a real pixel must never look transparent
                    v -= 1
            vals.append(v)

    rows = []
    for i in range(0, len(vals), 12):
        rows.append("  " + ", ".join("0x%04X" % v for v in vals[i:i + 12]))
    up = name.upper()
    with open(name + ".h", "w") as f:
        f.write("#pragma once\n#include <Arduino.h>\n\n")
        f.write("#define %s_W %d\n#define %s_H %d\n\n" % (up, size, up, size))
        f.write("const uint16_t %s[] PROGMEM = {\n" % name)
        f.write(",\n".join(rows))
        f.write("\n};\n")


def preview(name, size):
    # reads the .h back, so this checks the real file and not the conversion code
    text = open(name + ".h").read()
    vals = [int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{4}", text.split("{", 1)[1])]
    out = Image.new("RGB", (size, size), BG)
    px = out.load()
    for i, v in enumerate(vals):
        if v == KEY:
            continue
        r = ((v >> 11) & 31) << 3
        g = ((v >> 5) & 63) << 2
        b = (v & 31) << 3
        px[i % size, i // size] = (r, g, b)
    out.resize((size * 8, size * 8), Image.NEAREST).save(name + "_preview.png")
    print("%s: %d pixels, %d transparent" % (name, len(vals), vals.count(KEY)))


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit("usage: python3 sprite2h.py image.png name [size]")
    size = int(sys.argv[3]) if len(sys.argv) > 3 else 40
    convert(sys.argv[1], sys.argv[2], size)
    preview(sys.argv[2], size)
