"""Snapshots of the game at given frames, to build/look/.

    python test/next/look.py "FRAME ..." ["KEYS"] ["POKES"]      see events in lib.lua
"""
import os
import re
import shutil
import sys

import machine

at = sys.argv[1]
out = os.path.join(machine.TOP, 'build', 'look')
shutil.rmtree(out, ignore_errors=True)
os.makedirs(out)
last = max(int(v) for v in at.split())
text = machine.run('look.lua', last // 50 + 3, wall=100, SNAPS_AT=at, SNAPS=out, KEYS=sys.argv[2] if len(sys.argv) > 2 else '',
                   POKES=sys.argv[3] if len(sys.argv) > 3 else '')
print('\n'.join(v for v in text.splitlines() if re.match(r'frame|no key|.*rror|took', v)))
