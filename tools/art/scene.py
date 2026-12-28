"""Draws the maps with the painted tiles, to build/art/, to look at.

    python tools/art/scene.py [SUBMAP ...]      0 to 33; without a number, one of each level
"""
from tiles import *


def draw(n):
    s = 0xD55C + 7 * n
    level = 0 if n < 6 else 1 if n < 13 else 2 if n < 25 else 3
    k = m[s] != 0
    data = open(os.path.join(TOP, 'gfx/palettes', SETS[k][level & 1] + '.nxp'), 'rb').read()
    pal = [rgb24((data[2 * i] >> 5) * 100 + (data[2 * i] >> 2 & 7) * 10 + ((data[2 * i] & 3) << 1 | data[2 * i + 1] & 1)) for i in range(128)]
    parts = [Image.open(os.path.join(TOP, 'art/tiles%d/p%d.png' % (k, i))) for i in range(8)]
    ends = [word(0xD55C + 7 * i + 1) for i in range(34)] + [0xC31C]
    rows = (ends[n + 1] - ends[n]) // 8
    out = Image.new('P', (256, rows * 32))
    out.putpalette([v for c in pal for v in c])
    for b in range(rows * 8):
        q = 0xC31C + 16 * m[ends[n] + b]
        for i in range(16):
            t = m[q + i]
            out.paste(parts[t >> 5].crop((0, 8 * (t & 31), 8, 8 * (t & 31) + 8)), (b % 8 * 32 + i % 4 * 8, b // 8 * 32 + i // 4 * 8))
    return out.convert('RGB')


if __name__ == '__main__':
    os.makedirs(os.path.join(TOP, 'build/art'), exist_ok=True)
    which = [int(v) for v in sys.argv[1:]] or [1, 9, 16, 26]
    ims = [draw(n) for n in which]
    ims = [i.crop((0, 64, 256, min(i.height, 64 + 448))) for i in ims]
    o = Image.new('RGB', (264 * len(ims), max(i.height for i in ims)))
    for i, q in enumerate(ims):
        o.paste(q, (264 * i, 0))
    o.resize((o.width * 2, o.height * 2), 0).save(os.path.join(TOP, 'build/art/scene.png'))
