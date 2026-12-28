"""The memory of the original as the running game has it, from the disk file.

mem      64K, with the block of the disk at its address
where(a) the offset in the file of the byte at address a, or None
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAME = 'Rick Dangerous.dsk'
data = open(os.path.join(ROOT, 'original', NAME), 'rb').read()

FIRST = 0x5E00
LENGTH = 41472
START = 0xAB4D
TRACK = 4608                    # bytes of data in a track


def track(t):
    """The offset of the first sector of a track. The sectors are in order."""
    return 0x100 + 0x1300 * t + 0x100


def where(a):
    n = a - FIRST
    return track(20 + n // TRACK) + n % TRACK if 0 <= n < LENGTH else None


mem = bytearray(65536)
for _a in range(FIRST, FIRST + LENGTH, TRACK):
    mem[_a:_a + TRACK] = data[where(_a):where(_a) + TRACK]
