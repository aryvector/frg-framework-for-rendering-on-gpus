"""Lesson 39's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names as failing.
For each: the checks' count and the failing titles in lesson39.spec and lesson39-low.spec, the main scene's check
pixels and the rim pixel (188, 142), the core's mean, the low-poly pixel, and the largest difference from the answer's
picture anywhere (levels, the channel furthest off), with how many pixels differ by more than 8. Then correct
variants, which must pass, and the answer as another GPU might draw it: the stored colour rounded down or up, and the
sample moved by a quarter or a sixteenth of a pixel, to first order: each of v_normal and v_world is replaced by
itself plus dFdxFine of it times dx plus dFdyFine of it times dy (these are judged from the pictures against the
specs' numbers). Every picture is drawn with --strict.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, through the course's shadertool.bat; the last lines
count the runs, the runs without the validation layer, and name the GPU.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 variants.py COURSE > variants.out"""
import re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent; W = H / 'variants'; W.mkdir(exist_ok=True)
RUNS = {'check': 0, 'strict': 0, 'moved': 0, 'nolayer': 0}
def st(kind, *args):
    """shadertool.bat with these arguments, run from W; kind is 'check' or 'strict' (a render with --strict)."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=W, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout + r.stderr
    RUNS[kind] += 1
    RUNS['nolayer'] += 'validation layers not installed' in out
    if kind == 'strict' and r.returncode: sys.exit(out)
    return r
SPEC = C / 'shader-specs' / 'lesson39.spec'
LOW = C / 'shader-specs' / 'lesson39-low.spec'
REF = (H.parent / 'shaders' / 'step-11.frag').read_text()
FL = '    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);'
AL = '    float a = kRoughness * kRoughness;'
DD = '    float d = cosH * cosH * (a * a - 1.0) + 1.0;'
DL = '    float D = a * a / (kPi * d * d);'
KL = '    float k = (kRoughness + 1.0) * (kRoughness + 1.0) / 8.0;'
GL = '    float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));'
FF = '    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));'
V = [
    ('no G', [(FF, FF.replace('D * G * F', 'D * F'))]),
    ('G of V only', [(GL, '    float G = cosV / (cosV * (1.0 - k) + k);')]),
    ('G of L only', [(GL, '    float G = cosL / (cosL * (1.0 - k) + k);')]),
    ('k = a / 2', [(KL, '    float k = a / 2.0;')]),
    ('k = roughness squared / 8', [(KL, '    float k = kRoughness * kRoughness / 8.0;')]),
    ('k = (roughness + 1) / 8, not squared', [(KL, '    float k = (kRoughness + 1.0) / 8.0;')]),
    ('no division by 4 cos cos', [(FF, FF.replace(' / max(4.0 * cosL * cosV, 0.001)', ''))]),
    ('cos cos without the 4', [(FF, FF.replace('max(4.0 * cosL * cosV, 0.001)', 'max(cosL * cosV, 0.001)'))]),
    ('pi in place of the 4', [(FF, FF.replace('max(4.0 * cosL * cosV, 0.001)', 'max(kPi * cosL * cosV, 0.001)'))]),
    ('a = roughness', [(AL, '    float a = kRoughness;')]),
    ('D without pi', [(DL, '    float D = a * a / (d * d);')]),
    ('D with d not squared', [(DL, '    float D = a * a / (kPi * d);')]),
    ('d with a, not a squared', [(DD, '    float d = cosH * cosH * (a - 1.0) + 1.0;')]),
    ('the diffuse without / pi', [(FF, FF.replace('kAlbedo / kPi', 'kAlbedo'))]),
    ('the whole diffuse, no 1 - F', [(FF, FF.replace('(1.0 - F) * kAlbedo', 'kAlbedo'))]),
    ('F of N.V', [(FL, FL.replace('dot(H, V)', 'dot(N, V)'))]),
    ('no F on the specular', [(FF, FF.replace('D * G * F', 'D * G'))]),
    ('the specular times the albedo', [(FF, FF.replace('vec3(D * G * F / max(4.0 * cosL * cosV, 0.001))', 'kAlbedo * (D * G * F / max(4.0 * cosL * cosV, 0.001))'))]),
    ('N not normalised', [('    vec3 N = normalize(v_normal);', '    vec3 N = v_normal;')]),
    ('no floor on the division', [(FF, FF.replace('max(4.0 * cosL * cosV, 0.001)', '(4.0 * cosL * cosV)'))]),
    ('cosV not kept from going below 0', [('    float cosV = max(dot(N, V), 0.0);', '    float cosV = dot(N, V);')]),
]
OUT = '    out_color = vec4(f * kLight * cosL, 1.0);'
GOOD = [
    ('correct: G1 as a function, d as 1 - (1 - a2) c2, F by mix', [('void main()', 'float G1(float c, float k) { return c / (c * (1.0 - k) + k); }\nvoid main()'),
        (GL, '    float G = G1(cosL, k) * G1(cosV, k);'), (DD, '    float d = 1.0 - (1.0 - a * a) * cosH * cosH;'),
        (FL, '    float F = mix(kF0, 1.0, pow(1.0 - max(dot(H, V), 0.0), 5.0));')]),
    ('the rule broken: the fifth power by multiplying, no pow', [(FL, '    float x = 1.0 - max(dot(H, V), 0.0); float F = kF0 + (1.0 - kF0) * x * x * x * x * x;')]),
    ('correct: cosV kept at 1e-4 or more', [('    float cosV = max(dot(N, V), 0.0);', '    float cosV = max(dot(N, V), 1e-4);')]),
    ('correct: F of L.H', [(FL, FL.replace('dot(H, V)', 'dot(L, H)'))]),
    ('correct: k with pow', [(KL, '    float k = pow(kRoughness + 1.0, 2.0) / 8.0;')]),
    ('another GPU: the store rounds down', [(OUT, '    out_color = vec4(f * kLight * cosL - 0.5 / 255.0, 1.0);')]),
    ('another GPU: the store rounds up', [(OUT, '    out_color = vec4(f * kLight * cosL + 0.4999 / 255.0, 1.0);')]),
]
def shifted(src, dx, dy):
    head, body = src.split('void main()', 1)
    for n in ('v_normal', 'v_world'):
        body = re.sub(r'\b' + n + r'\b', f'({n} + dFdxFine({n}) * {dx} + dFdyFine({n}) * {dy})', body)
    return head + 'void main()' + body
SHIFTS = [(0.25, 0.25), (-0.25, 0.25), (0.25, -0.25), (-0.25, -0.25), (0.0625, 0.0625), (-0.0625, -0.0625)]
PIX = [(172, 107), (173, 113), (184, 118), (165, 78), (188, 142)]
BOX = (169, 104, 175, 110)
LOWPIX = (170, 107)
def check(src, f, spec):
    r = st('check', '--file', f, '--check', spec)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    return count, [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
def picture(f, geometry):
    png = W / (f.stem + '-' + geometry + '.png')
    st('strict', '--file', f, '--geometry', geometry, '--light', '4', '2', '0', '--headless',
       '--strict', '--size', '256', '256', '--out', png)
    RUNS['moved'] += 'dFdxFine(' in f.read_text()
    return np.asarray(Image.open(png).convert('RGB')).astype(int)
def run(src, tag, checks=True):
    f = W / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    res = (check(src, f, SPEC), check(src, f, LOW)) if checks else None
    a = picture(f, 'sphere'); b = picture(f, 'sphere-low')
    x0, y0, x1, y1 = BOX
    return res, a, {p: tuple(int(c) for c in a[p[1], p[0]]) for p in PIX}, a[y0:y1, x0:x1].sum(-1).mean() / 765, tuple(int(c) for c in b[LOWPIX[1], LOWPIX[0]])
def show(name, res, a, A, p, m, lp):
    D = np.abs(a - A).max(-1)
    head = f'{name:38s} ' + (f'main {res[0][0]}  failing: {res[0][1]}; low {res[1][0]}  failing: {res[1][1]}' if res else '(no checks run)')
    print(head + f'\n{"":38s} pixels: {p}  core mean {m:.4f}  low pixel {lp}  most off anywhere {D.max()}, pixels more than 8 off: {(D > 8).sum()}')
res, A, p, m, lp = run(REF, 'answer')
show('the answer', res, A, A, p, m, lp)
def make(pairs):
    src = REF
    for a, b in pairs:
        assert src.count(a) == 1, a
        src = src.replace(a, b)
    return src
for name, pairs in V + GOOD:
    res, a, p, m, lp = run(make(pairs), name)
    show(name, res, a, A, p, m, lp)
print('the answer moved: each picture judged against the specs\' numbers (pixels within 8, the core within 0.4142 to 0.4378)')
SPECPIX = {(172, 107): (141, 120, 114), (173, 113): (82, 61, 56), (184, 118): (62, 36, 29), (165, 78): (63, 35, 28)}
worst = {}
for dx, dy in SHIFTS:
    _, a, p, m, lp = run(shifted(REF, dx, dy), f'answer shifted {dx} {dy}', checks=False)
    offs = {q: max(abs(u - v) for u, v in zip(p[q], c)) for q, c in SPECPIX.items()}
    lowoff = max(abs(u - v) for u, v in zip(lp, (141, 119, 114)))
    ok = all(o <= 8 for o in offs.values()) and lowoff <= 8 and 0.4142 <= m <= 0.4378
    print(f'  shifted ({dx:+}, {dy:+}): pixels off {list(offs.values())}, low pixel off {lowoff}, core mean {m:.4f} '
          f'({(m - 0.4260) * 255:+.2f} levels): {"passes" if ok else "FAILS"}')
print(f'shadertool runs: {RUNS["check"] + RUNS["strict"]}; without the validation layer: {RUNS["nolayer"]}')
print(f'  {RUNS["check"]} --check runs (a validation error adds a failing check; every total above is of 6 or of 1)')
print(f'  {RUNS["strict"]} renders with --strict (exit non-zero on any validation error), all exit 0, '
      f'{RUNS["moved"]} of them of the answer moved')
info = st('check', '--info').stdout.splitlines()   # after the counts above: not counted
print('the GPU (shadertool --info): ' + next(l.strip() for l in info if l.startswith('device ')))
