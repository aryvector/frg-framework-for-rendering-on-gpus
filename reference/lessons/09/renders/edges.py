"""The angles between the two vertex normals at the ends of every triangle edge of shadertool's low-poly sphere.
Mirrors make_sphere(ctx, 6, 12) in shadertool/src/shadertool.cpp (the same loops, positions and index order); on a unit
sphere centred at the origin the normal is the position."""
import math
RINGS, SECTORS = 6, 12
v = []
for r in range(RINGS + 1):
    phi = r / RINGS * math.pi
    for s in range(SECTORS + 1):
        theta = s / SECTORS * 2 * math.pi
        v.append((math.sin(phi) * math.cos(theta), math.cos(phi), math.sin(phi) * math.sin(theta)))
stride, edges = SECTORS + 1, {}
for r in range(RINGS):
    for s in range(SECTORS):
        a = r * stride + s; b = a + stride
        # the triangles (a, b, a+1) and (a+1, b, b+1): edges along a ring, down a meridian, and the diagonal b to a+1
        for i, j, kind in ((a, a + 1, 'ring'), (b, b + 1, 'ring'), (a, b, 'meridian'), (a + 1, b + 1, 'meridian'),
                           (b, a + 1, 'diagonal')):
            d = max(-1.0, min(1.0, sum(x * y for x, y in zip(v[i], v[j]))))
            edges[(min(i, j), max(i, j))] = (kind, round(math.degrees(math.acos(d)), 2))
angles = {}
for kind, ang in edges.values():
    if ang > 0: angles.setdefault(ang, set()).add(kind)   # 0: both ends at a pole, the same point
print('low sphere: degrees between the normals at the two ends of a triangle edge')
for ang in sorted(angles):
    print(f'  {ang:6.2f}  {", ".join(sorted(angles[ang]))}')
big = max(angles)
print(f'halfway along the {big:.2f}-degree edges the blend is cos({big / 2:.2f}) = {math.cos(math.radians(big / 2)):.4f} long')
