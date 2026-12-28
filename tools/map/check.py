"""Decodes every item of map.json and writes what it finds to build/map/items/. It stops when
an item is out of the file, when two overlap, or when a table leads to something that is not
an item. Then it lists the bytes of the file that are in no item.

    python tools/map/check.py       needs Pillow and the original in original/
"""
import json
import os
import sys

from PIL import Image

sys.dont_write_bytecode = True
import orig                                                         # noqa: E402

OUT = os.path.join(orig.ROOT, 'build', 'map', 'items')
items = json.load(open(os.path.join(orig.ROOT, 'tools', 'map', 'map.json')))
data = orig.data
mem = {}                            # address: byte, from the pieces of the items
starts = {}
owner = [None] * len(data)


def fail(text):
    sys.exit('error: ' + text)


def word(a):
    return mem[a] | mem[a + 1] << 8


def inside(a, prefix, what):
    for i in items:
        first = int(i['address'], 16)
        if i['id'].startswith(prefix) and first <= a < first + i['length']:
            return i
    fail('%s leads to %04X, which is not in %s' % (what, a, prefix))


for i in items:
    got = b''
    for p in i['pieces']:
        if p['offset'] < 0 or p['offset'] + p['length'] > len(data):
            fail(i['id'] + ' is out of the file')
        for k in range(p['offset'], p['offset'] + p['length']):
            if owner[k]:
                fail('%s and %s overlap at %d' % (i['id'], owner[k], k))
            owner[k] = i['id']
        got += data[p['offset']:p['offset'] + p['length']]
    i['bytes'], i['length'] = got, len(got)
    if i['id'] != 'disk/loader':
        a = int(i['address'], 16)
        starts[a] = i
        mem.update({a + k: v for k, v in enumerate(got)})


def save(im, name):
    path = os.path.join(OUT, name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def bitmap(i):
    im = Image.new('1', (8 * i['width_bytes'], i['height']))
    for k, v in enumerate(i['bytes']):
        for b in range(8):
            im.putpixel((k % i['width_bytes'] * 8 + b, k // i['width_bytes']), v >> (7 - b) & 1)
    save(im, i['id'])


def sprite(i):
    im = Image.new('RGB', (24, 21), (90, 0, 120))
    for r in range(21):
        b = i['bytes'][6 * r:6 * r + 6]
        for c in range(24):
            d, k = (b[2], b[1], b[0])[c >> 3], (b[3], b[5], b[4])[c >> 3]
            if d >> (7 - c % 8) & 1:
                im.putpixel((c, r), (255, 255, 255))
            elif not k >> (7 - c % 8) & 1:
                im.putpixel((c, r), (0, 0, 0))
    save(im, i['id'])


def texts():
    for i in items:
        if i['kind'] != 'text':
            continue
        b = i['bytes']
        end = b.index(0xFE)
        for v in b[:end]:
            if v not in (0x20, 0xFF) and not 0x37 <= v < 0x37 + 42:
                fail('%s has a code %02X that is no letter' % (i['id'], v))
        signs = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ###,.?"
        os.makedirs(os.path.join(OUT, 'texts'), exist_ok=True)
        open(os.path.join(OUT, i['id'] + '.txt'), 'w').write(''.join('\n' if v == 0xFF else ' ' if v == 0x20 else signs[v - 0x37] for v in b[:end]) + '\n')


def maps():
    """Every submap, its ways and its marks, and what they lead to."""
    subs = [0xD55C + 7 * n for n in range(34)]
    marks = 0
    for n, s in enumerate(subs):
        blocks, way, mark = word(s + 1), word(s + 3), word(s + 5)
        i = starts.get(blocks)
        if not i or i['kind'] != 'blocks' or i['length'] % 8:
            fail('submap %d has no blocks' % n)
        inside(way, 'map/ways', 'submap %d' % n)
        while mem[way] != 0xFF:
            if mem[way] > 1 or word(way + 2) not in subs + [0xFFFF]:
                fail('a way of submap %d leads nowhere' % n)
            way += 5
        row = 0
        inside(mark, 'map/marks', 'submap %d' % n)
        while mem[mark] != 0xFF:
            kind = mem[mark + 1] & 0x7F
            if mem[mark] & 0xF8 < row or kind >= 0x47:
                fail('mark %04X of submap %d' % (mark, n))
            row = mem[mark] & 0xF8
            mark += 5
            marks += 1
        t = 'tiles%d/' % mem[s]
        gfx, col = (next(q['bytes'] for q in items if q['id'] == t + v) for v in ('pixels', 'colours'))
        im = Image.new('RGB', (256, i['length'] * 4))
        for k, b in enumerate(i['bytes']):
            for c in range(16):
                v = mem[0xC31C + 16 * b + c]
                a = col[v]
                rgb = [tuple((255 if a & 64 else 205) * (q >> z & 1) for z in (1, 2, 0)) for q in (a >> 3 & 7, a & 7)]
                for y in range(8):
                    for x in range(8):
                        im.putpixel((k % 8 * 32 + c % 4 * 8 + x, k // 8 * 32 + c // 4 * 8 + y), rgb[gfx[8 * v + y] >> (7 - x) & 1])
        save(im, 'map/submap%02d' % n)
    return marks


def kinds():
    for k in range(1, 0x47):
        a = 0xD31C + 8 * k
        p, q = word(a + 2), word(a + 4)
        if k < 4 or k in (0x16, 0x17):
            continue
        if k < 0x18:
            p = {0x6A80: 0x6BA4, 0x7080: 0x6C22}.get(p, p)
            if p not in starts or starts[p]['kind'] != 'sprite':
                fail('kind %02X has no picture' % k)
            continue
        inside(p, 'kinds/lists', 'kind %02X' % k)
        while mem[p] != 0xFF:
            if (mem[p] & 0x7F) > 54:
                fail('kind %02X has picture %d' % (k, mem[p] & 0x7F))
            p += 1
        inside(q, 'kinds/lists', 'kind %02X' % k)
        while mem[q] != 0xFF:
            q += 3
        inside(q, 'kinds/lists', 'the moves of kind %02X' % k)


def sounds():
    s = 0x5E00
    ends = set()
    for t in range(8):
        for v in range(3):
            p = word(s + 0xA8F + 6 * t + 2 * v) - 0xC000 + s
            inside(p, 'sound/lists', 'tune %d' % t)
            while mem[p] != 0xFF:
                if mem[p] == 0xFE:
                    p += 2
                    continue
                if mem[p] < 0x80:
                    n = mem[p]
                    ends.add(n)
                    q = (mem[s + 0xC4A + n] | mem[s + 0xC81 + n] << 8) - 0xC000 + s
                    inside(q, 'sound/player', 'pattern %d' % n)
                p += 1
    return len(ends)


for i in items:
    if i['kind'] == 'bitmap':
        bitmap(i)
    elif i['kind'] == 'sprite':
        sprite(i)
for s in range(2):
    r = next(i['bytes'] for i in items if i['id'] == 'tiles%d/flags' % s)
    if sum(r[::2]) != 256:
        fail('the flags of set %d are for %d tiles' % (s, sum(r[::2])))
texts()
marks = maps()
kinds()
patterns = sounds()
print('%d items, %d marks, %d patterns in use: no error' % (len(items), marks, patterns))

print('In no item:')
a = 0
while a < len(data):
    if owner[a]:
        a += 1
        continue
    b = a
    while b < len(data) and not owner[b]:
        b += 1
    v = data[a:b]
    t, r = (a - 0x100) // 0x1300, (a - 0x100) % 0x1300
    what = 'the header of a track' if b - a == 256 and v[:10] == b'Track-Info' else 'zeros' if not any(v) else ''
    if what != 'the header of a track':
        at = [k for k in range(orig.FIRST, 0x10000) if orig.where(k) == a] if t >= 20 else []
        print('  %6d to %6d  %s %s' % (a, b - 1, 'address %04X' % at[0] if at else 'track %d' % t if a > 255 else 'the header of the disk', what))
    a = b
