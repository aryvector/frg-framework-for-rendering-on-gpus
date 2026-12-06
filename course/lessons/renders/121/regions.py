#!/usr/bin/env python3
"""Lesson 121, App A: the brightness and spread of the two regions the checks read, in the reference's capture
(reference-a.png, kept by appvariants.sh), worked out as shadertool works them out: each pixel's brightness
(r + g + b) / 3 / 255, then their mean and their standard deviation.  python3 regions.py > regions.out"""
from pathlib import Path
import statistics
from PIL import Image

here = Path(__file__).resolve().parent
image = Image.open(here / 'reference-a.png').convert('RGB')
for name, (x0, y0, x1, y1) in (('the near leaf', (82, 234, 90, 242)), ('the far leaf', (294, 232, 301, 240))):
    values = [sum(image.getpixel((x, y))) / 3 / 255 for y in range(y0, y1) for x in range(x0, x1)]
    print(f'{name}, region ({x0}, {y0}) to ({x1}, {y1}): mean brightness {statistics.mean(values):.4f}, '
          f'spread {statistics.pstdev(values):.4f}')
