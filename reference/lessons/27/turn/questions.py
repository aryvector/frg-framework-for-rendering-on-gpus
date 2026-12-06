"""Lesson 27, Step 11's questions: every answer, and the wrong answers each tolerance must refuse.
The far scene is lesson27-far.spec's: 240 by 240 at u_time = 3, texels-6x4.png (6 by 4)."""
import math
def rep(i, n): r = abs(i) % n; return n - r if (i < 0 and r != 0) else r
def mir(i, n): a = rep(i, 2 * n) - n; m = a if a >= 0 else -(1 + a); return (n - 1) - m
no_guard = lambda i, n: n - abs(i) % n if i < 0 else abs(i) % n
abs_only = lambda i, n: abs(i) % n
clamp = lambda i, n: min(max(i, 0), n - 1)
not_turned = lambda i, n: (lambda a: a if a >= 0 else -(1 + a))(rep(i, 2 * n) - n)
A = lambda i, n: i + n if i < 0 else i % n
B = lambda i, n: -(1 + i) if i < 0 else (2 * n - 1 - i if i >= n else i)
def coord(px, T): return (px + 0.5) / 240 * 3 - 1 - T
def num(px, T, n): x = coord(px, T) * n; return x, math.floor(x), int(x)
x, f, t = num(233, 3, 6)
print('Q1 (233, 229) across, time 3, n 6: u =', round(x, 4), 'floor', f, 'answer', rep(f, 6),
      '| int()', rep(t, 6), 'abs only', abs_only(f, 6), 'A', A(f, 6), 'clamp', clamp(f, 6),
      'hard-coded 8', rep(math.floor(coord(233, 3) * 8), 8), 'sizes swapped', rep(f, 4), 'no scroll', rep(num(233, 0, 6)[1], 6))
x, f, t = num(6, 3, 6)
print('Q2 (6, 229) across, time 3, n 6: u =', round(x, 4), 'floor', f, 'answer', rep(f, 6),
      '| int()', rep(t, 6), 'A', A(f, 6), 'no guard', no_guard(f, 6), 'hard-coded 8', rep(math.floor(coord(6, 3) * 8), 8),
      'no scroll', rep(num(6, 0, 6)[1], 6))
x, f, t = num(125, 3, 4)
print('Q3 (125, 125) down, time 3, n 4: v =', round(x, 4), 'floor', f, 'a =', rep(f, 8) - 4, 'answer', mir(f, 4),
      '| repeat', rep(f, 4), 'not turned', not_turned(f, 4), 'int()', mir(t, 4), 'clamp', clamp(f, 4), 'B', B(f, 4),
      'sizes swapped', mir(f, 6), 'no scroll', mir(num(125, 0, 4)[1], 4))
x, f, t = num(9, 3, 4); r = mir(f, 4)
print('Q4 (233, 9) down, time 3, n 4: v =', round(x, 4), 'floor', f, 'row', r, 'green', 16 + 32 * r,
      '| B', B(f, 4), '(outside: black, 0)', 'int() green', 16 + 32 * mir(t, 4), 'not turned green', 16 + 32 * not_turned(f, 4),
      'sizes swapped green', 16 + 32 * mir(f, 6), 'repeat green', 16 + 32 * rep(f, 4))
print('Q5 Repeat(-17, 8)', rep(-17, 8), '| A', A(-17, 8), 'sign-keeping', int(math.fmod(-17, 8)), 'abs only', abs_only(-17, 8), 'clamp', clamp(-17, 8))
print('Q6 MirroredRepeat(24, 8)', mir(24, 8), '| B', B(24, 8), 'repeat', rep(24, 8), 'clamp', clamp(24, 8), 'not turned', not_turned(24, 8),
      '; at 25: mirror', mir(25, 8), 'clamp', clamp(25, 8))
