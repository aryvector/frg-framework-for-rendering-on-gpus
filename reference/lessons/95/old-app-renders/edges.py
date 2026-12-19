"""edges.py LESSON [X Y [FRAME.png]]: (needs only the course's apps/lessonNN data files) which pixels the id-edge rule turns white, worked out from the mesh and the camera with exact
point-in-triangle tests at pixel centres, and for each the distance (in pixels) of its centre and its right
neighbour's centre from the nearest triangle edge of the mesh. Lists the twelve with the largest distances, and the pixel X Y if one is named (the check's);
with a frame the app wrote (FRAME.png: the course's lessons/images/NN-step-K.png, the reference app's picture of
the lesson's last step), its white pixels against these. Run from this folder: python3 edges.py 95 48 84 ../../images/95-step-10.png"""
import math, struct, sys
from frgpaths import COURSE_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
n = sys.argv[1]
def mesh(path):
    d = open(path, 'rb').read(); v, t = struct.unpack('2I', d[:8])
    p = struct.unpack(f'{3*v}f', d[8:8+12*v]); i = struct.unpack(f'{3*t}I', d[8+12*v:])
    return [p[3*k:3*k+3] for k in range(v)], [i[3*k:3*k+3] for k in range(t)]
if n == '95':
    P, T = mesh(f'{COURSE_DIR}/apps/lesson95/floor.bin'); W, H, X0, VW = 160, 120, 0, 160
    def clip(p): return (p[0], -(p[1] - 0.6), 0.5 * p[2], p[2])
elif n == '96':
    P, T = mesh(f'{COURSE_DIR}/apps/lesson96/tiles.bin'); W, H, X0, VW = 256, 192, 0, 256
    def clip(p):
        v = (p[0], p[1] - 1.2, p[2]); s, c = 0.4327, 0.9015
        y = c * v[1] + s * v[2]; z = -s * v[1] + c * v[2]; return (v[0], -y, 0.5 * z, z)
else:
    P, T = mesh(f'{COURSE_DIR}/apps/lesson97/b2f.bin'); W, H, X0, VW = 256, 128, 128, 128
    def clip(p): return (p[0], p[1], p[2], 1.0)
def screen(p):
    c = clip(p); return (X0 + (c[0] / c[3] * 0.5 + 0.5) * VW, (c[1] / c[3] * 0.5 + 0.5) * H, c[2] / c[3])
S = [screen(p) for p in P]
def side(a, b, q): return ((b[0]-a[0])*(q[1]-a[1]) - (b[1]-a[1])*(q[0]-a[0])) / math.hypot(b[0]-a[0], b[1]-a[1])
def segdist(a, b, q):
    ax, ay, bx, by = a[0], a[1], b[0], b[1]; t = max(0, min(1, ((q[0]-ax)*(bx-ax)+(q[1]-ay)*(by-ay)) / ((bx-ax)**2+(by-ay)**2)))
    return math.hypot(q[0]-ax-t*(bx-ax), q[1]-ay-t*(by-ay))
def at(q):
    best = None
    for k, (i, j, l) in enumerate(T):
        a, b, c = S[i], S[j], S[l]
        s1, s2, s3 = side(a, b, q), side(b, c, q), side(c, a, q)
        if (s1 > 0 and s2 > 0 and s3 > 0) or (s1 < 0 and s2 < 0 and s3 < 0):
            z = a[2]
            if best is None or z < best[1]: best = (k + 1, z)
    return best[0] if best else 0
edges = [(S[i], S[j]) for t in T for i, j in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0]))]
def margin(q): return min(segdist(a, b, q) for a, b in edges)
lo = X0 if n == '97' else 0
white = []
for y in range(H):
    for x in range(lo, W - 1):
        q, r = (x + 0.5, y + 0.5), (x + 1.5, y + 0.5)
        a, b = at(q), at(r)
        if a and b and a != b: white.append((x, y, a, b, margin(q), margin(r)))
ties = sum(1 for y in range(H) for x in range(lo, W - 1)
           if min(margin((x + 0.5, y + 0.5)), margin((x + 1.5, y + 0.5))) < 1e-6 and at((x + 0.5, y + 0.5)))
print(f'white pixels worked out: {len(white)}; pairs with a centre exactly on an edge, which the rasterizer\'s tie rule decides and this count leaves out: {ties}')
for w in sorted(white, key=lambda w: -min(w[4], w[5]))[:12]:
    print(f'  ({w[0]}, {w[1]}) id {w[2]}, its right neighbour id {w[3]}; centres {w[4]:.2f} and {w[5]:.2f} px from the nearest edge')
if len(sys.argv) > 3:
    X, Y = int(sys.argv[2]), int(sys.argv[3])
    w = [w for w in white if (w[0], w[1]) == (X, Y)]
    print(f'the check\'s pixel ({X}, {Y}): ' + (f'white, id {w[0][2]}, its right neighbour id {w[0][3]}; centres {w[0][4]:.2f} and {w[0][5]:.2f} px from the nearest edge' if w else 'not white'))
if len(sys.argv) > 4:
    from PIL import Image
    im = Image.open(sys.argv[4]).convert('RGB')
    real = {(x, y) for y in range(H) for x in range(lo, W) if im.getpixel((x, y)) == (255, 255, 255)}
    worked = {(w[0], w[1]) for w in white}
    print(f'the frame: {len(real)} white pixels; of the {len(worked)} worked out, {len(worked & real)} white in it; '
          f'white in it but not worked out: {len(real - worked)}' + (f', every one with x + y = {sorted({x + y for x, y in real - worked})}' if real - worked else ''))
