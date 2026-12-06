#!/usr/bin/env python3
"""App A's picture worked out on the CPU, from the README's rules, and compared with a capture of the app:
    python3 model63a.py CAPTURE [frame]
The frame is the captured one (RunApps runs --frames 4: frame 3). The centres are worked out as Mosaic.cpp does, in
32-bit floats, then rounded to whole pixels, so every test below is exact. Prints the circles, a few tiles' counts, and
how many pixels differ from the capture."""
import sys
import numpy as np
from PIL import Image

W = H = 512
RADIUS, SPREAD, SPIN = 150.0, 80.0, 20.0
frame = int(sys.argv[2]) if len(sys.argv) > 2 else 3
f32 = np.float32
circles = []
for k in range(3):
    degrees = f32(SPIN) * f32(frame) + f32(120.0) * f32(k)
    a = degrees * f32(3.14159265) / f32(180.0)
    circles.append((float(np.round(f32(W / 2) + f32(SPREAD) * np.sin(a, dtype=f32))),
                    float(np.round(f32(H / 2) - f32(SPREAD) * np.cos(a, dtype=f32))), RADIUS))
# Each tile's 64 points, the middles of its blocks of 2 x 2 pixels, against each circle.
counts = np.zeros((H // 16, W // 16, 3), np.int64)
for ty in range(H // 16):
    for tx in range(W // 16):
        for gy in range(8):
            for gx in range(8):
                px, py = tx * 16 + gx * 2 + 1, ty * 16 + gy * 2 + 1
                for k, (cx, cy, r) in enumerate(circles):
                    counts[ty, tx, k] += (px - cx) ** 2 + (py - cy) ** 2 <= r * r
grout = np.array([0.16, 0.16, 0.19])
picture = np.zeros((H, W, 3))
for y in range(H):
    for x in range(W):
        picture[y, x] = grout if x % 16 == 0 or y % 16 == 0 else counts[y // 16, x // 16] / 64.0
picture = np.floor(picture * 255 + 0.5).astype(np.int64)
capture = np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(np.int64)
differ = int((np.abs(capture - picture).max(axis=2) > 0).sum())
centres = ', '.join(f'({cx:.0f}, {cy:.0f})' for cx, cy, _ in circles)
print(f'App A, frame {frame}: circles of radius {RADIUS:.0f} at {centres}')
r, g, b = (int(v) for v in counts[29, 12])
print(f'tile (12, 29): {r}, {g} and {b} of its 64 points in the red, green and blue circles')
print(f'pixels of the CPU\'s picture that differ from the capture: {differ} of {W * H}')
