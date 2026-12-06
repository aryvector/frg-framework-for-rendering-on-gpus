import numpy as np
rng = np.random.default_rng(20)
TR = 4000
smooth = lambda x, y: np.sin(np.pi * x) * np.sin(np.pi * y)                        # integral over the unit square: 4 / pi^2
edge   = lambda x, y: (y < 0.3 + 0.4 * x).astype(float)                                # a diagonal edge: integral 0.5
truths = {'smooth': 4 / np.pi ** 2, 'edge': 0.5}
print("1-2. estimating an integral over the unit square: RMSE, and RMSE x sqrt(N)")
for fname, f in (('smooth', smooth), ('edge', edge)):
    for how in ('random', 'jittered'):
        row = []
        for N in (4, 16, 64, 256):
            k = int(np.sqrt(N))
            if how == 'random': x, y = rng.uniform(0, 1, (TR, N)), rng.uniform(0, 1, (TR, N))
            else:
                i, j = np.meshgrid(np.arange(k), np.arange(k), indexing='ij'); i, j = i.ravel(), j.ravel()
                x = (i + rng.uniform(0, 1, (TR, N))) / k; y = (j + rng.uniform(0, 1, (TR, N))) / k
            est = f(x, y).mean(1); row.append(float(np.sqrt(np.mean((est - truths[fname]) ** 2))))
        slope = np.polyfit(np.log([4, 16, 64, 256]), np.log(row), 1)[0]
        print(f"   {fname:6} {how:8}: " + "  ".join(f"N={N:3}: {e:.4f}" for N, e in zip((4, 16, 64, 256), row)) + f"   slope {slope:+.2f}")
print("3. one-sample estimates of a signal with a step, box-filtered: bias^2 + variance = mean squared error")
W = 400; x = np.arange(W)
p = np.where(x < 200, 0.8, 0.2) - 0.3 * np.sin(x / 40.0) * 0.5                     # the true fraction at each pixel
p = np.clip(p, 0.05, 0.95)
for r in (0, 1, 2, 4, 8, 16, 32):
    k = np.ones(2 * r + 1) / (2 * r + 1)
    mean_est = np.convolve(p, k, mode='same')                                         # the filter's expected output
    var_est = np.convolve(p * (1 - p), k * k, mode='same')                            # independent Bernoulli samples
    inner = slice(40, W - 40)
    bias2 = np.mean((mean_est - p)[inner] ** 2); var = np.mean(var_est[inner])
    near = slice(190, 210); b_near = np.mean((mean_est - p)[near] ** 2)
    print(f"   radius {r:2}: bias^2 {bias2:.5f}   variance {var:.5f}   MSE {bias2 + var:.5f}   (bias^2 within 10 of the step {b_near:.4f})")
