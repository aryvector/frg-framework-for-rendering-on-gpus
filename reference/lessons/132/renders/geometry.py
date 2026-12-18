#!/usr/bin/env python3
"""Lesson 132: the apps' geometry, in double precision, from the constants of the two apps (written out below).
    python3 geometry.py > geometry.out
App A: where the pebble sits (Moons.cpp: MakeSphere(1, 16, 8) and MakeSphere(0.22, 32, 16), the pebble's centre
normalize(0.55, 0.25, 0.8) + 0.25 kSun, kSun = normalize(1, 0.35, 0.3)). App B: the camera's horizon rows
(camera.rgen: kForward normalize(0, -0.12, -1), kTanHalf tan 20 degrees, 256 rows as grazing.out was run), and what
OffsetRayOrigin's int(256 n) is on the tilted flat's normal (Saltflat.cpp: kTilt -2 degrees about x)."""
import math
import numpy as np


def sphere(r, slices, stacks):   # Common::MakeSphere (Shapes.hpp), the same order and winding
    v, idx = [], []
    for i in range(stacks + 1):
        th = i / stacks * math.pi
        for j in range(slices + 1):
            ph = j / slices * 2 * math.pi
            v.append(np.array([math.sin(th) * math.sin(ph), math.cos(th), math.sin(th) * math.cos(ph)]) * r)
    row = slices + 1
    for i in range(stacks):
        for j in range(slices):
            a = i * row + j; b = a + row; c = b + 1; d = a + 1
            if i != 0: idx.append((a, b, d))
            if i + 1 != stacks: idx.append((d, b, c))
    return np.array(v), idx


def closest_on_triangle(p, a, b, c):   # Ericson, Real-Time Collision Detection, 5.1.5
    ab, ac, ap = b - a, c - a, p - a
    d1, d2 = ab @ ap, ac @ ap
    if d1 <= 0 and d2 <= 0: return a
    bp = p - b; d3, d4 = ab @ bp, ac @ bp
    if d3 >= 0 and d4 <= d3: return b
    vc = d1 * d4 - d3 * d2
    if vc <= 0 and d1 >= 0 and d3 <= 0: return a + d1 / (d1 - d3) * ab
    cp = p - c; d5, d6 = ab @ cp, ac @ cp
    if d6 >= 0 and d5 <= d6: return c
    vb = d5 * d2 - d1 * d6
    if vb <= 0 and d2 >= 0 and d6 <= 0: return a + d2 / (d2 - d6) * ac
    va = d3 * d6 - d5 * d4
    if va <= 0 and d4 - d3 >= 0 and d5 - d6 >= 0: return b + (d4 - d3) / ((d4 - d3) + (d5 - d6)) * (c - b)
    den = 1 / (va + vb + vc)
    return a + ab * vb * den + ac * vc * den


u = np.array([0.55, 0.25, 0.8]); u /= np.linalg.norm(u)
sun = np.array([1.0, 0.35, 0.3]); sun /= np.linalg.norm(sun)
centre = u + 0.25 * sun
# Along the sun from u, the ray u + t sun meets the pebble where |u + t sun - centre| = 0.22: |(t - 0.25) sun| = 0.22.
along = 0.25 - 0.22
V, I = sphere(1, 16, 8)
facets = min(np.linalg.norm(centre - closest_on_triangle(centre, V[a], V[b], V[c])) for a, b, c in I)
print('App A, the pebble (radius 0.22) and its moon (radius 1, 16 by 8, %d triangles)' % len(I))
print('  the pebble\'s centre from the moon\'s: %.4f' % np.linalg.norm(centre))
print('  the gap along the sun, from the moon\'s point under the pebble: %.4f' % along)
print('  the gap at the nearest, to the round sphere of radius 1: %+.4f (below 0: inside it)'
      % (np.linalg.norm(centre) - 1 - 0.22))
print('  the gap at the nearest, to the moon\'s triangles: %+.4f' % (facets - 0.22))

f = np.array([0.0, -0.12, -1.0]); f /= np.linalg.norm(f)
pitch = math.degrees(math.asin(-f[1]))
print('App B, the camera pitched down %.2f degrees, 256 rows' % pitch)
for name, horizon in (('the tilted flat (-2 degrees)', -2.0), ('a level flat', 0.0)):
    q = -math.tan(math.radians(horizon + pitch)) / 0.36397023
    print('  the horizon of %s at row %.1f' % (name, (q + 1) / 2 * 256 - 0.5))
t = math.radians(-2.0)
n = np.array([0.0, math.cos(t), math.sin(t)])
steps = [int(256 * c) for c in n]   # OffsetRayOrigin: int(256 n), towards zero
print('  the tilted flat\'s normal (%.4f, %.4f, %.4f): int(256 n) = (%d, %d, %d) float steps' % (*n, *steps))
print('  one float step at 3,000: 2^-12 = %.6f; %d of them: %.4f' % (2 ** -12, steps[1], steps[1] * 2 ** -12))
