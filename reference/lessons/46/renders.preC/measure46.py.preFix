"""Lesson 46's measurements: the sRGB curve worked out in numpy (what 0.5 means each way, the 2.2 shortcut, mixing
encoded numbers); the lesson's picture drawn by shadertool with the lesson's shader and with each wrong one, read back
from the PNG; and the same picture shown by Chromium at its own size and at half size."""
import subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image

COURSE = Path(sys.argv[1]) if len(sys.argv) > 1 else Path('/home/you/gpud-course')
HERE = Path(__file__).resolve().parent
ST = COURSE / 'shadertool' / 'build' / 'shadertool'
IMAGES = COURSE / 'lessons' / 'images'
WORK = Path(tempfile.mkdtemp())
HEAD = (HERE / 'head.glsl').read_text()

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
    r = subprocess.run([str(ST), str(f), '--headless', '--strict', '--size', '512', '256', '--out', str(out)], capture_output=True, text=True)
    if r.returncode: print(r.stdout, r.stderr); sys.exit(1)
    return Image.open(out).convert('RGB'), out
ref, path = render(RIGHT, 'right')
IMAGES.mkdir(parents=True, exist_ok=True)
(IMAGES / '46-right.png').write_bytes(Path(path).read_bytes())
shots = {k: render(v, k.replace(' ', '').replace('/', ''))[0] for k, v in {**WRONG, **EXTRA}.items()}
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
    r = subprocess.run([str(ST), str(f), '--check', str(SPEC)], capture_output=True, text=True, cwd=WORK)
    return next(l for l in r.stdout.splitlines() if 'passing' in l).strip().split('.')[0]
print('== lesson46.spec on the right model, and on each wrong one')
for key, body in [('right', RIGHT)] + list(WRONG.items()) + list(EXTRA.items()):
    print(f'  {key:20s} {checks(body, key.replace(" ", "").replace("/", ""))}')

print('== the lesson\'s picture in Chromium (playwright): the second band, stripes and solid')
print('  shown on                 DPR   width  stripes   light   solid')
from playwright.sync_api import sync_playwright
def stripes(page, sel, dpr):
    el = page.locator(sel).last
    box = el.bounding_box()
    shot = WORK / 'el.png'
    el.screenshot(path=str(shot))
    a = np.asarray(Image.open(shot).convert('RGB')).astype(int)
    h, w = a.shape[:2]
    sub = a[int(h * 70 / 258):int(h * 122 / 258), int(w * 6 / 514):int(w * 150 / 514), 0]
    solid = np.unique(a[int(h * 70 / 258):int(h * 122 / 258), int(w * 200 / 514):int(w * 310 / 514), 0])
    vals = np.unique(sub)
    shown = ' '.join(str(v) for v in vals) if len(vals) <= 4 else f'{len(vals)} numbers, {vals.min()} to {vals.max()}'
    return f'{box["width"]:4.0f} px  {shown:9s} {float(dec(sub / 255).mean()):.3f}   ' + ' '.join(str(v) for v in solid)
plain = WORK / 'plain.html'
plain.write_text('<html><body style="margin:0;background:#000"><img id="own" src="right.png" style="display:block">'
                 '<img id="half" src="right.png" style="width:256px;height:128px;display:block"></body></html>')
LESSON = COURSE / 'lessons' / '46-gamma-and-colour.html'
with sync_playwright() as pw:
    b = pw.chromium.launch()
    for label, url, sel, width, dpr in [
            ('a plain page, own size     1', plain, '#own', 600, 1),
            ('a plain page, own size     2', plain, '#own', 600, 2),
            ('a plain page, half size    1', plain, '#half', 600, 1),
            ('this lesson page           1', LESSON, 'img[src$="46-right.png"]', 1100, 1),
            ('this lesson page           2', LESSON, 'img[src$="46-right.png"]', 1100, 2),
            ('this lesson page, narrow   1', LESSON, 'img[src$="46-right.png"]', 390, 1)]:
        p = b.new_page(viewport={'width': width, 'height': 800}, device_scale_factor=dpr)
        p.goto(url.as_uri())
        p.wait_for_load_state('load')
        print(f'  {label} {stripes(p, sel, dpr)}')
        p.close()
    b.close()
print('  (DPR: device pixels for each page pixel; width: in page pixels, with this page\'s')
print('   1-pixel border; light: the mean light of the stripes, decoded)')
