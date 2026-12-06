"""Lesson 46, Step 11's answer notes: multiplying by a folded reciprocal against dividing, in float32, for the 256
stored numbers e = n / 255. The constants are float32(1.0 / c) with the division done in double, as the compiler
folds `1.0 / 12.92` (C_NOTES.txt). numpy's float32 multiply and divide are correctly rounded.
python3 f32.py > f32.out"""
import numpy as np
f = np.float32
e = np.arange(256, dtype=np.float32) / f(255)
def ulps(a, b): return np.abs(a.view(np.int32).astype(np.int64) - b.view(np.int32).astype(np.int64))
d = ulps(e * f(1.0 / 12.92), e / f(12.92))
print(f'e * (1.0 / 12.92) against e / 12.92: {int((d != 0).sum())} of 256 differ, by at most {int(d.max())} unit in the last place')
d = ulps((e + f(0.055)) * f(1.0 / 1.055), (e + f(0.055)) / f(1.055))
print(f'(e + 0.055) * (1.0 / 1.055) against (e + 0.055) / 1.055: {int((d != 0).sum())} of 256 differ, by at most {int(d.max())} units in the last place')
