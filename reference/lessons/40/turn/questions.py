"""Lesson 40, Step 10's questions: every answer, and the usual slips. python3 questions.py > questions.out"""
import math
import numpy as np
def reflect(I, N): return I - 2 * np.dot(N, I) * N
N = np.array([0.0, 0.6, 0.8]); V = np.array([0.0, 0.0, 1.0])
print('Q1 R = reflect(-V, N), N = (0, 0.6, 0.8), V = (0, 0, 1)')
print(f'   N.V = {N @ V:.2f}; R = {reflect(-V, N)}   slips: reflect(V, N) = {reflect(V, N)}; N itself {N}; '
      f'reflect(N, -V) = {reflect(N, -V)}')
F0 = 0.04
F = lambda c: F0 + (1 - F0) * (1 - c) ** 5
print('Q2 F at N.V = 0.1')
print(f'   0.9^5 = {0.9 ** 5:.5f}; x 0.96 = {0.96 * 0.9 ** 5:.4f}; F = {F(0.1):.4f}   slips: F0 {F0}; the cosine for 1 - cos '
      f'{F(0.9):.4f}; the power alone {0.9 ** 5:.5f}; F0 plus the whole power {F0 + 0.9 ** 5:.5f}')
print('Q3 the ring u = 0.25: how far from N')
u = 0.25
print(f'   r = sqrt(u) = {math.sqrt(u):.4f}, height sqrt(1 - u) = {math.sqrt(1 - u):.4f}, the angle {math.degrees(math.asin(math.sqrt(u))):.2f}'
      f'   slips: r = u, the height left at sqrt(1 - u) (the measured variant): atan({u} / {math.sqrt(1 - u):.4f}) = {math.degrees(math.atan2(u, math.sqrt(1 - u))):.2f}; r = u, lifted onto the hemisphere: {math.degrees(math.asin(u)):.2f}; '
      f'spread evenly over the hemisphere, height 1 - u: '
      f'{math.degrees(math.acos(1 - u)):.2f}; u itself x 90: {u * 90:.1f}')
print('Q4 the cross product of up with N = (0, 0.6, 0.8)')
up = np.array([0.0, 1.0, 0.0]); c = np.cross(up, N)
print(f'   up x N = {c}, length {np.linalg.norm(c):.4f} = sin(angle between them) = sqrt(1 - 0.6^2) = {math.sqrt(1 - 0.36):.4f}'
      f'   slips: 1 (taken as unit length); the cosine 0.6; with N straight up: {np.linalg.norm(np.cross(up, up)):.1f}')
print('Q5 the white furnace at the rim without 1 - F, F = 0.607: albedo 1, every face 1, kEnvironment 0.5')
f = F(0.1)
print(f'   (1 x 1 x 1 + F x 1) x 0.5 = {(1 + f) * 0.5:.4f}, x 255 = {(1 + f) * 0.5 * 255:.2f}   with 1 - F: {((1 - f) + f) * 0.5 * 255:.2f}; '
      f'the mirror left out too: {1 * 0.5 * 255:.2f}; F near 1: {(1 + 1) * 0.5 * 255:.0f}; slip 1 - F kept: {(1 - f) * 0.5 * 255:.2f}; '
      f'61 per cent: {(1 + f) - 1:.3f}')
print('worked: Q1 N.I =', N @ -V, ', 2 x 0.8 =', 1.6, '; Q3 207 - 198 =', 207 - 198, ', 198 - 183 =', 198 - 183,
      '; Q4 1 - 0.36 =', round(1 - 0.36, 2), '; Q5 1.607 x 0.5 =', round(1.607 * 0.5, 4),
      '; reflect(V, N) at the third pixel: 161 - 138 =', 161 - 138)
