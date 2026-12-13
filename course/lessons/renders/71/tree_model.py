#!/usr/bin/env python3
# Reads appvariants.py, the maintainer's, which holds lines of the lesson's answer and is not in your copy: this script does not run as it is. What it printed is tree_model.out, beside it.
"""Lesson 71, App A: Step 5's reading of the tree's race, tested against the pictures.

    python tree_model.py > tree_model.out

App A's scene is worked out again here, in numpy, from its README's rules (the hash, the sky, the sun, the houses, the
sea), stored as half floats as the hdr image stores it, and measured as the meter measures it. Each tile's sum and the
mean are then worked out two ways: the whole tree, every entry added (App A as it is); and the reading of Step 5's
figure for the tree with no barrier at the end of its rounds: the first subgroup, lanes 0 to 7, runs every round before
any other runs one, so lane 0 ends with entries l, l + 8, l + 16, l + 32, l + 64 and l + 128 of lanes l = 0 to 7, 48 of
the 256. From each, the pixels the checks read, exposed and encoded as expose.comp does, are compared with the
pictures App A made: renders/reference-a.png (every barrier) and renders/reference-a-tree.png (--mistake tree), both
written by appvariants.py."""
from pathlib import Path
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
N = 512
M32 = np.uint64(0xFFFFFFFF)


def hash32(x):
    x = np.asarray(x, dtype=np.uint64) & M32
    x ^= x >> np.uint64(16); x = (x * np.uint64(0x7feb352d)) & M32
    x ^= x >> np.uint64(15); x = (x * np.uint64(0x846ca68b)) & M32
    x ^= x >> np.uint64(16)
    return x


def scene():
    y, x = np.mgrid[0:N, 0:N]
    cx, cy = x + 0.5, y + 0.5
    light = np.zeros((N, N, 3))
    d = np.hypot(cx - 300.0, cy - 236.0)
    h = cy / 330.0
    top, horizon = np.array([0.010, 0.014, 0.050]), np.array([0.90, 0.36, 0.12])
    sky = top + (horizon - top) * (h ** 3)[..., None] + np.array([1.6, 0.7, 0.25]) * np.exp(-d / 40.0)[..., None]
    sky[d < 22.0] = [40.0, 30.0, 16.0]
    house = (x // 32).astype(np.uint64)
    roof = 330.0 - 16.0 - (hash32(house + 71) % 40).astype(float)
    inside = cy > roof
    ix, iy = x % 32, 329 - y
    glass = (ix % 8 >= 2) & (ix % 8 < 6) & (iy % 8 >= 2) & (iy % 8 < 6) & (iy > 4)
    window = (iy // 8) * 4 + ix // 8
    lit = glass & (hash32(house * 64 + window.astype(np.uint64)) % 3 == 0)
    sky[inside] = [0.020, 0.016, 0.030]
    sky[inside & lit] = [3.0, 1.9, 0.8]
    e = np.clip((cy - 330.0) / (N - 330.0), 0, None)   # the sea's rows; 0 in the sky's, which the sea does not use
    near, far = np.array([0.20, 0.08, 0.05]), np.array([0.006, 0.010, 0.030])
    sea = near + (far - near) * np.sqrt(e)[..., None]
    path = np.exp(-np.abs(cx - 300.0) / (14.0 + 60.0 * e))
    dash = hash32((y // 2).astype(np.uint64) * 977 + ((x + 7 * y) // 14).astype(np.uint64))
    ripple = np.where(dash % 5 < 2, 1.0, 0.15)
    sea = sea + np.array([5.0, 3.2, 1.4]) * (path * ripple * (1.0 - 0.6 * e))[..., None]
    light = np.where((cy < 330.0)[..., None], sky, sea)
    return light.astype(np.float16).astype(np.float64)   # hdr is R16G16B16A16_SFLOAT


def tree(values, race):
    """The sum of 256 values as the meter's tree gives it: all of them, or the 48 the race leaves lane 0."""
    if not race:
        return values.sum(axis=-1)
    lanes = np.arange(8)
    pick = np.concatenate([lanes + k for k in (0, 8, 16, 32, 64, 128)])
    return values[..., pick].sum(axis=-1)


def encode(l):
    return np.where(l <= 0.0031308, l * 12.92, 1.055 * np.power(l, 1 / 2.4) - 0.055)


def stored(l):
    return np.round(np.clip(encode(l), 0, 1) * 255).astype(int)


def main():
    light = scene()
    logl = np.log(1e-4 + light @ np.array([0.2126, 0.7152, 0.0722]))
    # Level 0's values: tile g = (g % 16, g / 16) of 32 x 32; lane i = 2 x 2 pixels at 2 x (i % 16, i / 16).
    blocks = logl.reshape(16, 32, 16, 32).transpose(0, 2, 1, 3)              # tile y, tile x, row, column
    lanes = blocks.reshape(16, 16, 16, 2, 16, 2).sum(axis=(3, 5))           # tile y, tile x, lane y, lane x
    lanes = lanes.reshape(256, 256)                                          # tile g = ty * 16 + tx, lane i = ly * 16 + lx
    print('App A worked out again from its README, against its two pictures; each value as stored, r g b')
    for name, race, png in (('every barrier', False, 'reference-a.png'), ('--mistake tree', True, 'reference-a-tree.png')):
        tiles = tree(lanes, race)
        mean = tree(tiles[None, :], race)[0] / (N * N)
        exposure = 0.18 / np.exp(mean)
        picture = np.asarray(Image.open(HERE / png).convert('RGB')).astype(int)
        print(f'{name}: mean of log luminance {mean:.4f}, exposure {exposure:.3f}')
        sky = stored(1.0 - np.exp(-exposure * light[40, 100]))
        print(f'  sky (100, 40):        model {sky[0]:3d} {sky[1]:3d} {sky[2]:3d}   picture {picture[40, 100][0]:3d} '
              f'{picture[40, 100][1]:3d} {picture[40, 100][2]:3d}')
        worst = 0
        for ty in range(16):
            for tx in range(16):
                grey = stored(np.array([1.0 - np.exp(-exposure * np.exp(tiles[ty * 16 + tx] / 1024.0))]))[0]
                seen = picture[403 + 6 * ty, 403 + 6 * tx][0]
                worst = max(worst, abs(int(grey) - int(seen)))
                if (tx, ty) in ((0, 0), (8, 6), (15, 15)):
                    print(f'  inset square ({tx}, {ty}): model {grey:3d}           picture {seen:3d}')
        print(f'  all 256 squares of the inset: the largest difference, model to picture, {worst}')


if __name__ == '__main__':
    main()
