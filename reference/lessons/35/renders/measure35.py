"""Lesson 35's measurements: the energy a reflection model sends back, worked out by numerical integration over the
hemisphere, and the sphere drawn with each model by shadertool, read back from its PNG.

The integrals: the outgoing hemisphere cut into 2000 rings of theta by 4000 slices of phi, each cell weighted by its
solid angle sin(theta) dtheta dphi (Maths day M5). The sphere: shadertool's, at time 0, the camera at (0, 1.2, 3.5),
the light at (4, 2, 0), to the right of the sphere and nearly square to the view (81.7 degrees from it, seen from the
centre). The constants are head.glsl's.
Pictures the page shows go to the course's lessons/images.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe; shadertool runs through the course's shadertool.bat,
as a learner runs it, from a temporary folder. The last two sections name the validation layer and the GPU.
Not in your copy: it holds the answer's model, and imports the maintainer's tools.
    python3 measure35.py COURSE > make.out"""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m35-'))
HEAD = (HERE / 'head.glsl').read_text()
LIGHT = ('4', '2', '0')
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, True if shadertool said it ran without the validation layer)

def st(*args, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    return r

# ---- the hemisphere, cut into cells
n = 2000
th = (np.arange(n) + 0.5) / n * np.pi / 2
ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi
T, P = np.meshgrid(th, ph, indexing='ij')
V = np.stack([np.sin(T) * np.cos(P), np.sin(T) * np.sin(P), np.cos(T)], -1)
dw = (np.pi / 2 / n) * (2 * np.pi / (2 * n)) * np.sin(T)

def reflected(f):
    """The fraction of the light arriving that goes back out: f times the outgoing cosine, over the hemisphere."""
    return float((f * np.cos(T) * dw).sum())

def lobe(s, theta_light):
    L = np.array([np.sin(theta_light), 0.0, np.cos(theta_light)])
    H = V + L
    H /= np.linalg.norm(H, axis=-1, keepdims=True)
    return np.clip(H[..., 2], 0.0, None) ** s

print('== the solid angle of the hemisphere, and the cosine over it, summed over the cells')
print(f'  sum of d omega:           {dw.sum():.5f}   (2 pi = {2 * np.pi:.5f})')
print(f'  sum of cos(theta) d omega: {reflected(np.ones_like(T)):.5f}   (pi = {np.pi:.5f})')
print(f'  Lambert, f = albedo / pi: reflects {reflected(np.full_like(T, 1 / np.pi)):.5f} of the light, times the albedo')
print('== Blinn-Phong\'s lobe, f = pow(dot(N, H), s): reflected, light at 0 and 60 degrees')
print('     s     plain          times (s + 8) / (8 pi)')
print('          0 deg   60 deg    0 deg   60 deg')
for s in (1, 8, 16, 32, 64, 128, 256):
    a0, a60 = lobe(s, 0.0), lobe(s, np.radians(60))
    k = (s + 8) / (8 * np.pi)
    print(f'  {s:4d}  {reflected(a0):6.3f}   {reflected(a60):6.3f}   {reflected(k * a0):6.3f}   {reflected(k * a60):6.3f}')

print('== the plain lobe, straight down: summed; exact, 8pi (s + 2^(-s/2)) / ((s+2)(s+4));')
print('   and the fit 8 pi / (s + 8), whose reciprocal is the factor')
for s in (1, 8, 32, 128):
    exact = 8 * np.pi * (s + 2 ** (-s / 2)) / ((s + 2) * (s + 4))
    print(f'  s = {s:3d}  summed {reflected(lobe(s, 0.0)):.4f}  exact {exact:.4f}  fit {8 * np.pi / (s + 8):.4f}')
sw = np.concatenate([np.linspace(0.01, 10, 20000), np.linspace(10, 256, 20000)])
exact = 8 * np.pi * (sw + 2 ** (-sw / 2)) / ((sw + 2) * (sw + 4))
print('== for which whole c does the fit 8 pi / (s + c) stay below the exact sum?')
print('   (s from 0.01 to 256)')
for cc in (6, 7, 8):
    above = sw[8 * np.pi / (sw + cc) > exact]
    print(f'  c = {cc}: ' + (f'above it for s from {above.min():.2f} to {above.max():.2f}' if len(above) else 'below it everywhere'))
normd = exact * (sw + 8) / (8 * np.pi)
print(f'  the factor times the exact sum, the normalised lobe straight down, over the same s:')
print(f'  {normd.min():.4f} (s = {sw[normd.argmin()]:.2f}) to {normd.max():.4f} (s = {sw[normd.argmax()]:.2f})')
print('== the lobe as facets, (s + 2) / (2 pi) pow(dot(N, H), s), over 4 cos(to L) cos(to V)')
print('   (Lesson 39\'s form, less its other two terms): reflected, light at 0 and 60 degrees')
cosV = np.cos(T)
for s in (32, 128, 256):
    row = []
    for deg in (0, 60):
        tl = np.radians(deg)
        row.append(reflected((s + 2) / (2 * np.pi) * lobe(s, tl) / (4 * np.cos(tl) * cosV)))
    print(f'  {s:4d}  {row[0]:6.3f}   {row[1]:6.3f}')

def render(body, name, light=LIGHT):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', 256, 256, '--geometry', 'sphere', '--light', *light,
           '--out', out)
    RUNS.append(('render', 'validation layers not installed' in r.stdout + r.stderr))
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out

def keep(src, name):
    IMAGES.mkdir(parents=True, exist_ok=True)
    (IMAGES / name).write_bytes(Path(src).read_bytes())

PRE = '''void main()
{
    vec3 N = normalize(v_normal);
    vec3 L = normalize(pc.u_light.xyz - v_world);
    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 H = normalize(L + V);
    float cosL = max(dot(N, L), 0.0);
'''
# ---- the highlight alone, drawn small enough not to clip: the light reflected by the lobe, summed over the picture
print('== the highlight alone, kSpecular * lobe * kLight * cosL, scaled so no pixel clips:')
print('   the red summed over the picture, divided by that scale, and its peak')
totals = {}
for label, scale in (('plain', 1.0), ('normalised', 0.2)):
    for s in (8, 32, 128):
        norm = '1.0' if label == 'plain' else f'({s}.0 + 8.0) / (8.0 * kPi)'
        body = PRE + f'    out_color = vec4(vec3({scale} * kSpecular * {norm} * pow(max(dot(N, H), 0.0), {s}.0) * kLight * cosL), 1.0);\n}}\n'
        img, path = render(body, f'spec{s}{label}')
        reds = [img.getpixel((x, y))[0] for y in range(256) for x in range(256)]
        assert max(reds) < 255, (label, s)
        totals[(label, s)] = sum(reds) / scale
        print(f'  {label:10s} s = {s:3d}  scale {scale}  sum {totals[(label, s)]:8.0f}  ({totals[(label, s)] / totals[(label, 8)]:.2f} of s = 8)'
              f'  peak {max(reds) / scale / 255:.2f}')
# the same normalised highlight with the light at the camera: square on where the highlight is, cosL there about 1
CAMERA = ('0', '1.2', '3.5')
print('   the normalised highlight again, with the light at the camera, (0, 1.2, 3.5):')
for s in (8, 32, 128):
    body = PRE + f'    out_color = vec4(vec3(0.2 * kSpecular * ({s}.0 + 8.0) / (8.0 * kPi) * pow(max(dot(N, H), 0.0), {s}.0) * kLight * cosL), 1.0);\n}}\n'
    img, path = render(body, f'speccam{s}', light=CAMERA)
    reds = [img.getpixel((x, y))[0] for y in range(256) for x in range(256)]
    assert max(reds) < 255, ('camera', s)
    totals[('camera', s)] = sum(reds) / 0.2
    print(f'  {"normalised":10s} s = {s:3d}  scale 0.2  sum {totals[("camera", s)]:8.0f}  ({totals[("camera", s)] / totals[("camera", 8)]:.2f} of s = 8)'
          f'  peak {max(reds) / 0.2 / 255:.2f}')
for s in (8, 128):
    body = PRE + f'    out_color = vec4(kAlbedo / kPi * kLight * cosL + vec3(kSpecular * pow(max(dot(N, H), 0.0), {s}.0) * kLight * cosL), 1.0);\n}}\n'
    img, path = render(body, f'plain{s}')
    keep(path, f'35-plain-{s}.png')
    body = PRE + f'    out_color = vec4(kAlbedo / kPi * kLight * cosL + vec3(kSpecular * ({s}.0 + 8.0) / (8.0 * kPi) * pow(max(dot(N, H), 0.0), {s}.0) * kLight * cosL), 1.0);\n}}\n'
    img, path = render(body, f'norm{s}')
    keep(path, f'35-normalised-{s}.png')

# ---- the lesson's model, and models wrong in one way each
RIGHT = PRE + '''    vec3 f = kAlbedo / kPi + vec3(kSpecular * (kShininess + 8.0) / (8.0 * kPi) * pow(max(dot(N, H), 0.0), kShininess));
    out_color = vec4(f * kLight * cosL, 1.0);
}
'''
WRONG = {
    'plain lobe': RIGHT.replace('(kShininess + 8.0) / (8.0 * kPi)', '1.0'),
    'no cosL': PRE + '''    vec3 diffuse = kAlbedo / kPi * kLight * cosL;
    vec3 specular = vec3(kSpecular * (kShininess + 8.0) / (8.0 * kPi) * pow(max(dot(N, H), 0.0), kShininess)) * kLight;
    out_color = vec4(diffuse + specular, 1.0);
}
''',
    'no / pi': RIGHT.replace('kAlbedo / kPi', 'kAlbedo'),
    'factor on all': PRE + '''    float k = (kShininess + 8.0) / (8.0 * kPi);
    vec3 f = k * (kAlbedo / kPi + vec3(kSpecular * pow(max(dot(N, H), 0.0), kShininess)));
    out_color = vec4(f * kLight * cosL, 1.0);
}
''',
    'Lesson 09': PRE + '''    out_color = vec4(kAlbedo * cosL + vec3(pow(max(dot(N, H), 0.0), kShininess)), 1.0);
}
''',
}
assert all(v != RIGHT for v in WRONG.values())
ref, path = render(RIGHT, 'right')
keep(path, '35-right.png')
shots = {}
shots['diffuse only'], _ = render(PRE + '    out_color = vec4(kAlbedo / kPi * kLight * cosL, 1.0);\n}\n', 'diffuseonly')
for key, body in WRONG.items():
    shots[key], path = render(body, key.replace(' ', '').replace('/', ''))
    if key in ('no cosL', 'plain lobe'):
        keep(path, f'35-{key.replace(" ", "-")}.png')
# where to check: pixels in a 3 by 3 patch of the right model's picture that varies by at most 10, not clipped, far from
# each wrong model in turn
def pick(wrong, avoid, close=None):
    best = None
    for y in range(2, 254):
        for x in range(2, 254):
            r = ref.getpixel((x, y))
            if max(r) >= 250 or r[0] < 20:
                continue
            if any(abs(ref.getpixel((x + i, y + j))[c] - r[c]) > 10 for i in (-1, 0, 1) for j in (-1, 0, 1) for c in range(3)):
                continue
            if any(abs(x - a) + abs(y - b) < 16 for a, b in avoid):
                continue
            if any(ref.getpixel((x + i, y + j)) == (0, 0, 0) for i in (-4, 0, 4) for j in (-4, 0, 4)):
                continue                                    # at least 4 pixels inside the sphere's edge
            if close and max(abs(a - b) for a, b in zip(shots[close].getpixel((x, y)), r)) > 2:
                continue                                    # the diffuse light alone is within 2 of the whole model
            score = min(max(abs(a - b) for a, b in zip(shots[k].getpixel((x, y)), r)) for k in wrong)
            if best is None or score > best[0]:
                best = (score, x, y)
    return best
print('== the pixels the checks read: the right rgb; each wrong model\'s largest difference')
SHORT = {'plain lobe': 'plain', 'no cosL': 'no cosL', 'no / pi': 'no / pi', 'factor on all': 'on all', 'Lesson 09': 'L09'}
print('  pixel        right rgb        ' + ''.join(f'{SHORT[k]:>9s}' for k in WRONG))
chosen = []
for wrong, close in ((('plain lobe',), None), (('no cosL',), None), (('no / pi', 'factor on all'), 'diffuse only')):
    score, x, y = pick(wrong, chosen, close)
    chosen.append((x, y))
    print(f'  ({x:3d}, {y:3d})  {str(ref.getpixel((x, y))):16s}' +
          ''.join(f'{max(abs(a - b) for a, b in zip(shots[k].getpixel((x, y)), ref.getpixel((x, y)))):9d}' for k in WRONG))
x, y = chosen[2]
print(f'  at ({x}, {y}), the diffuse light alone against the right model: off by at most '
      f'{max(abs(a - b) for a, b in zip(shots["diffuse only"].getpixel((x, y)), ref.getpixel((x, y))))}')

# ---- the lesson's checks, on the right model and on each wrong one
SPEC = COURSE / 'shader-specs' / 'lesson35.spec'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--check', SPEC)
    RUNS.append(('check', 'validation layers not installed' in r.stdout + r.stderr))
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
cosimg, _ = render(PRE + '    out_color = vec4(vec3(cosL), 1.0);\n}\n', 'cosL')
print('== the cosine to the light, cosL, at those three pixels (red / 255)')
for x, y in chosen:
    print(f'  ({x:3d}, {y:3d})  {cosimg.getpixel((x, y))[0] / 255:.2f}')
print('== lesson35.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()):
    print(f'  {key:14s} {checks(body, key.replace(" ", "").replace("/", ""))}')

# ---- two mistakes no pixel of this picture shows: the max inside the pow, and the max on cosL, left out
UNSEEN = {'no max in pow': RIGHT.replace('pow(max(dot(N, H), 0.0), kShininess)', 'pow(dot(N, H), kShininess)'),
          'no max on cosL': RIGHT.replace('float cosL = max(dot(N, L), 0.0);', 'float cosL = dot(N, L);')}
assert all(v != RIGHT for v in UNSEEN.values())
print('== without the max inside the pow, or on cosL: pixels that differ from the right model')
for key, body in UNSEEN.items():
    img, _ = render(body, key.replace(' ', ''))
    differ = sum(1 for y in range(256) for x in range(256) if img.getpixel((x, y)) != ref.getpixel((x, y)))
    print(f'  {key:14s} {differ} of 65536 pixels; the checks: {checks(body, key.replace(" ", ""))}')

# ---- where the light is: the angle between the light and the camera, seen from the sphere's centre
lp, cp = np.array([4.0, 2.0, 0.0]), np.array([0.0, 1.2, 3.5])
ang = np.degrees(np.arccos(lp @ cp / np.linalg.norm(lp) / np.linalg.norm(cp)))
print(f'== light (4, 2, 0) and camera (0, 1.2, 3.5), seen from the centre: {ang:.1f} degrees apart')

# which validation layer the runs above had (the library the loader loaded for one more --strict render, and its
# manifest), and whether shadertool loaded it in every one: it prints "validation layers not installed; continuing
# without" when it cannot
print('== the validation layer of the runs above')
st('--file', WORK / 'right.frag', '--headless', '--strict', '--size', 2, 2, '--geometry', 'sphere', '--out',
   WORK / 'layer.png', extra={'VK_LOADER_DEBUG': 'layer'})
lib = next((l.split('Loading layer library ')[1].strip() for l in LAST[0].splitlines()
            if 'Loading layer library' in l and 'khronos_validation' in l), None)
if lib:
    man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
    if sys.platform != 'win32': man = Path('/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json')   # Linux's loader gives the library's name alone
    layer = json.loads(man.read_text())['layer']
    where = "the Vulkan SDK's" if 'VulkanSDK' in man.parts else str(man.parent)   # the folder the loader found it in
    print(f"  {layer['name']} {layer['api_version']}, {man.name} ({where})")
else:
    print('  the loader loaded no validation layer')
renders = sum(1 for k, _ in RUNS if k == 'render')
print(f'  shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(n for _, n in RUNS)}')
print(f'    {renders} renders with --strict (exit non-zero on any validation error), all exit 0')
print(f'    {len(RUNS) - renders} --check runs (a validation error adds a failing check; every total above is of 4)')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
