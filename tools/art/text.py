"""Writes src/front/tables.c, the colours of the words, and art/font/letters.png, the letters.

A letter goes from light at its top to dark at its foot, indexes 1 to 8, with a shadow, 15.
The three signs of the panel have colours of their own, 9 to 14. tiles.py has the same colours
for the panel in the palette of each level.
"""
from common import *

GROUPS = [
    ('white', [777, 777, 767, 667, 656, 556, 445, 445]),
    ('gold', [776, 774, 772, 761, 750, 640, 530, 420]),
    ('sky', [677, 577, 467, 357, 347, 237, 226, 225]),
    ('green', [676, 575, 474, 363, 362, 252, 141, 141]),
    ('red', [766, 755, 743, 732, 621, 610, 500, 400]),
]
SIGNS = {9: 777, 10: 740, 11: 420, 12: 764, 13: 555, 14: 222}


def words():
    out = []
    for name, ramp in GROUPS:
        row = [0] + ramp + [ramp[-1]] * 6 + [0]
        out += [rgb8(c) for c in row]
    text = ''.join('    ' + ', '.join('0x%02X' % v for v in out[i:i + 8]) + ',\n' for i in range(0, len(out), 8))
    open(os.path.join(TOP, 'src/front/tables.c'), 'w').write(
        '/* Written by tools/art/text.py. */\n#include "tables.h"\n\nconst uint8_t text_colours[TEXT_COLOURS] = {\n' + text + '};\n')


def sign(n, bits):
    """A bullet, a stick of dynamite, his head."""
    out = {}
    for x, y in bits:
        if n == 0x24:
            out[x, y] = 10 if y < 4 else 11 if y > 5 else 12
        elif n == 0x25:
            out[x, y] = 9 if y < 2 else 10 if y < 3 else 13
        else:
            out[x, y] = 11 if y < 2 else 10 if y == 2 else 12
    return out


def letters():
    px = Image.new('P', (8, 336), 0)
    pal = [rgb8_24(rgb8(c)) for c in [0] + GROUPS[0][1] + [SIGNS[i] for i in range(9, 15)] + [0]]
    for n in range(42):
        bits = {(x, y) for y in range(8) for x in range(8) if orig.mem[0x9E95 + 8 * n + y] >> (7 - x) & 1}
        for x, y in bits:
            if (x + 1, y + 1) not in bits and x < 7 and y < 7:
                px.putpixel((x + 1, 8 * n + y + 1), 15)
        ink = sign(n, bits) if n in (0x24, 0x25, 0x26) else {(x, y): y + 1 for x, y in bits}
        for (x, y), v in ink.items():
            px.putpixel((x, 8 * n + y), v)
    save(px, pal, 'font/letters')


words()
letters()
