"""App A's three wires: strips of points, expanded to triangles as Lesson 22's PrimitiveVertices does, and the cells."""
import math, sys
from geo import f32, classify, shader_overlaps, centre_in

GRID = 64
HALF = 0.15          # half the wire's width, in cells

def ribbon(centre, right_first=False):
    pts = []
    n = len(centre)
    for i, p in enumerate(centre):
        a = centre[max(i - 1, 0)]; b = centre[min(i + 1, n - 1)]
        dx, dy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(dx, dy)
        nx, ny = -dy / L * HALF, dx / L * HALF
        l = (f32(p[0] + nx), f32(p[1] + ny)); r = (f32(p[0] - nx), f32(p[1] - ny))
        pts += [r, l] if right_first else [l, r]
    return pts

def wires():
    red = [(4 + 2 * k, 20 + 10 * math.sin(0.2 * (4 + 2 * k))) for k in range(29)]
    green = [(34 + 16 * math.cos(2 * math.pi * k / 36 + 0.3), 38 + 16 * math.sin(2 * math.pi * k / 36 + 0.3)) for k in range(37)]
    blue = [(5 + 54 * t / 18, 59 - 52 * t / 18 + 3 * math.sin(t * 1.1)) for t in range(19)]
    return [ribbon(red), ribbon(green, right_first=True), ribbon(blue)]

def strip_tris(pts, rule='strip'):
    n = len(pts)
    if rule == 'strip':
        idx = [(i, i + 1 + i % 2, i + 2 - i % 2) for i in range(n - 2)]
    elif rule == 'plain':
        idx = [(i, i + 1, i + 2) for i in range(n - 2)]
    elif rule == 'list':
        idx = [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(n // 3)]
    return [tuple(pts[j] for j in t) for t in idx]

def counts(tris_by_wire, test):
    """{(x, y): [n per wire]} for cells some triangle covers by @p test(tri, x, y)."""
    out = {}
    for w, tris in enumerate(tris_by_wire):
        for t in tris:
            xs = [p[0] for p in t]; ys = [p[1] for p in t]
            for x in range(max(0, int(min(xs)) - 1), min(GRID, int(max(xs)) + 2)):
                for y in range(max(0, int(min(ys)) - 1), min(GRID, int(max(ys)) + 2)):
                    if test(t, x, y):
                        out.setdefault((x, y), [0, 0, 0])[w] += 1
    return out

if __name__ == '__main__':
    W = wires()
    T = [strip_tris(p) for p in W]
    emu = counts(T, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1)))
    amb = {}
    for w, tris in enumerate(T):
        for t in tris:
            xs = [p[0] for p in t]; ys = [p[1] for p in t]
            for x in range(int(min(xs)) - 1, int(max(xs)) + 2):
                for y in range(int(min(ys)) - 1, int(max(ys)) + 2):
                    if classify(t, x, y) == '?': amb[(x, y)] = amb.get((x, y), 0) + 1
    print('cells lit', len(emu), 'ambiguous cells', len(amb))
    print({k: v for k, v in list(emu.items())[:5]})
