import numpy as np
rng = np.random.default_rng(19)
N, TRIALS = 16, 2000
def uniform(n):   z = rng.uniform(0, 1, n); phi = rng.uniform(0, 2 * np.pi, n); s = np.sqrt(1 - z * z); return np.stack([s * np.cos(phi), s * np.sin(phi), z], -1), np.full(n, 1 / (2 * np.pi))
def cosine(n):    u = rng.uniform(0, 1, n); phi = rng.uniform(0, 2 * np.pi, n); z = np.sqrt(1 - u); s = np.sqrt(u); return np.stack([s * np.cos(phi), s * np.sin(phi), z], -1), z / np.pi
def cos_k(n, k):  u = rng.uniform(0, 1, n); z = u ** (1 / (k + 1)); phi = rng.uniform(0, 2 * np.pi, n); s = np.sqrt(1 - z * z); return np.stack([s * np.cos(phi), s * np.sin(phi), z], -1), (k + 1) / (2 * np.pi) * z ** k
def rmse(est, truth): return float(np.sqrt(np.mean((np.asarray(est) - truth) ** 2)))
# --- 1. a constant sky: E = integral of cos over the hemisphere = pi ----------------------------------
print("1. irradiance under a constant sky (truth pi):")
for name, samp in (("uniform hemisphere", uniform), ("cosine-weighted", cosine)):
    est = [np.mean(d[:, 2] / p) for d, p in (samp(N) for _ in range(TRIALS))]
    print(f"   {name:20}: RMSE {rmse(est, np.pi):.4f}")
# --- 2. a sun (half-angle 2 degrees, 30 degrees from the zenith, radiance 20,000) and a sky of 1 ----------
half = np.radians(2.0); sun_dir = np.array([np.sin(np.radians(30)), 0, np.cos(np.radians(30))]); Ls = 20000.0
cos_half = np.cos(half); sun_solid = 2 * np.pi * (1 - cos_half)
def L(d): return np.where(d @ sun_dir >= cos_half, Ls, 1.0)
truth = np.pi * 1.0 + (Ls - 1.0) * sun_solid * sun_dir[2]          # the small disc: its cosine is nearly constant across it
def cone(n):
    z = rng.uniform(cos_half, 1, n); phi = rng.uniform(0, 2 * np.pi, n); s = np.sqrt(1 - z * z)
    w = sun_dir; a = np.array([0, 1.0, 0]); u = np.cross(a, w); u /= np.linalg.norm(u); v = np.cross(w, u)
    d = (s * np.cos(phi))[:, None] * u + (s * np.sin(phi))[:, None] * v + z[:, None] * w
    return d, np.full(n, 1 / sun_solid)
def pdf_cos(d): return np.maximum(d[:, 2], 0) / np.pi
def pdf_cone(d): return np.where(d @ sun_dir >= cos_half, 1 / sun_solid, 0.0)
print(f"2. a small bright sun and a dim sky (truth {truth:.3f}); the sun covers {sun_solid / (2 * np.pi) * 100:.3f}% of the hemisphere:")
res = {}
for name in ("uniform hemisphere", "cosine-weighted", "the sun's cone only", "both, balance heuristic"):
    est = []
    for _ in range(TRIALS):
        if name == "uniform hemisphere": d, p = uniform(N); est.append(np.mean(L(d) * d[:, 2] / p))
        elif name == "cosine-weighted": d, p = cosine(N); est.append(np.mean(L(d) * d[:, 2] / p))
        elif name == "the sun's cone only": d, p = cone(N); est.append(np.mean(L(d) * np.maximum(d[:, 2], 0) / p))
        else:
            d1, _ = cosine(N // 2); d2, _ = cone(N // 2); tot = 0.0
            for d in (d1, d2):
                f = L(d) * np.maximum(d[:, 2], 0); pc, ps = pdf_cos(d), pdf_cone(d)
                tot += np.sum(f / (0.5 * pc + 0.5 * ps)) / N                     # balance heuristic, half the samples each
            est.append(tot)
    res[name] = rmse(est, truth); print(f"   {name:24}: RMSE {res[name]:9.3f}   (mean {np.mean(est):8.3f})")
# --- 3. a density that does not match: a bright horizon, sampled as if the light were overhead --------------
def Lh(d): return 1.0 + 50.0 * (1 - d[:, 2]) ** 8                          # a band of light near the horizon
dd, pp = uniform(4_000_000); truth3 = np.mean(Lh(dd) * dd[:, 2] / pp)
print(f"3. a bright horizon (truth {truth3:.3f}):")
for name, samp in (("uniform hemisphere", uniform), ("cosine-weighted", cosine), ("cos^3 (too peaked)", lambda n: cos_k(n, 3)), ("cos^20 (far too peaked)", lambda n: cos_k(n, 20))):
    est = [np.mean(Lh(d) * d[:, 2] / p) for d, p in (samp(N) for _ in range(TRIALS))]
    print(f"   {name:24}: RMSE {rmse(est, truth3):8.3f}   (mean {np.mean(est):7.3f})")
