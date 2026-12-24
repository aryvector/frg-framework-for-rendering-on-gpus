"""Lesson 39's measurements: the GGX distribution of facets, Smith's shadowing term in Schlick's form, and the
energy the facet model sends back over the hemisphere, worked out by numerical integration as in Lessons 35 and 38;
and the sphere drawn with each model by shadertool, read back from its PNG.

The sphere: shadertool's at time 0, the camera at (0, 1.2, 3.5), the light at (4, 2, 0), as in Lesson 35. The
constants are head.glsl's. Pictures the page shows go to the course's lessons/images.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe; shadertool runs through the course's shadertool.bat,
as a learner runs it, from a temporary folder. The last two sections name the validation layer and the GPU.
Not in your copy: it holds the answer's model, and imports the maintainer's tools.
    python3 measure39.py COURSE > make.out"""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m39-'))
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, True if shadertool said it ran without the validation layer)

def st(*args, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    return r
HEAD = (HERE / 'head.glsl').read_text()
LIGHT = ('4', '2', '0')
F0 = 0.04

n = 1000
th = (np.arange(n) + 0.5) / n * np.pi / 2
ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi
T, P = np.meshgrid(th, ph, indexing='ij')
V = np.stack([np.sin(T) * np.cos(P), np.sin(T) * np.sin(P), np.cos(T)], -1)
dw = (np.pi / 2 / n) * (2 * np.pi / (2 * n)) * np.sin(T)

def D(cosH, r):
    a2 = (r * r) ** 2
    d = cosH * cosH * (a2 - 1) + 1
    return a2 / (np.pi * d * d)

def G1(c, r):
    k = (r + 1) ** 2 / 8
    return c / (c * (1 - k) + k)

print('== GGX: the facets\' area, projected onto the surface, summed over every way they face')
print('  (it must be 1: the facets of a patch of surface, laid flat, cover that patch)')
cosH = np.cos(T)
for r in (0.1, 0.25, 0.4, 0.6, 0.8, 1.0):
    print(f'  roughness {r:4.2f}: {float((D(cosH, r) * cosH * dw).sum()):.4f}   peak D(1) = {float(D(np.array(1.0), r)):8.2f}')

def lobe_sum(r, deg, withG=True, withF=False, diffuse=False):
    tl = np.radians(deg)
    L = np.array([np.sin(tl), 0.0, np.cos(tl)])
    H = V + L
    H /= np.linalg.norm(H, axis=-1, keepdims=True)
    cH = np.clip(H[..., 2], 0, 1)
    cV = np.cos(T)
    cL = np.cos(tl)
    F = F0 + (1 - F0) * (1 - np.clip((H * V).sum(-1), 0, 1)) ** 5 if withF else 1.0
    G = G1(cV, r) * G1(cL, r) if withG else 1.0
    f = D(cH, r) * G * F / np.maximum(4 * cV * cL, 1e-3)
    if diffuse:
        f = f + (1 - F) / np.pi
    return float((f * cV * dw).sum())

print('== the lobe, every facet a perfect mirror (F = 1): what it sends back, light at each angle')
print('  roughness      ' + ''.join(f'{d:>8d}' for d in (0, 30, 60, 75, 85)) + '   (degrees)')
for r in (0.25, 0.4, 0.8):
    print(f'  {r:4.2f} with G  ' + ''.join(f'{lobe_sum(r, d):8.3f}' for d in (0, 30, 60, 75, 85)))
    print(f'  {r:4.2f} no G    ' + ''.join(f'{lobe_sum(r, d, withG=False):8.3f}' for d in (0, 30, 60, 75, 85)))
print('== roughness 0.4, Schlick\'s F: the specular alone, and with (1 - F) on a white diffuse')
print('  specular       ' + ''.join(f'{lobe_sum(0.4, d, withF=True):8.3f}' for d in (0, 30, 60, 75, 85)))
print('  with diffuse   ' + ''.join(f'{lobe_sum(0.4, d, withF=True, diffuse=True):8.3f}' for d in (0, 30, 60, 75, 85)))

def render(body, name, light=LIGHT, size='256'):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', size, size, '--geometry', 'sphere', '--light', *light,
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
    float cosV = max(dot(N, V), 0.0);
    float cosH = max(dot(N, H), 0.0);
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);
'''
TERMS = '''    float a = kRoughness * kRoughness;
    float d = cosH * cosH * (a * a - 1.0) + 1.0;
    float D = a * a / (kPi * d * d);
    float k = (kRoughness + 1.0) * (kRoughness + 1.0) / 8.0;
    float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));
'''
END = '''    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));
    out_color = vec4(f * kLight * cosL, 1.0);
}
'''
RIGHT = PRE + TERMS + END
WRONG = {
    'no G': RIGHT.replace('float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));', 'float G = 1.0;'),
    'no 4 cos cos': RIGHT.replace('/ max(4.0 * cosL * cosV, 0.001)', ''),
    'a not squared': RIGHT.replace('float a = kRoughness * kRoughness;', 'float a = kRoughness;'),
    'G of V only': RIGHT.replace(' * (cosL / (cosL * (1.0 - k) + k))', ''),
    'no / pi': RIGHT.replace('kAlbedo / kPi', 'kAlbedo'),
    'Lesson 38': PRE + '''    float s = 2.0 / (kRoughness * kRoughness * kRoughness * kRoughness) - 2.0;   // Blinn-Phong's s for this roughness
    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(F * (s + 8.0) / (8.0 * kPi) * pow(cosH, s));
    out_color = vec4(f * kLight * cosL, 1.0);
}
''',
}
assert all(v != RIGHT for v in WRONG.values())
ref, _ = render(RIGHT, 'right')
shots = {k: render(b, k.replace(' ', '').replace('/', ''))[0] for k, b in WRONG.items()}
for key, body in (('right', RIGHT), ('no-g', WRONG['no G'])):
    _, path = render(body, f'page-{key}', size='368')
    keep(path, f'39-{key}.png')

def diff(a, b):
    return max(abs(p - q) for p, q in zip(a, b))
def pick(wrong, avoid, apart=16):
    best = None
    for y in range(2, 254):
        for x in range(2, 254):
            r = ref.getpixel((x, y))
            if max(r) >= 250 or r[0] < 20:
                continue
            if any(abs(ref.getpixel((x + i, y + j))[c] - r[c]) > 10 for i in (-1, 0, 1) for j in (-1, 0, 1) for c in range(3)):
                continue
            if any(abs(x - a) + abs(y - b) < apart for a, b in avoid):
                continue
            if any(ref.getpixel((x + i, y + j)) == (0, 0, 0) for i in (-4, 0, 4) for j in (-4, 0, 4)):
                continue
            score = min(diff(shots[k].getpixel((x, y)), r) for k in wrong)
            if best is None or score > best[0]:
                best = (score, x, y)
    return best
SHORT = {'no G': 'no G', 'no 4 cos cos': 'no 4cc', 'a not squared': 'a', 'G of V only': 'G(V)', 'no / pi': 'no /pi', 'Lesson 38': 'L38'}
print('== the pixels the checks read: the right rgb, each wrong model\'s largest difference')
print('  pixel        right rgb        ' + ''.join(f'{SHORT[k]:>8s}' for k in WRONG))
chosen = []
for wrong, apart in ((('no G', 'no 4 cos cos', 'a not squared', 'G of V only', 'Lesson 38'), 16),
                     (('no G', 'no 4 cos cos', 'a not squared', 'Lesson 38'), 5), (('no / pi',), 16)):
    score, x, y = pick(wrong, chosen, apart)
    chosen.append((x, y))
    print(f'  ({x:3d}, {y:3d})  {str(ref.getpixel((x, y))):16s}' + ''.join(f'{diff(shots[k].getpixel((x, y)), ref.getpixel((x, y))):8d}' for k in WRONG))

SPEC = COURSE / 'shader-specs' / 'lesson39.spec'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--check', SPEC)
    RUNS.append(('check', 'validation layers not installed' in r.stdout + r.stderr))
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson39.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()):
    print(f'  {key:14s} {checks(body, key.replace(" ", "").replace("/", ""))}')
# each wrong model's colour at the three pixels, so that the page can say which way each is off
print('== each wrong model at the three pixels, in its channel furthest off (+ too bright)')
print('  pixel      ' + ''.join(f'{SHORT[k]:>8s}' for k in WRONG))
def signed(a, b):
    return max((p - q for p, q in zip(a, b)), key=abs)
for x, y in chosen:
    print(f'  ({x:3d}, {y:3d})' + ''.join(f'{signed(shots[k].getpixel((x, y)), ref.getpixel((x, y))):+8d}' for k in WRONG))

# the same lobe sums (F = 1) with other forms of G: Karis's k for environment light, a / 2, and Smith's exact term for
# GGX, G1 = 2 / (1 + sqrt(1 + a^2 tan^2)), each still one factor for the light and one for the eye
def G1_half(c, r):
    k = r * r / 2
    return c / (c * (1 - k) + k)
def G1_exact(c, r):
    a2 = (r * r) ** 2
    c = np.clip(c, 1e-9, 1)
    return 2 / (1 + np.sqrt(1 + a2 * (1 - c * c) / (c * c)))
def lobe_sum_G(r, deg, g1):
    tl = np.radians(deg)
    L = np.array([np.sin(tl), 0.0, np.cos(tl)])
    H = V + L
    H /= np.linalg.norm(H, axis=-1, keepdims=True)
    cH = np.clip(H[..., 2], 0, 1)
    cV = np.cos(T)
    cL = np.cos(tl)
    f = D(cH, r) * g1(cV, r) * g1(np.array(cL), r) / np.maximum(4 * cV * cL, 1e-3)
    return float((f * cV * dw).sum())
print('== the same sums, F = 1, G from: Karis\'s k = (r + 1)^2 / 8, k = a / 2, Smith\'s exact')
print('  roughness, G   ' + ''.join(f'{d:>8d}' for d in (0, 30, 60, 75, 85)) + '   (degrees)')
for r in (0.25, 0.4, 0.8):
    for label, g1 in (('Karis', G1), ('a / 2', G1_half), ('exact', G1_exact)):
        print(f'  {r:4.2f} {label:9s} ' + ''.join(f'{lobe_sum_G(r, d, g1):8.3f}' for d in (0, 30, 60, 75, 85)))
# light square on: a facet sends it back above the surface only if it faces within 45 degrees of N
print('== light square on: the facets\' projected area facing within 45 degrees of N (the rest send it below)')
print('  ' + '   '.join(f'roughness {r:4.2f}: {float((D(cosH, r) * cosH * dw)[T < np.pi / 4].sum()):.3f}' for r in (0.25, 0.4, 0.8)))
# the brightest pixel of "no G", and the two cosines there
cosimg, _ = render('''void main()
{
    vec3 N = normalize(v_normal);
    vec3 L = normalize(pc.u_light.xyz - v_world);
    vec3 V = normalize(pc.u_camera.xyz - v_world);
    out_color = vec4(max(dot(N, V), 0.0), max(dot(N, L), 0.0), 0.0, 1.0);
}
''', 'cosines')
ng = shots['no G']
bx, by = max(((x, y) for y in range(256) for x in range(256)), key=lambda p: sum(ng.getpixel(p)))
print(f'== "no G" at its brightest pixel, on the sphere\'s edge: ({bx}, {by})')
print(f'  {ng.getpixel((bx, by))}, the model {ref.getpixel((bx, by))}; cosV {cosimg.getpixel((bx, by))[0] / 255:.2f}, '
      f'cosL {cosimg.getpixel((bx, by))[1] / 255:.2f}')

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
print(f'    {len(RUNS) - renders} --check runs (a validation error adds a failing check; every total above is of 6)')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
