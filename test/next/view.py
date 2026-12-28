"""What the Next shows, in every submap at several heights: each pixel of the map and the panel,
and each thing as sprites, against the painted pictures and the state. And the time that a
pass takes.

    python test/next/view.py [PART OF PARTS]     such as 1 3

Needs art/ (tools/masks.py png) and what machine.py names.
"""
import ctypes as C
import collections
import os
import struct
import sys

from PIL import Image

import machine

sys.path[:0] = [os.path.join(machine.TOP, 'test'), os.path.join(machine.TOP, 'tools', 'art')]
from state import State                                             # noqa: E402
import cast                                                         # noqa: E402
import tiles                                                        # noqa: E402

PASSES = 14
size = C.sizeof(State)
RECORD = 4 + size + 1408 + 0xC000 + 1024 + 16384


def places():
    ends = [tiles.word(0xD55C + 7 * i + 1) for i in range(34)] + [0xC31C]
    for i in range(34):
        rows = (ends[i + 1] - ends[i]) // 2
        for r in sorted({8, min(24, rows - 32), rows // 16 * 8 - 16, rows - 40 & ~7}):
            if 0 <= r <= max(8, rows - 32):
                yield '%x:%d' % (0xD55C + 7 * i, r)


def tile_pixels(s):
    parts = [Image.open(os.path.join(machine.TOP, 'art/tiles%d/p%d.png' % (s, i))) for i in range(8)]
    fl = tiles.flags(s)
    return [[bytes(v | (128 if fl[t] & 0x78 else 0) for v in parts[t >> 5].crop((0, 8 * (t & 31) + y, 8, 8 * (t & 31) + y + 1)).tobytes()) for y in range(8)] for t in range(256)]


def panel_cells(st):
    """{column: letter} of the second row, where the original has them."""
    out = {1 + i: v for i, v in enumerate(st.score)}
    for col, count, sign in ((9, st.bullets, 0x24), (17, st.bombs, 0x25), (25, st.lives, 0x26)):
        out.update({col + i: sign for i in range(count)})
    return out


def sprites_wrong(st, attr, patterns):
    """Draws the sprites that the hardware has, and those that the state asks for."""
    got, want = {}, {}
    for n in range(127, -1, -1):
        x, y, flags, p, high = attr[8 * n:8 * n + 5]
        if not p & 0x80:
            continue
        x, y = x | (flags & 1) << 8, y | (high & 1) << 8
        at = ((p & 63) * 2 + (high >> 6 & 1)) * 128
        for r in range(16):
            for c in range(16):
                v = patterns[at + r * 8 + c // 2]
                v = v >> 4 if c % 2 == 0 else v & 15
                q = x + (15 - c if flags & 8 else c), y + r & 511
                if v:
                    got[q] = flags & 0xF0 | v
    for t in st.t:
        if not t.n or not t.pic or t.y >= 320:
            continue
        g = cast.GROUPS[cast.group(t.pic)][0] << 4
        for r, row in enumerate(painted[t.pic]):
            for c, v in enumerate(row):
                if v:
                    want[32 + t.x + (23 - c if t.face & 1 else c), t.y - 32 + r & 511] = g | v
    return got != want, len(want)


painted = {n: cast.painted(n) for n in range(1, cast.COUNT + 1)}
part, parts = (int(v) for v in (sys.argv[1:] + ['1', '1'][len(sys.argv) - 1:]))
todo = os.environ.get('RICK_PLACES_ONLY', '').split() or list(places())[part - 1::parts]
path = os.path.join(machine.TOP, 'build', 'test', 'view-%d.bin' % part)
os.makedirs(os.path.dirname(path), exist_ok=True)
text = machine.run('view.lua', 1300 // 50 + len(todo) * 3, wall=55, OUT=path, PLACES=' '.join(todo), PASSES=PASSES, SIZE=size, LAG=os.environ.get('RICK_LAG', 2))
data = open(path, 'rb').read()
os.remove(path)
font = Image.open(os.path.join(machine.TOP, 'art/font/letters.png'))
letters = [[bytes((103 + v if v and v != 15 else 118) | 128 for v in font.crop((0, 8 * n + y, 8, 8 * n + y + 1)).tobytes()) for y in range(8)] for n in range(42)]
px, bad, things, seen = [tile_pixels(0), tile_pixels(1)], 0, 0, set()
for at in range(0, len(data) - RECORD + 1, RECORD):
    submap, bank, scroll = struct.unpack_from('<HBB', data, at)
    a = at + 4
    st = State.from_buffer_copy(data, a)
    cells, layer = data[a + size:a + size + 1408], data[a + size + 1408:a + size + 1408 + 0xC000]
    attr, patterns = data[a + size + 1408 + 0xC000:at + RECORD - 16384], data[at + RECORD - 16384:at + RECORD]
    seen.add(st.submap)
    s = tiles.m[st.submap] != 0
    wrong = 0
    for r in range(24):
        for y in range(8):
            line = ((r * 8 + y + scroll) % 192) * 256
            row = [px[s][t][y] for t in cells[(8 + r) * 32:(9 + r) * 32]]
            if r == 1:
                for col, n in panel_cells(st).items():
                    row[col] = letters[n][y]
            want = b''.join(row)
            if layer[line:line + 256] != want:
                wrong += 1
                x = next(x for x in range(256) if layer[line + x] != want[x])
                if wrong == 1:
                    print('  line %d of row %d, x %d, tile %02x: %s, not %s' % (
                        y, r, x, cells[(8 + r) * 32 + x // 8], layer[line + (x & 248):line + (x & 248) + 8].hex(), want[x & 248:(x & 248) + 8].hex()))
    sp, count = sprites_wrong(st, attr, patterns)
    things += count
    if wrong or sp or scroll % 8:
        bad += 1
        print('submap %04x row %d: %d lines of the map wrong, sprites %s, scroll %d' % (st.submap, st.row, wrong, 'WRONG' if sp else 'right', scroll))
times = [[int(v) for v in t.split()[1:]] for t in text.splitlines() if t.startswith('T ')]
quiet = [t for t in times if t[4] == 0 and t[1] > 1]
print('%d places in %d submaps, %d wrong, %d pixels of things' % (len(data) // RECORD, len(seen), bad, things))
if quiet:
    worst = max(quiet, key=lambda t: t[3])
    by = collections.defaultdict(list)
    for t in quiet:
        by[t[2]].append(t[3])
    print('a pass: %.1f ms on average, %.1f at most with %d things. A frame is 20 ms' % (sum(t[3] for t in quiet) / len(quiet) / 1000, worst[3] / 1000, worst[2]))
    print('  at most by things:', ' '.join('%d: %.1f' % (k, max(v) / 1000) for k, v in sorted(by.items())))
sys.exit(bad != 0 or len(data) // RECORD != len(todo))
