"""Lesson 40's measurements: the light arriving from the environment, worked out by numerical integration over the
sphere of directions as in Lessons 35, 38 and 39, the same sum taken with a few directions as the shader takes it, and
the sphere drawn with each model by shadertool, read back from its PNG.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the answer's lines (head.glsl and the bodies below), and imports the maintainer's tools.
    python3 measure40.py COURSE > make.out      (pictures the page shows go to COURSE/lessons/images)

The environment: shader-specs/env_*.png, six faces of one flat colour each, read as numbers 0 to 1 and times
kEnvironment (head.glsl). The sphere: shadertool's at time 0, the camera at (0, 1.2, 3.5). The constants are
head.glsl's. The frame times quote a clock: run this script alone on the machine."""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV_VARS = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
SPECS = COURSE / 'shader-specs'
WORK = Path(tempfile.mkdtemp(prefix='m40-'))
HEAD = (HERE / 'head.glsl').read_text()
FACES = ['px', 'nx', 'py', 'ny', 'pz', 'nz']
CUBE = ','.join(str(SPECS / f'env_{f}.png') for f in FACES)
ALBEDO = np.array([0.5, 0.28, 0.22])
ENV = 2.0   # kEnvironment
assert 'const float kEnvironment = 2.0;' in HEAD
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, without the layer?, validation errors it reported)

def st(*args, kind, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result, recorded in RUNS."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV_VARS, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\) were reported', LAST[0])
    RUNS.append((kind, 'validation layers not installed' in LAST[0], int(errs.group(1)) if errs else 0))
    return r

# ---- the faces
col = {}
for f in FACES:
    a = np.asarray(Image.open(SPECS / f'env_{f}.png').convert('RGB')).reshape(-1, 3)
    assert (a == a[0]).all(), f'env_{f}.png is not one flat colour'
    col[f] = a[0] / 255.0
NAME = {'px': '+X, the right', 'nx': '-X, the left', 'py': '+Y, above', 'ny': '-Y, below', 'pz': '+Z, behind you',
        'nz': '-Z, in front'}
print('== the environment: each face one colour (rgb / 255)')
for f in FACES:
    print(f'  {NAME[f]:16s} ({col[f][0]:.3f}, {col[f][1]:.3f}, {col[f][2]:.3f})')

def lookup(d):
    """The face a direction points at, as a cube map chooses it: its largest component."""
    ax = np.abs(d)
    k = ax.argmax(-1)
    s = np.take_along_axis(d, k[..., None], -1)[..., 0] >= 0
    out = np.zeros(d.shape)
    for i, (p, n) in enumerate((('px', 'nx'), ('py', 'ny'), ('pz', 'nz'))):
        out[(k == i) & s] = col[p]
        out[(k == i) & ~s] = col[n]
    return out

# every direction: the sphere cut into 1000 rings by 2000 slices, each cell weighted by its solid angle
n = 1000
th = (np.arange(n) + 0.5) / n * np.pi
ph = (np.arange(2 * n) + 0.5) / (2 * n) * 2 * np.pi
T, P = np.meshgrid(th, ph, indexing='ij')
W = np.stack([np.sin(T) * np.cos(P), np.cos(T), np.sin(T) * np.sin(P)], -1)
dw = (np.pi / n) * (2 * np.pi / (2 * n)) * np.sin(T)
LW = lookup(W)

def exact(N):
    """What arrives at a surface facing N, divided by pi: the cosine-weighted average of the environment."""
    N = np.asarray(N, float) / np.linalg.norm(N)
    c = np.clip(W @ N, 0, None)
    return (LW * (c * dw)[..., None]).sum((0, 1)) / np.pi

def frame(N):
    up = np.array([0.0, 1.0, 0.0]) if abs(N[1]) < 0.999 else np.array([1.0, 0.0, 0.0])
    t = np.cross(up, N); t /= np.linalg.norm(t)
    return t, np.cross(N, t)

def gathered(N, k):
    """The shader's sum: k by k directions, uniform on a disc and lifted onto the hemisphere round N, averaged."""
    N = np.asarray(N, float) / np.linalg.norm(N)
    t, b = frame(N)
    u = (np.arange(k) + 0.5) / k
    U, Ph = np.meshgrid(u, 2 * np.pi * u, indexing='ij')
    r = np.sqrt(U)
    d = t * (r * np.cos(Ph))[..., None] + b * (r * np.sin(Ph))[..., None] + N * np.sqrt(1 - U)[..., None]
    return lookup(d).mean((0, 1))

assert abs(float((np.clip(W @ np.array([0, 1.0, 0]), 0, None) * dw).sum()) - np.pi) < 1e-4   # the cosine sums to pi

TESTN = [('+X', (1, 0, 0)), ('-X', (-1, 0, 0)), ('+Y', (0, 1, 0)), ('-Y', (0, -1, 0)), ('+Z', (0, 0, 1)),
         ('up, and right', (0.8, 1, 0)), ('down, to you', (0, -1, 0.8))]   # no ties: one component the largest
def lv(c):
    return '(' + ', '.join(f'{v:.3f}' for v in c) + ')'
print('== a surface facing N: the face N points at, and what arrives over the hemisphere / pi')
print('  N               the face along N           the hemisphere, cosine-weighted')
for name, N in TESTN:
    print(f'  {name:14s}  {lv(lookup(np.asarray(N, float) / np.linalg.norm(N))):24s}   {lv(exact(N))}')
print('== the same sum with k x k directions, as the shader takes it: the largest error')
print('  levels of the diffuse, albedo x kEnvironment x average x 255, at the 7 normals above')
for k in (1, 2, 4, 8, 16, 32):
    worst = max(float(np.abs(ALBEDO * ENV * (gathered(N, k) - exact(N)) * 255).max()) for _, N in TESTN)
    print(f'  {k:2d} x {k:<2d} = {k * k:3d} directions: {worst:5.1f}')

# ---- the sphere drawn with each model
def render(body, name, size='256'):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', size, size, '--geometry', 'sphere', '--cubemap', CUBE,
           '--out', out, kind='render')
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out

def keep(src, name):
    IMAGES.mkdir(parents=True, exist_ok=True)
    (IMAGES / name).write_bytes(Path(src).read_bytes())

PRE = '''void main()
{
    vec3 N = normalize(v_normal);
    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 R = reflect(-V, N);
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);
'''
GATHER = '''    vec3 T = normalize(cross(abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), N));
    vec3 B = cross(N, T);
    vec3 sum = vec3(0.0);
    for (int i = 0; i < kRings; ++i)
    {
        for (int j = 0; j < kRings; ++j)
        {
            float u   = (float(i) + 0.5) / float(kRings);
            float phi = 2.0 * kPi * (float(j) + 0.5) / float(kRings);
            float r   = sqrt(u);
            vec3 d = T * (r * cos(phi)) + B * (r * sin(phi)) + N * sqrt(1.0 - u);
            sum += textureLod(u_env, d, 0.0).rgb;
        }
    }
    vec3 arriving = sum / float(kRings * kRings);
'''
END = '''    vec3 f = (1.0 - F) * kAlbedo * arriving + F * texture(u_env, R).rgb;
    out_color = vec4(f * kEnvironment, 1.0);
}
'''
RIGHT = PRE + GATHER + END
SHORT_N = PRE + '    vec3 arriving = texture(u_env, N).rgb;\n' + END
WRONG = {
    'the face along N': SHORT_N,
    'N for both': SHORT_N.replace('texture(u_env, R).rgb', 'texture(u_env, N).rgb'),
    'R for the diffuse': PRE + '    vec3 arriving = texture(u_env, R).rgb;\n' + END,
    'not cosine-weighted': RIGHT.replace('float r   = sqrt(u);', 'float r   = sqrt(1.0 - (1.0 - u) * (1.0 - u));')
                                .replace('N * sqrt(1.0 - u)', 'N * (1.0 - u)'),
    'no 1 - F': RIGHT.replace('(1.0 - F) * kAlbedo', 'kAlbedo'),
    'F0 only': RIGHT.replace('+ F * texture(u_env, R)', '+ kF0 * texture(u_env, R)'),
    'one colour': PRE + '''    vec3 arriving = vec3(0.0);
    for (int i = 0; i < 6; ++i)
        arriving += textureLod(u_env, vec3(i == 0 ? 1.0 : i == 1 ? -1.0 : 0.0, i == 2 ? 1.0 : i == 3 ? -1.0 : 0.0, i == 4 ? 1.0 : i == 5 ? -1.0 : 0.0), 0.0).rgb / 6.0;
''' + END,
}
assert all(v != RIGHT for v in WRONG.values())
ref, _ = render(RIGHT, 'right')
shots = {k: render(b, k.replace(' ', '').replace('-', ''))[0] for k, b in WRONG.items()}
for key, body in (('right', RIGHT), ('face-along-n', SHORT_N)):
    _, path = render(body, f'page-{key}', size='368')
    keep(path, f'40-{key}.png')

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
SHORT = {'the face along N': 'face N', 'N for both': 'N both', 'R for the diffuse': 'R diff', 'not cosine-weighted': 'no cos',
         'no 1 - F': 'no 1-F', 'F0 only': 'F0', 'one colour': 'one col'}
print('== the pixels the checks read: the right rgb, each wrong model\'s largest difference')
print('  pixel        right rgb        ' + ''.join(f'{SHORT[k]:>8s}' for k in WRONG))
chosen = []
for wrong in (tuple(WRONG), ('N for both', 'F0 only', 'no 1 - F'), ('R for the diffuse', 'one colour', 'the face along N')):
    score, x, y = pick(wrong, chosen, apart=40)
    chosen.append((x, y))
    print(f'  ({x:3d}, {y:3d})  {str(ref.getpixel((x, y))):16s}' + ''.join(f'{diff(shots[k].getpixel((x, y)), ref.getpixel((x, y))):8d}' for k in WRONG))
print('== each wrong model at the three pixels, in its channel furthest off (+ too bright)')
print('  pixel      ' + ''.join(f'{SHORT[k]:>8s}' for k in WRONG))
def signed(a, b):
    return max((p - q for p, q in zip(a, b)), key=abs)
for x, y in chosen:
    print(f'  ({x:3d}, {y:3d})' + ''.join(f'{signed(shots[k].getpixel((x, y)), ref.getpixel((x, y))):+8d}' for k in WRONG))

# 256 directions against 1024, over the whole sphere, on the GPU
fine, _ = render(RIGHT.replace('kRings', '32'), 'fine')
print('== 16 x 16 against 32 x 32 directions, on the GPU, whole sphere: largest difference '
      f'{max(diff(fine.getpixel((x, y)), ref.getpixel((x, y))) for y in range(256) for x in range(256))}')

SPEC = SPECS / 'lesson40.spec'
assert SPEC.read_text().startswith('# Lesson 40 — Image-based lighting, second edition'), 'not the spec these runs were made for'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--check', SPEC, kind='check')
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson40.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()):
    print(f'  {key:20s} {checks(body, key.replace(" ", "").replace("-", ""))}')
# F, N and R at the three pixels: each drawn as a colour (N and R as 0.5 + 0.5 * direction) and read back
fimg, _ = render(PRE + '    out_color = vec4(vec3(F), 1.0);\n}\n', 'F')
nimg, _ = render(PRE + '    out_color = vec4(0.5 + 0.5 * N, 1.0);\n}\n', 'N')
rimg, _ = render(PRE + '    out_color = vec4(0.5 + 0.5 * R, 1.0);\n}\n', 'R')
def back(c):
    return '(' + ', '.join(f'{v / 255 * 2 - 1:+.2f}' for v in c) + ')'
print('== at the three pixels: F, the normal N and R (x right, y up, z towards you), each read back in 8 bits')
for x, y in chosen:
    print(f'  ({x:3d}, {y:3d})  F {fimg.getpixel((x, y))[0] / 255:.2f}   N {back(nimg.getpixel((x, y)))}   R {back(rimg.getpixel((x, y)))}')

# what the 256 lookups cost: shadertool --bench, 20 frames of each, the median of frames 2 to 20; five runs of each,
# alternating, so that both see the machine in the same state
def bench(body, name):
    f = WORK / f'{name}-bench.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--headless', '--size', '256', '256', '--geometry', 'sphere', '--cubemap', CUBE,
           '--frames', '20', '--bench', '--out', WORK / f'{name}-bench.png', kind='bench')
    assert r.returncode == 0, r.stdout + r.stderr
    line = next(l for l in (r.stdout + r.stderr).splitlines() if 'median' in l)
    return float(line.split('median')[1].split('ms')[0])
one, many = [], []
for _ in range(5):
    one.append(bench(SHORT_N, 'one'))
    many.append(bench(RIGHT, 'many'))
print('== a frame of 256 by 256, the median of frames 2 to 20 (shadertool --bench), five runs of each, in ms')
print('  1 lookup along N:  ' + ', '.join(f'{v:.2f}' for v in one))
print('  256 round N:       ' + ', '.join(f'{v:.2f}' for v in many))
print(f'  256 round N against 1 along N, run by run: {min(m / o for m, o in zip(many, one)):.1f} to '
      f'{max(m / o for m, o in zip(many, one)):.1f} times as long')
# the white furnace test of Lesson 39: a white sphere (albedo 1) inside white surroundings, at half brightness so that
# nothing clips; a model that loses and makes nothing draws every pixel of the sphere at 255 / 2
white = WORK / 'white.png'
Image.new('RGB', (64, 64), (255, 255, 255)).save(white)
def furnace(body, name):
    head = HEAD.replace('const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);', 'const vec3  kAlbedo    = vec3(1.0);') \
               .replace('const float kEnvironment = 2.0;', 'const float kEnvironment = 0.5;')
    assert head != HEAD
    f = WORK / f'{name}-furnace.frag'
    f.write_text(head + body)
    out = WORK / f'{name}-furnace.png'
    r = st('--file', f, '--headless', '--strict', '--size', '256', '256', '--geometry', 'sphere',
           '--cubemap', ','.join([str(white)] * 6), '--out', out, kind='render')
    assert r.returncode == 0, r.stdout + r.stderr
    im = Image.open(out).convert('RGB')
    vals = [v for y in range(256) for x in range(256) for v in im.getpixel((x, y)) if im.getpixel((x, y)) != (0, 0, 0)]
    return min(vals), max(vals)
print('== white furnace: albedo 1, faces white, kEnvironment 0.5: darkest and brightest channel')
for label, body in (('the lesson\'s model', RIGHT), ('no 1 - F', WRONG['no 1 - F'])):
    lo, hi = furnace(body, label.replace(' ', '').replace('\'', ''))
    print(f'  {label:20s} {lo} to {hi}   (127.5 is all that arrives)')

# which validation layer the runs above had (the library the loader loaded for one more --strict render, and its
# manifest), and whether shadertool loaded it in every one: it prints "validation layers not installed; continuing
# without" when it cannot
print('== the validation layer of the runs above')
assert st('--file', WORK / 'right.frag', '--headless', '--strict', '--size', 2, 2, '--geometry', 'sphere', '--cubemap',
          CUBE, '--out', WORK / 'layer.png', kind='render', extra={'VK_LOADER_DEBUG': 'layer'}).returncode == 0, LAST[0]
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
count = {k: sum(1 for r in RUNS if r[0] == k) for k in ('render', 'check', 'bench')}
print(f'  shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(r[1] for r in RUNS)}')
print(f'    {count["render"]} renders with --strict (exit non-zero on any validation error), all exit 0')
print(f'    {count["check"]} --check runs (a validation error adds a failing check; every total above is of 5)')
print(f'    {count["bench"]} --bench runs, all exit 0; validation errors reported: '
      f'{sum(r[2] for r in RUNS if r[0] == "bench")}')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info', kind='info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
