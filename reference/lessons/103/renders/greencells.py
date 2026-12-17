# Counts, in captures of App A, the cells whose fill (the commonest colour of the inner 7 x 7 pixels) is green alone.
# python greencells.py reference-a.png captures/a05-no-sign.png captures/a19-wires-culled.png > greencells.out
# (the captures are pictures kept by the maintainers, not in your copy: appvariants.py with KEEP set makes them)
import sys
from collections import Counter
from PIL import Image
for path in sys.argv[1:]:
    im = Image.open(path).convert('RGB'); px = im.load()
    fills = Counter()
    n = 0
    for cy in range(64):
        for cx in range(64):
            c = Counter(px[8 * cx + i, 8 * cy + j] for i in range(1, 8) for j in range(1, 8)).most_common(1)[0][0]
            if c[1] - max(c[0], c[2]) > 30: n += 1; fills[c] += 1
    print(path.split('/')[-1], 'cells green alone:', n, dict(fills))
