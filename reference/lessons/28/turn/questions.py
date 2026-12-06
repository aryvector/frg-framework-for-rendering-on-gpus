"""Lesson 28, Step 12's questions: every answer, and the wrong answers each tolerance must refuse. p = u - 0.5, with
u = s x w (Step 2); q the same down. texels.png is 8 by 8 on 256 pixels; texels-6x4.png is 6 by 4."""
import math
frac = lambda x: x - math.floor(x)
def p_(px, n, shift=0.5, W=256): return (px + 0.5) / W * n - shift
col = lambda i: 16 + 32 * i
x = p_(100, 8); print('Q1 (100, 100) alpha:', frac(x), '| no half', frac(p_(100, 8, 0)), '1 - alpha', 1 - frac(x))
x6 = p_(100, 6); x4 = p_(100, 4)
print('Q2 6x4 (100, 100) exact red:', 16 + 32 * x6, 'green', 16 + 32 * x4, '| sizes swapped red', 16 + 32 * x4,
      'hard-coded 8 red', 16 + 32 * p_(100, 8), 'no half red', 16 + 32 * p_(100, 6, 0), 'nearest red', col(math.floor(100.5 / 256 * 6)))
ax = frac(p_(40, 8)); qy = p_(210, 8); by = frac(qy)
print('Q3 (40, 210): alpha', ax, 'beta', by, 'j0', math.floor(qy), 'green right', col(math.floor(qy)) + 32 * by,
      'green with alpha', col(math.floor(qy)) + 32 * ax)
x = p_(5, 8); print('Q4 (5, 100): p', x, 'i0', math.floor(x), 'alpha', frac(x), '| no half', frac(p_(5, 8, 0)), '1 - alpha', 1 - frac(x),
      'int() weight (p - int(p))', x - int(x),
      'repeat red (column 7 for column -1)', col(7) * (1 - frac(x)) + col(0) * frac(x))
x = p_(250, 8); print('Q5 (250, 100): p', x, 'i0', math.floor(x), 'i1', math.floor(x) + 1, '| clamped', 7, 'unclamped red (zeros)', (1 - frac(x)) * 240)
x = p_(48, 8, 0); print('Q6 (48, 100) no half: u', x, 'alpha', frac(x), '| with the half', frac(p_(48, 8)), '1 - alpha', 1 - frac(x),
      'red without', 16 + 32 * x, 'red with', 16 + 32 * p_(48, 8))
