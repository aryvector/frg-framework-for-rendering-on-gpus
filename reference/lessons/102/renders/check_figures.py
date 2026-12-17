#!/usr/bin/env python3
"""Lesson 102: does App A's rule, written again in Python (diagrams.py's street_code, and the street's shading as
street.frag works it out, at the rates emulated), give the picture the reference app drew (reference-a.png, from
appvariants.py)? Every pixel compared; and the tiles of each code counted.
    python3 check_figures.py > figures.out"""
import math, sys
from collections import Counter
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from diagrams import street_code, beam_texture, LAMP  # noqa: E402

HEIGHT = 260.0


def grain(p):
    return 0.5 * (math.sin(math.pi * (p[0] % 2)) + math.sin(math.pi * (p[1] % 2)))


def hash01(cx, cy):
    m = 0xFFFFFFFF
    h = ((cx * 0x8DA6B343) & m) ^ ((cy * 0xD8163841) & m)
    h ^= h >> 13
    h = (h * 0x5BD1E995) & m
    h ^= h >> 15
    return (h & 1023) / 1023


def unit(v):
    n = math.sqrt(sum(c * c for c in v))
    return [c / n for c in v]


def shade(p):
    row = math.floor(p[1] / 32)
    q = (p[0] + (row % 2) * 16, p[1])
    cell = (math.floor(q[0] / 32), math.floor(q[1] / 32))
    local = (q[0] - (cell[0] + 0.5) * 32, q[1] - (cell[1] + 0.5) * 32)
    albedo, n = [0.20, 0.19, 0.18], [0.0, 0.0, 1.0]
    if local[0] ** 2 + local[1] ** 2 < 14 * 14:
        s = 0.75 + 0.5 * hash01(*cell)
        albedo = [0.56 * s, 0.52 * s, 0.47 * s]
        n = unit([2 * 6 * local[0] / 196, 2 * 6 * local[1] / 196, 1])
    albedo = [a * (1 + 0.3 * grain(p)) for a in albedo]
    l = unit([LAMP[0] - p[0], LAMP[1] - p[1], HEIGHT])
    h = unit([l[0], l[1], l[2] + 1])
    b = beam_texture(math.hypot(p[0] - LAMP[0], p[1] - LAMP[1]) / LAMP[2])
    light = [b, 0.86 * b, 0.62 * b]
    nl = max(sum(x * y for x, y in zip(n, l)), 0.0)
    nh = max(sum(x * y for x, y in zip(n, h)), 0.0)
    moon = [0.16, 0.18, 0.26]
    return [min(max(round(((moon[i] + nl * light[i]) * albedo[i] + nh ** 32 * light[i] * 0.5) * 255), 0), 255)
            for i in range(3)]


def main():
    im = Image.open(HERE / 'reference-a.png').convert('RGB')
    off, worst = 0, 0
    for y in range(512):
        for x in range(512):
            code = street_code(x // 8, y // 8)
            w, h = 1 << ((code >> 2) & 3), 1 << (code & 3)
            p = ((math.floor((x + 0.5) / w) + 0.5) * w, (math.floor((y + 0.5) / h) + 0.5) * h)
            d = max(abs(a - b) for a, b in zip(shade(p), im.getpixel((x, y))))
            worst = max(worst, d)
            off += d > 2
    counts = Counter(street_code(tx, ty) for ty in range(64) for tx in range(64))
    print(f'App A: tiles at 1 x 1: {counts[0]}, at 2 x 1: {counts[4]}, at 2 x 2: {counts[5]}')
    print(f'App A: pixels of reference-a.png more than 2 levels from the rule worked out in Python: {off} of 262144; '
          f'the most: {worst}')


if __name__ == '__main__':
    main()
