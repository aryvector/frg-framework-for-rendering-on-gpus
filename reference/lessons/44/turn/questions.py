"""Lesson 44, Step 10's answers and the wrong answers each tolerance excludes. python3 questions.py > questions.out"""
import math
x = (128.5 / 512 * 2) % 1 * 2 - 1; y = 51.5 / 256 * 2 - 1
print('Q1 p at (128, 51):', x, y, 'from near', math.hypot(x, y + 0.3), 'from far', math.hypot(x + 0.3, y - 0.2), 'from mid', math.hypot(x - 0.3, y - 0.2))
print('   y up', math.hypot(x, -y + 0.3), 'no * 2 - 1', math.hypot(128.5 / 256, 51.5 / 256 + 0.3), 'pixel corner', math.hypot(0, 51 / 128 - 1 + 0.3))
over = lambda s, d: [s[i] + d[i] * (1 - s[3]) for i in range(4)]
pm = lambda c: [c[0] * c[3], c[1] * c[3], c[2] * c[3], c[3]]
R, G, B, K = [1, 0, 0, .5], [0, 1, 0, .5], [0, 0, 1, .5], [0, 0, 0, 1]
print('Q2 red under blue:', over(pm(B), over(pm(R), K))[0] * 255, ' red over blue', over(pm(R), over(pm(B), K))[0] * 255,
      ' not premultiplied', over(B, over(R, K))[0] * 255)
l = over(pm(B), over(pm(G), over(pm(R), [0, 0, 0, 0])))
print('Q3 layer of three alpha:', l[3], ' added', 1.5, ' product', 0.125)
print('Q4 straight formula, layer blue 0.5 alpha 0.5 over black:', (0.5 * 0.5 + 0 * 0.5) * 255, ' right', 0.5 * 255)
print('Q5 diameter px:', 0.9 * 128, ' radius', 0.45 * 128, ' p 0 to 1', 0.9 * 256)
