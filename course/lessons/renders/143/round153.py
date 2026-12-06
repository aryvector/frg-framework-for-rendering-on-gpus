# Part 1's uniform half: shader.comp adds 0.6 once a path, 256 paths, in 32-bit floats, then divides by 256 (its
# lines 78 and 80). The value it stores, and that value in 8-bit levels.  python3 round153.py > round153.out
import numpy as np
s = np.float32(0.0)
for _ in range(256):
    s = np.float32(s + np.float32(0.6))
v = np.float32(s / np.float32(256.0))
print(f'stored {float(v):.8f}; times 255: {float(v) * 255:.5f}; to nearest {round(float(v) * 255)}, rounded up {int(np.ceil(float(v) * 255))}')
