"""The spot cube map of lesson40-spot.spec: every face black, and on +Z a white disc of the texels whose centre's
direction is less than 7 degrees from +Z. python3 make_spot.py COURSE writes COURSE/shader-specs/spot7deg_*.png."""
import math, sys
from pathlib import Path
import numpy as np
from PIL import Image
C = Path(sys.argv[1]); N = 256
c = (np.arange(N) + 0.5) / N * 2 - 1                 # texel centres, -1 to 1 across the face
X, Y = np.meshgrid(c, c)
cosang = 1 / np.sqrt(X * X + Y * Y + 1)               # the direction (X, Y, 1) against +Z
disc = cosang > math.cos(math.radians(7))
for face in ('px', 'nx', 'py', 'ny', 'pz', 'nz'):
    a = np.zeros((N, N, 3), np.uint8)
    if face == 'pz':
        a[disc] = 255
    Image.fromarray(a).save(C / 'shader-specs' / f'spot7deg_{face}.png')
print('white texels on +Z:', int(disc.sum()), '; the disc\'s radius in texels:', round(math.tan(math.radians(7)) * N / 2, 2))
