import numpy as np, sys
sys.setrecursionlimit(10000)
rng = np.random.default_rng(18)
def area(lo, hi): e = np.maximum(hi - lo, 0); return 2 * (e[0] * e[1] + e[1] * e[2] + e[2] * e[0])
def scene(kind, n=2000):
    if kind == 'even': c = rng.uniform(0, 10, (n, 3))
    else: c = np.concatenate([rng.normal(2.0, 0.3, (int(n * 0.8), 3)), rng.uniform(0, 10, (n - int(n * 0.8), 3))])  # 80% in a clump
    tris = c[:, None, :] + rng.normal(0, 0.15, (n, 3, 3))
    return tris
def build(tris, idx, how, leaf=4):
    lo, hi = tris[idx].reshape(-1, 3).min(0), tris[idx].reshape(-1, 3).max(0)
    node = {'lo': lo, 'hi': hi}
    if len(idx) <= leaf: node['tris'] = idx; return node
    cen = tris[idx].mean(1)
    if how == 'median' or how == 'midpoint':
        ax = np.argmax(hi - lo)
        if how == 'median': order = idx[np.argsort(cen[:, ax])]; left, right = order[:len(order) // 2], order[len(order) // 2:]
        else:
            mid = (lo[ax] + hi[ax]) / 2; m = cen[:, ax] < mid; left, right = idx[m], idx[~m]
            if len(left) == 0 or len(right) == 0: order = idx[np.argsort(cen[:, ax])]; left, right = order[:len(order) // 2], order[len(order) // 2:]
    else:                                                                            # binned SAH, 16 bins, every axis
        best = None; pa = area(lo, hi)
        for ax in range(3):
            clo, chi = cen[:, ax].min(), cen[:, ax].max()
            if chi - clo < 1e-9: continue
            b = np.minimum(((cen[:, ax] - clo) / (chi - clo) * 16).astype(int), 15)
            for s in range(1, 16):
                m = b < s
                if m.all() or not m.any(): continue
                L, R = idx[m], idx[~m]
                cost = 1 + (area(tris[L].reshape(-1, 3).min(0), tris[L].reshape(-1, 3).max(0)) * len(L)
                            + area(tris[R].reshape(-1, 3).min(0), tris[R].reshape(-1, 3).max(0)) * len(R)) / pa
                if best is None or cost < best[0]: best = (cost, L, R)
        if best is None or best[0] >= len(idx): node['tris'] = idx; return node     # splitting would not pay
        left, right = best[1], best[2]
    node['kids'] = [build(tris, left, how, leaf), build(tris, right, how, leaf)]
    return node
def sah_cost(node, root_area):
    a = area(node['lo'], node['hi']) / root_area
    if 'tris' in node: return a * len(node['tris'])
    return a * 1 + sum(sah_cost(k, root_area) for k in node['kids'])
def ray_box(o, inv, lo, hi):
    t0 = (lo - o) * inv; t1 = (hi - o) * inv
    return np.max(np.minimum(t0, t1)) <= np.min(np.maximum(t0, t1)) and np.min(np.maximum(t0, t1)) >= 0
def trace_counts(root, tris, rays):
    nodes = tests = 0
    for o, d in rays:
        inv = 1.0 / d; stack = [root]
        while stack:
            n = stack.pop(); nodes += 1
            if not ray_box(o, inv, n['lo'], n['hi']): continue
            if 'tris' in n: tests += len(n['tris'])
            else: stack += n['kids']
    return nodes / len(rays), tests / len(rays)
for kind in ('even', 'clustered'):
    tris = scene(kind); idx = np.arange(len(tris))
    rays = []
    for _ in range(3000):
        o = rng.uniform(-2, 12, 3); o[rng.integers(3)] = rng.choice([-2.0, 12.0]); t = rng.uniform(0, 10, 3)
        d = t - o; d /= np.linalg.norm(d); d = np.where(np.abs(d) < 1e-9, 1e-9, d); rays.append((o, d))
    print(f"  {kind} scene, 2,000 triangles, 3,000 rays through it (every ray walks the whole tree for all hits):")
    for how in ('median', 'midpoint', 'sah'):
        root = build(tris, idx, how); ra = area(root['lo'], root['hi'])
        nv, tt = trace_counts(root, tris, rays)
        print(f"    {how:9}: SAH cost {sah_cost(root, ra):7.1f}   measured per ray: {nv:6.1f} nodes, {tt:6.1f} triangle tests, sum {nv + tt:6.1f}")
