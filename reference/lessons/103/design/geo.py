"""Geometry for Lesson 103's apps: triangle vs square, exactly (clipping, area, distance) and as the shader tests it."""
import math, struct

def f32(x):
    return struct.unpack('f', struct.pack('f', x))[0]

def clip(poly, lo, hi):
    """Sutherland-Hodgman of a convex polygon against the square [lo, hi]."""
    def cut(pts, inside, inter):
        out = []
        for i in range(len(pts)):
            a, b = pts[i - 1], pts[i]
            ia, ib = inside(a), inside(b)
            if ib:
                if not ia: out.append(inter(a, b))
                out.append(b)
            elif ia:
                out.append(inter(a, b))
        return out
    pts = list(poly)
    for axis, bound, keep_low in ((0, lo[0], False), (0, hi[0], True), (1, lo[1], False), (1, hi[1], True)):
        if not pts: break
        inside = (lambda p, a=axis, v=bound, k=keep_low: p[a] <= v if k else p[a] >= v)
        def inter(a, b, ax=axis, v=bound):
            t = (v - a[ax]) / (b[ax] - a[ax])
            return (a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1]))
        pts = cut(pts, inside, inter)
    return pts

def area(pts):
    s = 0.0
    for i in range(len(pts)):
        a, b = pts[i - 1], pts[i]
        s += a[0] * b[1] - a[1] * b[0]
    return abs(s) / 2

def seg_dist(p, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    L = dx * dx + dy * dy
    t = 0 if L == 0 else max(0, min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / L))
    return math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy)

def distance(tri, lo, hi):
    """0 when they share area or touch; else the gap between triangle and square."""
    sq = [(lo[0], lo[1]), (hi[0], lo[1]), (hi[0], hi[1]), (lo[0], hi[1])]
    if area(clip(tri, lo, hi)) > 0: return 0.0
    d = min(seg_dist(p, sq[i - 1], sq[i]) for p in tri for i in range(4))
    d = min(d, min(seg_dist(q, tri[i - 1], tri[i]) for q in sq for i in range(3)))
    return d

def classify(tri, x, y, margin=0.02):
    """'in' when the triangle overlaps the square shrunk by margin; 'out' when it is more than margin away; else '?'."""
    if area(clip(tri, (x + margin, y + margin), (x + 1 - margin, y + 1 - margin))) > 1e-9: return 'in'
    if distance(tri, (x, y), (x + 1, y + 1)) > margin: return 'out'
    return '?'

def shader_overlaps(a, b, c, lo, hi, use_sign=True, box=True, furthest=True):
    """The shader's test, in float32: box axes, then the three edges' inward normals; a touch is a gap."""
    a = tuple(map(f32, a)); b = tuple(map(f32, b)); c = tuple(map(f32, c))
    if box:
        if max(a[0], b[0], c[0]) <= lo[0] or min(a[0], b[0], c[0]) >= hi[0]: return False
        if max(a[1], b[1], c[1]) <= lo[1] or min(a[1], b[1], c[1]) >= hi[1]: return False
    cr = f32(f32((b[0] - a[0]) * (c[1] - a[1])) - f32((b[1] - a[1]) * (c[0] - a[0])))
    s = (1.0 if cr > 0 else -1.0 if cr < 0 else 0.0) if use_sign else 1.0
    for e0, e1 in ((a, b), (b, c), (c, a)):
        nx, ny = f32(s * -(e1[1] - e0[1])), f32(s * (e1[0] - e0[0]))
        if furthest:
            q = (hi[0] if nx > 0 else lo[0], hi[1] if ny > 0 else lo[1])
        else:
            q = (lo[0] if nx > 0 else hi[0], lo[1] if ny > 0 else hi[1])
        if f32(f32((q[0] - e0[0]) * nx) + f32((q[1] - e0[1]) * ny)) <= 0: return False
    return True

def centre_in(tri, x, y):
    """The ordinary rasterizer, roughly: the cell's centre strictly inside (edges are the GPU's rule)."""
    px, py = x + 0.5, y + 0.5
    def e(p, q): return (q[0] - p[0]) * (py - p[1]) - (q[1] - p[1]) * (px - p[0])
    a, b, c = tri
    w = (e(a, b), e(b, c), e(c, a))
    return all(v > 0 for v in w) or all(v < 0 for v in w)
