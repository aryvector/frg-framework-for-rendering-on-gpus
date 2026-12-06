"""Lesson 14's shader of your own: each variant is one mistake made in the answer, shaders/step-10.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. Each picture is also compared with the
colleague's, renders/slow.frag, which the answer must match to within one level. python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, '/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as the learner runs it; no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-10.frag').read_text()
SLOW = (H.parent / 'renders' / 'slow.frag').read_text()
GUARD = """        if (c.x < 0 || c.y < 0 || c.x > 7 || c.y > 7)
            continue;                                 // no light there: the grid is 8 by 8
"""
V = [
    ('int() in place of floor', [('ivec2(floor(grid))', 'ivec2(grid)')]),
    ('round in place of floor', [('ivec2(floor(grid))', 'ivec2(round(grid))')]),
    ('no - 0.5', [('vec2 grid = uv * 8.0 - 0.5;', 'vec2 grid = uv * 8.0;')]),
    ('no skip outside the grid', [(GUARD, '')]),
    ('the cell clamped, not skipped', [(GUARD, '        c = clamp(c, ivec2(0), ivec2(7));\n')]),
    ('the last column and row skipped', [('c.x > 7 || c.y > 7', 'c.x > 6 || c.y > 6')]),
    ('the index the other way round', [('int i = c.y * 8 + c.x;', 'int i = c.x * 8 + c.y;')]),
    ('three corners, k < 3', [('for (int k = 0; k < 4; ++k)', 'for (int k = 0; k < 3; ++k)')]),
    ('the centre of the corner cell', [('vec2 centre = (vec2(c) + 0.5) / 8.0;', 'vec2 centre = (vec2(corner) + 0.5) / 8.0;')]),
    ('the colour from k, not i', [('cos(6.2831853 * (float(i) / 64.0', 'cos(6.2831853 * (float(k) / 64.0')]),
    ('the size written in, 320 by 200', [('gl_FragCoord.xy / pc.u_resolution', 'gl_FragCoord.xy / vec2(320.0, 200.0)')]),
]
PIX = [(19, 12), (299, 187), (179, 87), (42, 12), (19, 26), (2, 12), (19, 1), (317, 187), (19, 198)]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--headless', '--size', '320', '200', '--out', str(png)],
                   cwd=H / 'variants', capture_output=True, text=True, env=ENV)
    img = np.asarray(Image.open(png).convert('RGB')).astype(int)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(C / 'shader-specs' / 'lesson14.spec')],
                       cwd=H / 'variants', capture_output=True, text=True, env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed, {p: tuple(int(v) for v in img[p[1], p[0]]) for p in PIX}, img
def against(a, b):
    d = np.abs(a - b).max(axis=2); return f'{int((d > 0).sum())} of {d.size} pixels differ, by up to {int(d.max())} of 255'
c, f, p, slow = run(SLOW, 'colleague')
print(f'{"the colleague (renders/slow.frag)":34s} {c}  failing: {f}\n{"":34s} pixels: {p}')
c, f, p, ans = run(REF, 'answer')
print(f'{"the answer":34s} {c}  failing: {f}\n{"":34s} pixels: {p}\n{"":34s} against the colleague: {against(slow, ans)}')
IMG = {}
for name, pairs in V:
    src = REF
    for a, b in pairs:
        assert src.count(a) == 1, name
        src = src.replace(a, b)
    c, f, p, img = run(src, name)
    print(f'{name:34s} {c}  failing: {f}\n{"":34s} pixels: {p}\n{"":34s} against the colleague: {against(slow, img)}; '
          f'against the answer: {against(ans, img)}')
    IMG[name] = img
print(f'{"round against no - 0.5":34s} {against(IMG["round in place of floor"], IMG["no - 0.5"])}')
