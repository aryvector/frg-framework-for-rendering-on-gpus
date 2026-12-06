import numpy as np
rng = np.random.default_rng(17)
f = np.float32
# --- 1. ray-sphere, origins inside the sphere's silhouette so every ray truly hits ----------------------
print("ray-sphere, unit sphere at distance D, rays that all truly hit:")
n = 50000
for D in (10.0, 100.0, 1000.0, 10000.0):
    rad = 0.95 * np.sqrt(rng.uniform(0, 1, n)); ang = rng.uniform(0, 2 * np.pi, n)
    o = np.stack([rad * np.cos(ang), rad * np.sin(ang), np.full(n, -D)], 1)
    d = np.tile([0.0, 0.0, 1.0], (n, 1))
    b = (o * d).sum(1); cc = (o * o).sum(1) - 1.0; t_true = -b - np.sqrt(b * b - cc)          # float64 truth
    of, df = o.astype(f), d.astype(f); bf = (of * df).sum(1, dtype=f)
    disc1 = (bf * bf - ((of * of).sum(1, dtype=f) - f(1))).astype(f)                        # textbook
    perp = of - bf[:, None] * df; disc2 = (f(1) - (perp * perp).sum(1, dtype=f)).astype(f)   # closest approach
    for name, disc in (("textbook b^2 - c", disc1), ("closest approach", disc2)):
        hit = disc >= 0; t = (-bf - np.sqrt(np.where(hit, disc, 0))).astype(f)
        err = np.abs(t[hit] - t_true[hit]) / t_true[hit]
        print(f"  D {D:6.0f}  {name:17}: missed {100 * (~hit).mean():6.2f}%   median relative error of t {np.median(err):.1e}   worst {err.max():.1e}")
# --- 2. Moller-Trumbore over a mesh: random rays that cross it but hit no triangle ------------------------
def mt_batch(o, d, A, B, C):
    e1, e2 = B - A, C - A; p = np.cross(d, e2); det = (e1 * p).sum(-1); inv = f(1) / det
    t = o - A; u = (t * p).sum(-1) * inv; q = np.cross(t, e1); v = (d * q).sum(-1) * inv; tt = (e2 * q).sum(-1) * inv
    return (u >= 0) & (u <= 1) & (v >= 0) & (u + v <= 1) & (tt > 0) & np.isfinite(inv)
print("Moller-Trumbore, a 64 x 64 grid of quads (8,192 triangles), random rays from above:")
G = 64
for mag in (1.0, 1000.0):
    xs = np.linspace(0, 1, G + 1)
    Z = rng.uniform(-0.002, 0.002, (G + 1, G + 1))                                       # gently non-planar
    V = np.stack(np.meshgrid(xs, xs, indexing='ij'), -1); V = np.concatenate([V, Z[..., None]], -1) * np.array([mag, mag, mag]) + mag
    V32 = V.astype(f)
    leaks = total = 0
    for chunk in range(20):
        m = 50000
        tx, ty = rng.uniform(0.02, 0.98, m), rng.uniform(0.02, 0.98, m)                  # where the ray crosses, in grid units
        tgt = np.stack([tx, ty, np.zeros(m)], 1) * mag + mag
        o = tgt + np.stack([rng.normal(0, 0.3, m), rng.normal(0, 0.3, m), np.full(m, 2.0)], 1) * mag
        d = tgt - o; d /= np.linalg.norm(d, axis=1)[:, None]
        of, df = o.astype(f), d.astype(f)
        ci, cj = np.clip((tx * G).astype(int), 0, G - 1), np.clip((ty * G).astype(int), 0, G - 1)
        hit = np.zeros(m, bool)
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                i, j = np.clip(ci + di, 0, G - 1), np.clip(cj + dj, 0, G - 1)
                a, b, c, e = V32[i, j], V32[i + 1, j], V32[i + 1, j + 1], V32[i, j + 1]
                hit |= mt_batch(of, df, a, b, c) | mt_batch(of, df, a, c, e)
        leaks += int((~hit).sum()); total += m
    print(f"  coordinates ~{mag:6.0f}: {leaks} of {total:,} rays hit no triangle ({leaks / total * 1e6:.1f} per million)")
# --- 3. slabs, origin exactly on a face -----------------------------------------------------------------
import math
o = [1.0, 0.5, -5.0]; d = [0.0, 0.0, 1.0]; lo = [0.0, 0.0, 0.0]; hi = [1.0, 1.0, 1.0]
t0, t1 = [], []
for k in range(3):
    inv = math.inf if d[k] == 0 else 1.0 / d[k]
    a = (lo[k] - o[k]) * inv if not (lo[k] - o[k] == 0 and math.isinf(inv)) else math.nan
    b = (hi[k] - o[k]) * inv if not (hi[k] - o[k] == 0 and math.isinf(inv)) else math.nan
    t0.append(a); t1.append(b)
print("slab test, origin on the face x = 1, direction +z:", "t0", t0, "t1", t1)
def fmin(a, b): return b if math.isnan(a) else a if math.isnan(b) else min(a, b)
def fmax(a, b): return b if math.isnan(a) else a if math.isnan(b) else max(a, b)
near = -math.inf; far = math.inf
for k in range(3): near = fmax(near, fmin(t0[k], t1[k])); far = fmin(far, fmax(t0[k], t1[k]))
print(f"  IEEE fmin/fmax (drop NaN): near {near}, far {far} -> {'hit' if near <= far else 'miss'}")
nearN = max(min(t0[k], t1[k]) for k in range(3)) if not any(math.isnan(x) for x in t0 + t1) else math.nan
print(f"  NaN-propagating min/max: near {nearN} -> miss, since a comparison with NaN is false")
