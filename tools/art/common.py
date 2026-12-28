"""Shared by the programs that paint. A colour is three digits of 0 to 7: red, green, blue."""
import os
import sys

from PIL import Image

sys.dont_write_bytecode = True
TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig                                                         # noqa: E402


def parts(c):
    return c // 100, c // 10 % 10, c % 10


def rgb9(c):
    """The two bytes of a 9-bit colour."""
    r, g, b = parts(c)
    return bytes((r << 5 | g << 2 | b >> 1, b & 1))


def rgb8(c):
    """One byte, RRRGGGBB."""
    r, g, b = parts(c)
    return r << 5 | g << 2 | b >> 1


def rgb8_24(v):
    b = v << 1 & 6 | (v >> 1 | v) & 1
    return tuple(x * 255 // 7 for x in (v >> 5, v >> 2 & 7, b))


def rgb24(c):
    return tuple(x * 255 // 7 for x in parts(c))


def save(image, colours, name):
    """An 8-bit palette PNG in art/. colours are (r, g, b), from index 0."""
    flat = [v for c in colours for v in c]
    image.putpalette(flat + [0] * (768 - len(flat)))
    path = os.path.join(TOP, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.save(path, bits=8)
