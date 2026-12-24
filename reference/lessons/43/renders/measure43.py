"""Lesson 43's measurements: what a depth value can tell apart at each distance, standard and reversed, in a 32-bit
float depth buffer and in a 24-bit one, worked out with the arithmetic the GPU does (numpy's float32), and the picture
the lesson's shader draws, read back from shadertool's PNG.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the answer's lines (the bodies below), and imports the maintainer's tools.
    python3 measure43.py COURSE > make.out      (the pictures the page shows go to COURSE/lessons/images)

The projection: near 0.1, far 1000, Vulkan's depth range 0 to 1. Standard depth is f/(f-n) - f n/((f-n) d) for a
surface at distance d: 0 at the near plane, 1 at the far one. Reversed is computed as A + B/d with its own A and B:
1 at the near plane, 0 at the far one."""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV_VARS = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written

f32 = np.float32
N, F = f32(0.1), f32(1000.0)
A_STD, B_STD = F / (F - N), -(F * N) / (F - N)
A_REV, B_REV = -N / (F - N), (F * N) / (F - N)

def depth(a, b, d):
    """The lesson's order: B / d, then A + it, each rounded to float32. The GPU forms (A d + B) / d, the matrix
    then the divide by w; measured both ways, the steps agree (Lesson 43, Step 3)."""
    d = d.astype(np.float32)
    return (a + (b / d).astype(np.float32)).astype(np.float32)

def unorm24(x):
    return np.round(x.astype(np.float64) * (2 ** 24 - 1)).astype(np.int64)

print('== depth at each distance (near 0.1, far 1000)')
print('  distance      standard     reversed')
for d in (0.1, 1.0, 5.0, 10.0, 100.0, 500.0, 999.0):
    s = depth(A_STD, B_STD, np.array([d]))[0]; r = depth(A_REV, B_REV, np.array([d]))[0]
    print(f'  {d:8g}   {s:11.7f}  {r:11.7f}')

print('== what a depth buffer can tell apart near each distance: the average step between distances that get')
print('  different depth values, over every float32 distance from d to 1.01 d')
print('  distance   float32 standard   float32 reversed   24-bit standard   24-bit reversed')
for d in (1.0, 10.0, 100.0, 500.0, 900.0):
    ds = np.linspace(d, d * 1.01, 2_000_001).astype(np.float32)
    ds = np.unique(ds)                                   # the distances a float32 can hold in that range
    out = []
    for a, b in ((A_STD, B_STD), (A_REV, B_REV)):
        z = depth(a, b, ds)
        out.append((d * 0.01) / max(len(np.unique(z)) - 1, 1))
    for a, b in ((A_STD, B_STD), (A_REV, B_REV)):
        z = unorm24(depth(a, b, ds))
        out.append((d * 0.01) / max(len(np.unique(z)) - 1, 1))
    print(f'  {d:8g}   ' + '   '.join(f'{v:12.3e} m' for v in out))
print('== the same, float32, with the GPU\'s order: (A d + B) / d, the matrix then the divide by w')
print('  distance   float32 standard   float32 reversed')
for d in (1.0, 10.0, 100.0, 500.0, 900.0):
    ds = np.unique(np.linspace(d, d * 1.01, 2_000_001).astype(np.float32))
    out = []
    for a, b in ((A_STD, B_STD), (A_REV, B_REV)):
        z = ((a * ds).astype(np.float32) + b).astype(np.float32) / ds
        out.append((d * 0.01) / max(len(np.unique(z.astype(np.float32))) - 1, 1))
    print(f'  {d:8g}   ' + '   '.join(f'{v:12.3e} m' for v in out))

# ---- the lesson's picture, drawn by shadertool: two halves, standard (left) and reversed (right); across each half the
# distance d from kNear to kFar on a log axis, up the picture the separation eps from 1e-8 (bottom) to 0.1 (top);
# white where the depth of d and of d (1 + eps) differ, black where a depth buffer could not tell the two apart
COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m43-'))
HEAD = (HERE / 'head.glsl').read_text()
W, H = 512, 256
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, without the layer?, validation errors it reported, exit code)

def st(*args, kind, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result, recorded in RUNS."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV_VARS, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\)', LAST[0])
    RUNS.append((kind, 'validation layers not installed' in LAST[0], int(errs.group(1)) if errs else 0, r.returncode))
    return r

PRE = '''
void main()
{
    bool reversed = v_uv.x >= 0.5;
    float u = fract(v_uv.x * 2.0);                          // across the half: 0 at its left edge, 1 at its right
    float d = kNear * pow(kFar / kNear, u);                 // the distance, on a log axis
    float eps = pow(10.0, -8.0 + 7.0 * (1.0 - v_uv.y));     // the separation: 1e-8 at the bottom, 0.1 at the top
    precise float d2 = d * (1.0 + eps);
'''
RIGHT = PRE + '''    float a = reversed ? -kNear / (kFar - kNear) : kFar / (kFar - kNear);
    float b = reversed ? kFar * kNear / (kFar - kNear) : -kFar * kNear / (kFar - kNear);
    precise float z1 = a + b / d;
    precise float z2 = a + b / d2;
    out_color = vec4(vec3(z1 != z2 ? 1.0 : 0.0), 1.0);
}
'''
WRONG = {
    'reversed as 1 - standard': PRE + '''    float a = kFar / (kFar - kNear);
    float b = -kFar * kNear / (kFar - kNear);
    precise float z1 = a + b / d;
    precise float z2 = a + b / d2;
    if (reversed) { z1 = 1.0 - z1; z2 = 1.0 - z2; }
    out_color = vec4(vec3(z1 != z2 ? 1.0 : 0.0), 1.0);
}
''',
    'linear depth': PRE + '''    precise float z1 = (d - kNear) / (kFar - kNear);
    precise float z2 = (d2 - kNear) / (kFar - kNear);
    if (reversed) { z1 = 1.0 - z1; z2 = 1.0 - z2; }
    out_color = vec4(vec3(z1 != z2 ? 1.0 : 0.0), 1.0);
}
''',
    'standard both': RIGHT.replace('reversed ? -kNear / (kFar - kNear) : ', '').replace('reversed ? kFar * kNear / (kFar - kNear) : ', ''),
    'straight distance axis': RIGHT.replace('float d = kNear * pow(kFar / kNear, u);', 'float d = mix(kNear, kFar, u);'),
}
assert all(v != RIGHT for v in WRONG.values())
def render(body, name):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', W, H, '--out', out, kind='render --strict')
    if r.returncode: print(LAST[0]); sys.exit(1)
    return Image.open(out).convert('L'), out
ref, path = render(RIGHT, 'right')
IMAGES.mkdir(parents=True, exist_ok=True)
(IMAGES / '43-right.png').write_bytes(Path(path).read_bytes())
shots = {k: render(b, k.replace(' ', ''))[0] for k, b in WRONG.items()}
_, flip = render(WRONG['reversed as 1 - standard'], 'flip-page')
(IMAGES / '43-flip.png').write_bytes(Path(flip).read_bytes())

# the same picture from numpy's float32, the pixel centres, the same order of operations
def numpy_picture(reversed_half):
    xs = (np.arange(W // 2) + 0.5) / (W // 2)
    ys = (np.arange(H) + 0.5) / H
    U, Y = np.meshgrid(xs, ys)
    d = (N * np.power(F / N, U.astype(np.float32))).astype(np.float32)
    eps = np.power(f32(10.0), (-8.0 + 7.0 * (1.0 - Y)).astype(np.float32)).astype(np.float32)
    d2 = (d * (f32(1.0) + eps).astype(np.float32)).astype(np.float32)
    a, b = (A_REV, B_REV) if reversed_half else (A_STD, B_STD)
    return depth(a, b, d) != depth(a, b, d2)
gpu = np.asarray(ref) > 127
cpu = np.concatenate([numpy_picture(False), numpy_picture(True)], axis=1)
print('== the picture: white pixels per half, and where the GPU and numpy\'s float32 disagree')
for name, sl in (('standard (left)', slice(0, W // 2)), ('reversed (right)', slice(W // 2, W))):
    print(f'  {name:17s} white {int(gpu[:, sl].sum()):6d} of {H * W // 2};  pixels that differ from numpy: {int((gpu[:, sl] != cpu[:, sl]).sum())}')

# for each half, at five distances, the smallest separation told apart: over a band of 16 columns, the lowest row above
# which 99 per cent or more of every row is white
print('== the smallest separation told apart near five distances (16 columns; every row above 99% white)')
print('  distance      standard     reversed')
img = np.asarray(ref) > 127
for u in (0.1, 0.3, 0.5, 0.7, 0.9):
    x0 = int(u * (W // 2)) - 8
    out = []
    for off in (0, W // 2):
        frac = img[:, off + x0:off + x0 + 16].mean(axis=1)           # row 0 is the top
        good = frac >= 0.99
        k = 0
        while k < H and good[k]: k += 1                               # the first row from the top that is not
        out.append(10 ** (-8 + 7 * (1 - (k - 0.5) / H)))              # the separation at the boundary
    d = 0.1 * 10000 ** u
    print(f'  {d:9.3g}   {out[0]:10.2e}   {out[1]:10.2e}')

# ---- the pixels the checks read: where the right picture is the same over a 7 x 7 patch, and each wrong one is not it
def patch_value(img, x, y):
    a = np.asarray(img)[y - 3:y + 4, x - 3:x + 4] > 127
    return bool(a[0, 0]) if (a == a[0, 0]).all() else None
print('== the pixels the checks read: the right picture (white = told apart), and each wrong model there')
print('  pixel        right     ' + '  '.join(f'{k:>24s}' for k in WRONG))
CHECKS = [(244, 216), (456, 180), (40, 60), (40, 180)]
for x, y in CHECKS:
    r = patch_value(ref, x, y)
    cols = []
    for k, img in shots.items():
        v = patch_value(img, x, y)
        cols.append('mixed' if v is None else ('white' if v else 'black'))
    print(f'  ({x:3d}, {y:3d})   {"mixed" if r is None else ("white" if r else "black"):6s}   ' + '  '.join(f'{c:>24s}' for c in cols))

def region_mean(img):           # the spec's region 160 120 256 227: the right part of the left half, rows 120 to 226
    return float(np.asarray(img)[120:227, 160:256].mean() / 255)
print('== the region the checks read, x 160 to 255 and y 120 to 226: its mean brightness')
print('  right ' + f'{region_mean(ref):.4f}' + ''.join(f'   {k} {region_mean(img):.4f}' for k, img in shots.items()))
SPEC = COURSE / 'shader-specs' / 'lesson43.spec'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    st('--file', f, '--check', SPEC, kind='check')
    return next(l for l in LAST[0].splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson43.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()):
    print(f'  {key:26s} {checks(body, key.replace(" ", "").replace("-", ""))}')
print('== the distance and the separation at the check pixels (pixel centres)')
for x, y in CHECKS:
    u = ((x % (W // 2)) + 0.5) / (W // 2)
    print(f'  ({x:3d}, {y:3d})  {"reversed" if x >= W // 2 else "standard"}: d = {0.1 * 10000 ** u:7.1f} m, eps = {10 ** (-8 + 7 * (1 - (y + 0.5) / H)):.1e}')

# ---- the runs above, and the GPU they ran on: which validation layer (the library the loader loaded for one more
# --strict render, and its manifest), and whether shadertool loaded it in every run: it prints "validation layers not
# installed; continuing without" when it cannot
print('== the validation layer of the runs above')
r = st('--file', WORK / 'right.frag', '--headless', '--strict', '--size', 2, 2, '--out', WORK / 'layer.png',
       kind='render --strict', extra={'VK_LOADER_DEBUG': 'layer'})
assert r.returncode == 0, LAST[0]
lib = next((l.split('Loading layer library ')[1].strip() for l in LAST[0].splitlines()
            if 'Loading layer library' in l and 'khronos_validation' in l), None)
if lib:
    man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
    if sys.platform != 'win32': man = Path('/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json')   # Linux's loader gives the library's name alone
    layer = json.loads(man.read_text())['layer']
    where = "the Vulkan SDK's" if 'VulkanSDK' in man.parts else 'not the SDK\'s'
    print(f"  {layer['name']} {layer['api_version']}, {man.name} ({where})")
else:
    print('  the loader loaded no validation layer')
for kind in sorted({k for k, *_ in RUNS}):
    rs = [r for r in RUNS if r[0] == kind]
    print(f'  {kind}: {len(rs)} runs, {sum(r[1] for r in rs)} without the layer, {sum(r[2] for r in rs)} validation errors,'
          f' {sum(r[3] != 0 for r in rs)} with a non-zero exit')
st('--info', kind='info')
print('== the GPU (shadertool --info)')
for key in ('device ', 'api version'):
    print('  ' + next((l.strip() for l in LAST[0].splitlines() if l.strip().startswith(key)), f'{key.strip()}: not printed'))
