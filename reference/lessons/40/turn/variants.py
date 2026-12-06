"""Lesson 40's shader of your own: each variant is one mistake made in the answer, shaders/step-11.frag; the lesson's
checks must fail on each one the page names as failing.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 variants.py COURSE > variants.out
For each: the counts and failing titles of lesson40.spec, lesson40-low.spec and lesson40-spot.spec, the main scene's
three check pixels, the low-poly pixel (81, 159), the spot patch's mean, and the largest difference from the answer's
picture anywhere (levels, the channel furthest off), with how many pixels differ by more than 8. Then correct
variants, which must pass every spec, and the answer as another GPU might draw it: the stored colour rounded down or
up, and the sample moved by a quarter or a sixteenth of a pixel. The move adds each input's change per pixel,
dFdxFine and dFdyFine, times the offset (first order): when this was written, shadertool did not turn on the GPU
feature (sampleRateShading) that interpolateAtOffset needs, and the layer rejected a shader that used it. The moved answers are checked like the rest, and also judged against
the specs' numbers. Last: the validation layer of every run, and the GPU."""
import re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent; W = H / 'variants'; W.mkdir(exist_ok=True)
SPECS = [C / 'shader-specs' / f'{n}.spec' for n in ('lesson40', 'lesson40-low', 'lesson40-spot')]
ENV = ','.join(str(C / 'shader-specs' / f'env_{f}.png') for f in ('px', 'nx', 'py', 'ny', 'pz', 'nz'))
SPOT = ','.join(str(C / 'shader-specs' / f'spot7deg_{f}.png') for f in ('px', 'nx', 'py', 'ny', 'pz', 'nz'))
REF = (H.parent / 'shaders' / 'step-11.frag').read_text()
NL = '    vec3 N = normalize(v_normal);'
VL = '    vec3 V = normalize(pc.u_camera.xyz - v_world);'
RL = '    vec3 R = reflect(-V, N);'
FL = '    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);'
TL = '    vec3 T = normalize(cross(abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), N));'
BL = '    vec3 B = cross(N, T);'
UL = '            float u   = (float(i) + 0.5) / float(kRings);'
PL = '            float phi = 2.0 * kPi * (float(j) + 0.5) / float(kRings);'
SR = '            float r   = sqrt(u);'
DL = '            vec3 d = T * (r * cos(phi)) + B * (r * sin(phi)) + N * sqrt(1.0 - u);'
SL = '            sum += textureLod(u_env, d, 0.0).rgb;'
AL = '    vec3 arriving = sum / float(kRings * kRings);'
FF = '    vec3 f = (1.0 - F) * kAlbedo * arriving + F * texture(u_env, R).rgb;'
V = [
    ('the face along N', [(AL, '    vec3 arriving = texture(u_env, N).rgb;')]),
    ('the face along R', [(AL, '    vec3 arriving = texture(u_env, R).rgb;')]),
    ('N for the mirror too', [(FF, FF.replace('texture(u_env, R)', 'texture(u_env, N)'))]),
    ('gathered round R', [(TL, TL.replace(', N));', ', R));')), (BL, BL.replace('cross(N, T)', 'cross(R, T)')),
                          (DL, DL.replace('N * sqrt', 'R * sqrt'))]),
    ('spread evenly over the hemisphere', [(SR, '            float r   = sqrt(1.0 - (1.0 - u) * (1.0 - u));'),
                                           (DL, DL.replace('N * sqrt(1.0 - u)', 'N * (1.0 - u)'))]),
    ('r = u', [(SR, '            float r   = u;')]),
    ('height 1 - u, not lifted', [(DL, DL.replace('N * sqrt(1.0 - u)', 'N * (1.0 - u)'))]),
    ('the slices half way round', [(PL, PL.replace('2.0 * kPi', 'kPi'))]),
    ('divided by kRings only', [(AL, '    vec3 arriving = sum / float(kRings);')]),
    ('divided by pi too', [(AL, '    vec3 arriving = sum / float(kRings * kRings) / kPi;')]),
    ('the whole diffuse, no 1 - F', [(FF, FF.replace('(1.0 - F) * kAlbedo', 'kAlbedo'))]),
    ('the mirror times F0', [(FF, FF.replace('+ F * texture', '+ kF0 * texture'))]),
    ('the cosine for 1 - cosine', [(FL, FL.replace('pow(1.0 - max(dot(N, V), 0.0), 5.0)', 'pow(max(dot(N, V), 0.0), 5.0)'))]),
    ('reflect(V, N)', [(RL, RL.replace('reflect(-V, N)', 'reflect(V, N)'))]),
    ('reflect(N, -V)', [(RL, RL.replace('reflect(-V, N)', 'reflect(N, -V)'))]),
    ('V the wrong way round', [(VL, '    vec3 V = normalize(v_world - pc.u_camera.xyz);')]),
    ('the mirror times the albedo', [(FF, FF.replace('F * texture(u_env, R).rgb', 'F * kAlbedo * texture(u_env, R).rgb'))]),
    ('no + 0.5 on the rings', [(UL, '            float u   = float(i) / float(kRings);')]),
    ('N not normalised', [(NL, '    vec3 N = v_normal;')]),
    ('texture in place of textureLod', [(SL, '            sum += texture(u_env, d).rgb;')]),
]
OUT = '    out_color = vec4(f * kEnvironment, 1.0);'
GOOD = [
    ('correct: textureLod for the mirror too', [(FF, FF.replace('texture(u_env, R).rgb', 'textureLod(u_env, R, 0.0).rgb'))]),
    ('correct: the frame from +Z', [(TL, '    vec3 T = normalize(cross(abs(N.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0), N));')]),
    ('correct: the frame from +X', [(TL, '    vec3 T = normalize(cross(abs(N.x) < 0.999 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0), N));')]),
    ('correct: the slices from 0', [(PL, '            float phi = 2.0 * kPi * float(j) / float(kRings);')]),
    ('another GPU: the store rounds down', [(OUT, '    out_color = vec4(f * kEnvironment - 0.5 / 255.0, 1.0);')]),
    ('another GPU: the store rounds up', [(OUT, '    out_color = vec4(f * kEnvironment + 0.4999 / 255.0, 1.0);')]),
]
def shifted(src, dx, dy):
    """The answer with v_normal and v_world read (dx, dy) pixels away: each plus its change per pixel times the offset."""
    head, body = src.split('void main()', 1)
    for n in ('v_normal', 'v_world'):
        assert len(re.findall(r'\b' + n + r'\b', body)) == 1, n
        body = re.sub(r'\b' + n + r'\b', f'({n} + dFdxFine({n}) * {dx} + dFdyFine({n}) * {dy})', body)
    return head + 'void main()' + body
SHIFTS = [(0.25, 0.25), (-0.25, 0.25), (0.25, -0.25), (-0.25, -0.25), (0.0625, 0.0625), (-0.0625, -0.0625)]
PIX = [(182, 112), (128, 70), (176, 146)]
LOWPIX = (81, 159)
BOX = (121, 144, 133, 156)
env = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written
RUNS = []   # one entry per shadertool run: (kind, without the layer?, validation errors it reported, exit code)
def st(*args, kind):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=W, capture_output=True, text=True,
                       encoding='utf-8', errors='replace', env=env)
    out = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\) were reported', out)
    RUNS.append((kind, 'validation layers not installed' in out, int(errs.group(1)) if errs else 0, r.returncode))
    return r
def check(f, spec):
    r = st('--file', f, '--check', spec, kind='check')
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    return count, [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
def picture(f, geometry, cube):
    png = W / (f.stem + '-' + geometry + ('-spot' if cube is SPOT else '') + '.png')
    st('--file', f, '--geometry', geometry, '--cubemap', cube, '--headless', '--strict',
       '--size', '256', '256', '--out', png, kind='render')
    return np.asarray(Image.open(png).convert('RGB')).astype(int)
def run(src, tag):
    f = W / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    res = [check(f, sp) for sp in SPECS]
    a = picture(f, 'sphere', ENV); b = picture(f, 'sphere-low', ENV); c = picture(f, 'sphere', SPOT)
    x0, y0, x1, y1 = BOX
    return res, a, {p: tuple(int(v) for v in a[p[1], p[0]]) for p in PIX}, tuple(int(v) for v in b[LOWPIX[1], LOWPIX[0]]), c[y0:y1, x0:x1].sum(-1).mean() / 765
def show(name, res, a, A, p, lp, m):
    D = np.abs(a - A).max(-1)
    head = f'{name:36s} ' + ('; '.join(f'{n} {r[0]}  failing: {r[1]}' for n, r in zip(('main', 'low', 'spot'), res)) if res else '(no checks run)')
    print(head + f'\n{"":36s} pixels: {p}  low pixel {lp}  spot mean {m:.4f}  most off anywhere {D.max()}, pixels more than 8 off: {(D > 8).sum()}')
def make(pairs):
    src = REF
    for a, b in pairs:
        assert src.count(a) == 1, a
        src = src.replace(a, b)
    return src
res, A, p, lp, m = run(REF, 'answer')
show('the answer', res, A, A, p, lp, m)
for name, pairs in V + GOOD:
    res, a, p, lp, m = run(make(pairs), name)
    show(name, res, a, A, p, lp, m)
print('the answer moved (dFdxFine and dFdyFine times the offset): the checks, and the pictures against the specs\' numbers '
      '(pixels within 8, the spot mean at most 0.0200)')
SPECPIX = {(182, 112): (198, 119, 87), (128, 70): (139, 105, 108), (176, 146): (161, 93, 69)}
for dx, dy in SHIFTS:
    res, a, p, lp, m = run(shifted(REF, dx, dy), f'answer shifted {dx} {dy}')
    offs = [max(abs(u - v) for u, v in zip(p[q], c)) for q, c in SPECPIX.items()]
    lowoff = max(abs(u - v) for u, v in zip(lp, (61, 45, 43)))
    ok = all(o <= 8 for o in offs) and lowoff <= 8 and m <= 0.0200
    print(f'  shifted ({dx:+}, {dy:+}): ' + '; '.join(f'{n} {r[0]}' for n, r in zip(('main', 'low', 'spot'), res)) +
          f'; pixels off {offs}, low pixel off {lowoff}, spot mean {m:.4f}: {"passes" if ok else "FAILS"}')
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
