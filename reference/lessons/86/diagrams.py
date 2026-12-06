"""Lesson 86's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
RECT = [(10, 10, 13, 13), (10, 18, 13, 21), (12, 14, 15, 17), (0, 0, 3, 3), (18, 10, 21, 13), (17, 14, 18, 16)]
NAMES = ['A', 'B', 'C', 'D', 'E', 'F']
OBJ_COL = ['#C53030', '#2F855A', '#2B6CB0', '#B7791F', '#97266D', '#0987A0']


def level0():
    """The given scene, level 0: 'o' occluder at 0.3, '.' 1.0."""
    rows = []
    for y in range(32):
        r = ''
        for x in range(32):
            occ = 8 <= x < 24 and 8 <= y < 24
            hole = 15 <= x < 17 and 15 <= y < 17
            r += '#' if occ and not hole else '.'
        rows.append(r)
    return rows


def measured(level, side):
    """Level 1 or 2 of case 1 in make.out: side 0 the farthest, 1 the nearest."""
    first, n = (3, 16) if level == 1 else (20, 8)
    rows = [OUT[first + k].split()[side] for k in range(n)]
    assert all(len(r) == n for r in rows), rows
    return rows


def grid(s, x0, y0, rows, cell):
    """A grid of texels: light, with each row's runs of dark texels as one rectangle; lines between texels when they are
    large enough to see."""
    n = len(rows)
    s.parts.append(f'<rect x="{x0}" y="{y0}" width="{n * cell}" height="{n * cell}" fill="#F7FAFC" stroke="#A0AEC0" stroke-width="0.8"/>')
    runs = []                                    # each row's dark runs, as (start, end) pairs
    for r in rows:
        row, x = [], 0
        while x < n:
            if r[x] == '#':
                e = x
                while e < n and r[e] == '#':
                    e += 1
                row.append((x, e))
                x = e
            else:
                x += 1
        runs.append(row)
    y = 0
    while y < n:                                 # rows alike drawn as one rectangle, so no seam shows between them
        e = y
        while e < n and runs[e] == runs[y]:
            e += 1
        for a, b in runs[y]:
            s.parts.append(f'<rect x="{x0 + a * cell}" y="{y0 + y * cell}" width="{(b - a) * cell}" height="{(e - y) * cell}" fill="#4A5568" shape-rendering="crispEdges"/>')
        y = e
    if cell >= 8:
        for k in range(1, n):
            s.parts.append(f'<line x1="{x0 + k * cell}" y1="{y0}" x2="{x0 + k * cell}" y2="{y0 + n * cell}" stroke="#CBD5E0" stroke-width="0.4"/>')
            s.parts.append(f'<line x1="{x0}" y1="{y0 + k * cell}" x2="{x0 + n * cell}" y2="{y0 + k * cell}" stroke="#CBD5E0" stroke-width="0.4"/>')


def route():
    s = Svg(760, 92, 'l86-route')
    boxes = [(150, ['Steps 1 to 6', 'the pyramid and the', 'apps, measured'], 'purple'), (84, ['Step 7', 'the files'], 'grey'),
             (186, ['Steps 8 to 13', 'App A, behind the wall'], 'blue'),
             (186, ['Steps 14 to 18', 'App B, the heat map'], 'green'), (76, ['Step 19', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def pyramid():
    """Steps 1 and 2: levels 0, 1 and 2, each texel the farthest of four and the nearest (make.out 3-28)."""
    s = Svg(760, 378, 'l86-pyramid')
    s.text(20, 18, 'dark: 0.3, the occluder; light: 1.0, the far plane', 12, INK, bold=True)
    for row, (side, name) in enumerate([(0, 'the farthest of four'), (1, 'the nearest of four')]):
        y0 = 40 + row * 160
        s.text(20, y0 + 70, name, 12, INK, bold=True)
        grids = [(level0(), 4, 'level 0, 32 x 32'), (measured(1, side), 8, 'level 1, 16 x 16'), (measured(2, side), 16, 'level 2, 8 x 8')]
        for k, (rows, cell, label) in enumerate(grids):
            x0 = 180 + k * 190
            grid(s, x0, y0, rows, cell)
            s.text(x0 + 64, y0 + 146, label, 11, SOFT, 'middle')
            if k:
                s.arrow(x0 - 50, y0 + 64, x0 - 8, y0 + 64)
    s.text(20, 370, 'the hole, 2 x 2 at level 0, is still there at level 2 when each texel keeps the farthest; it is gone at level 1 when the nearest', 11, INK)
    return s.html()


def shader():
    """Step 1: the measuring program's shader, one workgroup of 64, in words."""
    return flow('l86-shader', [
        ('start', ['one workgroup of 64 invocations,', 'one pyramid in shared memory']),
        ('do', ['level 0: SceneDepth, 16 texels', 'an invocation; a barrier']),
        ('do', ['levels 1 to 5: each texel the farthest', 'of the four below; a barrier after', 'each, for the next level reads it']),
        ('do', ['invocations 0 to 5: one object each,', 'its level, its texels, the farthest,', 'the verdict; a barrier']),
        ('end', ['the verdicts and the levels, written', 'out for the program to print']),
    ], main_w=330, side_w=200, size=12, total_w=600).html()


def test():
    """Step 3: what objects A and C read at level 1 (make.out 31-33)."""
    s = Svg(760, 250, 'l86-test')
    rows = measured(1, 0)
    x0, y0, cell = 20, 30, 12
    grid(s, x0, y0, rows, cell)
    s.text(20, 18, 'level 1, the farthest of four: what A and C read', 12, INK, bold=True)
    for k in (0, 2):
        a, b, c, d = RECT[k]
        X0, Y0, X1, Y1 = a >> 1, b >> 1, c >> 1, d >> 1
        s.parts.append(f'<rect x="{x0 + X0 * cell}" y="{y0 + Y0 * cell}" width="{(X1 - X0 + 1) * cell}" height="{(Y1 - Y0 + 1) * cell}" '
                       f'fill="none" stroke="{OBJ_COL[k]}" stroke-width="2.5"/>')
        s.box(x0 + X0 * cell - 24, y0 + Y0 * cell + 3, 21, 18, [NAMES[k]], 'red' if k == 0 else 'blue', 11, rx=3)
    verdict = {line.split()[0].rstrip(','): line for line in OUT[30:35]}
    lines = [('A covers texels 10 to 13 of level 0: at level 1, 5 and 6,', True),
             ('two on each axis, so 4 texels read', False),
             (verdict['A'].split(': ', 1)[1].strip(), False), ('', False),
             ('C covers 12 to 15 across, 14 to 17 down: at level 1,', True),
             ('6 and 7, 7 and 8; two of its 4 take in the hole', False),
             (verdict['C'].split(': ', 1)[1].strip(), False),
             ('its first, (6, 7), holds only 0.3: read alone, it culls C', False),
             ('culled when its nearest depth is behind the farthest', False),
             ('it read: A at 0.6 is behind 0.3; C at 0.6 is not behind 1.0', False)]
    for k, (t, bold) in enumerate(lines):
        if t:
            s.text(240, 44 + k * 20, t, 12, INK, bold=bold)
    return s.html()


# ---- The two apps' city: where things are on the 512 x 512 picture (the README's scene, worked out in
# renders/model.py and measured in renders/appvariants.out and versus.out) ----
WALL_TOP, WALL_BOTTOM = 142, 345            # the wall's front face, rows
GATE = (211, 218, 301, 345)                 # the gate's opening: columns and rows
RECTS = {1: (88.1, 230.2, 175.1, 327.0), 8: (166.2, 221.1, 228.6, 310.9), 11: (400.1, 236.0, 473.1, 310.9),
         18: (8.6, 265.8, 37.1, 293.3)}  # buildings' rectangles, in pixels (model.py)


def frame_a():
    """Step 5: App A's frame, in the order it is recorded."""
    return flow('l86-frame-a', [
        ('start', ['ExecuteIteration: one command buffer,', 'begun, recorded, ended, submitted once']),
        ('do', ['rendering 1: the ground and the wall,', 'into the picture and the depth buffer']),
        ('do', ['the depth buffer to a layout', 'a shader reads; the pyramid to GENERAL'], 'amber'),
        ('do', ['pyramid.comp, 32 x 32 groups:', 'the depth buffer to levels 0 to 3']),
        ('do', ['a barrier: level 3 written', 'before it is read'], 'amber'),
        ('do', ['pyramid.comp again, 2 x 2 groups:', 'level 3 to levels 4 to 7']),
        ('do', ['cull.comp: one invocation a building,', 'its verdict into a buffer']),
        ('do', ['barriers: the verdicts before', 'the vertex shader reads them'], 'amber'),
        ('end', ['rendering 2: culled buildings as stripes,', 'kept ones with the depth test, the panels']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def tree():
    """Step 10: the tree over one group's 8 x 8 depths: who keeps the farthest of which four, step by step."""
    s = Svg(760, 300, 'l86-tree')
    cell = 22
    titles = ['step 1, stride 1: level + 1', 'step 2, stride 2: level + 2', 'step 3, stride 4: level + 3']
    for k in range(3):
        x0, y0 = 20 + k * 250, 40
        stride = 1 << k
        s.text(x0, 24, titles[k], 12, INK, bold=True)
        for y in range(8):
            for x in range(8):
                keeper = x % (2 * stride) == 0 and y % (2 * stride) == 0
                live = x % stride == 0 and y % stride == 0
                fill = '#C6F6D5' if keeper else '#FEEBC8' if live else '#F7FAFC'
                s.parts.append(f'<rect x="{x0 + x * cell}" y="{y0 + y * cell}" width="{cell}" height="{cell}" fill="{fill}" stroke="#A0AEC0" stroke-width="0.8"/>')
        # the first keeper's three partners
        c = lambda x, y: (x0 + x * cell + cell / 2, y0 + y * cell + cell / 2)
        for px, py in ((stride, 0), (0, stride), (stride, stride)):
            (ax, ay), (bx, by) = c(px, py), c(0, 0)
            s.arrow(ax, ay, bx + (6 if px else 0), by + (6 if py else 0))
        side = 8 >> (k + 1)
        s.text(x0, y0 + 8 * cell + 18, f'{side * side} keepers, {side} x {side} texels' if side > 1 else '1 keeper, 1 texel', 11, SOFT)
    s.text(20, 262, 'green: an invocation that keeps the farthest of four this step, in its own slot; amber: the three slots it reads,', 11, INK)
    s.text(20, 278, 'a stride to the right, below, and both. No one reads a slot another invocation writes in the same step.', 11, INK)
    s.text(20, 294, 'After every step, a barrier: the next step reads what this one wrote.', 11, INK)
    return s.html()


def rectangles():
    """Steps 5 and 12: three buildings' rectangles on the picture, against the texels of the level each is tested at."""
    s = Svg(760, 330, 'l86-rectangles')
    k, x0, y0 = 0.5, 20, 34
    s.text(20, 18, 'the picture, 512 x 512, and the texels of level 5 (64 pixels wide): three buildings\' rectangles', 12, INK, bold=True)
    s.parts.append(f'<rect x="{x0}" y="{y0}" width="{512 * k}" height="{512 * k}" fill="#F7FAFC" stroke="#718096" stroke-width="1"/>')
    s.parts.append(f'<rect x="{x0}" y="{y0 + WALL_TOP * k}" width="{512 * k}" height="{(WALL_BOTTOM - WALL_TOP) * k}" fill="#A0AEC0"/>')
    gx0, gy0, gx1, gy1 = GATE
    s.parts.append(f'<rect x="{x0 + gx0 * k}" y="{y0 + gy0 * k}" width="{(gx1 - gx0) * k}" height="{(gy1 - gy0) * k}" fill="#F7FAFC"/>')
    for t in range(1, 8):
        s.parts.append(f'<line x1="{x0 + t * 64 * k}" y1="{y0}" x2="{x0 + t * 64 * k}" y2="{y0 + 512 * k}" stroke="#4A5568" stroke-width="0.5" stroke-dasharray="2 3"/>')
        s.parts.append(f'<line x1="{x0}" y1="{y0 + t * 64 * k}" x2="{x0 + 512 * k}" y2="{y0 + t * 64 * k}" stroke="#4A5568" stroke-width="0.5" stroke-dasharray="2 3"/>')
    for b, col in ((11, '#C53030'), (8, '#0987A0'), (1, '#B7791F')):
        a, t, c, d = RECTS[b]
        s.parts.append(f'<rect x="{x0 + a * k:.1f}" y="{y0 + t * k:.1f}" width="{(c - a) * k:.1f}" height="{(d - t) * k:.1f}" fill="none" stroke="{col}" stroke-width="2.5"/>')
    s.text(x0 + 4, y0 + 30, 'the sky, depth 1.0', 11, SOFT)
    s.text(x0 + 4, y0 + WALL_TOP * k + 16, 'the wall, depth 0.7677', 11, '#FFFFFF')
    lines = [('building 11, depth 0.8926 (red): 73 x 75 pixels.', True, '#C53030'),
             ('Level 5: two texels each way, all four the wall\'s.', False, INK),
             ('0.8926 is behind 0.7677: culled.', False, INK), ('', False, INK),
             ('building 8, depth 0.8926 (blue): its right end in the gate.', True, '#0987A0'),
             ('Level 5: four texels; the right two take in the gate, 1.0.', False, INK),
             ('Not behind 1.0: kept. Its first texel alone would cull it.', False, INK), ('', False, INK),
             ('building 1, depth 0.8342 (amber): 97 pixels high.', True, '#B7791F'),
             ('Three texels down at level 5, so level 6, 128 wide:', False, INK),
             ('its texels reach rows 128 to 383, above the wall\'s', False, INK),
             ('top at row 142. They hold the sky\'s 1.0: kept, though', False, INK),
             ('every pixel it covers is the wall\'s.', False, INK)]
    for n, (t, bold, col) in enumerate(lines):
        if t:
            s.text(300, 48 + n * 20, t, 12, col, bold=bold)
    return s.html()


def frame_b():
    """Step 5: App B's frames: frame k reads what frame k - 1 counted; the GPU's own answer is used in the same frame."""
    return flow('l86-frame-b', [
        ('start', ['frame k, before recording: read the pool', '(frame k - 1\'s counts), colour the boxes']),
        ('do', ['reset the 48 queries']),
        ('do', ['rendering 1: the ground and the wall;', 'then each building twice, a query each:', 'tested against the depth, and not']),
        ('do', ['each building\'s first count copied', 'on the GPU into its predicate; a barrier'], 'amber'),
        ('do', ['rendering 2, each draw in a condition:', 'predicate 0: the stripes (inverted)', 'predicate not 0: the building, its tile']),
        ('end', ['Submit; the framework waits for the fence,', 'so frame k + 1 can read these counts']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def counts():
    """Step 16: two queries a building, and what each count is used for."""
    s = Svg(760, 212, 'l86-counts')
    s.text(20, 18, 'building 4, the tower right of the gate: two draws, two queries', 12, INK, bold=True)
    s.box(20, 34, 220, 56, ['query 8: tested against the', 'occluders\' depth: 3572 samples'], 'blue', 11)
    s.box(20, 110, 220, 56, ['query 9: no depth test:', '15450 samples'], 'blue', 11)
    s.arrow(242, 62, 298, 62)
    s.arrow(242, 138, 298, 100)
    s.box(300, 50, 200, 56, ['the CPU, a frame later:', '3572 / 15450 = 0.231'], 'green', 11)
    s.arrow(502, 78, 548, 78)
    s.box(550, 50, 190, 56, ['its colour, between', 'violet and orange'], 'purple', 11)
    s.box(300, 126, 200, 56, ['the GPU, this frame: 3572', 'copied into predicate 4'], 'amber', 11)
    s.arrow(242, 70, 298, 150)
    s.arrow(502, 154, 548, 154)
    s.box(550, 126, 190, 56, ['not 0: the tower and its', 'tile drawn; no stripes'], 'purple', 11)
    s.text(20, 202, 'The numbers are the reference app\'s on the course\'s GPU (renders/versus.out).', 11, SOFT)
    return s.html()
