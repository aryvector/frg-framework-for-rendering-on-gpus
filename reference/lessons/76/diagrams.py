"""Lesson 76's figures."""
import math
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402
from PIL import Image  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
HERE = Path(__file__).resolve().parent


def route():
    s = Svg(760, 92, 'l76-route')
    boxes = [(150, ['Steps 1 to 6', 'residency, measured'], 'purple'), (90, ['Step 7', 'the files'], 'grey'),
             (180, ['Steps 8 to 12', 'App A, the map'], 'blue'), (180, ['Steps 13 to 18', 'App B, the floor'], 'green'),
             (80, ['Step 19', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def levels():
    """Step 1: the texture's levels, the small ones bound first (renders/make.out 4: on the RX 9070 XT levels 2 to 8 are
    its mip tail, bound whole)."""
    s = Svg(760, 226, 'l76-levels')
    s.text(20, 18, 'a 256 x 256 texture, 9 levels: the streamer has bound the small ones', 12, INK, bold=True)
    x = 20
    for level in range(9):
        side = max(256 >> level, 1)
        w = max(int(side * 0.5), 6)
        bound = level >= 2
        s.rect(x, 40, w, max(w, 6), 'green' if bound else 'grey', dashed=not bound)
        s.text(x + w / 2, 40 + max(w, 6) + 16, str(level), 11, INK, 'middle')
        x += w + 14
    s.text(20, 218, 'levels 0 and 1, dashed: no memory; 2 to 8: bound (here as one mip tail), each a colour of its own',
           12, INK)
    return s.html()


def streamer():
    """Steps 5 and 11: one frame of App A's streamer, in the order the app does it."""
    return flow('l76-streamer', [
        ('start', ['a frame: the camera at CameraAt(frame)']),
        ('do', ['the wanted tiles: every tile within 176 texels', 'of the camera, nearest first']),
        ('do', ['each wanted tile that is resident:', 'used by this frame, lastUsedFrame = frame']),
        ('if', ['two loaded already, or none missing?', 'the next missing wanted tile, nearest first'],
         ['the binds, then the uploads'], 'grey', 'exit'),
        ('if', ['ChooseEvictions: does it fit?', 'the least recently used, none in flight'],
         ['no more loads this frame'], 'grey', 'exit'),
        ('do', ['each tile it names: out of the list,', 'its page freed, the tile unbound']),
        ('do', ['the new tile: a free page, bound to it,', 'into the list with this frame; back to the check'], 'green'),
        ('end', ['ValidateTileBindings, one BindSparse,', 'then the new tiles\' texels uploaded']),
    ], main_w=380, side_w=220, size=12, total_w=680).html()


def tiles():
    """Step 5: App A's frame 87, tile by tile, as renders/reference-a.png shows it, with the tiles the checks read; their
    histories are renders/trace.out's (trace.sh: the reference app with trace.patch)."""
    im = Image.open(HERE / 'renders' / 'reference-a.png').convert('RGB')
    chart, waiting = (23, 28, 42), (107, 76, 23)
    s = Svg(760, 380, 'l76-tiles')
    cell, x0, y0 = 20, 20, 24
    s.text(x0, 16, 'the map at frame 87, 16 x 16 tiles', 12, INK, bold=True)
    marks = {(1, 1): 'A', (1, 7): 'B', (12, 5): 'C', (9, 6): 'D', (10, 9): 'E', (7, 8): 'F'}
    for ty in range(16):
        for tx in range(16):
            # The tile's colour where neither the grid nor the track nor the circle is: three points inside it.
            seen = [im.getpixel((tx * 32 + dx, ty * 32 + dy)) for dx, dy in ((8, 8), (24, 24), (8, 24))]
            if all(p == chart for p in seen) or any(p == chart for p in seen):
                col = 'grey'
            elif any(p == waiting for p in seen):
                col = 'amber'
            else:
                col = 'green'
            s.rect(x0 + tx * cell, y0 + ty * cell, cell - 2, cell - 2, col, 2)
            if (tx, ty) in marks:
                s.text(x0 + tx * cell + (cell - 2) / 2, y0 + ty * cell + 14, marks[(tx, ty)], 11, INK, 'middle', bold=True)
    tx0 = 360
    rows = [('green: resident, the map drawn; amber: wanted, waiting', True),
            ('for its upload; grey: no memory, the chart', True),
            ('', False),
            ('A (1, 1): never wanted, never had memory', False),
            ('B (1, 7): wanted for the first time at frame 87', False),
            ('C (12, 5): last wanted at frame 64: evicted', False),
            ('D (9, 6): loaded at frame 52, wanted again', False),
            ('     from 74 to 78: kept', False),
            ('E (10, 9): the second of two tiles loaded at 74', False),
            ('F (7, 8): the only tile loaded at frame 77', False),
            ('', False),
            ('48 green tiles: the whole budget of pages', False)]
    for i, (t, b) in enumerate(rows):
        if t:
            s.text(tx0, 40 + i * 22, t, 12, INK, bold=b)
    return s.html()


def shader_a():
    """Step 10: what map.frag does for one pixel."""
    return flow('l76-shader-a', [
        ('start', ['one pixel: uv, the map\'s own coordinate']),
        ('do', ['sparseTextureLodARB at uv, level 0:', 'the texel, and the residency code']),
        ('if', ['sparseTexelsResidentARB(code)?', 'does this texel have memory'], ['the texel\'s colour'], 'green', 'join'),
        ('do', ['the chart: amber if the camera wants', 'the pixel\'s tile, dark blue if not; the grid']),
        ('end', ['over it, the track so far, and the circle']),
    ], main_w=360, side_w=200, size=12, total_w=640).html()


def clamp():
    """Steps 5 and 16: the level App B's floor wants down the middle column, worked out from floor.frag's FloorUv (the
    larger of the two derivatives' lengths, as the shader takes it, here in closed form), and the level it reads at
    frame 8, when levels 2 to 10 have memory."""
    s = Svg(760, 290, 'l76-clamp')
    x0, y0, w, h = 70, 30, 600, 200
    def lam(row):
        p = (row + 0.5) / 512 * 2 - 1
        below = max(p + 0.6, 0.02)
        rho = max(1.6 / below ** 2, 1.6 / below)   # 1024 x 0.4 x (2 / 512): down, and across at the middle column
        return math.log2(rho)
    rows = list(range(110, 512))
    lo, hi = -0.5, 6.5
    def X(row): return x0 + (row - 110) * w / (511 - 110)
    def Y(v): return y0 + h - (v - lo) * h / (hi - lo)
    s.line(x0, y0 + h, x0 + w, y0 + h)
    s.line(x0, y0, x0, y0 + h)
    for v in range(0, 7):
        s.text(x0 - 8, Y(v) + 4, str(v), 11, SOFT, 'end')
    for r in (110, 200, 264, 350, 450, 511):
        s.text(X(r), y0 + h + 16, str(r), 11, SOFT, 'middle')
    s.line(X(264), y0, X(264), y0 + h, dashed=True)
    want = ' '.join(f'{X(r):.1f},{Y(min(lam(r), hi)):.1f}' for r in rows)
    got = ' '.join(f'{X(r):.1f},{Y(min(max(lam(r), 2.0), hi)):.1f}' for r in rows)
    s.parts.append(f'<polyline points="{want}" fill="none" stroke="#C05621" stroke-width="1.8" stroke-dasharray="5 4"/>')
    s.parts.append(f'<polyline points="{got}" fill="none" stroke="#2F855A" stroke-width="2.2"/>')
    s.text(x0 + w / 2, y0 + h + 36, 'the row of the picture, down the middle column (the horizon is at row 102)', 12, INK, 'middle')
    s.text(18, y0 + h / 2, 'level', 11, SOFT)
    s.text(x0 + 330, y0 + 20, 'dashed: the level the floor wants, log2 of rho', 11, '#C05621')
    s.text(x0 + 330, y0 + 38, 'solid: the level read at frame 8, never below 2', 11, '#2F855A')
    s.text(X(264) + 6, y0 + h - 8, 'row 264: wants 2', 11, INK)
    return s.html()


def arrivals():
    """Step 17: which levels have memory at each frame, one level a frame, the coarsest first, on the RX 9070 XT: its mip
    tail, levels 3 to 10, arrives whole at frame 0 (renders/trace.out)."""
    s = Svg(760, 330, 'l76-arrivals')
    cell, x0, y0 = 30, 90, 40
    s.text(x0, 18, 'levels with memory, frame by frame (--levels_per_frame 1; the tail: levels 3 to 10)', 12, INK,
           bold=True)
    for level in range(11):
        s.text(x0 + level * cell + cell / 2 - 1, y0 - 6, str(level), 11, SOFT, 'middle')
    for f in range(11):
        s.text(x0 - 10, y0 + f * 24 + 16, f'frame {f}', 11, INK, 'end')
        for level in range(11):
            arrived = level >= 3 or level >= 10 - f
            new = (f == 0 and level >= 3) or (f >= 8 and level == 10 - f)
            s.rect(x0 + level * cell, y0 + f * 24, cell - 4, 20, 'amber' if new else 'green' if arrived else 'grey', 3,
                   dashed=not arrived)
    tx = x0 + 11 * cell + 20
    rows = [('amber: the level that arrives', True), ('that frame; green: arrived', True), ('before; dashed: no memory', True),
            ('', False), ('frame 8, the one the checks', False), ('read: levels 2 to 10, the', False),
            ('clamp at 2', False), ('', False), ('frame 0 binds the whole tail;', False),
            ('frames 1 to 7 bring nothing', False)]
    for i, (t, b) in enumerate(rows):
        if t:
            s.text(tx, 50 + i * 22, t, 12, INK, bold=b)
    return s.html()
