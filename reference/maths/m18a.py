import numpy as np
rng = np.random.default_rng(18)
def area(lo, hi): e = hi - lo; return 2 * (e[0] * e[1] + e[1] * e[2] + e[2] * e[0])
def random_lines(lo, hi, n):
    e = hi - lo; faces = np.array([e[1] * e[2], e[1] * e[2], e[0] * e[2], e[0] * e[2], e[0] * e[1], e[0] * e[1]])
    f = rng.choice(6, n, p=faces / faces.sum()); axis = f // 2; side = f % 2
    p = lo + rng.uniform(0, 1, (n, 3)) * e
    p[np.arange(n), axis] = np.where(side == 0, lo[axis], hi[axis])
    # cosine-weighted direction into the box about the face's inward normal
    r1, r2 = rng.uniform(0, 1, n), rng.uniform(0, 1, n); s = np.sqrt(r1); phi = 2 * np.pi * r2
    local = np.stack([s * np.cos(phi), s * np.sin(phi), np.sqrt(1 - r1)], 1)
    d = np.zeros((n, 3)); inward = np.where(side == 0, 1.0, -1.0)
    others = [(1, 2), (0, 2), (0, 1)]
    for k in range(3):
        m = axis == k; a, b = others[k]
        d[m, k] = local[m, 2] * inward[m]; d[m, a] = local[m, 0]; d[m, b] = local[m, 1]
    return p, d
def hits(o, d, lo, hi):
    with np.errstate(divide='ignore', invalid='ignore'):
        inv = 1.0 / d; t0 = (lo - o) * inv; t1 = (hi - o) * inv
        near = np.nanmax(np.minimum(t0, t1), axis=1); far = np.nanmin(np.maximum(t0, t1), axis=1)
    return near <= far
plo, phi_ = np.zeros(3), np.array([4.0, 2.0, 1.0])
o, d = random_lines(plo, phi_, 400000)
print("Cauchy-Crofton: of random lines through the parent box, the fraction that also cross a child box")
for clo, chi in ((np.array([0.5, 0.5, 0.2]), np.array([1.5, 1.0, 0.6])), (np.array([0.0, 0.0, 0.0]), np.array([2.0, 2.0, 1.0])),
                 (np.array([3.0, 1.5, 0.0]), np.array([3.2, 1.7, 0.1])), (np.array([1.0, 0.2, 0.2]), np.array([3.0, 0.4, 0.8]))):
    frac = hits(o, d, clo, chi).mean(); ratio = area(clo, chi) / area(plo, phi_)
    print(f"  child {tuple(chi - clo)}: measured {frac:.4f}, surface-area ratio {ratio:.4f}")
