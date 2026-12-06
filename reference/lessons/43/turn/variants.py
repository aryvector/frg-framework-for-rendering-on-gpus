"""Lesson 43's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. Each picture is compared with the answer's,
pixel by pixel. python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
ENV = {**os.environ, 'FRG_NO_RECORD': '1'}   # no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-11.frag').read_text()
SPEC = C / 'shader-specs' / 'lesson43.spec'
A_B = """    float a = reversed ? -kNear / (kFar - kNear) : kFar / (kFar - kNear);              // reversed: 1 at the near plane,
    float b = reversed ? kFar * kNear / (kFar - kNear) : -kFar * kNear / (kFar - kNear);   // 0 at the far one
"""
STD_A_B = """    float a = kFar / (kFar - kNear);
    float b = -kFar * kNear / (kFar - kNear);
"""
Z = """    precise float z1 = a + b / d;
    precise float z2 = a + b / d2;
"""
V = [
    ('reversed as 1 - standard', [(A_B, STD_A_B), (Z, Z + """    z1 = reversed ? 1.0 - z1 : z1;
    z2 = reversed ? 1.0 - z2 : z2;
""")]),
    ('linear depth', [(Z, """    precise float z1 = (d - kNear) / (kFar - kNear);
    precise float z2 = (d2 - kNear) / (kFar - kNear);
    z1 = reversed ? 1.0 - z1 : z1;
    z2 = reversed ? 1.0 - z2 : z2;
""")]),
    ('standard depth in both halves', [(A_B, STD_A_B)]),
    ('the halves swapped', [('bool reversed = v_uv.x >= 0.5;', 'bool reversed = v_uv.x < 0.5;')]),
    ('no fract: u = v_uv.x * 2', [('float u = fract(v_uv.x * 2.0);', 'float u = v_uv.x * 2.0;')]),
    ('u not doubled: u = v_uv.x', [('float u = fract(v_uv.x * 2.0);', 'float u = v_uv.x;')]),
    ('the distance on a straight axis', [('float d = kNear * pow(kFar / kNear, u);', 'float d = mix(kNear, kFar, u);')]),
    ('the distance axis the other way round', [('float d = kNear * pow(kFar / kNear, u);', 'float d = kFar * pow(kNear / kFar, u);')]),
    ('the separation upside down', [('-8.0 + 7.0 * (1.0 - v_uv.y)', '-8.0 + 7.0 * v_uv.y')]),
    ('the separation on a straight axis', [('float eps = pow(10.0, -8.0 + 7.0 * (1.0 - v_uv.y));', 'float eps = mix(1e-8, 0.1, 1.0 - v_uv.y);')]),
    ('the separation added, not scaled', [('precise float d2 = d * (1.0 + eps);', 'precise float d2 = d + eps;')]),
    ('a tolerance in the comparison', [('z1 != z2 ? 1.0 : 0.0', 'abs(z1 - z2) > 1e-6 ? 1.0 : 0.0')]),
    ('no precise', [('precise float d2', 'float d2'), ('precise float z1', 'float z1'), ('precise float z2', 'float z2')]),
    ("the GPU's order, (a d + b) / d (not a mistake)", [(Z, """    precise float z1 = (a * d + b) / d;
    precise float z2 = (a * d2 + b) / d2;
""")]),
]
SPECS = [SPEC] + sorted(p for p in (C / 'shader-specs').glob('lesson43-*.spec'))
PIX = [(244, 216), (456, 180), (40, 60), (40, 180)]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    subprocess.run([str(C / 'shadertool.sh'), '--file', str(f), '--headless', '--size', '512', '256', '--out', str(png)],
                   cwd=H / 'variants', capture_output=True, text=True, env=ENV)
    img = np.asarray(Image.open(png).convert('RGB')).astype(int)
    res = []
    for spec in SPECS:
        r = subprocess.run([str(C / 'shadertool.sh'), '--file', str(f), '--check', str(spec)],
                           cwd=H / 'variants', capture_output=True, text=True, env=ENV)
        out = r.stdout.splitlines()
        count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
        failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
        res.append((spec.name, count, failed))
    return res, {p: tuple(int(v) for v in img[p[1], p[0]]) for p in PIX}, img
def against(a, b):
    d = np.abs(a - b).max(axis=2); return f'{int((d > 0).sum())} of {d.size} pixels differ from the answer'
def show(name, res, p, extra=''):
    first = True
    for spec, count, failed in res:
        print(f'{name if first else "":48s} {spec}: {count}  failing: {failed}'); first = False
    print(f'{"":48s} pixels: {p}{extra}')
res, p, ans = run(REF, 'answer')
show('the answer', res, p)
for name, pairs in V:
    src = REF
    for a, b in pairs:
        assert src.count(a) == 1, (name, a)
        src = src.replace(a, b)
    res, p, img = run(src, name)
    show(name, res, p, '\n' + ' ' * 49 + against(ans, img))
