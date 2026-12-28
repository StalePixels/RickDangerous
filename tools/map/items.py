"""Writes tools/map/map.json: every item of the original with its place in the file."""
import json
import os
import sys

sys.dont_write_bytecode = True
import orig                                                         # noqa: E402

m = orig.mem
items = []


def word(a):
    return m[a] | m[a + 1] << 8


def pieces(a, n):
    out = []
    while n:
        k = min(n, orig.TRACK - (a - orig.FIRST) % orig.TRACK)
        out.append({'file': 1, 'offset': orig.where(a), 'length': k})
        a, n = a + k, n - k
    return out


def item(id, kind, a, n, by, **more):
    items.append(dict({'id': id, 'kind': kind, 'pieces': pieces(a, n), 'address': '0x%04X' % a, 'used_by': by}, **more))


item('sound/notes', 'words', 0x5E00, 0xAA, 'the player, at 0xC000 in bank 1')
item('sound/player', 'code', 0x5EAA, 0xA8F - 0xAA, 'the interrupt. It runs at 0xC000 in bank 1', patterns_inside='0xC6E5 to 0xCA8E')
item('sound/lists', 'tune', 0x5E00 + 0xA8F, 0xC4A - 0xA8F, 'the player: 8 tunes of 3 tracks, then their lists')
item('sound/patterns', 'table', 0x5E00 + 0xC4A, 0xCB8 - 0xC4A, 'the player: 55 places of patterns, low bytes, then high bytes; chords from 0xCCB8')
item('sound/shapes', 'table', 0x5E00 + 0xCB8, 80, 'the player: 8 shapes of 10 bytes')
item('sound/effects', 'table', 0x5E00 + 0xD08, 156, 'the player: 12 effects of 13 bytes')
item('cast/crate', 'sprite', 0x6BA4, 126, 'copied to 0x6A80 at the start')
item('cast/jewel', 'sprite', 0x6C22, 126, 'copied to 0x7080 at the start')
item('buffers/first', 'work', 0x6CA0, 0x7100 - 0x6CA0, 'the screen code: what changed in each cell')
for s, (g, a) in enumerate(((0x7100, 0x7900), (0x7A00, 0x8200))):
    item('tiles%d/pixels' % s, 'bitmap', g, 2048, 'the screen code', width_bytes=1, height=2048)
    item('tiles%d/colours' % s, 'table', a, 256, 'the screen code: an attribute for each tile')
item('buffers/vectors', 'work', 0x8300, 257, 'the interrupt: the start writes 0xFE here')
for n in range(1, 55):
    item('cast/p%02d' % n, 'sprite', 0x8383 + 126 * n, 126, 'the sprite code, from the kinds and the lists of pictures')
item('font/letters', 'bitmap', 0x9E95, 336, 'the text code: letter n is code n + 0x37', width_bytes=1, height=336)
CODE = [(0x9FED, 'sound'), (0xA103, 'keys'), (0xA215, 'interrupt'), (0xA239, 'screen'), (0xA2EC, 'sprites'), (0xA781, 'panel'), (0xA8BF, 'counts'),
        (0xAA8D, 'texts'), (0xAB4D, 'start'), (0xAB93, 'ways'), (0xAD01, 'again'), (0xAD5A, 'map'), (0xADB9, 'scroll')]
for i, (a, n) in enumerate(CODE):
    item('code/' + n, 'code', a, (CODE[i + 1][0] if i + 1 < len(CODE) else 0xAF64) - a, 'the main loop and the interrupt')
subs = [0xD55C + 7 * i for i in range(34)]
ends = [word(s + 1) for s in subs] + [0xC31C]
for i, s in enumerate(subs):
    item('map/blocks%02d' % i, 'blocks', ends[i], ends[i + 1] - ends[i], 'submap %d' % i, set=m[s])
item('map/block_tiles', 'table', 0xC31C, 4096, 'the map code: 256 blocks of 4 x 4 tiles')
item('kinds/table', 'table', 0xD31C, 0xD554 - 0xD31C, 'the rules: 71 kinds of thing, 8 bytes each')
item('map/submaps', 'table', 0xD554, 0xD64A - 0xD554, 'the rules: 8 bytes with no use, then 34 submaps of 7 bytes')
item('map/ways', 'table', 0xD64A, 0xD7FC - 0xD64A, 'the rules: from submap to submap, 5 bytes each, 0xFF at the end of a list')
last = word(subs[-1] + 5)
while m[last] != 0xFF:
    last += 5
last += 5
item('map/marks', 'table', 0xD7FC, last - 0xD7FC, 'the rules: the things of each submap, 5 bytes each')
item('kinds/lists', 'table', last, 0xE219 - last, 'the rules: lists of pictures and of moves')
item('code/game', 'code', 0xE219, 0xE4AD - 0xE219, 'the start')
item('levels/table', 'table', 0xE4AD, 0xE4E5 - 0xE4AD, 'the rules: the level now, then 5 levels of 11 bytes')
texts = [word(0xE4AE + 11 * i) for i in range(5)] + [0xE9FB]
for i in range(5):
    item('texts/level%d' % i, 'text', texts[i], texts[i + 1] - texts[i], 'the start of the level')
item('texts/title', 'text', 0xE9FB, 0xEA1B - 0xE9FB, 'the title')
item('texts/menu', 'text', 0xEA1B, 0xEA51 - 0xEA1B, 'the title')
item('texts/press', 'text', 0xEA51, 0xEA8E - 0xEA51, 'the title')
item('things/slots', 'work', 0xEA8E, 0xEBF7 - 0xEA8E, 'the rules: 12 things of 30 bytes, 0xFF')
item('code/rules', 'code', 0xEBF7, 0xF6C0 - 0xEBF7, 'the main loop')
item('tiles0/flags', 'runs', 0xF6C0, 16, 'the map code: what each tile does')
item('tiles1/flags', 'runs', 0xF6D0, 16, 'the map code: what each tile does')
item('code/rick', 'code', 0xF6E0, 0xFD54 - 0xF6E0, 'the main loop')
item('rick/state', 'work', 0xFD54, 25, 'the rules')
item('rick/pictures', 'table', 0xFD6D, 16, 'the rules: his pictures when he walks and crawls')
item('code/marks', 'code', 0xFD7D, 0xFEE8 - 0xFD7D, 'the map code')
item('code/interrupt', 'code', 0xFEFE, 32, 'the interrupt')
items.insert(0, {'id': 'disk/loader', 'kind': 'code', 'pieces': [{'file': 1, 'offset': orig.track(0), 'length': 512}], 'address': '0xFE00', 'used_by': 'the +3, from its menu'})

if __name__ == '__main__':
    path = os.path.join(orig.ROOT, 'tools', 'map', 'map.json')
    open(path, 'w').write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')
