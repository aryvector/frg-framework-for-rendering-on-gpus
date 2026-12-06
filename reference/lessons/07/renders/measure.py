"""Prints the numbers Lesson 07 quotes, from the renders, and writes the page's cropped images."""
import math, sys
from PIL import Image
R, O = sys.argv[1] + '/', sys.argv[2] + '/'
def img(n): return Image.open(R + n).convert('RGB')
a = img('road.png')
for x in [127]:
    col = [a.getpixel((x, y)) for y in range(256)]
    ys = [y for y in range(256) if col[y] != (0, 0, 0)]
    edges = [y for y in range(ys[0] + 1, ys[-1] + 1) if col[y] != col[y - 1]]
    b = [ys[0]] + edges + [ys[-1] + 1]
    print('floor rows', ys[0], 'to', ys[-1], '; check-row heights far to near', [q - p for p, q in zip(b, b[1:])])
w = img('fragw.png')
for y in [160, 180, 200, 220, 240]:
    g = w.getpixel((128, y))[0]; yn = (y + 0.5) / 128 - 1
    print(f'row {y}: grey {g}, .w {g/255:.3f}, 1/w from road.vert {yn/0.9:.3f}, w {0.9/yn:.3f}')
z = img('fragz.png'); yn = 160.5 / 128 - 1
print(f'row 160: .z grey {z.getpixel((128,160))[0]}, predicted {(1 - yn/0.9)*255:.1f}')
r = img('rate.png')
for y in [157, 242]:
    g = r.getpixel((128, y))[0]; print(f'rate row {y}: grey {g}, dFdy {g/255/20:.4f}')
for s in [64, 256, 1024]:
    for k in ['fixed', 'fwidth']:
        px = list(Image.open(R + f'disc-{k}-{s}.png').convert('L').getdata())
        print(f'{s} {k}: band {sum(1 for v in px if 3 < v < 252) / (2 * math.pi * 0.25 * s):.2f} pixels')
for s in [64, 256, 1024]:
    v = [q[0] * 2 / 255 for q in img(f'bw-{s}.png').getdata() if q != (0, 0, 255)]
    print(f'{s}: fixed band {0.01 * s:.2f} pixels; fwidth band from {min(v):.2f} to {max(v):.2f}, mean {sum(v) / len(v):.2f}')
for n in ['wide-9', 'wide-10']:
    q = Image.open(R + n + '.png').convert('L'); W, H = q.size
    print(n, 'width', sum(1 for x in range(W) if q.getpixel((x, H // 2)) > 128), 'height', sum(1 for y in range(H) if q.getpixel((W // 2, y)) > 128))
for n in ['road', 'road-np', 'fragw', 'rate']:
    img(n + '.png').crop((0, 128, 256, 256)).save(O + f'07-{n}.png')
img('wide-9.png').save(O + '07-oval.png'); img('wide-10.png').save(O + '07-round.png')
for k in ['fixed', 'fwidth']:
    row = Image.new('RGB', (3 * 168 + 2 * 12, 168), (255, 255, 255))
    for i, s in enumerate([64, 256, 1024]):
        q = img(f'disc-{k}-{s}.png')
        cx = s / 2 + 0.25 * s * math.cos(math.radians(30)); cy = s / 2 - 0.25 * s * math.sin(math.radians(30))
        x0, y0 = int(round(cx - 12)), int(round(cy - 12))
        row.paste(q.crop((x0, y0, x0 + 24, y0 + 24)).resize((168, 168), Image.NEAREST), (i * 180, 0))
    row.save(O + f'07-{k}-sizes.png')
