"""Lesson 19's checks against other GPUs' subgroups, computed, not measured: the answer's arithmetic (each pixel draws
the mean of x over the active lanes of its subgroup) simulated for subgroup layouts other than lavapipe's 4 by 2.
A subgroup is a block of bw by bh pixels, at every alignment (every offset of the block against the checked pixel),
full, or cut by one straight edge of the triangle being drawn: the active lanes are the block's pixels on one side of
a line, the checked pixel among them. Every such cut is tried, not a sample of angles: which pixels a line can cut off
changes only at a direction where two pixels of the block lie on one line with it, so every such direction, and one
direction between each two neighbouring ones, is tried, each with every cut along it.
Each colour is stored as a byte (round to nearest), all three channels, against the spec's colours. Printed:
  - for each colour check, the farthest any channel is from the spec's colour, full and cut by an edge;
  - for blocks of 1, 2 and 4 rows, the widest block for which tolerance 16 still passes every check, full and cut;
  - the picture's mean brightness, (r + g + b) / 765, each pixel drawing its full block's mean, over every alignment;
  - the narrow spec's quad.
    python3 layouts.py > layouts.out"""
import itertools, math
import numpy as np

W, H = 320, 200
X = lambda c, w=W: (c + 0.5) / w
def st(v): v = min(max(v, 0.0), 1.0); return int(math.floor(v * 255 + 0.5))   # UNORM store: round to nearest
def colour(m): return (st(m), st(m / 2), st(1 - m))
def far(m, expect): return max(abs(a - b) for a, b in zip(colour(m), expect))
CHECKS = [((80, 100), (64, 32, 191)), ((240, 100), (192, 96, 63)), ((256, 53), (204, 102, 51))]
LAYOUTS = [(4, 2, '8 lanes, 4 by 2 (lavapipe)'), (8, 4, '32 lanes, 8 by 4'), (4, 8, '32 lanes, 4 by 8'), (16, 2, '32 lanes, 16 by 2'),
           (8, 8, '64 lanes, 8 by 8'), (16, 4, '64 lanes, 16 by 4'), (32, 2, '64 lanes, 32 by 2')]

def normals(bw, bh):
    """Unit normals of lines: each direction along which two pixels of a bw by bh block lie on one line with it, and
    one between each two neighbouring ones, all the way round."""
    crit = sorted({math.atan2(dx, -dy) % (2 * math.pi) for dx in range(-(bw - 1), bw) for dy in range(-(bh - 1), bh) if dx or dy}) or [0.0]
    mids = [(a + b) / 2 for a, b in zip(crit, crit[1:] + [crit[0] + 2 * math.pi])]
    a = np.array(crit + mids)
    return np.stack([np.cos(a), np.sin(a)], axis=1)

def worst(px, expect, bw, bh, nrm):
    """Over every alignment of the block holding px: (farthest channel when full, farthest when full or cut by a
    straight edge, with px among the active lanes). Only the smallest and largest mean can be farthest: the colour
    rises or falls with the mean."""
    col, row = px
    full_d, lo, hi = 0, 1e9, -1e9
    for ox in range(bw):
        for oy in range(bh):
            pts = np.array([(col - ox + i, row - oy + j) for i in range(bw) for j in range(bh)
                            if 0 <= col - ox + i < W and 0 <= row - oy + j < H], dtype=float)
            xs = (pts[:, 0] + 0.5) / W
            full_d = max(full_d, far(xs.mean(), expect))
            proj = nrm @ (pts - np.array([col, row])).T            # ndirs by npts: each pixel's distance along each normal
            order = np.argsort(-proj, axis=1, kind='stable')
            sp = np.take_along_axis(proj, order, axis=1)
            means = np.cumsum(xs[order], axis=1) / np.arange(1, len(xs) + 1)
            nxt = np.concatenate([sp[:, 1:], np.full((len(sp), 1), -np.inf)], axis=1)
            ok = (sp <= 1e-9) & (nxt < sp - 1e-9)                  # px is in (projection 0); ties go in together
            lo, hi = min(lo, means[ok].min()), max(hi, means[ok].max())
    return full_d, max(full_d, far(lo, expect), far(hi, expect))

print('Each colour check: the farthest channel of the correct answer from the spec\'s colour, worst over every')
print('alignment, for a full subgroup and for one cut by a straight edge (every cut)')
for bw, bh, name in LAYOUTS:
    nrm = normals(bw, bh)
    parts = []
    for px, exp in CHECKS:
        f, c = worst(px, exp, bw, bh, nrm)
        parts.append(f'{px}: full {f}, cut {c}')
    print(f'  {name:28s} ' + '; '.join(parts))

print('The widest block, in columns, for which tolerance 16 still passes all three colour checks:')
for bh in (1, 2, 4):
    res = {}
    for kind in (0, 1):                                        # 0: full only, 1: full or cut by a straight edge
        best = 0
        for bw in range(1, 60):
            nrm = normals(bw, bh)
            if all(worst(px, exp, bw, bh, nrm)[kind] <= 16 for px, exp in CHECKS): best = bw
            else: break
        res[kind] = best
    print(f'  {bh} row(s): full, up to {res[0]} columns; cut by a straight edge, up to {res[1]} columns')

print('The picture\'s mean brightness, (r + g + b) / 765, each pixel drawing its full block\'s mean, over every alignment:')
for bw, bh, name in LAYOUTS:
    vals = []
    for ox in range(bw):
        tot = 0
        for c in range(W):
            b0 = c - (c - ox) % bw
            cols = [k for k in range(b0, b0 + bw) if 0 <= k < W]
            tot += sum(colour(sum(X(k) for k in cols) / len(cols))) / 765
        vals.append(tot / W)
    print(f'  {name:28s} {min(vals):.4f} to {max(vals):.4f}   (the check: 0.40 to 0.43)')

print('The narrow spec, 32 by 200: the quad of columns 12, 13 and rows 100, 101, with each pixel drawing its subgroup\'s mean')
for bw, bh, name in LAYOUTS:
    vals = set()
    for c, r in itertools.product((12, 13), (100, 101)):
        b0 = c - c % bw; cols = [k for k in range(b0, min(b0 + bw, 32))]
        vals.add(st(sum(X(k, 32) for k in cols) / len(cols)))
    print(f'  {name:28s} colours in the quad: {len(vals)} (spread 0 when 1)')
q = set(st(sum(X(k, 32) for k in cols) / len(cols)) for cols in ([11, 12], [13, 14]))
print(f'  (a layout that split the quad between two subgroups, columns 11-12 and 13-14: colours {len(q)}, spread above 0)')
