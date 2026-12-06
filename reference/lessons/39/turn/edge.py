"""Lesson 39: how many pixels "no G" leaves far too bright on the sphere's lit edge, in the checks' 256 by 256 picture
(variants/answer-sphere.png and no_g-sphere.png, made by variants.py) and in the 368 by 368 pair the page shows
(COURSE/lessons/images/39-right.png and 39-no-g.png, made by renders/measure39.py); and what the two mistakes that
change only the rim change. python3 edge.py COURSE > edge.out   (reads pictures only; run variants.py first)"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
def load(p): return np.asarray(Image.open(p).convert('RGB')).astype(int)
def far(a, b, label):
    d = np.abs(b - a).max(-1)
    ys, xs = np.where(d > 50)
    print(f'{label}: pixels more than 50 off: {len(xs)}; pure white (255, 255, 255) among them: {sum(1 for x, y in zip(xs, ys) if b[y, x].min() == 255)}')
    for x, y in zip(xs, ys):
        print(f'  ({x}, {y}): {tuple(int(c) for c in b[y, x])}, the model {tuple(int(c) for c in a[y, x])}')
A = load(H / 'variants' / 'answer-sphere.png')
far(A, load(H / 'variants' / 'no_g-sphere.png'), 'no G, 256 by 256 (the checks\' picture)')
far(load(C / 'lessons' / 'images' / '39-right.png'), load(C / 'lessons' / 'images' / '39-no-g.png'), 'no G, 368 by 368 (the page\'s picture)')
row = np.where(A[142].sum(-1) > 0)[0]
print(f'row 142 of the answer: the sphere covers x = {row[0]} to {row[-1]}')
for name, f in (('no floor on the division', 'no_floor_on_the_division-sphere.png'), ('cosV not kept from going below 0', 'cosv_not_kept_from_going_below_0-sphere.png')):
    b = load(H / 'variants' / f); d = np.abs(b - A).max(-1); ys, xs = np.where(d > 0)
    print(f'{name}: pixels that differ from the answer at all: {len(xs)}: ' + ', '.join(f'({x}, {y}) {tuple(int(c) for c in b[y, x])} for {tuple(int(c) for c in A[y, x])}' for x, y in zip(xs, ys)))
