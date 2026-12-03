#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""src/font.h: ASCII 32-126 in Q2 Pod's two bold faces, at the sizes it draws them, four bits of alpha
a pixel, two pixels a byte. Run when a size changes; the build needs neither Python's PIL nor the fonts.

  tools/font.py LiberationSans-Bold.ttf texgyreheros-bold.otf > src/font.h

Liberation Sans Bold is under the SIL OFL 1.1, TeX Gyre Heros Bold under the GUST Font License. Both
are in q2-pod's assets/fonts."""
import sys
from PIL import Image, ImageDraw, ImageFont

SCALE = 8  # drawn large and averaged down: no hinting, as the firmware's own text
CHARS = [chr(c) for c in range(32, 127)]
# name, which font, em: titles and rows, captions, and a squeezed card's rank; then Classic's two
FACES = [("bold18", 0, 18), ("bold14", 0, 14.5), ("bold10", 0, 10.5), ("heros19", 1, 19), ("heros14", 1, 14.5)]

print("/* tools/font.py: Liberation Sans Bold (SIL OFL 1.1) and TeX Gyre Heros Bold (GUST Font License). */")
print("struct face { unsigned char rows, cap_top, cap; const unsigned char *adv; const unsigned short *off;"
      " const unsigned char *px; };")
for name, which, em in FACES:
    font = ImageFont.truetype(sys.argv[1 + which], round(em * SCALE), layout_engine=ImageFont.Layout.BASIC)
    ascent, descent = font.getmetrics()
    height = -(-(ascent + descent) // SCALE)
    glyphs = []
    for char in CHARS:
        width = max(1, round(font.getlength(char) / SCALE))
        big = Image.new("L", (width * SCALE, height * SCALE))
        ImageDraw.Draw(big).text((0, 0), char, font=font, fill=255)
        glyphs.append(big.resize((width, height), Image.Resampling.BOX))
    inked = [g.point(lambda v: 255 if v >= 16 else 0).getbbox() for g in glyphs]
    top, bottom = min(b[1] for b in inked if b), max(b[3] for b in inked if b)
    h_cap = inked[CHARS.index("H")]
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
