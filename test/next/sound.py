"""What goes to the two AY chips on the Next, frame by frame, against src/audio/play.c on this
computer with the same tunes and effects. audio.py compares that with the original.

    python test/next/sound.py [SECONDS]
"""
import ctypes as C
import os
import sys

import machine

sys.path.insert(0, os.path.join(machine.TOP, 'test', 'audio'))
import audio                                                        # noqa: E402

seconds = int(sys.argv[1]) if len(sys.argv) > 1 else 60
log = os.path.join(machine.TOP, 'build', 'test', 'sound.log')
os.makedirs(os.path.dirname(log), exist_ok=True)
# The title, the text, then he walks, jumps, shoots, puts a bomb, and gives up with Q.
keys = ['1350:enter:10', '1750:enter:10']
for k in range(12):
    at = 1850 + 80 * k
    keys += ['%d:x:30' % at, '%d:o:10' % (at + 20), '%d:enter:20' % (at + 45), '%d:%s:10' % (at + 50, 'ok'[k % 2])]
keys += ['%d:q:10' % (seconds * 50 - 500)]
print(machine.run('sound.lua', seconds, wall=55, LOG=log, KEYS=' '.join(keys)).splitlines()[-1:])
lines = [v.split() for v in open(log)]
os.remove(log)
lib = audio.build()
last, wrote = (C.c_uint8 * 22).in_dll(lib, 'last'), (C.c_uint8 * 2).in_dll(lib, 'wrote')
lib.play_start()
first = next(i for i, v in enumerate(lines) if v[0] == 't')
wait, frames, bad, starts, writes = [], 0, 0, [], 0
wait = [int(v[1]) for v in lines[:first] if v[0] == 's']
i = first
while i < len(lines):
    j = i + 1
    got = {}
    late = []
    while j < len(lines) and lines[j][0] != 't':
        if lines[j][0] == 'a':
            got[int(lines[j][1])] = [int(v) for v in lines[j][2:]]
        else:
            late.append(int(lines[j][1]))
        j += 1
    if j == len(lines):
        break
    wrote[0] = wrote[1] = 0
    for n in wait:
        starts.append(n)
        (lib.play_tune if n & 0x80 else lib.play_effect)(n & 0x7F)
    lib.play_frame()
    want = {c: list(last[11 * c:11 * c + 11]) for c in range(2) if wrote[c]}
    if got != want:
        bad += 1
        if bad < 4:
            print('frame %d, started %s:\n  Next %s\n  here %s' % (frames, wait, got, want))
    writes += len(got)
    wait, frames, i = late, frames + 1, j
print('%d frames, %d differ, %d writes of a chip. Tunes %s, effects %s' % (
    frames, bad, writes, sorted({n & 127 for n in starts if n & 128}), sorted({n for n in starts if n < 128})))
sys.exit(bad != 0 or writes < 500)
