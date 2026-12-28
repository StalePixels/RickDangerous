"""Looks for the original in what goes out: the NEX and every file that git would take. Any 12
bytes in a row of the game's block are a find, unless they are all the same or a pattern of the
two or three values that empty data has.

    python test/leaks.py [NEX]        default: the release
"""
import os
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig                                                         # noqa: E402

RUN = 12
block = bytes(orig.mem[orig.FIRST:])
runs = {}
for at in range(len(block) - RUN):
    b = block[at:at + RUN]
    if len(set(b)) > 4:
        runs.setdefault(b, at + orig.FIRST)
signs = '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ###,.?'
texts = ''.join(signs[v - 0x37] if 0x37 <= v < 0x37 + 42 else ' ' for v in orig.mem[0xE4E5:0xEA8D])
words = {' '.join(texts.split()[i:i + 5]).encode() for i in range(len(texts.split()) - 4)}

nex = sys.argv[1] if len(sys.argv) > 1 else os.path.join(TOP, 'build', 'release', 'RickDangerous.nex')
listed = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], cwd=TOP, stdout=subprocess.PIPE, text=True, check=True).stdout.split('\n')
files = [nex] + [os.path.join(TOP, f) for f in listed if f and os.path.isfile(os.path.join(TOP, f))]
bad = 0
for f in files:
    data = open(f, 'rb').read()
    found = [(at, runs[data[at:at + RUN]]) for at in range(len(data) - RUN) if data[at:at + RUN] in runs]
    said = [w for w in words if len(w) > 14 and w in data.upper()]
    if found or said:
        bad += 1
        print(os.path.relpath(f, TOP), ' '.join('%d: %04X' % v for v in found[:6]), said[:3])
print('%d files, %d with something of the original' % (len(files), bad))
sys.exit(bad != 0)
