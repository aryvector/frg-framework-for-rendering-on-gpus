#!/usr/bin/env python3
"""Lesson 121, App A: the level of the leaf's mip chain each hit shader reads, at the pixels three checks read, worked out
from the README's numbers as the shaders work it out.  python3 levels.py > levels.out"""
import math

TAN_HALF, W, H, TEXELS_PER_UNIT = 0.40, 640, 360, 256.0
PIXEL = 2.0 * TAN_HALF / H                         # the angle one pixel covers, near the centre


def turn(v, axis, degrees):
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    x, y, z = v
    if axis == 'x': return (x, c * y - s * z, s * y + c * z)
    if axis == 'y': return (c * x + s * z, y, -s * x + c * z)
    return (c * x - s * y, s * x + c * y, z)


def hit(px, py, leaf):
    """The distance along the ray of pixel (px, py) to the plane of the card of leaf (x, y, z, spin, tilt)."""
    x, y, z, spin, tilt = leaf
    sx, sy = (px + 0.5) / W * 2 - 1, (py + 0.5) / H * 2 - 1
    d = (sx * (W / H) * TAN_HALF, -sy * TAN_HALF, -1.0)
    length = math.sqrt(sum(c * c for c in d)); d = tuple(c / length for c in d)
    n = turn(turn(turn((0.0, 1.0, 0.0), 'x', 90), 'z', spin), 'y', tilt)   # the card's normal, as its transform turns it
    t = sum(a * b for a, b in zip(n, (x, y, z))) / sum(a * b for a, b in zip(n, d))
    # Where on the card: the point crossed, less the card's centre, with the card's turns undone; the card is 0.5 across.
    q = tuple(t * dc - c for dc, c in zip(d, (x, y, z)))
    q = turn(turn(turn(q, 'y', -tilt), 'z', -spin), 'x', -90)
    assert abs(q[1]) < 1e-9 and abs(q[0]) <= 0.25 and abs(q[2]) <= 0.25, 'the ray does not cross this card'
    return t


print(f'pixel = 2 x {TAN_HALF} / {H} = {PIXEL:.6f}; texels a pixel at distance t: t x {PIXEL * TEXELS_PER_UNIT:.5f}')
for name, (px, py), leaf in (('the near leaf, region (82, 234) to (90, 242)', (86, 238), (-0.36, -0.14, -0.95, 30, 10)),
                             ('the far leaf, region (294, 232) to (301, 240)', (297, 236), (-0.6, -1.5, -12, 0, 0)),
                             ("a leaf's middle, the second row of kLeaves", (344, 170), (0.10, 0.05, -2.2, -20, 25))):
    t = hit(px, py, leaf)
    texels = t * PIXEL * TEXELS_PER_UNIT
    print(f'{name}: pixel ({px}, {py}), t = {t:.3f}, texels a pixel {texels:.3f}, level log2 = {math.log2(texels):.2f}')
