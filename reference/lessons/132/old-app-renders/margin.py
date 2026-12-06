# Shipped from the independent review of 11 November (it needs only Python and numpy). Run: python3 margin.py > margin.out
# Lesson 132: how far the shadow ray of a rim pixel is from changing its answer, in float64 geometry (the mesh as
# main.cpp builds it; the shader's camera, barycentrics, Hanika's shift and OffsetRayOrigin in float32 bit arithmetic).
import numpy as np, math, sys
def sphere(P, N, I, c, rad, seg, rings):
    base = len(P)
    for j in range(rings + 1):
        for i in range(seg + 1):
            th = math.pi * j / rings; ph = 2 * math.pi * i / seg
            n = (math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th))
            P.append([c[0] + rad * n[0], c[1] + rad * n[1], c[2] + rad * n[2]]); N.append(list(n))
    at = lambda j, i: base + j * (seg + 1) + i
    for j in range(rings):
        for i in range(seg):
            if j != 0: I.append([at(j, i), at(j + 1, i), at(j, i + 1)])
            if j != rings - 1: I.append([at(j, i + 1), at(j + 1, i), at(j + 1, i + 1)])
P, N, I = [], [], []
sphere(P, N, I, (0, 0, 0), 1.0, 16, 8)
nz = lambda v: v / np.linalg.norm(v)
c = nz(np.array([0.7, -0.6, 0.3])) + 0.25 * nz(np.array([1, -0.25, 0.2]))
sphere(P, N, I, c, 0.22, 32, 16)
P = np.array(P, dtype=np.float32).astype(np.float64); N = np.array(N, dtype=np.float32).astype(np.float64); I = np.array(I)
assert len(I) == 224 + 960
A, B, C = P[I[:, 0]], P[I[:, 1]], P[I[:, 2]]
E1, E2 = B - A, C - A
def hit(o, d, tmin=0.0, tmax=100.0):
    h = np.cross(d, E2); a = (E1 * h).sum(1)
    ok = np.abs(a) > 1e-15
    f = np.where(ok, 1.0 / np.where(ok, a, 1), 0)
    s = o - A; u = f * (s * h).sum(1)
    q = np.cross(s, E1); v = f * (q * d).sum(1); t = f * (E2 * q).sum(1)
    m = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t >= tmin) & (t <= tmax)
    if not m.any(): return None
    k = np.where(m, t, np.inf).argmin(); return k, t[k], u[k], v[k]
L = nz(np.array([1.0, -0.25, 0.2]))
def f32(x): return np.float32(x)
def offset(p, n):
    p = p.astype(np.float32); n = n.astype(np.float32); out = []
    for a in range(3):
        of = int(np.float32(256.0) * n[a])
        bits = p[a:a+1].view(np.int32)[0]
        st = np.array([bits + (-of if p[a] < 0 else of)], dtype=np.int32).view(np.float32)[0]
        out.append(p[a] + n[a] / np.float32(65536.0) if abs(p[a]) < 1/32 else st)
    return np.array(out, dtype=np.float64)
eye = np.array([0, -3.6, 0.5]); fwd = nz(-eye); right = nz(np.cross(fwd, [0, 0, 1])); up = np.cross(right, fwd)
def origin(px, py, extra=0.0):
    q = (np.array([px, py]) + 0.5) / 128 * 2 - 1
    d = nz(fwd + (q[0] * right - q[1] * up) * 0.57735027)
    k, t, u, v = hit(eye, d, 0.001)
    w0 = 1 - u - v; a, b, cc = A[k], B[k], C[k]; na, nb, nc = N[I[k]]
    p = w0 * a + u * b + v * cc; ns = nz(w0 * na + u * nb + v * nc)
    ng = nz(np.cross(b - a, cc - a)); ng = ng if ng @ ns >= 0 else -ng
    ts = [p - a, p - b, p - cc]; ns3 = [na, nb, nc]
    ts = [t_ - min(t_ @ n_, 0) * n_ for t_, n_ in zip(ts, ns3)]
    sp = w0 * (a + ts[0]) + u * (b + ts[1]) + v * (cc + ts[2])
    return offset(sp, ng) + extra * ng, ns, k, ng
def blocked(o): return hit(o, L, 0.0) is not None
perp1 = nz(np.cross(L, [0, 0, 1])); perp2 = np.cross(L, perp1)
for px, py in [(84, 51), (84, 52), (84, 53), (84, 56), (85, 59), (88, 55), (62, 86), (83, 42), (104, 52)]:
    o, ns, k, ng = origin(px, py)
    h = hit(o, L, 0.0)
    what = 'nothing' if h is None else ('the small sphere' if h[0] >= 224 else 'the big sphere') + f' at t {h[1]:.4f}'
    base = blocked(o)
    # the smallest sideways move of the ray (perpendicular to L) that changes the answer, over 72 directions
    best = 1e9
    for a in np.linspace(0, 2 * math.pi, 72, endpoint=False):
        dirn = math.cos(a) * perp1 + math.sin(a) * perp2
        lo, hi = 0.0, 0.05
        if blocked(o + hi * dirn) == base: continue
        for _ in range(40):
            mid = (lo + hi) / 2
            if blocked(o + mid * dirn) == base: lo = mid
            else: hi = mid
        best = min(best, hi)
    # the move along the flat normal that changes it
    lo, hi = 0.0, 0.05; along = None
    if blocked(o + hi * ng) != base:
        for _ in range(40):
            mid = (lo + hi) / 2
            if blocked(o + mid * ng) == base: lo = mid
            else: hi = mid
        along = hi
    print(f'({px}, {py}): triangle {k}, shadow ray meets {what}; in shadow: {base}; smallest sideways move that changes it '
          f'{best:.5f}; along the flat normal {along if along is None else round(along, 5)}')
