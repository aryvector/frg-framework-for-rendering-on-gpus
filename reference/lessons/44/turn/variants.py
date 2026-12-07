"""Lesson 44's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. Each picture is compared with the answer's,
pixel by pixel.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 variants.py COURSE > variants.out
Last: the validation layer of every run, and the GPU."""
import re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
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
RUNS = []   # one entry per shadertool run: (kind, without the layer?, validation errors it reported, exit code)
def st(*args, kind):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=H / 'variants', capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\) were reported', out)
    RUNS.append((kind, 'validation layers not installed' in out, int(errs.group(1)) if errs else 0, r.returncode))
    return r
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    png.unlink(missing_ok=True)
    st('--file', f, '--headless', '--strict', '--size', '512', '256', '--out', png, kind='render')
    img = np.asarray(Image.open(png).convert('RGB')).astype(int)
    res = []
    for spec in SPECS:
        r = st('--file', f, '--check', spec, kind='check')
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
# every run above, with the validation layer? (shadertool prints "validation layers not installed; continuing without"
# when it cannot load it, and "N validation error(s) were reported" when the layer reported any)
print(f'== shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(r[1] for r in RUNS)}')
ren = [r for r in RUNS if r[0] == 'render']; chk = [r for r in RUNS if r[0] == 'check']
print(f'  {len(ren)} renders with --strict (exit non-zero on any validation error): '
      f'{"all exit 0" if all(r[3] == 0 for r in ren) else "NOT all exit 0"}')
print(f'  {len(chk)} --check runs (a validation error adds a failing check); validation errors reported: '
      f'{sum(r[2] for r in chk)}')
print('== the GPU (shadertool --info)')
info = st('--info', kind='info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
(H / 'variants' / '.frg_check.png').unlink(missing_ok=True)   # the picture each --check run leaves in its folder
