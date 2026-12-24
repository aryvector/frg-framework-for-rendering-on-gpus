"""Lesson 38's measurements: Schlick's Fresnel term, the energy each way of splitting diffuse and specular sends
back, worked out by numerical integration over the hemisphere as in Lesson 35, and the plane drawn with each model by
shadertool, read back from its PNG.

The integrals: the outgoing hemisphere cut into 1000 rings of theta by 2000 slices of phi, each cell weighted by its
solid angle (Maths day M5), the albedo white (1, 1, 1) so that "sends back more than arrives" means a sum above 1.
The plane: shadertool's at time 0, the camera at (0, 1.2, 3.5), the light at (0, 1, -3): beyond the plane's far edge
and low, so that the light comes back towards the eye at a wide angle to it. The constants are
head.glsl's. Pictures the page shows go to the course's lessons/images.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder. The last sections record the
validation layer of every run and the GPU (shadertool --info).
Not in your copy: it holds the answer's lines, and imports the maintainer's tools.
    python3 measure38.py COURSE > make.out"""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m38-'))
HEAD = (HERE / 'head.glsl').read_text()
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, True if shadertool said it ran without the validation layer)

def st(*args, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    return r
LIGHT = ('0', '1', '-3')
F0, S = 0.04, 8.0
NORM = (S + 8) / (8 * np.pi)

n = 1000
th = (np.arange(n) + 0.5) / n * np.pi / 2
ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi
T, P = np.meshgrid(th, ph, indexing='ij')
V = np.stack([np.sin(T) * np.cos(P), np.sin(T) * np.sin(P), np.cos(T)], -1)
dw = (np.pi / 2 / n) * (2 * np.pi / (2 * n)) * np.sin(T)

def reflected(f):
    return float((f * np.cos(T) * dw).sum())

def schlick(c):
    return F0 + (1 - F0) * (1 - c) ** 5

print('== Schlick\'s F, F0 = 0.04, at each angle at which the light meets the surface (Step 3)')
print('  angle  ' + ''.join(f'{d:>7d}' for d in (0, 30, 45, 60, 70, 80, 85, 89)))
print('  F      ' + ''.join(f'{schlick(np.cos(np.radians(d))):7.3f}' for d in (0, 30, 45, 60, 70, 80, 85, 89)))

print(f'== white albedo, s = {S:g}: what each model sends back, light at each angle (1 = all)')
print('  angle   Lesson 35 (0.3)   F on the lobe   F on the lobe, (1 - F) on the diffuse')
for deg in (0, 30, 60, 75, 85):
    tl = np.radians(deg)
    L = np.array([np.sin(tl), 0.0, np.cos(tl)])
    H = V + L
    H /= np.linalg.norm(H, axis=-1, keepdims=True)
    lobe = np.clip(H[..., 2], 0, None) ** S
    F = schlick(np.clip((H * V).sum(-1), 0, 1))
    diffuse = np.full_like(T, 1 / np.pi)
    l35 = reflected(diffuse + 0.3 * NORM * lobe)
    fl = reflected(diffuse + F * NORM * lobe)
    both = reflected((1 - F) * diffuse + F * NORM * lobe)
    print(f'  {deg:5d}   {l35:15.3f}   {fl:13.3f}   {both:13.3f}')

def render(body, name, light=LIGHT, size='256'):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', size, size, '--geometry', 'plane', '--light', *light,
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
    float lobe = pow(max(dot(N, H), 0.0), kShininess);
    float norm = (kShininess + 8.0) / (8.0 * kPi);
'''
FRES = '    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);\n'
RIGHT = PRE + FRES + '''    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(F * norm * lobe);
    out_color = vec4(f * kLight * cosL, 1.0);
}
'''
WRONG = {
    'no Fresnel': PRE + '''    vec3 f = kAlbedo / kPi + vec3(kF0 * norm * lobe);
    out_color = vec4(f * kLight * cosL, 1.0);
}
''',
    'N.V': RIGHT.replace('max(dot(H, V), 0.0), 5.0)', 'max(dot(N, V), 0.0), 5.0)'),
    'no 1 - F': RIGHT.replace('(1.0 - F) * kAlbedo', 'kAlbedo'),
    'F on both': RIGHT.replace('(1.0 - F) * kAlbedo', 'F * kAlbedo'),
    'Lesson 35': PRE + '''    vec3 f = kAlbedo / kPi + vec3(0.3 * norm * lobe);
    out_color = vec4(f * kLight * cosL, 1.0);
}
''',
}
assert all(v != RIGHT for v in WRONG.values())
ref, path = render(RIGHT, 'right')
shots = {}
for key, body in WRONG.items():
    shots[key], path = render(body, key.replace(' ', '').replace('.', ''))
# the pictures the page shows, at 368 so that two sit side by side in the page's 760 pixels: the model, and without Fresnel
for key, body in (('right', RIGHT), ('no-fresnel', WRONG['no Fresnel'])):
    _, path = render(body, f'page-{key}', size='368')
    keep(path, f'38-{key}.png')
# where to check: pixels in a 3 by 3 patch of the right model's picture that varies by at most 10, not clipped, at least
# 4 pixels inside the plane's edge, far from the pixels already chosen, and as far as can be from each wrong model
def diff(a, b):
    return max(abs(p - q) for p, q in zip(a, b))
def pick(wrong, avoid):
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
                continue
            score = min(diff(shots[k].getpixel((x, y)), r) for k in wrong)
            if best is None or score > best[0]:
                best = (score, x, y)
    return best
SHORT = {'no Fresnel': 'no F', 'N.V': 'N.V', 'no 1 - F': 'no 1-F', 'F on both': 'F both', 'Lesson 35': 'L35'}
print('== the pixels the checks read: the right rgb, each wrong model\'s largest difference')
print('  pixel        right rgb        ' + ''.join(f'{SHORT[k]:>8s}' for k in WRONG))
chosen = []
for wrong in (('no Fresnel', 'N.V', 'Lesson 35'), ('no 1 - F',), ('F on both',)):
    score, x, y = pick(wrong, chosen)
    chosen.append((x, y))
    print(f'  ({x:3d}, {y:3d})  {str(ref.getpixel((x, y))):16s}' + ''.join(f'{diff(shots[k].getpixel((x, y)), ref.getpixel((x, y))):8d}' for k in WRONG))

# ---- the lesson's checks, on the right model and on each wrong one
SPEC = COURSE / 'shader-specs' / 'lesson38.spec'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--check', SPEC)
    RUNS.append(('check', 'validation layers not installed' in r.stdout + r.stderr))
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson38.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()):
    print(f'  {key:12s} {checks(body, key.replace(" ", "").replace(".", ""))}')
fimg, _ = render(PRE + FRES + '    out_color = vec4(vec3(F), 1.0);\n}\n', 'F')
print('== F itself at those three pixels (grey / 255)')
for x, y in chosen:
    print(f'  ({x:3d}, {y:3d})  {fimg.getpixel((x, y))[0] / 255:.2f}')
print('== F down the middle of the plane, x = 128, row y from the far edge to the near one')
rows = [y for y in range(256) if fimg.getpixel((128, y)) != (0, 0, 0)]
print('  ' + '  '.join(f'{y}: {fimg.getpixel((128, y))[0] / 255:.2f}' for y in rows[::6] + [rows[-1]]))
front, _ = render(PRE + FRES + '    out_color = vec4(vec3(F), 1.0);\n}\n', 'Ffront', light=('0', '3', '4'))
rows = [y for y in range(256) if front.getpixel((128, y)) != (0, 0, 0)]
print('== the same, the light at (0, 3, 4) instead: behind the camera and above it')
print('  ' + '  '.join(f'{y}: {front.getpixel((128, y))[0] / 255:.2f}' for y in rows[::6] + [rows[-1]]))
# F, and the angle between L and V, over the whole plane: the angle drawn as grey, 180 degrees white
angle, _ = render(PRE + '    out_color = vec4(vec3(acos(clamp(dot(L, V), -1.0, 1.0)) / kPi), 1.0);\n}\n', 'angleLV')
on = [(x, y) for y in range(256) for x in range(256) if fimg.getpixel((x, y)) != (0, 0, 0)]
fs = [fimg.getpixel(p)[0] / 255 for p in on]
ang = [angle.getpixel(p)[0] / 255 * 180 for p in on]
print('== the whole plane, light at (0, 1, -3): F, and the angle between L and V')
print(f'  F {min(fs):.2f} to {max(fs):.2f}; the angle {min(ang):.0f} to {max(ang):.0f} degrees; {len(on)} pixels')
# each wrong model's colour at the three pixels, so that the page can say which way each is off
print('== each model\'s rgb at the three pixels')
for x, y in chosen:
    print(f'  ({x:3d}, {y:3d})  right {ref.getpixel((x, y))}  ' + '  '.join(f'{SHORT[k]} {shots[k].getpixel((x, y))}' for k in WRONG))
# how much the lobe adds: each picture against the same one with only the diffuse, the brightest difference on the plane
DIFFUSE = PRE + '''    vec3 f = kAlbedo / kPi;
    out_color = vec4(f * kLight * cosL, 1.0);
}
'''
def lobe_adds(body, light, name):
    a, _ = render(body, name, light=light)
    b, _ = render(DIFFUSE, name + '-diffuse', light=light)
    best = max(((max(p - q for p, q in zip(a.getpixel((x, y)), b.getpixel((x, y)))), x, y)
                for y in range(256) for x in range(256) if b.getpixel((x, y)) != (0, 0, 0)))
    return best
print('== the most each picture is brighter than the diffuse alone (below 0: darker everywhere)')
for label, body, light in (('right, light at 0 1 -3', RIGHT, LIGHT), ('no Fresnel, light at 0 1 -3', WRONG['no Fresnel'], LIGHT),
                           ('right, light at 0 3 4', RIGHT, ('0', '3', '4')), ('no Fresnel, light at 0 3 4', WRONG['no Fresnel'], ('0', '3', '4'))):
    d, x, y = lobe_adds(body, light, label.replace(' ', '').replace(',', ''))
    print(f'  {label:30s} {d:4d}, at ({x}, {y})'.replace('0 1 -3', '(0, 1, -3)').replace('0 3 4', '(0, 3, 4)'))
# the right model against "no Fresnel" with the light behind the camera: how far apart they are anywhere on the plane
a, _ = render(RIGHT, 'front-right', light=('0', '3', '4'))
b, _ = render(WRONG['no Fresnel'], 'front-noF', light=('0', '3', '4'))
far = max(diff(a.getpixel((x, y)), b.getpixel((x, y))) for y in range(256) for x in range(256))
print(f'== light at (0, 3, 4): the right model and "no Fresnel" differ by at most {far} anywhere')
# F of dot(N, V), the angle fixit 38a's colleague used, at the three pixels
fnv, _ = render(PRE + FRES.replace('dot(H, V)', 'dot(N, V)') + '    out_color = vec4(vec3(F), 1.0);\n}\n', 'FNV')
print('== F of dot(N, V) instead, at the three pixels (grey / 255): ' + ', '.join(f'({x}, {y}) {fnv.getpixel((x, y))[0] / 255:.2f}' for x, y in chosen))

# which validation layer the runs above had (the library the loader loaded for one more --strict render, and its
# manifest), and whether shadertool loaded it in every one: it prints "validation layers not installed; continuing
# without" when it cannot
print('== the validation layer of the runs above')
st('--file', WORK / 'right.frag', '--headless', '--strict', '--size', 2, 2, '--geometry', 'plane', '--light', *LIGHT,
   '--out', WORK / 'layer.png', extra={'VK_LOADER_DEBUG': 'layer'})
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
print(f'    {len(RUNS) - renders} --check runs (a validation error adds a failing check; the totals above are of 4)')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
