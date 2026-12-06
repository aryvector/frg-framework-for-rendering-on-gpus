"""Lesson 40's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'
# the six faces of shader-specs/env_*.png, as Step 1's table reads them
FACE = {'+X': '#E6B478', '-X': '#283246', '+Y': '#96BEF0', '-Y': '#1E1C19', '+Z': '#5A6E8C', '-Z': '#5A6E8C'}


def route():
    s = Svg(760, 92, 'l40-route')
    s.box(10, 22, 168, 50, ['Steps 1 to 7', 'light from everywhere'], 'purple', 11, bold_first=True)
    s.arrow(179, 47, 191, 47)
    s.box(192, 22, 110, 50, ['Step 8', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(303, 47, 315, 47)
    s.box(316, 22, 140, 50, ['Steps 9 and 10', 'the model, numbers'], 'blue', 11, bold_first=True)
    s.arrow(457, 47, 469, 47)
    s.box(470, 22, 130, 50, ['Step 11', 'your shader'], 'blue', 11, bold_first=True)
    s.arrow(601, 47, 613, 47)
    s.box(614, 22, 136, 50, ['Step 12', '5 + 1 + 1 checks'], 'green', 11, bold_first=True)
    return s.html()


def cube():
    """Step 2: the six faces unfolded, in their colours, and how a direction picks one."""
    s = Svg(760, 296, 'l40-cube')
    s.text(20, 22, 'the surroundings as six faces, unfolded: a direction picks the face of its component largest in size', 13, INK, bold=True)
    w = 64
    x0, y0 = 40, 50
    cells = {'+Y': (1, 0), '-X': (0, 1), '-Z': (1, 1), '+X': (2, 1), '+Z': (3, 1), '-Y': (1, 2)}
    names = {'+X': 'right', '-X': 'left', '+Y': 'above', '-Y': 'below', '+Z': 'behind you', '-Z': 'in front'}
    for k, (cx, cy) in cells.items():
        x, y = x0 + cx * w, y0 + cy * w
        s.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{w}" fill="{FACE[k]}" stroke="{INK}" stroke-width="1"/>')
        light = k in ('-X', '-Y', '+Z', '-Z')
        s.text(x + w / 2, y + w / 2 - 2, k, 12, '#FFFFFF' if light else INK, 'middle', bold=True)
        s.text(x + w / 2, y + w / 2 + 14, names[k], 10, '#FFFFFF' if light else INK, 'middle')
    tx = 330
    s.text(tx, 70, 'a cube map is looked up by a direction d, not a coordinate:', 12, INK)
    s.text(tx, 92, 'the face is the one of d\'s component largest in size, and its sign;', 12, INK)
    s.text(tx, 114, 'the other two components say where on the face.', 12, INK)
    s.text(tx, 146, 'd = (0.76, 0.40, 0.51): x is largest in size, and positive: +X.', 12, INK)
    s.text(tx, 168, 'd = (0.00, 0.63, -0.78): z is largest in size, and negative: -Z.', 12, INK)
    s.text(20, 266, 'Each face here is one flat colour (Step 1\'s table): a direction towards a face gets that colour, except within a texel', 12, INK)
    s.text(20, 284, 'of an edge, where linear filtering blends the two faces (Lesson 27, Going deeper).', 12, INK)
    return s.html()


def hemisphere():
    """Step 3: one direction along N, against everything over the hemisphere round N."""
    s = Svg(760, 264, 'l40-hemisphere')
    s.text(20, 22, 'what arrives at a surface: not the one direction N points in, but every direction above it', 13, INK, bold=True)
    for panel, cx in ((0, 200), (1, 560)):
        cy, r = 200, 120
        s.line(cx - 150, cy, cx + 150, cy, col=INK)
        s.parts.append(f'<path d="M {cx - r} {cy} A {r} {r} 0 0 1 {cx + r} {cy}" fill="none" stroke="{SOFT}" stroke-width="1" stroke-dasharray="4 4"/>')
        if panel == 0:
            s.arrow(cx, cy, cx, cy - r)
            s.text(cx + 8, cy - r - 6, 'N: one face', 12, BLUE)
            s.text(cx, cy + 26, 'the one face along N alone', 12, INK, 'middle')
        else:
            for deg in range(15, 180, 15):
                a = math.radians(deg)
                ln = r * (0.35 + 0.65 * math.sin(a))   # drawn longer near N: the cosine weights them more
                s.arrow(cx, cy, cx + ln * math.cos(a), cy - ln * math.sin(a))
            s.text(cx, cy + 26, 'every direction, each weighted by its cosine (Step 4 gathers it)', 12, INK, 'middle')
    s.text(20, 250, 'On the right, the arrows are drawn longer where the cosine to N is larger: light arriving along N counts most.', 12, INK)
    return s.html()


def disc():
    """Step 4: points uniform on a disc, lifted onto the hemisphere, crowd towards N as the cosine does."""
    s = Svg(760, 322, 'l40-disc')
    s.text(20, 22, 'the directions the shader takes: 16 rings by 16 slices on a disc, lifted straight up onto the hemisphere', 13, INK, bold=True)
    k = 16
    # left: seen from above, the disc
    cx, cy, R = 170, 150, 100
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{R}" fill="none" stroke="{SOFT}" stroke-width="1"/>')
    for i in range(k):
        u = (i + 0.5) / k
        for j in range(k):
            phi = 2 * math.pi * (j + 0.5) / k
            rr = math.sqrt(u) * R
            s.parts.append(f'<circle cx="{cx + rr * math.cos(phi):.1f}" cy="{cy + rr * math.sin(phi):.1f}" r="1.6" fill="{BLUE}"/>')
    s.text(cx, cy + R + 22, 'from above: r = √u, as many per unit of area', 12, INK, 'middle')
    # right: from the side, the hemisphere; each point at height sqrt(1 - u)
    hx, hy, H = 560, 250, 170
    s.line(hx - H - 10, hy, hx + H + 10, hy, col=INK)
    s.parts.append(f'<path d="M {hx - H} {hy} A {H} {H} 0 0 1 {hx + H} {hy}" fill="none" stroke="{SOFT}" stroke-width="1"/>')
    for i in range(k):                 # seen from the side: only the points of the two slices in the picture's plane,
        u = (i + 0.5) / k              # each at distance sqrt(u) from N's foot and height sqrt(1 - u): on the arc
        for side in (-1, 1):
            x = side * math.sqrt(u)
            z = math.sqrt(1 - u)
            s.parts.append(f'<circle cx="{hx + x * H:.1f}" cy="{hy - z * H:.1f}" r="2.4" fill="{BLUE}"/>')
            s.parts.append(f'<line x1="{hx + x * H:.1f}" y1="{hy}" x2="{hx + x * H:.1f}" y2="{hy - z * H:.1f}" stroke="{SOFT}" stroke-width="0.6" stroke-dasharray="2 3"/>')
    s.text(hx, hy + 22, 'from the side, one slice each way: each point lifted straight up', 12, INK, 'middle')
    s.arrow(hx, hy, hx, hy - H - 18)
    s.text(hx + 6, hy - H - 10, 'N', 12, INK)
    s.text(20, 292, 'Lifted, the points crowd towards N and thin out towards the horizon, as the cosine does:', 12, INK)
    s.text(20, 310, 'their plain average is the cosine-weighted one.', 12, INK)
    return s.html()


def mirror():
    """Step 5: R = reflect(-V, N), at the same angle to N as V."""
    s = Svg(760, 250, 'l40-mirror')
    s.text(20, 22, 'the mirror: the eye\'s ray, -V, bounces off at the same angle to N, and R is where it goes', 13, INK, bold=True)
    cx, cy = 380, 200
    s.line(160, cy, 600, cy, col=INK)
    s.text(610, cy + 4, 'the surface', 11, SOFT)
    def at(deg, length):
        a = math.radians(deg)
        return cx + length * math.cos(a), cy - length * math.sin(a)
    ex, ey = at(140, 160)
    s.arrow(ex, ey, cx, cy)
    s.text(ex - 6, ey - 18, 'the eye\'s ray, -V', 12, INK, 'end')
    s.text(ex - 6, ey - 2, '(V points back along it, to the eye)', 11, SOFT, 'end')
    rx, ry = at(40, 160)
    s.arrow(cx, cy, rx, ry)
    s.text(rx + 8, ry - 4, 'R, where the ray goes', 12, BLUE)
    nx, ny = at(90, 130)
    s.arrow(cx, cy, nx, ny)
    s.text(nx + 6, ny + 4, 'N', 12, INK)
    def arc(d1, d2, r):
        (ax, ay), (bx, by) = at(d1, r), at(d2, r)
        s.parts.append(f'<path d="M {ax:.1f} {ay:.1f} A {r} {r} 0 0 0 {bx:.1f} {by:.1f}" fill="none" stroke="{RED}" stroke-width="1.5"/>')
        mx, my = at((d1 + d2) / 2, r + 14)
        s.text(mx, my + 4, 'θ', 12, RED, 'middle')
    arc(40, 90, 70)
    arc(90, 140, 70)
    s.text(20, 236, 'R makes the same angle θ with N as V does, on the other side; F, Schlick\'s function of N · V = cos θ, is the share.', 12, INK)
    return s.html()
