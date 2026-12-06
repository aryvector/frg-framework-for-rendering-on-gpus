"""train153.py: trains Lesson 153 App B's tiny upscaler and prints its weights as halves.

The network: 16 inputs (a low-resolution pixel's 4 x 4 neighbourhood, offsets -1 to 2, row by row), 16 hidden units
(ReLU), 16 outputs (the pixel's own 4 x 4 block at four times the size, row by row). No biases. Trained on random
scenes of the kinds App B draws (discs, rings, stripes, diamonds, straight edges, anti-aliased by one pixel), each
4 x 4 block of the truth averaged into one low-resolution pixel, starting from the best linear map (hidden = inputs).
Deterministic: numpy's default generator, seed 153.
"""
import numpy as np

rng = np.random.default_rng(153)
S = 256


def cover(sd):
    """Coverage of a pixel by a shape from its signed distance (negative inside), anti-aliased over one pixel."""
    return np.clip(0.5 - sd, 0.0, 1.0)


def random_scene():
    y, x = np.mgrid[0:S, 0:S].astype(np.float32) + 0.5
    c = np.zeros((S, S), np.float32)
    for _ in range(rng.integers(3, 7)):
        kind = rng.integers(0, 5)
        cx, cy = rng.uniform(0, S, 2)
        if kind == 0:
            sd = np.hypot(x - cx, y - cy) - rng.uniform(8, 60)
        elif kind == 1:
            sd = np.abs(np.hypot(x - cx, y - cy) - rng.uniform(15, 70)) - rng.uniform(1.5, 8)
        elif kind == 2:
            a = rng.uniform(0, np.pi)
            p = rng.uniform(8, 32)
            t = x * np.cos(a) + y * np.sin(a)
            sd = np.abs((t / p) % 1.0 - 0.5) * p - rng.uniform(1.5, p / 4)
        elif kind == 3:
            sd = (np.abs(x - cx) + np.abs(y - cy) - rng.uniform(15, 60)) * 0.70710678
        else:
            a = rng.uniform(0, 2 * np.pi)
            sd = (x - cx) * np.cos(a) + (y - cy) * np.sin(a)
        c = np.maximum(c, cover(sd))
    lo, hi = rng.uniform(0.0, 0.3), rng.uniform(0.7, 1.0)
    return (lo + (hi - lo) * c).astype(np.float32)


def samples(truth):
    """X: each low-resolution pixel's 4 x 4 neighbourhood (clamped at the edges); Y: its 4 x 4 block of the truth."""
    low = truth.reshape(64, 4, 64, 4).mean(axis=(1, 3))
    idx = np.arange(64)
    X = np.empty((64, 64, 16), np.float32)
    for k in range(16):
        dx, dy = k % 4, k // 4
        ys = np.clip(idx + dy - 1, 0, 63)
        xs = np.clip(idx + dx - 1, 0, 63)
        X[:, :, k] = low[ys][:, xs]
    Y = truth.reshape(64, 4, 64, 4).transpose(0, 2, 1, 3).reshape(64, 64, 16)
    return X.reshape(-1, 16), Y.reshape(-1, 16)


def half(a):
    return np.asarray(a, np.float32).astype(np.float16).astype(np.float32)


def main():
    Xs, Ys = zip(*(samples(random_scene()) for _ in range(160)))
    X, Y = np.concatenate(Xs), np.concatenate(Ys)
    X, Y = X.astype(np.float64), Y.astype(np.float64)
    W2 = np.linalg.lstsq(X, Y, rcond=None)[0]                 # the best linear map
    W1 = np.eye(16) + rng.normal(0, 0.02, (16, 16))
    params = [W1, W2]
    m = [np.zeros_like(p) for p in params]
    v = [np.zeros_like(p) for p in params]
    lr, b1, b2 = 3e-3, 0.9, 0.999
    n = len(X)
    for step in range(1, 20001):
        i = rng.integers(0, n, 4096)
        x, yt = X[i], Y[i]
        z = x @ params[0]
        h = np.maximum(z, 0)
        out = h @ params[1]
        g = 2 * (out - yt) / len(i) / 16
        g2 = h.T @ g
        gh = g @ params[1].T
        g1 = x.T @ (gh * (z > 0))
        for j, gr in enumerate((g1, g2)):
            m[j] = b1 * m[j] + (1 - b1) * gr
            v[j] = b2 * v[j] + (1 - b2) * gr * gr
            params[j] -= lr * (m[j] / (1 - b1 ** step)) / (np.sqrt(v[j] / (1 - b2 ** step)) + 1e-8)
        if step in (10000, 16000):
            lr *= 0.3
    W1, W2 = half(params[0]), half(params[1])
    def rmse(pred, t): return float(np.sqrt(np.mean((pred - t) ** 2)))
    hid = half(np.maximum(half(X) @ W1, 0))
    print("# training set: linear %.5f, network %.5f, nearest %.5f" % (
        rmse(X @ np.linalg.lstsq(X, Y, rcond=None)[0], Y), rmse(hid @ W2, Y), rmse(np.repeat(X[:, 5:6], 16, 1), Y)))
    for name, w in (("kLayer1", W1), ("kLayer2", W2)):
        bits = w.astype(np.float16).view(np.uint16).reshape(-1)
        print("constexpr uint16_t %s[256] = {" % name)
        for r in range(16):
            print("    " + ", ".join("0x%04x" % b for b in bits[r * 16:(r + 1) * 16]) + ",")
        print("};")


if __name__ == "__main__":
    main()
