"""Lesson 44's measurements: Porter and Duff's over, worked out in numpy for three half-covering layers in each order
and grouped through a layer of its own, with straight and premultiplied alpha; and the lesson's two panels drawn by
shadertool with the lesson's shader and with each wrong one, read back from the PNG.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it holds the answer's lines (head.glsl and PRE and RIGHT below), and imports the maintainer's tools.
    python3 measure44.py COURSE > make.out      (pictures the page shows go to COURSE/lessons/images)"""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV_VARS = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m44-'))
HEAD = (HERE / 'head.glsl').read_text()
LAST = ['']   # the output of the last shadertool run
RUNS = []     # one entry per shadertool run: (kind, without the layer?, validation errors it reported, exit code)

def st(*args, kind, extra=None):
    """shadertool.bat with these arguments, run from WORK; the run's result, recorded in RUNS."""
    r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), *map(str, args)], cwd=WORK, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env={**ENV_VARS, **(extra or {})})
    LAST[0] = r.stdout + r.stderr
    errs = re.search(r'(\d+) validation error\(s\) were reported', LAST[0])
    RUNS.append((kind, 'validation layers not installed' in LAST[0], int(errs.group(1)) if errs else 0, r.returncode))
    return r

far, mid, near = np.array([1, 0, 0, .5]), np.array([0, 1, 0, .5]), np.array([0, 0, 1, .5])
black = np.array([0, 0, 0, 1.])
def straight(dst, src):      # the AlphaBlend state: colour SRC_ALPHA, ONE_MINUS_SRC_ALPHA; alpha ONE, ONE_MINUS_SRC_ALPHA
    return np.r_[src[:3] * src[3] + dst[:3] * (1 - src[3]), src[3] + dst[3] * (1 - src[3])]
def pm(c): return np.r_[c[:3] * c[3], c[3]]
def over(dst, src):          # the PremultipliedAlpha state: ONE, ONE_MINUS_SRC_ALPHA, src premultiplied
    return src + dst * (1 - src[3])
def show(c): return '(' + ', '.join(f'{v * 255:5.1f}' for v in c[:3]) + ')'
print('== three colours, each alpha 0.5, over black: where all three overlap (rgb out of 255)')
print('  far to near, straight          ', show(straight(straight(straight(black, far), mid), near)))
print('  far to near, premultiplied     ', show(over(over(over(black, pm(far)), pm(mid)), pm(near))))
print('  near to far, premultiplied     ', show(over(over(over(black, pm(near)), pm(mid)), pm(far))))
lay_s = straight(straight(np.zeros(4), mid), near)
lay_p = over(over(np.zeros(4), pm(mid)), pm(near))
print('== mid and near into a transparent layer first, then the layer over far over black')
print('  the layer, drawn straight      ', show(lay_s), f'alpha {lay_s[3]:.2f}')
print('  the layer, drawn premultiplied ', show(lay_p), f'alpha {lay_p[3]:.2f}')
print('  the two equal in all four channels:', 'yes' if np.allclose(lay_s, lay_p) else 'no')
print('  put over straight              ', show(straight(straight(black, far), lay_s)))
print('  put over premultiplied         ', show(over(over(black, pm(far)), lay_p)))
print('  drawn straight, put over premultiplied:', show(over(over(black, pm(far)), lay_s)))

PRE = '''
// Porter and Duff's over, premultiplied: src in front of dst.
vec4 Over(vec4 src, vec4 dst) { return src + dst * (1.0 - src.a); }
// A colour premultiplied by its coverage.
vec4 Premultiply(vec4 c) { return vec4(c.rgb * c.a, c.a); }

void main()
{
    bool grouped = v_uv.x >= 0.5;                                   // the right panel
    vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y) * 2.0 - 1.0;         // -1 to 1 across and down a panel
    float inFar  = 1.0 - step(kRadius, length(p - vec2(-0.3,  0.2)));
    float inMid  = 1.0 - step(kRadius, length(p - vec2( 0.3,  0.2)));
    float inNear = 1.0 - step(kRadius, length(p - vec2( 0.0, -0.3)));
    vec4 far = Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear;
    vec4 background = vec4(0.0, 0.0, 0.0, 1.0);
'''
RIGHT = PRE + '''    vec4 inOrder = Over(near, Over(mid, Over(far, background)));    // drawn far to near
    vec4 layer   = Over(near, Over(mid, vec4(0.0)));                // mid and near into a transparent layer first
    vec4 viaLayer = Over(layer, Over(far, background));             // then the layer over the scene
    out_color = vec4((grouped ? viaLayer : inOrder).rgb, 1.0);
}
'''
STRAIGHT = '''
vec4 Blend(vec4 src, vec4 dst) { return vec4(src.rgb * src.a + dst.rgb * (1.0 - src.a), src.a + dst.a * (1.0 - src.a)); }
'''
WRONG = {
    'near to far': RIGHT.replace('Over(near, Over(mid, Over(far, background)))', 'Over(far, Over(mid, Over(near, background)))')
                        .replace('Over(layer, Over(far, background))', 'Over(far, Over(layer, background))')
                        .replace('Over(near, Over(mid, vec4(0.0)))', 'Over(mid, Over(near, vec4(0.0)))'),
    'straight alpha': STRAIGHT + PRE.replace('Premultiply(kFar) * inFar', 'kFar * inFar').replace('Premultiply(kMid) * inMid', 'kMid * inMid')
                        .replace('Premultiply(kNear) * inNear', 'kNear * inNear') + '''    vec4 inOrder = Blend(near, Blend(mid, Blend(far, background)));
    vec4 layer   = Blend(near, Blend(mid, vec4(0.0)));
    vec4 viaLayer = Blend(layer, Blend(far, background));
    out_color = vec4((grouped ? viaLayer : inOrder).rgb, 1.0);
}
''',
    'not premultiplied': RIGHT.replace('Premultiply(kFar) * inFar', 'kFar * inFar').replace('Premultiply(kMid) * inMid', 'kMid * inMid')
                        .replace('Premultiply(kNear) * inNear', 'kNear * inNear'),
    'alpha outside': RIGHT.replace('vec4 far = Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear;',
                        'vec4 far = vec4(Premultiply(kFar).rgb * inFar, kFar.a), mid = vec4(Premultiply(kMid).rgb * inMid, kMid.a), '
                        'near = vec4(Premultiply(kNear).rgb * inNear, kNear.a);'),
}
assert all(v != RIGHT for v in WRONG.values())
def render(body, name, size=('512', '256')):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', *size, '--out', out, kind='render')
    if r.returncode != 0:
        print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out
ref, path = render(RIGHT, 'right')
IMAGES.mkdir(parents=True, exist_ok=True)
(IMAGES / '44-right.png').write_bytes(Path(path).read_bytes())
shots = {}
for k, b in WRONG.items():
    shots[k], p2 = render(b, k.replace(' ', ''))
    if k == 'straight alpha': (IMAGES / '44-straight.png').write_bytes(Path(p2).read_bytes())
CHECKS = [(128, 128), (384, 128), (422, 115), (128, 51), (128, 153)]
def patch_ok(img, x, y):
    a = np.asarray(img)[y - 3:y + 4, x - 3:x + 4].reshape(-1, 3)
    return (a == a[0]).all()
print('== the pixels the checks read (rgb), from the lesson\'s shader and from each wrong one')
print('   (a "*" after a pixel of the lesson\'s would mean its 7 x 7 patch is not one colour)')
print('  pixel       ' + f'{"right":14s}' + ''.join(f'{k:>19s}' for k in WRONG))
for x, y in CHECKS:
    r = ref.getpixel((x, y))
    print(f'  ({x:3d}, {y:3d})  {str(r):14s}{" " if patch_ok(ref, x, y) else "*"} ' + ''.join(f'{str(shots[k].getpixel((x, y))):>19s}' for k in WRONG))
SPEC = COURSE / 'shader-specs' / 'lesson44.spec'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--check', SPEC, kind='check')
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson44.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()):
    print(f'  {key:20s} {checks(body, key.replace(" ", ""))}')

# the layer every run above loaded (the loader's own report, from one more render, and the layer's manifest), and
# whether shadertool loaded it in every one: it prints "validation layers not installed; continuing without" when not
print('== the validation layer of the runs above')
assert st('--file', WORK / 'right.frag', '--headless', '--strict', '--size', 2, 2, '--out', WORK / 'layer.png',
          kind='render', extra={'VK_LOADER_DEBUG': 'layer'}).returncode == 0, LAST[0]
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
ren = [r for r in RUNS if r[0] == 'render']; chk = [r for r in RUNS if r[0] == 'check']
print(f'  shadertool runs: {len(RUNS)}, of which it ran without the validation layer: {sum(r[1] for r in RUNS)}')
print(f'    {len(ren)} renders with --strict (exit non-zero on any validation error), '
      f'{"all exit 0" if all(r[3] == 0 for r in ren) else "NOT all exit 0"}')
print(f'    {len(chk)} --check runs (a validation error adds a failing check); validation errors reported: '
      f'{sum(r[2] for r in chk)}')

# the GPU all the runs above ran on, as shadertool --info names it
print('== the GPU (shadertool --info)')
info = st('--info', kind='info').stdout.splitlines()
for key in ('device ', 'api version'):
    print('  ' + next(l.strip() for l in info if l.startswith(key)))
