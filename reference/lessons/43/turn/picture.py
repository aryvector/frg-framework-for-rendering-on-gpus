"""Lesson 43: what the page says about the pictures and is not in variants.out or make.out, read from the PNGs
variants.py wrote (turn/variants/*.png; no GPU run here) and from a float32 model (numpy, round to nearest).
Run on Windows 11 (numpy 2.5.5) from the pictures variants.py drew there with lavapipe.
python3 picture.py > picture.out"""
from pathlib import Path
import numpy as np
from PIL import Image
V = Path(__file__).resolve().parent / 'variants'
W, H = 512, 256
def load(name): return np.asarray(Image.open(V / f'{name}.png').convert('L')) > 127
def eps_at(row): return 10 ** (-8 + 7 * (1 - (row + 0.5) / H))    # the separation at a row's centre, as the shader has it
def dist(col): return 0.1 * 10000 ** ((col % 256 + 0.5) / 256)
a = load('answer')

print('== the band along the bottom (the answer\'s picture)')
print(f'  rows 228 to 255, every pixel black in both halves: {"yes" if not a[228:].any() else "no"}')
print(f'  row 227 (eps {eps_at(227):.3e}): white pixels, left half {int(a[227, :256].sum())}, right half {int(a[227, 256:].sum())}')
print(f'  pixel (456, 220), eps {eps_at(220):.2e}: {"white" if a[220, 456] else "black"}; its 7 by 7 patch all white: {"yes" if a[217:224, 453:460].all() else "no"}')

print('== the right half above the band (rows 0 to 227): columns with any black pixel')
r = a[:228, 256:]
cols = [x for x in range(256) if not r[:, x].all()]
print(f'  {len(cols)} columns, {int((~r).sum())} black pixels')
for x in cols:
    top = int(np.argmin(r[:, x]))
    print(f'  column {256 + x} (d = {dist(x):.3g}): black from row {top} down; row {top}\'s separation {eps_at(top):.3e}, '
          f'row {top - 1}\'s (white) {eps_at(top - 1):.3e}')

print('== those columns in a float32 model (numpy, round to nearest) of the answer: how many floats d (1 + eps) is above d,')
print('   and whether the two reversed depths are equal, at the top black row and at the white row above it')
f32 = np.float32
N, F = f32(0.1), f32(1000.0)
A, B = -N / (F - N), (F * N) / (F - N)
def model(x, y):
    """The answer's lines for pixel (x, y) of the right half, each rounded to float32: (floats from d to d2, z1 == z2)."""
    d = f32(N * np.power(F / N, f32((x % 256 + 0.5) / 256)))
    eps = f32(np.power(f32(10.0), f32(-8.0 + 7.0 * (1.0 - (y + 0.5) / H))))
    d2 = f32(d * f32(f32(1.0) + eps))
    k, t = 0, d
    while t < d2: t = np.nextafter(t, f32(np.inf)); k += 1
    return k, bool(f32(A + f32(B / d)) == f32(A + f32(B / d2)))
for x in cols:
    top = int(np.argmin(r[:, x]))
    (k1, e1), (k0, e0) = model(256 + x, top), model(256 + x, top - 1)
    print(f'  column {256 + x}: row {top}, {k1} float(s) apart, depths equal: {"yes" if e1 else "no"}; '
          f'row {top - 1}, {k0} floats apart, depths equal: {"yes" if e0 else "no"}')
for y in (209, 210):
    m = [x for x in range(256, 512) if model(x, y)[1]]
    print(f'  row {y}: columns where the model\'s two depths are equal: {len(m)}, {m}; '
          f'of them black in the GPU\'s picture: {sum(not a[y, x] for x in m)}')

print('== the left half: the separation above which every row of 16 columns is at least 99 per cent white')
print('   (the centre of the lowest row that is, as make.out\'s table has it)')
for x0 in (32, 80, 112, 160, 196, 240):
    frac = a[:, x0:x0 + 16].mean(axis=1); k = 0
    while k < H and frac[k] >= 0.99: k += 1
    print(f'  columns {x0} to {x0 + 15}, d = {dist(x0):.3g} to {dist(x0 + 15):.3g}: {eps_at(k - 1):.2e}')
print(f'  column 160 is d = {dist(160):.1f}, column 255 is d = {dist(255):.1f}')

print('== the region the sixth check reads (x 160 to 255, y 120 to 226): mean brightness of each picture')
for p in sorted(V.glob('*.png')):
    if p.name.startswith('.'): continue
    print(f'  {p.stem:40s} {load(p.stem)[120:227, 160:256].mean():.4f}')

print('== reversed as 1 - standard (Step 5\'s picture): its right half against its left half, pixel by pixel')
fl = load('reversed_as_1_standard')
print(f'  pixels of the right half that differ from the left half: {int((fl[:, 256:] != fl[:, :256]).sum())} of {256 * H}')
print(f'  its left half against the answer\'s left half: {int((fl[:, :256] != a[:, :256]).sum())} pixels differ')

print('== the GPU\'s order, (a d + b) / d, against the answer')
g = load('the_gpu_s_order_a_d_b_d_not_a_mistake'); diff = g != a
edge = np.zeros_like(a)                                             # a pixel beside one of the other colour
edge[:, :-1] |= a[:, :-1] != a[:, 1:]; edge[:, 1:] |= a[:, :-1] != a[:, 1:]
edge[:-1, :] |= a[:-1, :] != a[1:, :]; edge[1:, :] |= a[:-1, :] != a[1:, :]
near = np.zeros_like(a); R = 3
for dy in range(-R, R + 1):
    for dx in range(-R, R + 1):
        sh = np.zeros_like(a)
        sh[max(-dy, 0):H + min(-dy, 0), max(-dx, 0):W + min(-dx, 0)] = edge[max(dy, 0):H + min(dy, 0), max(dx, 0):W + min(dx, 0)]
        near |= sh
print(f'  pixels that differ: {int(diff.sum())} of {diff.size}; left half {int(diff[:, :256].sum())}, right half {int(diff[:, 256:].sum())}')
print(f'  of them, within 3 pixels of an edge between black and white in the answer: {int((diff & near).sum())}')

print('== a float32 model (numpy, round to nearest) of the reversed depths over the 7 by 7 patch at two pixels')
for px, py in ((456, 180), (456, 220)):
    steps, equal = [], 0
    for y in range(py - 3, py + 4):
        for x in range(px - 3, px + 4):
            d = f32(N * np.power(F / N, f32((x % 256 + 0.5) / 256)))
            eps = f32(np.power(f32(10.0), f32(-8.0 + 7.0 * (1.0 - (y + 0.5) / H))))
            d2 = f32(d * f32(f32(1.0) + eps))
            q1, q2 = f32(B / d), f32(B / d2)
            z1, z2 = f32(A + q1), f32(A + q2)
            steps.append(abs(float(z1) - float(z2)) / float(min(np.spacing(z1), np.spacing(z2))))
            hit = False                                              # one of the two divisions 1 unit in the last place off
            for q, other, first in ((q1, q2, True), (q2, q1, False)):
                for way in (np.inf, -np.inf):
                    off = np.nextafter(q, f32(way))
                    if f32(A + off) == f32(A + other): hit = True
            equal += hit
    print(f'  ({px}, {py}), eps {eps_at(py):.2e}: the two depths differ by {min(steps):.1f} to {max(steps):.1f} float steps;'
          f' pixels of 49 that one division off by 1 unit in the last place makes equal: {equal}')
