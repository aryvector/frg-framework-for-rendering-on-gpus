#!/usr/bin/env python3
"""App B's rings and picture worked out on the CPU, from the README's rules, and compared with a capture of the app:
    python3 model63b.py CAPTURE [seed]
Widths and radii are whole numbers of quarter pixels, as the app keeps them; the colours use 64-bit floats, where the
app's fragment shader uses 32-bit ones, so a pixel may differ by the rounding of a cosine."""
import math, sys
import numpy as np
from PIL import Image

seed = int(sys.argv[2]) if len(sys.argv) > 2 else 63
M = 0xFFFFFFFF


def lowbias32(x):
    x &= M; x ^= x >> 16; x = (x * 0x7FEB352D) & M; x ^= x >> 15; x = (x * 0x846CA68B) & M; x ^= x >> 16
    return x


w = [10 + int(round(4.0 * math.sin(6.28318530718 * i / 16.0))) + lowbias32(i + 64 * seed) % 9 - 4 for i in range(64)]
made = [4 * x for x in w]                                              # quarter pixels
smooth = [sum(w[(i // 4) * 4:(i // 4) * 4 + 4]) for i in range(64)]   # the quad's mean, in quarter pixels


def exclusive(a):
    out, s = [], 0
    for x in a:
        out.append(s); s += x
    return out


rings = {'made': list(zip(exclusive(made), made)), 'smooth': list(zip(exclusive(smooth), smooth))}
W = H = 512
cx = cy = 256.5
trough, foam, sky = np.array([0.02, 0.10, 0.22]), np.array([0.75, 0.95, 1.00]), np.array([0.20, 0.62, 0.92])
ys, xs = np.mgrid[0:H, 0:W]
fx, fy = xs + 0.5, ys + 0.5
d = 4.0 * np.sqrt((fx - cx) ** 2 + (fy - cy) ** 2)
picture = np.zeros((H, W, 3))
found = np.zeros((H, W), bool)
for side, half in (('made', fx < cx), ('smooth', fx >= cx)):
    for i, (inner, width) in enumerate(rings[side]):
        sel = half & ~found & (d >= inner) & (d < inner + width)
        crest = (0.5 - 0.5 * np.cos(6.28318530718 * (d[sel] - inner) / width)) * (1.0 - i / 80.0)
        picture[sel] = trough + ((foam if i % 2 == 0 else sky) - trough) * crest[:, None]
        found |= sel
picture = np.floor(picture * 255 + 0.5).astype(np.int64)
capture = np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(np.int64)
diff = np.abs(capture - picture).max(axis=2)
print(f'App B, seed {seed}: widths of rings 0 to 7 in pixels {" ".join(map(str, w[:8]))}')
print(f'all 64 widths add up to {sum(w)} pixels')
print(f'inner radii in quarter pixels, rings 0 to 8: as made {" ".join(str(r) for r, _ in rings["made"][:9])}')
print(f'                                            smoothed {" ".join(str(r) for r, _ in rings["smooth"][:9])}')
print(f'pixels of the CPU\'s picture that differ from the capture: by more than 0, {int((diff > 0).sum())}; '
      f'by more than 1, {int((diff > 1).sum())}')
print(f'pixels past the last ring: {int((~found).sum())}; the farthest pixel\'s middle is {d.max() / 4:.2f} pixels from the centre')
