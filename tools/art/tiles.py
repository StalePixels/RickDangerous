"""Paints the two sets of tiles, art/tiles0 and art/tiles1, and the colours of the four levels.

A tile has two materials, one for its set pixels and one for the others. The flags of a tile
and its original colours say which. A material is a ramp of 8 colours. Light comes from above
and from the left: an edge that faces it is lighter, one that faces away is darker. The edge of
a tile looks at the tile that is most often beside it in the maps.
"""
import collections

from common import *

m = orig.mem
GFX, ATTR, RUNS = (0x7100, 0x7A00), (0x7900, 0x8200), (0xF6C0, 0xF6D0)

VOID, LINES, LEAF, LADDER, SPIKE, ROCK, DEEP, STONE, GOLD, BRICK, SHADE, VINE, SAND, PANEL, SIGNS, WORDS = range(16)

PALETTES = {
    'jungle': {
        VOID:   [0, 0, 0, 10, 10, 10, 20, 21],
        LINES:  [110, 210, 211, 221, 321, 331, 432, 543],
        LEAF:   [10, 10, 20, 20, 30, 131, 141, 252],
        LADDER: [200, 310, 420, 530, 640, 751, 762, 774],
        SPIKE:  [200, 311, 422, 533, 644, 755, 766, 777],
        ROCK:   [112, 122, 132, 232, 343, 344, 455, 566],
        DEEP:   [11, 21, 122, 122, 132, 232, 243, 343],
        STONE:  [222, 322, 433, 443, 544, 655, 766, 777],
        GOLD:   [210, 310, 420, 531, 641, 752, 763, 775],
        BRICK:  [100, 200, 300, 410, 510, 620, 731, 753],
        SHADE:  [111, 211, 221, 322, 332, 433, 543, 654],
        VINE:   [20, 30, 140, 150, 251, 362, 473, 675],
        SAND:   [210, 320, 430, 541, 652, 753, 764, 775],
        PANEL:  [777, 777, 767, 667, 656, 556, 445, 445],
        SIGNS:  [777, 740, 420, 764, 555, 222, 0, 0],
        WORDS:  [111, 222, 333, 444, 555, 666, 3, 777],
    },
}
PALETTES['egypt'] = dict(PALETTES['jungle']) | {
    VOID:   [0, 0, 100, 100, 100, 110, 210, 210],
    LINES:  [100, 110, 210, 210, 310, 320, 421, 532],
    LEAF:   [20, 30, 31, 41, 142, 253, 364, 575],
    ROCK:   [13, 24, 125, 236, 347, 457, 567, 677],
    DEEP:   [1, 2, 3, 14, 25, 136, 247, 457],
    BRICK:  [210, 310, 421, 431, 531, 542, 642, 753],
    GOLD:   [310, 420, 531, 541, 642, 653, 764, 775],
    LADDER: [200, 310, 420, 531, 642, 752, 763, 775],
}
PALETTES['castle'] = dict(PALETTES['jungle']) | {
    VOID:   [0, 0, 1, 1, 1, 11, 11, 112],
    LINES:  [1, 11, 112, 112, 212, 223, 223, 334],
    ROCK:   [122, 223, 233, 344, 445, 555, 666, 777],
    DEEP:   [11, 112, 112, 122, 223, 233, 334, 445],
    STONE:  [222, 333, 444, 455, 566, 666, 777, 777],
    LADDER: [210, 310, 421, 531, 642, 753, 763, 775],
    SHADE:  [11, 112, 122, 223, 233, 334, 344, 455],
}
PALETTES['base'] = dict(PALETTES['castle']) | {
    VOID:   [0, 0, 1, 1, 11, 11, 12, 12],
    LINES:  [1, 11, 12, 12, 122, 123, 233, 344],
    ROCK:   [23, 124, 134, 235, 345, 456, 567, 777],
    DEEP:   [2, 13, 23, 124, 134, 234, 345, 456],
    VINE:   [20, 130, 140, 250, 351, 462, 573, 675],
    LADDER: [222, 322, 433, 544, 654, 765, 766, 777],
}
SETS = (('jungle', 'egypt'), ('castle', 'base'))


def flags(s):
    out, a = [], RUNS[s]
    for _ in range(8):
        out += [m[a + 1]] * m[a]
        a += 2
    return out


def pixels(s, t):
    return [[m[GFX[s] + 8 * t + y] >> (7 - x) & 1 for x in range(8)] for y in range(8)]


def word(a):
    return m[a] | m[a + 1] << 8


def neighbours():
    """For each set and tile, the tile most often above, left, right and below."""
    seen = [collections.defaultdict(collections.Counter) for _ in range(2)]
    subs = [0xD55C + 7 * i for i in range(34)]
    ends = [word(s + 1) for s in subs] + [0xC31C]
    for i, s in enumerate(subs):
        rows = []
        for b in range((ends[i + 1] - ends[i]) // 8):
            blocks = [0xC31C + 16 * m[ends[i] + 8 * b + k] for k in range(8)]
            for r in range(4):
                rows.append([m[q + 4 * r + k] for q in blocks for k in range(4)])
        c = seen[m[s] != 0]
        for y, row in enumerate(rows):
            for x, t in enumerate(row):
                for d, (dx, dy) in enumerate(((0, -1), (-1, 0), (1, 0), (0, 1))):
                    if 0 <= x + dx < 32 and 0 <= y + dy < len(rows):
                        c[t, d][rows[y + dy][x + dx]] += 1
    return seen


INKS = {1: DEEP, 2: BRICK, 3: LINES, 4: VINE, 5: ROCK, 6: GOLD, 7: STONE}


def materials(s, t, f):
    """(ink, paper, base of the ink, base of the paper)"""
    a = m[ATTR[s] + t]
    ink, paper = a & 7, a >> 3 & 7
    if f & 0x02 or (f & 0x80 and ink == 3):
        return (VINE if ink == 4 else LADDER), VOID, 4, 1
    if f & 0x04:
        return SPIKE, VOID, 5, 1
    if not f:                           # behind everything: quiet
        i = {4: LEAF, 3: LINES, 5: SHADE, 7: SHADE, 6: SAND}.get(ink, INKS.get(ink, LINES))
        p = {0: VOID, 1: DEEP, 2: BRICK, 3: LINES, 6: SAND}.get(paper, VOID)
        return i, p, 4 if i in (LEAF, LINES) else 3, 1
    i = INKS.get(ink, STONE)
    if ink == 6 and not a & 0x40:
        i = SAND
    if ink == 3 and paper == 6:
        return BRICK, GOLD, 2, 5
    p = {0: VOID, 1: DEEP, 2: BRICK, 3: LINES, 6: GOLD}.get(paper, VOID)
    return i, p, 5, 1 if p == VOID else 3


def paint(s, seen):
    fl, inks = flags(s), [pixels(s, t) for t in range(256)]
    sheet = {}
    for t in range(256):
        px = inks[t]
        near = [seen[s][t, d].most_common(1)[0][0] if seen[s][t, d] else t for d in range(4)]
        up, left, right, down = (inks[n] for n in near)

        def at(x, y):
            if 0 <= x < 8 and 0 <= y < 8:
                return px[y][x]
            if y < 0:
                return up[7][min(max(x, 0), 7)]
            if y > 7:
                return down[0][min(max(x, 0), 7)]
            return left[y][7] if x < 0 else right[y][0]

        i, p, ib, pb = materials(s, t, fl[t])
        out = [[0] * 8 for _ in range(8)]
        for y in range(8):
            for x in range(8):
                v = px[y][x]
                same = lambda dx, dy: at(x + dx, y + dy) == v
                if v:
                    lv = ib + (not same(0, -1)) + (not same(-1, 0)) - (not same(0, 1)) - (not same(1, 0))
                    out[y][x] = i * 8 + min(max(lv, 1), 7)
                else:
                    lv = pb - (not same(0, -1)) - (not same(-1, 0)) + (same(0, -1) and not same(0, 1))
                    out[y][x] = p * 8 + min(max(lv, 0), 7)
        sheet[t] = out
    return sheet


def colours(name):
    return [c for r in range(16) for c in PALETTES[name][r]]


def main():
    seen = neighbours()
    for s in range(2):
        sheet = paint(s, seen)
        pal = [rgb24(c) for c in colours(SETS[s][0])]
        for part in range(8):
            im = Image.new('P', (8, 256))
            for k in range(32):
                for y in range(8):
                    for x in range(8):
                        im.putpixel((x, 8 * k + y), sheet[32 * part + k][y][x])
            save(im, pal, 'tiles%d/p%d' % (s, part))
        for name in SETS[s]:
            path = os.path.join(TOP, 'gfx/palettes', name + '.nxp')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            open(path, 'wb').write(b''.join(rgb9(c) for c in colours(name)))


if __name__ == '__main__':
    main()
