"""Lesson 34's measurements, each from a headless shadertool render of the cube, read back from its PNG.

The cube: shadertool's, x, y and z from -1 to 1, each face with its own uv from 0 to 1. At time 1.9635 the camera is at
(3.5 sin(0.785), 1.2, 3.5 cos(0.785)) = (2.47, 1.2, 2.47), looking at the origin: the front (+z) face on the left, the
side (+x) face on the right, and a thin strip of the top. height.png: 64 by 64, bricks of height 1 (255) in mortar of
height 0. The frame is Lesson 33's (frame.glsl), the colour Shade(h) and kScale are head.glsl's.
Pictures the page shows go to the course's lessons/images.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the answer's frame (frame.glsl), and imports the maintainer's tools.
    python3 measure34.py COURSE > make.out"""
import json, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
MAP = HERE / 'height.png'
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m34-'))
HEAD = (HERE / 'head.glsl').read_text()
FRAME = (HERE / 'frame.glsl').read_text()
TIME = '1.9635'
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, True if shadertool said it ran without the validation layer)

def st(*args, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    return r

def render(body, name, w=256, h=256):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + 'void main()\n{\n' + body + '}\n')
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', w, h, '--geometry', 'cube', '--texture', MAP, '--time', TIME,
           '--out', out)
    RUNS.append(('render', 'validation layers not installed' in r.stdout + r.stderr))
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out

def keep(src, name):
    IMAGES.mkdir(parents=True, exist_ok=True)
    (IMAGES / name).write_bytes(Path(src).read_bytes())

def vec(c):
    return tuple(round(v / 255 * 2 - 1, 2) + 0.0 for v in c)   # + 0.0 turns -0.0 into 0.0

# ---- the map
m = Image.open(MAP).convert('L')
row = [m.getpixel((c, 8)) for c in range(64)]
col = [m.getpixel((8, r)) for r in range(64)]
def runs(vals):
    out, start = [], 0
    for i in range(1, 65):
        if i == 64 or vals[i] != vals[start]:
            out.append((vals[start], start, i - 1)); start = i
    return out
print('== height.png: 64 x 64, values', sorted(set(m.getpixel((x, y)) for y in range(64) for x in range(64))))
NAME = {0: 'mortar', 255: 'brick'}
print('  row 8, by column: ' + ', '.join(f'{NAME[v]} {a}-{b}' for v, a, b in runs(row)[:4]) + ', ...')
print('  column 8, by row: ' + ', '.join(f'{NAME[v]} {a}-{b}' for v, a, b in runs(col)[:4]) + ', ...')

# ---- which face each pixel is on: N as a colour
faces, _ = render('    out_color = vec4(normalize(v_normal) * 0.5 + 0.5, 1.0);\n', 'faces')
FACE = {(128, 128, 255): 'front (+z)', (255, 128, 128): 'side (+x)', (128, 255, 128): 'top (+y)'}
counts = {}
for y in range(256):
    for x in range(256):
        counts[faces.getpixel((x, y))] = counts.get(faces.getpixel((x, y)), 0) + 1
print('== the cube at time', TIME + ': pixels on each face')
for c, name in FACE.items():
    print(f'  {name:11s} {counts.get(c, 0):6d}')
def on(face):
    c = next(k for k, v in FACE.items() if v.startswith(face))
    return [(x, y) for y in range(256) for x in range(256) if faces.getpixel((x, y)) == c]

# ---- the frame on each face, from derivatives, and V in tangent space at the face's middle pixel
vz, _ = render(FRAME + '    vec3 V = normalize(pc.u_camera.xyz - v_world);\n    out_color = vec4(vec3(dot(V, N)), 1.0);\n', 'vz')
print('== Vt.z = dot(V, N) on each face: smallest and largest (red / 255)')
for face in ('front', 'side', 'top'):
    vals = [vz.getpixel(p)[0] / 255 for p in on(face)]
    print(f'  {face:5s} {min(vals):.3f} to {max(vals):.3f}')
vzu, _ = render(FRAME + '    vec3 V = pc.u_camera.xyz - v_world;\n    out_color = vec4(vec3(dot(V, N)), 1.0);\n', 'vzu')
vals = [vzu.getpixel(p)[0] / 255 for p in on('top')]
print(f'  top, V not of length 1: {min(vals):.3f} to {max(vals):.3f}')
print('== the frame from derivatives on each face')
for vname, expr in (('T', 'T'), ('B', 'B'), ('N', 'N')):
    img, _ = render(FRAME + f'    out_color = vec4({expr} * 0.5 + 0.5, 1.0);\n', 'frame' + vname)
    for face in ('front', 'side', 'top'):
        dirs = {tuple(round(v, 1) + 0.0 for v in vec(img.getpixel(p))) for p in on(face)}
        print(f'  {vname} on the {face:5s}: {len(dirs)} direction{"" if len(dirs) == 1 else "s"} to 0.1, {sorted(dirs)}')
vt, _ = render(FRAME + '    vec3 V = normalize(pc.u_camera.xyz - v_world);\n'
                       '    out_color = vec4(vec3(dot(V, T), dot(V, B), dot(V, N)) * 0.5 + 0.5, 1.0);\n', 'vt')
print('== V in tangent space, Vt, at the middle pixel of each face')
for face in ('front', 'side', 'top'):
    px = on(face)
    mid = px[len(px) // 2]
    print(f'  Vt on the {face:5s} at pixel {mid}: {vec(vt.getpixel(mid))}')

# ---- the two ways round: three dot products (the transpose), and mat3(T, B, N) * V (Lesson 33's way, for a normal)
both = FRAME + '''    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 a = vec3(dot(V, T), dot(V, B), dot(V, N));
    vec3 b = mat3(T, B, N) * V;
    out_color = vec4(vec3(length(a - b)) * 0.5, 1.0);
'''
img, _ = render(both, 'ways')
print('== length(dot products - mat3(T, B, N) * V) on each face (0 where the two agree)')
for face in ('front', 'side', 'top'):
    vals = [img.getpixel(p)[0] / 255 * 2 for p in on(face)]
    print(f'  {face:5s} largest {max(vals):.2f}')

# ---- one step, and the march; and each wrong in one way
VT = FRAME + '''    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));
'''
def one(along='Vt.xy / max(Vt.z, 0.05) * kScale', sign='+'):
    return VT + f'''    vec2 along = {along};
    float h = texture(u_tex, v_uv).r;
    out_color = Shade(texture(u_tex, v_uv {sign} along * h).r);
'''
def march(steps, along='Vt.xy / max(Vt.z, 0.05) * kScale', sign='+', vt=None):
    return (vt or VT) + f'''    vec2 along = {along};
    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);
    float seen = 0.0;
    for (int i = 0; i <= {steps}; ++i) {{
        float height = 1.0 - float(i) / float({steps});
        seen = textureGrad(u_tex, v_uv {sign} along * height, gx, gy).r;
        if (seen >= height) break;
    }}
    out_color = Shade(seen);
'''
MAT3 = FRAME + '''    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 Vt = mat3(T, B, N) * V;
'''
WORLD = FRAME + '''    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 Vt = V;
'''
ref, path = render(march(512, along='Vt.xy / max(Vt.z, 0.001) * kScale'), 'march512')
keep(path, '34-march512.png')
# Lesson 33, Step 11's frame (no handedness), and a frame fixed to the front face's T and B, not from derivatives
nohand = march(32).replace('vec3 B = cross(N, T) * handedness;', 'vec3 B = cross(N, T);')
assert nohand != march(32)
fixed = march(32).replace('vec3 T = normalize(dpdu - N * dot(N, dpdu));', 'vec3 T = vec3(1.0, 0.0, 0.0);').replace(
    'vec3 B = cross(N, T) * handedness;', 'vec3 B = vec3(0.0, 1.0, 0.0);')
assert fixed.count('vec3(1.0, 0.0, 0.0)') == 1 and fixed.count('vec3(0.0, 1.0, 0.0)') == 1
SHOTS = [
    ('none', VT + '    out_color = Shade(texture(u_tex, v_uv).r);\n'),
    ('one step', one()),
    ('one, no clamp', one(along='Vt.xy / Vt.z * kScale')),
    ('4 steps', march(4)), ('8 steps', march(8)), ('16 steps', march(16)), ('32 steps', march(32)), ('64 steps', march(64)),
    ('32, sign -', march(32, sign='-')),
    ('32, mat3 * V', march(32, vt=MAT3)),
    ('32, no clamp', march(32, along='Vt.xy / Vt.z * kScale')),
    ('32, > not >=', march(32).replace('if (seen >= height) break;', 'if (seen > height) break;')),
    ('32, i < kSteps', march(32).replace('i <= 32;', 'i < 32;')),
    ('32, Vt = V', march(32, vt=WORLD)),
    ('32, V not unit', march(32).replace('vec3 V = normalize(pc.u_camera.xyz - v_world);', 'vec3 V = pc.u_camera.xyz - v_world;')),
    ('32, clamp 0.3', march(32, along='Vt.xy / max(Vt.z, 0.3) * kScale')),
    ('9 steps', march(9)), ('10 steps', march(10)),
    ('32, no handedness', nohand), ('32, front frame', fixed),
]
for k in ('32, i < kSteps', '32, V not unit'):
    assert dict(SHOTS)[k] != march(32), k
assert dict(SHOTS)['32, > not >='] != march(32)
print('== against the march of 512 steps: mean difference in red, and pixels off by over 40')
print('  ' + ' ' * 17 + ''.join(f'{f:>16s}' for f in ('front', 'side', 'top')))
shots = {}
for key, body in SHOTS:
    img, path = render(body, ''.join(ch for ch in key if ch.isalnum()))   # Windows file names take no < > *
    shots[key] = img
    KEEP = {'none': 'none', 'one step': 'one-step', '4 steps': 'march4', '32 steps': 'march32',
            '32, sign -': 'march32-sign', '32, mat3 * V': 'march32-mat3'}
    if key in KEEP:
        keep(path, f'34-{KEEP[key]}.png')
    cells = []
    for face in ('front', 'side', 'top'):
        d = [abs(img.getpixel(p)[0] - ref.getpixel(p)[0]) for p in on(face)]
        cells.append(f'{sum(d) / len(d):7.1f} {sum(1 for v in d if v > 40):6d}')
    print(f'  {key:17s}' + ''.join(f'{c:>16s}' for c in cells))

# ---- where to check: pixels in a flat patch of the reference (3 by 3 within 4), where 32 steps is within 3 of it, and
# the wrong shaders are far off; two per face, at least 24 pixels apart
# (For the number of steps, the pixel is on a brick's side instead, where the steps matter: there 16, 32 and 64 steps
# must all agree with the 512.)
def pick(face, wrong, n=1, lo=0, hi=255, avoid=(), steps=False):
    cand = []
    for (x, y) in on(face):
        r = ref.getpixel((x, y))[0]
        if not lo <= r <= hi:
            continue
        if steps:
            if any(abs(shots[k].getpixel((x, y))[0] - r) > 2 for k in ('16 steps', '64 steps')):
                continue
        elif any(abs(ref.getpixel((x + i, y + j))[0] - r) > 4 for i in (-1, 0, 1) for j in (-1, 0, 1)):
            continue
        if any(faces.getpixel((x + i, y + j)) != faces.getpixel((x, y)) for i in (-2, 0, 2) for j in (-2, 0, 2)):
            continue
        if abs(shots['32 steps'].getpixel((x, y))[0] - r) > 3:
            continue
        cand.append((min(abs(shots[k].getpixel((x, y))[0] - r) for k in wrong), x, y))
    cand.sort(reverse=True)
    chosen = []
    for score, x, y in cand:
        if all(abs(x - a) + abs(y - b) >= 24 for _, a, b in chosen + list(avoid)):
            chosen.append((score, x, y))
        if len(chosen) == n:
            break
    return chosen
print('== the pixels the checks read: the 512-step rgb; the red of 32 steps and of wrong ones')
cols = ('32 steps', 'none', 'one step', '32, sign -', '32, mat3 * V', '8 steps', '4 steps', '32, Vt = V')
SHORT = {'32 steps': '32', 'none': 'none', 'one step': 'one', '32, sign -': 'sign-', '32, mat3 * V': 'mat3',
         '8 steps': '8', '4 steps': '4', '32, Vt = V': 'Vt=V'}
print('  face   pixel       512 steps       ' + ''.join(f'{SHORT[k]:>6s}' for k in cols))
PIXELS = [('front', (119, 160)), ('front', (125, 205)), ('side', (163, 76)), ('side', (205, 99)), ('side', (206, 76))]
for face, (x, y) in PIXELS:
    print(f'  {face:5s}  ({x:3d}, {y:3d})  {str(ref.getpixel((x, y))):16s}' +
          ''.join(f'{shots[k].getpixel((x, y))[0]:6d}' for k in cols))
worst = max(abs(a - b) for _, (x, y) in PIXELS for a, b in zip(shots['32 steps'].getpixel((x, y)), ref.getpixel((x, y))))
print(f'  32 steps against 512 at these five, in red, green and blue: largest difference {worst}')
def wall(im):
    v = [sum(im.getpixel((x, y))) / 765 for y in range(78, 82) for x in range(134, 138)]
    return sum(v) / len(v)
print('  side   wall (134, 78) to (138, 82), mean brightness: 512 steps ' + f'{wall(ref):.3f}' +
      ''.join(f'  {SHORT[k]} {wall(shots[k]):.3f}' for k in cols))

# ---- the lesson's checks, run on the 32-step march and on shaders wrong in one way each
SPEC = COURSE / 'shader-specs' / 'lesson34.spec'
PLANE = COURSE / 'shader-specs' / 'lesson34-plane.spec'
NOMIPS = COURSE / 'shader-specs' / 'lesson34-nomips.spec'
def checks(body, name, spec=SPEC):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + 'void main()\n{\n' + body + '}\n')
    r = st('--file', f, '--check', spec)
    RUNS.append(('check', 'validation layers not installed' in r.stdout + r.stderr))
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
implicit = march(32).replace('textureGrad(u_tex, v_uv + along * height, gx, gy)', 'texture(u_tex, v_uv + along * height)')
assert implicit != march(32)
print('== lesson34.spec (the cube), lesson34-plane.spec and lesson34-nomips.spec on the 32-step march, and on shaders wrong')
inside = march(32).replace('    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);\n', '').replace(
    'seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;',
    'vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);\n        seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;')
assert inside != march(32)
S = dict(SHOTS)
for key, body in (('32 steps', march(32)), ('16 steps', march(16)), ('10 steps', march(10)), ('9 steps', march(9)),
                  ('4 steps', march(4)), ('no clamp', S['32, no clamp']), ('clamp 0.3', S['32, clamp 0.3']),
                  ('> not >=', S['32, > not >=']), ('i < kSteps', S['32, i < kSteps']), ('V not unit', S['32, V not unit']),
                  ('Vt = V', S['32, Vt = V']), ('sign -', S['32, sign -']), ('mat3 * V', S['32, mat3 * V']),
                  ('texture()', implicit), ('dFdx in loop', inside), ('one step', S['one step']), ('none', S['none']),
                  ('no handedness', nohand), ('front frame', fixed)):
    name = "".join(ch for ch in key if ch.isalnum())
    print(f'  {key:13s} cube {checks(body, name):15s} plane {checks(body, name, PLANE):15s} one level {checks(body, name, NOMIPS)}')

# ---- the outline: which pixels the cube covers, without relief and with the 512-step march
mask = lambda im: {(x, y) for y in range(256) for x in range(256) if im.getpixel((x, y)) != (0, 0, 0)}
print('== the pixels the cube covers: without relief', len(mask(shots['none'])), '; with the 512-step march',
      len(mask(ref)))
print('  the same pixels:', 'yes' if mask(shots['none']) == mask(ref) else 'no')

# ---- V not of length 1 against no clamp: the same march, if the clamp never acts on the unnormalised V
a, b = shots['32, V not unit'], shots['32, no clamp']
diff = [abs(a.getpixel((x, y))[0] - b.getpixel((x, y))[0]) for y in range(256) for x in range(256)]
print(f'== V not of length 1 against no clamp, 32 steps: {sum(1 for v in diff if v)} pixels differ in red,'
      f' by at most {max(diff)}')

# ---- i < kSteps against i <= kSteps, pixel by pixel; and the check on a brick's side, step count by step count
a, b = shots['32 steps'], shots['32, i < kSteps']
diff = [abs(a.getpixel((x, y))[0] - b.getpixel((x, y))[0]) for y in range(256) for x in range(256)]
print(f'== i < kSteps against i <= kSteps, 32 steps: {sum(1 for v in diff if v)} pixels differ in red, by at most {max(diff)}')
side = next(l for l in SPEC.read_text().split('\n\n') if l.startswith('region 134 78'))
one_check = WORK / 'side-only.spec'
one_check.write_text('lesson T34 one check\nrender size 256 256 time 1.9635 geometry cube texture ' + str(MAP) + '\n\n' + side + '\n')
def passes(body):
    f = WORK / 'sweep.frag'
    f.write_text(HEAD + 'void main()\n{\n' + body + '}\n')
    r = st('--file', f, '--check', one_check)
    RUNS.append(('check', 'validation layers not installed' in r.stdout + r.stderr))
    return '1 of 1 passing' in r.stdout
failing = [k for k in range(1, 65) if not passes(march(k))]
print("== the check on a brick's side wall, region (134, 78) to (138, 82), run on marches of 1 to 64 steps")
print('  fails at ' + ', '.join(str(k) for k in failing) + ' steps; passes at every other count')
means = [(k, wall(render(march(k), f'sweep{k}')[0])) for k in (9, 12, 13, 16, 18, 19, 24, 32, 64)]
print('  mean there, by count: ' + ', '.join(f'{k} {m:.3f}' for k, m in means) + f'; the 512-step march: {wall(ref):.3f}')

# which validation layer the runs above had (the library the loader loaded for one more --strict render, and its
# manifest), and whether shadertool loaded it in every one: it prints "validation layers not installed; continuing
# without" when it cannot
print('== the validation layer of the runs above')
(WORK / 'layer.frag').write_text(HEAD + 'void main()\n{\n' + VT + '    out_color = Shade(Vt.z);\n}\n')
st('--file', WORK / 'layer.frag', '--headless', '--strict', '--size', 2, 2, '--geometry', 'cube', '--texture', MAP,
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
print(f'    {len(RUNS) - renders} --check runs (a validation error adds a failing check; the totals above are of 10, 2 and 1)')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))

# the answer compiled as shadertool compiles it (glslangValidator -V), then disassembled (spirv-dis): the instructions
# lesson34.spec looks for; and the same with texture() in the loop, and with the fine derivatives
print('== the answer, shaders/step-12.frag, compiled (glslangValidator -V) and disassembled (spirv-dis): instructions')
ANSWER = (HERE.parent / 'shaders' / 'step-12.frag').read_text()
SAMPLE = 'textureGrad(u_tex, v_uv + along * height, gx, gy)'
assert ANSWER.count(SAMPLE) == 1
OPS = ('OpDPdx', 'OpDPdxFine', 'OpDPdxCoarse', 'OpImageSampleExplicitLod', 'OpImageSampleImplicitLod')
for key, src in (('the answer', ANSWER), ('texture() in the loop', ANSWER.replace(SAMPLE, 'texture(u_tex, v_uv + along * height)')),
                 ('fine derivatives', ANSWER.replace('dFdx(', 'dFdxFine(').replace('dFdy(', 'dFdyFine('))):
    f = WORK / 'dis.frag'
    f.write_text(src)
    subprocess.run(['glslangValidator', '-V', '-S', 'frag', str(f), '-o', str(WORK / 'dis.spv')], capture_output=True, check=True)
    dis = subprocess.run(['spirv-dis', str(WORK / 'dis.spv')], capture_output=True, text=True, check=True).stdout
    print(f'  {key:22s} ' + ', '.join(f'{op} {len(re.findall(r" " + op + r"( |$)", dis, re.M))}' for op in OPS))
print('  ' + subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
