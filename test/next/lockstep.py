"""The rules on the Next against the same rules on this computer: the game plays with keys by
chance, and each pass is done again here from the state before it.

    python test/next/lockstep.py [SEED] [SECONDS]
"""
import ctypes as C
import os
import sys

import machine

sys.path[:0] = [os.path.join(machine.TOP, 'test', 'rules'), os.path.join(machine.TOP, 'test')]
import rules                                                        # noqa: E402
from state import State                                             # noqa: E402

seed, seconds = (int(v) for v in (sys.argv[1:] + ['1', '90'][len(sys.argv) - 1:]))
log = os.path.join(machine.TOP, 'build', 'test', 'lockstep-%d.log' % seed)
os.makedirs(os.path.dirname(log), exist_ok=True)
print(machine.run('lockstep.lua', seconds, wall=55, LOG=log, SEED=seed, SIZE=C.sizeof(State)).splitlines()[-1:])

lib = rules.build()
st = State.in_dll(lib, 'st')
mem = bytes(rules.orig.mem)
C.memmove((C.c_uint8 * 65536).in_dll(lib, 'memory'), mem, 65536)
C.memmove((C.c_uint8 * 32).in_dll(lib, 'flag_runs'), mem[0xF6C0:0xF6E0], 32)
lines = [v.split() for v in open(log)]
os.remove(log)
E = rules.EV
size, bad, same, events = C.sizeof(State), 0, 0, {}


def tell(a, b):
    out = []
    for n, _ in State._fields_:
        if n == 't':
            for i in range(12):
                for q, _ in rules.State._fields_[0][1]._type_._fields_:
                    x, y = getattr(a.t[i], q), getattr(b.t[i], q)
                    if x != y:
                        out.append('t[%d].%s: Next %s, here %s' % (i, q, x, y))
        elif not n.startswith('clock'):
            x, y = getattr(a, n), getattr(b, n)
            x, y = (bytes(v).hex() if hasattr(v, '__len__') else v for v in (x, y))
            if x != y:
                out.append('%s: Next %s, here %s' % (n, x, y))
    return out


def load(text):
    return State.from_buffer_copy(bytes.fromhex(text))


built = None
for (_, keys, before, used), (_, _, after, _) in zip(lines, lines[1:]):
    s, want = load(before), load(after)
    C.memmove(C.addressof(st), bytes(s), size)
    C.memmove((C.c_uint8 * 46).in_dll(lib, 'done'), bytes.fromhex(used), 46)
    # The map and its flags are not in the log: they follow from the place.
    if built != (s.submap, s.row):
        lib.submap_enter(s.submap, s.row)
        C.memmove(C.addressof(st), bytes(s), size)
        built = s.submap, s.row
    st.clock_low, st.clock_high = want.clock_low, want.clock_high
    e = lib.rules_pass(int(keys, 16))
    if e in (E['DOWN'], E['UP']):
        lib.rules_scroll(e)
        lib.rules_scroll(e)
        lib.rules_scrolled(e)
        built = st.submap, st.row
    elif e == E['LEVEL']:
        lib.rules_level()
    events[e] = events.get(e, 0) + 1
    if e in (E['OVER'], E['WON']) or not want.lives:
        built = None
        continue
    d = tell(want, st)
    if d:
        bad += 1
        if bad < 4:
            print('pass %d, keys %s, event %d, submap %04x row %d:\n  ' % (same, keys, e, s.submap, s.row) + '\n  '.join(d[:12]))
        built = None
    else:
        same += 1
print('seed %d: %d passes the same, %d differ, events %s' % (seed, same, bad, events))
sys.exit(bad != 0 or same < 100)
