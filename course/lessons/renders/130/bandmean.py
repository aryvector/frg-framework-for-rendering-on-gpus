#!/usr/bin/env python3
"""Lesson 130: the value of every region check of an app's spec on a capture, worked out as shadertool does
(shadertool/src/ShaderCheck.cpp: the region from (x, y) up to, not including, (x1, y1); a pixel's brightness
(r + g + b) / (3 x 255); the mean, or the spread, the standard deviation). shadertool prints a region's value only
when the check fails; this prints it for a check that passes too.

    python3 bandmean.py > bandmean.out      (the two reference captures beside this file)"""
import math
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent
SPECS = Path('/home/you/gpud-course/Apps')

for app in ('a', 'b'):
    capture = HERE / f'reference-{app}.png'
    image = Image.open(capture).convert('RGB')
    px = image.load()
    print(f'{capture.name}, every region check of Apps/130{app}/expected.spec')
    lines = (SPECS / f'130{app}' / 'expected.spec').read_text().splitlines()
    for k, line in enumerate(lines):
        w = line.split()
        if not w or w[0] != 'region':
            continue
        x, y, x1, y1 = map(int, w[1:5])
        kind = w[5]
        title = next(l[6:] for l in lines[k + 1:] if l.startswith('title '))
        v = [sum(px[i, j]) / (3 * 255) for j in range(y, y1) for i in range(x, x1)]
        mean = sum(v) / len(v)
        value = mean if kind == 'mean' else math.sqrt(max(0.0, sum(t * t for t in v) / len(v) - mean * mean))
        print(f'  {title}\n    region ({x}, {y}) to ({x1}, {y1}): {kind} {value:.4f}, the band {w[6]} to {w[7]}')
