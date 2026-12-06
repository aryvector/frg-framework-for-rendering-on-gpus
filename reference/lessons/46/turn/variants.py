"""Lesson 46's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names, or the page says it passes. Each picture is compared with the answer's,
pixel by pixel. python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
ENV = {**os.environ, 'FRG_NO_RECORD': '1'}   # no learner progress is written
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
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
