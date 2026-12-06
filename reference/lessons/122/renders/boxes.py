#!/usr/bin/env python3
"""App B's height field, measured on a fine grid (the README's Height and Ground, in double precision): its steepest
slope over the ground's area, and how far the ground anywhere in a tile rises above the highest of the tile's 33 x 33
samples, against kMargin, 0.3.   python3 boxes.py > boxes.out"""
import numpy as np


def height(x, z):
    return 2.2 * np.sin(0.21 * x + 0.4) * np.cos(0.17 * z) + 1.1 * np.sin(0.43 * x - 0.31 * z + 1.3) + \
        0.45 * np.sin(0.9 * x + 0.83 * z)


def ground(x, z):
    return np.maximum(height(x, z), -1.2)


x, z = np.meshgrid(np.linspace(-36, 36, 4001), np.linspace(-60, 0, 3334))
gx = 2.2 * 0.21 * np.cos(0.21 * x + 0.4) * np.cos(0.17 * z) + 1.1 * 0.43 * np.cos(0.43 * x - 0.31 * z + 1.3) + \
    0.45 * 0.9 * np.cos(0.9 * x + 0.83 * z)
gz = -2.2 * 0.17 * np.sin(0.21 * x + 0.4) * np.sin(0.17 * z) - 1.1 * 0.31 * np.cos(0.43 * x - 0.31 * z + 1.3) + \
    0.45 * 0.83 * np.cos(0.9 * x + 0.83 * z)
print(f'steepest slope of the height field, on a 4001 x 3334 grid over x -36..36, z -60..0: {np.sqrt(gx**2 + gz**2).max():.4f}')
print(f'the ground under the lakes\' level -1.2: {100 * (height(x, z) < -1.2).mean():.1f} per cent of that grid')
worst = -1.0
for j in range(10):
    for i in range(12):
        x0, z0 = -36 + 6 * i, -60 + 6 * j
        u = np.arange(33) / 32 * 6
        top = ground(*np.meshgrid(x0 + u, z0 + u)).max()
        f = np.linspace(0, 6, 601)
        worst = max(worst, ground(*np.meshgrid(x0 + f, z0 + f)).max() - top)
print(f'the most any tile\'s ground (601 x 601 points) rises above its 33 x 33 samples\' highest: {worst:.4f} (kMargin 0.3)')
