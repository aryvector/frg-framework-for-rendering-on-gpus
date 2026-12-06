"""Lesson 34: does a correct shader pass every check when a GPU chooses the texture level differently? Vulkan lets the
level of detail come out anywhere from about 0.5 below to 1 above lavapipe's (textures.adoc, Scale Factor Operation).
The answer's march is given its derivatives scaled by 2^b, which moves the level by b, for b = -1 ... +1; it is also run
with coarse and fine derivatives and with its coordinate shifted by 2e-4. The mistakes each moved check is there for are
run the same way, against the spec whose check is there for them: they must fail at every b.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat. Not in your copy: it reads the answer and imports the maintainer's tools.
    python3 levels.py COURSE > levels.out"""
import os, re, subprocess, sys
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent; W = H / 'levels'
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it
RUNS = []   # one entry per shadertool run: True if it said it ran without the validation layer
G = '    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);'
SPECS = ['lesson34.spec', 'lesson34-plane.spec', 'lesson34-nomips.spec']
RENDER = {'lesson34.spec': ['--geometry', 'cube', '--time', '1.9635'], 'lesson34-plane.spec': ['--geometry', 'plane', '--time', '0'],
          'lesson34-nomips.spec': ['--geometry', 'cube', '--time', '1.9635', '--no-mips']}
WRONG = {'textureLod at level 0': ('textureGrad(u_tex, v_uv + along * height, gx, gy)', 'textureLod(u_tex, v_uv + along * height, 0.0)'),
         '9 steps': ('const int kSteps = 32;', 'const int kSteps = 9;'),
         'V turned by mat3(T, B, N)': ('    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));', '    vec3 Vt = mat3(T, B, N) * V;'),
         'the clamp at 0.3': ('max(Vt.z, 0.05)', 'max(Vt.z, 0.3)'),
         'no clamp': ('max(Vt.z, 0.05)', 'Vt.z')}
def shifted(src, b):
    return src.replace(G, G[:-1] + f'; gx *= {2 ** b:.8f}; gy *= {2 ** b:.8f};')
def check(src, tag, spec):
    f = W / (re.sub(r'[^a-z0-9.+-]+', '_', tag.lower()) + '.frag'); f.write_text(src)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', 'shader-specs/' + spec], cwd=C,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    out = r.stdout.splitlines()
    n = next((l.strip().split(' passing')[0] for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    png = f.with_suffix('.' + spec.split('.')[0] + '.png')
    rr = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--texture', 'shader-specs/height.png', '--headless',
                         '--strict', '--size', '256', '256', '--out', str(png)] + RENDER[spec], cwd=C, capture_output=True, text=True,
                        encoding='utf-8', errors='replace', env=ENV)
    assert rr.returncode == 0, rr.stdout + rr.stderr
    RUNS.append('validation layers not installed' in rr.stdout + rr.stderr)
    return n, failed, Image.open(png).convert('RGB')
def reg(im, x0, y0, x1, y1):
    v = [sum(im.getpixel((x, y))) / 765 for y in range(y0, y1) for x in range(x0, x1)]; return sum(v) / len(v)
def values(spec, im):
    if spec == 'lesson34.spec':
        return f'(163, 76) {im.getpixel((163, 76))[0]}, wall {reg(im, 134, 78, 138, 82):.4f}, ' + ', '.join(
            f'{p} {im.getpixel(p)[0]}' for p in [(119, 160), (125, 205), (205, 99), (206, 76)])
    if spec == 'lesson34-plane.spec':
        return ', '.join(f'{p} {im.getpixel(p)[0]}' for p in [(66, 143), (78, 128)])
    return f'patch {reg(im, 110, 64, 146, 71):.4f}'
CASES = [('the answer', REF)] + [(f'the answer, level {b:+g}', shifted(REF, b)) for b in (-1, -0.5, -0.25, 0.25, 0.5, 1)] + [
    ('the answer, coarse derivatives', REF.replace('dFdx(', 'dFdxCoarse(').replace('dFdy(', 'dFdyCoarse(')),
    ('the answer, fine derivatives', REF.replace('dFdx(', 'dFdxFine(').replace('dFdy(', 'dFdyFine(')),
    ('the answer, uv shifted 2e-4', REF.replace('v_uv + along * height', 'v_uv + vec2(2e-4) + along * height'))]
for name, (a, b) in WRONG.items():
    assert REF.count(a) == 1, name
    for lv in (-1, -0.5, -0.25, 0, 0.25, 0.5, 1):
        CASES.append((f'{name}, level {lv:+g}', shifted(REF.replace(a, b), lv)))
ONLY = {'textureLod at level 0': ['lesson34.spec'], '9 steps': ['lesson34.spec'], 'V turned by mat3(T, B, N)': ['lesson34.spec'],
        'the clamp at 0.3': ['lesson34.spec', 'lesson34-nomips.spec'], 'no clamp': ['lesson34.spec', 'lesson34-nomips.spec']}
for name, src in CASES:
    for spec in ONLY.get(name.split(',')[0], SPECS):
        n, failed, im = check(src, name + '-' + spec, spec)
        print(f'{name:38s} {spec:21s} {n:9s} {values(spec, im)}' + (f'   failing: {failed}' if failed else ''))

print(f'== shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(RUNS)}')
