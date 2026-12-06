"""Lesson 151's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l151-route')
    boxes = [(150, ['Steps 1 to 6', 'the filter, measured'], 'purple'), (70, ['Step 7', 'one file'], 'grey'),
             (100, ['Step 8', 'the kernel'], 'blue'), (100, ['Step 9', 'the guides'], 'blue'),
             (100, ['Step 10', 'one pass'], 'blue'), (100, ['Step 11', 'the plan'], 'blue'), (60, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    assert x - 10 <= 750, x
    return s.html()


def kernel():
    """Steps 1 and 8: the B3-spline taps, and the 5 x 5 kernel they make."""
    s = Svg(760, 300, 'l151-kernel')
    taps = ['1/16', '1/4', '3/8', '1/4', '1/16']
    for k, t in enumerate(taps):
        s.box(10 + k * 52, 14, 46, 34, [t], 'amber', 12, bold_first=True)
    s.text(10, 68, 'the five 1D taps: they sum to 1', 12, INK)
    size, x0, y0 = 46, 330, 14
    for dy in range(5):
        for dx in range(5):
            w = [1, 4, 6, 4, 1][dx] * [1, 4, 6, 4, 1][dy]
            col = 'green' if (dx, dy) == (2, 2) else 'blue' if w >= 16 else 'grey'
            s.box(x0 + dx * 62, y0 + dy * 48, 58, 44, [f'{w}/256'], col, 11)
    s.text(10, 110, 'the 5 x 5 kernel: each weight the', 12, INK)
    s.text(10, 130, 'product of a row tap and a column', 12, INK)
    s.text(10, 150, 'tap; the centre 36/256 = 0.140625,', 12, INK)
    s.text(10, 170, 'the corners 1/256; 256/256 in all.', 12, INK)
    s.text(10, 280, 'A flat image stays flat; independent noise keeps 0.273 of its spread after one pass.', 12, INK)
    return s.html()


def gaps():
    """Steps 2 and 8: the same 5 taps, the gaps doubling, pass by pass."""
    s = Svg(760, 250, 'l151-gaps')
    x0, unit = 380, 5.6
    for k, step in enumerate([1, 2, 4, 8, 16]):
        y = 26 + k * 34
        s.text(10, y + 5, f'pass {k}: gap {step}', 12, INK, bold=True)
        s.line(x0 - 2 * 16 * unit, y, x0 + 2 * 16 * unit, y, col='#E2E8F0')
        for t in range(-2, 3):
            s.rect(x0 + t * step * unit - 4, y - 4, 8, 8, 'green' if t == 0 else 'blue', 4)
        s.text(x0 + 2 * 16 * unit + 12, y + 5, f'{4 * step + 1} pixels across', 11, SOFT)
    s.text(10, 214, 'Each pass reads 5 taps a row, as the first did, but they are spread further. Together the five reach', 12, INK)
    s.text(10, 234, '4 x (1 + 2 + 4 + 8 + 16) + 1 = 125 pixels across, for 125 reads a pixel, not the 15,625 of a 125 x 125 kernel.', 12, INK)
    return s.html()


def guides():
    """Steps 3 and 9: how much a tap counts, by depth and by normal."""
    s = Svg(760, 300, 'l151-guides')
    s.box(10, 14, 360, 70, ['DepthWeight', 'exp(-|depth_p - depth_q| / (sigma x expected))',
                            'expected = max(|gradient| x distance, 1e-4)'], 'blue', 11, bold_first=True)
    s.box(390, 14, 360, 70, ['NormalWeight', 'max(0, n_p . n_q) to the power sigma',
                             'facing away: 0'], 'blue', 11, bold_first=True)
    rows = [('the box\'s top, depth 1.45, and the floor, 2.0', 'gradient 0: expected 1e-4', 'e to the -5,500: 0', 'red'),
            ('two pixels on a slope of 0.1 a pixel, 3 apart', 'expected 0.3, a change of 0.3', '1 / e at sigma 1', 'amber'),
            ('the same depth', 'no change at all', '1', 'green'),
            ('normals 8 degrees apart, sigma 128', 'cos 8 degrees, 0.990', '0.286', 'amber')]
    for k, (a, b, c, col) in enumerate(rows):
        y = 104 + k * 40
        s.box(10, y, 330, 32, [a], 'grey', 11)
        s.box(350, y, 220, 32, [b], 'grey', 11)
        s.box(580, y, 170, 32, [c], col, 11, bold_first=True)
    s.text(10, 288, 'Multiplied into the kernel weight: a tap on another surface counts for nothing, and the blur stops there.', 12, INK)
    return s.html()


def onepass():
    """Step 10: one pass: a loop over the pixels, and in it a loop over the 25 taps."""
    return flow('l151-onepass', [
        ('start', ['ATrousIteration: one pass over the image']),
        ('do', ['the gap for this pass, from Step 8']),
        ('do', ['loop 1: each pixel, row by row', 'two running totals, both starting at 0']),
        ('do', ['loop 2: each of its 25 taps, dx and dy from -2 to 2', 'the tap: that many gaps across and down']),
        ('if', ['the tap is outside the image', 'asked before the tap is used as an index'], ['skipped: on to the next tap;', 'in neither total'], 'grey', 'exit'),
        ('do', ['the tap\'s weight: the kernel\'s,', 'and with guides, times its depth and normal weights']),
        ('do', ['the tap\'s value, weighed, into one total;', 'its weight into the other; then the next tap']),
        ('do', ['after the 25 taps: the pixel is the first total', 'over the second; then the next pixel']),
        ('end', ['every pixel written: the pass is done']),
    ], main_w=420, side_w=260, size=12).html()


def plan():
    """Step 11: a denoiser's images, bytes a pixel."""
    s = Svg(760, 180, 'l151-plan')
    items = [('ping and pong', 'RGBA16F x 2', '16'), ('history', 'RGBA16F', '8'), ('moments', 'RG32F', '8'),
             ('history length', 'R16_UINT', '2'), ('depth and normal', 'R32F + RG16', '8')]
    x = 10
    for k, (a, b, c) in enumerate(items):
        w = 140
        s.box(x, 14, w, 64, [a, b, f'{c} bytes a pixel'], 'blue' if k == 0 else 'grey', 11, bold_first=True)
        x += w + 10
    s.text(10, 110, '42 bytes a pixel. At 1920 x 1080, 2,073,600 pixels: 87,091,200 bytes, in 64 bits: 65,536 x 65,536', 12, INK)
    s.text(10, 130, 'is 4,294,967,296 pixels, past 32 bits on its own. The first 5 gaps 1, 2, 4, 8, 16; at most 8 passes.', 12, INK)
    return s.html()
