"""Lesson 33's measurements, each from a headless shadertool render of the plane, read back from its PNG.

The plane: y = 0, x and z from -1 to 1, normal (0, 1, 0), uv = ((x + 1) / 2, (z + 1) / 2). The camera at time 0:
(0, 1.2, 3.5), looking at the origin. The light: (3, 4, 2), shadertool's default. normalmap.png: 64 by 64, a round
bump in the middle, flat (128, 128, 255) round it. Pictures the page shows go to the course's lessons/images.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the answer's frame (tbn.glsl), and imports the maintainer's tools.
    python3 measure33.py COURSE > make.out"""
import json, math, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no learner progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
MAP = HERE / 'normalmap.png'
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m33-'))
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, True if shadertool said it ran without the validation layer)

def st(*args, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    return r
HEAD = """#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec3 v_world;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
""" + (HERE / 'light.glsl').read_text()

def render(body, name, *opts, w=256, h=256, geometry='plane'):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', w, h, '--geometry', geometry, '--texture', MAP, *opts,
           '--out', out)
    RUNS.append(('render', 'validation layers not installed' in r.stdout + r.stderr))
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out

def keep(src, name):
    IMAGES.mkdir(parents=True, exist_ok=True)
    (IMAGES / name).write_bytes(Path(src).read_bytes())

def decode(c):
    return tuple(round(v / 255 * 2 - 1, 3) for v in c)

# ---- the map itself
m = Image.open(MAP).convert('RGB')
print('== normalmap.png: 64 x 64; each texel decoded as rgb / 255 * 2 - 1')
print('  along the middle row (row 32), every 8th column:')
for x in range(0, 64, 8):
    print(f'    column {x:2d}: rgb {m.getpixel((x, 32))} -> {decode(m.getpixel((x, 32)))}')
print('  down the middle column (column 32), every 8th row:')
for y in range(0, 64, 8):
    print(f'    row {y:2d}: rgb {m.getpixel((32, y))} -> {decode(m.getpixel((32, y)))}')
flat = sum(1 for y in range(64) for x in range(64) if m.getpixel((x, y)) == (128, 128, 255))
print(f'  texels exactly (128, 128, 255), flat: {flat} of 4096')

# ---- which way v runs in the image: texture() at two coordinates, against the texels of the file
print('== texture() at two texel centres, against the file')
for row in (16, 48):
    u, v = 32.5 / 64, (row + 0.5) / 64
    im, _ = render(f'void main() {{ out_color = texture(u_tex, vec2({u}, {v})); }}', f'at{row}', w=8, h=8)
    print(f'  uv ({u:.4f}, {v:.4f}): rgb {im.getpixel((4, 4))};  file, column 32, row {row}: {m.getpixel((32, row))}')

# ---- where on the screen the points of interest are: uv encoded as colour, read back
im, _ = render('void main() { out_color = vec4(v_uv, 0.0, 1.0); }', 'uv')
def find(u, v):
    best, at = 9.0, None
    for y in range(256):
        for x in range(256):
            r, g, b = im.getpixel((x, y))
            if b != 0: continue
            d = abs(r / 255 - u) + abs(g / 255 - v)
            if d < best: best, at = d, (x, y)
    return at
POINTS = [('left of the bump', 0.30, 0.5), ('right of the bump', 0.70, 0.5), ('far side of the bump', 0.5, 0.30),
          ('near side of the bump', 0.5, 0.70), ('outside the bump', 0.92, 0.5)]
where = {name: find(u, v) for name, u, v in POINTS}
print('== the plane, 256 x 256: the pixel each point of the map lands on (uv drawn as colour)')
for name, u, v in POINTS:
    print(f'  {name:22s} uv ({u:.2f}, {v:.2f}): pixel {where[name]}')

# ---- four ways of lighting the plane; the brightness (red channel) at each point
SHADERS = {
    'flat': 'vec3 n = normalize(v_normal);',
    'raw': 'vec3 n = normalize(texture(u_tex, v_uv).xyz * 2.0 - 1.0);   // the map read as if it were world space',
    'tbn': (HERE / 'tbn.glsl').read_text(),
    'cross': (HERE / 'tbn.glsl').read_text().replace('vec3 B = cross(N, T) * handedness;', 'vec3 B = cross(N, T);'),
}
assert SHADERS['cross'] != SHADERS['tbn']
print('== the plane lit four ways: the red of each pixel')
print('  flat: the plane\'s own normal; raw: the map\'s normal used as a world direction;')
print('  tbn: turned by T, B, N from derivatives, B with its sign; cross: B = cross(N, T)')
header = '  ' + ' ' * 22 + ''.join(f'{k:>8s}' for k in SHADERS)
print(header)
results = {}
for key, body in SHADERS.items():
    img, path = render('void main() {\n' + body + '\n    out_color = Light(n);\n}\n', key)
    results[key] = img
    keep(path, f'33-{key}.png')
for name, _, _ in POINTS:
    print(f'  {name:22s}' + ''.join(f'{results[k].getpixel(where[name])[0]:8d}' for k in SHADERS))

# ---- the frame from derivatives, against the plane's own: T should be +x, B +z
body = (HERE / 'tbn.glsl').read_text() + '\n    out_color = vec4(T * 0.5 + 0.5, 1.0);\n'
img, _ = render('void main() {\n' + body + '}\n', 'T')
body = (HERE / 'tbn.glsl').read_text() + '\n    out_color = vec4(B * 0.5 + 0.5, 1.0);\n'
img2, _ = render('void main() {\n' + body + '}\n', 'B')
bg = img.getpixel((2, 2))
ts = {img.getpixel((x, y)) for y in range(256) for x in range(256) if img.getpixel((x, y)) != bg}
bs = {img2.getpixel((x, y)) for y in range(256) for x in range(256) if img2.getpixel((x, y)) != img2.getpixel((2, 2))}
print('== T and B from derivatives, drawn as colour (rgb = xyz * 0.5 + 0.5) over the plane')
for name, found in (('T', ts), ('B', bs)):
    print(f'  {name}: {len(found)} colour{"" if len(found) == 1 else "s"} over the whole plane: {sorted(found)[:4]}')

# ---- mirrored texture coordinates: u' = 1 - u runs the other way along x. The frame from derivatives, with the
# division by det kept (its sign), and with it left out, as a formula that only normalizes would.
mirror = (HERE / 'tbn.glsl').read_text().replace('v_uv', 'uvm')
nodet = mirror.replace('vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;', 'vec3 dpdu = dpdx * duvdy.y - dpdy * duvdx.y;')
nodet = nodet.replace('vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;', 'vec3 dpdv = dpdy * duvdx.x - dpdx * duvdy.x;')
assert nodet != mirror
pre = '    vec2 uvm = vec2(1.0 - v_uv.x, v_uv.y);   // mirrored across\n'
mm = {}
for key, body in (('mirror', mirror), ('mirror-nodet', nodet)):
    img, path = render('void main() {\n' + pre + body + '\n    out_color = Light(n);\n}\n', key)
    mm[key] = img
    keep(path, f'33-{key}.png')
print("== mirrored uv (u' = 1 - u): the red at the same points")
print('  ' + ' ' * 22 + f'{"tbn":>8s}{"mirror":>8s}{"no det":>8s}')
for name, _, _ in POINTS:
    print(f'  {name:22s}{results["tbn"].getpixel(where[name])[0]:8d}{mm["mirror"].getpixel(where[name])[0]:8d}{mm["mirror-nodet"].getpixel(where[name])[0]:8d}')

# ---- a seam on the sphere: u runs 0 to 1 round it, and its two ends meet at theta = 0 (the +x side), where
# make_sphere puts two vertices at each position, one with u = 0 and one with u = 1. Near t = 3.93 the camera, at
# (3.5 sin(0.4 t), 1.2, 3.5 cos(0.4 t)), faces that side. Along row 128: u, and T from derivatives as colour.
row = 128
t = 0.5 * math.pi / 0.4
uvimg, _ = render('void main() { out_color = vec4(v_uv, 0.0, 1.0); }', 'seamUV', '--time', f'{t:.4f}', geometry='sphere')
body = (HERE / 'tbn.glsl').read_text() + '\n    out_color = vec4(T * 0.5 + 0.5, 1.0);\n'
img, path = render('void main() {\n' + body + '}\n', 'seamT', '--time', f'{t:.4f}', geometry='sphere')
keep(path, '33-sphere-seam-T.png')
c = next(x for x in range(1, 256) if abs(uvimg.getpixel((x - 1, row))[0] - uvimg.getpixel((x, row))[0]) > 128) - 1
print(f'== the sphere at time {t:.3f}, facing its seam: on row {row}, u jumps at columns {c}, {c + 1}')
print('   column, u (red of uv * 255), T as rgb (xyz * 0.5 + 0.5)')
for x in range(c - 3, c + 5):
    print(f'    {x:3d}  u {uvimg.getpixel((x, row))[0]:3d}  T {img.getpixel((x, row))}')

# ---- the lesson's checks, run on the final shader and on four that are wrong in one way each
SPEC = COURSE / 'shader-specs' / 'lesson33.spec'
def checks(body, name, spec=SPEC):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + 'void main() {\n' + body + '\n    out_color = Light(n);\n}\n')
    r = st('--file', f, '--check', spec)
    RUNS.append(('check', 'validation layers not installed' in r.stdout + r.stderr))
    line = next(l for l in r.stdout.splitlines() if 'passing' in l)
    return line.strip().split('.')[0]
tbn = (HERE / 'tbn.glsl').read_text()
WRONG = {
    'no det': nodet.replace('uvm', 'v_uv'),
    'assumed': tbn.replace('vec3 B = cross(N, T) * handedness;', 'vec3 B = cross(T, N);'),
    'tn.y flip': SHADERS['cross'].replace('vec3 n = normalize(', 'tn.y = -tn.y;\n    vec3 n = normalize('),
    'no GS': tbn.replace('vec3 T = normalize(dpdu - N * dot(N, dpdu));', 'vec3 T = normalize(dpdu);'),
    'cross': SHADERS['cross'],
}
for k, v in WRONG.items():
    assert v != tbn, k
print('== lesson33.spec on the final shader, and on shaders wrong in one way each')
print('  no det: dP/du, dP/dv not divided by det;  assumed: B = cross(T, N), a sign assumed;')
print('  tn.y flip: B = cross(N, T) and the map\'s y negated;  no GS: T = normalize(dP/du);')
print('  cross: B = cross(N, T)')
for key, body in [('tbn', tbn)] + list(WRONG.items()) + [('flat', SHADERS['flat']), ('raw', SHADERS['raw'])]:
    print(f'  {key:10s} {checks(body, key.replace(" ", "").replace(".", ""))}')

# ---- the sphere: which way its coordinates turn on the screen, and the frame's sign, against the plane's
sign = tbn + '\n    out_color = vec4(det < 0.0 ? 1.0 : 0.0, handedness > 0.0 ? 1.0 : 0.0, 1.0, 1.0);\n'
print('== the sign of det and the handedness at every pixel the object covers, at time 0')
for geo in ('plane', 'sphere'):
    img, _ = render('void main() {\n' + sign + '}\n', f'sign-{geo}', geometry=geo)
    px = [img.getpixel((x, y)) for y in range(256) for x in range(256) if img.getpixel((x, y))[2] > 128]
    neg = sum(1 for p in px if p[0] > 128); plus = sum(1 for p in px if p[1] > 128)
    print(f'  {geo:7s} {len(px):5d} pixels: det < 0 at {neg}, handedness +1 at {plus}')

# ---- the sphere lit with the map: the final frame, and the wrong ones, counted where they differ from it by more than 6
print('== the sphere at time 0, with normalmap.png: pixels off the final frame by over 6')
ref, path = render('void main() {\n' + tbn + '\n    out_color = Light(n);\n}\n', 'sphere-tbn', geometry='sphere')
keep(path, '33-sphere-tbn.png')
for key in ('no det', 'assumed', 'tn.y flip', 'no GS', 'cross'):
    img, path = render('void main() {\n' + WRONG[key] + '\n    out_color = Light(n);\n}\n', 'sphere-' + key.replace(' ', '').replace('.', ''), geometry='sphere')
    diff = [max(abs(a - b) for a, b in zip(img.getpixel((x, y)), ref.getpixel((x, y)))) for y in range(256) for x in range(256)]
    print(f'  {key:10s} {sum(1 for d in diff if d > 6):5d} pixels, by at most {max(diff)}')
    if key in ('no det', 'assumed'):
        keep(path, f'33-sphere-{key.replace(" ", "")}.png')

# ---- Gram-Schmidt on Lesson 09's low-poly sphere (6 rings, 12 sectors), where the blended N and the flat triangles part most
ref, _ = render('void main() {\n' + tbn + '\n    out_color = Light(n);\n}\n', 'low-tbn', geometry='sphere-low')
img, _ = render('void main() {\n' + WRONG['no GS'] + '\n    out_color = Light(n);\n}\n', 'low-nogs', geometry='sphere-low')
diff = [max(abs(a - b) for a, b in zip(img.getpixel((x, y)), ref.getpixel((x, y)))) for y in range(256) for x in range(256)]
print('== the low-poly sphere (6 rings, 12 sectors) at time 0: no GS against the final frame')
print(f'  {sum(1 for d in diff if d > 6)} pixels off by over 6, by at most {max(diff)}')

# ---- shader-specs/lesson33-sphere.spec: the low-poly sphere's checks (Lesson 09's sphere, 6 rings and 12 sectors, where
# the blended N and the flat triangles part), at four pixels where the final frame is steady and a wrong frame is far
# off, and a strip where a missing Gram-Schmidt darkens every pixel; on the final shader and on the wrong ones
SPHERE = COURSE / 'shader-specs' / 'lesson33-sphere.spec'
PIXELS = [(115, 94), (132, 109), (147, 177), (152, 113)]
LOW = dict(WRONG)
LOW['no norm'] = tbn.replace('vec3 n = normalize(mat3(T, B, N) * tn);', 'vec3 n = mat3(T, B, N) * tn;')
assert LOW['no norm'] != tbn
img, _ = render('void main() {\n' + sign + '}\n', 'sign-low', geometry='sphere-low')
px = [img.getpixel((x, y)) for y in range(256) for x in range(256) if img.getpixel((x, y))[2] > 128]
print(f'== the low-poly sphere at time 0: {len(px)} pixels, det < 0 at {sum(1 for p in px if p[0] > 128)}, '
      f'handedness +1 at {sum(1 for p in px if p[1] > 128)}')
print('== the low-poly sphere: red at the four pixels of lesson33-sphere.spec, and the mean of its strip')
uvs, _ = render('void main() { out_color = vec4(v_uv, 0.0, 1.0); }', 'low-uv', geometry='sphere-low')
KEYS = ('tbn', 'no det', 'assumed', 'tn.y flip', 'no GS', 'no norm')
print(f'  {"pixel":11s} {"uv":13s}' + ''.join(f'{("final" if k == "tbn" else k):>10s}' for k in KEYS))
reds, strips = {}, {}
for key in KEYS:
    body = tbn if key == 'tbn' else LOW[key]
    img, _ = render('void main() {\n' + body + '\n    out_color = Light(n);\n}\n', 'low4-' + key.replace(' ', '').replace('.', ''), geometry='sphere-low')
    reds[key] = [img.getpixel(p)[0] for p in PIXELS]
    v = [sum(img.getpixel((x, y))) / 3 / 255 for y in range(130, 148) for x in range(124, 128)]
    strips[key] = sum(v) / len(v)
for i, (x, y) in enumerate(PIXELS):
    u, v = (round(c / 255, 2) for c in uvs.getpixel((x, y))[:2])
    print(f'  {f"({x}, {y})":11s} {f"({u:.2f}, {v:.2f})":13s}' + ''.join(f'{reds[k][i]:>10d}' for k in KEYS))
print(f'  {"strip, (124, 130) to (128, 148), mean":25s}' + ''.join(f'{strips[k]:>10.3f}' for k in KEYS))
print('== lesson33-sphere.spec on the final shader, and on the same wrong ones')
for key, body in [('tbn', tbn)] + list(LOW.items()):
    print(f'  {key:10s} {checks(body, "sph-" + key.replace(" ", "").replace(".", ""), SPHERE)}')

# which validation layer the renders above had (the library the loader loaded for one more --strict render, and its
# manifest), and whether shadertool loaded it in every one: it prints "validation layers not installed; continuing
# without" when it cannot
print('== the validation layer of the renders above')
st('--file', WORK / 'uv.frag', '--headless', '--strict', '--size', 2, 2, '--geometry', 'plane', '--texture', MAP,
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
print(f'    {len(RUNS) - renders} --check runs (a validation error adds a failing check; the totals above are of 7 and of 5)')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))

# the answer compiled as shadertool compiles it (glslangValidator -V), then disassembled: is its handedness a select?
print('== the answer, shaders/step-12.frag, compiled (glslangValidator -V) and disassembled (spirv-dis)')
subprocess.run(['glslangValidator', '-V', '-S', 'frag', str(HERE.parent / 'shaders' / 'step-12.frag'), '-o',
                str(WORK / 'answer.spv')], capture_output=True, check=True)
dis = subprocess.run(['spirv-dis', str(WORK / 'answer.spv')], capture_output=True, text=True, check=True).stdout
for op in ('OpSelect', 'OpBranchConditional', 'OpSelectionMerge'):
    print(f'  {op}: ' + str(len(re.findall(r'\b' + op + r'\b', dis))))
print('  ' + next(l.strip() for l in dis.splitlines() if ' OpSelect ' in l))
print('  ' + subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
