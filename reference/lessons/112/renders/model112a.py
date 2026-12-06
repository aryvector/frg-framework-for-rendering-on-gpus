#!/usr/bin/env python3
"""App A's hand-placed boats against the beam's six planes, worked out apart from the app, in double (numpy):
    python3 model112a.py > model112a.out
The camera is the README's: Common::Perspective(50 degrees, 1.6, 1, 64) (glm's perspectiveRH_ZO with y flipped) times
LookAt from the lamp (0, 4, 34) towards (0, 4, 33). Each plane is a row sum of the matrix, scaled to a normal of
length 1 (Lesson 85, Step 5). For each boat: the margin on each plane (the plane's sum at the centre, plus the radius),
and the bound 10 u times the sum of the five terms' sizes, u = 2^-24, on the plane where the margin is least (each of
the three products and four sums off by less than one ULP, at most 2 u of its result: no rounding mode is declared)."""
import math
import numpy as np

fov, aspect, near, far = math.radians(50), 1.6, 1.0, 64.0
f = 1 / math.tan(fov / 2)
P = np.zeros((4, 4))
P[0, 0], P[1, 1], P[2, 2], P[3, 2], P[2, 3] = f / aspect, -f, far / (near - far), -1, -(far * near) / (far - near)
eye, fw = np.array([0, 4, 34.]), np.array([0, 0, -1.])
side = np.cross(fw, [0, 1, 0]); up = np.cross(side, fw)
V = np.eye(4)
V[0, :3], V[1, :3], V[2, :3] = side, up, -fw
V[0, 3], V[1, 3], V[2, 3] = -side @ eye, -up @ eye, fw @ eye
M = P @ V
rows = [M[3] + M[0], M[3] - M[0], M[3] + M[1], M[3] - M[1], M[2], M[3] - M[2]]
planes = [r / np.linalg.norm(r[:3]) for r in rows]
names = ['left', 'right', 'top', 'bottom', 'near', 'far']
u = 2.0 ** -24
boats = [((-27, 0, 0), None), ((0, 4, 33.4), 0.3), ((6, 30, 4), 1.5), ((34, 0, -10), 1), ((0, 0, -32), 1),
         ((0, 0, 38), 1), ((-19.1, 0, 10), 1), ((-36, 0, 20), 1), ((0, 0, 0), 1.2), ((-6, 0, -8), 1)]
print('the planes (normal, distance):')
for n, p in zip(names, planes):
    print(f'  {n:6} ({p[0]: .5f}, {p[1]: .5f}, {p[2]: .5f}) {p[3]: .5f}')
print('boat  centre            radius   least margin, plane     bound there    verdict')
for i, (c, r) in enumerate(boats):
    c = np.array(c, float)
    if r is None:
        r = -(planes[0][:3] @ c + planes[0][3])
    margins = [p[:3] @ c + p[3] + r for p in planes]
    k = int(np.argmin(margins))
    terms = list(planes[k][:3] * c) + [planes[k][3], r]
    bound = 10 * u * sum(abs(t) for t in terms)
    m = margins[k]
    verdict = 'cull' if m < -bound else ('either' if m <= bound else 'keep')
    print(f'{i:4}  {str(tuple(float(x) for x in c)):17} {r:7.4f}  {m:10.4f} {names[k]:6}  {bound:12.2e}    {verdict}')
