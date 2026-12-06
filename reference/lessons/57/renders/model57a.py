#!/usr/bin/env python3
"""App 57a on the CPU, from its README's rules, with numpy: the sky, the sampling (linear, clamp to edge), the tile's
box of 13 x 13, the night and the glow. Compared with a capture of the app: model57a.py CAPTURE.png [seed stars glow]."""
import sys
import numpy as np

M = 0xFFFFFFFF
def Hash(v):
    state = (v * 747796405 + 2891336453) & M
    word = (((state >> ((state >> 28) + 4)) ^ state) * 277803737) & M
    return ((word >> 22) ^ word) & M

FIXED = [((14, 50), (1.0, 1.0, 1.0)), ((15, 70), (1.0, 0.85, 0.6)), ((19, 83), (0.6, 0.8, 1.0)), ((127, 76), (1.0, 1.0, 1.0))]
TINTS = [(0.7, 0.8, 1.0), (1.0, 1.0, 1.0), (1.0, 0.92, 0.7), (1.0, 0.7, 0.45)]

def sky(seed=57, stars=12, fixed=FIXED):
    s = np.zeros((128, 128, 3))
    random = []
    for y in range(128):
        for x in range(128):
            h = Hash(x + 128 * y + 16384 * seed)
            if h % 1000 < stars:
                u = ((h >> 10) & 255) / 255.0
                b = 0.2 + 0.8 * u * u
                s[y, x] = np.array(TINTS[(h >> 18) & 3]) * b
                random.append((x, y))
    for (x, y), c in fixed:
        s[y, x] = c
    return np.round(np.clip(s, 0, 1) * 255) / 255, random   # stored as UNORM bytes

def sample_rows(q, n=512, size=128):
    """For pixel coordinates q (any integers), the two texels and the weight of the second, clamped to the edge."""
    u = (q + 0.5) / n * size - 0.5
    i0 = np.floor(u).astype(int); a = u - i0
    return np.clip(i0, 0, size - 1), np.clip(i0 + 1, 0, size - 1), a

def picture(seed=57, stars=12, glow=4.0, n=512, R=6, fixed=FIXED):
    S, random = sky(seed, stars, fixed)
    q = np.arange(-R, n + R)
    x0, x1, ax = sample_rows(q, n); y0, y1, ay = sample_rows(q, n)
    rows = S[y0][:, x0] * (1 - ax)[None, :, None] + S[y0][:, x1] * ax[None, :, None]
    rows2 = S[y1][:, x0] * (1 - ax)[None, :, None] + S[y1][:, x1] * ax[None, :, None]
    sharp = rows * (1 - ay)[:, None, None] + rows2 * ay[:, None, None]       # (n + 2R) x (n + 2R) x 3
    c = np.cumsum(np.cumsum(np.pad(sharp, ((1, 0), (1, 0), (0, 0))), 0), 1)
    k = 2 * R + 1
    box = (c[k:, k:] - c[:-k, k:] - c[k:, :-k] + c[:-k, :-k]) / (k * k)    # n x n
    t = np.arange(n) / (n - 1)
    night = (np.array([4, 6, 20])[None, :] * (1 - t)[:, None] + np.array([24, 12, 44])[None, :] * t[:, None]) / 255
    out = night[:, None, :] + sharp[R:R + n, R:R + n] + glow * box
    return np.round(np.clip(out, 0, 1) * 255).astype(int), S, random

if __name__ == '__main__':
    from PIL import Image
    args = [float(a) for a in sys.argv[2:]]
    seed, stars, glow = (int(args[0]) if args else 57), (int(args[1]) if len(args) > 1 else 12), (args[2] if len(args) > 2 else 4.0)
    want, _, _ = picture(seed, stars, glow)
    got = np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(int)
    d = np.abs(got - want).max(axis=2)
    print(f'model57a, seed {seed}, stars {stars}, glow {glow}: of {d.size} pixels, {int((d == 0).sum())} the same, '
          f'{int((d == 1).sum())} one level apart, {int((d > 1).sum())} more; the most: {int(d.max())}')
