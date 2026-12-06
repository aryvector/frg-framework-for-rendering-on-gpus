"""Lesson 104's figures. Every pixel drawn is worked out here, exactly (fractions), with Step 8's rules, and checked
against renders/make.out where make.out has the number."""
from fractions import Fraction as F
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
HERE = Path(__file__).parent
OUT = (HERE / 'renders' / 'make.out').read_text().splitlines()


def tris():
    """triangles.bin's three triangles, exactly (each float is a fraction): renders/triangles.bin, a copy of Lesson
    103's apps/lesson103/triangles.bin (identical byte for byte), kept here because the old apps/ folder leaves the
    course."""
    data = (HERE / 'renders' / 'triangles.bin').read_bytes()
    v = struct.unpack('18f', data)
    return [[F(v[t * 6 + k]) for k in range(6)] for t in range(3)]


def separated(v, x0, y0, x1, y1, ax, ay):
    """Step 8's Separated, exact: a gap on axis (ax, ay); a touch is not a gap."""
    t = [v[2 * k] * ax + v[2 * k + 1] * ay for k in range(3)]
    s = [x0 * ax + y0 * ay, x1 * ax + y0 * ay, x0 * ax + y1 * ay, x1 * ax + y1 * ay]
    return max(t) < min(s) or max(s) < min(t)


def over(v, x, y):
    x0, y0, x1, y1 = F(x), F(y), F(x + 1), F(y + 1)
    if separated(v, x0, y0, x1, y1, 1, 0) or separated(v, x0, y0, x1, y1, 0, 1):
        return False
    for e in range(3):
        ex, ey = v[(2 * e + 2) % 6] - v[2 * e], v[(2 * e + 3) % 6] - v[2 * e + 1]
        if separated(v, x0, y0, x1, y1, -ey, ex):
            return False
    return True


def inside(v, qx, qy):
    s = [(v[(2 * e + 2) % 6] - v[2 * e]) * (qy - v[2 * e + 1]) - (v[(2 * e + 3) % 6] - v[2 * e + 1]) * (qx - v[2 * e])
         for e in range(3)]
    return all(a >= 0 for a in s) or all(a <= 0 for a in s)


def under(v, x, y):
    return all(inside(v, F(x + i), F(y + j)) for i in (0, 1) for j in (0, 1))


def centre(v, x, y):
    return inside(v, F(2 * x + 1, 2), F(2 * y + 1, 2))


def counts_line(title):
    """The three counts of make.out's line that starts with `title`."""
    line = next(l for l in OUT if l.strip().startswith(title))
    rest = line[line.index('needle'):].replace(',', '').split()
    return [int(rest[1]), int(rest[3]), int(rest[5])]


def touched_only():
    """make.out's list of the pixels a triangle only touches, as (triangle letter, x, y)."""
    at = next(k for k, l in enumerate(OUT) if l.strip().startswith('pixels the triangle only touches'))
    words = ' '.join(OUT[at + 1:at + 3]).split()
    return {(w[0], int(w[2:-1].split(',')[0]), int(w[2:-1].split(',')[1])) for w in words}


def route():
    s = Svg(760, 92, 'l104-route')
    boxes = [(160, ['Steps 1 to 4', 'three rules, measured'], 'purple'), (70, ['Step 5', 'the file'], 'grey'),
             (90, ['Step 6', 'support'], 'blue'), (110, ['Step 7', 'rules, state'], 'blue'),
             (130, ['Step 8', 'the CPU model'], 'green'), (70, ['Step 9', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def modes():
    """Step 1: the pixels each rule covers of Lesson 103's ordinary triangle, drawn pixel by pixel."""
    s = Svg(760, 350, 'l104-modes')
    s.text(20, 18, 'Lesson 103\'s ordinary triangle, (4, 12), (14, 12.5), (6.5, 27), outlined in red. In blue, the pixels', 12, INK, bold=True)
    s.text(20, 36, 'each rule covers. Drawn: columns 2 to 15 and rows 10 to 28 of its 32 x 32 grid, every covered pixel among them.', 11, INK)
    v = tris()[1]
    c, cols, rows = 10, range(2, 16), range(10, 29)
    rules = [('the centre rule', 'the pixel\'s centre inside', centre),
             ('overestimate', 'any part of the pixel, a touch too', over),
             ('underestimate', 'the whole pixel inside', under)]
    seen = []
    for k, (name, words, rule) in enumerate(rules):
        ox, oy = 40 + k * 245, 60
        n = 0
        for y in rows:
            for x in cols:
                on = rule(v, x, y)
                n += on
                fill = COL['blue'][0] if on else '#FFFFFF'
                s.parts.append(f'<rect x="{ox + (x - 2) * c}" y="{oy + (y - 10) * c}" width="{c}" height="{c}" fill="{fill}" '
                               f'stroke="#CBD5E0" stroke-width="0.5"/>')
        pts = ' '.join(f'{ox + float(v[2 * i] - 2) * c:.1f},{oy + float(v[2 * i + 1] - 10) * c:.1f}' for i in range(3))
        s.parts.append(f'<polygon points="{pts}" fill="none" stroke="#C53030" stroke-width="1.4"/>')
        s.text(ox, oy + 19 * c + 22, f'{name}: {n} pixels', 12, INK, bold=True)
        s.text(ox, oy + 19 * c + 40, words, 11, INK)
        seen.append(n)
    # the drawn part holds every pixel the triangle covers, and the counts are make.out's
    whole = [sum(r(v, x, y) for y in range(32) for x in range(32)) for _, _, r in rules]
    assert seen == whole, (seen, whole)
    assert whole == [counts_line('the pixel\'s centre inside')[1], counts_line('overestimate: any part')[1],
                     counts_line('underestimate: the whole pixel')[1]] == [76, 103, 52], whole
    assert all(over(v, x, y) for y in range(32) for x in range(32) if centre(v, x, y))
    s.text(20, 322, 'Step 3 counts these on the CPU. Lesson 103 tested overlap in its shaders, by separating axes;', 11, SOFT)
    s.text(20, 340, 'with the extension, the rasterizer itself covers the pixels. Every blue pixel of the centre rule is blue in overestimate.', 11, SOFT)
    return s.html()


def counts():
    """Step 3: the pixels each rule covers of Lesson 103's three triangles (renders/make.out section 3)."""
    s = Svg(760, 250, 'l104-counts')
    rows = [('centre inside', counts_line('the pixel\'s centre inside'), 'grey'),
            ('underestimate', counts_line('underestimate: the whole pixel'), 'blue'),
            ('by area (Lesson 103)', counts_line('Lesson 103\'s clipping'), 'grey'),
            ('overestimate', counts_line('overestimate: any part'), 'green'),
            ('grown 0.25', counts_line('the same, the pixel grown 0.25'), 'amber'),
            ('grown 0.5', counts_line('the same, the pixel grown 0.5'), 'amber')]
    assert [r[1] for r in rows] == [[7, 76, 0], [0, 52, 0], [38, 96, 29], [43, 103, 32], [56, 115, 48], [71, 130, 58]]
    s.text(170, 18, 'needle', 12, INK, bold=True)
    s.text(370, 18, 'triangle', 12, INK, bold=True)
    s.text(570, 18, 'spike', 12, INK, bold=True)
    for k, (name, vals, col) in enumerate(rows):
        y = 28 + k * 34
        s.text(20, y + 18, name, 12, INK)
        for j, v in enumerate(vals):
            x = 170 + j * 200
            w = v * 1.1
            if v:          # no bar for 0: a thin bar would read as a few pixels
                s.rect(x, y + 4, w, 22, col)
            s.text(x + w + 6, y + 20, str(v), 11, INK)
    return s.html()


def touch():
    """Step 8: the needle's first corner, (2, 3), on the corner of four pixels; the x axis test for two of them."""
    s = Svg(760, 378, 'l104-touch')
    s.text(20, 18, 'The needle starts at (2, 3), the corner of four pixels. Separating axes: a gap separates, a touch does not.', 12, INK, bold=True)
    v = tris()[0]
    only = touched_only()
    c, ox, oy = 50, 40, 64                      # pixels x 0 to 3, y 1 to 4, 50 px each
    P = lambda x, y: (ox + float(x) * c, oy + float(y - 1) * c)  # noqa: E731
    for x in range(4):
        s.text(ox + x * c + c / 2, oy - 8, str(x), 10, SOFT, anchor='middle')
    for y in range(1, 5):
        s.text(ox - 10, oy + (y - 1) * c + c / 2 + 4, str(y), 10, SOFT, anchor='middle')
    for y in range(1, 5):
        for x in range(4):
            covered = over(v, x, y)
            corner = ('n', x, y) in only
            assert covered == (corner or (x, y) in ((2, 3), (3, 3))), (x, y)
            fill = COL['green'][0] if corner else COL['blue'][0] if covered else '#FFFFFF'
            px, py = P(x, y)
            s.parts.append(f'<rect x="{px}" y="{py}" width="{c}" height="{c}" fill="{fill}" stroke="#A0AEC0" stroke-width="0.8"/>')
    assert {(x, y) for (t, x, y) in only if t == 'n' and x < 4 and 1 <= y < 5} == {(1, 2), (2, 2), (1, 3)}
    for (x, y, at, anchor) in ((1, 2, c / 2, 'middle'), (2, 2, c - 3, 'end'), (1, 3, c / 2, 'middle'), (0, 2, 3, 'start')):
        px, py = P(x, y)                         # clear of the dashed square's sides, at x = 0.75 and 2.25
        s.text(px + at, py + c / 2 + 4, f'({x}, {y})', 10, INK, anchor=anchor)
    # the needle, cut at x = 4, the panel's right side
    (ax, ay), (bx, by), (cx, cy) = (v[0], v[1]), (v[2], v[3]), (v[4], v[5])
    cut = lambda qx, qy: (F(4), ay + (qy - ay) * (F(4) - ax) / (qx - ax))  # noqa: E731
    pts = [P(ax, ay), P(*cut(bx, by)), P(*cut(cx, cy))]
    s.parts.append('<polygon points="' + ' '.join(f'{x:.1f},{y:.1f}' for x, y in pts) + f'" fill="{COL["amber"][1]}" stroke="{COL["amber"][1]}" stroke-width="1"/>')
    px, py = P(2, 3)
    s.parts.append(f'<circle cx="{px}" cy="{py}" r="4" fill="#C53030"/>')
    # pixel (1, 2) grown 0.25 at each side
    gx, gy = P(F(3, 4), F(7, 4))
    s.parts.append(f'<rect x="{gx}" y="{gy}" width="{1.5 * c}" height="{1.5 * c}" fill="none" stroke="#2D3748" stroke-width="1.2" stroke-dasharray="4 3"/>')
    s.text(ox + 4 * c + 6, oy + 2 * c + 4, 'to (29, 5)', 10, INK)
    s.text(ox + 4 * c + 6, oy + 2 * c + 18, 'and (29, 5.6)', 10, INK)

    # the x axis: pixel (1, 2) touches the needle, pixel (0, 2) has a gap
    u, lx = 64, 380                              # 64 px per pixel; the number line from x = 0
    X = lambda x: lx + float(x) * u              # noqa: E731
    xs = [v[0], v[2], v[4]]
    tmin, tmax = min(xs), max(xs)
    assert (tmin, tmax) == (2, 29)
    rows = [(1, 'pixel (1, 2): the square 1 to 2, the needle 2 to 29', 'largest of the square 2, smallest of the needle 2:',
             '2 < 2 is false: no gap, so not separated. Covered.'),
            (0, 'pixel (0, 2): the square 0 to 1, the needle 2 to 29', 'largest of the square 1, smallest of the needle 2:',
             '1 < 2 is true: a gap. Separated, so not covered.')]
    for k, (x, title, l1, l2) in enumerate(rows):
        top = 52 + k * 140
        s.text(lx - 20, top, title, 11, INK, bold=True)
        smin, smax = F(x), F(x + 1)
        assert separated(v, F(x), F(2), F(x + 1), F(3), 1, 0) == (smax < tmin) == (x == 0)
        s.rect(X(smin), top + 12, (smax - smin) * u, 14, 'blue', rx=2)
        s.rect(X(tmin), top + 30, X(F(5)) - X(tmin), 14, 'amber', rx=2)
        s.text(X(5) + 6, top + 42, 'on to 29', 10, INK)
        s.line(X(0), top + 54, X(5), top + 54, col=SOFT)
        for t in range(6):
            s.line(X(t), top + 50, X(t), top + 58, col=SOFT)
            s.text(X(t), top + 72, str(t), 10, SOFT, anchor='middle')
        s.text(lx - 20, top + 94, l1, 11, INK)
        s.text(lx - 20, top + 110, l2, 11, INK)
    s.text(20, 330, 'Green: touched only at the needle\'s corner, (2, 3), the red dot. Blue: the needle runs through. Dashed: pixel (1, 2) grown 0.25.', 11, INK)
    s.text(20, 348, 'Each green pixel is covered, as a touch. With <=, 2 <= 2 is true: the touch is taken for a gap, and the needle covers', 11, INK)
    assert counts_line('the model with <=')[0] == 38 and counts_line('overestimate: any part')[0] == 43
    s.text(20, 366, '38 pixels, Lesson 103\'s area count, not 43.', 11, INK)
    return s.html()
