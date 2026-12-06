"""Lesson 34's shader of your own: each variant is one mistake made in the answer, shaders/step-12.frag, run against
the lesson's spec on the cube (lesson34.spec), its second on the plane (lesson34-plane.spec) and its third on one
texture level (lesson34-nomips.spec).
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat. Not in your copy: it reads the answer and imports the maintainer's tools.
python3 variants.py COURSE > variants.out"""
import os, re, subprocess, sys
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it
RUNS = []   # one entry per shadertool run: True if it said it ran without the validation layer
SPECS = [s for s in ('lesson34.spec', 'lesson34-plane.spec', 'lesson34-nomips.spec') if (C / 'shader-specs' / s).exists()]
STEPS = 'const int kSteps = 32;'
ALONG = '    vec2 along = Vt.xy / max(Vt.z, 0.05) * kScale;'
VT = '    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));'
VL = '    vec3 V = normalize(pc.u_camera.xyz - v_world);'
SAMPLE = '        seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;'
LOOP = '    for (int i = 0; i <= kSteps; ++i)'
TEST = '        if (seen >= height)'
HEIGHT = '        float height = 1.0 - float(i) / float(kSteps);'
GRAD = '    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);'
BLINE = '    vec3 B = cross(N, T) * handedness;'
TLINE = '    vec3 T = normalize(dpdu - N * dot(N, dpdu));'
M0 = REF.index('    vec2 gx = dFdx(v_uv)'); M1 = REF.index('    out_color = Shade(seen);')
MARCH = REF[M0:M1 + len('    out_color = Shade(seen);')]
V = [
    ('16 steps', [(STEPS, 'const int kSteps = 16;')]),
    ('9 steps', [(STEPS, 'const int kSteps = 9;')]),
    ('4 steps', [(STEPS, 'const int kSteps = 4;')]),
    ('64 steps', [(STEPS, 'const int kSteps = 64;')]),
    ('no clamp', [(ALONG, '    vec2 along = Vt.xy / Vt.z * kScale;')]),
    ('the clamp at 0.3', [(ALONG, ALONG.replace('0.05', '0.3'))]),
    ('V not of length 1', [(VL, '    vec3 V = pc.u_camera.xyz - v_world;')]),
    ('no division by Vt.z', [(ALONG, '    vec2 along = Vt.xy * kScale;')]),
    ('greater than in place of >=', [(TEST, '        if (seen > height)')]),
    ('i < kSteps', [(LOOP, '    for (int i = 0; i < kSteps; ++i)')]),
    ('the march from the bottom up', [(HEIGHT, '        float height = float(i) / float(kSteps);')]),
    ('the shift turned the wrong way', [(SAMPLE, SAMPLE.replace('v_uv + along', 'v_uv - along'))]),
    ('Vt = V, left in the world', [(VT, '    vec3 Vt = V;')]),
    ('V turned by mat3(T, B, N)', [(VT, '    vec3 Vt = mat3(T, B, N) * V;')]),
    ('texture() in the loop', [(SAMPLE, '        seen = texture(u_tex, v_uv + along * height).r;')]),
    ('textureLod at level 0 in the loop', [(SAMPLE, '        seen = textureLod(u_tex, v_uv + along * height, 0.0).r;')]),
    ('the derivatives taken in the loop', [(GRAD, '    float seenFirst = 0.0;'),
                                          (SAMPLE, '        vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);\n' + SAMPLE)]),
    ('B without the handedness', [(BLINE, '    vec3 B = cross(N, T);')]),
    ('the front face\'s frame, fixed', [(TLINE, '    vec3 T = vec3(1.0, 0.0, 0.0);'), (BLINE, '    vec3 B = vec3(0.0, 1.0, 0.0);')]),
    ('one step', [(MARCH, '    float h = texture(u_tex, v_uv).r;\n    out_color = Shade(texture(u_tex, v_uv + along * h).r);')]),
    ('no relief', [(MARCH, '    out_color = Shade(texture(u_tex, v_uv).r);')]),
]
SHOTS = [('cube', '1.9635'), ('plane', '0')]
def shoot(f, geometry, time):
    png = f.with_name(f.stem + '-' + geometry + '.png')
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--geometry', geometry, '--texture', 'shader-specs/height.png',
                        '--time', time, '--headless', '--strict', '--size', '256', '256', '--out', str(png)], cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    if r.returncode != 0: sys.exit(r.stdout + r.stderr)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    return Image.open(png).convert('RGB')
def check(f, spec):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', 'shader-specs/' + spec], cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    return count, [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
def off(a, b):
    n, top = 0, 0
    for p, q in zip(a.getdata(), b.getdata()):
        d = max(abs(x - y) for x, y in zip(p, q)); top = max(top, d); n += d > 6
    return n, top
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    return [check(f, s) for s in SPECS], [shoot(f, g, t) for g, t in SHOTS]
c0, i0 = run(REF, 'answer')
print(f'{"the answer":34s} ' + '  '.join(f'{s} {c[0]}' for s, c in zip(SPECS, c0)))
for name, edits in V:
    src = REF
    for a, b in edits:
        assert src.count(a) == 1, (name, a[:40])
        src = src.replace(a, b)
    cs, ims = run(src, name)
    print(f'{name:34s} ' + '  '.join(f'{s} {c[0]}' for s, c in zip(SPECS, cs)))
    print(f'{"":34s} pixels off the answer by over 6: ' + ', '.join(f'{g} {off(i, j)}' for (g, _), i, j in zip(SHOTS, ims, i0)))
    for s, c in zip(SPECS, cs):
        if c[1]: print(f'{"":34s} {s} failing: {c[1]}')

print(f'== shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(RUNS)}')
