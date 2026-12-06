"""Lesson 33's shader of your own: each variant is one mistake made in the answer, shaders/step-12.frag, run against
both of the lesson's specs (the plane, lesson33.spec, and the low-poly sphere, lesson33-sphere.spec); the checks must fail on
each one the page names as caught, and the page says which pass.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat.  python3 variants.py COURSE > variants.out"""
import math, os, re, subprocess, sys
from pathlib import Path
from PIL import Image
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H.parent / 'shaders' / 'step-12.frag').read_text()
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it
DPDU = '    vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;'
DPDV = '    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;'
TLINE = '    vec3 T = normalize(dpdu - N * dot(N, dpdu));'
BLINE = '    vec3 B = cross(N, T) * handedness;'
TN = '    vec3 tn = texture(u_tex, v_uv).xyz * 2.0 - 1.0;'
NLINE = '    vec3 n = normalize(mat3(T, B, N) * tn);'
V = [
    ('B without the handedness', [(BLINE, '    vec3 B = cross(N, T);')]),
    ('B with its sign assumed', [(BLINE, '    vec3 B = cross(T, N);')]),
    ('the sign made up by the map', [(BLINE, '    vec3 B = cross(N, T);'), (TN, TN + '\n    tn.y = -tn.y;')]),
    ('no division by det', [(DPDU, DPDU.replace(' / det', '')), (DPDV, DPDV.replace(' / det', ''))]),
    ('no Gram-Schmidt', [(TLINE, '    vec3 T = normalize(dpdu);')]),
    ('T from dFdx alone', [(TLINE, '    vec3 T = normalize(dpdx - N * dot(N, dpdx));')]),
    ('the handedness as a length', [(BLINE, '    vec3 B = cross(N, T) * dot(cross(N, T), dpdv);')]),
    ('the matrix transposed', [(NLINE, '    vec3 n = normalize(transpose(mat3(T, B, N)) * tn);')]),
    ('no normalize at the end', [(NLINE, '    vec3 n = mat3(T, B, N) * tn;')]),
    ('the map not decoded', [(TN, '    vec3 tn = texture(u_tex, v_uv).xyz;')]),
    ('the map used as a world direction', [(NLINE, '    vec3 n = normalize(tn);')]),
    ('lit with N, the map unused', [('    out_color = Light(n);', '    out_color = Light(N);')]),
]
PLANE = [(152, 128), (103, 128), (127, 120), (127, 136), (178, 128)]
SPHERE = [(115, 94), (132, 109), (147, 177), (152, 113)]
RUNS = []   # one entry per shadertool run: True if it said it ran without the validation layer
def shoot(f, geometry):
    png = f.with_name(f.stem + '-' + geometry + '.png')
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--geometry', geometry, '--texture',
                        'shader-specs/normalmap.png', '--headless', '--strict', '--size', '256', '256', '--out', str(png)],
                       cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    if r.returncode != 0: sys.exit(r.stdout + r.stderr)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    return Image.open(png).convert('RGB')
def check(f, spec):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', 'shader-specs/' + spec],
                       cwd=C, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    plane, sphere, low = shoot(f, 'plane'), shoot(f, 'sphere'), shoot(f, 'sphere-low')
    return f, check(f, 'lesson33.spec'), check(f, 'lesson33-sphere.spec'), plane, sphere, low
def red(im, pts): return [im.getpixel(p)[0] for p in pts]
def strip(im):   # the sphere spec's region, 124 130 128 148: mean of (r + g + b) / 3 / 255
    v = [sum(im.getpixel((x, y))) / 3 / 255 for y in range(130, 148) for x in range(124, 128)]
    return round(sum(v) / len(v), 4)
def off(a, b):
    n, top = 0, 0
    for p, q in zip(a.getdata(), b.getdata()):
        d = max(abs(x - y) for x, y in zip(p, q)); top = max(top, d); n += d > 6
    return n, top
KEPT = {}
f0, cp, cs, p0, s0, l0 = run(REF, 'answer')
print('red at the plane\'s five pixels', PLANE, 'and the low-poly sphere\'s four', SPHERE)
print(f'{"the answer":34s} plane {cp[0]}  sphere {cs[0]}')
print(f'{"":34s} plane red {red(p0, PLANE)}  low-poly sphere red {red(l0, SPHERE)}, strip {strip(l0)}')
for name, edits in V:
    src = REF
    for a, b in edits:
        assert src.count(a) == 1, (name, a)
        src = src.replace(a, b)
    f, cp, cs, p, s, l = run(src, name)
    print(f'{name:34s} plane {cp[0]}  sphere {cs[0]}')
    print(f'{"":34s} plane red {red(p, PLANE)}  low-poly sphere red {red(l, SPHERE)}, strip {strip(l)}')
    print(f'{"":34s} pixels off the answer by over 6: plane {off(p, p0)}, sphere {off(s, s0)}, low-poly sphere {off(l, l0)}')
    if cp[1]: print(f'{"":34s} plane failing: {cp[1]}')
    if cs[1]: print(f'{"":34s} sphere failing: {cs[1]}')
    KEPT[name] = (p, l)

# Where two mistakes change the picture. No Gram-Schmidt: red, answer minus mistake, at each pixel of the sphere
# spec's strip. No normalize: the plane's pixels off by over 6, placed on the map through a render of v_uv, as
# distances from the bump's centre (texel 32, 32) in texels, against how far the bump (the texels that are not flat) reaches.
STRIP = [(x, y) for y in range(130, 148) for x in range(124, 128)]
p, l = KEPT['no Gram-Schmidt']
d = [l0.getpixel(q)[0] - l.getpixel(q)[0] for q in STRIP]
print(f'== no Gram-Schmidt, the low-poly sphere\'s strip: {len(STRIP)} pixels, each darker in red by {min(d)} to {max(d)}')
p, l = KEPT['no normalize at the end']
(H / 'variants' / 'uv.frag').write_text(REF[:REF.index('void main()')] + 'void main() { out_color = vec4(v_uv, 0.0, 1.0); }\n')
uv = shoot(H / 'variants' / 'uv.frag', 'plane')
far = [math.dist((uv.getpixel(q)[0] / 255 * 64, uv.getpixel(q)[1] / 255 * 64), (32, 32))
       for q in ((x, y) for y in range(256) for x in range(256))
       if max(abs(a - b) for a, b in zip(p.getpixel(q), p0.getpixel(q))) > 6]
M = Image.open(C / 'shader-specs' / 'normalmap.png').convert('RGB')
reach = max(math.dist((x + 0.5, y + 0.5), (32, 32)) for y in range(64) for x in range(64) if M.getpixel((x, y)) != (128, 128, 255))
print(f'== no normalize at the end, the plane: {len(far)} pixels off by over 6, {min(far):.1f} to {max(far):.1f} texels from '
      f'the bump\'s centre; the bump, the texels other than (128, 128, 255), reaches {reach:.1f}')
print(f'== shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(RUNS)}')
