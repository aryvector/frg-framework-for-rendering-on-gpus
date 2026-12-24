"""Lesson 46's measurements: the sRGB curve worked out in numpy (what 0.5 means each way, the 2.2 shortcut, mixing
encoded numbers); the lesson's picture drawn by shadertool with the lesson's shader and with each wrong one, read back
from the PNG; and the same picture shown by Microsoft Edge (Chromium), headless, at its own size and at half size.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder; Edge through edge46.mjs (Node).
Not in your copy: it holds the answer's lines (ENC_TRUE, DEC_TRUE, STRIPES), reads ../shaders/, and imports the
maintainer's tools.
    python3 measure46.py COURSE > make.out      (46-right.png goes to COURSE/lessons/images; the page shown is
                                                 COURSE/lessons/46-gamma-and-colour.html)"""
import json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from wintools import bat_env
ENV_VARS = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written

COURSE = Path(sys.argv[1]).resolve()
HERE = Path(__file__).resolve().parent
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp(prefix='m46-'))
HEAD = (HERE / 'head.glsl').read_text()
EDGE, BROWSER = 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', 'Microsoft Edge'
if sys.platform != 'win32':   # any browser made from Chromium
    import shutil
    EDGE, BROWSER = next((p, n) for p, n in ((shutil.which(c), n) for c, n in (('microsoft-edge-stable', 'Microsoft Edge'), ('chromium', 'Chromium'), ('google-chrome-stable', 'Google Chrome'), ('brave', 'Brave'))) if p)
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

def enc(l): l = np.asarray(l, float); return np.where(l <= 0.0031308, 12.92 * l, 1.055 * np.power(l, 1 / 2.4) - 0.055)
def dec(e): e = np.asarray(e, float); return np.where(e <= 0.04045, e / 12.92, np.power((e + 0.055) / 1.055, 2.4))
def q(v): return np.round(np.clip(v, 0, 1) * 255).astype(int)
print('== the sRGB curve, in numpy (double precision)')
print(f'  a stored 0.5 is light {float(dec(0.5)):.3f}; stored 128 (128 / 255) is light {float(dec(128 / 255)):.3f}')
print(f'  light 0.5 is stored as {float(enc(0.5)):.4f}, {float(enc(0.5)) * 255:.2f} of 255, 8 bits: {int(q(enc(0.5)))}')
x = np.arange(256) / 255
d = q(np.power(x, 1 / 2.2)) - q(enc(x))
print(f'  pow(light, 1 / 2.2) minus the curve, lights 0/255 to 255/255: {d.min()} to +{d.max()}, most at {int(np.argmax(d))}/255')
print(f'    there: the curve {int(q(enc(x[np.argmax(d)])))}, the shortcut {int(q(np.power(x[np.argmax(d)], 1 / 2.2)))}')
print(f'  the parts meet: light 0.0031308 is {12.92 * 0.0031308:.9f} on the line, {1.055 * 0.0031308 ** (1 / 2.4) - 0.055:.9f} on the power;')
print(f'    stored 0.04045 is light {0.04045 / 12.92:.9f} on the line, {((0.04045 + 0.055) / 1.055) ** 2.4:.9f} on the power')
print(f'  the light between stored 1 and 2: {float(dec(2 / 255) - dec(1 / 255)):.6f}; between 254 and 255: {float(dec(1.0) - dec(254 / 255)):.6f}')
print(f'  stored numbers below 128, that is light below {float(dec(128 / 255)):.3f}: 128 of 256')
first, last = float(dec(2 / 255) - dec(1 / 255)), float(dec(1.0) - dec(254 / 255))
print(f'  stored as light, 8 bits would step by 1/255 = {1 / 255:.6f} everywhere:')
print(f'    {1 / 255 / first:.1f} times the step from 1 to 2, and {1 / 255 / last:.2f} of the step from 254 to 255')
rng = np.random.default_rng(1)
a, b, t = rng.integers(0, 256, 1000000) / 255, rng.integers(0, 256, 1000000) / 255, rng.random(1000000)
diff = q(a * (1 - t) + b * t) - q(enc(dec(a) * (1 - t) + dec(b) * t))
print(f'  1,000,000 random mixes of two stored numbers, as numbers minus as light: from {diff.min()} to {diff.max()}')
print(f'  red and green half and half: as numbers {int(q(0.5))} {int(q(0.5))} 0, as light {int(q(enc(0.5)))} {int(q(enc(0.5)))} 0')
z = (0.055 / 1.055) ** 2.4                               # where 1.055 l^(1/2.4) - 0.055 is 0
print(f'  without the straight line, 1.055 l^(1/2.4) - 0.055 is 0 at light {z:.6f},')
print(f'    with slope {1.055 / 2.4 * z ** (1 / 2.4 - 1):.1f} there, and below 0 under it;')
print(f'    and its decode turns a stored 0 into light {(0.055 / 1.055) ** 2.4:.6f}')
l5 = float(np.float32(0.214041))                         # the clear value measure46.cpp gives, as a float
print(f'  light 0.214041 (stored 0.5 is 0.2140411) encodes to {float(enc(l5)) * 255:.5f} of 255;')
print(f'    127 decodes to {float(dec(127 / 255)) * 255:.2f} of 255')

BODY = (HERE.parent / 'shaders' / 'step-11.frag').read_text().split(HEAD.rstrip('\n'))[1]
RIGHT = BODY
ENC_TRUE = 'vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }'
DEC_TRUE = 'vec3 Decode(vec3 e) { return mix(e * (1.0 / 12.92), pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)), step(vec3(0.04045), e)); }'
assert ENC_TRUE in RIGHT and DEC_TRUE in RIGHT
WRONG = {
    'not encoded': RIGHT.replace(ENC_TRUE, 'vec3 Encode(vec3 l) { return l; }').replace(DEC_TRUE, 'vec3 Decode(vec3 e) { return e; }'),
    'pow 1 / 2.2': RIGHT.replace(ENC_TRUE, 'vec3 Encode(vec3 l) { return pow(l, vec3(1.0 / 2.2)); }').replace(DEC_TRUE, 'vec3 Decode(vec3 e) { return pow(e, vec3(2.2)); }'),
    'no line': RIGHT.replace(ENC_TRUE, 'vec3 Encode(vec3 l) { return 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055; }')
                             .replace(DEC_TRUE, 'vec3 Decode(vec3 e) { return pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)); }'),
    'mixed numbers': RIGHT.replace('vec3 linearMix = Encode(mix(Decode(kRed), Decode(kGreen), x));', 'vec3 linearMix = mix(kRed, kGreen, x);'),
}
assert all(v != RIGHT for v in WRONG.values())
STRIPES = 'vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));'
assert STRIPES in RIGHT
EXTRA = {'no Decode': RIGHT.replace(DEC_TRUE, 'vec3 Decode(vec3 e) { return e; }'),   # counted and checked, not in the pixel table
         'stripes, no floor': RIGHT.replace(STRIPES, 'vec3 stripes = vec3(mod(gl_FragCoord.x, 2.0));'),
         'stripes 2 wide': RIGHT.replace(STRIPES, 'vec3 stripes = vec3(mod(floor(gl_FragCoord.x * 0.5), 2.0));')}
assert EXTRA['no Decode'] != RIGHT
def render(body, name):
    f = WORK / f'{name}.frag'
    f.write_text(HEAD + body)
    out = WORK / f'{name}.png'
    r = st('--file', f, '--headless', '--strict', '--size', 512, 256, '--out', out, kind='render')
    if r.returncode: print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out
def short(k): return k.replace(' ', '').replace('/', '').replace(',', '')
ref, path = render(RIGHT, 'right')
IMAGES.mkdir(parents=True, exist_ok=True)
(IMAGES / '46-right.png').write_bytes(Path(path).read_bytes())
shots = {k: render(v, short(k))[0] for k, v in {**WRONG, **EXTRA}.items()}
CHECKS = [(0, 32), (2, 32), (256, 32), (84, 96), (85, 96), (256, 96), (256, 160)]
def patch_ok(img, x, y):           # the bands change across, not down: the 7 pixels above and below must agree
    a = np.asarray(img)[y - 3:y + 4, x].reshape(-1, 3)
    return (a == a[0]).all()
print('== the pixels the checks read (rgb), from the lesson\'s shader and from each wrong one')
print('   (a "*" after a pixel would mean the 7 pixels from 3 above to 3 below differ)')
def rgb(p): return ' '.join(f'{v:3d}' for v in p)
print('  pixel       right         ' + ''.join(f'{k:>15s}' for k in WRONG))
for x, y in CHECKS:
    r = ref.getpixel((x, y))
    print(f'  ({x:3d}, {y:3d})  {rgb(r):11s}{" " if patch_ok(ref, x, y) else "*"} ' + ''.join(f'{rgb(shots[k].getpixel((x, y))):>15s}' for k in WRONG))
print('== pixels of each wrong picture that differ from the lesson\'s, of 131,072')
print('                       pixels  by at most  in the bands, 0 at the top (how many columns)')
for k in {**WRONG, **EXTRA}:
    d = np.abs(np.asarray(shots[k]).astype(int) - np.asarray(ref).astype(int)).max(axis=2)
    n = int((d > 0).sum())
    where = ', '.join(f'{b} ({int((d[64 * b:64 * b + 64] > 0).any(axis=0).sum())})' for b in range(4) if (d[64 * b:64 * b + 64] > 0).any())
    print(f'  {k:20s} {n:6d}  {int(d.max()):10d}  {where or "none"}')
SPEC = COURSE / 'shader-specs' / 'lesson46.spec'
def checks(body, name):
    f = WORK / f'{name}-check.frag'
    f.write_text(HEAD + body)
    r = st('--file', f, '--check', SPEC, kind='check')
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson46.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()) + list(EXTRA.items()):
    print(f'  {key:20s} {checks(body, short(key))}')

# the same picture in a browser: a plain page, and the lesson's built page (its CSS draws pictures pixelated)
LESSON = COURSE / 'lessons' / '46-gamma-and-colour.html'
plain = WORK / 'plain.html'
plain.write_text('<html><body style="margin:0;background:#000"><img id="own" src="right.png" style="display:block">'
                 '<img id="half" src="right.png" style="width:256px;height:128px;display:block"></body></html>')
SHOWS = [('a plain page, own size     1', plain, '#own', 600, 1),
         ('a plain page, own size     2', plain, '#own', 600, 2),
         ('a plain page, half size    1', plain, '#half', 600, 1),
         ('this lesson page           1', LESSON, 'img[src$="46-right.png"]', 1100, 1),
         ('this lesson page           2', LESSON, 'img[src$="46-right.png"]', 1100, 2),
         ('this lesson page, narrow   1', LESSON, 'img[src$="46-right.png"]', 390, 1)]
jobs = [{'url': url.as_uri(), 'selector': sel, 'width': width, 'dpr': dpr, 'out': str(WORK / f'el{i}.png')}
        for i, (_, url, sel, width, dpr) in enumerate(SHOWS)]
(WORK / 'jobs.json').write_text(json.dumps(jobs))
r = subprocess.run(['node', str(HERE / 'edge46.mjs'), EDGE, str(WORK / 'jobs.json')], capture_output=True, text=True)
if r.returncode: print(r.stdout, r.stderr); sys.exit(1)
seen = json.loads(r.stdout.strip().splitlines()[-1])
print(f'== the lesson\'s picture in {BROWSER} ({seen["version"]}), headless: the second band, stripes and solid')
print('  shown on                 DPR   width  stripes   light   solid')
def stripes(shot, width):
    a = np.asarray(Image.open(shot).convert('RGB')).astype(int)
    h, w = a.shape[:2]
    sub = a[int(h * 70 / 258):int(h * 122 / 258), int(w * 6 / 514):int(w * 150 / 514), 0]
    solid = np.unique(a[int(h * 70 / 258):int(h * 122 / 258), int(w * 200 / 514):int(w * 310 / 514), 0])
    vals = np.unique(sub)
    shown = ' '.join(str(v) for v in vals) if len(vals) <= 4 else f'{len(vals)} numbers, {vals.min()} to {vals.max()}'
    return f'{width:4.0f} px  {shown:9s} {float(dec(sub / 255).mean()):.3f}   ' + ' '.join(str(v) for v in solid)
for (label, *_), job, res in zip(SHOWS, jobs, seen['results']):
    print(f'  {label} {stripes(job["out"], res["width"])}')
print('  (DPR: device pixels for each page pixel; width: in page pixels, with this page\'s')
print('   1-pixel border; light: the mean light of the stripes, decoded)')

# the layer every run above loaded (the loader's own report, from one more render, and the layer's manifest), and
# whether shadertool loaded it in every one: it prints "validation layers not installed; continuing without" when not
print('== the validation layer of the shadertool runs above')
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
