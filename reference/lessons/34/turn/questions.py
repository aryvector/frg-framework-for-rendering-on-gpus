"""Lesson 34, Step 11: every question's answer, and the usual wrong answers its tolerance must exclude.
python3 questions.py > questions.out"""
def check(name, answer, tol, wrong):
    print(f'{name}: answer {answer:.4f}, tolerance {tol}')
    for w, why in wrong:
        print(f'    wrong {w:9.4f}  {"OUTSIDE" if abs(w - answer) > tol else "INSIDE "}  {why}')
dot = lambda a, b: sum(x * y for x, y in zip(a, b))
T, B, N = (0, 0, -1), (0, 1, 0), (1, 0, 0)
V = (0.6, 0.48, 0.64)
mat3V = tuple(T[k] * V[0] + B[k] * V[1] + N[k] * V[2] for k in range(3))
check('Q1 Vt.x on the side face, V (0.6, 0.48, 0.64)', dot(V, T), 0.01, [(mat3V[0], 'mat3(T, B, N) * V'), (V[0], 'Vt = V'), (-dot(V, T), 'sign turned')])
print('    |V| =', round(dot(V, V) ** 0.5, 4), ' mat3(T, B, N) * V =', mat3V, ' Vt =', (dot(V, T), dot(V, B), dot(V, N)))
vt = (-0.81, 0.36, 0.47); k = 0.04
a = vt[0] / max(vt[2], 0.05) * k * 64
check('Q2 along.x at height 1, in texels, the side face', a, 0.05, [(vt[0] * k * 64, 'not divided by Vt.z'), (a / 64, 'in uv, not texels'),
                                                     (-a, 'sign turned'), (vt[2] / vt[0] * k * 64, 'divided the other way')])
check('Q3 the shift per Vt.xy where Vt.z = 0.07', 1 / max(0.07, 0.05), 0.1, [(20, 'the clamp taken to act'), (0.07, 'Vt.z itself'), (1 / 0.3, 'clamp 0.3')])
check('Q4 tests in the loop, kSteps 16', 17, 0.5, [(16, 'i < kSteps'), (18, 'one too many'), (33, 'kSteps 32\'s')])
def march(steps, along=3.32, ge=True):
    for i in range(steps + 1):
        h = 1 - i / steps; off = along * h
        tex = 0 if 2 <= off < 5 else 1
        if (tex >= h) if ge else (tex > h): return i, h, off
print('    the march, 32 steps:', march(32), ' 4 steps:', march(4), ' with >:', march(32, ge=False))
i, h, off = march(32)
check('Q5 the test that stops', i, 0.2, [(12, 'the last test over the mortar'), (12.72, 'not rounded up to a test'), (19, 'counted from the bottom, 32 - 13')])
check('Q6 one step on a brick\'s blurred edge, h = 0.25: the shift in texels', 3.32 * 0.25, 0.02, [(3.32, 'the shift for height 1'), (0, 'none'), (0.25, 'the height itself')])
