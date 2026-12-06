"""Lesson 39, Step 10's questions: every answer, and the usual slips. python3 questions.py > questions.out"""
import math
r = 0.4; a = r * r
def D(c, a=a, pi=True, sq=True):
    d = c * c * (a * a - 1) + 1
    return a * a / ((math.pi if pi else 1) * (d * d if sq else d))
print('Q1 D facing N exactly, roughness 0.5 (and 0.4 for comparison)')
r5 = 0.5; a5 = r5 * r5
print(f'   roughness 0.5: a = {a5}, 1 / (pi a^2) = {D(1, a=a5):.3f}   slips: a = roughness {D(1, a=r5):.3f}; no pi {D(1, a=a5, pi=False):.3f}; ratio a=r to a=r^2: {D(1, a=a5) / D(1, a=r5):.2f}')
print(f'   a = {a:.4f}, D(1) = 1 / (pi a^2) = {D(1):.3f}   slips: a = roughness {D(1, a=r):.3f}; no pi {D(1, pi=False):.3f}; '
      f'1 / (pi a) {1 / (math.pi * a):.3f}')
print('Q2 D at cos(N to H) = 0.95')
d = 0.95 ** 2 * (a * a - 1) + 1
print(f'   d = 0.9025 x ({a * a:.4f} - 1) + 1 = {d:.5f}; d^2 = {d * d:.6f}; D = {a * a:.4f} / (pi x {d * d:.6f}) = {D(0.95):.4f}'
      f'   slips: d not squared {D(0.95, sq=False):.4f}; a = roughness {D(0.95, a=r):.4f}; no pi {D(0.95, pi=False):.4f}; '
      f'the angle {math.degrees(math.acos(0.95)):.1f} degrees; D(0.95) / D(1) = {D(0.95) / D(1):.4f}')
k = (r + 1) ** 2 / 8
print('Q3 k for roughness 0.5 (and 0.4)')
print(f'   roughness 0.5: (1.5)^2 / 8 = {1.5 ** 2 / 8:.5f}   slips: a / 2 = {0.25 / 2:.4f}; (r + 1) / 8 = {1.5 / 8:.4f}; r^2 / 8 = {0.25 / 8:.5f}; (r + 1)^2 = 2.25')
print(f'   k = (1.4)^2 / 8 = {k:.4f}   slips: a / 2 = {a / 2:.4f}; (r + 1) / 8 = {(r + 1) / 8:.4f}; r^2 / 8 = {r * r / 8:.4f}; '
      f'(r + 1)^2 = {(r + 1) ** 2:.4f}')
G1 = lambda c, k=k: c / (c * (1 - k) + k)
print('Q4 G1 at a cosine of 0.1')
print(f'   0.1 x (1 - k) = {0.1 * (1 - k):.4f}; + k = {0.1 * (1 - k) + k:.4f}; G1 = {G1(0.1):.4f}   slips: 1 (no G); '
      f'k and 1 - k swapped {0.1 / (0.1 * k + (1 - k)):.4f}; k = a / 2 {G1(0.1, a / 2):.4f}; G1(1) = {G1(1.0):.4f}')
print('Q5 without G, how many times as large, both cosines 0.1')
print(f'   G = G1(0.1)^2 = {G1(0.1) ** 2:.4f}; 1 / G = {1 / G1(0.1) ** 2:.2f}   slips: one factor only {1 / G1(0.1):.2f}; '
      f'G itself {G1(0.1) ** 2:.3f}')
print('worked: Q1 12.43 / 1.99 =', round(D(1) / D(1, a=r), 2), '; Q2 141 - 51 =', 141 - 51, '; Q5 4 x 0.1 x 0.1 =', round(4 * 0.1 * 0.1, 2),
      ', 4 / 0.04 =', round(4 / 0.04), '; G1 rounded 0.312^2 =', round(0.312 ** 2, 4), ', 1 / that =', round(1 / 0.312 ** 2, 2),
      '; acos 0.1 =', round(math.degrees(math.acos(0.1)), 1), '; acos 0.95 =', round(math.degrees(math.acos(0.95)), 1))
