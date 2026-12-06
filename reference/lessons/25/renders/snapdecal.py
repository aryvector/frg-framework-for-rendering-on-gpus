# Lesson 25, Step 8: what a GPU that takes depth from corners snapped to 1/256 would give for the first decal at pixel
# (5, 3), against FRG's DepthBias. Assumptions: corners snapped to the nearest 1/256 (8 bits), z left as given at the
# unsnapped corners, depth interpolated as the plane through the snapped corners at the centre (5.5, 3.5); bias -1
# constant, -1 slope; r = 2^-24 (largest depth in [0.5, 1)); m taken two ways: from the snapped plane, or unsnapped.
import numpy as np
f32 = np.float32
def plane(x, y): return f32(f32(0.2) + f32(0.03) * f32(x) + f32(0.017) * f32(y))
corners = [(3.3, 2.7), (13.1, 4.9), (6.2, 12.6)]
P = [(f32(x), f32(y), plane(f32(x), f32(y))) for x, y in corners]
snap = lambda v: round(float(v) * 256) / 256
def coeffs(pts):
    (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = [tuple(map(float, p)) for p in pts]
    a1, b1, c1 = x1 - x0, y1 - y0, z1 - z0; a2, b2, c2 = x2 - x0, y2 - y0, z2 - z0
    det = a1 * b2 - a2 * b1
    return (c1 * b2 - c2 * b1) / det, (a1 * c2 - a2 * c1) / det, (x0, y0, z0)
def at(c, x, y): dx, dy, (x0, y0, z0) = c; return z0 + dx * (x - x0) + dy * (y - y0)
S_ = [(snap(x), snap(y), z) for x, y, z in P]
cs, cu = coeffs(S_), coeffs(P)
wall = 0.2 + 0.03 * 5.5 + 0.017 * 3.5
r = 2.0 ** -24
for name, c in (("slope from the snapped corners", cs), ("slope from the unsnapped corners", cu)):
    m = max(abs(c[0]), abs(c[1]))
    decal = at(cs, 5.5, 3.5) - (m + r)
    print(f"{name}: m (larger part) {m:.7f}; decal in front of the wall by {wall - decal:.8f}")
print(f"DepthBias with the unsnapped slope: {max(abs(cu[0]), abs(cu[1])) + r:.8f}")
