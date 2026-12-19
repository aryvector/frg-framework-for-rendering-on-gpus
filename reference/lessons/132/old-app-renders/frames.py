"""Lesson 132: how many pixels of the reference app's frame some changes alter, and which way, for the changes that pass
    every check. It needs the maintainer's files: a scratch course with the reference engine, as run_reference_apps.sh
    builds it. The reference app (reference/reference_apps/lesson132) is put in apps/lesson132 and run through
    ./RunApps.sh 132; a change to shader.comp then reruns the built app directly (the app loads the shader when it
    runs), and a change to main.cpp goes through ./RunApps.sh again. Each frame is compared with the reference app's,
    pixel by pixel, and checked as RunApps' stage 5 checks it.
    python3 frames.py SCRATCH_COURSE COURSE > frames.out"""
import re, shutil, subprocess, sys
from pathlib import Path
from PIL import Image
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson132')
APP = W / 'apps' / 'lesson132'
SHIFT = 'vec3 o = OffsetRayOrigin(w0 * (A + tA) + b.x * (B + tB) + b.y * (C + tC), ng);'
FLIP = '    vec3 ng = normalize(cross(B - A, C - A)); if (dot(ng, ns) < 0.0) ng = -ng;         // the flat one, outward\n'
COUNT = '    vec3 ng = normalize(cross(B - A, C - A)); if (dot(ng, ns) < 0.0) { ng = -ng; imageStore(frame, px, vec4(1, 0, 1, 1)); return; }\n'
shader_cases = [
    ('a big offset of 0.05 along the smooth normal: MODE 3', [(SHIFT, 'vec3 o = p + ns * 0.05;')]),
    ('the flat normal not turned outward', [(FLIP, '    vec3 ng = normalize(cross(B - A, C - A));\n')]),
    ('the flat normal, where it points inward, drawn magenta', [(FLIP, COUNT)]),
]
# Changes the size of a rounding to the reference app's shader: whether a pixel on the rim of the small sphere's shadow,
# where the big offset differs from the shift, keeps its value.
BLOCKED = '  rayQueryInitializeEXT(s, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, o, 0.0, d, 100.0);'
rounding_cases = [
    ("the camera's k written 0.5773502691896258", [('* 0.57735027);', '* 0.5773502691896258);')]),
    ('the shadow ray from tmin 0.000001, not 0', [(BLOCKED, BLOCKED.replace(' o, 0.0, d,', ' o, 0.000001, d,'))]),
    ('the shifted point summed in another order', [(SHIFT, 'vec3 o = OffsetRayOrigin(p + (w0 * tA + b.x * tB + b.y * tC) + (w0 * (A - p) + b.x * (B - p) + b.y * (C - p)), ng);')]),
    ('the flat normal from the cross product of C - B and A - B', [(FLIP, FLIP.replace('cross(B - A, C - A)', 'cross(C - B, A - B)'))]),
    ('the shadow ray toward L normalised once more', [('    if (Blocked(o, L)) lit = 0.0;', '    if (Blocked(o, normalize(L))) lit = 0.0;')]),
    ('the light written normalize(vec3(4.0, -1.0, 0.8))', [('const vec3 L = normalize(vec3(1.0, -0.25, 0.2));', 'const vec3 L = normalize(vec3(4.0, -1.0, 0.8));')]),
]
# Larger than a rounding: how far the rim pixel (84, 52) is from turning lit.
margin_cases = [(f'the light turned: its z {e:+g}', [('const vec3 L = normalize(vec3(1.0, -0.25, 0.2));', f'const vec3 L = normalize(vec3(1.0, -0.25, {0.2 + e!r}));')]) for e in (0.003, -0.003)]
margin_cases += [(f'the shadow ray started {e} further along the flat normal', [(SHIFT, SHIFT.replace(', ng);', f', ng) + {e} * ng;'))]) for e in (0.001, 0.003, 0.01)]
main_cases = [
    ('the pole triangles kept', [('                if (j != 0) indices.insert', '                indices.insert'),
                                 ('                if (j != rings - 1) indices.insert', '                indices.insert'),
                                 ('indices.size() / 3u != 224u + 960u', 'indices.size() / 3u != 256u + 1024u')]),
]
pts = ((62, 86), (88, 55), (104, 52), (83, 42), (2, 2))
def fresh():
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'): shutil.copy(C / 'apps' / 'lesson132' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'): shutil.copy(REF / g, APP / g)
def patch(f, pairs):
    t = (APP / f).read_text()
    for a, b in pairs:
        assert t.count(a) == 1, a
        t = t.replace(a, b)
    (APP / f).write_text(t)
def runapps():
    r = subprocess.run(['./RunApps.sh', '132'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    return 'All five stages passed' in r.stdout
def checks(png):
    c = subprocess.run(['./shadertool.sh', '--check-image', str(png), '--spec', str(APP / 'expected.spec')], cwd=W, capture_output=True, text=True).stdout
    m = re.search(r'(\d+) of (\d+) passing', c)
    return m.group(0) if m else '?'
def frame(png):
    im = Image.open(png).convert('RGB')
    return [im.getpixel((x, y)) for y in range(128) for x in range(128)], im
def report(name, png, ref):
    px, im = frame(png)
    unlike = [(i % 128, i // 128, a, b) for i, (a, b) in enumerate(zip(px, ref)) if a != b]
    darker = sum(1 for *_, a, b in unlike if sum(a) < sum(b)); lighter = len(unlike) - darker
    vals = '; '.join(f'({x}, {y}) {im.getpixel((x, y))[0]} {im.getpixel((x, y))[1]} {im.getpixel((x, y))[2]}' for x, y in pts)
    print(f'{name}: {checks(png)}; {len(unlike)} pixels unlike the reference app\'s, {darker} darker and {lighter} lighter')
    print(f'    {vals}')
    for x, y, a, b in unlike[:12]: print(f'    ({x}, {y}) {a[0]} {a[1]} {a[2]}, the reference app\'s {b[0]} {b[1]} {b[2]}')
    if len(unlike) > 12: print(f'    ... and {len(unlike) - 12} more')
fresh()
assert runapps(), 'the reference app did not pass'
refpng = W / 'frames-ref.png'; shutil.copy(APP / 'build' / 'out.png', refpng)
ref, _ = frame(refpng)
report("the reference app's", refpng, ref)
_, rim = frame(refpng)
print('    the rim: ' + '; '.join(f'({x}, {y}) {rim.getpixel((x, y))[0]}' for x, y in ((84, 51), (84, 52), (84, 53), (83, 52), (85, 52))))
orig = (APP / 'shader.comp').read_text()
for name, pairs in shader_cases:
    patch('shader.comp', pairs)
    out = W / 'frames.png'
    r = subprocess.run([str(APP / 'build' / 'app'), '--out', str(out)], capture_output=True, text=True)
    if r.returncode: print(f'{name}: the app exited with code {r.returncode}')
    else: report(name, out, ref)
    (APP / 'shader.comp').write_text(orig)
print('changes the size of a rounding, to the reference app\'s shader.comp:')
for name, pairs in rounding_cases:
    patch('shader.comp', pairs)
    out = W / 'frames.png'
    r = subprocess.run([str(APP / 'build' / 'app'), '--out', str(out)], capture_output=True, text=True)
    if r.returncode: print(f'{name}: the app exited with code {r.returncode}')
    else:
        report(name, out, ref)
        px, im = frame(out)
        print('    the rim: ' + '; '.join(f'({x}, {y}) {im.getpixel((x, y))[0]}' for x, y in ((84, 51), (84, 52), (84, 53), (83, 52), (85, 52))))
    (APP / 'shader.comp').write_text(orig)
print('larger changes, to find how far the rim pixel (84, 52) is from turning lit:')
for name, pairs in margin_cases:
    patch('shader.comp', pairs)
    out = W / 'frames.png'
    r = subprocess.run([str(APP / 'build' / 'app'), '--out', str(out)], capture_output=True, text=True)
    if r.returncode: print(f'{name}: the app exited with code {r.returncode}')
    else:
        px, im = frame(out)
        print(f'{name}: {checks(out)}; the rim: ' + '; '.join(f'({x}, {y}) {im.getpixel((x, y))[0]}' for x, y in ((84, 51), (84, 52), (84, 53), (83, 52), (85, 52))))
    (APP / 'shader.comp').write_text(orig)
for name, pairs in main_cases:
    fresh(); patch('main.cpp', pairs)
    if not runapps(): print(f'{name}: RunApps did not pass all five stages')
    report(name, APP / 'build' / 'out.png', ref)
