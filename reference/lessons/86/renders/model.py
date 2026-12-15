#!/usr/bin/env python3
"""A CPU model of Lesson 86's city (the READMEs' scene): the occluders' depth by a ray through each pixel's centre, the
pyramid of the farthest depths, each building's test at the pyramid's level, and the count of its pixels the occluders
leave seen. Written apart from the apps, to design the scene; versus.out shows its answer beside what the apps
logged. Needs Python 3 with numpy (pip install numpy).

    python model.py [--wall H]"""
import math, sys
import numpy as np

W = 512
EYE = np.array([0.0, 2.2, 14.0]); FOV = math.radians(50.0); NEAR, FAR = 4.0, 48.0
T = math.tan(FOV / 2)

def occluders(wall=5.0):
    o = [((0, -0.5, -10), (40, 0.5, 34)),                          # the ground
         ((-7.05, wall / 2, 0), (5.95, wall / 2, 0.5)),            # the wall, left of the gate
         ((7.05, wall / 2, 0), (5.95, wall / 2, 0.5)),             # the wall, right of the gate
         ((0, (3.2 + wall) / 2, 0), (1.1, (wall - 3.2) / 2, 0.5))] # the lintel over the gate
    for i in range(9):                                             # the merlons
        o.append(((-8.0 + 2.0 * i, wall + 0.3, 0), (0.5, 0.3, 0.5)))
    return o

# x, z of the centre, half width (x), half depth (z), height
BUILDINGS = [
    # row 0, z = -4 (18 from the eye)
    (-7.0, -4, 1.2, 1.0, 2.4), (-4.0, -4, 1.2, 1.0, 3.0), (-1.4, -4, 1.0, 1.0, 2.6),
    (1.5, -4, 1.0, 1.0, 2.2), (4.3, -4, 0.8, 0.8, 8.0), (7.0, -4, 1.2, 1.0, 2.0),
    # row 1, z = -9
    (-7.5, -9, 1.2, 1.0, 3.2), (-4.5, -9, 0.8, 0.8, 9.6), (-2.4, -9, 1.2, 1.0, 3.6),
    (1.5, -9, 1.0, 1.0, 3.4), (4.5, -9, 1.2, 1.0, 2.6), (7.5, -9, 1.2, 1.0, 3.0),
    # row 2, z = -14
    (-7.5, -14, 0.8, 0.8, 11.0), (-4.5, -14, 1.2, 1.0, 3.0), (-1.5, -14, 1.0, 1.0, 3.6),
    (1.5, -14, 1.0, 1.0, 2.4), (4.5, -14, 0.6, 0.6, 1.4), (7.5, -14, 0.8, 0.8, 9.4),
    # row 3, z = -19
    (-14.0, -19, 0.6, 0.6, 1.6), (-4.5, -19, 1.2, 1.0, 3.4), (-1.5, -19, 0.8, 0.8, 12.5),
    (1.5, -19, 1.0, 1.0, 2.8), (0.0, -27, 11.0, 1.5, 14.0),          # the palace
    (-1.7, 3.0, 0.5, 0.5, 1.7),                                         # the sentry box, in front of the wall
]

def box_of(b):
    x, z, hx, hz, h = b
    return ((x, h / 2, z), (hx, h / 2, hz))

def rays():
    j, i = np.mgrid[0:W, 0:W]
    nx = ((i + 0.5) / W * 2 - 1) * T
    ny = (1 - (j + 0.5) / W * 2) * T
    d = np.stack([nx, ny, -np.ones_like(nx)], -1)      # view direction: -z; d.z = -1 so t is the view distance
    return d

def cast(boxes, d):
    """nearest view distance along each ray, inf where nothing is hit"""
    best = np.full(d.shape[:2], np.inf)
    for c, h in boxes:
        lo = np.array(c) - np.array(h); hi = np.array(c) + np.array(h)
        with np.errstate(divide='ignore', invalid='ignore'):
            t0 = (lo - EYE) / d; t1 = (hi - EYE) / d
        tn = np.minimum(t0, t1).max(-1); tf = np.maximum(t0, t1).min(-1)
        hit = (tn <= tf) & (tf > NEAR)
        t = np.where(tn > NEAR, tn, NEAR)
        best = np.where(hit & (t < best), t, best)
    return best

def depth_of(t):
    with np.errstate(invalid='ignore'):   # a ray that hits nothing (t = inf) gives nan here; np.where puts 1.0 there
        z = FAR * (t - NEAR) / (t * (FAR - NEAR))
    return np.where(np.isfinite(t) & (t < FAR), z, 1.0)

def project(p):
    v = np.array(p) - EYE
    dist = -v[2]
    return (256 + v[0] / (dist * T) * 256, 256 - v[1] / (dist * T) * 256, float(depth_of(np.array(dist))))

def rect_of(box):
    c, h = box
    xs, ys, zs = [], [], []
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                x, y, z = project((c[0] + sx * h[0], c[1] + sy * h[1], c[2] + sz * h[2]))
                xs.append(x); ys.append(y); zs.append(z)
    return min(xs), min(ys), max(xs), max(ys), min(zs)

def pyramid(depth, op=np.maximum):
    levels = []
    cur = depth
    for _ in range(8):
        cur = op(op(cur[0::2, 0::2], cur[0::2, 1::2]), op(cur[1::2, 0::2], cur[1::2, 1::2]))
        levels.append(cur)
    return levels    # levels[0] is 256 x 256 ... levels[7] is 2 x 2

def test(levels, rect, rule='loop'):
    x0, y0, x1, y1, near = rect
    t = [int(np.clip(math.floor(v / 2), 0, 255)) for v in (x0, y0, x1, y1)]
    l = 0
    if rule in ('loop', 'one'):
        while (t[2] >> l) - (t[0] >> l) > 1 or (t[3] >> l) - (t[1] >> l) > 1:
            l += 1
    elif rule == 'log2':
        s = max(t[2] - t[0] + 1, t[3] - t[1] + 1)
        l = min(7, math.ceil(math.log2(s)))
    elif rule == 'top':
        l = 7
    elif rule == 'finer':
        while (t[2] >> l) - (t[0] >> l) > 1 or (t[3] >> l) - (t[1] >> l) > 1:
            l += 1
        l = max(l - 1, 0)
    far = 0.0
    xa, xb, ya, yb = t[0] >> l, t[2] >> l, t[1] >> l, t[3] >> l
    if rule in ('finer', 'one'):
        if rule == 'one': xb, yb = xa, ya
        else: xb, yb = min(xb, xa + 1), min(yb, ya + 1)
    for y in range(ya, yb + 1):
        for x in range(xa, xb + 1):
            far = max(far, float(levels[l][y, x]))
    return l, far, near <= far, (xa, ya, xb, yb)

def main():
    """Every building: its rectangle in pixels, its nearest depth, the level the test reads and the texels there, the
    farthest depth they hold, the verdict; then, of its pixels, how many the occluders leave seen."""
    wall = float(sys.argv[sys.argv.index('--wall') + 1]) if '--wall' in sys.argv else 5.0
    d = rays()
    occ = cast(occluders(wall), d)
    depth = depth_of(occ)
    levels = pyramid(depth)
    print(f'the model, wall {wall:g}: the wall\'s depth {float(depth_of(np.array(13.5))):.4f}')
    print(' b   rectangle, in pixels                  nearest  level  texels              farthest  verdict   pixels seen, of all')
    kept_n, seen_n, culled, hidden = 0, 0, [], []
    for n, b in enumerate(BUILDINGS):
        box = box_of(b)
        r = rect_of(box)
        l, far, kept, tex = test(levels, r)
        alone = cast([box], d)
        total = int(np.isfinite(alone).sum())
        seen = int((np.isfinite(alone) & (alone < occ)).sum())
        kept_n += kept; seen_n += seen > 0
        if not kept: culled.append(n)
        if not seen: hidden.append(n)
        print(f'{n:2d}  ({r[0]:6.1f}, {r[1]:6.1f}) to ({r[2]:6.1f}, {r[3]:6.1f})  {r[4]:.4f}   {l}      ({tex[0]}, {tex[1]}) to ({tex[2]}, {tex[3]})'.ljust(88)
              + f'{far:.4f}    {"kept  " if kept else "culled"}    {seen:5d} of {total:5d}')
    print(f'the pyramid keeps {kept_n} of {len(BUILDINGS)}; culled: ' + ' '.join(map(str, culled)))
    print(f'pixels seen of {seen_n} of {len(BUILDINGS)}; none seen of: ' + ' '.join(map(str, hidden)))


main()
