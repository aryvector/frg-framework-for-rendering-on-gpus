"""Lesson 92's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l92-route')
    boxes = [(190, ['Steps 1 to 6', 'the costs'], 'purple'), (90, ['Step 7', 'the file'], 'grey'),
             (130, ['Step 8', 'the counts'], 'blue'), (130, ['Step 9', 'the ratios'], 'green'),
             (110, ['Step 10', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def reuse():
    """Step 1: the same four quads, drawn by the classic pipeline and by two meshlets."""
    s = Svg(760, 300, 'l92-reuse')
    s.text(20, 18, 'four quads, ten vertices: who makes vertices 4 and 5?', 12, INK, bold=True)

    def strip(x0, y0, w, cols):
        for q in range(4):
            s.parts.append(f'<rect x="{x0 + q * w}" y="{y0}" width="{w}" height="50" fill="{cols[q]}" stroke="#2D3748" '
                           f'stroke-width="1.2"/>')
            s.line(x0 + (q + 1) * w, y0 + 50, x0 + q * w, y0, col='#2D3748')
        for v in range(5):
            for r, yy in enumerate((y0 + 50, y0)):
                n = 2 * v + r
                hot = n in (4, 5)
                s.parts.append(f'<circle cx="{x0 + v * w}" cy="{yy}" r="9" fill="{"#FEEBC8" if hot else "#FFFFFF"}" '
                               f'stroke="#2D3748" stroke-width="1.2"/>')
                s.text(x0 + v * w, yy + 4, str(n), 10, INK, 'middle')

    s.text(20, 48, 'classic pipeline', 12, INK, bold=True)
    strip(30, 70, 70, ['#EDF2F7'] * 4)
    lines = ['one indexed draw; a vertex the vertex shader', 'has just made can be used again for a repeated',
             'index: 4 and 5 are made once, or more often,', 'as the implementation keeps them (Step 2:',
             '5737 vertices made for the grid\'s 4225)']
    for k, t in enumerate(lines):
        s.text(20, 160 + k * 18, t, 11, INK)
    s.text(400, 48, 'mesh pipeline, cut at 4 triangles', 12, INK, bold=True)
    strip(410, 70, 70, ['#BEE3F8', '#BEE3F8', '#C6F6D5', '#C6F6D5'])
    lines = ['meshlet 0 lists vertices 0 to 5, meshlet 1 lists', '4 to 9; each workgroup makes every vertex on its',
             'own list: 4 and 5 are made twice, 12 for 10', '', 'nothing a workgroup made is used by another']
    for k, t in enumerate(lines):
        if t:
            s.text(400, 160 + k * 18, t, 11, INK)
    s.text(20, 285, 'amber: the vertices both halves of the cut use', 11, SOFT)
    return s.html()


def _cut(indices, max_v, max_t):
    """Lesson 91's cut, triangle by triangle: the meshlet each triangle went to."""
    owner, local, vcount, tcount, current = [], set(), 0, 0, 0
    for t in range(0, len(indices), 3):
        tri = indices[t:t + 3]
        fresh = len({v for v in tri if v not in local})
        if vcount + fresh > max_v or tcount + 1 > max_t:
            current, local, vcount, tcount = current + 1, set(), 0, 0
        for v in tri:
            if v not in local:
                local.add(v)
                vcount += 1
        tcount += 1
        owner.append(current)
    return owner


def _grid(tiled, n=64):
    order = []
    if not tiled:
        order = [(x, y) for y in range(n) for x in range(n)]
    else:
        for ty in range(0, n, 7):
            for tx in range(0, n, 7):
                order += [(x, y) for y in range(ty, min(ty + 7, n)) for x in range(tx, min(tx + 7, n))]
    idx = []
    for x, y in order:
        a = y * (n + 1) + x
        idx += [a, a + n + 1, a + 1, a + 1, a + n + 1, a + n + 2]
    return order, idx


def cuts():
    """Steps 2 and 3: the 64 x 64 grid's meshlets, each a colour, cut in row order and in tiles (make.out 4, 15)."""
    s = Svg(760, 350, 'l92-cuts')
    s.text(20, 18, 'the grid\'s 4096 quads, each coloured by the meshlet the cut put it in', 12, INK, bold=True)
    palette = ['#BEE3F8', '#C6F6D5', '#FEEBC8', '#E9D8FD', '#FED7D7', '#EDF2F7']
    for panel, (tiled, x0, title, line) in enumerate([(False, 40, 'triangles in rows', 4),
                                                      (True, 420, 'the same triangles in tiles of 7 x 7', 15)]):
        order, idx = _grid(tiled)
        owner = _cut(idx, 64, 124)
        count = owner[-1] + 1
        assert str(count) in OUT[line - 1], (count, OUT[line - 1])
        c = 4
        y0 = 40
        # one rectangle per run of quads in a row with the same meshlet, so the figure stays small
        quad_owner = {}
        for k, (x, y) in enumerate(order):
            quad_owner[(x, y)] = owner[2 * k]
        for y in range(64):
            x = 0
            while x < 64:
                m = quad_owner[(x, y)]
                e = x
                while e + 1 < 64 and quad_owner[(e + 1, y)] == m:
                    e += 1
                s.parts.append(f'<rect x="{x0 + x * c}" y="{y0 + (63 - y) * c}" width="{(e - x + 1) * c}" height="{c}" '
                               f'fill="{palette[m % len(palette)]}" shape-rendering="crispEdges"/>')
                x = e + 1
        s.parts.append(f'<rect x="{x0}" y="{y0}" width="{64 * c}" height="{64 * c}" fill="none" stroke="#2D3748" stroke-width="1"/>')
        s.text(x0 + 128, y0 + 64 * c + 18, f'{title}: {count} meshlets', 12, INK, 'middle', bold=True)
    s.text(40, 342, 'rows: runs one quad high, the first 31 quads long; tiles: the first meshlet one tile of 7 x 7 quads', 11, INK)
    return s.html()


def lanes():
    """Steps 5 and 8: lanes launched for a meshlet, a pass of 32 at a time."""
    s = Svg(760, 236, 'l92-lanes')
    s.text(20, 18, 'a workgroup of 32 invocations makes a meshlet\'s vertices, 32 at a time', 12, INK, bold=True)
    rows = [('one cube: 24 vertices', [24], '24 of 32 lanes: 75%'),
            ('40 vertices', [32, 8], '40 of 64 lanes: two passes, the second mostly idle'),
            ('64 vertices (most of the grid\'s)', [32, 32], '64 of 64 lanes: both passes full')]
    for r, (name, passes, note) in enumerate(rows):
        y = 40 + r * 56
        s.text(20, y + 14, name, 11, INK, bold=True)
        for p, used in enumerate(passes):
            x = 250 + p * 200
            for lane in range(32):
                col = '#2B6CB0' if lane < used else '#EDF2F7'
                s.parts.append(f'<rect x="{x + lane * 6}" y="{y}" width="5" height="18" fill="{col}" stroke="#718096" '
                               f'stroke-width="0.5"/>')
        s.text(250, y + 36, note, 11, INK)
    s.text(20, 226, 'blue: a lane with a vertex to make; grey: a lane launched with none. Each meshlet starts its own passes.',
           11, SOFT)
    return s.html()
