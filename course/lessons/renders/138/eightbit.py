"""Lesson 138, Step 5: make.out's case 7 (1,024 frames, the history in 8 bits) modelled on the CPU, left half only:
shaders/accumulate.comp's hash and seed, 4 samples a frame, the first frame assigned, then NextAccumulationFrame's
weights 4 / (4f + 4). The write to 8 bits is rounded once to nearest and once down (the specification only says it
should round to nearest). For each: the mean and spread after 64, 256 and 1,024 frames, and how many times a pixel's
8-bit value stepped up and down from one frame to the next in each span of frames.
    python eightbit.py > eightbit.out"""
import numpy as np
W, H = 256, 128
x, y = np.meshgrid(np.arange(W // 2, dtype=np.uint32), np.arange(H, dtype=np.uint32))
x, y = x.ravel(), y.ravel()
def Hash(v):
    v = v.astype(np.uint32)
    v ^= v >> np.uint32(16); v *= np.uint32(0x7feb352d); v ^= v >> np.uint32(15); v *= np.uint32(0x846ca68b); v ^= v >> np.uint32(16)
    return v
def run(mode, frames=1024):
    hist = np.zeros(x.size, np.uint8)
    out = {}; ups = {}; downs = {}
    for f in range(frames):
        st = Hash(x * np.uint32(9781) ^ y * np.uint32(6271) ^ np.uint32((f * 26699) & 0xffffffff) ^ np.uint32(0x9E3779B9))
        s = np.zeros(x.size, np.float32)
        for k in range(4):
            st = Hash(st); c = (st >> np.uint32(8)).astype(np.float32) * np.float32(1 / 16777216)
            st = Hash(st)  # phi
            s += c * c
        est = s / np.float32(4)
        w = np.float32(4 / (4 * f + 4))
        old = hist.astype(np.float32) / np.float32(255)
        avg = est if f == 0 else old + (est - old) * w
        v = np.clip(avg, 0, 1) * np.float32(255)
        new = (np.rint(v) if mode == 'nearest' else np.floor(v)).astype(np.uint8)
        span = '1 to 63' if f < 64 else '64 to 255' if f < 256 else '256 to 1,023'
        if f:
            ups[span] = ups.get(span, 0) + int((new > hist).sum()); downs[span] = downs.get(span, 0) + int((new < hist).sum())
        hist = new
        if f + 1 in (64, 256, 1024):
            a = hist / 255.0; out[f + 1] = (float(a.mean()), float(a.std()))
    print(f'rounded {mode}:')
    for n, (m, sd) in out.items():
        print(f'    after {n:,} frames: mean {m:.4f}, spread {sd:.4f}')
    for span in ups:
        print(f'    frames {span}: {ups[span]:,} steps up, {downs[span]:,} steps down')
for m in ('nearest', 'down'): run(m)
