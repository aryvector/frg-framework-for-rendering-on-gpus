"""Lesson 94's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l94-route')
    boxes = [(150, ['Steps 1 to 5', 'targets, measured'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (90, ['Step 7', 'sizes'], 'blue'), (90, ['Step 8', 'usage'], 'blue'), (100, ['Step 9', 'the plan'], 'green'),
             (100, ['Step 10', 'its check'], 'green'), (80, ['Step 11', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def frame():
    """Steps 1 and 2: pass 1 into the half-size target, pass 2 reading texel x / 2 (make.out 5-11)."""
    s = Svg(760, 290, 'l94-frame')
    s.text(20, 18, 'two passes: the target at half the output, read back texel (x / 2, y / 2) for pixel (x, y)', 12, INK, bold=True)
    assert 'black: 253' in OUT[9] and 'black: 0' in OUT[4] and '7104 of 16129; black: 0' in OUT[19] and 'the layer: nothing' in OUT[11]
    s.box(20, 40, 200, 56, ['pass 1, at half size', 'each texel writes its own place'], 'blue', 11, bold_first=True)
    s.arrow(222, 68, 268, 68)
    s.box(270, 40, 200, 56, ['the target', 'colour attachment, then sampled'], 'amber', 11, bold_first=True)
    s.arrow(472, 68, 518, 68)
    s.box(520, 40, 220, 56, ['pass 2, at 127 x 127', 'texelFetch(t, ivec2(xy) / 2, 0)'], 'green', 11, bold_first=True)
    # the last columns of the output and the texels they read
    s.text(20, 134, 'the output\'s last three columns, and the texel each reads:', 12, INK, bold=True)
    for k, x in enumerate((124, 125, 126)):
        s.box(20 + k * 110, 146, 100, 40, [f'column {x}', f'texel {x // 2}'], 'grey', 11, bold_first=True)
    s.box(380, 146, 170, 40, ['rounded up: 64 texels', 'texel 63 is there'], 'green', 11, bold_first=True)
    s.box(560, 146, 180, 40, ['rounded down: 63 texels', 'texel 63 is past the end'], 'red', 11, bold_first=True)
    lines = ['rounded down, column 126 and row 126 read texel 63: 253 pixels black on this GPU (lavapipe); layer 1.4.357 said nothing',
             'at 128 the target is 64 either way: the mistake shows at some window sizes and not at others',
             'a sampler with coordinates from 0 to 1 spreads 63 texels over 127 pixels: 7104 pixels a texel off, none black']
    for k, t in enumerate(lines):
        s.text(20, 222 + k * 20, t, 11, INK)
    return s.html()


def slots():
    """Steps 4 and 9: the deferred frame's six targets over four passes, and the slots the plan puts them in."""
    s = Svg(760, 330, 'l94-slots')
    s.text(20, 18, 'six targets over four passes: a bar for each target\'s passes, a row for each slot', 12, INK, bold=True)
    x0, pw = 200, 120
    for p in range(4):
        s.text(x0 + p * pw + pw / 2, 42, f'pass {p}', 11, INK, 'middle', bold=True)
        s.line(x0 + p * pw, 48, x0 + p * pw, 258, dashed=True, col='#CBD5E0')
    s.line(x0 + 4 * pw, 48, x0 + 4 * pw, 258, dashed=True, col='#CBD5E0')
    rows = [('slot 0: 16588800', [('albedo', 0, 1, 'blue'), ('lighting', 2, 3, 'blue')]),
            ('slot 1: 16588800', [('normal', 0, 1, 'green')]),
            ('slot 2: 8294400', [('depth', 0, 3, 'grey')]),
            ('slot 3: 518400', [('occlusion, half', 1, 2, 'amber')]),
            ('slot 4: 16588800', [('history, loads', 3, 3, 'red')])]
    for k, b in ((46, 8294400), (47, 16588800), (48, 8294400), (49, 518400), (50, 16588800), (51, 16588800)):   # make.out 46-51
        assert f': {b} bytes' in OUT[k - 1], OUT[k - 1]
    assert sum(int(n.split(': ')[1]) for n, _ in rows) == 58579200 and 16588800 + 8294400 + 8294400 + 518400 + 16588800 == 50284800
    assert 'in all: 66873600 bytes' in OUT[51] and '58579200 bytes in 5 slots' in OUT[52] and '50284800 bytes in 5 slots' in OUT[53]
    for r, (name, bars) in enumerate(rows):
        y = 58 + r * 40
        s.text(20, y + 20, name, 11, INK, bold=True)
        for label, a, b, col in bars:
            s.box(x0 + a * pw + 4, y + 4, (b - a + 1) * pw - 8, 28, [label], col, 11)
    s.text(20, 278, 'bytes as this GPU (lavapipe) asked for them at 1920 x 1080: 58579200 in these slots, 66873600 one target each', 11, INK)
    s.text(20, 294, 'each target in the first free slot; the lighting in the normal\'s, nearest its size, would make it 50284800', 11, INK)
    s.text(20, 312, 'the history keeps its slot: next frame it reads what it wrote, and a sharer would have written there', 11, SOFT)
    return s.html()
