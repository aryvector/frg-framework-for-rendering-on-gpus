"""Lesson 09's measurements of the lesson's renders: every number the page quotes from a picture (coverage, mean
brightness, pixels, normal lengths, the highlight's pixels, the exponents, Blinn against Phong), and the page's five
pictures (09-lit-low, -nonorm-low, -length-low, -ndotl, -specular), saved from the renders into IMAGES.
    python measure.py RENDERS IMAGES
RENDERS is the maintainer's folder the renders were drawn into; those .png files are not in your copy, so this script
does not run as it is. It reads only them (with a Pillow that has get_flattened_data). It ran on Windows 11 with Pillow
13.0.0, on renders from Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits); what it printed is in make.out."""
import math, sys
from PIL import Image
R, O = sys.argv[1] + '/', sys.argv[2] + '/'
def img(n): return Image.open(R + n).convert('RGB')
def mean(a):
    px = a.get_flattened_data(); return sum(p[0] + p[1] + p[2] for p in px) / (3 * 255 * len(px))
def differ(a, b, tol):
    return sum(1 for p, q in zip(a.get_flattened_data(), b.get_flattened_data()) if max(abs(x - y) for x, y in zip(p, q)) > tol)
lit, non = img('lit-low.png'), img('nonorm-low.png')
cover = sum(1 for p in lit.get_flattened_data() if p != (0, 0, 0)) / (256 * 256)
print(f'low sphere covers {cover*100:.1f}% of the frame; mean {mean(lit):.3f}; ambient 1.0 mean {mean(img("ambient1.png")):.3f}')
for p in [(152, 109), (147, 77), (100, 174)]:
    print('pixel', p, 'normalised', lit.getpixel(p), 'not normalised', non.getpixel(p))
print('low sphere: pixels differing by more than 12 levels without normalize:', differ(lit, non, 12))
print('fine sphere: pixels differing by more than 12 levels without normalize:', differ(img('lit-fine.png'), img('nonorm-fine.png'), 12))
# length.frag writes (length - 0.9) * 10: one grey level is 1/2550 = 0.0004 of length
for n in ['length-low.png', 'length-fine.png']:
    vals = [p[0] for p in img(n).get_flattened_data() if p != (0, 0, 0)]
    print(n, 'shortest blended normal %.4f' % (0.9 + min(vals) / 2550), 'longest %.4f' % (0.9 + max(vals) / 2550))
# lv.frag writes (length(L + V) - 1.6) / 0.3: one grey level is 0.3 / 255 = 0.0012
vals = [p[0] for p in img('lv.png').get_flattened_data() if p != (0, 0, 0)]
assert min(vals) > 0 and max(vals) < 255, 'length(L + V) outside the stretched range'
print('length(L + V) on the visible sphere: %.3f to %.3f' % (1.6 + min(vals) * 0.3 / 255, 1.6 + max(vals) * 0.3 / 255))
# Step 5: the answer with u_mvp left out of the block
nm = img('nomvp.png')
print('no u_mvp in the block: ' + ', '.join(f'pixel {p} {nm.getpixel(p)}' for p in [(147, 77), (100, 174)]))
# the highlight check's pixel: the highlight term there, where the term is largest, and the blend's length there
c = (152, 109); sp = img('specular.png'); top = max(p[0] for p in sp.get_flattened_data())
at = [(i % 256, i // 256) for i, p in enumerate(sp.get_flattened_data()) if p[0] == top]
assert len(at) == 1, at
ln = 0.9 + img('length-low.png').getpixel(c)[0] / 2550
print(f'pixel {c}: highlight term {sp.getpixel(c)[0] / 255:.3f}; the term is largest ({top}) at pixel {at[0]}, '
      f'{math.dist(c, at[0]):.1f} pixels away; blended normal {ln:.4f} long there, and {ln:.4f} to the 32nd is {ln ** 32:.2f}')
# the rim check: the highlight term there, and the colour with other exponents
rim = (163, 106)
s = img('specular.png').getpixel(rim)[0] / 255
print(f'pixel {rim}: highlight term {s:.3f}, so the normal is {math.degrees(math.acos(s ** (1 / 32))):.1f} degrees from H')
for n in [16, 24, 28, 32, 36, 40, 64]:
    print(f'  exponent {n:2d}: pixel {rim}', (lit if n == 32 else img(f'exp{n}.png')).getpixel(rim))
print('max around the pow instead of inside: pixels differing from the answer at all:', differ(lit, img('maxaround.png'), 0))
# Blinn's and Phong's spots: pixels where the specular term alone is at least half
for n in ['specular', 'phong32', 'phong10', 'phong8']:
    print(f'{n}.png: pixels at half brightness or more:', sum(1 for p in img(n + '.png').get_flattened_data() if p[0] >= 128))
for n in ['lit-low', 'nonorm-low', 'length-low', 'ndotl', 'specular']:
    img(n + '.png').save(O + f'09-{n}.png')
