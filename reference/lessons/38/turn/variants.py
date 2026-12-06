"""Lesson 38's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names as failing. python3 variants.py COURSE > variants.out
For each: the checks' count and the failing titles, the three check pixels, the glare patch's mean brightness (no check
reads it; it shows how small "F0 plus the whole power" is), and the largest difference from the answer's picture
anywhere (in levels, the channel furthest off). shadertool.bat --check, through stwin.py; a validation error would add
a failing check, so a total of 4 shows there was none. The last section records the layer and the GPU.
Not in your copy: it reads the answer, and imports the maintainer's tools."""
import re, sys
from pathlib import Path
import numpy as np
from PIL import Image
from stwin import st, report
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent; W = H / 'variants'; W.mkdir(exist_ok=True)
SPEC = C / 'shader-specs' / 'lesson38.spec'
REF = (H.parent / 'shaders' / 'step-11.frag').read_text()
FL = '    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);'
DL = '    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(F * norm * lobe);'
V = [
    ('no Fresnel: Lesson 35 with F0', [(DL, '    vec3 f = kAlbedo / kPi + vec3(kF0 * norm * lobe);')]),
    ('F0 on the lobe, 1 - F on the diffuse', [(DL, '    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(kF0 * norm * lobe);')]),
    ('F of N.V', [(FL, FL.replace('dot(H, V)', 'dot(N, V)'))]),
    ('F of N.L', [(FL, FL.replace('dot(H, V)', 'dot(N, L)'))]),
    ('the whole diffuse, no 1 - F', [(DL, DL.replace('(1.0 - F) * kAlbedo', 'kAlbedo'))]),
    ('F on both', [(DL, DL.replace('(1.0 - F) * kAlbedo', 'F * kAlbedo'))]),
    ('1 - F0 on the diffuse', [(DL, DL.replace('(1.0 - F) * kAlbedo', '(1.0 - kF0) * kAlbedo'))]),
    ('the cosine for 1 - cosine', [(FL, FL.replace('pow(1.0 - max(dot(H, V), 0.0), 5.0)', 'pow(max(dot(H, V), 0.0), 5.0)'))]),
    ('the power alone, no F0', [(FL, '    float F = pow(1.0 - max(dot(H, V), 0.0), 5.0);')]),
    ('F0 plus the whole power', [(FL, '    float F = kF0 + pow(1.0 - max(dot(H, V), 0.0), 5.0);')]),
    ('power 4', [(FL, FL.replace('5.0);', '4.0);'))]),
    ('power 6', [(FL, FL.replace('5.0);', '6.0);'))]),
    ('no factor on the lobe', [(DL, DL.replace('F * norm * lobe', 'F * lobe'))]),
    ('the lobe times the albedo', [(DL, DL.replace('vec3(F * norm * lobe)', 'kAlbedo * (F * norm * lobe)'))]),
    ('H not normalised', [('    vec3 H = normalize(L + V);', '    vec3 H = L + V;')]),
    ('not a mistake: F of L.H', [(FL, FL.replace('dot(H, V)', 'dot(L, H)'))]),
    ('not a mistake: no max in Schlick', [(FL, FL.replace('max(dot(H, V), 0.0)', 'dot(H, V)'))]),
]
PIX = [(126, 117), (142, 117), (84, 117)]
BOX = (120, 116, 132, 128)
def run(src, tag):
    f = W / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    r = st(C, '--file', f, '--check', SPEC, cwd=W, kind='--check')
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    png = f.with_suffix('.png'); (W / '.frg_check.png').replace(png)
    a = np.asarray(Image.open(png).convert('RGB')).astype(int)
    x0, y0, x1, y1 = BOX
    return count, failed, a, {p: tuple(int(c) for c in a[p[1], p[0]]) for p in PIX}, a[y0:y1, x0:x1].sum(-1).mean() / 765
c, f, A, p, m = run(REF, 'answer')
print(f'{"the answer":40s} {c}  failing: {f}\n{"":40s} pixels: {p}  glare mean {m:.4f}')
for name, pairs in V:
    src = REF
    for a, b in pairs:
        assert src.count(a) == 1, name
        src = src.replace(a, b)
    c, f, B, p, m = run(src, name)
    print(f'{name:40s} {c}  failing: {f}\n{"":40s} pixels: {p}  glare mean {m:.4f}  most off anywhere {np.abs(B - A).max()}')
report(C, W / 'answer.frag', W)
