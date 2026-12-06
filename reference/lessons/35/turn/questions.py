"""Lesson 35, Step 11: every question's answer, and the usual wrong answers its tolerance must exclude.
python3 questions.py > questions.out"""
import math
def check(name, answer, tol, wrong):
    print(f'{name}: answer {answer:.4f}, tolerance {tol}')
    for w, why in wrong:
        print(f'    wrong {w:9.4f}  {"OUTSIDE" if abs(w - answer) > tol else "INSIDE "}  {why}')
s = 48
f48 = (s + 8) / (8 * math.pi)
check('Q1 the factor at s = 48', f48, 0.01, [((s + 8) / 8, 'no pi'), ((s + 2) / (2 * math.pi), '(s + 2) / (2 pi), the facets\' factor'),
                                          (8 * math.pi / (s + 8), 'upside down'), (40 / (8 * math.pi), 's = 32\'s factor'), (1.0, 'no factor')])
f = 40 / (8 * math.pi)
cosL = 0.73
d = 0.5 / math.pi * 2.0 * cosL * 255
check('Q2 the diffuse red at cosL 0.73', d, 1, [(0.5 * 2.0 * cosL * 255, 'no division by pi'), (d * f, 'the factor on the diffuse too'),
                                               (0.5 / math.pi * cosL * 255, 'kLight left out'), (0.5 / math.pi * 2.0 * 255, 'no cosine')])
plain48 = 8 * math.pi * (48 + 2 ** (-24)) / (50 * 52)
print(f'    the plain lobe at s = 48, exact: {plain48:.4f}; the factor: {f48:.4f}')
check('Q3 the normalised lobe at s = 48, from 0.464', 0.464 * f48, 0.005, [(0.464, 'plain, no factor'), (1.0, 'exactly 1 assumed'),
                                                    (0.464 * 50 / (2 * math.pi), 'the facets\' factor'), (0.464 * f, 's = 32\'s factor')])
print(f'    at s = 32: 0.657 x 1.592 = {0.657 * 1.592:.4f}; 0.657 x 1.59 = {0.657 * 1.59:.4f}')
check('Q4 red, diffuse plus specular, kSpecular 0.4', 0.5 + 0.4 * 1.046, 0.005, [(0.5 + 0.4, 'the lobe taken as 1'), (0.5 + 0.4 * 0.657, 'the plain lobe'),
                                                    (0.5 + 0.3 * 1.046, 'kSpecular 0.3, this lesson\'s'), (0.5 * 0.4 * 1.046, 'multiplied, not added')])
print(f'    kSpecular that reaches 1: {0.5 / 1.046:.4f}')
check('Q5 outside the cosine, how many times brighter, cosL 0.42', 1 / 0.42, 0.03, [(0.42, 'the cosine itself'), (1.0, 'the same'),
                                                    (1 / 0.42 ** 2, 'divided twice'), (1 - 0.42, 'one minus the cosine')])
