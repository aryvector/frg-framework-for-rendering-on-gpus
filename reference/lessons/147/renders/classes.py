#!/usr/bin/env python3
"""classes.py PNG...: App A's classes, counted in each capture's bottom-right panel (valid (0.15, 0.4, 0.2),
disoccluded (0.95, 0.15, 0.65), off-screen (1.0, 0.8, 0.2), each channel within 2 of 255), and the colours of its
motion vectors' panel; App B's three panels compared, for a capture three panels wide."""
import sys
import numpy as np
from PIL import Image

for path in sys.argv[1:]:
    a = np.asarray(Image.open(path).convert('RGB')).astype(int)
    h, w, _ = a.shape
    name = path.rsplit('/', 1)[-1]
    if w == 3 * h:
        L, M, R = a[:, :h], a[:, h:2 * h], a[:, 2 * h:]
        print(f'{name}: left and middle panels differ in {int((L != M).any(axis=2).sum())} pixels, '
              f'middle and right in {int((M != R).any(axis=2).sum())}')
        continue
    m = a[h // 2:, w // 2:]
    count = lambda c: int((np.abs(m - np.array(c) * 255).max(axis=2) <= 2).sum())
    v, d, o = count((0.15, 0.4, 0.2)), count((0.95, 0.15, 0.65)), count((1.0, 0.8, 0.2))
    motion = a[:h // 2, w // 2:].reshape(-1, 3)
    colours = len({tuple(c) for c in motion})
    few = ': ' + ', '.join(str(c) for c in sorted({tuple(int(x) for x in c) for c in motion})) if colours <= 8 else ''
    print(f'{name}: valid {v}, disoccluded {d}, off-screen {o}, of {m.shape[0] * m.shape[1]}; '
          f'the motion panel has {colours} colours{few}')
