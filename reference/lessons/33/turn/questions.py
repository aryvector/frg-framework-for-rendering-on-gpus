"""Lesson 33, Step 11: every question's answer, and the usual wrong answers its tolerance must exclude.
python3 questions.py > questions.out (run from anywhere; reads ../renders/normalmap.png)"""
import math
from pathlib import Path
from PIL import Image
H = Path(__file__).resolve().parent
m = Image.open(H.parent / 'renders' / 'normalmap.png').convert('RGB')
def dec(c): return c / 255 * 2 - 1
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def dot(a, b): return sum(x*y for x, y in zip(a, b))
def unit(a): l = math.sqrt(dot(a, a)); return tuple(x / l for x in a)
def check(name, answer, tol, wrong):
    print(f'{name}: answer {answer:.4f}, tolerance {tol}')
    for w, why in wrong:
        print(f'    wrong {w:9.4f}  {"OUTSIDE" if abs(w - answer) > tol else "INSIDE "}  {why}')
# Q1: one texel, decoded
c = m.getpixel((20, 32))
print('Q1 texel column 20, row 32:', c)
check('Q1 x decoded', dec(c[0]), 0.005, [(c[0] / 255, 'not decoded: rgb / 255'), (-dec(c[0]), 'sign turned'),
                                          (c[0] / 255 * 2, 'times 2, no minus 1'), (c[0] / 255 - 0.5, 'minus 0.5, no times 2')])
# the screen steps, in thousandths: across and down
dpdx, dpdy = (12, 0, 2), (1, 0, 16)
duvdx, duvdy = (6, 1), (0.5, 8)
det = duvdx[0] * duvdy[1] - duvdx[1] * duvdy[0]
check('Q2 det, in millionths', det, 0.05, [(duvdx[0] * duvdy[1] + duvdx[1] * duvdy[0], 'plus for minus'),
                                          (-det, 'the products the other way round'), (duvdx[0] * duvdy[1], 'only the first product')])
dpdu = tuple((a * duvdy[1] - b * duvdx[1]) / det for a, b in zip(dpdx, dpdy))
dpdv = tuple((b * duvdx[0] - a * duvdy[0]) / det for a, b in zip(dpdx, dpdy))
print('    dP/du =', dpdu, ' dP/dv =', dpdv)
check('Q3 dP/du x', dpdu[0], 0.02, [(dpdu[0] * det, 'not divided by det'), (1.0, 'made unit length: T, not dP/du'),
                                    (1 / dpdu[0], 'upside down'), (dpdx[0] * duvdy[1], 'the first product only, 96, not divided')])
N, T = (0, 1, 0), unit(tuple(a - b for a, b in zip(dpdu, (0, 0, 0))))
ct = cross(N, T)
print('    N x T =', ct)
check('Q4 dot(N x T, dP/dv)', dot(ct, dpdv), 0.05, [(dot(cross(T, N), dpdv), 'cross(T, N)'), (dot(ct, unit(dpdv)), 'dP/dv normalised: the sign only'),
                                                    (0.0, 'dP/du for dP/dv')])
# Q5 the mirror image: u' = 1 - u
duvdx2, duvdy2 = (-duvdx[0], duvdx[1]), (-duvdy[0], duvdy[1])
det2 = duvdx2[0] * duvdy2[1] - duvdx2[1] * duvdy2[0]
dpdu2 = tuple((a * duvdy2[1] - b * duvdx2[1]) / det2 for a, b in zip(dpdx, dpdy))
print('    mirrored: det =', det2, ' dP/du =', dpdu2)
check("Q5 dP/du' x, mirrored", dpdu2[0], 0.02, [(-dpdu2[0], 'det taken as positive'), (dpdu2[0] * det2, 'not divided by det: 95'),
                                               (unit(tuple(x * det2 for x in dpdu2))[0], 'not divided, then normalised: +1')])
# Q6 the far side's texel, row 16, column 32, turned by T = +x, B = +z, N = +y
c = m.getpixel((32, 16)); tn = tuple(dec(x) for x in c)
print('Q6 texel column 32, row 16:', c, '->', tuple(round(x, 4) for x in tn))
T, B, N = (1, 0, 0), (0, 0, 1), (0, 1, 0)
n = unit(tuple(tn[0] * t + tn[1] * b + tn[2] * nn for t, b, nn in zip(T, B, N)))
nb = unit(tuple(tn[0] * t - tn[1] * b + tn[2] * nn for t, b, nn in zip(T, B, N)))
check("Q6 n's z", n[2], 0.005, [(nb[2], 'B = cross(N, T) = -z'), (unit(tn)[2], 'the map used as a world direction'),
                                (tn[2], "tn's z, unturned and unnormalised"), (tn[1], "tn's y, not normalised: inside or not")])
print('    unnormalised length of the turned normal:', round(math.sqrt(dot(tn, tn)), 4))
