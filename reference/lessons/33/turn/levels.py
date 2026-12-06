"""Lesson 33: does a correct shader pass both specs when a GPU picks the texture level, or the derivatives, another way?
The answer's map read is given a level bias of -1, -0.5, +0.5, +1 (and a fixed level 0); the frame's derivatives are
taken coarse and fine. The two mistakes only the low-poly sphere catches are run at every bias too: they must fail.
(dFdxCoarse compiles to OpDPdxCoarse, not OpDPdx, so those two lines fail the plane's two method checks for that
reason alone: their pixels are what is measured.)
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat.  python3 levels.py COURSE > levels.out"""
import os, re, subprocess, sys
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent; W = H / 'levels'
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it
S = 'texture(u_tex, v_uv)'
assert REF.count(S) == 1
GEOM = {'lesson33.spec': 'plane', 'lesson33-sphere.spec': 'sphere-low'}
PLANE = [(152, 128), (103, 128), (127, 120), (127, 136), (178, 128)]
LOW = [(115, 94), (132, 109), (147, 177), (152, 113)]
WRONG = {'no Gram-Schmidt': ('    vec3 T = normalize(dpdu - N * dot(N, dpdu));', '    vec3 T = normalize(dpdu);'),
         'no normalize at the end': ('    vec3 n = normalize(mat3(T, B, N) * tn);', '    vec3 n = mat3(T, B, N) * tn;')}
RUNS = []   # one entry per shadertool run: True if it said it ran without the validation layer
def run(src, tag, spec):
    f = W / (re.sub(r'[^a-z0-9.+-]+', '_', tag.lower()) + '.frag'); f.write_text(src)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', 'shader-specs/' + spec], cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    n = next((l.strip().split(' passing')[0] for l in r.stdout.splitlines() if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in r.stdout.splitlines() if l.strip().startswith('FAIL')]
    png = f.with_suffix('.' + GEOM[spec] + '.png')
    rr = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--geometry', GEOM[spec], '--texture', 'shader-specs/normalmap.png',
                    '--headless', '--strict', '--size', '256', '256', '--out', str(png)], cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    assert rr.returncode == 0, rr.stdout + rr.stderr
    RUNS.extend('validation layers not installed' in x.stdout + x.stderr for x in (r, rr))
    im = Image.open(png).convert('RGB')
    if spec == 'lesson33.spec':
        v = 'red ' + str([im.getpixel(p)[0] for p in PLANE])
    else:
        s = [sum(im.getpixel((x, y))) / 765 for y in range(130, 148) for x in range(124, 128)]
        v = 'red ' + str([im.getpixel(p)[0] for p in LOW]) + f', strip {sum(s) / len(s):.4f}'
    return n, failed, v
CASES = [('the answer', REF)] + [(f'the answer, bias {b:+g}', REF.replace(S, f'texture(u_tex, v_uv, {b:.2f})')) for b in (-1, -0.5, 0.5, 1)] + [
    ('the answer, level 0', REF.replace(S, 'textureLod(u_tex, v_uv, 0.0)')),
    ('the answer, coarse derivatives', REF.replace('dFdx(', 'dFdxCoarse(').replace('dFdy(', 'dFdyCoarse(')),
    ('the answer, fine derivatives', REF.replace('dFdx(', 'dFdxFine(').replace('dFdy(', 'dFdyFine('))]
for name, (a, b) in WRONG.items():
    for bias in (-1, -0.5, 0, 0.5, 1):
        CASES.append((f'{name}, bias {bias:+g}', REF.replace(a, b).replace(S, f'texture(u_tex, v_uv, {bias:.2f})')))
for name, src in CASES:
    for spec in GEOM:
        n, failed, v = run(src, name + '-' + spec, spec)
        print(f'{name:34s} {spec:21s} {n:7s} {v}' + (f'   failing: {failed}' if failed else ''))
print(f'== shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(RUNS)}')
