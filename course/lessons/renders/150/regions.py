#!/usr/bin/env python3
"""regions.py SPEC PNG: the value of every region and pixel check of SPEC in the picture PNG, taken as shadertool takes
it (brightness (r + g + b) / 3 / 255; the mean, or the standard deviation of the region's pixels; a pixel's red, green
and blue), in the spec's order, on one line: 'regions: mean 0.8732 [0.85, 0.9], spread 0.0122 [0, 0.025], pixel
(532, 236) 26 191 64 ...'."""
import sys
import numpy as np
from PIL import Image

rgb = np.asarray(Image.open(sys.argv[2]).convert('RGB')).astype(np.float64)
b = rgb.sum(axis=2) / 3.0 / 255.0
out = []
for line in open(sys.argv[1]):
    w = line.split()
    if len(w) == 8 and w[0] == 'region':
        x0, y0, x1, y1 = map(int, w[1:5])
        r = b[y0:y1, x0:x1]
        v = r.mean() if w[5] == 'mean' else r.std()
        out.append(f'{w[5]} {v:.4f} [{w[6]}, {w[7]}]')
    elif len(w) >= 3 and w[0] == 'pixel':
        x, y = int(w[1]), int(w[2])
        out.append(f'pixel ({x}, {y}) ' + ' '.join(str(int(c)) for c in rgb[y, x]))
print('regions: ' + ', '.join(out))
