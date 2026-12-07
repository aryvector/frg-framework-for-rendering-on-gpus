"""Lesson 46's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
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
SPEC = C / 'shader-specs' / 'lesson46.spec'
ENC = "vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }"
DEC = "vec3 Decode(vec3 e) { return mix(e * (1.0 / 12.92), pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)), step(vec3(0.04045), e)); }"
V = [
    ('not encoded', [(ENC, 'vec3 Encode(vec3 l) { return l; }'), (DEC, 'vec3 Decode(vec3 e) { return e; }')]),
    ('the 2.2 shortcut', [(ENC, 'vec3 Encode(vec3 l) { return pow(l, vec3(1.0 / 2.2)); }'), (DEC, 'vec3 Decode(vec3 e) { return pow(e, vec3(2.2)); }')]),
    ('no straight line near black', [(ENC, 'vec3 Encode(vec3 l) { return 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055; }'),
                                     (DEC, 'vec3 Decode(vec3 e) { return pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)); }')]),
    ('the line and the power swapped', [(ENC, 'vec3 Encode(vec3 l) { return mix(1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, 12.92 * l, step(vec3(0.0031308), l)); }')]),
    ('the exponent 2.4, not 1 / 2.4, in Encode', [(ENC, 'vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(2.4)) - 0.055, step(vec3(0.0031308), l)); }')]),
    ('encoded twice', [('vec3 c = band == 0 ? ramp : band == 1 ? halves : band == 2 ? linearMix : encodedMix;',
                        'vec3 c = band == 0 ? ramp : band == 1 ? halves : band == 2 ? linearMix : encodedMix;\n    c = band < 3 && !(band == 1 && third < 1.0) ? Encode(c) : c;')]),
    ('mixed as numbers in the third band', [('Encode(mix(Decode(kRed), Decode(kGreen), x))', 'mix(kRed, kGreen, x)')]),
    ('no Decode', [('Encode(mix(Decode(kRed), Decode(kGreen), x))', 'Encode(mix(kRed, kGreen, x))')]),
    ('mixed as light, not encoded', [('Encode(mix(Decode(kRed), Decode(kGreen), x))', 'mix(Decode(kRed), Decode(kGreen), x)')]),
    ('the middle third the number 0.5', [('third < 2.0 ? Encode(vec3(0.5)) : vec3(0.5)', 'third < 2.0 ? vec3(0.5) : vec3(0.5)')]),
    ('the stripes without floor', [('vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));', 'vec3 stripes = vec3(mod(gl_FragCoord.x, 2.0));')]),
    ('the stripes two pixels wide', [('vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));', 'vec3 stripes = vec3(mod(floor(gl_FragCoord.x * 0.5), 2.0));')]),
    ('the stripes a solid grey 0.5', [('vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));', 'vec3 stripes = vec3(0.5);')]),
    ('the bands upside down', [('int band = int(v_uv.y * 4.0);', 'int band = 3 - int(v_uv.y * 4.0);')]),
]
SPECS = [SPEC] + sorted(p for p in (C / 'shader-specs').glob('lesson46-*.spec'))
PIX = [(0, 32), (2, 32), (256, 32), (84, 96), (85, 96), (256, 96), (256, 160), (128, 160)]
RUNS = []   # one entry per shadertool run: (kind, without the layer?, validation errors it reported, exit code)
def st(*args, kind):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=H / 'variants', capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\) were reported', out)
    RUNS.append((kind, 'validation layers not installed' in out, int(errs.group(1)) if errs else 0, r.returncode))
    return r
def render(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    png.unlink(missing_ok=True)
    st('--file', f, '--headless', '--strict', '--size', '512', '256', '--out', png, kind='render')
    return f, np.asarray(Image.open(png).convert('RGB')).astype(int)
def run(src, tag):
    f, img = render(src, tag)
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
# why kGreen has a blue of 0.2: with a kGreen made only of 0 and 1, "no Decode" against the answer, picture against picture
G010 = ('const vec3 kGreen = vec3(0.0, 1.0, 0.2);', 'const vec3 kGreen = vec3(0.0, 1.0, 0.0);')
NOD = ('Encode(mix(Decode(kRed), Decode(kGreen), x))', 'Encode(mix(kRed, kGreen, x))')
assert REF.count(G010[0]) == 1 and REF.count(NOD[0]) == 1
_, g_ans = render(REF.replace(*G010), 'kGreen 0 1 0 the answer')
_, g_nod = render(REF.replace(*G010).replace(*NOD), 'kGreen 0 1 0 no Decode')
d = np.abs(g_ans - g_nod).max(axis=2)
print(f'{"with a kGreen of (0, 1, 0), no Decode":48s} {int((d > 0).sum())} of {d.size} pixels differ from the answer '
      f'with that kGreen')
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
