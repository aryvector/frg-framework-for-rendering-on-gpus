#!/usr/bin/env python3
"""regions.py SPEC PNG (copied from Lesson 152): the value of every region check of SPEC in the picture PNG, taken as shadertool takes it
(brightness (r + g + b) / 3 / 255; the mean, or the standard deviation of the region's pixels), in the spec's order,
on one line: 'regions: mean 0.8732 [0.85, 0.9], spread 0.0122 [0, 0.025] ...'."""
import sys
import numpy as np
from PIL import Image

b = np.asarray(Image.open(sys.argv[2]).convert('RGB')).astype(np.float64).sum(axis=2) / 3.0 / 255.0
out = []
for line in open(sys.argv[1]):
    w = line.split()
    if len(w) == 8 and w[0] == 'region':
        x0, y0, x1, y1 = map(int, w[1:5])
        r = b[y0:y1, x0:x1]
        v = r.mean() if w[5] == 'mean' else r.std()
        out.append(f'{w[5]} {v:.4f} [{w[6]}, {w[7]}]')
print('regions: ' + ', '.join(out))
