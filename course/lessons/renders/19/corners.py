#!/usr/bin/env python3
"""Part-full subgroups for shadertool's triangle with its two far corners moved to C, from groups.png drawn at 320 by 200.
The triangle's corners, in clip space: (-1, -1), (C, -1), (-1, C); its long edge is x + y = C - 1. For each part-full pixel,
its distance in pixels from the nearest of: the long edge, and the two lines from (-1, -1) to where the long edge crosses
x = 2 and y = 2 (twice the screen's size), when it does (C above 2); and, when there are those two lines, how many
part-full pixels are nearest the long edge and how many nearest one of the two lines. Usage: corners.py groups.png C"""
import math, sys
from PIL import Image
c = float(sys.argv[2])
px = Image.open(sys.argv[1]).convert('RGBA').load()
part = [(x + 0.5, y + 0.5) for x in range(320) for y in range(200) if 1 <= px[x, y][3] < 8]
P = lambda X, Y: ((X + 1) * 160.0, (Y + 1) * 100.0)                      # clip space to pixels, at 320 by 200
def seg(p, a, b):
    (ax, ay), (bx, by) = a, b; dx, dy = bx - ax, by - ay
    t = max(0.0, min(1.0, ((p[0] - ax) * dx + (p[1] - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(p[0] - ax - t * dx, p[1] - ay - t * dy)
lines = [(P(c, -1), P(-1, c))] + ([(P(-1, -1), P(2, c - 3)), (P(-1, -1), P(c - 3, 2))] if c > 2 else [])   # no cut below 2
far = max((min(seg(p, a, b) for a, b in lines) for p in part), default=None)
print(f'far corners at {c:g}: {len(part)} part-full pixels' + (f', the farthest {far:.1f} pixels from those lines' if part else ''))
if part and len(lines) == 3:                                             # which of the lines each pixel is nearest
    edge = sum(1 for p in part if seg(p, *lines[0]) < min(seg(p, *lines[1]), seg(p, *lines[2])))
    print(f'    nearest the long edge: {edge}; nearest the two lines from the corner: {len(part) - edge}')
