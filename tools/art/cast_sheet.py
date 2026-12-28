"""Draws the cast, 4 times as large, to build/art/cast.png: the original above, ours below."""
from cast import *

if __name__ == '__main__':
    W, H = 14, 4
    o = Image.new('RGB', (W * 26, H * 47), (28, 36, 40))
    for n in range(1, COUNT + 1):
        x, y = (n - 1) % W * 26 + 1, (n - 1) // W * 47 + 1
        src, out = plain(n), painted(n)
        pal = GROUPS[group(n)][1]
        for r in range(21):
            for c in range(24):
                if src[r][c]:
                    o.putpixel((x + c, y + r), (255, 255, 255) if src[r][c] == 15 else (0, 0, 0))
                if out[r][c]:
                    o.putpixel((x + c, y + r + 22), rgb24(pal[out[r][c]]))
    os.makedirs(os.path.join(TOP, 'build/art'), exist_ok=True)
    o.resize((o.width * 5, o.height * 5), 0).save(os.path.join(TOP, 'build/art/cast.png'))
