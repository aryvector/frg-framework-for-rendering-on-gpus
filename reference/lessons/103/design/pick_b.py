"""App B: the model's two maps against the capture, and candidate check pixels. Usage: pick_b.py capture.png"""
import sys
from PIL import Image
from geo import shader_overlaps, classify, seg_dist, distance
from fan_b import slivers, count

S = slivers()
BG = (0.050, 0.055, 0.075)
PAL = [(0.13, 0.35, 0.72), (0.10, 0.62, 0.58), (0.55, 0.80, 0.30), (0.98, 0.78, 0.25), (0.98, 0.42, 0.22)]
LINE = (0.02, 0.03, 0.05)
def rgb(c): return tuple(round(v * 255) for v in c)
def colour(n): return rgb(BG if n == 0 else PAL[min(n, 5) - 1])

def edge_fn(a, b, p): return (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
def centre_class(t, x, y):
    p = (x + 0.5, y + 0.5)
    w = [edge_fn(t[i], t[(i + 1) % 3], p) for i in range(3)]
    if all(v > 0 for v in w) or all(v < 0 for v in w): return 'in'
    if all(v >= 0 for v in w) or all(v <= 0 for v in w): return 'edge'
    return 'out'

con = count(S, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1)))
img = Image.open(sys.argv[1]).convert('RGB')

def line_dist(px, py, half):
    """Pixels from (px, py)'s centre to the nearest sliver edge drawn on map @p half."""
    x = (px + 0.5 - 256 * half) / 8; y = (py + 0.5 - 128) / 8
    return min(seg_dist((x, y), t[i - 1], t[i]) for t in S for i in range(3)) * 8

def cell_pixel(cx, cy, half):
    best = None
    for dy in range(1, 8):
        for dx in range(1, 8):
            px, py = 256 * half + 8 * cx + dx, 128 + 8 * cy + dy
            d = line_dist(px, py, half)
            if best is None or d > best[0]: best = (d, px, py)
    return best

bad = 0
for half in (0, 1):
    for cy in range(32):
        for cx in range(32):
            if half == 0:
                cls = [centre_class(t, cx, cy) for t in S]
                if 'edge' in cls: continue
                n = cls.count('in')
            else:
                n = con.get((cx, cy), 0)
            d, px, py = cell_pixel(cx, cy, half)
            if d < 1.5: continue
            got = img.getpixel((px, py))
            if max(abs(a - b) for a, b in zip(got, colour(n))) > 1:
                bad += 1
                if bad < 8: print('differs: map', half, 'cell', (cx, cy), 'model', n, colour(n), 'capture', got)
print('cells differing from the model:', bad)

if len(sys.argv) > 2:
    for arg in sys.argv[2:]:
        half, cx, cy = map(int, arg.split(','))
        if half == 0:
            cls = [centre_class(t, cx, cy) for t in S]
            info = 'left: centre in %d, on the edge of %d' % (cls.count('in'), cls.count('edge'))
        else:
            ks = [classify(t, cx, cy, 0.1) for t in S]
            gaps = [distance(t, (cx, cy), (cx + 1, cy + 1)) for t, k in zip(S, ks) if k == 'out']
            info = 'right: in %d, unsure %d, nearest gap %.2f' % (ks.count('in'), ks.count('?'), min(gaps))
        d, px, py = cell_pixel(cx, cy, half)
        print(arg, info, 'pixel', (px, py), 'line %.2f px away' % d, 'capture', img.getpixel((px, py)))
