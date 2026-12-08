#!/usr/bin/env python3
"""Lesson 62, App B: the field counted again on the CPU, in Python, from the README's rules (the hash, the chance, the
tiles), and each of the 56 diamonds' middle pixels in the finished app's capture (reference-b.png) compared with the
ramp at the CPU's count, mixed in light and encoded as an _SRGB image stores it.
reference-b.png is not in your copy: it is the maintainer's capture of the finished App B; counts.out is what it gave.
    python counts.py > counts.out"""
from pathlib import Path
from PIL import Image

M = 0xFFFFFFFF
def hash3(x, y, z):
    h = ((x * 0x8DA6B343) & M) ^ ((y * 0xD8163841) & M) ^ ((z * 0xCB1AB31F) & M)
    h ^= h >> 16; h = (h * 0x7FEB352D) & M
    h ^= h >> 15; h = (h * 0x846CA68B) & M
    h ^= h >> 16
    return h

SPOTS = [(120, 140, 150), (390, 110, 110), (300, 340, 170)]
def chance(x, y):
    c = 2048
    for sx, sy, r in SPOTS:
        inside = r * r - ((x - sx) ** 2 + (y - sy) ** 2)
        if inside > 0: c += (inside * 256 // (r * r)) * 240
    return min(c, 65535)

def decode(s): return s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055) ** 2.4
def encode(l): return l * 12.92 if l <= 0.0031308 else 1.055 * l ** (1 / 2.4) - 0.055
STOPS = [[decode(((h >> k) & 255) / 255) for k in (16, 8, 0)] for h in (0x1B1A3A, 0x5E2A7E, 0xC23B5B, 0xF2903E, 0xF9E88B)]
def ramp(t):
    x = min(max(t, 0.0), 1.0) * 4; i = min(int(x), 3); f = x - i
    return tuple(round(encode(STOPS[i][c] * (1 - f) + STOPS[i + 1][c] * f) * 255) for c in range(3))

counts = [0] * 56
for y in range(448):
    for x in range(512):
        if (hash3(x, y, 62) & 0xFFFF) < chance(x, y): counts[(y // 64) * 8 + x // 64] += 1
image = Image.open(Path(__file__).resolve().parent / 'reference-b.png').convert('RGB')
print('the CPU\'s counts, seed 62, tile row by tile row:')
for j in range(7): print('  ' + ' '.join(f'{counts[j * 8 + i]:4d}' for i in range(8)))
worst = 0
for i in range(56):
    want, got = ramp(counts[i] / 4096), image.getpixel(((i % 8) * 64 + 32, (i // 8) * 64 + 32))
    worst = max(worst, max(abs(a - b) for a, b in zip(want, got)))
for i in (0, 44):
    print(f'tile {i}: {counts[i]} full, t = {counts[i] / 4096:.3f}, the ramp {ramp(counts[i] / 4096)}, the capture '
          f'{image.getpixel(((i % 8) * 64 + 32, (i // 8) * 64 + 32))}')
print(f'all {sum(counts)} full cells; the 56 diamonds\' middles against the ramp at the CPU\'s counts: at most {worst} apart')
