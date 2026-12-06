"""decal.png for fixit 33a: a 64 by 64 normal map with one round dome at uv (0.30, 0.50), radius 0.18, flat elsewhere.
Encoded as normalmap.png is (Lesson 33, Step 1): rgb = (n + 1) / 2 * 255, x along +u, y along +v (down the image)."""
import math, sys
from PIL import Image
N, CU, CV, R, K = 64, 0.30, 0.50, 0.18, 1.2
im = Image.new('RGB', (N, N))
for row in range(N):
    for col in range(N):
        u, v = (col + 0.5) / N, (row + 0.5) / N
        du, dv = u - CU, v - CV
        d2 = (du * du + dv * dv) / (R * R)
        if d2 < 1.0:                       # leaning away from the middle, most at about 0.6 of the radius
            x, y = K * du / R * (1.0 - d2), K * dv / R * (1.0 - d2)
        else:
            x, y = 0.0, 0.0
        z = 1.0
        l = math.sqrt(x * x + y * y + z * z)
        n = (x / l, y / l, z / l)
        im.putpixel((col, row), tuple(int(round((c + 1) / 2 * 255)) for c in n))
im.save(sys.argv[1])
