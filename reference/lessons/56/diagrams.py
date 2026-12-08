"""Lesson 56's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402
from PIL import Image  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
HERE = Path(__file__).resolve().parent


def route():
    s = Svg(760, 92, 'l56-route')
    boxes = [(150, ['Steps 1 to 6', 'the model, measured'], 'purple'), (90, ['Step 7', 'the files'], 'grey'),
             (180, ['Steps 8 to 13', 'App A, the postcard'], 'blue'), (180, ['Steps 14 to 20', 'App B, life'], 'green'),
             (80, ['Step 21', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def grid():
    """Step 1: the measured dispatch, 3 x 2 groups of 4 x 2, with three of its invocations marked (renders/make.out)."""
    s = Svg(760, 240, 'l56-grid')
    cell, x0, y0, gap = 26, 24, 34, 10
    vgap = 26
    marks = {(6, 3): 'amber', (11, 3): 'red', (5, 1): 'green'}
    for gy in range(2):
        for gx in range(3):
            gxp, gyp = x0 + gx * (4 * cell + gap), y0 + gy * (2 * cell + vgap)
            s.rect(gxp - 4, gyp - 4, 4 * cell + 8, 2 * cell + 8, 'blue', 5)
            s.text(gxp + 2 * cell, gyp - 8, f'group ({gx}, {gy})', 11, SOFT, 'middle')
            for iy in range(2):
                for ix in range(4):
                    g = (gx * 4 + ix, gy * 2 + iy)
                    s.rect(gxp + ix * cell + 2, gyp + iy * cell + 2, cell - 4, cell - 4, marks.get(g, 'grey'), 3)
    s.text(x0, 222, 'x across 12 invocations, y down 4: 48 in all', 12, INK)
    tx = 420
    s.text(tx, 30, 'three of them, as the shader read its built-ins:', 12, INK, bold=True)
    rows = [('green', '(5, 1)', 'group (1, 0), local (1, 1), index 5'),
            ('amber', '(6, 3)', 'group (1, 1), local (2, 1), index 6'),
            ('red', '(11, 3)', 'group (2, 1), local (3, 1), index 7')]
    for k, (col, glob, rest) in enumerate(rows):
        y = 52 + k * 40
        s.rect(tx, y, 18, 18, col, 3)
        s.text(tx + 28, y + 13, f'global {glob}', 12, INK, bold=True)
        s.text(tx + 28, y + 30, rest, 11, SOFT)
    s.text(tx, 190, 'global = group x size + local: (1, 1) x (4, 2) + (2, 1) = (6, 3)', 11, INK)
    s.text(tx, 208, 'index = local.y x 4 + local.x: 1 x 4 + 2 = 6', 11, INK)
    return s.html()


def edge():
    """Step 4: the last group of a row of App A's card, columns 480 to 487: one with a pixel, seven without."""
    s = Svg(760, 150, 'l56-edge')
    cell, x0 = 60, 140
    for k in range(8):
        col = 480 + k
        inside = col < 481
        s.box(x0 + k * (cell + 4), 30, cell, 44, [str(col), 'writes' if inside else 'returns'], 'green' if inside else 'grey', 11,
              bold_first=True)
    s.text(20, 57, 'group 60:', 12, INK, bold=True)
    s.line(x0 + (cell + 4) - 2, 20, x0 + (cell + 4) - 2, 84, dashed=True)
    s.text(x0 + (cell + 4) + 4, 100, 'the card ends here: width 481', 11, SOFT)
    s.text(20, 130, 'Every row, and the same in every column: 488 x 328 invocations for 481 x 321 pixels, 5663 with none.', 12, INK)
    return s.html()


def stages():
    """Step 6: RunApps' five stages, and what a failure at each means."""
    s = Svg(760, 300, 'l56-stages')
    rows = [('1  your framework builds', 'a lesson you have not finished'),
            ('2  your app builds', 'it calls something the framework does not have yet'),
            ('3  your shader is right', 'the method checks: what the SPIR-V must hold'),
            ('4  your app runs', 'a crash, a hang, a validation error, a hazard, no capture'),
            ('5  the picture is right', 'the pixel checks: it ran, and drew the wrong thing')]
    for k, (stage, fail) in enumerate(rows):
        y = 14 + k * 56
        s.box(20, y, 250, 40, [stage], 'blue', 12, bold_first=True)
        s.box(330, y, 410, 40, [fail], 'red', 11)
        s.text(300, y + 25, 'fails:', 11, SOFT, 'middle')
        if k < 4:
            s.arrow(145, y + 40, 145, y + 54)
    return s.html()


def card():
    """Steps 9 and 10: where App A's pieces lie on the 512 x 512 target, drawn at half size."""
    s = Svg(760, 300, 'l56-card')
    k, ox, oy = 0.5, 20, 28
    s.rect(ox, oy, 512 * k, 512 * k, 'grey', 2)
    s.text(ox, oy - 10, 'the target, 512 x 512: the table', 11, SOFT)
    cx, cy = ox + 15 * k, oy + 95 * k
    s.rect(cx, cy, 481 * k, 297 * k, 'blue', 2)
    s.rect(cx, cy + 297 * k, 481 * k, 24 * k, 'amber', 2)
    s.text(cx + 481 * k / 2, cy + 297 * k / 2 + 4, 'the picture: 481 x 297', 11, INK, 'middle')
    tx = 310
    lines = [('the card, 481 x 321, an image of the app\'s own,', True),
             ('blitted onto the target at (15, 95):', False),
             ('(512 - 481) / 2 = 15, (512 - 321) / 2 = 95', False),
             ('', False),
             ('blue: the picture, rows 0 to 296 of the card;', True),
             ('its pixel (240, 148) is the view\'s centre', False),
             ('', False),
             ('amber: the strip, rows 297 to 320,', True),
             ('the palette from t = 0 at column 0', False),
             ('to t = 1 at column 480: t = x / 480', False)]
    for i, (t, bold) in enumerate(lines):
        if t:
            s.text(tx, 50 + i * 22, t, 12, INK, bold=bold)
    return s.html()


def frame_a():
    """Step 12: App A's frame, in the order it is recorded: one command buffer, one Submit."""
    return flow('l56-frame-a', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['the card: UNDEFINED to GENERAL,', 'the layout a storage image is written in']),
        ('do', ['the pipeline and the set bound,', 'the dispatch: 61 x 41 groups of 8 x 8']),
        ('do', ['the card: GENERAL to TRANSFER_SRC_OPTIMAL;', 'this waits for the shader\'s writes'], 'amber'),
        ('do', ['the target: UNDEFINED to TRANSFER_DST_OPTIMAL,', 'then cleared to the table']),
        ('do', ['a barrier: the clear\'s writes', 'finished before the blit writes'], 'amber'),
        ('do', ['the blit: the card onto the target', 'at (15, 95), at its own size']),
        ('end', ['the target: TRANSFER_DST_OPTIMAL to', 'FinalLayout(); then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def palette():
    """Step 10: the green of the strip, across it, as the finished app wrote it and as the stops mixed as stored numbers
    write it (renders/reference-a.png and renders/a07-mixed-as-stored-numbers.png, both from appvariants.py's runs)."""
    good = Image.open(HERE / 'renders' / 'reference-a.png').convert('RGB')
    bad = Image.open(HERE / 'renders' / 'a07-mixed-as-stored-numbers.png').convert('RGB')
    s = Svg(760, 260, 'l56-palette')
    x0, y0, w, h = 60, 30, 660, 170
    s.line(x0, y0 + h, x0 + w, y0 + h)
    s.line(x0, y0, x0, y0 + h)
    for v in (0, 128, 255):
        s.text(x0 - 8, y0 + h - v * h / 255 + 4, str(v), 11, SOFT, 'end')
    for c in (0, 120, 240, 360, 480):
        s.line(x0 + c * w / 480, y0, x0 + c * w / 480, y0 + h, dashed=True)
        s.text(x0 + c * w / 480, y0 + h + 16, str(c), 11, SOFT, 'middle')
    for im, colour in ((bad, '#C05621'), (good, '#2F855A')):
        pts = ' '.join(f'{x0 + x * w / 480:.1f},{y0 + h - im.getpixel((15 + x, 405))[1] * h / 255:.1f}' for x in range(481))
        s.parts.append(f'<polyline points="{pts}" fill="none" stroke="{colour}" stroke-width="1.8"/>')
    s.text(x0 + w / 2, y0 + h + 36, 'the column of the card, along the strip; dashed: the five stops', 12, INK, 'middle')
    s.text(x0 + 10, y0 - 12, 'green channel: mixed in light, then encoded (the app)', 11, '#2F855A')
    s.text(x0 + 380, y0 - 12, 'mixed as stored numbers', 11, '#C05621')
    return s.html()


def torus():
    """Step 17: a cell on the board's right edge and its eight neighbours, three of them across the edge."""
    s = Svg(760, 230, 'l56-torus')
    cell, x0, y0, n = 30, 30, 34, 6
    labels = ['0', '1', '2', '...', '119', '120']
    nb = {(5, 1), (5, 3), (4, 1), (4, 3), (4, 2), (0, 1), (0, 2), (0, 3)}
    for r in range(5):
        for c in range(n):
            col = 'red' if (c, r) == (5, 2) else 'amber' if (c, r) in nb else 'grey'
            s.rect(x0 + c * (cell + 4), y0 + r * (cell + 4), cell, cell, col, 3)
    for c in range(n):
        s.text(x0 + c * (cell + 4) + cell / 2, y0 - 8, labels[c], 10, SOFT, 'middle')
    s.text(x0, 222, 'columns 0 to 120 of five rows', 11, SOFT)
    tx = 300
    rows = [('red: the cell at column 120', True),
            ('amber: its eight neighbours. Five are beside it;', False),
            ('three are past the right edge, so they are', False),
            ('column 0 of the same rows: off one edge,', False),
            ('on at the other. The same for rows.', False),
            ('', False),
            ('the neighbour of x at dx: (x + dx + 121) % 121', True),
            ('adding 121 keeps it positive before the %', False)]
    for i, (t, b) in enumerate(rows):
        if t:
            s.text(tx, 40 + i * 22, t, 12, INK, bold=b)
    return s.html()


def pingpong():
    """Step 19: three frames, the two layers, the set each frame uses."""
    s = Svg(760, 230, 'l56-pingpong')
    for k in range(3):
        y = 20 + k * 64
        slot = k % 2
        s.text(20, y + 26, f'frame {k}', 12, INK, bold=True)
        s.box(90, y, 130, 40, [f'set {slot}', f'SlotFor({k}) = {slot}'], 'purple', 11, bold_first=True)
        s.box(240, y, 170, 40, [f'reads layer {slot}', f'generation {k}'], 'blue', 11, bold_first=True)
        s.arrow(412, y + 20, 448, y + 20)
        s.box(450, y, 170, 40, [f'writes layer {1 - slot}', f'generation {k + 1}'], 'green', 11, bold_first=True)
        s.box(640, y, 110, 40, ['paints', f'generation {k}'], 'amber', 11)
    s.text(20, 220, 'Each frame, one dispatch. What frame k writes, frame k + 1 reads: a barrier between them.', 12, INK)
    return s.html()


def check():
    """Step 20: when the check runs, and what it compares."""
    return flow('l56-check', [
        ('start', ['Setup: generation 0 from the seed;', 'the CPU runs the rule 64 times']),
        ('do', ['frames 0 to 63: one dispatch each;', 'generation 64 lands in layer 0']),
        ('do', ['frame 64 starts: the framework has', 'waited for frame 63\'s fence']),
        ('do', ['ReadBack layer 0: 14641 ages;', 'compare each with the CPU\'s'], 'amber'),
        ('end', ['the target cleared green when none differs,', 'red when any does; grey before the check']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()
