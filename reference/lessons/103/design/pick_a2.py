"""App A's check pixels: for each chosen cell, a pixel of it at least 1.5 pixels from every strip triangle (the
overlay never reaches it), off the grid lines; and one overlay pixel the list topology loses."""
import sys
from PIL import Image
from geo import seg_dist, centre_in
from wires_a import wires, strip_tris
from pick_a import robust, emu, listrule
from compare_a import colour

W = wires(); T = [strip_tris(p) for p in W]; TL = [strip_tris(p, 'list') for p in W]
img = Image.open(sys.argv[1]).convert('RGB')

def px_dist(px, py):
    x, y = (px + 0.5) / 8, (py + 0.5) / 8
    d = 99
    for tris in T:
        for t in tris:
            if centre_in(t, x - 0.5, y - 0.5): return 0
            d = min(d, min(seg_dist((x, y), t[i - 1], t[i]) for i in range(3)) * 8)
    return d

for cell in [tuple(map(int, a.split(','))) for a in sys.argv[2:]]:
    n, least = robust(*cell)
    if n is None: print("cell", cell, "not robust"); continue
    best = None
    for dy in range(1, 8):
        for dx in range(1, 8):
            px, py = 8 * cell[0] + dx, 8 * cell[1] + dy
            d = px_dist(px, py)
            score = min(d, 9) - 0.01 * (abs(dx - 4) + abs(dy - 4))
            if best is None or score > best[0]: best = (score, px, py, d)
    _, px, py, d = best
    print('cell', cell, 'counts', n, 'least gap', round(least, 2), 'list', listrule.get(cell, [0, 0, 0]),
          'pixel', (px, py), 'overlay %.2f px away' % d, 'model', colour(n), 'capture', img.getpixel((px, py)))

# Overlay pixels inside a strip triangle the list rule drops, near the wire's middle line.
found = 0
for w in range(3):
    pts = W[w]
    keep = set(TL[w])
    for i, t in enumerate(T[w]):
        if t in keep or found >= 6: continue
        cx = sum(p[0] for p in t) / 3 * 8; cy = sum(p[1] for p in t) / 3 * 8
        px, py = int(cx), int(cy)
        x, y = (px + 0.5) / 8, (py + 0.5) / 8
        inside = centre_in(t, x - 0.5, y - 0.5)
        dmin = min(seg_dist((x, y), t[k - 1], t[k]) for k in range(3)) * 8
        inlist = any(centre_in(u, x - 0.5, y - 0.5) for u in TL[w])
        if inside and dmin > 0.3 and not inlist and (px % 8) and (py % 8):
            found += 1
            print('overlay wire', w, 'triangle', i, 'pixel', (px, py), 'edge %.2f px' % dmin, 'capture', img.getpixel((px, py)))
