"""Is every element where the original has it? Runs the original in MAME's 128K Spectrum and
the game on the Next, and compares each cell of the title, the story, the game and its end: the
letters and signs, the box, and, in the game, the map.

    python test/next/layout.py
"""
import os
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

import machine

sys.path.insert(0, os.path.join(machine.TOP, 'tools', 'art'))
import tiles                                                        # noqa: E402

NAMES = ('title', 'story', 'play', 'over')
m = tiles.m
letters = {bytes(m[0x9E95 + 8 * n:0x9E95 + 8 * n + 8]): n for n in range(42)}
out = tempfile.mkdtemp(dir=machine.need('PINESY_HARNESS_IMAGES', 'a folder for card images'))
e = dict(os.environ, SDL_VIDEODRIVER='dummy', RICK_OUT=out, RICK_DSK=os.path.join(machine.TOP, 'original', 'Rick Dangerous.dsk'))
cmd = [machine.need('PINESY', 'the emulator')] + ['--'] * ('pinesy' in os.path.basename(os.environ['PINESY']).lower())
subprocess.run(cmd + ['spec128', '-video', 'none', '-sound', 'none', '-nothrottle', '-seconds_to_run', '30', '-skip_gameinfo', '-noplugins', '-autoboot_script',
                      os.path.join(machine.HERE, 'layout-original.lua'), '-autoboot_delay', '0', '-cfg_directory', out, '-nvram_directory', out], env=e, timeout=50,
               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
theirs = {n: open(os.path.join(out, n + '.scr'), 'rb').read() for n in NAMES}
machine.run('layout.lua', 36, wall=50, OUT=out)
ours = {n: open(os.path.join(out, n), 'rb').read() for n in NAMES}
shutil.rmtree(out)

font = Image.open(os.path.join(machine.TOP, 'art/font/letters.png'))
glyphs = {bytes((103 + v if v and v != 15 else 118) | 128 for v in font.crop((0, 8 * n, 8, 8 * n + 8)).tobytes()): n for n in range(42)}
fl = tiles.flags(0)
painted = {}
for t in range(255, -1, -1):
    im = Image.open(os.path.join(machine.TOP, 'art/tiles0/p%d.png' % (t >> 5))).crop((0, 8 * (t & 31), 8, 8 * (t & 31) + 8))
    painted[bytes(v | (128 if fl[t] & 0x78 else 0) for v in im.tobytes())] = bytes(m[0x7100 + 8 * t:0x7100 + 8 * t + 8])


def their_cell(s, r, c):
    b = bytes(s[(r & 0x18) << 8 | y << 8 | (r & 7) << 5 | c] for y in range(8))
    return b, s[6144 + 32 * r + c]


def our_cell(s, r, c):
    """(letter of the tilemap or None, the 64 pixels)"""
    n = s[1 + ((r + 4) * 40 + c + 4) * 2]
    line = lambda y: 2561 + (r * 8 + y + s[0]) % 192 * 256 + 8 * c
    return n - 1 if n else None, b''.join(s[line(y):line(y) + 8] for y in range(8))


bad = 0
for name in NAMES:
    a, b, wrong, signs = theirs[name], ours[name], [], 0
    for r in range(24):
        for c in range(32):
            shape, colour = their_cell(a, r, c)
            text, px = our_cell(b, r, c)
            box = name == 'over' and 10 <= r <= 12 and 11 <= c <= 21
            if box:
                inside = set(px) <= {0xFE, 0xFF}
                got = bytes(sum((px[8 * y + x] == 0xFF) << (7 - x) for x in range(8)) for y in range(8))
                ok = inside and (colour == 0x49 and not any(got) or got == shape)
                signs += 1
            elif shape in letters and (name in ('title', 'story') or r == 1):
                n = letters[shape]
                ok = (text == n) if text is not None else glyphs.get(px) == n
                signs += 1
            elif name in ('title', 'story'):
                ok = text is None and px not in glyphs
            else:
                # He stands in some cells of the original, and is a sprite here.
                ok = text is None and (painted.get(px) == shape or (c < 5 and 9 <= r <= 12))
            if not ok:
                wrong.append((r, c))
    bad += len(wrong)
    print('%s: %d signs, %d cells in another place %s' % (name, signs, len(wrong), wrong[:8]))
sys.exit(bad != 0)
