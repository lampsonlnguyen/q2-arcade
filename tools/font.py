#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""src/font.h: ASCII 32-126 in Q2 Pod's faces, at the sizes it draws them, four bits of alpha a pixel,
two pixels a byte. Run when a size changes; the build needs neither Python's PIL nor the fonts.

  tools/font.py LiberationSans-Regular.ttf LiberationSans-Bold.ttf texgyreheros-bold.otf > src/font.h

Liberation Sans is under the SIL OFL 1.1, TeX Gyre Heros Bold under the GUST Font License. The regular
stands for the stock face, which is Arial (the same widths); the others are q2-pod's assets/fonts."""
import sys
from PIL import Image, ImageDraw, ImageFont

SCALE = 8  # drawn large and averaged down: no hinting, as the firmware's own text
CHARS = [chr(c) for c in range(32, 127)]
DIGITS = "0123456789AJQK"
# name, which font, its em (the firmware's 20, 18 and 16 px of the stock face, 20 of bold, 27, 23 and
# 21 of Classic's) and its characters; the last two are the cards' ranks and Minesweeper's numbers
FACES = [("sans17", 0, 17.1, CHARS), ("sans15", 0, 15.4, CHARS), ("sans14", 0, 13.7, CHARS), ("bold18", 1, 17.9, CHARS),
         ("heros19", 2, 18.85, CHARS), ("heros16", 2, 16.05, CHARS), ("heros15", 2, 14.65, CHARS),
         ("bold14", 1, 14.5, DIGITS), ("bold10", 1, 10.5, DIGITS)]

print("/* tools/font.py: Liberation Sans (SIL OFL 1.1) and TeX Gyre Heros Bold (GUST Font License). */")
print("struct face { unsigned char rows, cap_top, cap; const unsigned char *adv; const unsigned short *off;"
      " const unsigned char *px; };")
for name, which, em, chars in FACES:
    font = ImageFont.truetype(sys.argv[1 + which], round(em * SCALE), layout_engine=ImageFont.Layout.BASIC)
    ascent, descent = font.getmetrics()
    height = -(-(ascent + descent) // SCALE)
    glyphs = []
    for char in CHARS:
        width = max(1, round(font.getlength(char) / SCALE)) if char in chars else 0
        if not width:
            glyphs.append(Image.new("L", (0, height)))
            continue
        big = Image.new("L", (width * SCALE, height * SCALE))
        ImageDraw.Draw(big).text((0, 0), char, font=font, fill=255)
        glyphs.append(big.resize((width, height), Image.Resampling.BOX))
    inked = [g.point(lambda v: 255 if v >= 16 else 0).getbbox() for g in glyphs]
    top, bottom = min(b[1] for b in inked if b), max(b[3] for b in inked if b)
    h_cap = inked[CHARS.index("H" if "H" in chars else "A")]
    adv, off, data = [], [], bytearray()
    for g in glyphs:
        adv.append(g.width)
        off.append(len(data))
        for y in range(top, bottom):
            row = [min(15, (g.getpixel((x, y)) + 8) // 17) for x in range(g.width)] + [0] * (g.width % 2)
            data.extend(row[i] << 4 | row[i + 1] for i in range(0, len(row), 2))
    print(f"static const unsigned char {name}_adv[] = {{{','.join(map(str, adv))}}};")
    print(f"static const unsigned short {name}_off[] = {{{','.join(map(str, off))}}};")
    print(f"static const unsigned char {name}_px[] = {{")
    for i in range(0, len(data), 40):
        print(",".join(map(str, data[i:i + 40])) + ",")
    print("};")
    print(f"static const struct face {name} = {{{bottom - top}, {h_cap[1] - top}, {h_cap[3] - h_cap[1]}, "
          f"{name}_adv, {name}_off, {name}_px}};")
