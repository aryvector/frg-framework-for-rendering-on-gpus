"""Lesson 131's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 150, 'l131-route')
    rows = [[(150, ['Steps 1 to 4', 'one ray, filtered'], 'purple'), (130, ['Steps 5 and 6', 'two apps, mistakes'], 'purple'),
             (90, ['Step 7', 'the files'], 'grey'), (150, ['Steps 8 to 14', 'App A: a clay city'], 'blue'),
             (170, ['Steps 15 to 20', 'App B: bent normals'], 'green')],
            [(90, ['Step 21', 'run it'], 'grey')]]
    y = 14
    for row in rows:
        x = 10
        for k, (w, text, col) in enumerate(row):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w, 50, text, col, 11, bold_first=True)
            x += w + 10
        y += 74
    s.path('M 655 64 L 655 76 L 55 76 L 55 86')
    return s.html()


def passes():
    """Step 1: two compute passes in one command buffer, the guides between them."""
    s = Svg(760, 250, 'l131-passes')
    s.text(20, 18, 'one command buffer: pass 1 writes the guides, a barrier, pass 2 reads them and writes the frame', 12, INK, bold=True)
    s.box(20, 50, 190, 110, ['pass 1: trace.comp', 'the camera ray', 'one occlusion ray, rotated', 'at each pixel'], 'green', 11, bold_first=True)
    s.arrow(212, 105, 258, 105)
    s.box(260, 40, 200, 130, ['the guides, binding 2', 'ao[16384]: the raw estimate', 'depth[16384]: along the ray',
                              'id[16384]: which surface', 'custom x 2 + geometry'], 'amber', 11, bold_first=True)
    s.arrow(462, 105, 528, 105)
    s.box(530, 50, 210, 110, ['pass 2: denoise.comp', 'a weighted average of the', 'estimates within radius 4,', 'times the surface\'s colour'],
          'blue', 11, bold_first=True)
    s.line(495, 60, 495, 150, col=RED)
    s.text(495, 186, 'the barrier: SHADER_STORAGE_WRITE to', 10, RED, 'middle')
    s.text(495, 200, 'SHADER_STORAGE_READ, compute to compute', 10, RED, 'middle')
    s.text(20, 236, 'Both pipelines use one set layout: the frame at 0, the scene at 1, the guides at 2; and 8 bytes of push constants.', 11, INK)
    return s.html()


def filter():
    """Step 2: the weight of one neighbour, and a window that meets the arrow's edge."""
    s = Svg(760, 300, 'l131-filter')
    s.text(20, 18, 'the weight of neighbour j for pixel k: three factors, multiplied', 12, INK, bold=True)
    x0, y0, c = 40, 44, 22
    for j in range(9):
        for i in range(9):
            arrow = i + j > 9                                       # the arrow covers the lower right of the window
            dx, dy = i - 4, j - 4
            w = math.exp(-(dx * dx + dy * dy) / 8.0)
            col = 'grey' if arrow else 'green'
            s.rect(x0 + i * c, y0 + j * c, c - 2, c - 2, col, rx=2)
            if not arrow and w > 0.3:
                s.rect(x0 + i * c + 6, y0 + j * c + 6, c - 14, c - 14, 'blue', rx=2)
    s.rect(x0 + 4 * c - 2, y0 + 4 * c - 2, c + 2, c + 2, 'red', rx=3)
    s.text(x0, y0 + 9 * c + 14, 'pixel k (red), on the floor (green, its own surface);', 10, SOFT)
    s.text(x0, y0 + 9 * c + 27, 'the arrow (grey) fills the corner: weight 0, no blue mark', 10, SOFT)
    tx = 280
    s.text(tx, 60, '1. distance: exp(-(dx^2 + dy^2) / (2 sigma^2)), sigma = radius / 2', 11, INK)
    s.text(tx, 80, '    near neighbours count most (the blue marks: weight above 0.3)', 10, SOFT)
    s.text(tx, 110, '2. surface: 0 when id[j] is not id[k]', 11, INK)
    s.text(tx, 130, '    the arrow\'s pixels do not darken or lighten the floor\'s', 10, SOFT)
    s.text(tx, 160, '3. depth: exp(-|depth[j] - depth[k]| / (0.02 depth[k]))', 11, INK)
    s.text(tx, 180, '    a step in depth on one surface falls off too', 10, SOFT)
    s.text(tx, 220, 'pixel k = (sum of weight x ao[j]) / (sum of weights)', 11, INK, bold=True)
    s.text(tx, 240, '    times the surface\'s colour; the sky skipped', 10, SOFT)
    s.text(20, 290, 'A plain Gaussian filter keeps only factor 1 (and skips the sky): it averages across the arrow\'s edge.', 11, INK)
    return s.html()


def frame_a():
    """Step 5, App A's frame: the trace adds one ray to each pixel's sum, which the buffer keeps from frame to frame."""
    s = Svg(760, 260, 'l131-frame-a')
    s.text(20, 18, 'frame f: one command buffer; the pixels buffer keeps its sums from one frame to the next', 12, INK, bold=True)
    s.box(20, 44, 200, 120, ['trace.comp', 'the camera ray: id, normal, t', 'one occlusion ray,', 'turned by hash(x, y, f)',
                             'sum = (f == 0 ? 0 : sum) + open'], 'green', 11, bold_first=True)
    s.arrow(222, 104, 268, 104)
    s.box(270, 44, 200, 120, ['the pixels, binding 1', 'one record of 32 bytes', 'normal, depth, sum, id', 'DeviceLocal: kept',
                              'from frame to frame'], 'amber', 11, bold_first=True)
    s.arrow(472, 104, 538, 104)
    s.box(540, 44, 200, 120, ['filter.comp', 'the mean: sum / (f + 1)', 'averaged with neighbours', 'of the same id and face',
                              'clay, into the picture'], 'blue', 11, bold_first=True)
    s.line(505, 54, 505, 154, col=RED)
    s.text(505, 184, 'barrier: storage write to storage read', 10, RED, 'middle')
    s.path('M 370 166 L 370 214 L 120 214 L 120 166')
    s.text(245, 232, 'frame f + 1 reads the sums frame f left', 10, SOFT, 'middle')
    s.text(740, 214, 'then the picture is blitted onto the target', 11, INK, 'end')
    return s.html()


def guides():
    """Step 14: which neighbours a pixel at a roof's edge averages, and which the guides leave out."""
    s = Svg(760, 300, 'l131-guides')
    s.text(20, 18, 'a sketch: a 7 x 7 window (radius 3) around a pixel at the edge of a roof', 12, INK, bold=True)
    x0, y0, c = 40, 44, 26
    for j in range(7):
        for i in range(7):
            if j <= 3 and i + j >= 2:
                col, mark = 'grey', 'roof'           # building 10's roof
            elif j > 3 and i + j >= 2:
                col, mark = 'amber', 'wall'          # its south wall, below the roof in the picture
            else:
                col, mark = 'purple', 'other'        # another building beside it
            s.rect(x0 + i * c, y0 + j * c, c - 2, c - 2, col, rx=2)
            if mark == 'roof':
                s.rect(x0 + i * c + 7, y0 + j * c + 7, c - 16, c - 16, 'green', rx=2)
    s.rect(x0 + 3 * c - 2, y0 + 3 * c - 2, c + 2, c + 2, 'red', rx=3)
    s.text(x0, y0 + 7 * c + 16, 'red: the pixel, on the roof (grey)', 10, SOFT)
    s.text(x0, y0 + 7 * c + 30, 'green marks: the neighbours that count', 10, SOFT)
    tx = 250
    s.box(tx, 44, 230, 66, ['grey: the same building, roof', 'same id, normal up: counts,', 'by its distance'], 'grey', 11, bold_first=True)
    s.box(tx, 120, 230, 66, ['amber: the same building, wall', 'same id, but its normal is', 'square to the roof\'s: 0'], 'amber', 11, bold_first=True)
    s.box(tx, 196, 230, 66, ['purple: another building', 'another id: 0, whichever', 'way it faces'], 'purple', 11, bold_first=True)
    s.text(500, 70, 'weight of neighbour j:', 11, INK, bold=True)
    s.text(500, 92, 'exp(-(dx^2 + dy^2) / (2 sigma^2))', 11, INK)
    s.text(500, 112, 'sigma = radius / 2', 10, SOFT)
    s.text(500, 140, '0 if id[j] is not id[k]', 11, INK)
    s.text(500, 162, '0 if dot(n[j], n[k]) < 0.9', 11, INK)
    s.text(500, 184, '0 if j is sky', 11, INK)
    s.text(500, 220, 'mean = (sum of w x sum[j])', 11, INK, bold=True)
    s.text(500, 238, '  / (sum of w) / (frames run)', 11, INK, bold=True)
    s.text(20, 292, 'The plain Gaussian keeps the distance and skips the sky: the wall\'s and the other building\'s shade come in.', 11, INK)
    return s.html()


def bent():
    """Step 18, App B: the bent normal, the mean of the directions that get out."""
    s = Svg(760, 280, 'l131-bent')
    s.text(20, 18, 'sixteen rays about the normal; the ones that get out, added up, point along the bent normal', 12, INK, bold=True)
    cx, cy, r = 250, 230, 150
    s.line(40, cy, 470, cy, col=INK)
    s.text(60, cy + 18, 'the floor', 10, SOFT)
    s.rect(390, 90, 80, 140, 'grey', rx=30)
    s.text(430, 165, 'a ball', 10, INK, 'middle')
    for k in range(9):
        a = math.radians(15 + k * 18.75)
        x2, y2 = cx + r * 0.95 * math.cos(a), cy - r * 0.95 * math.sin(a)
        blocked = x2 > 385 and y2 > 85
        if blocked:
            hx = 388
            hy = cy - (hx - cx) * math.tan(a)
            s.line(cx, cy, hx, hy, dashed=True, col=RED)
        else:
            s.line(cx, cy, x2, y2, col=GREEN)
    s.line(cx, cy, cx, cy - 120, col=BLUE)
    s.text(cx + 6, cy - 124, 'the normal', 10, BLUE)
    a = math.radians(108)
    s.line(cx, cy, cx + 125 * math.cos(a), cy - 125 * math.sin(a), col=INK)
    s.text(cx + 125 * math.cos(a) - 8, cy - 125 * math.sin(a) - 8, 'the bent normal', 10, INK, 'end')
    s.text(520, 70, 'green: open, d added to the sum', 11, GREEN)
    s.text(520, 92, 'red: blocked within the radius', 11, RED)
    s.text(520, 130, 'sum of the open d: along the', 11, INK)
    s.text(520, 148, 'bent normal, leaning away', 11, INK)
    s.text(520, 166, 'from the ball', 11, INK)
    s.text(520, 204, 'openness = open / 16', 11, INK, bold=True)
    s.text(520, 222, 'a direction below the surface:', 10, SOFT)
    s.text(520, 238, 'blocked, not traced', 10, SOFT)
    return s.html()


def tiles():
    """Step 20: one group a tile of 32 x 32; each invocation brings four pixels; a tree of 256."""
    s = Svg(760, 270, 'l131-tiles')
    s.text(20, 18, 'one group of 16 x 16 invocations for a tile of 32 x 32 pixels', 12, INK, bold=True)
    x0, y0, c = 30, 44, 12
    for j in range(8):
        for i in range(8):
            col = 'blue' if (i // 2 + j // 2) % 2 == 0 else 'green'
            s.rect(x0 + i * c, y0 + j * c, c - 1, c - 1, col, rx=1)
    s.text(x0, y0 + 8 * c + 16, 'a corner of the tile: each 2 x 2', 10, SOFT)
    s.text(x0, y0 + 8 * c + 30, 'square is one invocation\'s', 10, SOFT)
    s.arrow(140, 92, 176, 92)
    s.box(180, 52, 150, 80, ['each invocation', 'adds its four pixels\'', '(sum xyz, count)', 'into part[lane]'], 'blue', 11, bold_first=True)
    s.arrow(332, 92, 368, 92)
    xs = [380, 430, 470, 500, 520]
    labels = ['256', '128', '64', '...', '1']
    for k, x in enumerate(xs):
        s.box(x, 60, 36 if k < 3 else 24, 64, [labels[k]], 'amber', 10)
    s.text(380, 140, 'a barrier() after the values,', 10, SOFT)
    s.text(380, 154, 'and at the end of every step', 10, SOFT)
    s.arrow(552, 92, 588, 92)
    s.box(590, 52, 150, 80, ['invocation 0', 'xyz made of length 1;', 'w over the tile\'s', 'own pixels x 16'], 'green', 11, bold_first=True)
    s.text(20, 200, 'A tile at the picture\'s edge is cut short: its invocations with no pixel bring 0 and still reach every', 11, INK)
    s.text(20, 218, 'barrier(), and its openness is over the pixels it has. The picture then draws, at each tile\'s centre,', 11, INK)
    s.text(20, 236, 'a needle 14 x (dot(m, right), -dot(m, up)) long and a dot of colour (m x 0.5 + 0.5) x openness.', 11, INK)
    return s.html()
