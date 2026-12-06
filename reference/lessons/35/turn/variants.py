"""Lesson 35's shader of your own: each variant is one mistake made in the answer, shaders/step-12.frag, run against
the lesson's spec. Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, through the course's
shadertool.bat, from the course folder; the last two lines count the runs without the validation layer and name the GPU.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 variants.py COURSE > variants.out"""
import re, subprocess, sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
F = '    vec3 f = kAlbedo / kPi + vec3(kSpecular * norm * lobe);'
NORM = '    float norm = (kShininess + 8.0) / (8.0 * kPi);'
LOBE = '    float lobe = pow(max(dot(N, H), 0.0), kShininess);'
COSL = '    float cosL = max(dot(N, L), 0.0);'
OUT = '    out_color = vec4(f * kLight * cosL, 1.0);'
HL = '    vec3 H = normalize(L + V);'
V = [
    ('no factor, the plain lobe', [(F, '    vec3 f = kAlbedo / kPi + vec3(kSpecular * lobe);')]),
    ('the highlight outside the cosine', [(F, '    vec3 f = kAlbedo / kPi;'), (OUT, '    out_color = vec4(f * kLight * cosL + vec3(kSpecular * norm * lobe) * kLight, 1.0);')]),
    ('no division by pi on the diffuse', [(F, '    vec3 f = kAlbedo + vec3(kSpecular * norm * lobe);')]),
    ('the factor on the diffuse too', [(F, '    vec3 f = (kAlbedo / kPi + vec3(kSpecular * lobe)) * norm;')]),
    ('the factor (s + 2) / (2 pi)', [(NORM, '    float norm = (kShininess + 2.0) / (2.0 * kPi);')]),
    ('the factor without its pi', [(NORM, '    float norm = (kShininess + 8.0) / 8.0;')]),
    ('the highlight tinted by the albedo', [(F, '    vec3 f = kAlbedo / kPi + kAlbedo * (kSpecular * norm * lobe);')]),
    ('H not normalised', [(HL, '    vec3 H = L + V;')]),
    ('no max inside the pow', [(LOBE, '    float lobe = pow(dot(N, H), kShininess);')]),
    ('no max on the cosine', [(COSL, '    float cosL = dot(N, L);')]),
    ('the specular part taken out (Step 11, question 2: not a mistake the page lists)', [(F, '    vec3 f = kAlbedo / kPi;')]),
    ('Lesson 09\'s model, this colour, no ambient', [(F, '    vec3 f = kAlbedo;'), (OUT, '    out_color = vec4(f * cosL + vec3(pow(max(dot(N, H), 0.0), kShininess)), 1.0);')]),
]
PIX = [(172, 105), (159, 108), (185, 125)]
RUNS = [0, 0]   # shadertool runs; of them, runs that said they ran without the validation layer

def st(*args):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=C, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    RUNS[0] += 1
    RUNS[1] += 'validation layers not installed' in r.stdout + r.stderr
    return r

def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    png = f.with_suffix('.png')
    r = st('--file', f, '--geometry', 'sphere', '--light', '4', '2', '0', '--headless', '--strict', '--size', '256', '256',
           '--out', png)
    if r.returncode: sys.exit(r.stdout + r.stderr)
    im = Image.open(png).convert('RGB')
    r = st('--file', f, '--check', 'shader-specs/lesson35.spec')
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    return count, [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')], im
c, fl, a = run(REF, 'answer')
print(f'{"the answer":42s} {c}  pixels {[a.getpixel(p) for p in PIX]}')
for name, edits in V:
    src = REF
    for x, y in edits:
        assert src.count(x) == 1, (name, x); src = src.replace(x, y)
    c, fl, b = run(src, name)
    n = sum(1 for p, q in zip(a.getdata(), b.getdata()) if p != q)
    print(f'{name:42s} {c}  pixels {[b.getpixel(p) for p in PIX]}  {n} pixels differ from the answer')
    if fl: print(f'{"":42s} failing: {fl}')
print(f'shadertool runs: {RUNS[0]}: renders with --strict, all exit 0, and --check runs, every total of 4; '
      f'without the validation layer: {RUNS[1]}')
info = st('--info').stdout.splitlines()
print('the GPU (shadertool --info): ' + next(l.strip() for l in info if l.startswith('device ')))
