"""Plays the original's own code and src/rules/ side by side, with the same keys and the
same random numbers, and compares the whole state after each pass.

    python test/rules/rules.py [GAMES] [PASSES] [FIRST SEED]

Each game goes to a new place at random times. Needs the Python package z80, clang or CC,
and the original in original/.
"""
import collections
import contextlib
import ctypes as C
import io
import multiprocessing
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path[:0] = [os.path.join(TOP, 'tools', 'map'), os.path.join(TOP, 'test')]
import orig                                                         # noqa: E402
from state import State                                             # noqa: E402

u8 = C.c_uint8
FILES = ('state', 'hits', 'map', 'rick', 'things', 'walkers', 'traps')
EV = dict(NONE=0, DOWN=1, UP=2, SUBMAP=3, AGAIN=4, LEVEL=5, WON=6, OVER=7)
SUBMAPS = [0xD55C + 7 * i for i in range(34)]
RICK = 0xEAAC
EXITS = {0xD57F: 32, 0xD5B0: 120, 0xD604: 32, 0xD643: 36}      # the row of each level's way out


def build():
    out = os.path.join(TOP, 'build', 'test', 'rules-%d.dylib' % os.getpid())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    subprocess.check_call([os.environ.get('CC', 'clang'), '-DHOST', '-Wall', '-Wextra', '-Werror', '-O1', '-shared', '-fPIC', '-Wl,-w', '-fpack-struct',
                           '-I' + os.path.join(TOP, 'src'), '-o', out, os.path.join(HERE, 'host.c')]
                          + [os.path.join(TOP, 'src', 'rules', f + '.c') for f in FILES])
    lib = C.CDLL(out)
    os.remove(out)
    assert lib.state_size() == C.sizeof(State), (lib.state_size(), C.sizeof(State))
    return lib


# Pictures, waits and keys: the original does not run these here.
SKIP = (0xA73F, 0xA25D, 0xA90F, 0xA781, 0xA239, 0xA93D, 0xA977, 0xA22A, 0xAAE9, 0xAB03, 0xAA8D, 0xAE25, 0xAE4D, 0xAE76, 0xAE9A, 0xAF56)


class Theirs:
    """The original from the start of a game, with no hardware. frame() runs one pass."""

    def __init__(self):
        import z80
        self.z = z = z80.Z80Machine()
        self.m = m = memoryview(z.memory)
        m[:] = bytes(orig.mem)
        for i in range(256):
            m[0x5B00 + i] = int('{:08b}'.format(i)[::-1], 2)
        self.key, self.fire, self.heard, self.over, self.won = 0, 0, [], False, False
        for a in SKIP + (0xA123, 0xA13C, 0xA144, 0xA14E, 0x9FED, 0xA016, 0xE3C9, 0xE35A, 0xE40F, 0xF320, 0xAF18, 0xE35D):
            z.set_breakpoint(a)
        z.set_input_callback(lambda a: 0xFF)
        z.sp, z.pc = 0x5E00, 0xE2DF
        self.frame()

    def ret(self):
        z, m = self.z, self.m
        z.pc = m[z.sp] | m[z.sp + 1] << 8
        z.sp += 2

    def frame(self, stop=0xE3C9):
        z = self.z
        if z.pc == 0xE3C9:              # past the read of key Q
            z.pc = 0xE3CE
        for _ in range(3000):
            z.ticks_to_stop = 10000000
            z.run()
            a = z.pc
            if a == stop:
                return
            if a in SKIP or a == 0xAF18:
                self.ret()
            elif a == 0xA123:
                self.fire ^= 1
                z.f = 0x40 if self.fire else 0
                self.ret()
            elif a in (0xA13C, 0xA144):
                z.f = 0
                self.ret()
            elif a == 0xA14E:
                self.m[0xA14D] = 0xFF & ~self.key
                self.ret()
            elif a == 0x9FED:
                self.heard.append(z.a)
                self.ret()
            elif a == 0xA016:
                self.heard.append(z.a | 0x80)
                self.ret()
            elif a == 0xE40F:
                z.pc = a + 1
            elif a == 0xF320:           # it would return to a wrong address
                z.sp += 2
            elif a == 0xE35A:
                self.over = True
                return
            elif a == 0xE35D:
                self.over = self.won = True
                return
        raise RuntimeError('the original does not come back, at %04x' % z.pc)

    def place(self, submap, row):
        z, m = self.z, self.m
        back, sp = z.pc, z.sp
        z.sp -= 2
        m[z.sp], m[z.sp + 1] = 3, 0
        z.ix, z.bc, z.pc = submap, row, 0xAC83
        z.set_breakpoint(3)
        self.frame(3)
        z.pc, z.sp = back, sp


def w(m, a):
    return m[a] | m[a + 1] << 8


def pic(a):
    return 0 if a == 0 else 56 if a == 0x7080 else 55 if a < 0x8383 else (a - 0x8383) // 126


ONE = dict(crawls=0xFD5A, dir=0xFD58, climbs=0xFD59, jumps=0xFD5B, step=0xFD5C, trigger=0xFD5E, crawled=0xFD5F, stick_heard=0xFD60,
           leaves=0xFD61, leaves_to=0xFD62, stick=0xFD63, stick_x=0xFD64, shoots=0xFD67, falls=0xFD68, dead=0xFD69, fall_x=0xFD6A, timed=0xFD6C,
           y_low=0xFD55, lives=0xA958, bullets=0xA976, bombs=0xA967, level=0xE4AD, bonus_time=0xE495, row=0xADB7, blast=0xECF1)
TWO = dict(vy=0xFD56, stick_y=0xFD65, seed=0xE460, submap=0xAD27, blocks=0xADB5, marks=0xFD7E, ways=0xAB95)


def differences(t, lib, st):
    m, out = t.m, []

    def cmp(name, a, b):
        if a != b:
            out.append('%s: original %s, ours %s' % (name, a, b))
    for n, a in ONE.items():
        cmp(n, m[a], getattr(st, n))
    for n, a in TWO.items():
        cmp(n, w(m, a), getattr(st, n))
    cmp('score', bytes(m[0xA9BE:0xA9C4]).hex(), bytes(st.score).hex())
    cmp('bonus', bytes(m[0xE496:0xE49B]).hex(), bytes(st.bonus).hex())
    if m[0xEACA]:
        cmp('bullet', (m[0xED3F], m[0xED40], w(m, 0xED41)), (st.bullet_dx, st.bullet_x, st.bullet_y))
    if m[0xEAE8]:
        cmp('bomb', (m[0xECED], m[0xECEE], w(m, 0xECEF)) if m[0xECF1] else m[0xECED], (st.bomb_time, st.blast_x, st.blast_y) if st.blast else st.bomb_time)
    for i in range(12):
        a, o = 0xEA8E + 30 * i, st.t[i]
        n = m[a]
        cmp('thing %d' % i, n, o.n)
        if not n or n != o.n:
            continue
        cmp('thing %d (%02x)' % (i, n), [m[a + 1], w(m, a + 2)], [o.x, o.y])
        fresh = o.pic == 0 and (n & 0x7F) >= 0x18
        if not fresh:
            cmp('thing %d (%02x) picture' % (i, n), [pic(w(m, a + 4)), m[a + 6] & 1], [o.pic, o.face & 1])
        if i < 4 and i:
            continue
        cmp('thing %d (%02x) place' % (i, n), [m[a + 7], m[a + 8], w(m, a + 9), m[a + 11], m[a + 12], w(m, a + 13), m[a + 15], w(m, a + 16)],
            [o.w, o.h, o.mark, o.flags, o.trig_x, o.trig_y, o.x0, o.y0])
        cmp('thing %d (%02x) state' % (i, n), [m[a + 24], m[a + 25], m[a + 26], w(m, a + 27), m[a + 29]], [o.a, o.b, o.y_low, o.vy, o.wait])
        if (n & 0x7F) >= 0x18 and (n & 0x7F) != 0x47 and o.a:
            cmp('thing %d (%02x) path' % (i, n), w(m, a + 22), o.path)
    a, b = bytes(m[0x6500:0x6500 + 1408]), bytes((u8 * 1408).in_dll(lib, 'cells'))
    if a != b:
        k = next(i for i in range(1408) if a[i] != b[i])
        out.append('cells differ from column %d row %d' % (k % 32, k // 32))
    a = [m[0xD7FD + 5 * i] >> 7 for i in range(365)]
    d = (u8 * 46).in_dll(lib, 'done')
    cmp('used marks', [i for i in range(365) if a[i]], [i for i in range(365) if d[i >> 3] >> (i & 7) & 1])
    h = (u8 * 64).in_dll(lib, 'heard')
    cmp('sounds', t.heard, [h[i] for i in range(u8.in_dll(lib, 'heard_count').value)])
    return out


def game(lib, seed, passes, seen):
    r = random.Random(seed)
    st = State.in_dll(lib, 'st')
    count = u8.in_dll(lib, 'heard_count')
    C.memset(C.addressof(st), 0, C.sizeof(st))
    C.memmove((u8 * 65536).in_dll(lib, 'memory'), bytes(orig.mem), 65536)
    C.memmove((u8 * 32).in_dll(lib, 'flag_runs'), bytes(orig.mem[0xF6C0:0xF6E0]), 32)
    st.bonus_time = orig.mem[0xE495]
    lib.rules_new()
    lib.rules_level()
    lib.rules_begin()
    t = Theirs()
    held = k = 0
    log = collections.deque(maxlen=5)
    for p in range(passes):
        count.value, t.heard = count.value * (p > 0), t.heard if p else []
        d = differences(t, lib, st)
        if d:
            print('game %d, pass %d, submap %04x row %d' % (seed, p, st.submap, st.row))
            print('  ' + '\n  '.join(d[:12]))
            print('  before: ' + '\n          '.join(log))
            return False
        count.value, t.heard = 0, []
        for o in st.t:
            seen['kinds'][o.n] += 1
        seen['submaps'].add(st.submap)
        for n in ('climbs', 'crawls', 'jumps', 'stick', 'falls', 'blast', 'timed'):
            seen['modes'][n] += getattr(st, n) != 0
        if r.random() < 0.006 and not st.falls:
            s = r.choice(SUBMAPS)
            i = SUBMAPS.index(s)
            ends = [w(orig.mem, q + 1) for q in SUBMAPS] + [0xC31C]
            rows = (ends[i + 1] - ends[i]) // 2
            row = r.randrange(0, max(8, rows - 24), 8)
            x, y = r.randrange(8, 224) & 0xFE, r.randrange(96, 200) & 0xF8 | 3
            if s in EXITS and r.random() < 0.5:
                row, x, y, k, held = EXITS[s] - 16, 220, 139, 1, 40
            m = t.m
            level = 0 if i < 6 else 1 if i < 13 else 2 if i < 25 else 3
            m[RICK + 1], m[RICK + 2], m[RICK + 3] = x, y, 0
            st.t[1].x, st.t[1].y = x, y
            st.level = m[0xE4AD] = level
            st.lives = m[0xA958] = r.randrange(1, 7)
            st.bullets = m[0xA976] = st.bombs = m[0xA967] = 6
            st.climbs = m[0xFD59] = 0
            lib.submap_enter(s, row)
            t.place(s, row)
            if held == 40:                  # no door in the way
                st.t[0].n = m[0xEA8E] = 0
        if not held:
            k = r.choice((1, 2, 1, 2, 1, 2, 9, 10, 9, 10, 8, 4, 5, 6, 16, 24, 20, 17, 18, 0, r.randrange(32)))
            held = r.choice((1, 2, 4, 8, 12, 20, 40))
        held -= 1
        clock = r.randrange(65536), r.randrange(65536)
        st.clock_low, st.clock_high = clock
        for a, v in zip((0xE462, 0xE464), clock):
            t.m[a], t.m[a + 1] = v & 255, v >> 8
        t.key = k
        log.append('k %02x x %d y %d row %d falls %d things %s' % (k, st.t[1].x, st.t[1].y, st.row, st.falls, ' '.join('%02x' % o.n for o in st.t)))
        t.frame()
        e = lib.rules_pass(k)
        seen['events'][e] += 1
        if e in (EV['DOWN'], EV['UP']):
            lib.rules_scroll(e)
            lib.rules_scroll(e)
            lib.rules_scrolled(e)
        elif e == EV['LEVEL']:
            seen['levels'].add(st.level)
            t.heard = [v for v in t.heard if v < 0x80 or v == 0x87]
            lib.rules_level()
        if t.over or e in (EV['OVER'], EV['WON']):
            if not t.over or t.won != (e == EV['WON']):
                print('game %d, pass %d: the end differs: original over %s won %s, ours event %d' % (seed, p, t.over, t.won, e))
                return False
            a, b = bytes(t.m[0xA9BE:0xA9C4]), bytes(st.score)
            if a != b:
                print('game %d: score at the end: original %s, ours %s' % (seed, a.hex(), b.hex()))
                return False
            return True
    return True


def fresh():
    return dict(kinds=collections.Counter(), submaps=set(), modes=collections.Counter(), events=collections.Counter(), levels=set())


def some(args):
    """The games of one process."""
    first, step, games, passes = args
    lib, seen, bad, out = build(), fresh(), 0, io.StringIO()
    with contextlib.redirect_stdout(out):
        for s in range(first, first + games, step):
            bad += not game(lib, s, passes, seen)
            if bad == 2:
                break
    return bad, seen, out.getvalue()


def main():
    a = [int(v) for v in sys.argv[1:]] + [None] * 3
    games, passes, first = a[0] or 48, a[1] or 1000, a[2] or 0
    jobs = min(games, int(os.environ.get('JOBS', 6)))
    seen, bad = fresh(), 0
    with multiprocessing.Pool(jobs) as pool:
        for b, some_seen, text in pool.imap_unordered(some, [(first + j, jobs, games - j, passes) for j in range(jobs)]):
            bad += b
            print(text, end='', flush=True)
            for k, v in some_seen.items():
                seen[k].update(v)
    print('%d games, %d differ. %d submaps, levels reached %s, events %s, modes %s' % (
        games, bad, len(seen['submaps']), sorted(seen['levels']), sorted(seen['events'].items()), dict(seen['modes'])))
    print('kinds seen:', ' '.join('%02x' % n for n in sorted(seen['kinds']) if n))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
