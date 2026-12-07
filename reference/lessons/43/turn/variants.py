"""Lesson 43's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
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
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent; WD = H / 'variants'; WD.mkdir(exist_ok=True)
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
RUNS = []     # one entry per shadertool run: (kind, without the layer?, validation errors it reported, exit code)
def st(*args, kind):
    """shadertool.bat with these arguments, run from the variants folder; the run's result, recorded in RUNS."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=WD, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\)', out)
    RUNS.append((kind, 'validation layers not installed' in out, int(errs.group(1)) if errs else 0, r.returncode))
    return r
def run(src, tag):
    f = WD / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    st('--file', f, '--headless', '--strict', '--size', '512', '256', '--out', png, kind='render')
    img = np.asarray(Image.open(png).convert('RGB')).astype(int)
    res = []
    for spec in SPECS:
        out = st('--file', f, '--check', spec, kind='check').stdout.splitlines()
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
# when it cannot load it, and "N validation error(s)" when the layer reported any)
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
(WD / '.frg_check.png').unlink(missing_ok=True)   # what shadertool --check leaves in its folder
