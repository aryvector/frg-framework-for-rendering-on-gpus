#!/usr/bin/env python3
"""From groups.png: a magnified corner (each subgroup its own colour), a map of the subgroups with fewer than the full
count of lanes, and the counts. Usage: lanes.py groups.png corner.png partial.png"""
import sys
from collections import Counter
from PIL import Image
im = Image.open(sys.argv[1]).convert('RGBA'); w, h = im.size; px = im.load()
lanes = Counter(px[x, y][3] for x in range(w) for y in range(h))
print('pixels by active lanes in their subgroup:\n    ' + ', '.join(f'{k}: {v}' for k, v in sorted(lanes.items())))
full = max(lanes)
print(f'pixels in a subgroup with fewer than {full} lanes: {sum(v for k, v in lanes.items() if k < full)} of {w * h}')
corner = im.crop((0, 0, 32, 16)).convert('RGB').resize((32 * 16, 16 * 16), Image.NEAREST)
corner.save(sys.argv[2])
part = Image.new('RGB', (w, h))
pp = part.load()
for y in range(h):
    for x in range(w):
        pp[x, y] = (230, 230, 230) if px[x, y][3] == full else (200, 40, 40)
part.resize((w * 2, h * 2), Image.NEAREST).save(sys.argv[3])
