"""Lesson 23's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, LIT, EDGE = '#2D3748', '#A0AEC0', '#90CDF4', '#F6AD55'


def route():
    s = Svg(760, 92, 'l23-route')
    s.box(10, 22, 150, 50, ['Steps 1 to 8', 'points, lines, modes'], 'purple', 11, bold_first=True)
    s.arrow(161, 47, 171, 47)
    s.box(172, 22, 130, 50, ['Steps 9 to 11', 'the three features'], 'blue', 11, bold_first=True)
    s.arrow(303, 47, 313, 47)
    s.box(314, 22, 84, 50, ['Step 12', 'points'], 'blue', 11, bold_first=True)
    s.arrow(399, 47, 409, 47)
    s.box(410, 22, 130, 50, ['Steps 13 and 14', 'Bresenham lines'], 'blue', 11, bold_first=True)
    s.arrow(541, 47, 551, 47)
    s.box(552, 22, 118, 50, ['Step 15', 'width, stipple'], 'blue', 11, bold_first=True)
    s.arrow(671, 47, 681, 47)
    s.box(682, 22, 68, 50, ['Step 16', '23/23'], 'green', 11, bold_first=True)
    return s.html()


def _grid(s, ox, oy, cols, rows, cell, lit=(), edge=(), centres=True):
    """Pixels as squares: `lit` filled blue, `edge` filled amber; each centre a dot."""
    for y in range(rows):
        for x in range(cols):
            fill = LIT if (x, y) in lit else EDGE if (x, y) in edge else '#FFFFFF'
            s.parts.append(f'<rect x="{ox + x * cell}" y="{oy + y * cell}" width="{cell}" height="{cell}" fill="{fill}" '
                           f'stroke="{SOFT}" stroke-width="1"/>')
            if centres:
                s.parts.append(f'<circle cx="{ox + (x + 0.5) * cell}" cy="{oy + (y + 0.5) * cell}" r="2.2" fill="{INK}"/>')
    for x in range(cols):
        s.text(ox + (x + 0.5) * cell, oy - 6, str(x), 10, '#718096', 'middle')
    for y in range(rows):
        s.text(ox - 8, oy + (y + 0.5) * cell + 4, str(y), 10, '#718096', 'middle')


def pointsquare():
    """Two size-4 points: one whose square has no pixel centre on its edge, one whose square has a row and a column of them."""
    s = Svg(760, 312, 'l23-pointsquare')
    s.text(20, 20, 'a point is a square of side gl_PointSize around the vertex: which pixel centres are inside it', 13, INK, bold=True)
    cell = 30
    for ox, (px, py), lit, edge, caption in [
        (50, (3.0, 3.0), {(x, y) for x in range(1, 5) for y in range(1, 5)}, set(),
         'size 4 at (3, 3): square from 1 to 5; 16 centres inside'),
        (430, (3.5, 3.5), {(x, y) for x in range(2, 5) for y in range(2, 5)},
         {(x, y) for x in range(1, 6) for y in range(1, 6) if x in (1, 5) or y in (1, 5)},
         'size 4 at (3.5, 3.5): square from 1.5 to 5.5'),
    ]:
        oy = 50
        _grid(s, ox, oy, 7, 7, cell, lit, edge)
        x0, y0 = ox + (px - 2) * cell, oy + (py - 2) * cell
        s.parts.append(f'<rect x="{x0}" y="{y0}" width="{4 * cell}" height="{4 * cell}" fill="none" stroke="#C53030" stroke-width="2"/>')
        s.parts.append(f'<circle cx="{ox + px * cell}" cy="{oy + py * cell}" r="4" fill="#C53030"/>')
        s.text(ox - 20, oy + 7 * cell + 24, caption, 11, INK)
    s.text(430, 50 + 7 * 30 + 40, 'amber: 16 centres exactly on the edge', 11, '#9C4221')
    s.text(20, 50 + 7 * 30 + 40, 'Red: the square and its vertex. Blue: centres inside.', 11, INK)
    return s.html()


def pointcoord():
    """gl_PointCoord at the four pixel centres across a size-4 point."""
    s = Svg(760, 262, 'l23-pointcoord')
    s.text(20, 20, 'gl_PointCoord across a size-4 point at (8, 8): s = 1/2 + (x - 8) / 4, t = 1/2 + (y - 8) / 4', 13, INK, bold=True)
    cell, ox, oy = 40, 60, 50
    vals = ['0.125', '0.375', '0.625', '0.875']
    for y in range(4):
        for x in range(4):
            s.parts.append(f'<rect x="{ox + x * cell}" y="{oy + y * cell}" width="{cell}" height="{cell}" fill="{LIT}" stroke="{SOFT}"/>')
    for k in range(4):
        s.text(ox + (k + 0.5) * cell, oy - 8, f'{6 + k}', 10, '#718096', 'middle')
        s.text(ox - 10, oy + (k + 0.5) * cell + 4, f'{6 + k}', 10, '#718096', 'middle')
    s.arrow(ox, oy + 4 * cell + 16, ox + 4 * cell, oy + 4 * cell + 16)
    s.text(ox + 2 * cell, oy + 4 * cell + 32, 's from 0 to 1', 11, INK, 'middle')
    s.arrow(ox + 4 * cell + 16, oy, ox + 4 * cell + 16, oy + 4 * cell)
    s.text(ox + 4 * cell + 24, oy + 2 * cell + 4, 't from 0 to 1, downwards', 11, INK)
    tx = 420
    s.text(tx, 66, 'At the centres of columns 6 to 9 (x = 6.5 ... 9.5),', 12, INK)
    s.text(tx, 84, 's is ' + ', '.join(vals) + ';', 12, INK)
    s.text(tx, 102, 'in 8 bits, 32, 96, 159 and 223 (times 255).', 12, INK)
    s.text(tx, 132, 'Rows go the same way for t: 0 at the top edge,', 12, INK)
    s.text(tx, 150, 'as images are stored, not as a graph is drawn.', 12, INK)
    return s.html()


def rectangle():
    """A rectangular line: the pixels whose centres lie within half the width of the segment."""
    s = Svg(760, 250, 'l23-rectangle')
    s.text(20, 20, 'a rectangular line, width 1: every pixel whose centre is within 1/2 of the segment, between its ends', 13, INK, bold=True)
    cell, ox, oy = 34, 50, 50
    # the first six columns of the measured line, from (0.5, 1.5) toward (15.5, 9.5)
    lit, edge = set(), set()
    for x in range(6):
        for y in range(5):
            cx, cy = x + 0.5, y + 0.5
            ux, uy = 15 / 17, 8 / 17
            vx, vy = cx - 0.5, cy - 1.5
            dist = abs(vx * uy - vy * ux)
            t = vx * ux + vy * uy
            if dist < 0.5 and t > 0:
                lit.add((x, y))
            elif dist < 0.5 and t == 0:                     # on the cut end itself: the GPU's choice
                edge.add((x, y))
    _grid(s, ox, oy, 6, 5, cell, lit, edge)
    ax, ay = ox + 0.5 * cell, oy + 1.5 * cell
    bx, by = ox + 6 * cell, oy + (1.5 + 5.5 * 8 / 15) * cell
    s.line(ax, ay, bx, by, col='#C53030')
    nx, ny = -8 / 17 * 0.5 * cell, 15 / 17 * 0.5 * cell
    for sgn in (1, -1):
        s.parts.append(f'<line x1="{ax + sgn * nx:.1f}" y1="{ay + sgn * ny:.1f}" x2="{bx + sgn * nx:.1f}" y2="{by + sgn * ny:.1f}" '
                       f'stroke="#C53030" stroke-width="1" stroke-dasharray="4 3"/>')
    tx = 330
    s.text(tx, 66, 'The line from the centre of (0, 1) toward (15, 9), its first', 12, INK)
    s.text(tx, 84, 'six columns. Dashed: the rectangle, 1/2 to either side.', 12, INK)
    s.text(tx, 114, 'Column 1 has two centres inside: (1, 1) is 8/17 = 0.47', 12, INK)
    s.text(tx, 132, 'from the line, (1, 2) is 0.41. So a rectangular line can', 12, INK)
    s.text(tx, 150, 'light two pixels in one column, where a Bresenham line', 12, INK)
    s.text(tx, 168, 'never does.', 12, INK)
    s.text(tx, 198, 'Amber: (0, 1). Its centre is the line\'s start, exactly on', 12, '#9C4221')
    s.text(tx, 216, 'the cut end, so the GPU decides (this one lit it).', 12, '#9C4221')
    return s.html()


def diamonds():
    """The diamond-exit rule on a line from (1, 1) to (5, 3), which passes exactly between two pixels at columns 2 and 4."""
    s = Svg(760, 300, 'l23-diamonds')
    s.text(20, 20, 'the diamond-exit rule: a pixel is produced when the line passes through its diamond, and leaves it', 13, INK, bold=True)
    cell, ox, oy = 40, 50, 50
    lit = {(1, 1), (2, 2), (3, 2), (4, 3)}
    _grid(s, ox, oy, 7, 5, cell, lit, centres=False)
    for y in range(5):
        for x in range(7):
            cx, cy, h = ox + (x + 0.5) * cell, oy + (y + 0.5) * cell, cell / 2
            s.parts.append(f'<path d="M{cx},{cy - h} L{cx + h},{cy} L{cx},{cy + h} L{cx - h},{cy} Z" fill="none" stroke="#718096" stroke-width="1"/>')
            s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="2" fill="{INK}"/>')
    ax, ay = ox + 1.5 * cell, oy + 1.5 * cell
    bx, by = ox + 5.5 * cell, oy + 3.5 * cell
    s.line(ax, ay, bx, by, col='#C53030')
    for x, y in [(2, 2), (4, 3)]:
        s.parts.append(f'<circle cx="{ox + (x + 0.5) * cell}" cy="{oy + y * cell}" r="5" fill="none" stroke="#C05621" stroke-width="2"/>')
    tx = 350
    for i, t in enumerate(['From the centre of (1, 1) to the centre of (5, 3).',
                           'Blue: the four pixels produced. (5, 3) is not one:',
                           'the line ends inside its diamond, and never leaves it.',
                           '',
                           'Circled: at columns 2 and 4 the line passes exactly',
                           'through the corner where two diamonds meet, a tie.',
                           'The specification shifts both ends by (-e, -e*e);',
                           'with a positive slope that takes the line into the',
                           'lower diamond: (2, 2), not (2, 1); (4, 3), not (4, 2).']):
        if t:
            s.text(tx, 66 + i * 18, t, 12, INK)
    return s.html()


def stipple():
    """The stipple counter, the bit it reads, and whether the fragment is kept."""
    s = Svg(760, 200, 'l23-stipple')
    s.text(20, 20, 'line stipple: fragment s is kept when bit (s / factor) mod 16 of the pattern is 1', 13, INK, bold=True)
    cell, ox = 40, 70
    for row, (label, pattern, factor, y) in enumerate([('0x0F0F, factor 1', 0x0F0F, 1, 50), ('0x0003, factor 2', 0x0003, 2, 120)]):
        s.text(20, y - 8, label, 11, INK, bold=True)
        for k in range(16):
            bit = (k // factor) % 16
            keep = (pattern >> bit) & 1
            s.parts.append(f'<rect x="{ox + k * cell}" y="{y}" width="{cell - 4}" height="26" rx="3" fill="{LIT if keep else "#FFFFFF"}" stroke="{SOFT}"/>')
            s.text(ox + k * cell + (cell - 4) / 2, y + 17, f'b{bit}', 10, INK, 'middle')
        for k in range(16):
            s.text(ox + k * cell + (cell - 4) / 2, y + 42, f's{k}', 9, '#718096', 'middle')
    s.text(20, 192, 'Each box is one fragment of the line, s its stipple counter, b the pattern bit it reads. Blue: kept.', 11, INK)
    return s.html()


def modes():
    """Where polygon mode acts: after the triangle has been assembled, clipped and culled."""
    s = Svg(760, 120, 'l23-modes')
    s.text(20, 20, 'polygon mode changes only the last step: the triangle has already been assembled, clipped and culled', 13, INK, bold=True)
    boxes = [(10, 'assembled', 'Lesson 22', 'grey'), (150, 'clipped', 'Lesson 24', 'grey'), (290, 'culled', 'Lesson 21', 'grey'),
             (430, 'polygon mode', 'FILL, LINE, POINT', 'amber'), (600, 'rasterised', 'pixels', 'green')]
    for i, (x, a, b, col) in enumerate(boxes):
        w = 150 if col == 'amber' else 120
        s.box(x, 46, w, 50, [a, b], col, 12, bold_first=True)
        if i + 1 < len(boxes):
            s.arrow(x + w + 1, 71, boxes[i + 1][0] - 2, 71)
    return s.html()



def ties():
    """The tie rule for three lines: positive slope, negative slope, y-major."""
    s = Svg(760, 266, 'l23-ties')
    s.text(20, 20, 'at a tie, the shifted line decides: three lines, each passing exactly between two pixels (circled)', 13, INK, bold=True)
    cell = 26
    panels = [(30, (1, 1), (5, 3), {(1, 1), (2, 2), (3, 2), (4, 3)}, [(2, 2.0), (4, 3.0)], 'slope +1/2: the larger y'),
              (280, (1, 3), (5, 1), {(1, 3), (2, 2), (3, 2), (4, 1)}, [(2, 3.0), (4, 2.0)], 'slope -1/2: the smaller y'),
              (530, (1, 1), (3, 5), {(1, 1), (1, 2), (2, 3), (2, 4)}, [(2.0, 2), (3.0, 4)], 'y-major: the smaller x')]
    for ox, a, b, lit, circles, caption in panels:
        oy = 50
        _grid(s, ox, oy, 6, 6, cell, lit)
        s.line(ox + (a[0] + 0.5) * cell, oy + (a[1] + 0.5) * cell, ox + (b[0] + 0.5) * cell, oy + (b[1] + 0.5) * cell, col='#C53030')
        for cx, cy in circles:
            x = ox + (cx + 0.5) * cell if isinstance(cx, int) else ox + cx * cell
            y = oy + (cy + 0.5) * cell if isinstance(cy, int) else oy + cy * cell
            s.parts.append(f'<circle cx="{x}" cy="{y}" r="5" fill="none" stroke="#C05621" stroke-width="2"/>')
        s.text(ox - 10, oy + 6 * cell + 24, caption, 11, INK)
    s.text(20, 258, 'Blue: the pixels BresenhamLine makes. Each line runs between pixel centres, its last pixel left out.', 11, INK)
    return s.html()

