"""Lesson 137's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l137-route')
    boxes = [(132, ['Steps 1 to 7', 'measured'], 'purple'), (74, ['Step 8', 'the files'], 'grey'),
             (210, ['Steps 9 to 12', 'App A: a gold ball'], 'blue'),
             (230, ['Steps 13 to 17', 'App B: a sunset sky'], 'green'), (66, ['Step 18', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def lobe():
    """Step 1: where the integrand is, and where each half's directions go."""
    s = Svg(760, 330, 'l137-lobe')
    s.text(20, 18, 'the angle from the normal, 0 to 90 degrees; 16 draws of each kind, evenly spaced', 12, INK, bold=True)
    x0, w = 120, 600
    def X(deg): return x0 + deg / 90.0 * w
    # The integrand f x L x cos, over its peak, as a curve.
    y0, h = 150, 100
    pts = []
    for i in range(0, 181):
        deg = i / 2.0
        c = math.cos(math.radians(deg))
        pts.append((X(deg), y0 - h * c ** 66))
    s.path('M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts), arrow=False)
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    for deg in (0, 15, 30, 45, 60, 75, 90):
        s.line(X(deg), y0, X(deg), y0 + 4, col=SOFT)
        s.text(X(deg), y0 + 16, f'{deg}', 10, SOFT, 'middle')
    s.text(20, y0 - h + 10, 'f x L_i x cos', 11, BLUE)
    s.text(20, y0 - h + 24, 'cos(theta)^66', 11, BLUE)
    half = math.degrees(math.acos(0.5 ** (1 / 66)))
    s.text(X(half) + 8, y0 - h / 2, f'half its peak at {half:.1f} degrees', 11, BLUE)
    rows = [('cosine-weighted', RED, [math.degrees(math.acos(math.sqrt(1 - (i + 0.5) / 16))) for i in range(16)]),
            ('from the lobe', GREEN, [math.degrees(math.acos(((i + 0.5) / 16) ** (1 / 65))) for i in range(16)])]
    for k, (name, col, degs) in enumerate(rows):
        y = 200 + k * 40
        s.text(20, y + 4, name, 11, col, bold=True)
        s.line(x0, y, x0 + w, y, col=SOFT)
        for d in degs:
            s.line(X(d), y - 8, X(d), y + 8, col=col)
    s.text(20, 300, 'Within 15 degrees comes 90% of the light the floor sends up: 1 cosine-weighted draw of 16 lands there,', 11, INK)
    s.text(20, 318, '14 of 16 from the lobe. Each kind is weighed by its own pdf, so both average the same.', 11, INK)
    return s.html()


def weights():
    """Step 2: what one sample brings back in each half."""
    s = Svg(760, 200, 'l137-weights')
    s.box(20, 20, 350, 120, ['cosine-weighted: pdf cos(theta) / pi', 'one sample: 0.25 x 66 / 2 x cos(theta)^65',
                             '8.25 straight up, 0.14 at 20 degrees off', 'spread 0.985 a sample'], 'red', 12, bold_first=True)
    s.box(390, 20, 350, 120, ['from the lobe: pdf 65 / (2 pi) cos(theta)^64', 'one sample: 0.25 x 66 / 65 x cos(theta)^2',
                              '0.236 to 0.254, nine times in ten', 'spread 0.0074 a sample'], 'green', 12, bold_first=True)
    s.text(20, 168, 'Both average 0.2463. The pdf on the right follows the BRDF, so the BRDF over the pdf is nearly constant:', 12, INK)
    s.text(20, 188, 'a sample can only stray as far as what the pdf left out, here cos(theta)^2.', 12, INK)
    return s.html()


def ggx():
    """Steps 5 and 12: the lobe's draw. A facet normal h from D x cos, the light's direction the eye's reflected about it."""
    s = Svg(760, 300, 'l137-ggx')
    cx, cy, r = 190, 240, 170
    s.path(f'M{cx - r},{cy} A{r},{r} 0 0 1 {cx + r},{cy}', arrow=False)
    s.line(cx - r - 10, cy, cx + r + 10, cy, col=SOFT)
    s.text(cx + r + 14, cy + 4, 'the surface', 10, SOFT)
    def at(deg, length):
        a = math.radians(deg)
        return cx + length * math.sin(a), cy - length * math.cos(a)
    nx, ny = at(0, r)
    s.arrow(cx, cy, nx, ny)
    s.text(nx + 6, ny + 4, 'n', 12, INK, bold=True)
    vx, vy = at(-50, r)
    s.arrow(cx, cy, vx, vy)
    s.text(vx - 22, vy, 'v', 12, BLUE, bold=True)
    hx, hy = at(12, r * 0.8)
    s.arrow(cx, cy, hx, hy)
    s.text(hx + 6, hy, 'h', 12, GREEN, bold=True)
    lx, ly = at(74, r)
    s.arrow(cx, cy, lx, ly)
    s.text(lx + 6, ly, 'l = reflect(-v, h)', 12, RED, bold=True)
    s.text(cx - 60, cy - 70, '62 degrees', 10, SOFT)
    s.text(cx + 40, cy - 70, '62 degrees', 10, SOFT)
    s.box(400, 20, 340, 64, ['1. draw h from D(h) cos(theta_h)', 'cos(theta_h) = sqrt((1 - u) / (1 + (a^2 - 1) u))'], 'green', 12, bold_first=True)
    s.box(400, 96, 340, 64, ['2. reflect the eye about h', 'l is as far past h as v is before it'], 'red', 12, bold_first=True)
    s.box(400, 172, 340, 64, ['3. its pdf, of l, not of h', 'D(h) cos(theta_h) / (4 (v . h))'], 'purple', 12, bold_first=True)
    s.text(400, 262, 'A small turn of h turns l twice as far, over a patch 4 (v . h)', 11, INK)
    s.text(400, 280, 'times larger: the pdf of l is the pdf of h spread over that patch.', 11, INK)
    return s.html()


def mapdraw():
    """Steps 5, 15 and 17: a direction drawn from the map: a row by the rows' prefix sum, then a column by that row's."""
    s = Svg(760, 280, 'l137-mapdraw')
    s.text(20, 18, 'the rows\' prefix sum (rows 0 to 127, the zenith on the left), as share.out works it out', 12, INK, bold=True)
    x0, w, y0, h = 60, 640, 130, 90
    pts = [(0, 0.0), (25, 0.053), (50, 0.241), (51, 0.253), (52, 0.299), (53, 0.363), (54, 0.436), (55, 0.519),
           (56, 0.594), (57, 0.661), (58, 0.711), (59, 0.726), (60, 0.741), (63, 0.793), (64, 0.798), (96, 0.943),
           (127, 1.0)]
    def X(row): return x0 + row / 127.0 * w
    def Y(v): return y0 - v * h
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - h, col=SOFT)
    s.path('M' + ' L'.join(f'{X(r):.1f},{Y(v):.1f}' for r, v in pts), arrow=False)
    for r in (0, 54, 64, 127):
        s.text(X(r), y0 + 16, f'row {r}', 10, SOFT, 'middle')
    s.text(x0 - 6, Y(1.0) + 4, '1', 10, SOFT, 'end')
    s.text(x0 - 6, Y(0.0) + 4, '0', 10, SOFT, 'end')
    s.line(x0, Y(0.4), X(54), Y(0.4), dashed=True, col=RED)
    s.line(X(54), Y(0.4), X(54), y0, dashed=True, col=RED)
    s.text(x0 + 8, Y(0.4) - 6, 'u = 0.4', 11, RED)
    s.text(X(54) + 8, Y(0.3), 'the first entry above u: row 54, one of the sun\'s', 11, RED)
    s.text(X(64) + 6, Y(0.83) - 8, 'row 64 on: the ground, 0.207 of the total', 10, SOFT)
    s.box(20, 170, 230, 92, ['1. a row', 'the first row whose prefix sum', 'is above a number u1'], 'blue', 12, bold_first=True)
    s.box(265, 170, 230, 92, ['2. a column of that row', 'the same search in its own', 'prefix sum, with u2'], 'green', 12, bold_first=True)
    s.box(510, 170, 230, 92, ['3. a point of the texel, its pdf', 'weight / total x 256 x 128', 'over 2 pi^2 sin(theta)'], 'purple', 12, bold_first=True)
    s.arrow(250, 216, 263, 216)
    s.arrow(495, 216, 508, 216)
    return s.html()
