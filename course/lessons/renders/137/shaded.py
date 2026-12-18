#!/usr/bin/env python3
# Reads reference-b.png, the maintainer's, which holds lines of the lesson's answer and is not in your copy: this script does not run as it is. What it printed is shaded.out, beside it.
"""App B's grain on the side away from the sun, which no check reads, beside the sunlit side's, which one does: the
spread (standard deviation) of each region's brightness, (r + g + b) / 3 / 255, as RunApps takes a spread. The regions
are those of Apps/137b/expected.spec. From this folder, with the finished App B's picture:
python shaded.py ..\\..\\images\\137-reference-b.png > shaded.out"""
import sys
import numpy as np
from PIL import Image

b = np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(np.float64).sum(axis=2) / 3.0 / 255.0
for name, (x0, y0, x1, y1) in [('left ball, cosine-weighted, shaded side', (180, 392, 196, 408)),
                               ('right ball, from the map, shaded side', (436, 392, 452, 408)),
                               ('right ball, from the map, sunlit side', (316, 392, 332, 408))]:
    r = b[y0:y1, x0:x1]
    print(f'{name}, ({x0}, {y0}) to ({x1}, {y1}): mean {r.mean():.4f}, spread {r.std():.4f}')
