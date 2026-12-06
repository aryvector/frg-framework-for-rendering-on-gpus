"""Lesson 44's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. Each picture is compared with the answer's,
pixel by pixel. python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
ENV = {**os.environ, 'FRG_NO_RECORD': '1'}   # no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-11.frag').read_text()
SPEC = C / 'shader-specs' / 'lesson44.spec'
STRAIGHT = """vec4 Over(vec4 src, vec4 dst) { return src + dst * (1.0 - src.a); }"""
V = [
    ('near to far, everywhere', [('Over(near, Over(mid, Over(far, background)))', 'Over(far, Over(mid, Over(near, background)))'),
                                 ('Over(near, Over(mid, vec4(0.0)))', 'Over(mid, Over(near, vec4(0.0)))'),
                                 ('Over(layer, Over(far, background))', 'Over(far, Over(layer, background))')]),
    ('the order reversed in the left panel only', [('Over(near, Over(mid, Over(far, background)))', 'Over(far, Over(mid, Over(near, background)))')]),
    ('the order reversed inside the layer only', [('Over(near, Over(mid, vec4(0.0)))', 'Over(mid, Over(near, vec4(0.0)))')]),
    ('the layer under the far disc', [('Over(layer, Over(far, background))', 'Over(far, Over(layer, background))')]),
    ("AlphaBlend's arithmetic throughout, colours not premultiplied",
        [(STRAIGHT, 'vec4 Over(vec4 src, vec4 dst) { return vec4(src.rgb * src.a + dst.rgb * (1.0 - src.a), src.a + dst.a * (1.0 - src.a)); }'),
         ('Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear',
          'kFar * inFar, mid = kMid * inMid, near = kNear * inNear')]),
    ('not premultiplied', [('Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear',
                            'kFar * inFar, mid = kMid * inMid, near = kNear * inNear')]),
    ('the layer premultiplied again when put over', [('Over(layer, Over(far, background))', 'Over(Premultiply(layer), Over(far, background))')]),
    ('the layer starting opaque black', [('Over(near, Over(mid, vec4(0.0)))', 'Over(near, Over(mid, vec4(0.0, 0.0, 0.0, 1.0)))')]),
    ("Over keeping what is behind's alpha", [(STRAIGHT, 'vec4 Over(vec4 src, vec4 dst) { return vec4(src.rgb + dst.rgb * (1.0 - src.a), dst.a); }')]),
    ('only the colour scaled by the coverage', [('Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear',
        'vec4(Premultiply(kFar).rgb * inFar, kFar.a), mid = vec4(Premultiply(kMid).rgb * inMid, kMid.a), near = vec4(Premultiply(kNear).rgb * inNear, kNear.a)')]),
    ('no fract: one panel across the picture', [('vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y) * 2.0 - 1.0;', 'vec2 p = v_uv * 2.0 - 1.0;')]),
    ('y up: the picture upside down', [('vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y) * 2.0 - 1.0;', 'vec2 p = vec2(fract(v_uv.x * 2.0), 1.0 - v_uv.y) * 2.0 - 1.0;')]),
    ('the panel from 0 to 1, no * 2 - 1', [('vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y) * 2.0 - 1.0;', 'vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y);')]),
    ('inside and outside swapped', [('float inFar  = 1.0 - step(', 'float inFar  = step('), ('float inMid  = 1.0 - step(', 'float inMid  = step('), ('float inNear = 1.0 - step(', 'float inNear = step(')]),
    ('the squared distance against the radius', [('length(p - vec2(-0.3,  0.2))', 'dot(p - vec2(-0.3,  0.2), p - vec2(-0.3,  0.2))'),
        ('length(p - vec2( 0.3,  0.2))', 'dot(p - vec2( 0.3,  0.2), p - vec2( 0.3,  0.2))'), ('length(p - vec2( 0.0, -0.3))', 'dot(p - vec2( 0.0, -0.3), p - vec2( 0.0, -0.3))')]),
    ('the panels swapped', [('bool grouped = v_uv.x >= 0.5;', 'bool grouped = v_uv.x < 0.5;')]),
]
SPECS = [SPEC] + sorted(p for p in (C / 'shader-specs').glob('lesson44-*.spec'))
PIX = [(128, 128), (384, 128), (422, 115), (128, 51), (128, 153)]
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
