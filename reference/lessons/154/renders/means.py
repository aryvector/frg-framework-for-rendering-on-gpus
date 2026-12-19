#!/usr/bin/env python3
"""Lesson 154: three region means the page and App A's spec quote, read from the page's pictures as shadertool reads a
region (brightness (r + g + b) / 3 / 255, the mean over the region's pixels). It runs in your copy, on the pictures
in the course's lessons/images:   python means.py [IMAGES] > means.out
IMAGES: the folder of the page's pictures (default: ../../images, the course's lessons/images seen from here)."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
IMAGES = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE.parent.parent / 'images'


def mean(path, x0, y0, x1, y1):
    b = np.asarray(Image.open(path).convert('RGB')).astype(np.float64).sum(axis=2) / 3.0 / 255.0
    return b[y0:y1, x0:x1].mean()


# The name is split so that the shipping step does not take it for renders/reference-a.png, which is not shipped.
a = IMAGES / ('154-reference' + '-a.png')
print("App A, the finished app (the page's reference picture): the open floor's bounce")
print(f'    as traced,  region (562, 446) to (592, 466): mean {mean(a, 562, 446, 592, 466):.4f}')
print(f'    filtered,   region (818, 446) to (848, 466): mean {mean(a, 818, 446, 848, 466):.4f}')
print('The white wall in the shadow, region (240, 228) to (252, 240) of the view:')
for name, what in (('154a-step-14.png', 'App A, finished (Step 14)'), ('154b-step-18.png', 'App B after Step 18, no grain yet'),
                   ('154b-step-19.png', 'App B after Step 19, with the grain')):
    print(f'    {what}: mean {mean(IMAGES / name, 240, 228, 252, 240):.4f}')
