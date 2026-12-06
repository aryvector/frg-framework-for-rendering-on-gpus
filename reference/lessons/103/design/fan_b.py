"""App B's fan of slivers on a 32 x 32 grid, and its two coverage maps: the ordinary rasterizer and conservative."""
from geo import f32, classify, shader_overlaps, centre_in

HUB = (16.5, 16.5)
STEP = 2

def rim():
    pts = []
    for k in range(-12, 12, STEP): pts.append((12, k))       # right side, going down
    for k in range(12, -12, -STEP): pts.append((k, 12))      # bottom, going left
    for k in range(12, -12, -STEP): pts.append((-12, k))     # left, going up
    for k in range(-12, 12, STEP): pts.append((k, -12))      # top, going right
    return [(f32(HUB[0] + x), f32(HUB[1] + y)) for x, y in pts]

def slivers(pad=0.0):
    r = rim(); n = len(r)
    return [(HUB, r[i], r[(i + 1) % n]) for i in range(n)]

def count(tris, test):
    out = {}
    for t in tris:
        for x in range(32):
            for y in range(32):
                if test(t, x, y): out[(x, y)] = out.get((x, y), 0) + 1
    return out

if __name__ == '__main__':
    S = slivers()
    print(len(S), 'slivers')
    con = count(S, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1)))
    for y in range(32):
        print(''.join('%3d' % con.get((x, y), 0) for x in range(32)))
