"""Lesson 57's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l57-route')
    boxes = [(150, ['Steps 1 to 9', 'sharing, measured'], 'purple'), (84, ['Step 10', 'the files'], 'grey'),
             (190, ['Steps 11 to 16', 'App A, the starfield'], 'blue'), (170, ['Steps 17 to 24', 'App B, the poster'], 'green'),
             (76, ['Step 25', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def tile():
    """Step 2: group 1's tile: 64 entries of its own columns, and one halo entry at each end."""
    s = Svg(760, 200, 'l57-tile')
    s.text(20, 20, 'group 1 covers columns 64 to 127; its tile[66]:', 12, INK, bold=True)
    cells = [('tile[0]', 'column 63', 'halo, by 0', 'amber'), ('tile[1]', 'column 64', 'by 0', 'blue'), ('tile[2]', 'column 65', 'by 1', 'blue'),
             ('...', '', '', 'grey'), ('tile[64]', 'column 127', 'by 63', 'blue'), ('tile[65]', 'column 128', 'halo, by 63', 'amber')]
    x = 20
    for name, col, who, colour in cells:
        w = 60 if name == '...' else 110
        s.box(x, 34, w, 62, [name, col, who] if col else [name], colour, 11, bold_first=True)
        x += w + 8
    s.text(20, 124, 'invocation lx writes its own column into tile[lx + 1]; invocations 0 and 63 also load a halo entry each', 12, INK)
    s.text(20, 146, 'then, after barrier(), invocation lx averages tile[lx], tile[lx + 1] and tile[lx + 2]:', 12, INK)
    s.text(20, 168, 'its left neighbour, itself and its right neighbour. Invocation 0 reads tile[0], invocation 63 tile[65].', 12, INK)
    return s.html()


def no_barrier():
    """Step 4: why x = 15 read 0 without the barrier: subgroups of 8, one after another, in the first runs."""
    s = Svg(760, 210, 'l57-no-barrier')
    s.text(20, 20, 'what fits the measurement: group 0\'s subgroups of 8, one after another, with no barrier()', 12, INK, bold=True)
    for k in range(4):
        y = 36 + k * 34
        first = k * 8
        s.box(20, y, 190, 26, [f'subgroup {k}: {first} to {first + 7}'], 'blue', 11)
        s.rect(220 + k * 115, y + 4, 105, 18, 'green', 3)
        s.text(220 + k * 115 + 52, y + 17, f'writes tile[{first + 1}..{first + 8}]', 10, INK, 'middle')
    s.box(220 + 2 * 115, 36 + 1 * 34 - 2, 230, 30, ['15 reads tile[17]: not written yet'], 'red', 11)
    s.text(20, 186, 'x = 15 reads its right neighbour, x = 16, before subgroup 2 has run: 0, and the white of 16 is lost.', 12, INK)
    s.text(20, 204, 'With barrier(), no invocation reads until every one of the 64 has written.', 12, INK)
    return s.html()


def tile2d():
    """Step 7: App A's tile: 28 x 28 entries for a group of 16 x 16, a halo of 6 on every side."""
    s = Svg(760, 250, 'l57-tile2d')
    u, x0, y0 = 6.5, 24, 34
    s.rect(x0, y0, 28 * u, 28 * u, 'blue', 2)                      # the halo's strips
    for cx, cy in ((0, 0), (22, 0), (0, 22), (22, 22)):
        s.rect(x0 + cx * u, y0 + cy * u, 6 * u, 6 * u, 'amber', 2)  # the four corners
    s.rect(x0 + 6 * u, y0 + 6 * u, 16 * u, 16 * u, 'green', 2)      # the group's own pixels
    s.text(x0 + 14 * u, y0 + 14 * u + 4, 'the group: 16 x 16', 11, INK, 'middle')
    s.text(x0 + 14 * u, y0 - 10, '28 x 28 entries: 784', 11, SOFT, 'middle')
    s.text(x0 + 14 * u, y0 + 3 * u + 4, 'halo: 6', 10, INK, 'middle')
    tx = 240
    lines = [('green: the group\'s 16 x 16 pixels, one invocation each', True),
             ('blue: the halo\'s four strips, 6 pixels wide, beside the group', False),
             ('amber: its four corners, 6 x 6, diagonally beyond it', False),
             ('', False),
             ('Entry (i, j) is the sharp sky at pixel (16 gx - 6 + i, 16 gy - 6 + j).', True),
             ('256 invocations fill 784 entries: invocation k takes k, k + 256,', False),
             ('k + 512 and, for k below 16, k + 768. One sample an entry.', False),
             ('', False),
             ('After barrier(), pixel (lx, ly) of the group reads the 13 x 13', True),
             ('entries around entry (lx + 6, ly + 6): 169 reads, no sampling.', False)]
    for i, (t, b) in enumerate(lines):
        if t:
            s.text(tx, 40 + i * 21, t, 12, INK, bold=b)
    return s.html()


def magnify():
    """Step 7: one row of the sky, texels 13 and 14, under eight pixels of the picture, 4 to a texel: the weight
    linear filtering gives texel 14 at each pixel's centre (less half a texel, the centre is (x - 1.5) / 4 texels in)."""
    s = Svg(760, 210, 'l57-magnify')
    x0, px = 40, 80
    for t, label in enumerate(('texel 13: black', 'texel 14: the white star')):
        s.rect(x0 + t * 4 * px, 30, 4 * px, 34, 'grey' if t == 0 else 'amber', 2)
        s.text(x0 + t * 4 * px + 2 * px, 52, label, 12, INK, 'middle')
    weights = {52: 0.0, 53: 0.0, 54: 0.125, 55: 0.375, 56: 0.625, 57: 0.875, 58: 0.875, 59: 0.625}
    for k, x in enumerate(range(52, 60)):
        cx = x0 + k * px
        s.rect(cx + 2, 78, px - 4, 30, 'blue', 2)
        s.text(cx + px / 2, 97, f'pixel {x}', 11, INK, 'middle')
        s.line(cx + px / 2, 66, cx + px / 2, 76, dashed=True)
        s.text(cx + px / 2, 128, f'{weights[x]:g}', 12, INK, 'middle', bold=(x == 55))
    s.text(x0, 150, 'the weight of texel 14 at each pixel\'s centre; texel 15 is black too, so from pixel 58 it falls again', 12, INK)
    s.text(x0, 172, 'pixel 55: its centre, 55.5, is 13.875 texels in; less half a texel, 13.375: texel 14 gets 0.375', 12, INK)
    s.text(x0, 194, 'nearest filtering gives pixels 52 to 55 texel 13 and 56 to 59 texel 14, whole; the corner, 55, gives 0.25', 12, INK)
    return s.html()


def frame_a():
    """Step 16: App A's frame, in the order it is recorded: one command buffer, one Submit."""
    return flow('l57-frame-a', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['the sky: UNDEFINED to GENERAL;', 'the sky pass: 16 x 16 groups of 8 x 8']),
        ('do', ['the sky: GENERAL to SHADER_READ_ONLY_OPTIMAL:', 'the barrier between the passes, which waits',
                'for the sky pass\'s writes'], 'amber'),
        ('do', ['the picture: UNDEFINED to GENERAL;', 'the glow pass: 32 x 32 groups of 16 x 16']),
        ('do', ['the picture: GENERAL to TRANSFER_SRC_OPTIMAL,', 'which waits for the glow pass\'s writes'], 'amber'),
        ('do', ['the target: UNDEFINED to TRANSFER_DST_OPTIMAL;', 'the blit: the picture onto it, pixel for pixel']),
        ('end', ['the target: TRANSFER_DST_OPTIMAL to', 'FinalLayout(); then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def histogram():
    """Step 8: one group's count, in three parts, with a barrier between each two."""
    return flow('l57-histogram', [
        ('start', ['a group of 16 x 16: 256 invocations;', 'shared uint bins[64] holds whatever it held']),
        ('do', ['invocations 0 to 63: bins[i] = 0']),
        ('do', ['barrier(): every bin is 0 before anyone adds'], 'amber'),
        ('do', ['each invocation whose pixel is inside the area:', 'atomicAdd(bins[its pixel\'s bin], 1)']),
        ('do', ['barrier(): every pixel counted before', 'anyone reads a bin'], 'amber'),
        ('end', ['invocations 0 to 63: if bins[i] is not 0,', 'atomicAdd(counts[i], bins[i]): one add a bin a group']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def sweep():
    """Step 24: four of the sweep's cases against the group of 16 x 16, each in a column of its own."""
    s = Svg(760, 250, 'l57-sweep')
    u, y0, col = 4.2, 40, 180
    cases = [(1, 1, '1 x 1'), (15, 15, '15 x 15'), (16, 16, '16 x 16'), (17, 17, '17 x 17')]
    for k, (w, h, name) in enumerate(cases):
        groups = (w + 15) // 16
        size = groups * 16
        x = 20 + k * col + (col - size * u) / 2
        for gy in range(groups):
            for gx in range(groups):
                s.rect(x + gx * 16 * u, y0 + gy * 16 * u, 16 * u, 16 * u, 'grey', 1, dashed=True)
        s.rect(x, y0, w * u, h * u, 'green', 1)
        mid = 20 + k * col + col / 2
        s.text(mid, y0 - 10, name, 12, INK, 'middle', bold=True)
        n = groups * groups * 256
        s.text(mid, y0 + 2 * 16 * u + 18, f'{groups * groups} group{"s" if groups > 1 else ""}, {n - w * h} past the edge',
               11, SOFT, 'middle')
    s.text(20, 232, 'green: the area counted; dashed: the groups DispatchFor gives it. An invocation past the green counts nothing.', 12, INK)
    return s.html()


def bars():
    """Step 23: the chart's viewport, and where two bars lie in it (bins 15 and 58, drawn at three quarters)."""
    s = Svg(760, 230, 'l57-bars')
    x0, y0, k = 30, 30, 0.75
    s.rect(x0 - 11 * k, y0 - 5 * k, 470 * k, 160 * k, 'grey', 2)
    s.rect(x0, y0, 448 * k, 150 * k, 'blue', 1, dashed=True)
    for b, h in ((15, 130.5), (58, 34.5)):
        s.rect(x0 + 7 * b * k, y0 + (150 - h) * k, 6 * k, h * k, 'amber', 1)
    s.text(x0 + 7 * 15 * k + 3, y0 + 150 * k + 16, 'bin 15', 10, INK, 'middle')
    s.text(x0 + 7 * 58 * k + 3, y0 + 150 * k + 16, 'bin 58', 10, INK, 'middle')
    tx = 400
    lines = [('grey: the panel, 470 x 160 at (21, 280),', True), ('cleared by the rendering\'s load op', False),
             ('dashed: the viewport and scissor,', True), ('448 x 150 at (32, 285): the chart', False),
             ('', False),
             ('bar k: from k / 64 to (k + 6/7) / 64 across,', True),
             ('the 6 pixels from 32 + 7k;', False),
             ('up from the bottom: min(sqrt(count) / 128, 1)', False),
             ('of the chart\'s 150 rows', False)]
    for i, (t, b) in enumerate(lines):
        if t:
            s.text(tx, 36 + i * 21, t, 12, INK, bold=b)
    return s.html()
