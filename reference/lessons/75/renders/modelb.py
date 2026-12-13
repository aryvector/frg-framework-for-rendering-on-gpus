"""App B, worked out on the CPU: python modelb.py CAPTURE TIME [SPEC], CAPTURE a PNG of App B's frame TIME - 1 (512
by 512), SPEC its expected.spec. Needs Pillow and numpy. The strands' positions at TIME (32-bit floats, the
shaders' arithmetic), and the points drawn as Lesson 23, Step 1 says (a pixel covered when its middle is inside the
square; round: left out where gl_PointCoord is more than 0.5 from the middle), in the vertex shader's order, opaque.
Prints how many pixels differ from the capture."""
import sys, numpy as np
from PIL import Image
S, L = 64, 64
f32 = np.float32
PAL = [0xFF5D73, 0xFFB347, 0xF9F871, 0x7CE38B, 0x4CC9F0, 0x7B8CFF, 0xC77DFF, 0xFF8FD8]
BOWL = (0x10, 0x24, 0x2A)
def head(s, t):
    a = f32(6.28318530718) * f32(s) / f32(S)
    t = f32(t)
    x = f32(256) + f32(170) * np.cos(a + f32(0.021) * t) + f32(50) * np.cos(f32(3) * a - f32(0.053) * t)
    y = f32(256) + f32(170) * np.sin(a + f32(0.021) * t) + f32(50) * np.sin(f32(3) * a - f32(0.053) * t)
    return np.array([x, y], dtype=f32)
def simulate(T, follow=0.5, inplace=False):
    p = np.zeros((S * L, 2), dtype=f32)
    for s in range(S): p[s * L:(s + 1) * L] = head(s, 0)
    for f in range(T):
        q = p.copy()
        for s in range(S):
            q[s * L] = head(s, f + 1)
        body = np.ones(S * L, bool); body[::L] = False
        idx = np.nonzero(body)[0]
        q[idx] = p[idx] * f32(1 - follow) + p[idx - 1] * f32(follow)
        p = q
    return p
def colours():
    c = np.zeros((S * L, 3))
    for s in range(S):
        h = PAL[s % 8]; base = np.array([(h >> 16) & 255, (h >> 8) & 255, h & 255]) / 255.0
        for j in range(L):
            c[s * L + j] = base * (1 - 0.75 * j / (L - 1))
    return np.round(c * 255).astype(int)
def render(p, W=512, H=512, head_size=9.0, body_size=4.0, round_=True):
    img = np.zeros((H, W, 3), int); img[:] = BOWL
    who = -np.ones((H, W), int)
    col = colours()
    for v in range(S * L):
        j = L - 1 - v // S; i = (v % S) * L + j
        size = head_size if j == 0 else body_size
        x, y = p[i]
        x0, x1 = x - size / 2, x + size / 2; y0, y1 = y - size / 2, y + size / 2
        for py in range(max(0, int(np.floor(y0)) - 1), min(H, int(np.ceil(y1)) + 1)):
            for px in range(max(0, int(np.floor(x0)) - 1), min(W, int(np.ceil(x1)) + 1)):
                cx, cy = px + 0.5, py + 0.5
                if not (x0 <= cx < x1 and y0 <= cy < y1): continue
                u, w = (cx - x0) / size, (cy - y0) / size
                if round_ and np.hypot(u - 0.5, w - 0.5) > 0.5: continue
                img[py, px] = col[i]; who[py, px] = i
    return img, who
if __name__ == '__main__':
    T = int(sys.argv[2]); p = simulate(T)
    img, who = render(p)
    cap = np.array(Image.open(sys.argv[1]).convert('RGB')).astype(int)
    d = np.abs(cap - img).max(axis=2)
    print(f'App B at time {T}: the model\'s picture against the capture')
    print(f'    pixels that differ by more than 2 in a channel: {int((d > 2).sum())} of {d.size}; '
          f'by more than 0: {int((d > 0).sum())}')
    for y, x in zip(*np.nonzero(d > 0)):   # each pixel that differs: the point the model put there, and how far inside
        i = who[y, x]
        size = 4.5 * 2 if i % L == 0 else 4.0
        px, py = p[i]
        inside = min(x + 0.5 - (px - size / 2), px + size / 2 - (x + 0.5), y + 0.5 - (py - size / 2),
                     py + size / 2 - (y + 0.5), size / 2 - float(np.hypot(x + 0.5 - px, y + 0.5 - py)))
        print(f'    ({x}, {y}): the model {tuple(int(c) for c in img[y, x])}, the capture {tuple(int(c) for c in cap[y, x])};'
              f' particle {i} (strand {i // L}, j = {i % L}) at ({px:.3f}, {py:.3f}), size {size:g}: the pixel\'s middle'
              f' {inside:.4f} of a pixel inside its edge')
    if len(sys.argv) > 3:   # the spec: how far each pixel it checks is from the rim of the points that decide it
        rad = np.array([4.5 if i % L == 0 else 2.0 for i in range(S * L)])
        order = np.zeros(S * L, int)
        for v in range(S * L):
            order[(v % S) * L + L - 1 - v // S] = v
        margins = []
        for line in open(sys.argv[3]):
            f = line.split()
            if f[:1] != ['pixel']: continue
            x, y = int(f[1]), int(f[2]); w = who[y, x]
            near = np.abs(np.hypot(p[:, 0] - x - 0.5, p[:, 1] - y - 0.5) - rad)
            margins.append(near[order >= order[w]].min() if w >= 0 else near.min())
        print(f'    the {len(margins)} pixels the spec checks: each at least {min(margins):.2f} of a pixel from the rim of the '
              f'point drawn over it and of every point drawn after it')
