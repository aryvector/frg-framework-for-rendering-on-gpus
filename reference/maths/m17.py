import numpy as np
rng = np.random.default_rng(17)
f = np.float32
# --- 1. ray-sphere far away: the textbook discriminant against the closest-approach form ---------------
print("ray-sphere, unit sphere at distance D, 20,000 rays that must hit (float64 says so):")
for D in (10.0, 100.0, 1000.0, 10000.0):
    naive_miss = robust_miss = 0; naive_err = []; robust_err = []
    n = 20000
    for _ in range(n):
        o = np.array([rng.uniform(-0.9, 0.9), rng.uniform(-0.9, 0.9), -D])      # aimed through the sphere
        d = np.array([0.0, 0.0, 1.0]) + rng.normal(0, 1e-7, 3); d /= np.linalg.norm(d)
        c = np.zeros(3); r = 1.0
        # truth, in float64
        oc = o - c; b = oc @ d; cc = oc @ oc - r * r; t_true = -b - np.sqrt(b * b - cc)
        of, df = o.astype(f), d.astype(f); ocf = of - c.astype(f); bf = f(ocf @ df)
        # textbook: discriminant b^2 - c
        disc = f(bf * bf - f(ocf @ ocf - f(r * r)))
        if disc < 0: naive_miss += 1
        else: naive_err.append(abs(f(-bf - np.sqrt(disc)) - t_true) / t_true)
        # closest approach: r^2 - |oc - (oc.d) d|^2
        perp = ocf - bf * df; disc2 = f(f(r * r) - f(perp @ perp))
        if disc2 < 0: robust_miss += 1
        else: robust_err.append(abs(f(-bf - np.sqrt(disc2)) - t_true) / t_true)
    print(f"  D {D:7.0f}: textbook misses {100 * naive_miss / n:6.2f}%, relative error {np.median(naive_err) if naive_err else float('nan'):.1e};"
          f"  closest approach misses {100 * robust_miss / n:5.2f}%, error {np.median(robust_err):.1e}")
# --- 2. Moller-Trumbore on a shared edge -------------------------------------------------------------
def mt(o, d, a, b, c):
    e1, e2 = b - a, c - a; p = np.cross(d, e2); det = f(e1 @ p)
    if abs(det) < f(1e-20): return False
    inv = f(1) / det; t = o - a; u = f(t @ p) * inv
    if u < 0 or u > 1: return False
    q = np.cross(t, e1); v = f(d @ q) * inv
    if v < 0 or u + v > 1: return False
    return f(e2 @ q) * inv > 0
print("Moller-Trumbore, rays aimed at the edge two triangles share, float32:")
for mag in (1.0, 100.0, 10000.0):
    leaks = 0; n = 20000
    for _ in range(n):
        base = rng.uniform(-1, 1, 3) * mag
        A = base.astype(f); C = (base + rng.uniform(0.5, 1.5, 3)).astype(f)            # the shared edge A-C
        B = (base + np.array([rng.uniform(0.5, 1.5), -rng.uniform(0.5, 1.5), rng.uniform(-0.3, 0.3)])).astype(f)
        Dd = (base + np.array([-rng.uniform(0.5, 1.5), rng.uniform(0.5, 1.5), rng.uniform(-0.3, 0.3)])).astype(f)
        s = rng.uniform(0.05, 0.95); target = (A.astype(np.float64) * (1 - s) + C.astype(np.float64) * s)
        n1 = np.cross(C.astype(np.float64) - A, B.astype(np.float64) - A); n1 /= np.linalg.norm(n1)
        o = (target + n1 * 3 + rng.normal(0, 0.2, 3)); d = target - o; d /= np.linalg.norm(d)
        of, df = o.astype(f), d.astype(f)
        if not (mt(of, df, A, B, C) or mt(of, df, A, C, Dd)): leaks += 1
    print(f"  coordinates ~{mag:7.0f}: rays through the crack {leaks} of {n} ({100 * leaks / n:.3f}%)")
# --- 3. slabs: an axis-parallel ray starting exactly on a slab plane ---------------------------------
with np.errstate(divide='ignore', invalid='ignore'):
    o = np.array([1.0, 0.5, -5.0], f); d = np.array([0.0, 0.0, 1.0], f)          # x exactly on the box's face x = 1
    lo, hi = np.array([0, 0, 0], f), np.array([1, 1, 1], f); inv = f(1) / d
    t0, t1 = (lo - o) * inv, (hi - o) * inv
    print("slab test, origin on the face x = 1, direction +z:")
    print(f"  per-axis t: {np.minimum(t0, t1)}, {np.maximum(t0, t1)}  (x axis: (1-1) x inf = {t1[0]})")
    naive_near, naive_far = np.max(np.minimum(t0, t1)), np.min(np.maximum(t0, t1))
    print(f"  numpy max/min propagate NaN: near {naive_near}, far {naive_far} -> {'hit' if naive_near <= naive_far else 'miss (NaN compares false)'}")
    fm = lambda a, b: b if np.isnan(a) else a if np.isnan(b) else min(a, b)                 # IEEE fmin: the non-NaN operand
    fM = lambda a, b: b if np.isnan(a) else a if np.isnan(b) else max(a, b)
    near = fM(fM(fm(t0[0], t1[0]), fm(t0[1], t1[1])), fm(t0[2], t1[2])); far = fm(fm(fM(t0[0], t1[0]), fM(t0[1], t1[1])), fM(t0[2], t1[2]))
    print(f"  with fmin/fmax, which drop a NaN: near {near}, far {far} -> {'hit' if near <= far else 'miss'}")
