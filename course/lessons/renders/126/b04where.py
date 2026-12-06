"""Lesson 126, run b04: where its capture differs from the app as written, and why, by the README's height function.
    python3 b04where.py > b04where.out      (reads reference-b.png and b04-shadow-past-lamp.png beside it)"""
import math
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent
a = Image.open(HERE / 'reference-b.png').convert('RGB').load()
b = Image.open(HERE / 'b04-shadow-past-lamp.png').convert('RGB').load()
points = [(x, y) for y in range(8, 252) for x in range(420) if a[x, y] != b[x, y]]   # below the bar's 8 rows
print('texels of the map that differ:', len(points))
for name, keep in (('left of the lamp', lambda p: p[0] < 203), ('right of the lamp', lambda p: p[0] >= 203)):
    part = [p for p in points if keep(p)]
    xs = [p[0] for p in part]; ys = [p[1] for p in part]
    print('  %s: %d, x %d to %d, y %d to %d, centre (%.0f, %.0f)' % (name, len(part), min(xs), max(xs), min(ys), max(ys),
                                                                    sum(xs) / len(xs), sum(ys) / len(ys)))


def bump(x, z, cx, cz, h, w): return h * math.exp(-((x - cx) ** 2 + (z - cz) ** 2) / w)


def height(x, z):
    return (bump(x, z, -1.4, -0.5, 0.75, 0.30) + bump(x, z, 1.5, 0.8, 0.95, 0.40) + bump(x, z, 0.3, -1.5, 0.60, 0.20) +
            bump(x, z, -2.3, 1.2, 0.85, 0.50) + bump(x, z, 2.4, -1.3, 0.50, 0.25) +
            0.08 * math.sin(2.3 * x + 0.5) * math.cos(1.9 * z - 0.3))


print('the hills, each top found on a grid of 0.005 round its centre:')
for cx, cz in ((-1.4, -0.5), (1.5, 0.8), (0.3, -1.5), (-2.3, 1.2), (2.4, -1.3)):
    top = max(height(cx + i * 0.005, cz + j * 0.005) for i in range(-80, 81) for j in range(-80, 81))
    print('  (%.1f, %.1f): %.3f' % (cx, cz, top))
lamp = (-0.1, 0.75, 0.15); t = 7.0 / 420.0
for tx, ty in ((131, 101), (290, 174)):
    x = -3.5 + (tx + 0.5) * t; z = -126 * t + (ty + 0.5) * t; h = height(x, z)
    d = [lamp[0] - x, lamp[1] - h, lamp[2] - z]; reach = math.sqrt(sum(c * c for c in d)); d = [c / reach for c in d]
    s = 0.001
    while s < 100.0:
        q = (x + d[0] * s, h + d[1] * s, z + d[2] * s)
        if abs(q[0]) > 4 or abs(q[2]) > 4: print('  leaves the terrain'); break
        if height(q[0], q[2]) > q[1]: break
        s += 0.001
    print('texel (%d, %d): the ground at (%.2f, %.2f, %.2f); towards the lamp (%.3f, %.3f, %.3f), the lamp %.2f away;'
          % (tx, ty, x, h, z, d[0], d[1], d[2], reach))
    print('  going on, the ray meets the ground at (%.2f, %.2f, %.2f), %.2f from its start' % (q[0], q[1], q[2], s))
