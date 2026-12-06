"""regions.py CAPTURE X0,Y0,X1,Y1 ...: a rectangle's mean brightness, (r + g + b) / 3 / 255 averaged over its pixels,
and its spread, the standard deviation of that brightness: the two numbers a `region` check of expected.spec reads
(x1 and y1 are not in the rectangle). X,Y alone prints that pixel."""
import math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import readpng

w, h, rows = readpng.load(sys.argv[1])
for a in sys.argv[2:]:
    n = [int(v) for v in a.split(',')]
    if len(n) == 2:
        print(f'pixel ({n[0]}, {n[1]}): rgb{rows[n[1]][n[0]]}')
        continue
    v = [sum(rows[y][x]) / 3 / 255 for y in range(n[1], n[3]) for x in range(n[0], n[2])]
    mean = sum(v) / len(v)
    print(f'region {n[0]} {n[1]} {n[2]} {n[3]}: mean {mean:.3f}, spread {math.sqrt(sum((b - mean) ** 2 for b in v) / len(v)):.4f}')
