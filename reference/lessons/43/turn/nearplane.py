"""Lesson 43, Step 3: a 24-bit depth buffer with the near plane pushed out. The same count as make.out's second table
(measure43.py): the average step between distances that get different depth values, over every float32 distance from
d to 1.01 d, the depth worked in numpy's float32 (round to nearest), then stored as a 24-bit whole number.
No GPU run. Run on Windows 11 (numpy 2.5.5).
    python3 nearplane.py > nearplane.out"""
import numpy as np
f32 = np.float32
F = f32(1000.0)

def depth(a, b, d):
    return (a + (b / d).astype(np.float32)).astype(np.float32)   # B / d, then A + it, each rounded to float32

def unorm24(x):
    return np.round(x.astype(np.float64) * (2 ** 24 - 1)).astype(np.int64)

print('== 24-bit, standard depth, far plane 1000: the average step near each distance, by near plane')
print('  distance      near 0.1        near 1     near 0.1 / near 1')
for d in (10.0, 100.0, 500.0):
    ds = np.unique(np.linspace(d, d * 1.01, 2_000_001).astype(np.float32))
    steps = []
    for n in (0.1, 1.0):
        N = f32(n)
        z = unorm24(depth(F / (F - N), -(F * N) / (F - N), ds))
        steps.append((d * 0.01) / max(len(np.unique(z)) - 1, 1))
    print(f'  {d:8g}   {steps[0]:10.3e} m   {steps[1]:10.3e} m   {steps[0] / steps[1]:8.2f}')
