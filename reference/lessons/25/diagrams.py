"""Lesson 25's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, LIT, EDGE, RED = '#2D3748', '#A0AEC0', '#90CDF4', '#F6AD55', '#C53030'
HERE = Path(__file__).resolve().parent


def route():
    s = Svg(760, 92, 'l25-route')
    s.box(10, 22, 140, 50, ['Steps 1 to 9', 'the rules, measured'], 'purple', 11, bold_first=True)
    s.arrow(151, 47, 161, 47)
    s.box(162, 22, 116, 50, ['Steps 10 to 12', 'files, a feature'], 'blue', 11, bold_first=True)
    s.arrow(279, 47, 289, 47)
    s.box(290, 22, 130, 50, ['Steps 13 to 15', 'which samples'], 'blue', 11, bold_first=True)
    s.arrow(421, 47, 431, 47)
    s.box(432, 22, 96, 50, ['Step 16', 'locations'], 'blue', 11, bold_first=True)
    s.arrow(529, 47, 539, 47)
    s.box(540, 22, 128, 50, ['Steps 17 and 18', 'depth bias'], 'blue', 11, bold_first=True)
    s.arrow(669, 47, 679, 47)
    s.box(680, 22, 70, 50, ['Step 19', 'all pass'], 'green', 11, bold_first=True)
    return s.html()


def _grid(s, ox, oy, n, cell, fill_of, ring_of=lambda x, y: False):
    """n by n pixels, each centre a dot; fill_of(x, y) gives a pixel's fill, ring_of whether its centre gets a ring."""
    for y in range(n):
        for x in range(n):
            s.parts.append(f'<rect x="{ox + x * cell}" y="{oy + y * cell}" width="{cell}" height="{cell}" fill="{fill_of(x, y)}" '
                           f'stroke="{SOFT}" stroke-width="1"/>')
            cx, cy = ox + (x + 0.5) * cell, oy + (y + 0.5) * cell
            s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="2.2" fill="{INK}"/>')
            if ring_of(x, y):
                s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="6" fill="none" stroke="#9C4221" stroke-width="1.6"/>')
    for k in range(n):
        s.text(ox + (k + 0.5) * cell, oy - 6, str(k), 10, '#718096', 'middle')
        s.text(ox - 9, oy + (k + 0.5) * cell + 4, str(k), 10, '#718096', 'middle')


def _tri(s, ox, oy, cell, pts, col=RED, width=2):
    p = ' '.join(f'{ox + x * cell},{oy + y * cell}' for x, y in pts)
    s.parts.append(f'<polygon points="{p}" fill="none" stroke="{col}" stroke-width="{width}"/>')


def coverage():
    """The triangle (2.5, 2.5), (10.5, 2.5), (2.5, 10.5): what each centre is, and what the GPU lit."""
    s = Svg(760, 436, 'l25-coverage')
    s.text(20, 20, 'the triangle (2.5, 2.5), (10.5, 2.5), (2.5, 10.5): pixel centres lie on all three of its edges', 13, INK, bold=True)
    cell, n = 26, 12
    def kind(x, y):
        if x < 2 or y < 2 or x + y > 12: return 'out'
        return 'edge' if (x == 2 or y == 2 or x + y == 12) else 'in'
    for ox, title, lit in [(50, 'ClassifySample: inside (blue), on an edge (amber)', False),
                           (430, 'what the course\'s GPU lit (blue)', True)]:
        oy = 72
        if lit:
            fill = lambda x, y: LIT if kind(x, y) == 'in' or (kind(x, y) == 'edge' and x + y < 12) else '#FFFFFF'
            ring = lambda x, y: kind(x, y) == 'edge' and x + y == 12
        else:
            fill = lambda x, y: LIT if kind(x, y) == 'in' else EDGE if kind(x, y) == 'edge' else '#FFFFFF'
            ring = lambda x, y: False
        _grid(s, ox, oy, n, cell, fill, ring)
        _tri(s, ox, oy, cell, [(2.5, 2.5), (10.5, 2.5), (2.5, 10.5)])
        s.text(ox - 20, 48, title, 12, INK, bold=True)
    s.text(20, 410, 'Right: the top edge (row 2) and the left edge (column 2) are lit; the centres on the long edge (ringed) are not.',
           11, INK)
    s.text(20, 426, '21 centres inside, 24 on an edge; the GPU lit 36: the 21, and the 15 on the top and left edges.', 11, INK)
    return s.html()


def snap():
    """A ruler of subpixel steps round x = 2.5: where 2.501, 2.5 + 1/512 and 2.503 land."""
    s = Svg(760, 210, 'l25-snap')
    s.text(20, 20, 'the subpixel grid round x = 2.5, with 8 bits: a step is 1/256 of a pixel, about 0.0039', 13, INK, bold=True)
    x0, step, base = 80, 150, 639           # 639/256 at x0; 4 steps shown
    y = 110
    s.line(x0 - 30, y, x0 + 4 * step + 30, y, col=INK)
    for k in range(5):
        x = x0 + k * step
        s.line(x, y - 10, x, y + 10, col=INK)
        s.text(x, y + 28, f'{base + k} / 256', 11, INK, 'middle')
        s.text(x, y + 44, f'{(base + k) / 256:.5f}', 10, '#718096', 'middle')
    s.text(x0 + step, y - 66, 'the centre of column 2', 11, '#2B6CB0', 'middle')
    s.parts.append(f'<circle cx="{x0 + step}" cy="{y}" r="5" fill="#2B6CB0"/>')
    for value, label, dy, col in [(2.501, '2.501', -34, RED), (2.5 + 0.5 / 256, '2.5 + 1/512', 62, '#9C4221'), (2.503, '2.503', -34, RED)]:
        x = x0 + (value * 256 - base) * step
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y}" r="3.5" fill="{col}"/>')
        s.text(x, y + dy, label, 11, col, 'middle')
    s.path(f'M{x0 + 1.256 * step:.1f},{y - 8} Q{x0 + 1.13 * step:.1f},{y - 36} {x0 + step + 6},{y - 12}')
    s.path(f'M{x0 + 1.768 * step:.1f},{y - 8} Q{x0 + 1.9 * step:.1f},{y - 36} {x0 + 2 * step - 6},{y - 12}')
    s.text(20, 196, 'Each lands on the nearest step: 2.501 on 640, the centre itself; 2.503 on 641. 2.5 + 1/512 is half-way: '
           'the course\'s GPU took 640.', 11, INK)
    return s.html()


def edge():
    """The edge function's sign round an edge from a to b, y down."""
    s = Svg(760, 250, 'l25-edge')
    s.text(20, 20, 'E(a, b, p) = (b.x - a.x)(p.y - a.y) - (b.y - a.y)(p.x - a.x), with y running down the screen', 13, INK, bold=True)
    ax, ay, bx, by = 140, 150, 520, 90
    s.parts.append(f'<polygon points="60,{ay + (ay - by) * 80 / (bx - ax)} 700,{by - (ay - by) * 180 / (bx - ax)} 700,230 60,230" '
                   f'fill="#C6F6D5" opacity="0.7"/>')
    s.line(60, ay + (ay - by) * 80 / (bx - ax), 700, by - (ay - by) * 180 / (bx - ax), col=SOFT, dashed=True)
    s.arrow(ax, ay, bx, by)
    for x, y, t in [(ax, ay, 'a'), (bx, by, 'b')]:
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="4" fill="{INK}"/>')
        s.text(x - 4, y - 10, t, 13, INK, 'end', bold=True)
    for x, y, t, col in [(420, 190, 'E > 0: a, b, p clockwise', '#2F855A'), (300, 70, 'E < 0: counter-clockwise', RED),
                         (610, 76, 'E = 0', INK)]:
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="4" fill="{col}"/>')
        s.text(x + 10, y - 10 if t == 'E = 0' else y + 4, t, 12, col)
    s.text(20, 244, 'Green: the side where E is positive. A clockwise triangle has every vertex on that side of the other two\'s edge.',
           11, INK)
    return s.html()


def topleft():
    """Top and left edges of a clockwise triangle, and two triangles sharing an edge in opposite directions."""
    s = Svg(760, 300, 'l25-topleft')
    s.text(20, 20, 'the top-left rule: a sample on an edge is covered only by a triangle for which that edge is top or left', 13, INK,
           bold=True)
    # left panel: one triangle, clockwise on the screen (y down)
    a, b, c = (130, 70), (350, 70), (130, 250)
    def edge_arrow(p, q, label, col, lx, ly, anchor='middle'):
        s.parts.append(f'<line x1="{p[0]}" y1="{p[1]}" x2="{q[0]}" y2="{q[1]}" stroke="{col}" stroke-width="3" '
                       f'marker-end="url(#ah-l25-topleft)"/>')
        s.text(lx, ly, label, 12, col, anchor)
    edge_arrow(a, b, 'top: level, runs right', '#2B6CB0', 240, 60)
    edge_arrow(b, c, 'runs down: neither', RED, 252, 172, 'start')
    edge_arrow(c, a, 'left: runs up', '#2B6CB0', 122, 164, 'end')
    # right panel: two triangles sharing an edge
    p, q, r, t = (430, 70), (690, 70), (430, 250), (690, 250)
    s.parts.append(f'<polygon points="{p[0]},{p[1]} {q[0]},{q[1]} {r[0]},{r[1]}" fill="#BEE3F8" opacity="0.6"/>')
    s.parts.append(f'<polygon points="{q[0]},{q[1]} {t[0]},{t[1]} {r[0]},{r[1]}" fill="#FEEBC8" opacity="0.7"/>')
    s.parts.append(f'<line x1="{q[0] - 8}" y1="{q[1] + 12}" x2="{r[0] + 8}" y2="{r[1] - 12}" stroke="{RED}" stroke-width="2.5" '
                   f'marker-end="url(#ah-l25-topleft)"/>')
    s.parts.append(f'<line x1="{r[0] + 22}" y1="{r[1] - 2}" x2="{q[0] - 2}" y2="{q[1] + 22}" stroke="#2B6CB0" stroke-width="2.5" '
                   f'marker-end="url(#ah-l25-topleft)"/>')
    s.text(446, 88, 'blue triangle: the shared', 11, INK)
    s.text(446, 102, 'edge runs down (red arrow):', 11, INK)
    s.text(446, 116, 'not covered', 11, INK)
    s.text(674, 214, 'amber triangle: it runs up', 11, INK, 'end')
    s.text(674, 228, '(blue arrow), a left edge:', 11, INK, 'end')
    s.text(674, 242, 'covered', 11, INK, 'end')
    s.text(20, 290, 'Both are clockwise, so the shared edge runs opposite ways in the two: exactly one covers a sample on it.', 11, INK)
    return s.html()


def covers():
    """TopLeftCovers: the area first, then a loop over the three edges."""
    s = Svg(760, 620, 'l25-covers')
    x0, w, size = 120, 400, 12
    def bh(n): return 16 + (size + 4) * n
    rows = [('grey', ['TopLeftCovers(triangle, x, y, bits)', 'the three vertices and the sample put onto the grid'], True),
            ('amber', ['does the triangle have any area?', 'the edge function of its own three vertices'], True),
            ('blue', ['make it clockwise', 'if its vertices run the other way, turn it round'], False),
            ('blue', ['each edge in turn', "the sample's edge function for that edge"], True),
            ('amber', ['is the sample outside this edge?', 'its edge function below 0'], True),
            ('amber', ['on this edge, and the edge not top or left?', 'an edge this triangle does not keep'], True),
            ('green', ['covered', 'inside every edge, or on kept edges only'], True)]
    ys, y = [], 14
    for col, lines, bold in rows:
        ys.append(y)
        y += bh(len(lines)) + 34
    for i, (col, lines, bold) in enumerate(rows):
        s.box(x0, ys[i], w, bh(len(lines)), lines, col, size, bold_first=bold)
        if i + 1 < len(rows):
            s.arrow(x0 + w / 2, ys[i] + bh(len(lines)), x0 + w / 2, ys[i + 1] - 2)
    mid = lambda i: ys[i] + bh(len(rows[i][1])) / 2
    bottom = lambda i: ys[i] + bh(len(rows[i][1]))
    sx, sw = 580, 160
    for i, words in [(1, ['not covered', 'no area: nothing']), (4, ['not covered']), (5, ['not covered'])]:
        sy = mid(i) - bh(len(words)) / 2
        s.box(sx, sy, sw, bh(len(words)), words, 'red', size)
        s.arrow(x0 + w, mid(i), sx - 2, mid(i))
        s.text(x0 + w + (sx - x0 - w) / 2, mid(i) - 6, 'no' if i == 1 else 'yes', 12, INK, 'middle')
    s.text(x0 + w / 2 + 8, bottom(1) + 21, 'yes', 12, INK)
    s.text(x0 + w / 2 + 8, bottom(4) + 21, 'no', 12, INK)
    s.text(x0 + w / 2 + 8, bottom(5) + 21, 'no, after the third edge', 12, INK)
    lane = x0 - 24
    s.path(f'M{x0},{mid(5)} L{lane},{mid(5)} L{lane},{mid(3)} L{x0 - 2},{mid(3)}')
    s.text(lane - 6, (mid(3) + mid(5)) / 2, 'no: next edge', 12, INK, 'end')
    s.text(20, 610, 'ClassifySample is the same walk without the last question: outside an edge is Outside, on one makes it OnEdge.', 11, INK)
    return s.html()


def samples():
    """The standard sample locations for 1, 2, 4, 8 and 16 samples."""
    s = Svg(760, 230, 'l25-samples')
    s.text(20, 20, 'the standard sample locations: (0, 0) is the pixel\'s top-left corner, (1, 1) its bottom-right', 13, INK, bold=True)
    table = {
        1: [(0.5, 0.5)],
        2: [(0.75, 0.75), (0.25, 0.25)],
        4: [(0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875)],
        8: [(0.5625, 0.3125), (0.4375, 0.6875), (0.8125, 0.5625), (0.3125, 0.1875), (0.1875, 0.8125), (0.0625, 0.4375),
            (0.6875, 0.9375), (0.9375, 0.0625)],
        16: [(0.5625, 0.5625), (0.4375, 0.3125), (0.3125, 0.625), (0.75, 0.4375), (0.1875, 0.375), (0.625, 0.8125),
             (0.8125, 0.6875), (0.6875, 0.1875), (0.375, 0.875), (0.5, 0.0625), (0.25, 0.125), (0.125, 0.75), (0.0, 0.5),
             (0.9375, 0.25), (0.875, 0.9375), (0.0625, 0.0)],
    }
    size, gap, oy = 128, 22, 50
    for i, (n, pts) in enumerate(table.items()):
        ox = 20 + i * (size + gap)
        s.parts.append(f'<rect x="{ox}" y="{oy}" width="{size}" height="{size}" fill="#FFFFFF" stroke="{INK}" stroke-width="1.5"/>')
        for k in range(1, 16):
            s.line(ox + k * size / 16, oy, ox + k * size / 16, oy + size, col='#EDF2F7')
            s.line(ox, oy + k * size / 16, ox + size, oy + k * size / 16, col='#EDF2F7')
        for j, (x, y) in enumerate(pts):
            cx, cy = ox + x * size, oy + y * size
            s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="4" fill="#2B6CB0"/>')
            if n <= 4:
                s.text(cx + 6, cy + 4, str(j), 10, INK)
        s.text(ox + size / 2, oy + size + 22, f'{n} sample{"s" if n > 1 else ""}', 12, INK, 'middle', bold=True)
    s.text(20, 222, 'Every location is a multiple of 1/16 (the light grid), so it is exact on a subpixel grid of 4 bits or more.', 11, INK)
    return s.html()


def _section(title):
    lines = (HERE / 'renders' / 'make.out').read_text().splitlines()
    i = next(k for k, l in enumerate(lines) if l.startswith('== ' + title))
    out = []
    for l in lines[i + 1:]:
        if l.startswith('=='): break
        out.append(l)
    return out


def decal():
    """The decal's depth minus the wall's, measured, at each centre the decal covers."""
    rows = _section("the decal's depth minus the wall's")
    values = [float(v) for l in rows if not l.strip().startswith('below') for v in l.split()]
    s = Svg(760, 280, 'l25-decal')
    s.text(20, 20, 'measured: the decal\'s depth minus the wall\'s, at each of the centres the decal covers (steps of 2^-24)', 13, INK,
           bold=True)
    ox, oy, w, h = 70, 50, 660, 170
    lo, hi = min(values + [-1.0]) - 0.5, max(values + [1.0]) + 0.5
    ymap = lambda v: oy + (hi - v) / (hi - lo) * h
    s.parts.append(f'<rect x="{ox}" y="{ymap(0)}" width="{w}" height="{oy + h - ymap(0)}" fill="#C6F6D5" opacity="0.6"/>')
    s.line(ox, ymap(0), ox + w, ymap(0), col=INK)
    s.line(ox, oy, ox, oy + h, col=SOFT)
    for v in range(math.ceil(lo), math.floor(hi) + 1):
        s.text(ox - 8, ymap(v) + 4, f'{v:g}', 10, '#718096', 'end')
    for i, v in enumerate(values):
        x = ox + (i + 0.5) * w / len(values)
        col = '#2F855A' if v < 0 else RED if v > 0 else INK
        s.parts.append(f'<circle cx="{x:.1f}" cy="{ymap(v):.1f}" r="3.5" fill="{col}"/>')
    below = sum(v < 0 for v in values)
    s.text(ox + 8, oy + h - 8, 'below 0: the decal is nearer, and wins with LESS', 11, '#2F855A')
    above = sum(v > 0 for v in values)
    s.text(20, 244, f'{len(values)} centres, in row order: {below} below 0, {len(values) - below - above} at 0 and {above} above, '
           'where the wall stays. The same plane, but different vertices,', 11, INK)
    s.text(20, 260, 'each rounded to a float and interpolated on its own. A bias of -1 x r moves every dot down a step: the decal '
           'then wins at all 45.', 11, INK)
    return s.html()


def rfloat():
    """r for D32_SFLOAT against depth: a staircase, halving with each power of two."""
    s = Svg(760, 268, 'l25-rfloat')
    s.text(20, 20, 'r, the step depthBiasConstantFactor counts in: D32_SFLOAT against depth, and the fixed-point formats', 13, INK,
           bold=True)
    ox, oy, w, h = 80, 50, 600, 150
    xs = lambda z: ox + z * w                       # depth 0 to 1 across
    levels = [(-27, 1 / 16, 1 / 8), (-26, 1 / 8, 1 / 4), (-25, 1 / 4, 1 / 2), (-24, 1 / 2, 1.0)]
    ymap = lambda e: oy + h - (e + 28) / 5 * h      # 2^-28 at the bottom, 2^-23 at the top
    s.line(ox, oy + h, ox + w, oy + h, col=SOFT)
    s.line(ox, oy, ox, oy + h, col=SOFT)
    for e in range(-28, -22):
        s.text(ox - 8, ymap(e) + 4, f'2^{e}', 10, '#718096', 'end')
    for e, a, b in levels:
        s.line(xs(a), ymap(e), xs(b), ymap(e), col='#2B6CB0')
        s.parts.append(f'<line x1="{xs(a)}" y1="{ymap(e)}" x2="{xs(b)}" y2="{ymap(e)}" stroke="#2B6CB0" stroke-width="3"/>')
    s.parts.append(f'<line x1="{ox}" y1="{ymap(-24)}" x2="{ox + w}" y2="{ymap(-24)}" stroke="#2F855A" stroke-width="2" stroke-dasharray="5 4"/>')
    s.text(ox + 6, ymap(-24) - 6, 'D24: FRG\'s 2^-24 at every depth, a GPU\'s up to twice it (D16: 2^-16, off the top)', 11, '#2F855A')
    for z in (0, 0.25, 0.5, 1.0):
        s.text(xs(z), oy + h + 16, f'{z:g}', 10, '#718096', 'middle')
    s.text(ox + w / 2, oy + h + 32, 'the triangle\'s largest depth', 11, INK, 'middle')
    s.text(20, 260, 'Blue: 2^(e - 23), e the exponent of the largest depth; it halves with each halving of depth, down to 0 at depth 0.',
           11, INK)
    return s.html()


def slope():
    """m: the length of the slope, or its larger part."""
    s = Svg(760, 210, 'l25-slope')
    s.text(20, 20, 'm, the depth slope: how much depth changes per pixel, at its steepest', 13, INK, bold=True)
    ox, oy, k = 120, 170, 3200                     # 1/32 is 100 px
    dx, dy = 1 / 32, 1 / 64
    s.arrow(ox, oy, ox + dx * k, oy)
    s.arrow(ox + dx * k, oy, ox + dx * k, oy - dy * k)
    s.parts.append(f'<line x1="{ox}" y1="{oy}" x2="{ox + dx * k}" y2="{oy - dy * k}" stroke="{RED}" stroke-width="2.5"/>')
    s.text(ox + dx * k / 2, oy + 18, 'dz/dx = 1/32', 12, INK, 'middle')
    s.text(ox + dx * k + 10, oy - dy * k / 2 + 4, 'dz/dy = 1/64', 12, INK)
    s.text(ox + dx * k / 2 - 20, oy - dy * k / 2 - 10, 'sqrt: 0.0349', 12, RED, 'middle')
    s.text(420, 80, 'm = sqrt(dzdx^2 + dzdy^2) = 0.0349', 12, INK)
    s.text(420, 100, 'or, as Vulkan allows, the larger part:', 12, INK)
    s.text(420, 120, 'max(|dzdx|, |dzdy|) = 0.03125', 12, INK)
    s.text(420, 150, 'The course\'s GPU uses the larger part.', 12, '#2B6CB0')
    return s.html()
