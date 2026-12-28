"""Runs the original's own player and src/audio/play.c side by side, and compares the
registers of the AY in each frame: every tune, every effect, and rows of effects.

    python test/audio/audio.py

Needs the Python package z80, clang or CC, and the original in original/.
"""
import ctypes as C
import os
import random
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig                                                         # noqa: E402

HOST = b'''
#include <string.h>
#include "audio/play.h"
uint8_t last[2][11], wrote[2];
void ay_write(uint8_t w) { memcpy(last[w], ay, 11); wrote[w] = 1; }
'''


def build():
    out = os.path.join(TOP, 'build', 'test', 'sound-%d.dylib' % os.getpid())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    subprocess.run([os.environ.get('CC', 'clang'), '-Wall', '-Wextra', '-Werror', '-O1', '-shared', '-fPIC', '-I' + os.path.join(TOP, 'src'), '-o', out,
                    os.path.join(TOP, "src", "audio", "play.c"), '-xc', '-'], input=HOST, check=True)
    lib = C.CDLL(out)
    os.remove(out)
    C.memmove((C.c_uint8 * 3492).in_dll(lib, 'sound_room'), bytes(orig.mem[0x5E00:0x5E00 + 3492]), 3492)
    return lib


class Theirs:
    def __init__(self):
        import z80
        self.z = z = z80.Z80Machine()
        self.m = m = memoryview(z.memory)
        m[:] = bytes(65536)
        m[0xC000:0xC000 + 3492] = bytes(orig.mem[0x5E00:0x5E00 + 3492])
        self.reg, self.r = 0, [0] * 7 + [0xFF] + [0] * 8

        def out(port, v):
            if port == 0xFFFD:
                self.reg = v
            elif port == 0xBFFD:
                self.r[self.reg & 15] = v
        z.set_output_callback(out)
        z.set_breakpoint(3)

    def call(self, at, a=0):
        z, m = self.z, self.m
        z.sp = 0xBF00
        m[0xBF00], m[0xBF01] = 3, 0
        z.a, z.pc = a, at
        for _ in range(100):
            z.ticks_to_stop = 1000000
            z.run()
            if z.pc == 3:
                return
        raise SystemExit('the original does not come back')


def compare(what, lib, which, start, frames, events=()):
    t = Theirs()
    lib.play_start()
    ours = (C.c_uint8 * 22).in_dll(lib, 'last')
    start(t, lib)
    sounded = 0
    for f in range(frames):
        for at, n in events:
            if at == f:
                t.call(0xC685, n)
                lib.play_effect(n)
        t.call(0xC46C)
        lib.play_frame()
        a, b = t.r[:11], list(ours[11 * which:11 * which + 11])
        loud = [i for i in range(3) if a[8 + i] and (a[7] & (9 << i)) != (9 << i)]
        same = a[8:11] == b[8:11] and a[7] & 0x3F == b[7] & 0x3F and all(a[2 * i] == b[2 * i] and a[2 * i + 1] & 15 == b[2 * i + 1] & 15 for i in loud)
        if loud and a[7] & 0x38 != 0x38:
            same = same and a[6] & 31 == b[6] & 31
        if not same:
            print('%s, frame %d:\n  original %s\n  ours     %s' % (what, f, a, b))
            return 1
        sounded = f if loud else sounded
    print('%s: the same, %d frames with sound in %d' % (what, sounded + 1, frames))
    return 0


def main():
    lib, bad = build(), 0
    for n in range(8):
        bad += compare('tune %d' % n, lib, 0, lambda t, q: (t.call(0xC3E4, n), q.play_tune(n)), 3000)
    for n in range(12):
        bad += compare('effect %d' % n, lib, 1, lambda t, q: (t.call(0xC685, n), q.play_effect(n)), 400)
    for s in range(20):
        r = random.Random(s)
        bad += compare('effects %d' % s, lib, 1, lambda t, q: None, 1000, [(r.randrange(900), r.randrange(12)) for _ in range(60)])
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
