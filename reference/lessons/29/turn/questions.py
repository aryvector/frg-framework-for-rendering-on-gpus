import math
def floor_uv(x, y, W=256):
    px = (x + 0.5) / W * 2 - 1; py = (y + 0.5) / W * 2 - 1
    below = py + 0.1; depth = 1 / max(below, 0.02)
    return (px * depth * 0.25, depth * 0.25)
def texels(x, y): u, v = floor_uv(x, y); return (u * 64, v * 64)
def lam(x, y, kind='length'):
    t = texels(x, y); tx = texels(x + 1, y); ty = texels(x, y + 1)
    dx = (tx[0] - t[0], tx[1] - t[1]); dy = (ty[0] - t[0], ty[1] - t[1])
    L = lambda d: math.hypot(*d); M = lambda d: max(abs(d[0]), abs(d[1]))
    return dx, dy, {'length': math.log2(max(L(dx), L(dy))), 'maxcomp': math.log2(max(M(dx), M(dy))),
                    'across': math.log2(L(dx)), 'down': math.log2(L(dy)), 'rho': max(L(dx), L(dy)),
                    'uv': math.log2(max(L(dx), L(dy)) / 64), 'sum': math.log2(L(dx) + L(dy))}
print('Q1 log2(4) =', math.log2(4), '| no log2: 4, log2 of 1/4:', math.log2(0.25))
dx, dy = (1, 0), (2, 2)
print('Q2 dx', dx, 'dy', dy, 'rho by length', math.hypot(*dy), 'lambda', math.log2(math.hypot(*dy)),
      '| max component', math.log2(2), 'smaller', math.log2(1), 'sqrt2 x sum', math.log2(math.sqrt(2) * 4), 'sum of lengths', math.log2(1 + math.hypot(*dy)))
print('Q3 log2(64) =', math.log2(64))
dx, dy, r = lam(128, 140)
print('Q4 (128,140): texels', texels(128, 140), 'next down', texels(128, 141), 'next across', texels(129, 140))
print('   dx', dx, 'dy', dy, {k: round(v, 4) for k, v in r.items()})
print('Q5 lambda 1.63: levels 1 and 2, share of level 2:', round(1.63 - 1, 2))
for y in (113, 114, 115, 116):
    print('Q6 row', y, 'below =', (y + 0.5) / 256 * 2 - 1 + 0.1, ' without the 0.1:', (y + 0.5) / 256 * 2 - 1)
print('   first row with p.y > 0 (no 0.1):', next(y for y in range(256) if (y + 0.5) / 256 * 2 - 1 > 0))
for p in ((128, 240), (248, 158), (232, 144), (52, 134), (36, 156), (16, 146), (8, 146), (128, 126)):
    print('  check pixel', p, {k: round(v, 3) for k, v in lam(*p)[2].items() if k in ('length', 'maxcomp', 'across', 'down')})
