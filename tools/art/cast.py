"""Paints the cast: 56 pictures of 24 x 21 pixels, each with 15 colours of one group.

Writes data/cast.bin, the masks of all pictures (252 bytes each: our colours XOR the plain form
of the original, 4 bits a pixel), and src/view/tables.c with the groups and the colours. The
plain form is 15 for a set pixel, 1 for a dark one and 0 for nothing. src/view/start.c makes it
from the player's file in the same way.

A picture has areas, x0 y0 x1 y1 and a material, and a later one goes over the one before. A
material is three colours, dark to light. Light comes from above and from the left.
"""
from common import *

W, H, COUNT = 24, 21, 56
m = orig.mem


def plain(n):
    a = 0x6BA4 + 126 * (n - 55) if n >= 55 else 0x8383 + 126 * n
    out = []
    for r in range(H):
        b = m[a + 6 * r:a + 6 * r + 6]
        d, k = b[2] << 16 | b[1] << 8 | b[0], b[3] << 16 | b[5] << 8 | b[4]
        out.append([15 if d >> (23 - c) & 1 else 0 if k >> (23 - c) & 1 else 1 for c in range(W)])
    return out


# name: index of the dark colour. The next two are lighter.
HAT, SKIN, SHIRT, LEGS = 2, 5, 8, 11
A, B, C, D = 2, 5, 8, 11
# Colours of a group: 0 nothing, 1 the dark of the picture, then four materials, then two more.
GROUPS = {
    'rick':    (0, [0, 0, 310, 530, 752, 632, 753, 765, 333, 555, 777, 114, 225, 447, 210, 777]),
    'goolu':   (1, [0, 0, 210, 420, 640, 310, 420, 641, 30, 141, 463, 540, 752, 775, 600, 777]),
    'egypt':   (2, [0, 0, 334, 556, 777, 310, 431, 653, 300, 500, 731, 13, 125, 347, 640, 777]),
    'soldier': (3, [0, 0, 122, 233, 355, 531, 653, 765, 121, 232, 454, 100, 211, 322, 600, 777]),
    'fire':    (4, [0, 0, 500, 720, 750, 750, 772, 777, 310, 420, 641, 222, 444, 666, 600, 777]),
    'stone':   (5, [0, 0, 222, 333, 555, 233, 455, 677, 210, 421, 643, 334, 556, 777, 700, 777]),
    'wood':    (6, [0, 0, 210, 420, 641, 500, 710, 752, 333, 555, 777, 530, 751, 775, 700, 777]),
    'beast':   (7, [0, 0, 20, 141, 363, 210, 421, 643, 400, 610, 742, 333, 555, 777, 700, 777]),
    'gem':     (8, [0, 0, 420, 640, 773, 14, 137, 477, 620, 751, 775, 531, 653, 766, 700, 777]),
    'bat':     (9, [0, 0, 102, 213, 435, 211, 322, 544, 300, 500, 720, 333, 555, 777, 700, 777]),
}
ALL = (0, 0, 23, 20)
SPEC = {
    1: ('rick', [(*ALL, SKIN), (0, 0, 23, 5, HAT), (0, 9, 8, 14, SHIRT), (2, 13, 5, 14, SKIN), (0, 15, 23, 20, LEGS), (0, 19, 23, 20, HAT)]),
    2: ('rick', [(*ALL, SKIN), (0, 0, 23, 6, HAT), (0, 10, 9, 15, SHIRT), (0, 14, 5, 14, SKIN), (0, 16, 23, 20, LEGS), (0, 19, 23, 20, HAT)]),
    3: ('rick', [(*ALL, SKIN), (0, 0, 23, 6, HAT), (0, 10, 10, 13, SHIRT), (0, 14, 23, 20, LEGS), (0, 19, 10, 20, HAT), (17, 15, 23, 20, HAT)]),
    4: ('rick', [(*ALL, SKIN), (0, 0, 23, 4, HAT), (5, 12, 18, 13, SHIRT), (0, 14, 23, 20, LEGS), (0, 17, 7, 20, HAT), (15, 17, 23, 20, HAT)]),
    5: ('fire', [(*ALL, D), (15, 0, 18, 20, C)]),
    6: ('rick', [(*ALL, SKIN), (0, 0, 23, 10, HAT), (3, 14, 12, 20, SHIRT), (0, 17, 6, 20, LEGS)]),
    7: ('rick', [(*ALL, SKIN), (0, 0, 23, 10, HAT), (3, 14, 12, 20, SHIRT), (0, 17, 6, 20, LEGS)]),
    8: ('rick', [(*ALL, SKIN), (0, 0, 23, 7, HAT), (0, 11, 12, 14, SHIRT), (3, 14, 12, 14, SHIRT), (17, 8, 23, 11, SHIRT), (0, 15, 23, 20, LEGS), (0, 19, 23, 20, HAT)]),
    9: ('rick', [(*ALL, SKIN), (0, 0, 23, 6, HAT), (0, 11, 13, 16, SHIRT), (18, 11, 23, 15, HAT), (0, 17, 23, 20, LEGS), (0, 20, 23, 20, HAT)]),
    10: ('rick', [(*ALL, HAT), (3, 12, 16, 15, SHIRT), (17, 9, 23, 15, SKIN), (0, 16, 23, 18, LEGS), (0, 19, 23, 20, HAT)]),
    11: ('fire', [(*ALL, C), (0, 0, 23, 2, B), (0, 3, 23, 8, D), (0, 10, 23, 20, A)]),
    12: ('wood', [(*ALL, A), (0, 0, 23, 7, B)]),
    13: ('fire', [(*ALL, A), (6, 4, 17, 15, B)]),
    14: ('fire', [(*ALL, A), (7, 5, 17, 15, B)]),
    15: ('fire', [(*ALL, A), (4, 3, 19, 17, B)]),
    16: ('soldier', [(*ALL, B), (0, 0, 23, 5, C), (4, 9, 18, 15, D), (6, 7, 16, 8, B), (0, 17, 23, 20, C)]),
    17: ('gem', [(*ALL, A), (6, 8, 17, 19, C)]),
    18: ('stone', [(*ALL, D), (0, 0, 23, 4, C), (0, 16, 23, 20, C)]),
    29: None,
    32: None,
    33: ('stone', [(*ALL, A)]),
    34: ('wood', [(*ALL, C)]),
    35: ('wood', [(*ALL, C)]),
    36: ('gem', [(*ALL, A), (6, 6, 17, 17, B)]),
    37: ('fire', [(*ALL, C), (0, 0, 23, 5, B)]),
    38: ('beast', [(*ALL, A)]),
    39: ('beast', [(*ALL, A)]),
    40: ('stone', [(*ALL, A)]),
    41: ('bat', [(*ALL, A), (8, 0, 15, 12, B)]),
    42: ('bat', [(*ALL, A), (8, 0, 15, 12, B)]),
    43: ('stone', [(*ALL, B)]),
    44: ('stone', [(*ALL, B)]),
    45: ('stone', [(*ALL, C)]),
    46: ('wood', [(*ALL, D)]),
    47: ('wood', [(*ALL, C)]),
    48: ('beast', [(*ALL, B)]),
    49: ('beast', [(*ALL, B)]),
    50: ('stone', [(*ALL, B)]),
    51: ('wood', [(*ALL, A), (0, 7, 23, 20, C)]),
    52: ('fire', [(*ALL, A), (8, 0, 20, 20, B)]),
    53: ('fire', [(*ALL, A)]),
    54: ('stone', [(*ALL, B), (0, 8, 23, 20, D)]),
    55: ('wood', [(*ALL, A), (0, 0, 23, 6, D)]),
    56: ('gem', [(*ALL, B), (7, 2, 16, 16, C)]),
}
# Those on foot: cloth over the head, face and hands, clothes, feet.
for n in (19, 20, 21):
    SPEC[n] = ('egypt', [(*ALL, A), (12, 3, 23, 8, B), (0, 9, 23, 10, B), (0, 11, 23, 17, D), (4, 11, 9, 14, A), (0, 18, 23, 20, C)])
SPEC[22] = ('egypt', [(*ALL, B), (6, 0, 17, 6, A), (5, 11, 18, 16, D), (0, 17, 23, 20, C)])
SPEC[23] = ('egypt', [(*ALL, A), (0, 10, 23, 16, D), (0, 17, 23, 20, C)])
for n in (24, 25, 26):
    SPEC[n] = ('goolu', [(*ALL, A), (12, 6, 23, 15, B), (0, 15, 23, 17, C), (0, 18, 23, 20, B)])
SPEC[27] = ('goolu', [(*ALL, A), (6, 5, 17, 12, B), (0, 9, 5, 14, B), (18, 9, 23, 14, B), (6, 14, 17, 16, C), (0, 17, 23, 20, B)])
for n in (28, 29, 30):
    SPEC[n] = ('soldier', [(*ALL, A), (0, 0, 23, 6, A), (8, 7, 23, 12, B), (0, 13, 23, 17, C), (0, 18, 23, 20, D)])
SPEC[31] = ('soldier', [(*ALL, C), (0, 0, 23, 5, A), (5, 6, 18, 10, B), (0, 7, 4, 13, B), (19, 7, 23, 13, B), (0, 17, 23, 20, D)])
SPEC[32] = ('soldier', [(*ALL, C), (0, 0, 23, 7, A), (0, 18, 23, 20, D)])
# Single pixels: picture, x, y, colour.
DOTS = []


def group(n):
    return SPEC[n][0]


def painted(n):
    src, areas = plain(n), SPEC[n][1]
    out = [[0] * W for _ in range(H)]

    def at(x, y):
        return src[y][x] if 0 <= x < W and 0 <= y < H else 0

    def mat(x, y):
        k = areas[0][4]
        for x0, y0, x1, y1, v in areas:
            if x0 <= x <= x1 and y0 <= y <= y1:
                k = v
        return k

    for y in range(H):
        for x in range(W):
            if src[y][x] == 1:
                out[y][x] = 1
            elif src[y][x]:
                k = mat(x, y)
                full = [at(x + dx, y + dy) == 15 and mat(x + dx, y + dy) == k if 0 <= x + dx < W and 0 <= y + dy < H else True
                        for dx, dy in ((0, -1), (-1, 0), (0, 1), (1, 0))]
                level = 1 + (not full[0] or (not full[1] and full[3])) - (not full[2] and full[0])
                out[y][x] = k + min(max(level, 0), 2)
    for p, x, y, v in DOTS:
        if p == n:
            out[y][x] = v
    return out


def main():
    data = bytearray()
    for n in range(1, COUNT + 1):
        a, b = plain(n), painted(n)
        for r in range(H):
            for c in range(0, W, 2):
                data.append((a[r][c] ^ b[r][c]) << 4 | a[r][c + 1] ^ b[r][c + 1])
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    open(os.path.join(TOP, 'data/cast.bin'), 'wb').write(data)
    colours = [0] * 256
    for i, row in GROUPS.values():
        colours[16 * i:16 * i + 16] = [int.from_bytes(rgb9(c), 'little') for c in row]
    names = [0] + [GROUPS[group(n)][0] << 4 for n in range(1, COUNT + 1)]
    lines = lambda v, k, f: ''.join('    ' + ', '.join(f % x for x in v[i:i + k]) + ',\n' for i in range(0, len(v), k))
    open(os.path.join(TOP, 'src/view/tables.c'), 'w').write(
        '/* Written by tools/art/cast.py. */\n#include "game.h"\n\n'
        '/* The group of 16 colours of each picture, in bits 4 to 7. */\nconst uint8_t cast_group[PICTURES] = {\n' + lines(names, 12, '0x%02X') +
        '};\n\nconst uint16_t cast_colours[256] = {\n' + lines(colours, 8, '0x%04X') + '};\n')


if __name__ == '__main__':
    main()
